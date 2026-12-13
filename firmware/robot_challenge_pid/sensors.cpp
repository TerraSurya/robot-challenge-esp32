#include "sensors.h"
#include "config.h"
#include "robot_state.h"

static const int pinA[3] = {LINE_KIRI_A0, LINE_TENGAH_A0, LINE_KANAN_A0};

void initSensors() {
  for (int i = 0; i < 3; i++) pinMode(pinA[i], INPUT);
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  pinMode(TRIG_DEPAN, OUTPUT); pinMode(ECHO_DEPAN, INPUT);
  pinMode(TRIG_KIRI,  OUTPUT); pinMode(ECHO_KIRI,  INPUT);
  pinMode(TRIG_KANAN, OUTPUT); pinMode(ECHO_KANAN, INPUT);
  digitalWrite(TRIG_DEPAN, LOW);
  digitalWrite(TRIG_KIRI,  LOW);
  digitalWrite(TRIG_KANAN, LOW);
  resetFilterWall();
}

int bacaA(int i) {
  long s = 0;
  for (int k = 0; k < 8; k++) s += analogRead(pinA[i]);
  rawADC[i] = (int)(s / 8);
  return rawADC[i];
}

static float gelap(int i) {
  int a = bacaA(i);
  if (calOK) {
    int denom = calB[i] - calW[i];
    if (abs(denom) < 50) denom = 500;
    float d = (float)(a - calW[i]) / (float)denom;
    d = constrain(d, 0.0f, 1.0f);
    mentah[i] = d;
    if (d <= DEADBAND) return 0.0f;
    return (d - DEADBAND) / (1.0f - DEADBAND);
  }
  mentah[i] = 0.0f;
  return 0.0f;
}

void bacaGelap(float g[3]) {
  for (int i = 0; i < 3; i++) {
    g[i] = gelap(i);
    gelapVal[i] = g[i];
  }
#if BALIK_ARAH_GARIS
  float tmp = g[0]; g[0] = g[2]; g[2] = tmp;
  gelapVal[0] = g[0]; gelapVal[2] = g[2];
  tmp = mentah[0]; mentah[0] = mentah[2]; mentah[2] = tmp;
#endif
}

bool garisTerlihat() {
  float g[3];
  bacaGelap(g);
  return (g[0] + g[1] + g[2]) > SUM_ADA;
}

void updateSisi(const float g[3]) {
  if (!sisiKiri  && g[0] > SISI_ON)  sisiKiri  = true;
  if ( sisiKiri  && g[0] < SISI_OFF) sisiKiri  = false;
  if (!sisiKanan && g[2] > SISI_ON)  sisiKanan = true;
  if ( sisiKanan && g[2] < SISI_OFF) sisiKanan = false;
}

float bacaJarak(int trig, int echo, unsigned long timeoutUs) {
  digitalWrite(trig, LOW);  delayMicroseconds(3);
  digitalWrite(trig, HIGH); delayMicroseconds(10);
  digitalWrite(trig, LOW);
  unsigned long d = pulseIn(echo, HIGH, timeoutUs);
  if (d == 0) return 999.0f;
  float cm = d / 58.0f;
  if (cm < 2.0f) return 1.5f;
  if (cm > 75.0f) return 999.0f;
  return cm;
}

struct UsFilterState {
  float hist[3];
  uint8_t idx;
  uint8_t blindCnt;
};

static UsFilterState fltDepan = {{999.0f, 999.0f, 999.0f}, 0, 0};
static UsFilterState fltKiri  = {{999.0f, 999.0f, 999.0f}, 0, 0};
static UsFilterState fltKanan = {{999.0f, 999.0f, 999.0f}, 0, 0};
static bool pingGuardGiliran  = true;

static void resetSatuFilter(UsFilterState& flt) {
  flt.hist[0] = flt.hist[1] = flt.hist[2] = 999.0f;
  flt.idx = 0;
  flt.blindCnt = 0;
}

void resetFilterWall() {
  resetSatuFilter(fltDepan);
  resetSatuFilter(fltKiri);
  resetSatuFilter(fltKanan);
  pingGuardGiliran = true;
}

