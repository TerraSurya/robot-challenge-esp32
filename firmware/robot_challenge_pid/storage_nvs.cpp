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
  prefs.putFloat("mdl", MS_DER_KIRI);

  prefs.putInt("wspd", wallSpeed);
  prefs.putFloat("kpw", KpWall);
  prefs.putFloat("kdw", KdWall);
  prefs.putFloat("spw", setpointWall);
  prefs.putFloat("bdp", batasDepanWall);
  prefs.putInt("tbw", durasiBelokWall);
  prefs.putInt("tout", avoidOutMs);
  prefs.putInt("tpas", avoidPassMs);
  prefs.putInt("angout", sudutKeluarWall);
  prefs.putInt("angpar", sudutSejajarWall);
  prefs.putInt("angret", sudutKembaliWall);

  prefs.putInt("tpush", pushKotakMs);
  prefs.putInt("tmund", mundurGanjilMs);
  prefs.putBool("bcab", belokCabangGanjil);
  prefs.putBool("sfin", stopDiFinish);

  prefs.putString("ssid", wifiSsid);
  prefs.putString("pass", wifiPass);
  setLastMsg("Setelan & kalibrasi tersimpan permanen ke Flash!");
}

void muatSemuaDariFlash() {
  // Jika namespace v3 belum pernah disimpan, impor kalibrasi & balans mekanis dari v2 / lf14,
  // namun gunakan nilai Kp/Kd/KT baru khusus geometri 7-Zona (7 cm)!
  if (!prefs.isKey("init")) {
    Preferences v2;
    if (v2.begin("rob_chal_v2", true) && v2.isKey("init")) {
      calOK            = v2.getBool("calOK", true);
      calW[0]          = v2.getInt("w0", calW[0]); calW[1] = v2.getInt("w1", calW[1]); calW[2] = v2.getInt("w2", calW[2]);
      calB[0]          = v2.getInt("b0", calB[0]); calB[1] = v2.getInt("b1", calB[1]); calB[2] = v2.getInt("b2", calB[2]);
      BALANS           = v2.getFloat("bal", BALANS_DEFAULT);
      MIN_KANAN_FAKTOR = v2.getFloat("mkf", 1.0f);
      MS_DER_KANAN     = v2.getFloat("mdk", 4.44f);
      v2.end();
      Serial.println(F("[FLASH] Kalibrasi & balans diimpor ke mesin 7-Zona (v3)."));
    } else {
      v2.end();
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
  MS_DER_KANAN      = prefs.getFloat("mdk", MS_DER_DEFAULT);
  MS_DER_KIRI       = prefs.getFloat("mdl", MS_DER_KANAN);

  wallSpeed         = constrain(prefs.getInt("wspd", WALL_SPEED_DEF), PWM_MIN_GERAK + 4, 160);
  KpWall            = prefs.getFloat("kpw", KP_WALL_DEF);
  KdWall            = prefs.getFloat("kdw", KD_WALL_DEF);
  setpointWall      = prefs.getFloat("spw", SETPOINT_WALL_DEF);
  batasDepanWall    = prefs.getFloat("bdp", BATAS_DEPAN_WALL_DEF);
  durasiBelokWall   = prefs.getInt("tbw", DURASI_BELOK_WALL_DEF);
  avoidOutMs        = prefs.getInt("tout", AVOID_OUT_MS_DEF);
  avoidPassMs       = prefs.getInt("tpas", AVOID_PASS_MS_DEF);
  sudutKeluarWall = constrain(prefs.getInt("angout", WALL_KELUAR_DEG_DEF), 15, 120);
  sudutSejajarWall = constrain(prefs.getInt("angpar", WALL_SEJAJAR_DEG_DEF), 15, 120);
  sudutKembaliWall = constrain(prefs.getInt("angret", WALL_KEMBALI_DEG_DEF), 15, 120);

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
  MS_DER_KANAN      = MS_DER_DEFAULT;
  MS_DER_KIRI       = MS_DER_DEFAULT;

  wallSpeed         = WALL_SPEED_DEF;
  KpWall            = KP_WALL_DEF;
  KdWall            = KD_WALL_DEF;
  setpointWall      = SETPOINT_WALL_DEF;
  batasDepanWall    = BATAS_DEPAN_WALL_DEF;
  durasiBelokWall   = DURASI_BELOK_WALL_DEF;
  avoidOutMs        = AVOID_OUT_MS_DEF;
  avoidPassMs       = AVOID_PASS_MS_DEF;
  sudutKeluarWall = WALL_KELUAR_DEG_DEF;
  sudutSejajarWall = WALL_SEJAJAR_DEG_DEF;
  sudutKembaliWall = WALL_KEMBALI_DEG_DEF;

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
constexpr char KUNCI_PROFIL_V1[] = "profil_v1";
constexpr uint32_t VERSI_PROFIL_V1 = 1;
constexpr char KUNCI_PROFIL[] = "profil_v2";
constexpr uint32_t VERSI_PROFIL = 2;

template <typename T>
struct SetelanProfil {
  const char* key;
  T& nilai;
};

// Urutan ini menentukan format profil v2 di flash.
const SetelanProfil<float> pecahan[] = {
  {"pw", POWER_GARIS}, {"bal", BALANS}, {"mkf", MIN_KANAN_FAKTOR},
  {"kp", Kp}, {"kd", Kd}, {"kt", KT}, {"lu", LUAR_TIKUN}, {"dl", DALAM_TIKUN},
  {"kpw", KpWall}, {"kdw", KdWall}, {"spw", setpointWall}, {"bdp", batasDepanWall},
  {"mdk", MS_DER_KANAN}, {"mdl", MS_DER_KIRI}
};
const SetelanProfil<int> bulat[] = {
  {"rm", REM_MS}, {"wspd", wallSpeed}, {"tout", avoidOutMs}, {"tpas", avoidPassMs},
  {"tpush", pushKotakMs}, {"tmund", mundurGanjilMs}
};
const SetelanProfil<int> sudut[] = {
  {"angout", sudutKeluarWall}, {"angpar", sudutSejajarWall}, {"angret", sudutKembaliWall}
};
const SetelanProfil<bool> pilihan[] = {
  {"mt", MODE_TENGAH}, {"lr", LURUS_RATA}, {"bcab", belokCabangGanjil}, {"sfin", stopDiFinish}
};
constexpr int sudutDefault[] = {WALL_KELUAR_DEG_DEF, WALL_SEJAJAR_DEG_DEF, WALL_KEMBALI_DEG_DEF};

template <typename T, size_t N>
constexpr size_t jumlah(const T (&)[N]) { return N; }

struct DataProfil {
  uint32_t versi;
  float pecahan[jumlah(::pecahan)];
  int32_t bulat[jumlah(::bulat)];
  int32_t sudut[jumlah(::sudut)];
  uint32_t pilihan;
};

struct DataProfilV1 {
  uint32_t versi;
  float pecahan[jumlah(::pecahan) - 1];
  int32_t bulat[jumlah(::bulat)];
  int32_t sudut[jumlah(::sudut)];
  uint32_t pilihan;
};

bool dataProfilValid(const DataProfil& data) {
  if (data.versi != VERSI_PROFIL || (data.pilihan >> jumlah(pilihan)) != 0) return false;
  for (float nilai : data.pecahan) {
    if (!std::isfinite(nilai)) return false;
  }
  for (int32_t nilai : data.bulat) {
    if (nilai == INT32_MIN) return false;
  }
  for (int32_t nilai : data.sudut) {
    if (nilai == INT32_MIN) return false;
  }
  return true;
}

bool bacaProfilLama(Preferences& p, DataProfil& data) {
  data.versi = VERSI_PROFIL;
  for (size_t i = 0; i < jumlah(pecahan) - 1; ++i) {
    data.pecahan[i] = p.getFloat(pecahan[i].key, NAN);
  }
  data.pecahan[jumlah(pecahan) - 1] = p.isKey("mdl") ? p.getFloat("mdl", NAN) : data.pecahan[jumlah(pecahan) - 2];
  for (size_t i = 0; i < jumlah(bulat); ++i) {
    data.bulat[i] = p.getInt(bulat[i].key, INT32_MIN);
  }
  for (size_t i = 0; i < jumlah(sudut); ++i) {
    data.sudut[i] = p.isKey(sudut[i].key) ? p.getInt(sudut[i].key, INT32_MIN) : sudutDefault[i];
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
    DataProfilV1 v1{};
    if (p.getBytes(KUNCI_PROFIL_V1, &v1, sizeof(v1)) == sizeof(v1) && v1.versi == VERSI_PROFIL_V1) {
      data.versi = VERSI_PROFIL;
      for (size_t i = 0; i < jumlah(v1.pecahan); ++i) data.pecahan[i] = v1.pecahan[i];
      data.pecahan[jumlah(pecahan) - 1] = v1.pecahan[jumlah(v1.pecahan) - 1];
      for (size_t i = 0; i < jumlah(v1.bulat); ++i) data.bulat[i] = v1.bulat[i];
      for (size_t i = 0; i < jumlah(v1.sudut); ++i) data.sudut[i] = v1.sudut[i];
      data.pilihan = v1.pilihan;
      status = dataProfilValid(data) ? StatusProfil::Tersimpan : StatusProfil::Rusak;
    } else {
      status = StatusProfil::Rusak;
    }
  } else if (adaKunciProfil(p, pecahan) || adaKunciProfil(p, bulat) ||
             adaKunciProfil(p, sudut) || adaKunciProfil(p, pilihan)) {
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
  for (size_t i = 0; i < jumlah(sudut); ++i) sudut[i].nilai = constrain(data.sudut[i], 15, 120);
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
