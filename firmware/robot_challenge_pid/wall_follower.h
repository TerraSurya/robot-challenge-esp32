#ifndef WALL_FOLLOWER_H
#define WALL_FOLLOWER_H

#include <Arduino.h>

void resetWallPID();
// wallSide: -1 = susur dinding KIRI (US Kiri), +1 = susur dinding KANAN (US Kanan)
void jalankanWallPID(float dt, int8_t wallSide = -1, bool modeCrawl = false);

#endif
