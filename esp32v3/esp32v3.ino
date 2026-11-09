#include <WiFi.h>
#include <time.h>
#include "Config.h"
#include "TelegramHandler.h"
#include "FirebaseHandler.h"

// ==========================================
// VARIABEL GLOBAL (DEFINISI)
// ==========================================
float suhu         = 0;
float errorSuhu    = 0;
float setpointSuhu = 0;
float deltaError   = 0;
float tProses      = 0;
float wDetik       = 0;
float servoPos     = 0;
unsigned long sisaDetik = 0;
String statusProses = "WAITING";
String tanggal = "-";
String waktu   = "-";
bool dataTersedia = false;

bool notifStarted  = false;
bool notifT90      = false;
bool notifFinished = false;

HardwareSerial MegaSerial(2);

// ==========================================
// TIMER
// ==========================================
unsigned long timerTelegram   = 0;
unsigned long timerMonitoring = 0;
unsigned long timerFirebaseLog = 0;

const unsigned long INTERVAL_TELEGRAM     = 1000;
const unsigned long INTERVAL_MONITORING   = 30000;
const unsigned long INTERVAL_FIREBASE_LOG = 10000;

// ==========================================
// FUNGSI UTILITAS
// ==========================================
String formatWaktu(unsigned long detik) {
  char hasil[20];
  snprintf(hasil, sizeof(hasil), "%02lu:%02lu:%02lu",
           detik / 3600, (detik % 3600) / 60, detik % 60);
  return String(hasil);
}

unsigned long getEpoch() {
  time_t now;
  time(&now);
  if (now < 1600000000) return millis() / 1000;
  return (unsigned long)now;
}

int splitCSV(String data, String parts[], int maxParts) {
  int jumlah = 0;
  int posisiAwal = 0;
  while (jumlah < maxParts) {
    int posisiKoma = data.indexOf(',', posisiAwal);
    if (posisiKoma == -1) {
      parts[jumlah++] = data.substring(posisiAwal);
      break;
    }
    parts[jumlah++] = data.substring(posisiAwal, posisiKoma);
    posisiAwal = posisiKoma + 1;
  }
  for (int i = 0; i < jumlah; i++) parts[i].trim();
  return jumlah;
}

// ==========================================
// LOGIKA PENERIMAAN DATA DARI MEGA
// ==========================================
void prosesDataSensor(String data) {
  String bagian[12];
  int jumlah = splitCSV(data, bagian, 12);

  if (jumlah < 12) {
    Serial.println("Format data Mega tidak lengkap!");
    return;
  }

  suhu         = bagian[1].toFloat();
  errorSuhu    = bagian[2].toFloat();
  setpointSuhu = bagian[3].toFloat();
  deltaError   = bagian[4].toFloat();
  tProses      = bagian[5].toFloat();
  wDetik       = bagian[6].toFloat();
  sisaDetik    = bagian[8].toInt();
  servoPos     = bagian[9].toFloat();
  tanggal      = bagian[10];
  waktu        = bagian[11];

  dataTersedia = true;
  terapkanState(bagian[7]);
}

void terapkanState(String stateBaru) {
  stateBaru.trim();
  if (stateBaru.length() == 0) return;
  if (stateBaru == statusProses) return;

  String stateLama = statusProses;
  statusProses = stateBaru;

  if (stateBaru == "WAITING") {
    notifStarted = notifT90 = notifFinished = false;
  }

  if (stateBaru == "RUNNING" && !notifStarted) {
    notifStarted = true;
    notifT90 = notifFinished = false;
    kirimTelegram(
      "PROSES PEREBUSAN DIMULAI\n\n"
      "Setpoint suhu: " + String(setpointSuhu, 1) + " °C\n"
      "Durasi       : " + String((int)(sisaDetik / 60)) + " menit\n\n"
      "Fase pemanasan berjalan..."
    );
  }
  catatEventKeFirebase("STATE berubah: " + stateLama + " -> " + stateBaru);
}

void prosesEvent(String data) {
  if (data == "EVENT,MEGA_READY") {
    kirimTelegram("Arduino Mega berhasil terhubung dengan ESP32.");
    return;
  }
  if (data.startsWith("EVENT,T90,")) {
    if (!notifT90) {
      notifT90 = true;
      float t90 = data.substring(10).toFloat();
      kirimTelegram("SUHU MENCAPAI SETPOINT\n\nSuhu menyentuh ambang pemanasan (90 °C).\nWaktu capai: " + String(t90, 1) + " detik.");
      catatEventKeFirebase("T90 tercapai pada " + String(t90, 1) + " detik");
    }
    return;
  }
  if (data.startsWith("EVENT,FINISHED,")) {
    if (!notifFinished) {
      notifFinished = true;
      String bagian[4];
      splitCSV(data, bagian, 4);
      kirimTelegram("PROSES PEREBUSAN SELESAI\n\nTotal proses: " + String(bagian[2]) + " detik\nDurasi herbal: " + String(bagian[3]) + " detik");
      catatEventKeFirebase("Proses perebusan selesai");
    }
    return;
  }
}

void prosesACK(String data) {
  if (data == "ACK,SETPOINT") kirimTelegram("Setpoint suhu berhasil diterima Arduino Mega.");
  else if (data == "ACK,TIME") kirimTelegram("Waktu perebusan berhasil diterima Arduino Mega.");
  else if (data == "ACK,STOP") kirimTelegram("Perintah STOP diterima Arduino Mega.");
  else if (data == "ACK,RESET") kirimTelegram("Sistem berhasil di-reset ke WAITING.");
}

void bacaDataMega() {
  while (MegaSerial.available()) {
    String data = MegaSerial.readStringUntil('\n');
    data.trim();
    if (data.length() == 0) continue;

    if (data.startsWith("DATA,")) prosesDataSensor(data);
    else if (data.startsWith("STATE,")) terapkanState(data.substring(6));
    else if (data.startsWith("EVENT,")) prosesEvent(data);
    else if (data.startsWith("ACK,")) prosesACK(data);
    else if (data.startsWith("ERR,")) kirimTelegram("PERINTAH DITOLAK MEGA:\n" + data);
    else if (data.startsWith("SENSOR_ERROR,")) kirimTelegram("PERINGATAN!\nSensor MAX31865 error.\n" + data);
  }
}

// ==========================================
// SETUP & LOOP
// ==========================================
void setup() {
  Serial.begin(9600);
  MegaSerial.begin(9600, SERIAL_8N1, 16, 17);
  MegaSerial.setTimeout(1000);

  Serial.println("ESP32 Monitoring Perebusan Herbal");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi terhubung!");

  configTime(GMT_OFFSET, DAYLIGHT_OFFSET, NTP_SERVER);
  struct tm timeinfo;
  int retry = 0;
  while (!getLocalTime(&timeinfo) && retry < 20) { delay(500); retry++; }
  
  inisialisasiTelegram();
  Serial.println("Sistem Siap!");
}

void loop() {
  bacaDataMega();

  if (millis() - timerTelegram >= INTERVAL_TELEGRAM) {
    timerTelegram = millis();
    if (WiFi.status() == WL_CONNECTED) bacaTelegram();
    else WiFi.reconnect();
  }

  if (statusProses == "RUNNING" && dataTersedia && millis() - timerMonitoring >= INTERVAL_MONITORING) {
    timerMonitoring = millis();
    kirimMonitoring();
  }

  if (dataTersedia && (statusProses == "RUNNING" || statusProses == "FINISHED") && millis() - timerFirebaseLog >= INTERVAL_FIREBASE_LOG) {
    timerFirebaseLog = millis();
    kirimLogKeFirebase();
  }
}