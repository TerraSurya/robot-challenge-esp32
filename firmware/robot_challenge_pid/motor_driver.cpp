#include "motor_driver.h"
#include "advanced_tuning.h"
#include "config.h"
#include "robot_state.h"

static void pwmKanan(int v) {
  v = constrain(v, 0, 255);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(ENA, v);
#else
  ledcWrite(8, v);
#endif
}

static void pwmKiri(int v) {
  v = constrain(v, 0, 255);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(ENB, v);
#else
  ledcWrite(9, v);
#endif
}

static void kiriMaju(bool maju) {
  digitalWrite(IN3, maju ? LOW : HIGH);
  digitalWrite(IN4, maju ? HIGH : LOW);
}

static void kananMaju(bool maju) {
  digitalWrite(IN1, maju ? LOW : HIGH);
  digitalWrite(IN2, maju ? HIGH : LOW);
}

static int8_t        prevDirL    = 0;
static int8_t        prevDirR    = 0;
static unsigned long kickUntilL  = 0;
static unsigned long kickUntilR  = 0;
static unsigned long deadUntilL  = 0;
static unsigned long deadUntilR  = 0;
static unsigned long tStartMaju  = 0;
static float         dynLineTrim = 0.0f;

static void resetStateAntiMacet() {
  prevDirL = prevDirR = 0;
  kickUntilL = kickUntilR = 0;
  deadUntilL = deadUntilR = 0;
  tStartMaju = 0;
}

static int zonaMati(int v, float minP) {
  float a = (float)abs(v);
  if (a >= minP) return constrain((int)a, 0, 255);
  if (a >= minP * 0.45f) return (int)ceilf(minP);
  return 0;
}

// Kompensasi otomatis baterai lemah (Hybrid v44):
// 1) Deadtime REV_DEADTIME_MS saat balik arah (+/-) agar L298N tidak brownout
// 2) Kick-Start PWM_KICK_START HANYA saat mulai dari diam (prevDir == 0),
//    TIDAK saat balik arah aktif agar bodi tidak menyentak/berosilasi (anti gedek-gedek)
static int olahAntiMacetRoda(int cmdSigned, float minP, float kickP, int8_t &prevDir,
                             unsigned long &kickUntil, unsigned long &deadUntil,
                             unsigned long now, bool &outMaju, bool pakaiKickStart) {
  int mag = zonaMati(cmdSigned, minP);
  if (mag == 0) {
    prevDir   = 0;
    kickUntil = 0;
    deadUntil = 0;
    outMaju   = true;
    return 0;
  }

  int8_t dir = (cmdSigned >= 0) ? +1 : -1;
  if (prevDir != 0 && prevDir != dir) {
    deadUntil = now + REV_DEADTIME_MS;
    kickUntil = 0;
    prevDir   = dir;
  } else if (prevDir == 0) {
    kickUntil = pakaiKickStart ? now + KICK_START_MS : 0;
    deadUntil = 0;
    prevDir   = dir;
  }

  outMaju = (dir > 0);
  if (deadUntil && (long)(deadUntil - now) > 0) {
    return 0;
  }
  if (now < kickUntil) {
    return constrain(max(mag, (int)lroundf(kickP)), 0, 255);
  }
  return mag;
}

void initMotorDriver() {
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);

#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(ENA, PWM_FREQ, PWM_RES);
  ledcAttach(ENB, PWM_FREQ, PWM_RES);
#else
  ledcSetup(8, PWM_FREQ, PWM_RES); ledcAttachPin(ENA, 8);
  ledcSetup(9, PWM_FREQ, PWM_RES); ledcAttachPin(ENB, 9);
#endif
  stopR();
}

void hitungTrim() {
  BALANS     = constrain(BALANS, -0.30f, 0.30f);
  TRIM_KIRI  = 1.0f - max(0.0f,  BALANS);
  TRIM_KANAN = 1.0f - max(0.0f, -BALANS);
  dynLineTrim = 0.0f;
}

void setDynamicLineTrim(float trim) {
  dynLineTrim = constrain(trim, -AUTO_TRIM_MAKS, AUTO_TRIM_MAKS);
}

