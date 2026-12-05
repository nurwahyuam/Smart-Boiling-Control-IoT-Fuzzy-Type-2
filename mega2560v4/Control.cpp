#include "control.h"
#include "config.h"
#include "types.h"
#include "fuzzy.h"
#include <Servo.h>

extern Servo servoValve;
extern uint8_t bacaFault();
extern void clearFault();
extern float bacaSuhu();

// Konversi bukaan logika (0 = tutup, 90 = buka penuh) ke sudut servo
// sesuai kalibrasi SERVO_TUTUP / SERVO_BUKA di Config.h
void setKatup(float bukaan) {
  if (bukaan < 0)  bukaan = 0;
  if (bukaan > 90) bukaan = 90;
  float sudut = SERVO_TUTUP + (SERVO_BUKA - SERVO_TUTUP) * (bukaan / 90.0);
  servoValve.write((int)(sudut + 0.5));
}

void initControl() {
  servoValve.attach(PIN_SERVO);
  setKatup(0);   // katup tertutup

  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, HIGH);   // buzzer aktif-LOW: HIGH = diam
}

void bunyikanBuzzer(int kali) {
  for (int i = 0; i < kali; i++) {
    digitalWrite(PIN_BUZZER, LOW);  delay(300);   // bunyi
    digitalWrite(PIN_BUZZER, HIGH); delay(300);   // diam
  }
}

// =====================================================
// SIKLUS KENDALI IT2-FL
// =====================================================
void siklusKendali() {
  uint8_t fault = bacaFault();
  if (fault) {
    clearFault();
    // Sensor error: servo dibiarkan di posisi terakhir, proses tetap berjalan
    Serial1.print("SENSOR_ERROR,");
    Serial1.println(fault, HEX);
    Serial.print(F("SENSOR_ERROR 0x")); Serial.println(fault, HEX);
    return;
  }
  suhuAktual = bacaSuhu();

  if (!wtAktif && state == RUNNING && suhuAktual >= SUHU_PEMICU) {
    wtAktif = true;
    wtMulai = millis();
    waktuMulaiHerbal = millis();
    float t90 = (waktuMulaiHerbal - waktuMulaiProses) / 1000.0;
    Serial1.print("EVENT,T90,");
    Serial1.println(t90, 1);
    Serial.print(F("T90 tercapai: ")); Serial.print(t90, 1); Serial.println(F(" detik"));
  }

  if (state != RUNNING) {
    setKatup(0);
    servoPos = 0;
    return;
  }

  if (!wtAktif) {
    setKatup(90);
    servoPos = 90;
    return;
  }

  galatSuhu  = setpointSuhu - suhuAktual;
  deltaError = galatSuhu - suhuSebelumnya;
  suhuSebelumnya = galatSuhu;

  float wMenit = (millis() - waktuMulaiHerbal) / 60000.0;
  // Keluaran fuzzy sudah dalam skala bukaan (KELUARAN_KECIL .. KELUARAN_BESAR)
  float sudut = hitungIT2FL(galatSuhu, deltaError, wMenit);
  setKatup(sudut);
  servoPos = sudut;

  Serial.print(F("e=")); Serial.print(galatSuhu, 2);
  Serial.print(F(" d=")); Serial.print(deltaError, 2);
  Serial.print(F(" w=")); Serial.print(wMenit, 2);
  Serial.print(F(" u=")); Serial.println(sudut, 2);

  Serial1.print("CTRL,");
  Serial1.print(galatSuhu, 2); Serial1.print(",");
  Serial1.print(deltaError, 2); Serial1.print(",");
  Serial1.print(wMenit, 2); Serial1.print(",");
  Serial1.println(sudut, 2);
}

// =====================================================
// KESIAPAN
// =====================================================
void periksaKesiapan() {
  if (state != WAITING || !setpointDiterima || !waktuDiterima) return;

  if (!komponen.max31865_ok || !komponen.pt100_ok) {
    Serial1.println("ERR,KOMPONEN_TIDAK_SIAP_MAX31865");
    Serial.println(F("TIDAK BISA MULAI: MAX31865/PT100 gagal"));
    return;
  }

  if (!komponen.rtc_ok) {
    Serial1.println("ERR,KOMPONEN_TIDAK_SIAP_RTC");
    Serial.println(F("TIDAK BISA MULAI: RTC gagal"));
    return;
  }

  durasiPerebusan   = (unsigned long)setpointWaktu * 60UL * 1000UL;
  waktuMulaiProses  = millis();
  wtAktif           = false;
  state             = RUNNING;

  Serial1.println("EVENT,STARTED");
  Serial1.println("STATE,RUNNING");
  Serial.println(F("PEREBUSAN DIMULAI (fase pemanasan)"));
}

// =====================================================
// CEK WAKTU PEREBUSAN
// =====================================================
void periksaWaktuPerebusan() {
  if (state == RUNNING && wtAktif &&
      (millis() - waktuMulaiHerbal) >= durasiPerebusan) {

    state = FINISHED;
    setKatup(0);
    servoPos = 0;

    float tTotal = (millis() - waktuMulaiProses) / 1000.0;
    float wAkhir = (millis() - waktuMulaiHerbal) / 1000.0;

    bunyikanBuzzer(3);

    Serial1.print("EVENT,FINISHED,");
    Serial1.print(tTotal, 1); Serial1.print(",");
    Serial1.println(wAkhir, 1);
    Serial1.println("STATE,FINISHED");
    Serial.println(F("PEREBUSAN SELESAI"));
  }
}

// =====================================================
// RESET & STOP
// =====================================================
void resetSistem() {
  state = WAITING;
  setpointSuhu = 0; setpointWaktu = 0;
  setpointDiterima = false; waktuDiterima = false;
  waktuMulaiProses = 0; waktuMulaiHerbal = 0; durasiPerebusan = 0;
  wtAktif = false;
  suhuSebelumnya = 0; deltaError = 0;
  servoPos = 0;
  setKatup(0);
}

void hentikanSistem() {
  state = STOPPED;
  setKatup(0);
  servoPos = 0;
}