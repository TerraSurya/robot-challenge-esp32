#pragma once

#include <Arduino.h>
#include "config.h"

struct TuningLanjutan {
  uint16_t wall[3][4] = {{64,88,200,200},{64,88,200,200},{64,88,200,200}};
  uint16_t wallKiri = 400, wallKanan = 400;
  uint16_t cariPwm = 88, cariOn = 85, cariOff = 115, cariHemat = 165;
  uint16_t tikungLambat = 18, tandaKonfirmasi = SEMUA_HITAM_MS, tandaMundurPwm = 0, finishKonfirmasi = 260;
  uint16_t manualMaju = 0, manualMundur = 0, manualPutar = 0, manualRamp = 0, manualTimeout = 1200;
};

extern TuningLanjutan tuning;
bool tuningValid(const TuningLanjutan& nilai);
bool ubahTuningLanjutan(const String& key, const String& angka);
String jsonTuningLanjutan();
