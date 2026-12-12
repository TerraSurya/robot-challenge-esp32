#include "tuning_test.h"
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
static bool sedangRemUji;
static unsigned long remMulaiUji;

bool mulaiUjiTuning(UjiTuning uji, int arahKeluar, unsigned long now) {
  const bool ujiHitam = (uji == UjiTuning::TigaSensorMundur || uji == UjiTuning::TigaSensorPutar);
  if (robotAktif || modeManual || (ujiHitam && !calOK)) return false;

  jenisUji = uji;
  arahUji = arahKeluar;
  pwmUji = wallSpeed;
  ambangJarak = batasDepanWall;
  durasiUji = 0;
  menungguHitam = ujiHitam;
  waktuHitamAktif = false;
  sedangRemUji = false;
  remMulaiUji = 0;
  gerakMulai = now;
  sensorWallTerakhir = now - US_MS;
  sampelWall = 0;
  lastValidDepan = 999.0f;
  distDepan = 999.0f;
  stopR();

  switch (uji) {
    case UjiTuning::TigaSensorMundur: durasiUji = mundurGanjilMs; break;
    case UjiTuning::TigaSensorPutar:  arahUji = ARAH_BALIK; durasiUji = msSudut(180.0f, arahUji); break;
    case UjiTuning::WallBuka:         durasiUji = avoidOutMs; break;
    case UjiTuning::WallLewat:        durasiUji = avoidPassMs; break;
    case UjiTuning::WallKecepatan:    durasiUji = 1000; break;
    case UjiTuning::WallKeluar:       durasiUji = msSudut(sudutKeluarWall, arahUji); break;
    case UjiTuning::WallSejajar:     arahUji = -arahKeluar; durasiUji = msSudut(sudutSejajarWall, arahUji); break;
    case UjiTuning::WallKembali:     arahUji = -arahKeluar; durasiUji = msSudut(sudutKembaliWall, arahUji); break;
    case UjiTuning::WallPutar90:      durasiUji = msSudut(90.0f, arahUji); break;
    case UjiTuning::WallJarak:        break;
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
    if (!waktuHitamAktif || now - hitamMulai < SEMUA_HITAM_MS) return;

    menungguHitam = false;
    gerakMulai = now;
    statusLabelUI = "UJI GERAK 3 SENSOR";
    setLastMsg("Tiga sensor hitam terdeteksi. Uji gerak (%lu ms).", durasiUji);
  }

  if (sedangRemUji) {
    remR();
    if (now - remMulaiUji >= REM_MANUVER_MS) {
      hentikanRobot(now);
      setLastMsg("Uji gerak selesai (%lu ms + rem).", durasiUji);
    }
    return;
  }

  const bool cekJarak = jenisUji == UjiTuning::WallJarak;
  const bool maju = jenisUji == UjiTuning::WallBuka || jenisUji == UjiTuning::WallLewat ||
                    jenisUji == UjiTuning::WallKecepatan;
  if ((cekJarak || maju) && now - sensorWallTerakhir >= US_MS) {
    sensorWallTerakhir = now;
    updateSensorWall();
    if (distDepan <= ambangJarak) {
      sampelWall++;
      if ((maju && sampelWall >= 2) || sampelWall >= 3) {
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
  if (now - gerakMulai >= durasiUji) {
    sedangRemUji = true;
    remMulaiUji = now;
    remR();
    return;
  }

  if (maju) {
    setMotorWallHalus(pwmUji, pwmUji, 18.0f);
  } else if (jenisUji == UjiTuning::TigaSensorMundur) {
    const int base = max((int)PWM_MIN_GERAK + 14, (int)(SPEED_MAJU * POWER_MANUVER));
    setMotor(-(int)(base * TRIM_KIRI), -(int)(base * TRIM_KANAN));
  } else {
    putarTempat(arahUji);
  }
}