static float median3(float a, float b, float c) {
  if (a > b) { float t = a; a = b; b = t; }
  if (b > c) { float t = b; b = c; c = t; }
  if (a > b) { float t = a; a = b; b = t; }
  return b;
}

static UsFilterState& pilihFilter(int trig) {
  if (trig == TRIG_KIRI)  return fltKiri;
  if (trig == TRIG_KANAN) return fltKanan;
  return fltDepan;
}

static void simpanRawSensor(int trig, float raw) {
  if (trig == TRIG_DEPAN)      rawDistDepan = raw;
  else if (trig == TRIG_KIRI)  rawDistKiri  = raw;
  else if (trig == TRIG_KANAN) rawDistKanan = raw;
}

// Filter tahan-glitch terpisah per sensor HC-SR04:
// - Median 3 sampel menolak lonjakan tunggal/pantulan miring sesaat
// - Blind-Spot Guard untuk sensor samping (bila < 5.5 cm lalu timeout sesaat -> tahan 2.0 cm)
// - EMA smoothing dengan seed otomatis pada transisi OPEN -> DETECTED
static float bacaJarakFilterSensor(int trig, int echo, UsFilterState& flt,
                                   float prevVal, unsigned long timeoutUs,
                                   bool pakaiBlindGuard) {
  float raw = bacaJarak(trig, echo, timeoutUs);
  simpanRawSensor(trig, raw);

  if (pakaiBlindGuard) {
    if (raw >= 900.0f) {
      if (prevVal < 5.5f && flt.blindCnt < 2) {
        flt.blindCnt++;
        raw = 2.0f;
      }
    } else {
      flt.blindCnt = 0;
    }
  }

  flt.hist[flt.idx] = raw;
  flt.idx = (flt.idx + 1) % 3;

  int validCnt = 0;
  float sumValid = 0.0f;
  for (int i = 0; i < 3; i++) {
    if (flt.hist[i] < 75.0f) {
      validCnt++;
      sumValid += flt.hist[i];
    }
  }

  if (validCnt == 0) return 999.0f;
  if (raw >= 900.0f && prevVal < 75.0f && validCnt >= 2) {
    // 1 kali timeout di tengah pembacaan dekat: tahan nilai valid terakhir
    return prevVal;
  }

  float d = (validCnt == 3) ? median3(flt.hist[0], flt.hist[1], flt.hist[2]) : (sumValid / validCnt);
  float prevSmooth = (prevVal < 75.0f) ? prevVal : d;
  return 0.65f * d + 0.35f * prevSmooth;
}

float bacaJarakEMA(int trig, int echo, float prevVal, unsigned long timeoutUs) {
  bool samping = (trig == TRIG_KIRI || trig == TRIG_KANAN);
  return bacaJarakFilterSensor(trig, echo, pilihFilter(trig), prevVal, timeoutUs, samping);
}

bool cekObstacleDepan(unsigned long now) {
  // Saat Line Following: HANYA US Depan yang di-ping agar loop 7-Zona 10ms tetap cepat!
  if (now < tKebalHindar) return false;
  if (arahTikung != 0 || remSampai != 0) return false; // Jangan ganggu rem tikungan
  if (now - tUS < US_MS) return false;
  tUS = now;

  distDepan = bacaJarakFilterSensor(TRIG_DEPAN, ECHO_DEPAN, fltDepan, lastValidDepan, US_TIMEOUT_DEPAN, false);
  lastValidDepan = (distDepan < 75.0f) ? distDepan : 999.0f;

  // Kompensasi jarak ancang-ancang berdasarkan kecepatan robot (lebih cepat -> deteksi lebih dini)
  float extraSpeedCm = constrain((POWER_GARIS - 0.36f) * 15.0f, 0.0f, 6.0f);
  float batasEfektif = batasDepanWall + extraSpeedCm;

  if (distDepan > 0.5f && distDepan <= batasEfektif) {
    hitDepan++;
  } else if (hitDepan > 0) {
    // Leaky counter: 1 kali miss/noise tidak langsung mereset hitungan ke 0
    hitDepan--;
  }

  // Pemicu darurat jika sudah sangat dekat (< 13cm) agar tidak menabrak kotak 30x30cm
  if (distDepan > 0.5f && distDepan <= 13.0f && hitDepan >= 2) return true;
  return (hitDepan >= 3);
}

