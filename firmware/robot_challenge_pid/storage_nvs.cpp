#include "storage_nvs.h"
#include "advanced_tuning.h"
#include <Preferences.h>
#include <esp_partition.h>
#include <cmath>
#include "config.h"
#include "robot_state.h"
#include "motor_driver.h"
#include "mission_fsm.h"

static constexpr char NAMA_PARTISI_SETELAN[] = "robot_cfg";
static Preferences prefs;
static const char* partisiSetelan = nullptr;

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

static void muatKalibrasiNVS() {
  calOK = prefs.getBool("calOK", true);
  calW[0] = prefs.getInt("w0", calW[0]); calW[1] = prefs.getInt("w1", calW[1]); calW[2] = prefs.getInt("w2", calW[2]);
  calB[0] = prefs.getInt("b0", calB[0]); calB[1] = prefs.getInt("b1", calB[1]); calB[2] = prefs.getInt("b2", calB[2]);
}

void initStorageNVS() {
  partisiSetelan = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_NVS,
                                          NAMA_PARTISI_SETELAN) ? NAMA_PARTISI_SETELAN : nullptr;

  prefs.begin(NVS_MAIN_NS, false, partisiSetelan);
  if (partisiSetelan && !prefs.isKey("init")) {
    prefs.end();
    prefs.begin(NVS_MAIN_NS, true);
    muatSemuaDariFlash();
    prefs.end();
    prefs.begin(NVS_MAIN_NS, false, partisiSetelan);
    if (prefs.isKey("calOK")) muatKalibrasiNVS();
  } else {
    muatSemuaDariFlash();
  }
}

bool simpanKalibrasiNVS() {
  bool ok = prefs.putBool("calOK", calOK) > 0;
  for (int i = 0; i < 3; ++i) {
    const char putih[] = {'w', char('0' + i), '\0'};
    const char hitam[] = {'b', char('0' + i), '\0'};
    ok &= prefs.putInt(putih, calW[i]) > 0;
    ok &= prefs.putInt(hitam, calB[i]) > 0;
  }
  return ok;
}

bool simpanSemuaKeFlash() {
  bool ok = simpanKalibrasiNVS();
  ok &= prefs.putFloat("pw", POWER_GARIS) > 0;
  ok &= prefs.putFloat("bal", BALANS) > 0;
  ok &= prefs.putFloat("mkf", MIN_KANAN_FAKTOR) > 0;
  ok &= prefs.putFloat("kp", Kp) > 0;
  ok &= prefs.putFloat("kd", Kd) > 0;
  ok &= prefs.putFloat("kt", KT) > 0;
  ok &= prefs.putBool("mt", MODE_TENGAH) > 0;
  ok &= prefs.putBool("lr", LURUS_RATA) > 0;
  ok &= prefs.putFloat("lu", LUAR_TIKUN) > 0;
  ok &= prefs.putFloat("dl", DALAM_TIKUN) > 0;
  ok &= prefs.putInt("rm", REM_MS) > 0;
  ok &= prefs.putFloat("pc", POWER_CARI) > 0;
  ok &= prefs.putFloat("mdk", MS_DER_KANAN) > 0;
  ok &= prefs.putFloat("mdl", MS_DER_KIRI) > 0;

  ok &= prefs.putInt("wspd", wallSpeed) > 0;
  ok &= prefs.putInt("wswg", wallSwingSpeed) > 0;
  ok &= prefs.putFloat("kpw", KpWall) > 0;
  ok &= prefs.putFloat("kdw", KdWall) > 0;
  ok &= prefs.putFloat("spw", setpointWall) > 0;
  ok &= prefs.putFloat("bdp", batasDepanWall) > 0;
  ok &= prefs.putFloat("wfd", faktorDalamWall) > 0;
  ok &= prefs.putInt("wclr", wallClearanceMs) > 0;
  ok &= prefs.putInt("tbw", durasiBelokWall) > 0;
  ok &= prefs.putInt("tout", avoidOutMs) > 0;
  ok &= prefs.putInt("tpas", avoidPassMs) > 0;
  ok &= prefs.putFloat("ws1", wallSudut1) > 0;
  ok &= prefs.putFloat("ws2", wallSudut2) > 0;
  ok &= prefs.putFloat("ws3", wallSudut3) > 0;

  ok &= prefs.putInt("tpush", pushKotakMs) > 0;
  ok &= prefs.putInt("tmund", mundurGanjilMs) > 0;
  ok &= prefs.putInt("taman", mundurAmanMs) > 0;
  ok &= prefs.putInt("pdir", ARAH_BALIK) > 0;
  ok &= prefs.putBool("bcab", belokCabangGanjil) > 0;
  ok &= prefs.putBool("sfin", stopDiFinish) > 0;
  ok &= prefs.putUChar("stdef", tahapMulaiDefault) > 0;
  ok &= prefs.putBool("stlck", kunciTahapUji) > 0;
  ok &= prefs.putUChar("mfin", modeFinish) > 0;


  ok &= prefs.putString("ssid", wifiSsid) > 0 || (wifiSsid[0] == '\0' && prefs.getString("ssid", "?").length() == 0);
  ok &= prefs.putString("pass", wifiPass) > 0 || (wifiPass[0] == '\0' && prefs.getString("pass", "?").length() == 0);
  ok &= tuningValid(tuning) && prefs.putBytes("tuning_v1", &tuning, sizeof(tuning)) == sizeof(tuning);
  prefs.putBool("wswg_v2", true);
  prefs.putBool("xbar_v3", true);
  prefs.putBool("wpid_v4", true);
  if (ok) ok = prefs.putBool("init", true) > 0;
  setLastMsg(ok ? "Setelan & kalibrasi tersimpan permanen ke Flash!" : "Gagal menyimpan setelan ke Flash.");
  return ok;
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
    MS_DER_KANAN = lama.getFloat("mdk", MS_DER_DEFAULT);
    MS_DER_KIRI = lama.getFloat("mdl", MS_DER_KANAN);
    strlcpy(wifiSsid, lama.getString("ssid", WIFI_SSID_DEF).c_str(), sizeof(wifiSsid));
    strlcpy(wifiPass, lama.getString("pass", WIFI_PASS_DEF).c_str(), sizeof(wifiPass));
    lama.end();
    Serial.printf("[FLASH] Kalibrasi perangkat diimpor dari %s.\n", ns);
    return true;
  }
  return false;
}

