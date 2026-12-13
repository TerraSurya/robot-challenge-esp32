#ifndef TUNING_TEST_H
#define TUNING_TEST_H

#include <Arduino.h>

enum class UjiTuning {
  TigaSensorMundur, TigaSensorPutar, CariJalur, SensorFinish,
  WallJarak, WallBuka, WallLewat, WallKecepatan, WallKeluar, WallSejajar, WallKembali, WallPutar90
};

bool mulaiUjiTuning(UjiTuning uji, int arahKeluar, unsigned long now);
bool ujiGerakTuntas();
void jalankanUjiTuning(unsigned long now);

#endif
