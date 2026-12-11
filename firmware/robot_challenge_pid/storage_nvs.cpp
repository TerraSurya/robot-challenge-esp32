#include "storage_nvs.h"
#include <Preferences.h>
#include <cmath>
#include "config.h"
#include "robot_state.h"
#include "motor_driver.h"
#include "mission_fsm.h"

static Preferences prefs;

static const char* profNS(char slot) {
  if (slot == 'B' || slot == 'b') return NVS_PROF_B;
  if (slot == 'C' || slot == 'c') return NVS_PROF_C;
  if (slot == 'A' || slot == 'a') return NVS_PROF_A;
  return nullptr;
}

static float bacaSudutWall(Preferences& p, const char* key, const char* keyLama, float nilaiDefault) {
  if (p.isKey(key)) return p.getFloat(key, NAN);
  if (p.isKey(keyLama)) {
    const int nilai = p.getInt(keyLama, INT32_MIN);
    return nilai == INT32_MIN ? NAN : static_cast<float>(nilai);
  }
  return nilaiDefault;
}

void initStorageNVS() {
  prefs.begin(NVS_MAIN_NS, false);
  muatSemuaDariFlash();
}

void simpanKalibrasiNVS() {
  prefs.putBool("calOK", calOK);
  prefs.putInt("w0", calW[0]); prefs.putInt("w1", calW[1]); prefs.putInt("w2", calW[2]);
  prefs.putInt("b0", calB[0]); prefs.putInt("b1", calB[1]); prefs.putInt("b2", calB[2]);
}

void simpanSemuaKeFlash() {
  prefs.putBool("init", true);
  simpanKalibrasiNVS();

  prefs.putFloat("pw", POWER_GARIS);
  prefs.putFloat("bal", BALANS);
  prefs.putFloat("mkf", MIN_KANAN_FAKTOR);
  prefs.putFloat("kp", Kp);
  prefs.putFloat("kd", Kd);
  prefs.putFloat("kt", KT);
  prefs.putBool("mt", MODE_TENGAH);
  prefs.putBool("lr", LURUS_RATA);
  prefs.putFloat("lu", LUAR_TIKUN);
  prefs.putFloat("dl", DALAM_TIKUN);
  prefs.putInt("rm", REM_MS);
  prefs.putFloat("pc", POWER_CARI);
  prefs.putFloat("mdk", MS_DER_KANAN);

  prefs.putInt("wspd", wallSpeed);
  prefs.putFloat("kpw", KpWall);
  prefs.putFloat("kdw", KdWall);
  prefs.putFloat("spw", setpointWall);
  prefs.putFloat("bdp", batasDepanWall);
  prefs.putInt("tbw", durasiBelokWall);
  prefs.putInt("tout", avoidOutMs);
  prefs.putInt("tpas", avoidPassMs);
  prefs.putFloat("ws1", wallSudut1);
  prefs.putFloat("ws2", wallSudut2);
  prefs.putFloat("ws3", wallSudut3);

  prefs.putInt("tpush", pushKotakMs);
  prefs.putInt("tmund", mundurGanjilMs);
  prefs.putBool("bcab", belokCabangGanjil);
  prefs.putBool("sfin", stopDiFinish);

  prefs.putString("ssid", wifiSsid);
  prefs.putString("pass", wifiPass);
  setLastMsg("Setelan & kalibrasi tersimpan permanen ke Flash!");
}

// Impor kalibrasi perangkat dan Wi-Fi. Parameter gerak mengikuti versi firmware.
static bool imporSetelanPerangkat() {
  for (const char* ns : {"rob_chal_v4", "rob_chal_v3", "rob_chal_v2"}) {
    Preferences lama;
    if (!lama.begin(ns, true)) continue;
    if (!lama.isKey("init")) {
      lama.end();
      continue;
    }
    calOK = lama.getBool("calOK", true);
    calW[0] = lama.getInt("w0", calW[0]); calW[1] = lama.getInt("w1", calW[1]); calW[2] = lama.getInt("w2", calW[2]);
    calB[0] = lama.getInt("b0", calB[0]); calB[1] = lama.getInt("b1", calB[1]); calB[2] = lama.getInt("b2", calB[2]);
    BALANS = lama.getFloat("bal", BALANS_DEFAULT);
    MIN_KANAN_FAKTOR = lama.getFloat("mkf", 1.0f);
    MS_DER_KANAN = lama.getFloat("mdk", 4.44f);
    strlcpy(wifiSsid, lama.getString("ssid", WIFI_SSID_DEF).c_str(), sizeof(wifiSsid));
    strlcpy(wifiPass, lama.getString("pass", WIFI_PASS_DEF).c_str(), sizeof(wifiPass));
    lama.end();
    Serial.printf("[FLASH] Kalibrasi perangkat diimpor dari %s.\n", ns);
    return true;
  }
  return false;
}

