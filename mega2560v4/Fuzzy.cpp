#include "fuzzy.h"

// =====================================================
// FUZZIFIKASI
// =====================================================
static Interval fuzzGalatNegatif(float e) {
  Interval r = {0, 0};
  if (e <= -10) r.umf = 1;
  else if (e < 3) r.umf = (3 - e) / 13.0;
  if (e <= -10) r.lmf = 1;
  else if (e < -3) r.lmf = (-3 - e) / 7.0;
  if (r.lmf < 0) r.lmf = 0;
  return r;
}

static Interval fuzzGalatNol(float e) {
  Interval r = {0, 0};
  if (e >= -9 && e <= 0) r.umf = (e + 9) / 9.0;
  else if (e > 0 && e <= 9) r.umf = (9 - e) / 9.0;
  if (e >= -3 && e <= 0) r.lmf = (e + 3) / 3.0;
  else if (e > 0 && e <= 3) r.lmf = (3 - e) / 3.0;
  if (r.lmf < 0) r.lmf = 0;
  return r;
}

static Interval fuzzGalatPositif(float e) {
  Interval r = {0, 0};
  if (e >= 10) r.umf = 1;
  else if (e > -3) r.umf = (e + 3) / 13.0;
  if (e >= 10) r.lmf = 1;
  else if (e > 3) r.lmf = (e - 3) / 7.0;
  if (r.lmf < 0) r.lmf = 0;
  return r;
}

static Interval fuzzDeltaTurun(float d) {
  Interval r = {0, 0};
  if (d <= -6) r.umf = 1;
  else if (d < 2) r.umf = (2 - d) / 8.0;
  if (d <= -6) r.lmf = 1;
  else if (d < -1) r.lmf = (-1 - d) / 5.0;
  if (r.lmf < 0) r.lmf = 0;
  return r;
}

static Interval fuzzDeltaTetap(float d) {
  Interval r = {0, 0};
  if (d >= -4.5 && d <= 0) r.umf = (d + 4.5) / 4.5;
  else if (d > 0 && d <= 4.5) r.umf = (4.5 - d) / 4.5;
  if (d >= -1.5 && d <= 0) r.lmf = (d + 1.5) / 1.5;
  else if (d > 0 && d <= 1.5) r.lmf = (1.5 - d) / 1.5;
  if (r.lmf < 0) r.lmf = 0;
  return r;
}

static Interval fuzzDeltaNaik(float d) {
  Interval r = {0, 0};
  if (d >= 6) r.umf = 1;
  else if (d > -2) r.umf = (d + 2) / 8.0;
  if (d >= 6) r.lmf = 1;
  else if (d > -1) r.lmf = (d + 1) / 7.0;
  if (r.lmf < 0) r.lmf = 0;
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
static const float SINGLETON[3] = {0.0, 45.0, 90.0};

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
  if (d < -6)  d = -6;  if (d > 6)  d = 6;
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
  if (totalHigh < 1e-6) return 45.0;

  float yl = hitungKM(SINGLETON, fHigh, fLow, true);
  float yr = hitungKM(SINGLETON, fHigh, fLow, false);
  return (yl + yr) / 2.0;
}