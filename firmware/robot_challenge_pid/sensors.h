#ifndef SENSORS_H
#define SENSORS_H

#include <Arduino.h>
#include "config.h"

inline bool semuaSensorHitam(const float g[3]) {
  return g[0] > GELAP_PENUH && g[1] > GELAP_PENUH && g[2] > GELAP_PENUH;
}

void initSensors();

// 3x Sensor Garis Analog (TCRT5000)
int  bacaA(int i);
void bacaGelap(float g[3]);
bool garisTerlihat();
void updateSisi(const float g[3]);

// 3x Sensor Ultrasonik (HC-SR04 Depan, Kiri, Kanan)
float bacaJarak(int trig, int echo, unsigned long timeoutUs);
float bacaJarakEMA(int trig, int echo, float prevVal, unsigned long timeoutUs);
void  resetFilterWall();
bool  cekObstacleDepan(unsigned long now);
void  updateSensorWall(int8_t wallSide = 0);
void  updateSensorIdleRoundRobin();
void  bacaSemuaSensorWallPenuh();
bool  wallTerlaluDekat(uint8_t& sampelDekat);

#endif
