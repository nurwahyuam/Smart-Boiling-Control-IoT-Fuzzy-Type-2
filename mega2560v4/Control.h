#ifndef CONTROL_H
#define CONTROL_H

#include <Arduino.h>

void initControl();
void siklusKendali();
void periksaWaktuPerebusan();
void periksaKesiapan();
void resetSistem();
void hentikanSistem();
void bunyikanBuzzer(int kali);
void setKatup(float bukaan);   // bukaan logika 0 (tutup) .. 90 (buka penuh)

#endif