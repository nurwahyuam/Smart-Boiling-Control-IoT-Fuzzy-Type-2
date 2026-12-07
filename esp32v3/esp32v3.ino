#include "TelegramHandler.h"
#include <WiFi.h>

WiFiClientSecure client;
UniversalTelegramBot bot(BOT_TOKEN, client);

// ==========================================
// ANTRIAN PESAN (pengganti delay())
// Semua pesan masuk antrian, lalu dikirim satu per satu dengan
// jeda minimal JEDA_TELEGRAM antar akses HTTPS, berbasis millis().
// ==========================================
struct PesanAntrian {
  String teks;
  bool   menu;
};

const int ANTRIAN_MAKS = 8;
PesanAntrian antrian[ANTRIAN_MAKS];
int antrianKepala = 0;
int antrianJumlah = 0;

const unsigned long JEDA_TELEGRAM    = 250;    // jeda antar akses HTTPS
const unsigned long INTERVAL_POLLING = 1000;   // cek pesan masuk tiap 1 detik
unsigned long tTelegramTerakhir = 0;
unsigned long tPolling          = 0;

// ==========================================
// MENUNGGU KONFIRMASI DARI MEGA
// Satu pesan balasan saja: setelah Mega membalas ACK (atau timeout).
// ==========================================
const unsigned long TIMEOUT_ACK = 5000;
unsigned long tungguACK[CMD_JUMLAH] = {0, 0, 0, 0};   // 0 = tidak menunggu
float setpointDikirim = 0;
int   waktuDikirim    = 0;
const char* const NAMA_PERINTAH[CMD_JUMLAH] = {
  "Setpoint suhu", "Waktu perebusan", "STOP", "RESET"
};

static void antrikanPesan(const String& teks, bool menu) {
  if (antrianJumlah >= ANTRIAN_MAKS) {
    Serial.println("Antrian Telegram penuh, pesan dibuang.");
    return;
  }
  int ekor = (antrianKepala + antrianJumlah) % ANTRIAN_MAKS;
  antrian[ekor].teks = teks;
  antrian[ekor].menu = menu;
  antrianJumlah++;
}

static void kirimDariAntrian() {
  PesanAntrian& p = antrian[antrianKepala];
  if (p.menu) {
    String keyboardJson = "[[\"Set Suhu\"], [\"Set Waktu\"], [\"Status Sistem\"], [\"Mulai Proses\"]]";
    bot.sendMessageWithReplyKeyboard(CHAT_ID, p.teks, "", keyboardJson, true, false);
  } else {
    bot.sendMessage(CHAT_ID, p.teks, "");
  }
  p.teks = "";
  antrianKepala = (antrianKepala + 1) % ANTRIAN_MAKS;
  antrianJumlah--;
}

void inisialisasiTelegram() {
  client.setInsecure();
}

void kirimTelegram(String pesan) {
  if (WiFi.status() != WL_CONNECTED) return;
  antrikanPesan(pesan, false);
}

void tampilkanMenuBawah() {
  antrikanPesan("Menu Kontrol Perebusan aktif.\nSilakan pilih menu di bawah:", true);
}

// Dipanggil dari loop(): kirim satu pesan antrian, atau cek pesan masuk
void prosesTelegram() {
  if (WiFi.status() != WL_CONNECTED) return;

  unsigned long now = millis();
  if (now - tTelegramTerakhir < JEDA_TELEGRAM) return;

  if (antrianJumlah > 0) {
    kirimDariAntrian();
    tTelegramTerakhir = millis();
    return;
  }

  if (now - tPolling >= INTERVAL_POLLING) {
    tPolling = now;
    bool adaPesan = bacaTelegram();
    tTelegramTerakhir = millis();
    if (adaPesan) tPolling = now - INTERVAL_POLLING;   // cek lagi segera setelah jeda
  }
}

bool bacaTelegram() {
  int jumlahPesan = bot.getUpdates(bot.last_message_received + 1);
  for (int i = 0; i < jumlahPesan; i++) {
    String chat_id = bot.messages[i].chat_id;
    String teks    = bot.messages[i].text;
    if (chat_id != CHAT_ID) continue;
    teks.trim();
    prosesPerintahTelegram(teks);
  }
  return jumlahPesan > 0;
}

static void tandaiMenunggu(KodePerintah kode) {
  tungguACK[kode] = millis();
  if (tungguACK[kode] == 0) tungguACK[kode] = 1;
}

void konfirmasiACK(KodePerintah kode) {
  bool menunggu = (tungguACK[kode] != 0);
  tungguACK[kode] = 0;

  switch (kode) {
    case CMD_SETPOINT:
      if (menunggu) kirimTelegram("Setpoint suhu diterima Arduino Mega: " + String(setpointDikirim, 2) + " °C");
      else          kirimTelegram("Setpoint suhu diterima Arduino Mega.");
      break;
    case CMD_TIME:
      if (menunggu) kirimTelegram("Waktu perebusan diterima Arduino Mega: " + String(waktuDikirim) + " menit");
      else          kirimTelegram("Waktu perebusan diterima Arduino Mega.");
      break;
    case CMD_STOP:
      kirimTelegram("Perintah STOP diterima Arduino Mega.");
      break;
    case CMD_RESET:
      kirimTelegram("Sistem berhasil di-reset ke WAITING.");
      break;
    default:
      break;
  }
}