void muatSemuaDariFlash() {
  if (!prefs.isKey("init")) {
    if (!imporSetelanPerangkat()) {
      Preferences lf;
      if (lf.begin("lf14", true)) {
        if (lf.isKey("ok") && lf.getBool("ok", false)) {
          calW[0] = lf.getInt("w0", calW[0]); calB[0] = lf.getInt("b0", calB[0]);
          calW[1] = lf.getInt("w1", calW[1]); calB[1] = lf.getInt("b1", calB[1]);
          calW[2] = lf.getInt("w2", calW[2]); calB[2] = lf.getInt("b2", calB[2]);
          calOK = true;
        }
        if (lf.isKey("v34tr")) BALANS           = lf.getFloat("v34tr", BALANS_DEFAULT);
        if (lf.isKey("m29kf")) MIN_KANAN_FAKTOR = lf.getFloat("m29kf", 1.0f);
        if (lf.isKey("h19mk")) MS_DER_KANAN     = lf.getFloat("h19mk", MS_DER_KANAN);
        lf.end();
        Serial.println(F("[FLASH] Kalibrasi & balans diimpor dari lf14 ke mesin 7-Zona (v3)."));
      }
    }
    hitungTrim();
    return;
  }

  calOK             = prefs.getBool("calOK", true);
  calW[0]           = prefs.getInt("w0", calW[0]); calW[1] = prefs.getInt("w1", calW[1]); calW[2] = prefs.getInt("w2", calW[2]);
  calB[0]           = prefs.getInt("b0", calB[0]); calB[1] = prefs.getInt("b1", calB[1]); calB[2] = prefs.getInt("b2", calB[2]);

  POWER_GARIS       = prefs.getFloat("pw", POWER_DEFAULT);
  BALANS            = prefs.getFloat("bal", BALANS_DEFAULT);
  MIN_KANAN_FAKTOR  = prefs.getFloat("mkf", 1.0f);
  Kp                = prefs.getFloat("kp", KP_DEFAULT);
  Kd                = prefs.getFloat("kd", KD_DEFAULT);
  KT                = prefs.getFloat("kt", KT_DEFAULT);
  MODE_TENGAH       = prefs.getBool("mt", true);
  LURUS_RATA        = prefs.getBool("lr", true);
  LUAR_TIKUN        = prefs.getFloat("lu", LT_DEFAULT);
  DALAM_TIKUN       = prefs.getFloat("dl", DT_DEFAULT);
  REM_MS            = prefs.getInt("rm", RM_DEFAULT);
  POWER_CARI        = prefs.getFloat("pc", 0.22f);
  MS_DER_KANAN      = prefs.getFloat("mdk", 4.44f);

  wallSpeed         = constrain(prefs.getInt("wspd", WALL_SPEED_DEF), PWM_MIN_GERAK + 4, 160);
  KpWall            = prefs.getFloat("kpw", KP_WALL_DEF);
  KdWall            = prefs.getFloat("kdw", KD_WALL_DEF);
  setpointWall      = prefs.getFloat("spw", SETPOINT_WALL_DEF);
  batasDepanWall    = prefs.getFloat("bdp", BATAS_DEPAN_WALL_DEF);
  durasiBelokWall   = prefs.getInt("tbw", DURASI_BELOK_WALL_DEF);
  avoidOutMs        = prefs.getInt("tout", AVOID_OUT_MS_DEF);
  avoidPassMs       = prefs.getInt("tpas", AVOID_PASS_MS_DEF);
  const float sudut1 = bacaSudutWall(prefs, "ws1", "angout", WALL_SUDUT1_DEF);
  wallSudut1        = std::isfinite(sudut1) ? constrain(sudut1, 30.0f, 135.0f) : WALL_SUDUT1_DEF;
  const float sudut2 = bacaSudutWall(prefs, "ws2", "angpar", WALL_SUDUT2_DEF);
  wallSudut2        = std::isfinite(sudut2) ? constrain(sudut2, 30.0f, 135.0f) : WALL_SUDUT2_DEF;
  const float sudut3 = bacaSudutWall(prefs, "ws3", "angret", WALL_SUDUT3_DEF);
  wallSudut3        = std::isfinite(sudut3) ? constrain(sudut3, 30.0f, 135.0f) : WALL_SUDUT3_DEF;

  pushKotakMs       = prefs.getInt("tpush", PUSH_KOTAK_MS_DEF);
  mundurGanjilMs    = prefs.getInt("tmund", MUNDUR_GANJIL_MS_DEF);
  belokCabangGanjil = prefs.getBool("bcab", true);
  stopDiFinish      = prefs.getBool("sfin", true);

  String sS = prefs.getString("ssid", WIFI_SSID_DEF);
  String sP = prefs.getString("pass", WIFI_PASS_DEF);
  strlcpy(wifiSsid, sS.c_str(), sizeof(wifiSsid));
  strlcpy(wifiPass, sP.c_str(), sizeof(wifiPass));
  hitungTrim();
}