void resetDynamicLineTrim() {
  dynLineTrim = 0.0f;
}

float minPwmKiri()  { return (float)PWM_MIN_GERAK; }
float minPwmKanan() { return PWM_MIN_GERAK * (TRIM_KANAN / TRIM_KIRI) * MIN_KANAN_FAKTOR; }

static float kickPwmKiri()  { return max(minPwmKiri(),  PWM_KICK_START * TRIM_KIRI); }
static float kickPwmKanan() { return max(minPwmKanan(), PWM_KICK_START * TRIM_KANAN); }

static void setMotorInternal(int kiri, int kanan, bool pakaiKickStart) {
  if (!robotAktif && !modeManual) {
    resetStateAntiMacet();
    pwmKiri(0); pwmKanan(0);
    lastPwmL = 0; lastPwmR = 0;
    return;
  }
  unsigned long now = millis();
  bool majuL = true, majuR = true;
  int magL = olahAntiMacetRoda(kiri,  minPwmKiri(),  kickPwmKiri(),  prevDirL, kickUntilL, deadUntilL, now, majuL, pakaiKickStart);
  int magR = olahAntiMacetRoda(kanan, minPwmKanan(), kickPwmKanan(), prevDirR, kickUntilR, deadUntilR, now, majuR, pakaiKickStart);

  if (magL == 0) pwmKiri(0);
  if (magR == 0) pwmKanan(0);
  kiriMaju(majuL);
  kananMaju(majuR);
  lastPwmL = majuL ? magL : -magL;
  lastPwmR = majuR ? magR : -magR;
  pwmKiri(magL);
  pwmKanan(magR);
}

void setMotor(int kiri, int kanan) {
  setMotorInternal(kiri, kanan, true);
}

void remR() {
  resetStateAntiMacet();
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  pwmKiri(255);
  pwmKanan(255);
  lastPwmL = 0;
  lastPwmR = 0;
}

void stopR() {
  resetStateAntiMacet();
  pwmKiri(0);
  pwmKanan(0);
  lastPwmL = 0;
  lastPwmR = 0;
  pwmWallL = 0.0f;
  pwmWallR = 0.0f;
}

void lepasMotorManual() {
  // Matikan PWM tanpa menghapus arah terakhir agar deadtime tetap berlaku.
  pwmKiri(0);
  pwmKanan(0);
  kickUntilL = kickUntilR = 0;
  lastPwmL = lastPwmR = 0;
  pwmWallL = pwmWallR = 0.0f;
}

void terapkan(float s, float power) {
  float a = constrain(fabs(s), 0.0f, OUT_MAKS);
  float scale = (a < LURUS_MIN) ? 1.0f : constrain(1.0f - tuning.tikungLambat * 0.01f * a, SKALA_MIN, 1.0f);
  float base = SPEED_MAJU * power * scale;

  // Soft-start caster alignment ramp saat mulai maju lurus/landai dari diam
  unsigned long now = millis();
  if (prevDirL <= 0 && prevDirR <= 0) {
    tStartMaju = now;
  }
  if (tStartMaju != 0 && a < 0.35f) {
    unsigned long elapsedStart = now - tStartMaju;
    if (elapsedStart < SOFT_START_MS) {
      float minStart = max(minPwmKiri(), minPwmKanan()) + 4.0f;
      if (base > minStart) {
        float frac = (float)elapsedStart / (float)SOFT_START_MS;
        base = minStart + (base - minStart) * frac;
      }
    }
  }

  float mL = 1.0f, mR = 1.0f;
  if (a >= LURUS_MIN) {
    float dorong = 1.0f + MIX_LUAR * a * a;
    float dalam  = (a <= 1.0f) ? (1.0f - a) : -(a - 1.0f) * MUNDUR_DALAM;
    if (s > 0) { mL = dorong; mR = dalam; }
    else       { mR = dorong; mL = dalam; }
  }
  float effTrimL = TRIM_KIRI  * (1.0f + dynLineTrim * 0.5f);
  float effTrimR = TRIM_KANAN * (1.0f - dynLineTrim * 0.5f);
  float vL = base * effTrimL * mL;
  float vR = base * effTrimR * mR;

  if (a >= LURUS_MIN) {
    bool kananDalam = (s > 0);
    float &vIn  = kananDalam ? vR : vL;
    float &vOut = kananDalam ? vL : vR;
    float minIn = kananDalam ? minPwmKanan() : minPwmKiri();
    float selisih = vOut - vIn;
    if (vIn >= 0.0f && vIn < minIn) {
      // Untuk kemudi halus & menengah (|s| <= 0.78), jaga kedua roda tetap berputar maju
      // tanpa loncatan berhenti mendadak, pindahkan selisih torsi ke roda luar!
      if (a <= 0.78f || vIn >= minIn * 0.45f) {
        vIn  = minIn;
        vOut = min(210.0f, minIn + selisih);
      } else {
        vIn  = 0.0f;
        vOut = max(selisih, minIn + 8.0f);
      }
    }
  }
  setMotor((int)vL, (int)vR);
}

