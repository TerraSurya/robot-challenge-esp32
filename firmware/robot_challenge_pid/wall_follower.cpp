#include "wall_follower.h"
#include "config.h"
#include "robot_state.h"
#include "motor_driver.h"

void resetWallPID() {
  errorWall = prevErrWall = pWall = iWall = dWall = pidWallOut = 0.0f;
  wallPidFirst = true;
  pwmWallL = pwmWallR = 0.0f;
}

void jalankanWallPID(float dt, int8_t wallSide) {
  if (dt <= 0.0f || dt > 0.1f) dt = 0.025f;

  // Simetris Kiri (-1) & Kanan (+1): pilih sensor dinding aktif & sensor sisi lawan (guard)
  const float distSide  = (wallSide < 0) ? distKiri  : distKanan;
  const float distGuard = (wallSide < 0) ? distKanan : distKiri;

  // Lapisan Pengaman 1: Emergency Repel bila terlalu mepet dinding aktif (< 7.5 cm)
  if (distSide < WALL_MIN_SAFE_CM) {
    const int spdLuar  = min(195, wallSpeed + 18);
    const int spdDalam = (distGuard < WALL_GUARD_SAFE_CM)
                             ? wallSpeed
                             : max(PWM_MIN_GERAK, (int)(wallSpeed * 0.58f));
    if (wallSide < 0) setMotorWallHalus(spdLuar, spdDalam, 22.0f); // Menjauh ke kanan
    else              setMotorWallHalus(spdDalam, spdLuar, 22.0f); // Menjauh ke kiri
    iWall = 0.0f;
    errorWall = distSide - setpointWall;
    pidWallOut = -18.0f;
    return;
  }

  // Error positif = terlalu jauh dari dinding -> koreksi mendekat
  // Error negatif = terlalu dekat ke dinding -> koreksi menjauh
  errorWall = distSide - setpointWall;
  if (fabs(errorWall) < 0.5f) errorWall = 0.0f;
  errorWall = constrain(errorWall, -7.0f, 7.0f);

  if (wallPidFirst) {
    prevErrWall  = errorWall;
    wallPidFirst = false;
  }

  pWall = KpWall * errorWall;
  iWall = constrain(iWall + KiWall * errorWall * dt, -15.0f, 15.0f);
  dWall = KdWall * (errorWall - prevErrWall) / dt;
  prevErrWall = errorWall;

  pidWallOut = constrain(pWall + iWall + dWall, -24.0f, 24.0f);

  // Lapisan Pengaman 2: Opposite-Side Guard (cegah serempet dinding sisi lawan di lorong sempit)
  if (distGuard < WALL_GUARD_SAFE_CM && pidWallOut < -4.0f) {
    pidWallOut = -4.0f;
  }

  // wallSide == -1 (dinding KIRI): error > 0 -> belok KIRI (L-, R+)
  // wallSide == +1 (dinding KANAN): error > 0 -> belok KANAN (L+, R-)
  const float steer = (wallSide < 0) ? -pidWallOut : +pidWallOut;
  setMotorWallHalus((int)(wallSpeed + steer), (int)(wallSpeed - steer), 12.0f);
}
