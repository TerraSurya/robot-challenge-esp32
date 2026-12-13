#ifndef TUNING_TEST_H
#define TUNING_TEST_H

#include <Arduino.h>

enum class UjiTuning {
  TigaSensorMundur, TigaSensorPutar, CariJalur, SensorFinish,
  WallJarak, WallKecepatan, WallSudut, WallSwing90, WallPutar90,
  // [ARCHIVE STATIC WALL] Enum uji gerak statis lama
  WallBuka, WallLewat, WallKeluar, WallSejajar, WallKembali
};

bool mulaiUjiTuning(UjiTuning uji, int arahKeluar, unsigned long now);
bool ujiGerakTuntas();
void jalankanUjiTuning(unsigned long now);

#endif
