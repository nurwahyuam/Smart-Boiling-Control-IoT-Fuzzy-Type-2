#ifndef TYPES_H
#define TYPES_H

#include <Arduino.h>

// =====================================================
// STATUS KOMPONEN
// =====================================================
struct ComponentStatus {
  bool max31865_ok = false;
  bool pt100_ok    = false;
  bool rtc_ok      = false;
  bool servo_ok    = false;
  bool relay_ok    = false;
  bool buzzer_ok   = false;
  bool lcd_ok      = false;

  float pt100_suhu = 0;
  uint8_t max31865_fault = 0;
  char rtc_info[24] = "";
};

// =====================================================
// STATE SISTEM
// =====================================================
enum SystemState { WAITING, RUNNING, FINISHED, STOPPED };

// =====================================================
// GLOBAL STATE (dideklarasikan extern, definisi di .ino)
// =====================================================
extern ComponentStatus komponen;
extern SystemState state;

extern float setpointSuhu;
extern int   setpointWaktu;
extern bool  setpointDiterima;
extern bool  waktuDiterima;

extern unsigned long waktuMulaiProses;
extern unsigned long waktuMulaiHerbal;
extern unsigned long durasiPerebusan;

extern bool  wtAktif;
extern unsigned long wtMulai;

extern unsigned long timerKendali;
extern unsigned long timerKirimData;
extern unsigned long timerLCD;

extern float suhuAktual;
extern float suhuSebelumnya;
extern float galatSuhu;
extern float deltaError;
extern float servoPos;

extern String pesanMasuk;

// =====================================================
// Helper nama state
// =====================================================
String namaState();
String namaStateSingkat();

#endif