#include "tuning_test.h"
#include "advanced_tuning.h"
#include "line_follower.h"
#include "mission_fsm.h"
#include "motor_driver.h"
#include "sensors.h"

static constexpr unsigned long SIAGA_MAKS_MS = 30000;
static UjiTuning jenisUji;
static unsigned long durasiUji;
static unsigned long gerakMulai;
static unsigned long hitamMulai;
static unsigned long sensorWallTerakhir;
static float ambangJarak;
static int arahUji;
static int pwmUji;
static uint8_t sampelWall;
static bool menungguHitam;
static bool waktuHitamAktif;
static bool sudahDiAtasGaris;
static bool sedangRemUji;
static bool gerakTuntas;
static unsigned long remMulaiUji;

bool ujiGerakTuntas() { return gerakTuntas; }

bool mulaiUjiTuning(UjiTuning uji, int arahKeluar, unsigned long now) {
  const bool ujiHitam = (uji == UjiTuning::TigaSensorMundur || uji == UjiTuning::TigaSensorPutar);
  if (robotAktif || modeManual || ((ujiHitam || uji == UjiTuning::CariJalur ||
                                   uji == UjiTuning::SensorFinish) && !calOK)) return false;

  jenisUji = uji;
  arahUji = arahKeluar;
  pwmUji = kecepatanJalanWall();
  ambangJarak = batasDepanWall;
  durasiUji = 0;
  menungguHitam = ujiHitam;
  waktuHitamAktif = false;
  sudahDiAtasGaris = false;
  sedangRemUji = false;
  gerakTuntas = false;
  remMulaiUji = 0;
  gerakMulai = now;
  sensorWallTerakhir = now - US_MS;
  sampelWall = 0;
  lastValidDepan = 999.0f;
  distDepan = 999.0f;
  stopR();
  mulaiMotorWallMaju(now);

  switch (uji) {
    case UjiTuning::TigaSensorMundur: durasiUji = mundurGanjilMs; break;
    case UjiTuning::TigaSensorPutar:  arahUji = ARAH_BALIK; durasiUji = msSudut(180.0f, arahUji); break;
    case UjiTuning::WallKecepatan:    durasiUji = 1000; break;
    case UjiTuning::WallSudut:        durasiUji = (unsigned long)wallClearanceMs + REM_MANUVER_MS + WALL_PRE_SWING_STOP_MS + max(250UL, (unsigned long)durasiBelokWall); break;
    case UjiTuning::WallSwing90:      durasiUji = max(250UL, (unsigned long)durasiBelokWall); break;
    case UjiTuning::WallJarak:        break;
    case UjiTuning::CariJalur:        durasiUji = 3000; break;
    case UjiTuning::SensorFinish:     durasiUji = SIAGA_MAKS_MS; break;
    case UjiTuning::WallPutar90:      durasiUji = msSudut(90.0f, arahUji); break;
    // [ARCHIVE STATIC WALL] Uji gerak trapesium statis (dinonaktifkan)
#if 0
    case UjiTuning::WallBuka:         durasiUji = avoidOutMs; break;
    case UjiTuning::WallLewat:        durasiUji = avoidPassMs; break;
    case UjiTuning::WallKeluar:       durasiUji = msSudutWall(wallSudut1, arahUji); break;
    case UjiTuning::WallSejajar:      arahUji = -arahKeluar; durasiUji = msSudutWall(wallSudut2, arahUji); break;
    case UjiTuning::WallKembali:      arahUji = -arahKeluar; durasiUji = msSudutWall(wallSudut3, arahUji); break;
#else
    case UjiTuning::WallBuka:
    case UjiTuning::WallLewat:
    case UjiTuning::WallKeluar:
    case UjiTuning::WallSejajar:
    case UjiTuning::WallKembali:
      return false;
#endif
  }

  robotAktif = true;
  pindahState(ST_UJI_TUNING, now);
  if (ujiHitam) {
    statusLabelUI = "SIAGA 3 SENSOR HITAM";
    setLastMsg("Siaga %s selama 30 detik.", uji == UjiTuning::TigaSensorMundur ? "mundur" : "putar 180");
  } else if (uji == UjiTuning::WallJarak) {
    statusLabelUI = "UJI AMBANG JARAK";
    setLastMsg("Dekatkan dinding sampai ambang %.1f cm.", ambangJarak);
  } else {
    statusLabelUI = "UJI GERAK WALL";
    setLastMsg("Uji Wall berjalan (%lu ms).", durasiUji);
  }
  return true;
}

