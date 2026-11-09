#include "sensors.h"
#include "config.h"
#include <Adafruit_MAX31865.h>
#include <RTClib.h>
#include <Servo.h>
#include <Wire.h>

// Instance hardware
Adafruit_MAX31865 rtd(PIN_MAX_CS, PIN_MAX_MOSI, PIN_MAX_MISO, PIN_MAX_SCK);
RTC_DS3231 rtc;
bool rtcReady = false;

// Servo harus dideklarasikan di sini atau di control,
// tapi attach/unattach di control. Kita ekspos via fungsi.
extern Servo servoValve;

void initSensors() {
  rtd.begin(MAX31865_3WIRE);
  Wire.begin();

  if (rtc.begin()) {
    rtcReady = true;
    if (rtc.lostPower()) rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  } else {
    rtcReady = false;
  }
}

float bacaSuhu() {
  return rtd.temperature(RNOMINAL, RREF);
}

bool bacaRTC(char* tanggal, char* waktu) {
  if (!rtcReady) {
    strcpy(tanggal, "NO_RTC");
    strcpy(waktu, "NO_RTC");
    return false;
  }
  DateTime now = rtc.now();
  snprintf(tanggal, 11, "%02d-%02d-%04d",
           now.day(), now.month(), now.year());
  snprintf(waktu, 9, "%02d:%02d:%02d",
           now.hour(), now.minute(), now.second());
  return true;
}

uint8_t bacaFault() {
  return rtd.readFault();
}

void clearFault() {
  rtd.clearFault();
}

// =====================================================
// CEK KOMPONEN
// =====================================================
void cekSemuaKomponen() {
  Serial.println(F("\n========================================"));
  Serial.println(F("   CEK KESIAPAN KOMPONEN"));
  Serial.println(F("========================================"));

  cekMAX31865();
  cekRTC();
  cekServo();
  cekRelay();
  cekBuzzer();
  komponen.lcd_ok = true;

  int okCount = 0, total = 6;
  if (komponen.max31865_ok) okCount++;
  if (komponen.pt100_ok)    okCount++;
  if (komponen.rtc_ok)      okCount++;
  if (komponen.servo_ok)    okCount++;
  if (komponen.relay_ok)    okCount++;
  if (komponen.buzzer_ok)   okCount++;

  Serial.println(F("----------------------------------------"));
  Serial.print(F("HASIL: "));
  Serial.print(okCount); Serial.print('/'); Serial.print(total);
  Serial.println(okCount == total ? F(" -> SEMUA SIAP") : F(" -> ADA YANG GAGAL"));
  Serial.println(F("========================================\n"));
}

void cekMAX31865() {
  Serial.print(F("[1] MAX31865 + PT100 ... "));

  uint8_t fault = rtd.readFault();
  if (fault) {
    komponen.max31865_ok = false;
    komponen.pt100_ok = false;
    komponen.max31865_fault = fault;
    rtd.clearFault();
    Serial.print(F("GAGAL (fault=0x"));
    Serial.print(fault, HEX);
    Serial.println(F(")"));
    Serial.println(F("    -> Cek kabel SPI (CS=53, MOSI=51, MISO=50, SCK=52)"));
    Serial.println(F("    -> Cek jumper 3-wire di modul MAX31865"));
    Serial.println(F("    -> Cek RREF (430 atau 4300 sesuai jumper)"));
    return;
  }

  komponen.max31865_ok = true;
  float t = rtd.temperature(RNOMINAL, RREF);
  komponen.pt100_suhu = t;
  Serial.print(F("OK, suhu = "));
  Serial.print(t, 2);
  Serial.println(F(" C"));

  if (t < -50 || t > 150) {
    komponen.pt100_ok = false;
    Serial.println(F("    -> PERINGATAN: suhu di luar range wajar (-50..150)"));
    Serial.println(F("    -> Cek RNOMINAL (harus 100 untuk PT100)"));
    Serial.println(F("    -> Cek RREF sesuai jumper modul"));
  } else {
    komponen.pt100_ok = true;
  }
}

void cekRTC() {
  Serial.print(F("[2] RTC DS3231 ... "));

  if (!rtcReady) {
    komponen.rtc_ok = false;
    strcpy(komponen.rtc_info, "Tidak ada");
    Serial.println(F("GAGAL (tidak terdeteksi)"));
    Serial.println(F("    -> Cek kabel SDA=20, SCL=21, VCC=5V, GND"));
    Serial.println(F("    -> Jalankan I2C Scanner, cari alamat 0x68"));
    return;
  }

  if (rtc.lostPower()) {
    komponen.rtc_ok = false;
    strcpy(komponen.rtc_info, "Lost power");
    Serial.println(F("GAGAL (lost power / baterai habis)"));
    Serial.println(F("    -> Ganti baterai CR2032 di modul RTC"));
    return;
  }

  DateTime now = rtc.now();
  komponen.rtc_ok = true;
  snprintf(komponen.rtc_info, sizeof(komponen.rtc_info),
           "%02d-%02d-%02d %02d:%02d:%02d",
           now.day(), now.month(), now.year() % 100,
           now.hour(), now.minute(), now.second());

  Serial.print(F("OK, waktu = "));
  Serial.println(komponen.rtc_info);
}

void cekServo() {
  Serial.print(F("[3] Servo Valve ... "));
  servoValve.write(45); delay(400);
  servoValve.write(0);  delay(400);
  komponen.servo_ok = true;
  Serial.println(F("OK (uji gerak 0-45-0)"));
}

void cekRelay() {
  Serial.print(F("[4] Relay Solenoid ... "));
  digitalWrite(PIN_SOLENOID, HIGH); delay(300);
  digitalWrite(PIN_SOLENOID, LOW);  delay(300);
  komponen.relay_ok = true;
  Serial.println(F("OK (uji klik ON-OFF)"));
}

void cekBuzzer() {
  Serial.print(F("[5] Buzzer ... "));
  digitalWrite(PIN_BUZZER, HIGH); delay(200);
  digitalWrite(PIN_BUZZER, LOW);  delay(200);
  komponen.buzzer_ok = true;
  Serial.println(F("OK (uji bunyi singkat)"));
}

String statusKomponenCSV() {
  String s = "COMPONENT,";
  s += komponen.max31865_ok ? "1" : "0"; s += ",";
  s += komponen.pt100_ok ? "1" : "0";    s += ",";
  s += String(komponen.pt100_suhu, 1);   s += ",";
  s += komponen.rtc_ok ? "1" : "0";      s += ",";
  s += String(komponen.rtc_info);         s += ",";
  s += komponen.servo_ok ? "1" : "0";    s += ",";
  s += komponen.relay_ok ? "1" : "0";    s += ",";
  s += komponen.buzzer_ok ? "1" : "0";
  return s;
}