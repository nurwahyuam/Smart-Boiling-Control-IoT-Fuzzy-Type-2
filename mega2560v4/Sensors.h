#ifndef SENSORS_H
#define SENSORS_H

#include <Arduino.h>
#include "types.h"

void initSensors();
void cekSemuaKomponen();
void cekMAX31865();
void cekRTC();
void cekServo();
void cekRelay();
void cekBuzzer();

float bacaSuhu();
bool  bacaRTC(char* tanggal, char* waktu);
String statusKomponenCSV();

extern bool rtcReady;

#endif