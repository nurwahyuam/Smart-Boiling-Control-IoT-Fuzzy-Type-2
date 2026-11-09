#include "control.h"
#include "config.h"
#include "types.h"
#include "fuzzy.h"
#include <Servo.h>

extern Servo servoValve;
extern uint8_t bacaFault();
extern void clearFault();
extern float bacaSuhu();

void initControl() {
  servoValve.attach(PIN_SERVO);
  servoValve.write(0);

  pinMode(PIN_SOLENOID, OUTPUT);
  digitalWrite(PIN_SOLENOID, LOW);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
}

void bunyikanBuzzer(int kali) {
  for (int i = 0; i < kali; i++) {
    digitalWrite(PIN_BUZZER, HIGH); delay(300);
    digitalWrite(PIN_BUZZER, LOW);  delay(300);
  }
}

// =====================================================
// SIKLUS KENDALI IT2-FL
// =====================================================
void siklusKendali() {
  uint8_t fault = bacaFault();
  if (fault) {
    clearFault();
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
    servoValve.write(0);
    servoPos = 0;
    return;
  }

  if (!wtAktif) {
    servoValve.write(90);
    servoPos = 90;
    return;
  }

  galatSuhu  = setpointSuhu - suhuAktual;
  deltaError = galatSuhu - suhuSebelumnya;
  suhuSebelumnya = galatSuhu;

  float wMenit = (millis() - waktuMulaiHerbal) / 60000.0;
  float sudut = hitungIT2FL(galatSuhu, deltaError, wMenit);
  if (sudut < 0)  sudut = 0;
  if (sudut > 90) sudut = 90;
  servoValve.write((int)sudut);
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
  digitalWrite(PIN_SOLENOID, HIGH);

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
    servoValve.write(0);
    servoPos = 0;
    digitalWrite(PIN_SOLENOID, LOW);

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
  servoValve.write(0);
  digitalWrite(PIN_SOLENOID, LOW);
}

void hentikanSistem() {
  state = STOPPED;
  servoValve.write(0);
  servoPos = 0;
  digitalWrite(PIN_SOLENOID, LOW);
}