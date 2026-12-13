#ifndef MISSION_FSM_H
#define MISSION_FSM_H

#include <Arduino.h>
#include "robot_state.h"

void pindahState(StateMisi next, unsigned long now);
void resetMisiPenuh();
void siapkanStartMisi(unsigned long now);
void mulaiHindarWallUltrasonik(int8_t arahDefault, bool standalone, unsigned long now);
void jalankanMisi(unsigned long now);
void mulaiManual(int kiri, int kanan, unsigned long now);
void akhiriManual(unsigned long now);
bool jalankanManual(unsigned long now);
void hentikanRobot(unsigned long now);

#endif
