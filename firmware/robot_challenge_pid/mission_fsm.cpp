#include "mission_fsm.h"
#include "advanced_tuning.h"
#include "mission_editor.h"
#include "config.h"
#include "motor_driver.h"
#include "sensors.h"
#include "line_follower.h"
#include "wall_follower.h"
#include "storage_nvs.h"
#include "tuning_test.h"

static bool          diagKoreksiAktif  = false;
static bool          remTransisiWall  = false;
static unsigned long tDiagKoreksiMulai = 0;
static uint8_t       diagKoreksiCount  = 0;
static uint8_t       sampelWallDekat   = 0;

static bool diManuverWall(StateMisi state) {
  return state >= ST_AVOID_TURN_OUT && state <= ST_AVOID_REJOIN_LINE;
}

void pindahState(StateMisi next, unsigned long now) {
  if (diManuverWall(next) && !diManuverWall(stateMisi)) {
    mulaiMotorWallMaju(now);
    sampelWallDekat = 0;
    tWallLoop = now - WALL_LOOP_MS;
    diagKoreksiCount = 0;
  }
  remTransisiWall = next == ST_AVOID_TURN_OUT;
  if (remTransisiWall) remR();
  stateMisi     = next;
  tStateMulai   = now;
  cntWallCorner = 0;
  cntWallAda    = 0;
  if (next == ST_IKUTI_GARIS) {
    resetPD();
    putihSejak       = 0;
    hitamPenuhSejak  = 0;
    finishPutihSejak = 0;
  }
  if (next == ST_AVOID_RETURN_DIAG) {
    diagKoreksiAktif  = false;
    tDiagKoreksiMulai = 0;
  }
}

static void pindahStateDenganRemWall(StateMisi next, unsigned long now) {
  remR();
  pindahState(next, now);
  remTransisiWall = true;
}

void resetMisiPenuh() {
  batalRancanganMisi();
  if (modeManual || stateMisi == ST_UJI_TUNING) hentikanRobot(millis());
  hitCount          = 0;
  obstaclePassCount = 0;
  hitDepan          = 0;
  arahTerakhir      = 0;
  tKebalCrossbar    = 0;
  tKebalHindar      = millis() + 800;
  modePelanSampai   = 0;
  statusLabelUI     = "LURUS STABIL";
  pindahState(ST_IKUTI_GARIS, millis());
}

static int manPWM_L, manPWM_R;
static unsigned long tManualMulai, tManualCmd;
static float manualPwmKiri, manualPwmKanan;
static unsigned long tManualMotor;

void mulaiManual(int kiri, int kanan, unsigned long now) {
  if (!modeManual) {
    tManualMulai = tManualMotor = now;
    manualPwmKiri = lastPwmL;
    manualPwmKanan = lastPwmR;
  }
  modeManual = true;
  manPWM_L = kiri;
  manPWM_R = kanan;
  tManualCmd = now;
}

void akhiriManual(unsigned long now) {
  if (!modeManual) return;
  modeManual = false;
  if (!robotAktif) {
    stopR();
    return;
  }
  lepasMotorManual();

  // Waktu yang dipakai manual tidak dihitung sebagai waktu gerak misi.
  const unsigned long jeda = now - tManualMulai;
  if (rancanganMisiAktif()) jedaRancanganMisi(jeda);
  tStateMulai += jeda;
  if (modePelanSampai > tManualMulai) modePelanSampai += jeda;
  if (diManuverWall(stateMisi)) {
    mulaiMotorWallMaju(now);
    sampelWallDekat = 0;
  }
  if (stateMisi == ST_AVOID_RETURN_DIAG && diagKoreksiAktif) tDiagKoreksiMulai += jeda;
  if (stateMisi == ST_IKUTI_GARIS) {
    resetPD();
    putihSejak = hitamPenuhSejak = finishPutihSejak = 0;
    hitDepan = 0;
  }
}

bool jalankanManual(unsigned long now) {
  if (modeManual && now - tManualCmd >= tuning.manualTimeout) akhiriManual(now);
  if (!modeManual) return false;
  if (tuning.manualRamp) {
    const float delta = 160.0f * min(40UL, now - tManualMotor) / tuning.manualRamp;
    manualPwmKiri += constrain((float)manPWM_L - manualPwmKiri, -delta, delta);
    manualPwmKanan += constrain((float)manPWM_R - manualPwmKanan, -delta, delta);
    setMotor((int)lroundf(manualPwmKiri), (int)lroundf(manualPwmKanan));
  } else {
    setMotor(manPWM_L, manPWM_R);
  }
  tManualMotor = now;
  return true;
}