static void bacaSensorKiri(unsigned long timeoutUs) {
  distKiri = bacaJarakFilterSensor(TRIG_KIRI, ECHO_KIRI, fltKiri, lastValidKiri, timeoutUs, true);
  lastValidKiri = (distKiri < 75.0f) ? distKiri : 999.0f;
}

static void bacaSensorKanan(unsigned long timeoutUs) {
  distKanan = bacaJarakFilterSensor(TRIG_KANAN, ECHO_KANAN, fltKanan, lastValidKanan, timeoutUs, true);
  lastValidKanan = (distKanan < 75.0f) ? distKanan : 999.0f;
}

// Pembacaan 3 sensor ultrasonik KHUSUS mode Wall dengan jeda anti-crosstalk 2.5 ms:
// - wallSide == -1 (susur dinding KIRI): Depan + Kiri tiap siklus, Kanan (guard) tiap 2 siklus (atau tiap siklus bila < 14cm)
// - wallSide == +1 (susur dinding KANAN): Depan + Kanan tiap siklus, Kiri (guard) tiap 2 siklus (atau tiap siklus bila < 14cm)
// - wallSide ==  0 (baca semua): Depan + Kiri + Kanan penuh
void updateSensorWall(int8_t wallSide) {
  distDepan = bacaJarakFilterSensor(TRIG_DEPAN, ECHO_DEPAN, fltDepan, lastValidDepan, US_TIMEOUT_WALL, false);
  lastValidDepan = (distDepan < 75.0f) ? distDepan : 999.0f;

  delayMicroseconds(US_CROSSTALK_US);

  if (wallSide < 0) {
    bacaSensorKiri(US_TIMEOUT_WALL);
    bool forceGuard = (distKanan < 14.0f);
    if (pingGuardGiliran || forceGuard) {
      delayMicroseconds(US_CROSSTALK_US);
      bacaSensorKanan(US_TIMEOUT_WALL);
    }
    pingGuardGiliran = !pingGuardGiliran;
  } else if (wallSide > 0) {
    bacaSensorKanan(US_TIMEOUT_WALL);
    bool forceGuard = (distKiri < 14.0f);
    if (pingGuardGiliran || forceGuard) {
      delayMicroseconds(US_CROSSTALK_US);
      bacaSensorKiri(US_TIMEOUT_WALL);
    }
    pingGuardGiliran = !pingGuardGiliran;
  } else {
    bacaSensorKiri(US_TIMEOUT_WALL);
    delayMicroseconds(US_CROSSTALK_US);
    bacaSensorKanan(US_TIMEOUT_WALL);
  }
}

void bacaSemuaSensorWallPenuh() {
  updateSensorWall(0);
}

// Saat STOP (idle): ping 1 sensor per panggilan (round-robin) agar Web UI live & nol crosstalk
void updateSensorIdleRoundRobin() {
  static uint8_t slot = 0;
  if (slot == 0) {
    distDepan = bacaJarakFilterSensor(TRIG_DEPAN, ECHO_DEPAN, fltDepan, lastValidDepan, US_TIMEOUT_DEPAN, false);
    lastValidDepan = (distDepan < 75.0f) ? distDepan : 999.0f;
  } else if (slot == 1) {
    bacaSensorKiri(US_TIMEOUT_WALL);
  } else {
    bacaSensorKanan(US_TIMEOUT_WALL);
  }
  slot = (slot + 1) % 3;
}


bool wallTerlaluDekat(uint8_t& sampelDekat) {
  if (rawDistDepan > 0.5f && rawDistDepan <= 13.0f) {
    if (sampelDekat < 2) ++sampelDekat;
  } else {
    sampelDekat = 0;
  }
  return sampelDekat >= 2;
}