void resetKeDefaultV41() {
  POWER_GARIS       = POWER_DEFAULT;
  BALANS            = BALANS_DEFAULT;
  MIN_KANAN_FAKTOR  = 1.00f;
  Kp                = KP_DEFAULT;
  Kd                = KD_DEFAULT;
  KT                = KT_DEFAULT;
  MODE_TENGAH       = true;
  LURUS_RATA        = true;
  LUAR_TIKUN        = LT_DEFAULT;
  DALAM_TIKUN       = DT_DEFAULT;
  REM_MS            = RM_DEFAULT;
  POWER_CARI        = 0.22f;
  MS_DER_KANAN      = 4.44f;

  wallSpeed         = WALL_SPEED_DEF;
  KpWall            = KP_WALL_DEF;
  KdWall            = KD_WALL_DEF;
  setpointWall      = SETPOINT_WALL_DEF;
  batasDepanWall    = BATAS_DEPAN_WALL_DEF;
  durasiBelokWall   = DURASI_BELOK_WALL_DEF;
  avoidOutMs        = AVOID_OUT_MS_DEF;
  avoidPassMs       = AVOID_PASS_MS_DEF;
  wallSudut1        = WALL_SUDUT1_DEF;
  wallSudut2        = WALL_SUDUT2_DEF;
  wallSudut3        = WALL_SUDUT3_DEF;

  pushKotakMs       = PUSH_KOTAK_MS_DEF;
  mundurGanjilMs    = MUNDUR_GANJIL_MS_DEF;
  belokCabangGanjil = true;
  stopDiFinish      = true;

  hitungTrim();
  simpanSemuaKeFlash();
  resetMisiPenuh();
  bumpConfigRev();
  setLastMsg("Semua parameter dikembalikan ke standar stabil v41/v42!");
}

