#include "communication.h"
#include "config.h"
#include "types.h"
#include "sensors.h"
#include "control.h"
#include <RTClib.h>

extern uint8_t bacaFault();
extern void clearFault();
extern float bacaSuhu();
extern bool bacaRTC(char* tanggal, char* waktu);
extern RTC_DS3231 rtc;
extern bool rtcReady;

// =====================================================
// KIRIM DATA MENTAH
// =====================================================
void bacaDanKirimData() {
  uint8_t fault = bacaFault();
  if (fault) { clearFault(); return; }
  suhuAktual = bacaSuhu();

  char tanggal[11];
  char waktu[9];
  bacaRTC(tanggal, waktu);

  float tProses = 0;
  if (state == RUNNING || state == FINISHED) {
    tProses = (millis() - waktuMulaiProses) / 1000.0;
  }

  float wDetik = 0;
  if (wtAktif) wDetik = (millis() - waktuMulaiHerbal) / 1000.0;

  unsigned long sisaDetik = 0;
  if (state == RUNNING && wtAktif) {
    unsigned long elapsed = millis() - waktuMulaiHerbal;
    if (elapsed < durasiPerebusan) sisaDetik = (durasiPerebusan - elapsed) / 1000;
  }

  float galat = setpointDiterima ? (setpointSuhu - suhuAktual) : 0;

  Serial1.print("DATA,");
  Serial1.print(suhuAktual, 2);    Serial1.print(",");
  Serial1.print(galat, 2);         Serial1.print(",");
  Serial1.print(setpointSuhu, 2);  Serial1.print(",");
  Serial1.print(deltaError, 2);    Serial1.print(",");
  Serial1.print(tProses, 1);       Serial1.print(",");
  Serial1.print(wDetik, 1);        Serial1.print(",");
  Serial1.print(namaState());      Serial1.print(",");
  Serial1.print(sisaDetik);        Serial1.print(",");
  Serial1.print(servoPos, 2);      Serial1.print(",");
  Serial1.print(tanggal);          Serial1.print(",");
  Serial1.println(waktu);
}

// =====================================================
// BACA PERINTAH DARI ESP32
// =====================================================
void bacaPerintahESP32() {
  while (Serial1.available()) {
    char c = Serial1.read();
    if (c == '\n') {
      pesanMasuk.trim();
      if (pesanMasuk.length() > 0) prosesPerintah(pesanMasuk);
      pesanMasuk = "";
    } else if (c != '\r' && pesanMasuk.length() < BUFFER_PESAN) {
      pesanMasuk += c;
    }
  }
}

// =====================================================
// PROSES PERINTAH
// =====================================================
void prosesPerintah(String perintah) {
  Serial.print(F("Perintah: ")); Serial.println(perintah);

  if (perintah.startsWith("CMD,SETPOINT,")) {
    float nilai = perintah.substring(13).toFloat();
    if (nilai >= SETPOINT_SUHU_MIN && nilai <= SETPOINT_SUHU_MAX) {
      setpointSuhu = nilai;
      setpointDiterima = true;
      Serial1.println("ACK,SETPOINT");
      periksaKesiapan();
    } else {
      Serial1.println("ERR,INVALID_SETPOINT");
    }
  }
  else if (perintah.startsWith("CMD,TIME,")) {
    int nilai = perintah.substring(9).toInt();
    if (nilai >= SETPOINT_WAKTU_MIN && nilai <= SETPOINT_WAKTU_MAX) {
      setpointWaktu = nilai;
      waktuDiterima = true;
      Serial1.println("ACK,TIME");
      periksaKesiapan();
    } else {
      Serial1.println("ERR,INVALID_TIME");
    }
  }
  else if (perintah.startsWith("CMD,SETRTC,")) {
    // Format: CMD,SETRTC,YYYY,MM,DD,HH,MM,SS (waktu lokal WIB dari ESP32/NTP)
    int th, bl, tg, jm, mn, dt;
    int n = sscanf(perintah.c_str() + 11, "%d,%d,%d,%d,%d,%d", &th, &bl, &tg, &jm, &mn, &dt);
    if (!rtcReady) {
      Serial1.println("ERR,RTC_NOT_READY");
    } else if (n == 6 && th >= 2024 && th <= 2099 && bl >= 1 && bl <= 12 &&
               tg >= 1 && tg <= 31 && jm >= 0 && jm <= 23 &&
               mn >= 0 && mn <= 59 && dt >= 0 && dt <= 59) {
      rtc.adjust(DateTime(th, bl, tg, jm, mn, dt));
      komponen.rtc_ok = true;
      Serial1.println("ACK,SETRTC");
      Serial.println(F("RTC disinkronkan dari ESP32"));
      periksaKesiapan();
    } else {
      Serial1.println("ERR,INVALID_SETRTC");
    }
  }
  else if (perintah == "CMD,STATUS") {
    Serial1.print("STATE,"); Serial1.println(namaState());
  }
  else if (perintah == "CMD,CEK") {
    cekSemuaKomponen();
    Serial1.println(statusKomponenCSV());
    Serial1.println("ACK,CEK");
  }
  else if (perintah == "CMD,STOP") {
    hentikanSistem();
    Serial1.println("ACK,STOP");
    Serial1.println("STATE,STOPPED");
  }
  else if (perintah == "CMD,RESET") {
    resetSistem();
    Serial1.println("ACK,RESET");
    Serial1.println("STATE,WAITING");
  }
  else {
    Serial1.println("ERR,UNKNOWN_COMMAND");
  }
}

// =====================================================
// KIRIM STATUS AWAL SAAT BOOT
// =====================================================
void kirimStatusAwal() {
  Serial1.println("EVENT,MEGA_READY");
  Serial1.println("REQ,RTC_SYNC");
  Serial1.println("STATE,WAITING");
  Serial1.println(statusKomponenCSV());
}