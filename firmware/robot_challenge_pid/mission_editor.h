#pragma once

#include <Arduino.h>

String bacaRancanganMisi();
bool simpanRancanganMisi(const String& rancangan);
void muatRancanganMisi();
bool mulaiRancanganMisi(unsigned long now);
bool rancanganMisiAktif();
void batalRancanganMisi();
void jedaRancanganMisi(unsigned long jeda);
void jalankanRancanganMisi(unsigned long now);
int langkahRancanganMisi();
