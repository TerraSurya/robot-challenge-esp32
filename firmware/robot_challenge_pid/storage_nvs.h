#ifndef STORAGE_NVS_H
#define STORAGE_NVS_H

#include <Arduino.h>

void initStorageNVS();
void simpanKalibrasiNVS();
void simpanSemuaKeFlash();
void muatSemuaDariFlash();
void resetKeDefaultV41();

// Manajemen Profil A / B / C di NVS terpisah
enum class StatusProfil : uint8_t { Kosong, Tersimpan, Rusak };
StatusProfil statusProfil(char slot);
bool simpanProfil(char slot);
bool muatProfil(char slot);
bool hapusProfil(char slot);

#endif