void muatSemuaDariFlash() {
  tuning = TuningLanjutan{};
  TuningLanjutan lanjutan{};
  if (prefs.getBytesLength("tuning_v1") == sizeof(lanjutan) &&
      prefs.getBytes("tuning_v1", &lanjutan, sizeof(lanjutan)) == sizeof(lanjutan) &&
      tuningValid(lanjutan)) tuning = lanjutan;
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

  muatKalibrasiNVS();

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
  MS_DER_KANAN      = prefs.getFloat("mdk", MS_DER_DEFAULT);
  MS_DER_KIRI       = prefs.getFloat("mdl", MS_DER_KANAN);

  wallSpeed         = constrain(prefs.getInt("wspd", WALL_SPEED_DEF), PWM_MIN_GERAK + 4, 175);
  wallSwingSpeed    = constrain(prefs.getInt("wswg", WALL_SWING_SPEED_DEF), 52, 150);
  KpWall            = prefs.getFloat("kpw", KP_WALL_DEF);
  KdWall            = prefs.getFloat("kdw", KD_WALL_DEF);
  setpointWall      = constrain(prefs.getFloat("spw", SETPOINT_WALL_DEF), 7.0f, 22.0f);
  setpointWallAktif = setpointWall;
  batasDepanWall    = constrain(prefs.getFloat("bdp", BATAS_DEPAN_WALL_DEF), 10.0f, 35.0f);
  faktorDalamWall   = constrain(prefs.getFloat("wfd", FAKTOR_DALAM_WALL_DEF), 0.45f, 0.85f);
  wallClearanceMs   = constrain(prefs.getInt("wclr", WALL_CLEARANCE_MS_DEF), 40, 900);
  durasiBelokWall   = constrain(prefs.getInt("tbw", DURASI_BELOK_WALL_DEF), 250, 1800);

  // Migrasi satu kali ke default Front-Swing pelan (68 PWM / 820 ms) & konfirmasi 3-sensor 7-Zona (30 ms)
  if (!prefs.getBool("wswg_v2", false)) {
    wallSwingSpeed = WALL_SWING_SPEED_DEF;
    durasiBelokWall = DURASI_BELOK_WALL_DEF;
    wallSpeed = WALL_SPEED_DEF;
    if (tuning.tandaKonfirmasi < SEMUA_HITAM_MS) tuning.tandaKonfirmasi = SEMUA_HITAM_MS;
    prefs.putInt("wswg", wallSwingSpeed);
    prefs.putInt("tbw", durasiBelokWall);
    prefs.putInt("wspd", wallSpeed);
    if (tuningValid(tuning)) prefs.putBytes("tuning_v1", &tuning, sizeof(tuning));
    prefs.putBool("wswg_v2", true);
  }
  // Migrasi satu kali konfirmasi minimal 3-sensor crossbar (xbar_v3)
  if (!prefs.getBool("xbar_v3", false)) {
    if (tuning.tandaKonfirmasi < SEMUA_HITAM_MS) tuning.tandaKonfirmasi = SEMUA_HITAM_MS;
    if (tuningValid(tuning)) prefs.putBytes("tuning_v1", &tuning, sizeof(tuning));
    prefs.putBool("xbar_v3", true);
  }
  // Migrasi satu kali koridor stabil 10-14 cm + Heading-Rate Straightener (wpid_v4)
  if (!prefs.getBool("wpid_v4", false)) {
    KpWall            = KP_WALL_DEF;
    KdWall            = KD_WALL_DEF;
    setpointWall      = SETPOINT_WALL_DEF;
    setpointWallAktif = SETPOINT_WALL_DEF;
    prefs.putFloat("kpw", KpWall);
    prefs.putFloat("kdw", KdWall);
    prefs.putFloat("spw", setpointWall);
    prefs.putBool("wpid_v4", true);
  }
  // Migrasi satu kali Pure Overdamped PD Wall Following + Short Corner-Step 240 ms (wpid_v5)
  if (!prefs.getBool("wpid_v5", false)) {
    KpWall            = KP_WALL_DEF;
    KdWall            = KD_WALL_DEF;
    setpointWall      = SETPOINT_WALL_DEF;
    setpointWallAktif = SETPOINT_WALL_DEF;
    wallClearanceMs   = WALL_CLEARANCE_MS_DEF;
    prefs.putFloat("kpw", KpWall);
    prefs.putFloat("kdw", KdWall);
    prefs.putFloat("spw", setpointWall);
    prefs.putInt("wclr", wallClearanceMs);
    prefs.putBool("wpid_v5", true);
  }
  // Migrasi satu kali timeout maks mundur Tahap #1 ke 2000 ms (junc_v6)
  if (!prefs.getBool("junc_v6", false)) {
    mundurGanjilMs = MUNDUR_GANJIL_MS_DEF;
    prefs.putInt("tmund", mundurGanjilMs);
    prefs.putBool("junc_v6", true);
  }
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
  mundurAmanMs      = constrain(prefs.getInt("taman", MUNDUR_AMAN_180_MS), 0, 600);
  ARAH_BALIK        = (prefs.getInt("pdir", 1) < 0) ? -1 : 1;
  belokCabangGanjil = prefs.getBool("bcab", true);
  stopDiFinish      = prefs.getBool("sfin", true);
  tahapMulaiDefault = constrain(prefs.getUChar("stdef", 1), (uint8_t)1, (uint8_t)4);
  kunciTahapUji     = prefs.getBool("stlck", false);
  modeFinish        = constrain(prefs.getUChar("mfin", 1), (uint8_t)0, (uint8_t)2);
  tahapMisi         = tahapMulaiDefault;

  String sS = prefs.getString("ssid", WIFI_SSID_DEF);
  String sP = prefs.getString("pass", WIFI_PASS_DEF);
  strlcpy(wifiSsid, sS.c_str(), sizeof(wifiSsid));
  strlcpy(wifiPass, sP.c_str(), sizeof(wifiPass));
  hitungTrim();
}