void jalankanUjiTuning(unsigned long now) {
  if (jenisUji == UjiTuning::CariJalur) {
    if (now - sensorWallTerakhir >= US_MS) {
      sensorWallTerakhir = now;
      distDepan = bacaJarakEMA(TRIG_DEPAN, ECHO_DEPAN, lastValidDepan, US_TIMEOUT_DEPAN);
      lastValidDepan = (distDepan < 75.0f) ? distDepan : 999.0f;
      if (wallTerlaluDekat(sampelWall)) {
        hentikanRobot(now);
        setLastMsg("Uji cari garis dihentikan karena Wall dekat.");
        return;
      }
    }
    if (now - gerakMulai >= durasiUji) {
      hentikanRobot(now);
      setLastMsg("Garis belum ditemukan dalam 3 detik.");
    } else {
      prosesCariGaris(now, now - gerakMulai);
      if (stateMisi == ST_IKUTI_GARIS) {
        hentikanRobot(now);
        remSampai = 0;
        setLastMsg("Uji selesai: garis ditemukan.");
      }
    }
    return;
  }
  if (jenisUji == UjiTuning::SensorFinish) {
    float g[3];
    bacaGelap(g);
    const bool putih = g[0] < SISI_ON && g[1] < TENGAH_ADA && g[2] < SISI_ON;
    if (!putih) sudahDiAtasGaris = true;
    const bool finish = sudahDiAtasGaris && putih;
    if (finish && !waktuHitamAktif) hitamMulai = now;
    waktuHitamAktif = finish;
    const bool terdeteksi = finish && now - hitamMulai >= tuning.finishKonfirmasi;
    if (terdeteksi || now - gerakMulai >= durasiUji) {
      hentikanRobot(now);
      setLastMsg(terdeteksi ? "Uji selesai: sensor membaca finish." : "Uji sensor finish habis.");
    }
    return;
  }
  if (menungguHitam) {
    float g[3];
    bacaGelap(g);
    if (!semuaSensorHitam(g)) {
      waktuHitamAktif = false;
    } else if (!waktuHitamAktif) {
      waktuHitamAktif = true;
      hitamMulai = now;
    }
    if (now - tStateMulai >= SIAGA_MAKS_MS) {
      hentikanRobot(now);
      setLastMsg("Siaga 3 sensor habis. Tekan Siaga untuk mengulang.");
      return;
    }
    if (!waktuHitamAktif || now - hitamMulai < tuning.tandaKonfirmasi) return;

    menungguHitam = false;
    gerakMulai = now;
    statusLabelUI = "UJI GERAK 3 SENSOR";
    setLastMsg("Tiga sensor hitam terdeteksi. Uji gerak (%lu ms).", durasiUji);
  }

  if (sedangRemUji) {
    remR();
    if (now - remMulaiUji >= REM_MANUVER_MS) {
      hentikanRobot(now);
      gerakTuntas = true;
      setLastMsg("Uji gerak selesai (%lu ms + rem).", durasiUji);
    }
    return;
  }

  const bool cekJarak = jenisUji == UjiTuning::WallJarak;
  const bool maju = jenisUji == UjiTuning::WallKecepatan;
  const bool ujiSudut = jenisUji == UjiTuning::WallSudut;
  const bool ujiSwing = jenisUji == UjiTuning::WallSwing90;
  const bool ujiPutar90 = jenisUji == UjiTuning::WallPutar90;
  if ((cekJarak || maju || ujiSudut || ujiSwing || ujiPutar90) && now - sensorWallTerakhir >= US_MS) {
    sensorWallTerakhir = now;
    updateSensorWall(0);
    if (ujiSudut || ujiSwing || ujiPutar90) {
      if (wallTerlaluDekat(sampelWall)) {
        hentikanRobot(now);
        setLastMsg("Wall terlalu dekat (%.1f cm). Uji dihentikan.", rawDistDepan);
        return;
      }
    } else if (distDepan <= ambangJarak) {
      sampelWall++;
      if (maju || sampelWall >= 3) {
        remR();
        delay(REM_MANUVER_MS);
        hentikanRobot(millis());
        setLastMsg("Wall terdeteksi %.1f cm (ambang %.1f cm).", distDepan, ambangJarak);
        return;
      }
    } else {
      sampelWall = 0;
    }
  }

  if (cekJarak) {
    if (now - tStateMulai >= SIAGA_MAKS_MS) {
      hentikanRobot(now);
      setLastMsg("Uji ambang jarak habis. Tekan Run untuk mengulang.");
    }
    return;
  }
  const unsigned long elapsed = now - gerakMulai;
  if (elapsed >= durasiUji) {
    sedangRemUji = true;
    remMulaiUji = now;
    remR();
    return;
  }

  if (maju) {
    setMotorWallHalus(pwmUji, pwmUji, 16.0f);
  } else if (ujiSudut) {
    if (elapsed < (unsigned long)wallClearanceMs) {
      setMotorWallHalus(pwmUji, pwmUji, 16.0f);
    } else if (elapsed < (unsigned long)wallClearanceMs + REM_MANUVER_MS) {
      remR();
    } else if (elapsed < (unsigned long)wallClearanceMs + REM_MANUVER_MS + WALL_PRE_SWING_STOP_MS) {
      stopR();
    } else {
      // Front-Swing pelan 90° setelah berhenti penuh, persis FSM ST_UWALL_CORNER_WRAP
      putarSwingWall(arahUji);
    }
  } else if (ujiSwing) {
    putarSwingWall(arahUji);
  } else if (jenisUji == UjiTuning::TigaSensorMundur) {
    const int base = tuning.tandaMundurPwm ? tuning.tandaMundurPwm :
                     max((int)PWM_MIN_GERAK + 14, (int)(SPEED_MAJU * POWER_MANUVER));
    setMotor(-(int)(base * TRIM_KIRI), -(int)(base * TRIM_KANAN));
  } else {
    putarTempat(arahUji);
  }
}
