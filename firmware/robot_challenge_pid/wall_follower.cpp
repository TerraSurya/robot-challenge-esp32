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

  // Lapisan 1A: Hard Evade (< 6.5 cm) melindungi tabung HC-SR04 samping yg menonjol di tepi bodi
  if (distSide < WALL_HARD_EVADE_CM && rateWallFilt <= 4.0f) {
    const int spdDalam = min(195, rawWallSpd + 24);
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

  // Lapisan 1B: Emergency Repel (6.5 - 7.5 cm) melunak otomatis bila bodi sudah menjauh cepat
  if (distSide < WALL_MIN_SAFE_CM && rateWallFilt <= 4.0f) {
    const int spdDalam = min(195, rawWallSpd + 20);
    const int spdLuar  = (distGuard < WALL_GUARD_SAFE_CM)
                             ? baseWallSpd
                             : max(PWM_MIN_GERAK, (int)(rawWallSpd * 0.48f));
    if (wallSide < 0) setMotorWallHalus(spdDalam, spdLuar, 22.0f); // Menjauh ke kanan
    else              setMotorWallHalus(spdLuar, spdDalam, 22.0f); // Menjauh ke kiri
    iWall = 0.0f;
    errorWall = distSide - setpointWallAktif;
    pidWallOut = -26.0f;
    wallPidFirst = false;
    return;
  }

  // Lapisan 1C: Proteksi Zona Buta 45° — Fast-Approach Evade (hidung menukik cepat di < 13 cm)
  const bool fastApproach = (distSide < 13.0f && rateWallFilt < WALL_FAST_APPROACH_RATE);
  if (fastApproach) {
    baseWallSpd = min(baseWallSpd, max(PWM_MIN_GERAK + 6, (int)lroundf((float)rawWallSpd * 0.75f)));
  }

  // Lapisan 1D: Front-Side Squeeze — jika depan mulai mendekat & samping < 13 cm, pelankan dini
  const bool frontSqueeze = (distDepan <= batasDepanWall + 8.0f && distSide < 13.0f);
  if (frontSqueeze) {
    baseWallSpd = min(baseWallSpd, max(PWM_MIN_GERAK + 6, (int)lroundf((float)rawWallSpd * 0.80f)));
  }

  // Lapisan 2: Dual-Zone Koridor Stabil (10-14 cm, pusat 12 cm) + Heading-Rate Straightener
  errorWall = distSide - setpointWallAktif;
  if (fabs(errorWall) < 0.4f) errorWall = 0.0f;
  errorWall = constrain(errorWall, -10.0f, 10.0f);

  if (wallPidFirst) {
    prevErrWall  = errorWall;
    wallPidFirst = false;
  }

  const bool diKoridorStabil = (distSide >= WALL_BAND_MIN_CM && distSide <= WALL_BAND_MAX_CM);
  pWall = (diKoridorStabil ? (KpWall * 0.45f) : KpWall) * errorWall;
  // Kd * rateFilt: aktif penuh di semua zona untuk memutar balik kemiringan agar bodi sejajar (rate -> 0)
  dWall = KdWall * rateWallFilt;
  if (fastApproach) dWall -= 8.0f;
  if (frontSqueeze) dWall -= 4.0f;

  // Conditional anti-windup: hanya belajar kompensasi drift saat berada di dalam koridor lurus
  if (diKoridorStabil && fabs(pWall + dWall) < 16.0f) {
    iWall = constrain(iWall + KiWall * errorWall * dt, -6.0f, 6.0f);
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
  setMotorWallHalus((int)(baseWallSpd + steer), (int)(baseWallSpd - steer), 16.0f);
}