namespace {
constexpr char KUNCI_PROFIL[] = "profil_v2";
constexpr char KUNCI_PROFIL_V1[] = "profil_v1";
constexpr uint32_t VERSI_PROFIL = 2;

template <typename T>
struct SetelanProfil {
  const char* key;
  T& nilai;
};

// Urutan ini dipakai oleh format profil v1 dan v2 di flash.
const SetelanProfil<float> pecahan[] = {
  {"pw", POWER_GARIS}, {"bal", BALANS}, {"mkf", MIN_KANAN_FAKTOR},
  {"kp", Kp}, {"kd", Kd}, {"kt", KT}, {"lu", LUAR_TIKUN}, {"dl", DALAM_TIKUN},
  {"kpw", KpWall}, {"kdw", KdWall}, {"spw", setpointWall}, {"bdp", batasDepanWall},
  {"mdk", MS_DER_KANAN}
};
const SetelanProfil<int> bulat[] = {
  {"rm", REM_MS}, {"wspd", wallSpeed}, {"tout", avoidOutMs}, {"tpas", avoidPassMs},
  {"tpush", pushKotakMs}, {"tmund", mundurGanjilMs}
};
const SetelanProfil<float> sudut[] = {
  {"ws1", wallSudut1}, {"ws2", wallSudut2}, {"ws3", wallSudut3}
};
constexpr const char* kunciSudutLama[] = {"angout", "angpar", "angret"};
const SetelanProfil<bool> pilihan[] = {
  {"mt", MODE_TENGAH}, {"lr", LURUS_RATA}, {"bcab", belokCabangGanjil}, {"sfin", stopDiFinish}
};
constexpr float sudutDefault[] = {WALL_SUDUT1_DEF, WALL_SUDUT2_DEF, WALL_SUDUT3_DEF};

template <typename T, size_t N>
constexpr size_t jumlah(const T (&)[N]) { return N; }

template <typename Sudut>
struct DataProfilVersi {
  uint32_t versi;
  float pecahan[jumlah(::pecahan)];
  int32_t bulat[jumlah(::bulat)];
  Sudut sudut[jumlah(::sudut)];
  uint32_t pilihan;
};

using DataProfilV1 = DataProfilVersi<int32_t>;
using DataProfil = DataProfilVersi<float>;

static_assert(sizeof(DataProfilV1) == 96, "Format profil v1 berubah");
static_assert(sizeof(DataProfil) == 96, "Format profil v2 berubah");

bool dataProfilValid(const DataProfil& data) {
  if (data.versi != VERSI_PROFIL || (data.pilihan >> jumlah(pilihan)) != 0) return false;
  for (float nilai : data.pecahan) {
    if (!std::isfinite(nilai)) return false;
  }
  for (int32_t nilai : data.bulat) {
    if (nilai == INT32_MIN) return false;
  }
  for (float nilai : data.sudut) {
    if (!std::isfinite(nilai)) return false;
  }
  return true;
}

bool bacaProfilV1(Preferences& p, DataProfil& data) {
  DataProfilV1 lama{};
  if (p.getBytes(KUNCI_PROFIL_V1, &lama, sizeof(lama)) != sizeof(lama) || lama.versi != 1) return false;

  data.versi = VERSI_PROFIL;
  for (size_t i = 0; i < jumlah(pecahan); ++i) data.pecahan[i] = lama.pecahan[i];
  for (size_t i = 0; i < jumlah(bulat); ++i) data.bulat[i] = lama.bulat[i];
  for (size_t i = 0; i < jumlah(sudut); ++i) {
    if (lama.sudut[i] == INT32_MIN) return false;
    data.sudut[i] = lama.sudut[i];
  }
  data.pilihan = lama.pilihan;
  return dataProfilValid(data);
}

bool bacaProfilLama(Preferences& p, DataProfil& data) {
  data.versi = VERSI_PROFIL;
  for (size_t i = 0; i < jumlah(pecahan); ++i) {
    data.pecahan[i] = p.getFloat(pecahan[i].key, NAN);
  }
  for (size_t i = 0; i < jumlah(bulat); ++i) {
    data.bulat[i] = p.getInt(bulat[i].key, INT32_MIN);
  }
  for (size_t i = 0; i < jumlah(sudut); ++i) {
    data.sudut[i] = bacaSudutWall(p, sudut[i].key, kunciSudutLama[i], sudutDefault[i]);
  }
  for (size_t i = 0; i < jumlah(pilihan); ++i) {
    const uint8_t nilai = p.getUChar(pilihan[i].key, 0xff);
    if (nilai > 1) return false;
    data.pilihan |= uint32_t(nilai) << i;
  }
  return dataProfilValid(data);
}

template <typename T, size_t N>
bool adaKunciProfil(Preferences& p, const SetelanProfil<T> (&setelan)[N]) {
  for (const auto& item : setelan) {
    if (p.isKey(item.key)) return true;
  }
  return false;
}

StatusProfil bacaProfil(char slot, DataProfil& data) {
  const char* ns = profNS(slot);
  Preferences p;
  if (!ns || !p.begin(ns, true)) return StatusProfil::Kosong;
  StatusProfil status = StatusProfil::Kosong;
  if (p.isKey(KUNCI_PROFIL)) {
    const bool valid = p.getBytes(KUNCI_PROFIL, &data, sizeof(data)) == sizeof(data) &&
                       dataProfilValid(data);
    status = valid ? StatusProfil::Tersimpan : StatusProfil::Rusak;
  } else if (p.isKey(KUNCI_PROFIL_V1)) {
    status = bacaProfilV1(p, data) ? StatusProfil::Tersimpan : StatusProfil::Rusak;
  } else if (adaKunciProfil(p, pecahan) || adaKunciProfil(p, bulat) ||
             adaKunciProfil(p, sudut) || adaKunciProfil(p, pilihan) ||
             p.isKey(kunciSudutLama[0]) || p.isKey(kunciSudutLama[1]) || p.isKey(kunciSudutLama[2])) {
    status = bacaProfilLama(p, data) ? StatusProfil::Tersimpan : StatusProfil::Rusak;
  }
  p.end();
  return status;
}
}

