#ifndef MOTOR_DRIVER_H
#define MOTOR_DRIVER_H

#include <Arduino.h>

void initMotorDriver();
void hitungTrim();
void setDynamicLineTrim(float trim);
void resetDynamicLineTrim();
float minPwmKiri();
float minPwmKanan();

void setMotor(int kiri, int kanan);
void remR();
void stopR();
void lepasMotorManual();

void terapkan(float s, float power);
void terapkan(float s);
void jalanLurus();
void putarTikung(int arah);
void putarTempat(int arah);
void putarSwingWall(int arah);
void putarPivotWallPelan(int arah);
int  kecepatanJalanWall();
unsigned long msSudut(float derajat, int arah);

void setMotorWallHalus(int targetKiri, int targetKanan, float maxStep = 14.0f);

unsigned long msSudutWall(float derajat, int arah);
float bukaanBelokWall(unsigned long elapsed, unsigned long durasi, int fase = 0);
bool motorWallBisaBelok();
void mulaiMotorWallMaju(unsigned long now);
void setMotorWallMaju(int speed, int arah, float belok, unsigned long now, int fase = 0);

#endif
