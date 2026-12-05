#include <Arduino.h>
#include <Servo.h>

#include "config.h"
#include "types.h"
#include "fuzzy.h"
#include "sensors.h"
#include "display.h"
#include "control.h"
#include "communication.h"

// =====================================================
// DEFINISI GLOBAL STATE
// =====================================================
ComponentStatus komponen;
SystemState state = WAITING;

float setpointSuhu  = 90.0;
int   setpointWaktu = 0;
bool  setpointDiterima = false;
bool  waktuDiterima    = false;

unsigned long waktuMulaiProses = 0;
unsigned long waktuMulaiHerbal = 0;
unsigned long durasiPerebusan  = 0;

bool  wtAktif         = false;
unsigned long wtMulai = 0;

unsigned long timerKendali   = 0;
unsigned long timerKirimData = 0;
unsigned long timerLCD       = 0;

float suhuAktual    = 0.0;
float suhuSebelumnya = 0.0;
float galatSuhu     = 0.0;
float deltaError    = 0.0;
float servoPos      = 0.0;

String pesanMasuk = "";

// Servo objek global (dipakai sensors.cpp & control.cpp)
Servo servoValve;

// =====================================================
// HELPER NAMA STATE
// =====================================================
String namaState() {
  switch (state) {
    case WAITING:  return "WAITING";
    case RUNNING:  return "RUNNING";
    case FINISHED: return "FINISHED";
    case STOPPED:  return "STOPPED";
    default:       return "UNKNOWN";
  }
}

String namaStateSingkat() {
  switch (state) {
    case WAITING:  return "WAIT";
    case RUNNING:  return "RUN ";
    case FINISHED: return "FIN ";
    case STOPPED:  return "STOP";
    default:       return "?";
  }
}

// =====================================================
// SETUP
// =====================================================
void setup() {
  Serial.begin(9600);
  Serial1.begin(9600);

  initDisplay();
  initSensors();
  initControl();

  cekSemuaKomponen();

  Serial.println(F("SMART BOILING - SIAP"));
  kirimStatusAwal();

  tampilLCD();
}

// =====================================================
// LOOP
// =====================================================
void loop() {
  bacaPerintahESP32();

  if (millis() - timerKendali >= INTERVAL_KENDALI) {
    timerKendali = millis();
    siklusKendali();
  }

  if (millis() - timerKirimData >= INTERVAL_KIRIM) {
    timerKirimData = millis();
    bacaDanKirimData();
  }

  if (millis() - timerLCD >= INTERVAL_LCD) {
    timerLCD = millis();
    tampilLCD();
  }

  periksaWaktuPerebusan();
}