void terapkan(float s) { terapkan(s, POWER_GARIS); }
void jalanLurus()      { terapkan(0.0f, POWER_GARIS); }

void putarTikung(int arah) {
  float base = SPEED_MAJU * POWER_GARIS;
  // Pastikan roda luar & dalam berada di atas batas anti-macet meski baterai melemah
  int minLuar = PWM_MIN_GERAK + 14;
  int luar    = max(minLuar, (int)(base * (0.40f + 0.75f * LUAR_TIKUN)));
  int dalam   = 0;
  if (DALAM_TIKUN > 0.02f) {
    // Pastikan DALAM_TIKUN benar-benar menghasilkan tarikan mundur aktif di atas minPwm
    float minRev = max(minPwmKiri(), minPwmKanan()) / min(TRIM_KIRI, TRIM_KANAN);
    int magDalam = max((int)ceilf(minRev) + 4, (int)(PWM_MIN_GERAK + DALAM_TIKUN * 52.0f));
    dalam = -magDalam;
  }
  if (arah > 0) setMotor((int)(luar * TRIM_KIRI), (int)(dalam * TRIM_KANAN));
  else          setMotor((int)(dalam * TRIM_KIRI), (int)(luar * TRIM_KANAN));
}

void putarTempat(int arah) {
  int base = max((int)PWM_MIN_GERAK + 26, (int)(SPEED_MAJU * POWER_MANUVER));
  int vK = max((int)ceilf(minPwmKiri())  + 8, (int)(base * TRIM_KIRI));
  int vR = max((int)ceilf(minPwmKanan()) + 8, (int)(base * TRIM_KANAN));
  if (arah > 0) setMotor(vK, -vR);
  else          setMotor(-vK, vR);
}

static int siapkanRodaSwingMaju(int targetPwm, float kickP,
                                int8_t &prevDir, unsigned long &kickUntil,
                                unsigned long &deadUntil, unsigned long now) {
  if (prevDir < 0) {
    deadUntil = now + REV_DEADTIME_MS;
    kickUntil = 0;
  } else if (prevDir == 0) {
    kickUntil = now + KICK_START_MS;
    deadUntil = 0;
  }
  prevDir = +1;
  if (deadUntil && (long)(deadUntil - now) > 0) return 0;
  if (now < kickUntil) return constrain(max(targetPwm, (int)lroundf(kickP)), 0, 255);
  return constrain(targetPwm, 0, 255);
}

int kecepatanJalanWall() {
  return constrain((int)lroundf((float)SPEED_MAJU * POWER_GARIS), PWM_MIN_GERAK + 4, 195);
}

