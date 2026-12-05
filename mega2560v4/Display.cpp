#include "display.h"
#include "config.h"
#include "types.h"
#include <LiquidCrystal_I2C.h>
#include <RTClib.h>

// rtc diakses dari sensors.cpp — perlu deklarasi extern
extern RTC_DS3231 rtc;
extern bool rtcReady;

static LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLS, LCD_ROWS);

void initDisplay() {
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print(F("|  SMART BOIL  |"));
  lcd.setCursor(0, 1); lcd.print(F("|  Booting...  |"));
  delay(1000);
}

void tampilLCD() {
  static unsigned long lastSwitch = 0;
  static bool showClock = false;

  if (millis() - lastSwitch >= SWITCH_LCD_MS) {
    lastSwitch = millis();
    showClock = !showClock;
    lcd.clear();
  }

  if (showClock) {
    // === Layar 2: Waktu RTC ===
    if (rtcReady) {
      DateTime now = rtc.now();
      char b0[17];
      char b1[17];
      snprintf(b0, sizeof(b0), "|  %02d-%02d-%04d  |",
               now.day(), now.month(), now.year());
      snprintf(b1, sizeof(b1), "|   %02d:%02d:%02d   |",
               now.hour(), now.minute(), now.second());
      lcd.setCursor(0, 0); lcd.print(b0);
      lcd.setCursor(0, 1); lcd.print(b1);
    } else {
      lcd.setCursor(0, 0); lcd.print(F("RTC GAGAL       "));
      lcd.setCursor(0, 1); lcd.print(F("Cek SDA/SCL     "));
    }
  } else {
    // === Layar 1: Data Proses ===
    lcd.setCursor(0, 0);
    lcd.print(F("|T:"));
    lcd.print(round(suhuAktual * 100.0) / 100.0, 2);
    lcd.print(F("C SP:"));
    lcd.print(setpointSuhu, 0);
    lcd.print(F("|"));

    unsigned long sisa = 0;
    if (state == RUNNING && wtAktif && millis() - waktuMulaiHerbal < durasiPerebusan) {
      sisa = (durasiPerebusan - (millis() - waktuMulaiHerbal)) / 1000;
    }

    lcd.setCursor(0, 1);
    lcd.print(F("| s:"));
    if (sisa > 0) {
      char buf[6];
      snprintf(buf, sizeof(buf), "%02lu:%02lu", sisa / 60, sisa % 60);
      lcd.print(buf);
    } else {
      lcd.print(F("--:--"));
    }
    lcd.print(' ');
    lcd.print(namaStateSingkat());
    lcd.print(F(" |"));
  }
}