#include "wall_follower.h"
#include "config.h"
#include "robot_state.h"
#include "motor_driver.h"

static float prevDistWall = 0.0f;
static float rateWallFilt = 0.0f;

void resetWallPID() {
  errorWall = prevErrWall = pWall = iWall = dWall = pidWallOut = 0.0f;
  prevDistWall = 0.0f;
  rateWallFilt = 0.0f;
  wallPidFirst = true;
  pwmWallL = pwmWallR = 0.0f;
}

void jalankanWallPID(float dt, int8_t wallSide, bool modeCrawl) {
  if (dt <= 0.0f || dt > 0.1f) dt = 0.025f;

  // Simetris Kiri (-1) & Kanan (+1): pilih sensor dinding aktif & sensor sisi lawan (guard)
  const float distSide  = (wallSide < 0) ? distKiri  : distKanan;
  const float distGuard = (wallSide < 0) ? distKanan : distKiri;
  const int rawWallSpd  = kecepatanJalanWall();
  int baseWallSpd       = modeCrawl ? max(PWM_MIN_GERAK + 6, (int)lroundf((float)rawWallSpd * 0.76f))
                                    : rawWallSpd;
#if 0 // [ARCHIVE WALL_SPEED_MANUAL]
  const int baseWallSpd = wallSpeed;
#endif

  // Laju perubahan jarak terhadap dinding (cm/s):
  // rate < 0 -> hidung miring mendekat | rate > 0 -> menjauh | rate ~ 0 -> bodi sejajar lurus
  if (wallPidFirst || distSide >= 75.0f) {
    prevDistWall = distSide;
    rateWallFilt = 0.0f;
  } else {
    float rawRate = constrain((distSide - prevDistWall) / dt, -40.0f, 40.0f);
    rateWallFilt  = 0.45f * rawRate + 0.55f * rateWallFilt;
    prevDistWall  = distSide;
  }

  // Lapisan 1A: Hard Evade (< 7.0 cm) melindungi tabung HC-SR04 samping yg menonjol di tepi bodi
  // Hanya aktif jika bodi belum menjauh cepat (rate <= 2.5 cm/s) agar tidak mendorong berlebihan
  if (distSide < WALL_HARD_EVADE_CM && rateWallFilt <= 2.5f) {
    const int spdDalam = min(195, rawWallSpd + 22);
    const int spdLuar  = (distGuard < WALL_GUARD_SAFE_CM) ? max(PWM_MIN_GERAK, (int)(rawWallSpd * 0.65f)) : 0;
    const int vL = (wallSide < 0) ? spdDalam : spdLuar;
    const int vR = (wallSide < 0) ? spdLuar  : spdDalam;
    pwmWallL = (float)vL;
    pwmWallR = (float)vR;
    setMotor((int)lroundf((float)vL * TRIM_KIRI), (int)lroundf((float)vR * TRIM_KANAN));
    iWall = 0.0f;
    errorWall = distSide - setpointWallAktif;
    pidWallOut = -WALL_PID_OUT_MAX;
    wallPidFirst = false;
    return;
  }

  // Lapisan 1B: Soft Repel (7.0 - 8.5 cm) melunak otomatis bila bodi sudah mulai menjauh (rate > 2.5 cm/s)
  if (distSide < WALL_MIN_SAFE_CM && rateWallFilt <= 2.5f) {
    const int spdDalam = min(195, rawWallSpd + 16);
    const int spdLuar  = (distGuard < WALL_GUARD_SAFE_CM)
                             ? baseWallSpd
                             : max(PWM_MIN_GERAK, (int)(rawWallSpd * 0.56f));
    if (wallSide < 0) setMotorWallHalus(spdDalam, spdLuar, 18.0f); // Menjauh ke kanan
    else              setMotorWallHalus(spdLuar, spdDalam, 18.0f); // Menjauh ke kiri
    iWall = 0.0f;
    errorWall = distSide - setpointWallAktif;
    pidWallOut = -22.0f;
    wallPidFirst = false;
    return;
  }

  // Lapisan 1C: Proteksi Zona Buta 45° — Fast-Approach Evade (hidung menukik cepat di < 13 cm)
  const bool fastApproach = (distSide < 13.0f && rateWallFilt < WALL_FAST_APPROACH_RATE);
  if (fastApproach) {
    baseWallSpd = min(baseWallSpd, max(PWM_MIN_GERAK + 6, (int)lroundf((float)rawWallSpd * 0.76f)));
  }

  // Lapisan 1D: Front-Side Squeeze — jika depan mulai mendekat & samping < 13 cm, pelankan dini
  const bool frontSqueeze = (distDepan <= batasDepanWall + 8.0f && distSide < 13.0f);
  if (frontSqueeze) {
    baseWallSpd = min(baseWallSpd, max(PWM_MIN_GERAK + 6, (int)lroundf((float)rawWallSpd * 0.80f)));
  }

  // Lapisan 2: Pure Overdamped PD Corridor (11-13 cm, pusat 12 cm) + Heading-Rate Straightener
  // Error di-clamp ketat (+-6 cm) agar tidak membanting tajam pemicu zig-zag
  errorWall = distSide - setpointWallAktif;
  if (fabs(errorWall) < WALL_PURE_DEADBAND_CM) errorWall = 0.0f;
  errorWall = constrain(errorWall, -WALL_PURE_ERR_CLAMP_CM, WALL_PURE_ERR_CLAMP_CM);

  if (wallPidFirst) {
    prevErrWall  = errorWall;
    wallPidFirst = false;
  }

  // Di dalam koridor 11-13 cm: Kp diredam 0.25x (berhenti belok kanan-kiri), Kd 100% penuh meluruskan bodi (rate -> 0)
  const bool diKoridorStabil = (distSide >= WALL_BAND_MIN_CM && distSide <= WALL_BAND_MAX_CM);
  pWall = (diKoridorStabil ? (KpWall * 0.25f) : KpWall) * errorWall;
  dWall = KdWall * rateWallFilt;
  if (fastApproach) dWall -= 7.0f;
  if (frontSqueeze) dWall -= 3.5f;

  // Conditional anti-windup ringan (+-3 PWM): hanya belajar drift kecil saat sudah lurus di dalam koridor
  if (diKoridorStabil && fabs(rateWallFilt) < 3.0f && fabs(pWall + dWall) < 10.0f) {
    iWall = constrain(iWall + KiWall * errorWall * dt, -3.0f, 3.0f);
  } else if (!diKoridorStabil) {
    iWall *= 0.85f;
  }
  prevErrWall = errorWall;

  pidWallOut = constrain(pWall + iWall + dWall, -WALL_PID_OUT_MAX, WALL_PID_OUT_MAX);

  // Lapisan Pengaman 3: Opposite-Side Guard (cegah serempet dinding sisi lawan di lorong sempit)
  if (distGuard < WALL_GUARD_SAFE_CM && pidWallOut < -4.0f) {
    pidWallOut = -4.0f;
  }

  // wallSide == -1 (dinding KIRI): error > 0 (jauh) -> mendekat KIRI (L-, R+)
  // wallSide == +1 (dinding KANAN): error > 0 (jauh) -> mendekat KANAN (L+, R-)
  const float steer = (wallSide < 0) ? -pidWallOut : +pidWallOut;
  setMotorWallHalus((int)(baseWallSpd + steer), (int)(baseWallSpd - steer), 12.0f);
}