// Front-Swing khusus bodi panjang (Opsi A): roda belakang dalam dikunci rem aktif L298N
// sebagai poros diam, sedangkan roda luar mengayun pelan memakai wallSwingSpeed agar
// pembacaan sensor ultrasonik (40 Hz) tetap maksimal & stabil.
void putarSwingWall(int arah) {
  if (!robotAktif && !modeManual) {
    stopR();
    return;
  }
  const unsigned long now = millis();
  const int swingBase = constrain(wallSwingSpeed, 52, 150);
  pwmWallL = 0.0f;
  pwmWallR = 0.0f;

  if (arah < 0) {
    // Swing Kiri: poros roda Kiri REM AKTIF, roda Kanan maju pelan
    prevDirL = 0; kickUntilL = 0; deadUntilL = 0;
    digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
    pwmKiri(255);
    lastPwmL = 0;

    int targetR = max((int)ceilf(minPwmKanan()), (int)lroundf((float)swingBase * TRIM_KANAN));
    float kickR = min(kickPwmKanan(), (float)(targetR + 12));
    int outR = siapkanRodaSwingMaju(targetR, kickR,
                                    prevDirR, kickUntilR, deadUntilR, now);
    if (outR == 0) pwmKanan(0);
    kananMaju(true);
    pwmKanan(outR);
    lastPwmR = outR;
  } else {
    // Swing Kanan: poros roda Kanan REM AKTIF, roda Kiri maju pelan
    prevDirR = 0; kickUntilR = 0; deadUntilR = 0;
    digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
    pwmKanan(255);
    lastPwmR = 0;

    int targetL = max((int)ceilf(minPwmKiri()), (int)lroundf((float)swingBase * TRIM_KIRI));
    float kickL = min(kickPwmKiri(), (float)(targetL + 12));
    int outL = siapkanRodaSwingMaju(targetL, kickL,
                                    prevDirL, kickUntilL, deadUntilL, now);
    if (outL == 0) pwmKiri(0);
    kiriMaju(true);
    pwmKiri(outL);
    lastPwmL = outL;
  }
}

// Putar di tempat (Tank Pivot) pelan khusus Rejoin Garis Hitam:
// poros tepat di tengah kedua roda kuning agar TCRT5000 menyapu tepat di atas garis.
void putarPivotWallPelan(int arah) {
  if (!robotAktif && !modeManual) {
    stopR();
    return;
  }
  const int pivotBase = max((int)PWM_MIN_GERAK + 10, constrain(wallSwingSpeed + 6, 68, 130));
  const int vK = max((int)ceilf(minPwmKiri())  + 6, (int)lroundf((float)pivotBase * TRIM_KIRI));
  const int vR = max((int)ceilf(minPwmKanan()) + 6, (int)lroundf((float)pivotBase * TRIM_KANAN));
  pwmWallL = 0.0f;
  pwmWallR = 0.0f;
  if (arah > 0) setMotor(vK, -vR);
  else          setMotor(-vK, vR);
}

unsigned long msSudut(float derajat, int arah) {
  if (derajat <= 0.0f) return 0;
  float msDer = (arah > 0) ? MS_DER_KANAN : MS_DER_KIRI;
  return (unsigned long)PUTAR_OFFSET_MS + (unsigned long)lroundf(derajat * msDer);
}

void setMotorWallHalus(int targetKiri, int targetKanan, float maxStep) {
  if (!robotAktif) { stopR(); return; }
  targetKiri  = constrain(targetKiri,  PWM_MIN_GERAK + 4, 200);
  targetKanan = constrain(targetKanan, PWM_MIN_GERAK + 4, 200);

  float adjL = max(minPwmKiri(),  (float)targetKiri  * TRIM_KIRI);
  float adjR = max(minPwmKanan(), (float)targetKanan * TRIM_KANAN);

  const unsigned long now = millis();
  static unsigned long tWallSlew = 0;
  float step = maxStep;
  if (pwmWallL < 10.0f && pwmWallR < 10.0f) {
    pwmWallL   = min(adjL, minPwmKiri()  + 6.0f);
    pwmWallR   = min(adjR, minPwmKanan() + 6.0f);
    kickUntilL = now + KICK_START_MS;
    kickUntilR = now + KICK_START_MS;
    tWallSlew  = now;
  } else if (now >= kickUntilL && now >= kickUntilR) {
    unsigned long dtMs = now - tWallSlew;
    if (dtMs > 0) {
      if (dtMs > 40) dtMs = 40;
      step = maxStep * ((float)dtMs / 10.0f);
      tWallSlew = now;
      if (adjL > pwmWallL) pwmWallL = min(adjL, pwmWallL + step);
      else                 pwmWallL = max(adjL, pwmWallL - step);
      if (adjR > pwmWallR) pwmWallR = min(adjR, pwmWallR + step);
      else                 pwmWallR = max(adjR, pwmWallR - step);
    }
  }

  if (prevDirL < 0) deadUntilL = now + REV_DEADTIME_MS;
  if (prevDirR < 0) deadUntilR = now + REV_DEADTIME_MS;
  prevDirL = prevDirR = +1;
  bool inKick = (now < kickUntilL) || (now < kickUntilR);
  float outL = inKick ? max(adjL, kickPwmKiri())  : pwmWallL;
  float outR = inKick ? max(adjR, kickPwmKanan()) : pwmWallR;
  lastPwmL = deadUntilL && (long)(deadUntilL - now) > 0 ? 0 : (int)constrain(outL, 0.0f, 255.0f);
  lastPwmR = deadUntilR && (long)(deadUntilR - now) > 0 ? 0 : (int)constrain(outR, 0.0f, 255.0f);
  if (lastPwmL == 0) pwmKiri(0);
  if (lastPwmR == 0) pwmKanan(0);
  kiriMaju(true);
  kananMaju(true);
  pwmKiri(lastPwmL);
  pwmKanan(lastPwmR);
}