void hentikanRobot(unsigned long now) {
  const bool misiEditor = rancanganMisiAktif();
  batalRancanganMisi();
  modeManual = false;
  robotAktif = false;
  stopR();
  if (misiEditor || stateMisi == ST_UJI_TUNING || diManuverWall(stateMisi)) pindahState(ST_IKUTI_GARIS, now);
}

void jalankanMisi(unsigned long now) {
  unsigned long elapsed = now - tStateMulai;
  const int arahKeluar = (arahHindar >= 0) ? 1 : -1;
  const int arahMasuk = -arahKeluar;
  if (diManuverWall(stateMisi) && !motorWallBisaBelok()) {
    hentikanRobot(now);
    statusLabelUI = "STOP SETELAN MOTOR WALL";
    setLastMsg("Batas PWM minimum motor terlalu tinggi untuk belok Wall halus.");
    return;
  }
  if (diManuverWall(stateMisi) && now - tWallLoop >= WALL_LOOP_MS) {
    tWallLoop = now;
    updateSensorWall();
    if (wallTerlaluDekat(sampelWallDekat)) {
      hentikanRobot(now);
      statusLabelUI = "STOP WALL TERLALU DEKAT";
      setLastMsg("Wall terlalu dekat (%.1f cm). Manuver dihentikan.", rawDistDepan);
      return;
    }
  }

  if (remTransisiWall) {
    if (elapsed < REM_MANUVER_MS) {
      remR();
      return;
    }
    remTransisiWall = false;
    tStateMulai = now;
    mulaiMotorWallMaju(now);
    elapsed = 0;
  }

  switch (stateMisi) {
    case ST_IKUTI_GARIS:
      prosesIkutiGaris(now);
      break;

    case ST_CARI_GARIS:
      prosesCariGaris(now, elapsed);
      break;

    case ST_PUSH_KOTAK: {
      subStatusGaris = "MAJU ";
      statusLabelUI  = "TANDA: MAJU (X)";
      if (elapsed < (unsigned long)pushKotakMs) {
        jalanLurus();
      } else if (elapsed < (unsigned long)(pushKotakMs + 90)) {
        remR();
      } else {
        stopR();
        pindahState(ST_TANDA_MUNDUR, now);
      }
      break;
    }

    case ST_TANDA_MUNDUR: {
      subStatusGaris = "MUND ";
      statusLabelUI  = "TANDA: MUNDUR (Y)";
      float g[3];
      bacaGelap(g);

      int base = tuning.tandaMundurPwm ? tuning.tandaMundurPwm :
                 max((int)PWM_MIN_GERAK + 14, (int)(SPEED_MAJU * POWER_MANUVER));
      int kor  = 0;
      if (g[1] < 0.25f) {
        if (g[0] > 0.30f && g[2] < 0.10f)      kor = +9;
        else if (g[2] > 0.30f && g[0] < 0.10f) kor = -9;
      }
      setMotor(-(int)((base + kor) * TRIM_KIRI), -(int)((base - kor) * TRIM_KANAN));

      if (elapsed >= (unsigned long)mundurGanjilMs) {
        remR();
        delay(60);
        stopR();
        tKebalCrossbar  = now + KEBAL_BALIK_MS;
        modePelanSampai = now + CARI_PELAN_MS_DEF;
        arahTerakhir    = 0;
        pindahState(ST_IKUTI_GARIS, now);
        zonaGaris       = ZONA_TENGAH_B;
        setLastMsg("Mundur %dms selesai! Mode pelan mencari jalur (%dms).",
                   mundurGanjilMs, CARI_PELAN_MS_DEF);
      }
      break;
    }

    case ST_AVOID_TURN_OUT: {
      subStatusGaris = (arahKeluar < 0) ? "AV-OL" : "AV-OR";
      statusLabelUI  = (arahKeluar < 0) ? "HINDAR KIRI (KELUAR)" : "HINDAR KANAN (KELUAR)";
      const unsigned long durasi = msSudutWall(wallSudut1, arahKeluar);
      setMotorWallMaju(wallSpeed, arahKeluar, bukaanBelokWall(elapsed, durasi), now);
      if (elapsed >= durasi) pindahStateDenganRemWall(ST_AVOID_OUT_STRAIGHT, now);
      break;
    }

    case ST_AVOID_OUT_STRAIGHT: {
      subStatusGaris = "AV-OS";
      statusLabelUI  = "MAJU BUKA JALUR";
      const bool jalurTerhalang = distDepan > 0.5f && distDepan <= batasDepanWall;
      if (jalurTerhalang) {
        setMotorWallMaju(wallSpeed, arahKeluar, 1.0f, now);
        if (elapsed >= (unsigned long)avoidOutMs) {
          hentikanRobot(now);
          statusLabelUI = "STOP JALUR WALL TERHALANG";
          setLastMsg("Jalur buka Wall masih terhalang (%.1f cm). Manuver dihentikan.", distDepan);
        }
      } else {
        setMotorWallMaju(wallSpeed, 0, 0.0f, now);
        if (elapsed >= (unsigned long)avoidOutMs) pindahStateDenganRemWall(ST_AVOID_TURN_PARALLEL, now);
      }
      break;
    }

    case ST_AVOID_TURN_PARALLEL: {
      subStatusGaris = "AV-TP";
      statusLabelUI  = "SEJAJAR WALL 30CM";
      const unsigned long durasi = msSudutWall(wallSudut2, arahMasuk);
      setMotorWallMaju(wallSpeed, arahMasuk, bukaanBelokWall(elapsed, durasi, 1), now, 1);
      if (elapsed >= durasi) pindahStateDenganRemWall(ST_AVOID_PASS_PARALLEL, now);
      break;
    }

    case ST_AVOID_PASS_PARALLEL: {
      subStatusGaris = "AV-PS";
      statusLabelUI  = "LEWATI WALL 30CM";
      float g[3];
      bacaGelap(g);
      if (g[0] <= 0.05f && g[1] <= 0.05f && g[2] <= 0.05f) avoidLineLeft = true;

      const bool perluKoreksi = distDepan > 0.5f && distDepan <= batasDepanWall - 2.0f;
      if (perluKoreksi) setMotorWallMaju(wallSpeed, arahKeluar, 1.0f, now);
      else              setMotorWallMaju(wallSpeed, 0, 0.0f, now);

      if (elapsed > (unsigned long)(avoidPassMs * 65 / 100) &&
          (g[0] > SISI_ON || g[1] >= TENGAH_ADA || g[2] > SISI_ON)) {
        pindahStateDenganRemWall(ST_AVOID_REJOIN_LINE, now);
      } else if (elapsed >= (unsigned long)avoidPassMs) {
        pindahStateDenganRemWall(ST_AVOID_RETURN_DIAG, now);
      }
      break;
    }

    case ST_AVOID_RETURN_DIAG: {
      subStatusGaris = "AV-DG";
      statusLabelUI  = "KEMBALI KE JALUR";
      float g[3];
      bacaGelap(g);
      const bool adaGaris = g[0] > SISI_ON || g[1] >= TENGAH_ADA || g[2] > SISI_ON;

      if (diagKoreksiAktif) {
        const unsigned long tKor = now - tDiagKoreksiMulai;
        const unsigned long tBelokBalik = msSudutWall(wallSudut3 * 0.5f, arahKeluar);
        if (tKor < tBelokBalik) {
          setMotorWallMaju(wallSpeed, arahKeluar, bukaanBelokWall(tKor, tBelokBalik, 2), now, 2);
        } else if (tKor < tBelokBalik + REM_MANUVER_MS) {
          remR();
        } else {
          setMotorWallMaju(wallSpeed, 0, 0.0f, now);
          if (adaGaris) pindahStateDenganRemWall(ST_AVOID_REJOIN_LINE, now);
          else if (tKor >= tBelokBalik + REM_MANUVER_MS + 400) pindahStateDenganRemWall(ST_AVOID_RETURN_DIAG, now);
        }
        break;
      }

      const unsigned long durasi = msSudutWall(wallSudut3, arahMasuk);
      if (elapsed < durasi) {
        setMotorWallMaju(wallSpeed, arahMasuk, bukaanBelokWall(elapsed, durasi, 2), now, 2);
        break;
      }

      setMotorWallMaju(wallSpeed, 0, 0.0f, now);
      if (distDepan > 0.5f && distDepan <= batasDepanWall && diagKoreksiCount < 3) {
        diagKoreksiCount++;
        diagKoreksiAktif = true;
        tDiagKoreksiMulai = now;
      } else if (adaGaris) {
        pindahStateDenganRemWall(ST_AVOID_REJOIN_LINE, now);
      } else if (elapsed - durasi >= 2600UL) {
        arahTerakhir = arahMasuk;
        obstaclePassCount++;
        tSelesaiAvoid = now;
        pindahState(ST_CARI_GARIS, now);
      }
      break;
    }

    case ST_AVOID_REJOIN_LINE: {
      subStatusGaris = "JOIN ";
      statusLabelUI  = "KEMBALI KE GARIS";
      if (elapsed < 85) {
        setMotorWallMaju(wallSpeed, 0, 0.0f, now);
      } else {
        const unsigned long tTurn = elapsed - 85;
        setMotorWallMaju(wallSpeed, arahKeluar, bukaanBelokWall(tTurn, 1500, 2), now, 2);
        float g[3]; bacaGelap(g);
        const float gLead = (arahKeluar < 0) ? g[0] : g[2];
        const bool ketemuGaris = tTurn >= 130 && (g[1] >= TENGAH_ADA || gLead >= 0.30f);
        if (ketemuGaris || tTurn >= 1500) {
          obstaclePassCount++;
          tSelesaiAvoid  = now;
          tKebalCrossbar = now + 1200;
          tKebalHindar   = now + 1500;
          arahTerakhir   = arahKeluar;
          if (ketemuGaris) {
            setLastMsg("Wall 30cm #%d dilewati! Kembali ke Line PID stabil.", obstaclePassCount);
            pindahState(ST_IKUTI_GARIS, now);
            if (g[1] < TENGAH_ADA) zonaGaris = (arahKeluar < 0) ? ZONA_SENSOR_A : ZONA_SENSOR_C;
          } else {
            pindahState(ST_CARI_GARIS, now);
          }
        }
      }
      break;
    }

    case ST_FINISH_STOP:
      subStatusGaris = "FINSH";
      statusLabelUI  = "FINISH SELESAI";
      stopR();
      break;

    case ST_UJI_TUNING:
      jalankanUjiTuning(now);
      break;

    case ST_TES_LURUS: {
      subStatusGaris = "TES  ";
      statusLabelUI  = "TES JALAN LURUS";
      if (elapsed < TES_LURUS_MS) {
        jalanLurus();
      } else {
        stopR();
        robotAktif = false;
        setLastMsg("Tes lurus selesai. Serong kanan->BALANS+, serong kiri->BALANS-.");
        pindahState(ST_IKUTI_GARIS, now);
      }
      break;
    }

    case ST_KALIBRASI: {
      subStatusGaris = "KALIB";
      statusLabelUI  = "KALIBRASI 6 DETIK";
      stopR();
      for (int i = 0; i < 3; i++) {
        int a = bacaA(i);
        if (a < calMinTmp[i]) calMinTmp[i] = a;
        if (a > calMaxTmp[i]) calMaxTmp[i] = a;
      }
      if (elapsed >= KALIB_MS) {
        bool ok = true;
        for (int i = 0; i < 3; i++) {
          if (abs(calMaxTmp[i] - calMinTmp[i]) < 200) ok = false;
        }
        if (ok) {
          for (int i = 0; i < 3; i++) {
            calW[i] = calMinTmp[i];
            calB[i] = calMaxTmp[i];
          }
          calOK = true;
          const bool tersimpan = simpanKalibrasiNVS();
          bumpConfigRev();
          if (tersimpan) {
            setLastMsg("Kalibrasi OK & Tersimpan! P:[%d,%d,%d] H:[%d,%d,%d]",
                       calW[0], calW[1], calW[2], calB[0], calB[1], calB[2]);
          } else {
            setLastMsg("Kalibrasi aktif tetapi gagal disimpan ke Flash.");
          }
        } else {
          setLastMsg("Kalibrasi GAGAL: selisih hitam-putih < 200. Geser lewati garis!");
        }
        robotAktif = false;
        pindahState(ST_IKUTI_GARIS, now);
      }
      break;
    }
  }
}
