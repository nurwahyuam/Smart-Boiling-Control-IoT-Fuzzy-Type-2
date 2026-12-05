#include "fuzzy.h"
#include "config.h"

// =====================================================
// FUZZIFIKASI
// =====================================================
// Fungsi bantu (nilai keanggotaan 0..1)
static float rampNaik(float x, float a, float b) {    // 0 di x<=a, 1 di x>=b
  if (x <= a) return 0;
  if (x >= b) return 1;
  return (x - a) / (b - a);
}

static float rampTurun(float x, float a, float b) {   // 1 di x<=a, 0 di x>=b
  if (x <= a) return 1;
  if (x >= b) return 0;
  return (b - x) / (b - a);
}

static float segitiga(float x, float a, float m, float b) {
  if (x <= a || x >= b) return 0;
  return (x <= m) ? (x - a) / (m - a) : (b - x) / (b - m);
}

// ---- Galat (e = setpoint - suhu), rentang diperketat untuk fase tahan ----
static Interval fuzzGalatNegatif(float e) {
  Interval r;
  r.umf = rampTurun(e, -2, 1);
  r.lmf = rampTurun(e, -3, -1);
  return r;
}

static Interval fuzzGalatNol(float e) {
  Interval r;
  r.umf = segitiga(e, -4, 0, 4);
  r.lmf = segitiga(e, -1.5, 0, 1.5);
  return r;
}

static Interval fuzzGalatPositif(float e) {
  Interval r;
  r.umf = rampNaik(e, -1, 4);
  r.lmf = rampNaik(e, 1, 5);
  return r;
}

// ---- Delta galat (per siklus 10 detik), sesuai data nyata -1,9 .. +1,4 ----
static Interval fuzzDeltaTurun(float d) {
  Interval r;
  r.umf = rampTurun(d, -1.5, 0.5);
  r.lmf = rampTurun(d, -2.5, -0.5);
  return r;
}

static Interval fuzzDeltaTetap(float d) {
  Interval r;
  r.umf = segitiga(d, -2, 0, 2);
  r.lmf = segitiga(d, -0.8, 0, 0.8);
  return r;
}

static Interval fuzzDeltaNaik(float d) {
  Interval r;
  r.umf = rampNaik(d, -0.5, 1.5);
  r.lmf = rampNaik(d, 0.5, 2.5);
  return r;
}

static Interval fuzzWaktuAwal(float w) {
  Interval r = {0, 0};
  if (w <= 0) r.umf = 1;
  else if (w < 9) r.umf = (9 - w) / 9.0;
  if (w <= 0) r.lmf = 1;
  else if (w < 6) r.lmf = (6 - w) / 6.0;
  if (r.lmf < 0) r.lmf = 0;
  return r;
}

static Interval fuzzWaktuPertengahan(float w) {
  Interval r = {0, 0};
  if (w >= 1 && w <= 7.5) r.umf = (w - 1) / 6.5;
  else if (w > 7.5 && w <= 14) r.umf = (14 - w) / 6.5;
  if (w >= 4 && w <= 7.5) r.lmf = (w - 4) / 3.5;
  else if (w > 7.5 && w <= 11) r.lmf = (11 - w) / 3.5;
  if (r.lmf < 0) r.lmf = 0;
  return r;
}

static Interval fuzzWaktuAkhir(float w) {
  Interval r = {0, 0};
  if (w >= 15) r.umf = 1;
  else if (w > 6) r.umf = (w - 6) / 9.0;
  if (w >= 15) r.lmf = 1;
  else if (w > 9) r.lmf = (w - 9) / 6.0;
  if (r.lmf < 0) r.lmf = 0;
  return r;
}

// =====================================================
// BASIS ATURAN 27
// =====================================================
static const uint8_t RULE[3][3][3] = {
  { {0,0,0}, {0,0,0}, {0,0,0} },
  { {0,0,0}, {0,0,0}, {1,1,0} },
  { {1,1,0}, {2,2,1}, {2,2,1} }
};
// Keluaran dalam skala bukaan katup (0 = tutup .. 90 = buka penuh), lihat Config.h
static const float SINGLETON[3] = {KELUARAN_KECIL, KELUARAN_SEDANG, KELUARAN_BESAR};

static float hitungKM(const float y[], const float wHigh[], const float wLow[], bool kiri) {
  float bobot[3];
  for (int i = 0; i < 3; i++) bobot[i] = (wHigh[i] + wLow[i]) / 2.0;
  float totalW = bobot[0] + bobot[1] + bobot[2];
  if (totalW < 1e-6) return (kiri ? y[0] : y[2]);

  float yHasil = (y[0]*bobot[0] + y[1]*bobot[1] + y[2]*bobot[2]) / totalW;
  for (int iter = 0; iter < 10; iter++) {
    float baru = 0, totalWBaru = 0;
    for (int i = 0; i < 3; i++) {
      float wPakai = kiri ? ((y[i] < yHasil) ? wHigh[i] : wLow[i])
                          : ((y[i] < yHasil) ? wLow[i]  : wHigh[i]);
      baru      += y[i] * wPakai;
      totalWBaru += wPakai;
    }
    if (totalWBaru < 1e-6) break;
    baru /= totalWBaru;
    if (fabs(baru - yHasil) < 0.001) break;
    yHasil = baru;
  }
  return yHasil;
}

// =====================================================
// FUNGSI UTAMA
// =====================================================
float hitungIT2FL(float e, float d, float w) {
  if (e < -10) e = -10; if (e > 10) e = 10;
  if (d < -3)  d = -3;  if (d > 3)  d = 3;
  if (w < 0)   w = 0;   if (w > 15) w = 15;

  Interval fE[3] = { fuzzGalatNegatif(e), fuzzGalatNol(e), fuzzGalatPositif(e) };
  Interval fD[3] = { fuzzDeltaTurun(d),   fuzzDeltaTetap(d), fuzzDeltaNaik(d) };
  Interval fW[3] = { fuzzWaktuAwal(w),    fuzzWaktuPertengahan(w), fuzzWaktuAkhir(w) };

  float fLow[3]  = {0, 0, 0};
  float fHigh[3] = {0, 0, 0};

  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++)
      for (int k = 0; k < 3; k++) {
        float uLow  = min(fE[i].lmf, min(fD[j].lmf, fW[k].lmf));
        float uHigh = min(fE[i].umf, min(fD[j].umf, fW[k].umf));
        uint8_t c = RULE[i][j][k];
        if (uLow  > fLow[c])  fLow[c]  = uLow;
        if (uHigh > fHigh[c]) fHigh[c] = uHigh;
      }

  float totalHigh = fHigh[0] + fHigh[1] + fHigh[2];
  if (totalHigh < 1e-6) return SINGLETON[1];

  float yl = hitungKM(SINGLETON, fHigh, fLow, true);
  float yr = hitungKM(SINGLETON, fHigh, fLow, false);
  return (yl + yr) / 2.0;
}