bool resetKeDefaultV41() {
  tuning = TuningLanjutan{};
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
  MS_DER_KANAN      = MS_DER_DEFAULT;
  MS_DER_KIRI       = MS_DER_DEFAULT;

  wallSpeed         = WALL_SPEED_DEF;
  wallSwingSpeed    = WALL_SWING_SPEED_DEF;
  KpWall            = KP_WALL_DEF;
  KdWall            = KD_WALL_DEF;
  setpointWall      = SETPOINT_WALL_DEF;
  setpointWallAktif = SETPOINT_WALL_DEF;
  batasDepanWall    = BATAS_DEPAN_WALL_DEF;
  faktorDalamWall   = FAKTOR_DALAM_WALL_DEF;
  wallClearanceMs   = WALL_CLEARANCE_MS_DEF;
  durasiBelokWall   = DURASI_BELOK_WALL_DEF;
  avoidOutMs        = AVOID_OUT_MS_DEF;
  avoidPassMs       = AVOID_PASS_MS_DEF;
  wallSudut1        = WALL_SUDUT1_DEF;
  wallSudut2        = WALL_SUDUT2_DEF;
  wallSudut3        = WALL_SUDUT3_DEF;

  pushKotakMs       = PUSH_KOTAK_MS_DEF;
  mundurGanjilMs    = MUNDUR_GANJIL_MS_DEF;
  mundurAmanMs      = MUNDUR_AMAN_180_MS;
  ARAH_BALIK        = 1;
  belokCabangGanjil = true;
  stopDiFinish      = true;
  tahapMulaiDefault = 1;
  kunciTahapUji     = false;
  modeFinish        = 1;

  hitungTrim();
  const bool tersimpan = simpanSemuaKeFlash();
  resetMisiPenuh();
  bumpConfigRev();
  if (tersimpan) setLastMsg("Semua parameter dikembalikan ke standar stabil v41/v42!");
  return tersimpan;
}