StatusProfil statusProfil(char slot) {
  DataProfil data{};
  return bacaProfil(slot, data);
}

StatusProfil statusProfil(char slot, float& pw, float& kp, float& kd) {
  DataProfil data{};
  const StatusProfil status = bacaProfil(slot, data);
  if (status == StatusProfil::Tersimpan) {
    pw = data.pecahan[0];
    kp = data.pecahan[3];
    kd = data.pecahan[4];
  }
  return status;
}

bool profilRingkasan(char slot, float& pw, float& kp, float& kd) {
  return statusProfil(slot, pw, kp, kd) == StatusProfil::Tersimpan;
}

bool simpanProfil(char slot) {
  const char* ns = profNS(slot);
  Preferences p;
  if (!ns || !p.begin(ns, false)) {
    setLastMsg(ns ? "Penyimpanan profil %c tidak bisa dibuka." : "Slot profil tidak valid.", slot);
    return false;
  }

  DataProfil data{};
  data.versi = VERSI_PROFIL;
  for (size_t i = 0; i < jumlah(pecahan); ++i) data.pecahan[i] = pecahan[i].nilai;
  for (size_t i = 0; i < jumlah(bulat); ++i) data.bulat[i] = bulat[i].nilai;
  for (size_t i = 0; i < jumlah(sudut); ++i) data.sudut[i] = sudut[i].nilai;
  for (size_t i = 0; i < jumlah(pilihan); ++i) data.pilihan |= uint32_t(pilihan[i].nilai) << i;

  const bool ok = dataProfilValid(data) &&
                  p.putBytes(KUNCI_PROFIL, &data, sizeof(data)) == sizeof(data);
  p.end();
  if (ok) bumpConfigRev();
  setLastMsg(ok ? "Profil %c disimpan ke Flash!" : "Gagal menyimpan profil %c. Periksa ruang Flash.", slot);
  return ok;
}

bool muatProfil(char slot) {
  if (!profNS(slot)) {
    setLastMsg("Slot profil tidak valid.");
    return false;
  }
  DataProfil data{};
  const StatusProfil status = bacaProfil(slot, data);
  if (status != StatusProfil::Tersimpan) {
    setLastMsg(status == StatusProfil::Rusak ? "Profil %c rusak. Simpan ulang setelan ke slot ini."
                                            : "Profil %c belum tersimpan.", slot);
    return false;
  }

  for (size_t i = 0; i < jumlah(pecahan); ++i) pecahan[i].nilai = data.pecahan[i];
  for (size_t i = 0; i < jumlah(bulat); ++i) bulat[i].nilai = data.bulat[i];
  for (size_t i = 0; i < jumlah(sudut); ++i) sudut[i].nilai = constrain(data.sudut[i], 30.0f, 135.0f);
  for (size_t i = 0; i < jumlah(pilihan); ++i) pilihan[i].nilai = (data.pilihan & (1U << i)) != 0;
  wallSpeed = constrain(wallSpeed, PWM_MIN_GERAK + 4, 160);
  hitungTrim();
  bumpConfigRev();
  setLastMsg("Profil %c dimuat ke setelan aktif.", slot);
  return true;
}

bool hapusProfil(char slot) {
  const char* ns = profNS(slot);
  Preferences p;
  if (!ns || !p.begin(ns, false)) {
    setLastMsg(ns ? "Penyimpanan profil %c tidak bisa dibuka." : "Slot profil tidak valid.", slot);
    return false;
  }
  const bool ok = p.clear();
  p.end();
  if (ok) bumpConfigRev();
  setLastMsg(ok ? "Profil %c dihapus." : "Gagal menghapus profil %c.", slot);
  return ok;
}

void cetakSemuaProfilSerial() {
  for (char slot : {'A', 'B', 'C'}) {
    float power = 0, kp = 0, kd = 0;
    const StatusProfil status = statusProfil(slot, power, kp, kd);
    if (status == StatusProfil::Tersimpan) {
      Serial.printf("Profil %c: PW=%.2f Kp=%.2f Kd=%.2f\n", slot, power, kp, kd);
    } else {
      Serial.printf("Profil %c: %s\n", slot, status == StatusProfil::Rusak ? "Rusak" : "Kosong");
    }
  }
}