void periksaTimeoutACK() {
  unsigned long now = millis();
  for (int k = 0; k < CMD_JUMLAH; k++) {
    if (tungguACK[k] != 0 && now - tungguACK[k] >= TIMEOUT_ACK) {
      tungguACK[k] = 0;
      kirimTelegram(String("Perintah ") + NAMA_PERINTAH[k] + " belum dikonfirmasi Arduino Mega.\n"
                    "Kemungkinan nilai di luar rentang atau Mega tidak terhubung.\n"
                    "Detail ada di Serial Monitor Mega.");
    }
  }
}

void prosesPerintahTelegram(String teks) {
  // Tangkap input dari Reply Keyboard (Bar Bawah)
  if (teks == "/start" || teks == "/help" || teks == "/menu") {
    tampilkanMenuBawah();
    return;
  }

  if (teks == "Set Suhu") {
    kirimTelegram("Silakan ketik nominal suhunya dengan awalan slash.\nContoh: /setpoint 90");
    return;
  }

  if (teks == "Set Waktu") {
    kirimTelegram("Silakan ketik durasinya dengan awalan slash.\nContoh: /time 30");
    return;
  }

  if (teks == "Status Sistem" || teks == "/status") {
    MegaSerial.println("CMD,STATUS");
    String pesan = "STATUS MONITORING\n\n";
    pesan += "State: " + statusProses + "\n";
    if (dataTersedia) {
      pesan += "Suhu: " + String(suhu, 2) + " °C\n";
      pesan += "Setpoint: " + String(setpointSuhu, 2) + " °C\n";
      pesan += "Galat: " + String(errorSuhu, 2) + " °C\n";
      pesan += "Tanggal: " + tanggal + "\n";
      pesan += "Waktu: " + waktu + "\n";
      pesan += "Sisa waktu: " + formatWaktu(sisaDetik);
    } else {
      pesan += "Belum menerima data sensor.";
    }
    kirimTelegram(pesan);
    return;
  }

  if (teks == "Mulai Proses") {
    kirimTelegram("Sistem akan otomatis berjalan (RUNNING) saat setpoint suhu dan waktu sudah diatur, serta sensor siap.");
    return;
  }

  // --- PERINTAH BAWAAN ---
  // Balasan ke pengguna hanya SATU: setelah Mega mengirim ACK (lihat konfirmasiACK)
  if (teks.startsWith("/setpoint")) {
    int sp = teks.indexOf(' ');
    if (sp == -1) { kirimTelegram("Format: /setpoint 90"); return; }
    float nilai = teks.substring(sp + 1).toFloat();
    if (nilai <= 0 || nilai > 150) {
      kirimTelegram("Setpoint tidak valid! 1-150 °C.");
      return;
    }
    MegaSerial.print("CMD,SETPOINT,");
    MegaSerial.println(nilai, 2);
    setpointDikirim = nilai;
    tandaiMenunggu(CMD_SETPOINT);
  }
  else if (teks.startsWith("/time")) {
    int sp = teks.indexOf(' ');
    if (sp == -1) { kirimTelegram("Format: /time 30"); return; }
    int nilai = teks.substring(sp + 1).toInt();
    if (nilai < 1 || nilai > 1440) {
      kirimTelegram("Waktu tidak valid! 1-1440 menit.");
      return;
    }
    MegaSerial.print("CMD,TIME,");
    MegaSerial.println(nilai);
    waktuDikirim = nilai;
    tandaiMenunggu(CMD_TIME);
  }
  else if (teks == "/stop") {
    MegaSerial.println("CMD,STOP");
    tandaiMenunggu(CMD_STOP);
  }
  else if (teks == "/reset") {
    MegaSerial.println("CMD,RESET");
    notifStarted = notifT90 = notifFinished = false;
    tandaiMenunggu(CMD_RESET);
  }
}

void kirimMonitoring() {
  String pesan = "🌿 *MONITORING PEREBUSAN*\n";
  pesan += "━━━━━━━━━━━━━━━\n";
  pesan += "🌡 Suhu     : " + String(suhu, 2) + " °C\n";
  pesan += "🎯 Setpoint : " + String(setpointSuhu, 2) + " °C\n";
  pesan += "📉 Galat    : " + String(errorSuhu, 2) + " °C\n";
  pesan += "📌 Status   : " + statusProses + "\n";
  pesan += "⏳ Sisa     : " + formatWaktu(sisaDetik) + "\n";
  pesan += "━━━━━━━━━━━━━━━\n";
  pesan += "🕒 " + tanggal + "  " + waktu;
  kirimTelegram(pesan);
}
