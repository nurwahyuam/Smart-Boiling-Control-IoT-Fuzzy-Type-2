#ifndef FUZZY_H
#define FUZZY_H

#include <Arduino.h>

struct Interval { float lmf; float umf; };

// Fungsi utama
float hitungIT2FL(float e, float d, float w);

#endif