namespace {
constexpr char KUNCI_PROFIL[] = "profil_v2";
constexpr char KUNCI_PROFIL_V1[] = "profil_v1";
constexpr uint32_t VERSI_PROFIL = 2;
constexpr uint8_t PENANDA_PROFIL_DIHAPUS = 0xd1;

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

template <typename Sudut, size_t Pecahan = jumlah(::pecahan)>
struct DataProfilVersi {
  uint32_t versi;
  float pecahan[Pecahan];
  int32_t bulat[jumlah(::bulat)];
  Sudut sudut[jumlah(::sudut)];
  uint32_t pilihan;
};

using DataProfilV1 = DataProfilVersi<int32_t>;
using DataProfil = DataProfilVersi<float>;
struct DataProfilLanjutan {
  DataProfil dasar;
  TuningLanjutan lanjutan;
};

using DataProfilHybrid = DataProfilVersi<int32_t, jumlah(pecahan) + 1>;
struct DataProfilDenganSkalaKiri {
  DataProfilLanjutan profil;
  float skalaKiri;
};
struct DataProfilWallUS {
  DataProfilDenganSkalaKiri dasar;
  float faktorDalam;
  int32_t wallClearance;
  int32_t durasiBelok;
};

static_assert(sizeof(DataProfilHybrid) == 100, "Format profil hybrid berubah");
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
  // Profil sebelum manuver trapesium belum menyimpan kedua durasi maju.
  const bool tanpaDurasiWall = !p.isKey("tout") && !p.isKey("tpas");
  for (size_t i = 0; i < jumlah(bulat); ++i) {
    const char* key = bulat[i].key;
    int nilaiDefault = INT32_MIN;
    if (tanpaDurasiWall) {
      if (strcmp(key, "tout") == 0) nilaiDefault = AVOID_OUT_MS_DEF;
      if (strcmp(key, "tpas") == 0) nilaiDefault = AVOID_PASS_MS_DEF;
    }
    data.bulat[i] = p.getInt(key, nilaiDefault);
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

StatusProfil bacaProfil(char slot, DataProfil& data, TuningLanjutan* tuningProfil = nullptr,
                       float* skalaKiriProfil = nullptr, float* faktorDalamProfil = nullptr,
                       int* clearanceProfil = nullptr, int* durasiBelokProfil = nullptr) {
  if (tuningProfil) *tuningProfil = TuningLanjutan{};
  if (faktorDalamProfil) *faktorDalamProfil = FAKTOR_DALAM_WALL_DEF;
  if (clearanceProfil) *clearanceProfil = WALL_CLEARANCE_MS_DEF;
  if (durasiBelokProfil) *durasiBelokProfil = DURASI_BELOK_WALL_DEF;
  const char* ns = profNS(slot);
  Preferences p;
  if (!ns) return StatusProfil::Kosong;
  bool dariPartisiSetelan = false;
  if (partisiSetelan && p.begin(ns, true, partisiSetelan)) {
    dariPartisiSetelan = p.isKey(KUNCI_PROFIL);
    if (!dariPartisiSetelan) p.end();
  }
  if (!dariPartisiSetelan && !p.begin(ns, true)) return StatusProfil::Kosong;
  uint8_t penanda = 0;
  if (dariPartisiSetelan && p.getBytesLength(KUNCI_PROFIL) == sizeof(penanda) &&
      p.getBytes(KUNCI_PROFIL, &penanda, sizeof(penanda)) == sizeof(penanda) && penanda == PENANDA_PROFIL_DIHAPUS) {
    p.end();
    return StatusProfil::Kosong;
  }
  StatusProfil status = StatusProfil::Kosong;
  float skalaKiri = NAN;
  const size_t ukuran = p.getBytesLength(KUNCI_PROFIL);
  if (ukuran == sizeof(DataProfilWallUS)) {
    DataProfilWallUS versi{};
    if (p.getBytes(KUNCI_PROFIL, &versi, sizeof(versi)) == sizeof(versi) &&
        dataProfilValid(versi.dasar.profil.dasar) && tuningValid(versi.dasar.profil.lanjutan) &&
        std::isfinite(versi.dasar.skalaKiri) && std::isfinite(versi.faktorDalam)) {
      data = versi.dasar.profil.dasar;
      if (tuningProfil) *tuningProfil = versi.dasar.profil.lanjutan;
      skalaKiri = versi.dasar.skalaKiri;
      if (faktorDalamProfil) *faktorDalamProfil = constrain(versi.faktorDalam, 0.45f, 0.85f);
      if (clearanceProfil)   *clearanceProfil   = constrain((int)versi.wallClearance, 40, 900);
      if (durasiBelokProfil) *durasiBelokProfil = constrain((int)versi.durasiBelok, 250, 1800);
      status = StatusProfil::Tersimpan;
    } else {
      status = StatusProfil::Rusak;
    }
  } else if (ukuran == sizeof(DataProfilDenganSkalaKiri)) {
    DataProfilDenganSkalaKiri versi{};
    if (p.getBytes(KUNCI_PROFIL, &versi, sizeof(versi)) == sizeof(versi) &&
        dataProfilValid(versi.profil.dasar) && tuningValid(versi.profil.lanjutan) &&
        std::isfinite(versi.skalaKiri)) {
      data = versi.profil.dasar;
      if (tuningProfil) *tuningProfil = versi.profil.lanjutan;
      skalaKiri = versi.skalaKiri;
      status = StatusProfil::Tersimpan;
    } else {
      status = StatusProfil::Rusak;
    }
  } else if (ukuran == sizeof(DataProfilLanjutan)) {
    DataProfilLanjutan versi{};
    if (p.getBytes(KUNCI_PROFIL, &versi, sizeof(versi)) == sizeof(versi) &&
        dataProfilValid(versi.dasar) && tuningValid(versi.lanjutan)) {
      data = versi.dasar;
      if (tuningProfil) *tuningProfil = versi.lanjutan;
      status = StatusProfil::Tersimpan;
    } else {
      status = StatusProfil::Rusak;
    }
  } else if (ukuran == sizeof(DataProfilHybrid)) {
    DataProfilHybrid versi{};
    if (p.getBytes(KUNCI_PROFIL, &versi, sizeof(versi)) == sizeof(versi)) {
      data.versi = versi.versi;
      for (size_t i = 0; i < jumlah(pecahan); ++i) data.pecahan[i] = versi.pecahan[i];
      for (size_t i = 0; i < jumlah(bulat); ++i) data.bulat[i] = versi.bulat[i];
      for (size_t i = 0; i < jumlah(sudut); ++i) data.sudut[i] = versi.sudut[i];
      data.pilihan = versi.pilihan;
      skalaKiri = versi.pecahan[jumlah(pecahan)];
      status = dataProfilValid(data) && std::isfinite(skalaKiri) ?
               StatusProfil::Tersimpan : StatusProfil::Rusak;
    } else {
      status = StatusProfil::Rusak;
    }
  } else if (p.isKey(KUNCI_PROFIL)) {
    const bool valid = p.getBytes(KUNCI_PROFIL, &data, sizeof(data)) == sizeof(data) &&
                       dataProfilValid(data);
    status = valid ? StatusProfil::Tersimpan : StatusProfil::Rusak;
  } else if (p.isKey(KUNCI_PROFIL_V1)) {
    status = bacaProfilV1(p, data) ? StatusProfil::Tersimpan : StatusProfil::Rusak;
  } else if (adaKunciProfil(p, pecahan) || adaKunciProfil(p, bulat) ||
             adaKunciProfil(p, sudut) || adaKunciProfil(p, pilihan) ||
             p.isKey(kunciSudutLama[0]) || p.isKey(kunciSudutLama[1]) || p.isKey(kunciSudutLama[2])) {
    status = bacaProfilLama(p, data) ? StatusProfil::Tersimpan : StatusProfil::Rusak;
    skalaKiri = p.getFloat("mdl", NAN);
  }
  if (skalaKiriProfil && status == StatusProfil::Tersimpan) {
    *skalaKiriProfil = std::isfinite(skalaKiri) ? skalaKiri : data.pecahan[jumlah(pecahan) - 1];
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
  if (!ns || !p.begin(ns, false, partisiSetelan)) {
    setLastMsg(ns ? "Penyimpanan profil %c tidak bisa dibuka." : "Slot profil tidak valid.", slot);
    return false;
  }

  DataProfil data{};
  data.versi = VERSI_PROFIL;
  for (size_t i = 0; i < jumlah(pecahan); ++i) data.pecahan[i] = pecahan[i].nilai;
  for (size_t i = 0; i < jumlah(bulat); ++i) data.bulat[i] = bulat[i].nilai;
  for (size_t i = 0; i < jumlah(sudut); ++i) data.sudut[i] = sudut[i].nilai;
  for (size_t i = 0; i < jumlah(pilihan); ++i) data.pilihan |= uint32_t(pilihan[i].nilai) << i;

  const DataProfilWallUS versi{{{data, tuning}, MS_DER_KIRI}, faktorDalamWall, wallClearanceMs, durasiBelokWall};
  const bool ok = dataProfilValid(data) && tuningValid(tuning) && std::isfinite(MS_DER_KIRI) &&
                  std::isfinite(faktorDalamWall) &&
                  p.putBytes(KUNCI_PROFIL, &versi, sizeof(versi)) == sizeof(versi);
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
  TuningLanjutan tuningProfil{};
  float skalaKiri = MS_DER_DEFAULT;
  float faktorDalam = FAKTOR_DALAM_WALL_DEF;
  int clearanceProfil = WALL_CLEARANCE_MS_DEF;
  int durasiBelokProfil = DURASI_BELOK_WALL_DEF;
  const StatusProfil status = bacaProfil(slot, data, &tuningProfil, &skalaKiri,
                                         &faktorDalam, &clearanceProfil, &durasiBelokProfil);
  if (status != StatusProfil::Tersimpan) {
    setLastMsg(status == StatusProfil::Rusak ? "Profil %c rusak. Simpan ulang setelan ke slot ini."
                                            : "Profil %c belum tersimpan.", slot);
    return false;
  }

  for (size_t i = 0; i < jumlah(pecahan); ++i) pecahan[i].nilai = data.pecahan[i];
  MS_DER_KIRI = constrain(skalaKiri, 2.0f, 10.0f);
  faktorDalamWall = constrain(faktorDalam, 0.45f, 0.85f);
  wallClearanceMs = constrain(clearanceProfil, 40, 900);
  durasiBelokWall = constrain(durasiBelokProfil, 250, 1800);
  for (size_t i = 0; i < jumlah(bulat); ++i) bulat[i].nilai = data.bulat[i];
  for (size_t i = 0; i < jumlah(sudut); ++i) sudut[i].nilai = constrain(data.sudut[i], 30.0f, 135.0f);
  for (size_t i = 0; i < jumlah(pilihan); ++i) pilihan[i].nilai = (data.pilihan & (1U << i)) != 0;
  wallSpeed = constrain(wallSpeed, PWM_MIN_GERAK + 4, 175);
  setpointWallAktif = constrain(setpointWall, WALL_AUTO_SP_MIN_CM, WALL_AUTO_SP_MAX_CM);
  tuning = tuningValid(tuningProfil) ? tuningProfil : TuningLanjutan{};
  hitungTrim();
  bumpConfigRev();
  setLastMsg("Profil %c dimuat ke setelan aktif.", slot);
  return true;
}

bool hapusProfil(char slot) {
  const char* ns = profNS(slot);
  Preferences p;
  if (!ns || !p.begin(ns, false, partisiSetelan)) {
    setLastMsg(ns ? "Penyimpanan profil %c tidak bisa dibuka." : "Slot profil tidak valid.", slot);
    return false;
  }
  // Simpan penanda agar profil lama di partisi asal tidak muncul kembali.
  const bool ok = partisiSetelan
      ? p.putBytes(KUNCI_PROFIL, &PENANDA_PROFIL_DIHAPUS, sizeof(PENANDA_PROFIL_DIHAPUS)) == sizeof(PENANDA_PROFIL_DIHAPUS)
      : p.clear();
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