unsigned long msSudutWall(float derajat, int arah) {
  // Kalibrasi awal. Perubahan arah dengan dua roda maju lebih lambat.
  return msSudut(derajat * (arah < 0 ? tuning.wallKiri : tuning.wallKanan) / 100.0f, arah);
}

float bukaanBelokWall(unsigned long elapsed, unsigned long durasi, int fase) {
  if (elapsed >= durasi) return 0.0f;
  const unsigned long masuk = min((unsigned long)tuning.wall[fase][2], durasi / 2);
  const unsigned long keluar = min((unsigned long)tuning.wall[fase][3], durasi / 2);
  if (!masuk || !keluar) return 0.0f;
  const float x = min(1.0f, min((float)elapsed / masuk, (float)(durasi - elapsed) / keluar));
  return x * x * (3.0f - 2.0f * x);
}

static unsigned long tMotorWall;

static int pwmMinimumWall() {
  return (int)ceilf(max(ceilf(minPwmKiri()) / TRIM_KIRI, ceilf(minPwmKanan()) / TRIM_KANAN));
}

bool motorWallBisaBelok() {
  const int minimum = pwmMinimumWall();
  for (const auto& fase : tuning.wall) if (minimum > fase[1] - 4) return false;
  return true;
}

void mulaiMotorWallMaju(unsigned long now) {
  pwmWallL = max(0, lastPwmL);
  pwmWallR = max(0, lastPwmR);
  tMotorWall = now;
}

void setMotorWallMaju(int speed, int arah, float belok, unsigned long now, int fase) {
  if (!robotAktif) { stopR(); return; }
  if (arah != 0 && !motorWallBisaBelok()) { stopR(); return; }
  const int minimum = pwmMinimumWall();
  const auto& kurva = tuning.wall[fase];
  const int base = max(minimum, arah == 0 ? speed : min(speed, (int)kurva[1]));
  const int dalam = max(minimum, (int)lroundf(base + ((int)kurva[0] - base) * belok));
  const int luar = (int)lroundf(base + ((int)kurva[1] - base) * belok);
  const float minL = ceilf(minPwmKiri());
  const float minR = ceilf(minPwmKanan());
  const float targetL = max(minL, (arah < 0 ? dalam : arah > 0 ? luar : base) * TRIM_KIRI);
  const float targetR = max(minR, (arah > 0 ? dalam : arah < 0 ? luar : base) * TRIM_KANAN);
  const float maxStep = 0.20f * min(40UL, now - tMotorWall);
  tMotorWall = now;
  pwmWallL = max(minL, pwmWallL + constrain(targetL - pwmWallL, -maxStep, maxStep));
  pwmWallR = max(minR, pwmWallR + constrain(targetR - pwmWallR, -maxStep, maxStep));
  setMotorInternal((int)lroundf(pwmWallL), (int)lroundf(pwmWallR), false);
}
