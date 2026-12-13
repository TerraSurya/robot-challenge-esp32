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

static bool          remTransisiWall  = false;
static uint8_t       cntTerjepit3Sisi = 0;

// [ARCHIVE STATIC WALL] Variabel bantu manuver trapesium statis (dikomentari, tidak dihapus)
#if 0
static bool          diagKoreksiAktif  = false;
static unsigned long tDiagKoreksiMulai = 0;
static uint8_t       diagKoreksiCount  = 0;
static uint8_t       sampelWallDekat   = 0;
#endif

static bool diManuverWall(StateMisi state) {
  return (state >= ST_UWALL_TURN_OUT && state <= ST_UWALL_REJOIN_LINE) ||
         (state >= ST_AVOID_TURN_OUT && state <= ST_AVOID_REJOIN_LINE);
}

void pindahState(StateMisi next, unsigned long now) {
  const bool masukWallBaru = diManuverWall(next) && !diManuverWall(stateMisi);
  if (masukWallBaru) {
    tWallLoop = now - WALL_LOOP_MS;
    cntTerjepit3Sisi = 0;
    cntWallFront = 0;
  }
  if (!diManuverWall(next)) {
    wallSideAktif = 0;
    wallStandaloneMode = false;
  }
  remTransisiWall = (next == ST_UWALL_TURN_OUT && !diManuverWall(stateMisi));
  if (remTransisiWall) remR();

  stateMisi     = next;
  tStateMulai   = now;
  cntWallCorner = 0;
  cntWallAda    = 0;
  cntWallFront  = 0;

  if (next == ST_IKUTI_GARIS) {
    resetPD();
    putihSejak       = 0;
    hitamPenuhSejak  = 0;
    finishPutihSejak = 0;
  }
  if (next == ST_UWALL_FOLLOW_PID) {
    resetWallPID();
  }
#if 0 // [ARCHIVE STATIC WALL]
  if (next == ST_AVOID_RETURN_DIAG) {
    diagKoreksiAktif  = false;
    tDiagKoreksiMulai = 0;
  }
#endif
}

static void pindahStateDenganRemWall(StateMisi next, unsigned long now) {
  remR();
  pindahState(next, now);
  remTransisiWall = true;
}

void mulaiHindarWallUltrasonik(int8_t arahDefault, bool standalone, unsigned long now) {
  hitDepan           = 0;
  avoidLineLeft      = false;
  avoidCorners       = 0;
  cntWallCorner      = 0;
  cntWallAda         = 0;
  cntWallFront       = 0;
  cntTerjepit3Sisi   = 0;
  tAvoidTotalMulai   = now;
  wallStandaloneMode = standalone;
  resetWallPID();
  resetFilterWall();

  // Baca ketiga sensor penuh sekali saat baru masuk mode Wall
  bacaSemuaSensorWallPenuh();

  int8_t arahDipilih = (arahDefault >= 0) ? +1 : -1;
  if (!standalone) {
    // Fail-safe < 10 cm: jika sisi tujuan benar-benar terblokir mepet (<10cm) dan sisi lawan lapang (>22cm), balik arah!
    const float dTujuan = (arahDipilih < 0) ? distKiri : distKanan;
    const float dLawan  = (arahDipilih < 0) ? distKanan : distKiri;
    if (dTujuan > 0.5f && dTujuan < WALL_FAILSAFE_BLOCK_CM && dLawan > WALL_FAILSAFE_OPEN_CM) {
      arahDipilih = -arahDipilih;
      setLastMsg("Fail-safe <10cm! Sisi %s terblokir (%.1fcm) -> Hindar %s!",
                 (arahDefault < 0) ? "KIRI" : "KANAN", dTujuan,
                 (arahDipilih < 0) ? "KIRI" : "KANAN");
    }
  }

  arahHindar    = arahDipilih;
  wallSideAktif = (arahHindar < 0) ? +1 : -1; // Keluar Kiri -> susur US Kanan (+1); Keluar Kanan -> susur US Kiri (-1)

  if (standalone) {
    const float dSide = (wallSideAktif < 0) ? distKiri : distKanan;
    if (distDepan <= batasDepanWall) {
      pindahState(ST_UWALL_TURN_OUT, now);
    } else if (dSide <= WALL_DETECT_MAX_CM) {
      pindahState(ST_UWALL_FOLLOW_PID, now);
    } else {
      pindahState(ST_UWALL_ACQUIRE, now);
    }
    setLastMsg("Mode Susur Wall %s aktif (US %s | Setpoint %.1fcm).",
               (wallSideAktif < 0) ? "KIRI" : "KANAN",
               (wallSideAktif < 0) ? "KIRI" : "KANAN", setpointWall);
  } else {
    pindahState(ST_UWALL_TURN_OUT, now);
  }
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
    resetWallPID();
    cntTerjepit3Sisi = 0;
  }
#if 0 // [ARCHIVE STATIC WALL]
  if (stateMisi == ST_AVOID_RETURN_DIAG && diagKoreksiAktif) tDiagKoreksiMulai += jeda;
#endif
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
  const int8_t arahKeluar = (arahHindar >= 0) ? +1 : -1;
  const int8_t arahMasuk  = -arahKeluar;
  const int8_t wallSide   = (wallSideAktif != 0) ? wallSideAktif : arahMasuk;

  if (remTransisiWall) {
    if (elapsed < REM_MANUVER_MS) {
      remR();
      return;
    }
    remTransisiWall = false;
    tStateMulai = now;
    elapsed = 0;
  }

  // Update 3 sensor ultrasonik HANYA ketika robot berada di mode/fase Wall!
  bool wallTickReady = false;
  float dtWall = WALL_LOOP_MS / 1000.0f;
  if (diManuverWall(stateMisi) && stateMisi != ST_UWALL_REJOIN_LINE) {
    if (now - tWallLoop >= WALL_LOOP_MS) {
      dtWall = (float)(now - tWallLoop) / 1000.0f;
      tWallLoop = now;
      updateSensorWall(wallSide);
      wallTickReady = true;

      // Pengaman darurat jika benar-benar terkurung rapat di ketiga sisi (< 9.5 cm)
      if (distDepan <= 9.5f && distKiri <= 9.5f && distKanan <= 9.5f) {
        if (++cntTerjepit3Sisi >= 3) {
          hentikanRobot(now);
          statusLabelUI = "STOP TERKURUNG 3 SISI";
          setLastMsg("Robot terkurung 3 sisi (D:%.1f L:%.1f R:%.1f). Dihentikan.",
                     distDepan, distKiri, distKanan);
          return;
        }
      } else {
        cntTerjepit3Sisi = 0;
      }
    }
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

    // ========================================================================
    //   [ARCHIVE] ALGORITMA WALL FOLLOWER STATIS (DIKOMENTARI, TIDAK DIHAPUS)
    //   Arsip lengkap juga tersedia di git branch: archive/static-wall-main
    // ========================================================================
#if 0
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
#endif

    // ========================================================================
    //   ALGORITMA WALL FOLLOWER 3-SENSOR ULTRASONIK (DEPAN + KIRI + KANAN)
    //   Simetris untuk Berangkat (Susur US Kanan) & Pulang (Susur US Kiri)
    //   Hanya aktif di Mode Wall (nol overhead pada 7-Zone Line Follower)
    // ========================================================================
    case ST_UWALL_TURN_OUT: {
      subStatusGaris = (arahKeluar < 0) ? "UW-OL" : "UW-OR";
      statusLabelUI  = (arahKeluar < 0) ? "WALL: PUTAR KIRI (US)" : "WALL: PUTAR KANAN (US)";

      if (!wallStandaloneMode) {
        float g[3]; bacaGelap(g);
        if (g[0] <= 0.05f && g[1] <= 0.05f && g[2] <= 0.05f) avoidLineLeft = true;
      }

      // Putar di tempat menjauhi muka obstacle agar hidung tidak maju menabrak dinding
      putarTempat(arahKeluar);

      if (wallTickReady) {
        const float distSide     = (wallSide < 0) ? distKiri : distKanan;
        const bool  depanLapang  = (distDepan > batasDepanWall + 8.0f);
        const unsigned long minTurnMs  = 220UL;
        const unsigned long normTurnMs = max(320UL, msSudut(72.0f, arahKeluar));
        const unsigned long maxTurnMs  = max(600UL, msSudut(105.0f, arahKeluar));

        if (distSide <= WALL_DETECT_MAX_CM) cntWallAda++;
        else                                cntWallAda = 0;

        if (elapsed >= minTurnMs && depanLapang && cntWallAda >= 2) {
          pindahStateDenganRemWall(ST_UWALL_FOLLOW_PID, now);
          break;
        }
        if ((elapsed >= normTurnMs && depanLapang) || elapsed >= maxTurnMs) {
          pindahStateDenganRemWall((distSide <= WALL_DETECT_MAX_CM) ? ST_UWALL_FOLLOW_PID : ST_UWALL_ACQUIRE, now);
          break;
        }
      }
      break;
    }

    case ST_UWALL_ACQUIRE: {
      subStatusGaris = (wallSide < 0) ? "UW-AL" : "UW-AR";
      statusLabelUI  = (wallSide < 0) ? "WALL: CARI DINDING KIRI" : "WALL: CARI DINDING KANAN";

      if (!wallStandaloneMode) {
        float g[3]; bacaGelap(g);
        if (g[0] <= 0.05f && g[1] <= 0.05f && g[2] <= 0.05f) avoidLineLeft = true;
        if (avoidLineLeft && (avoidCorners >= 1 || (now - tAvoidTotalMulai > 1100UL))) {
          if (g[0] > SISI_ON || g[1] >= TENGAH_ADA || g[2] > SISI_ON) {
            pindahStateDenganRemWall(ST_UWALL_REJOIN_LINE, now);
            break;
          }
        }
      }

      if (wallTickReady) {
        const float distSide = (wallSide < 0) ? distKiri : distKanan;
        if (distDepan <= WALL_EMERGENCY_CM || (distDepan <= batasDepanWall && ++cntWallFront >= 2)) {
          pindahStateDenganRemWall(ST_UWALL_TURN_OUT, now);
          break;
        } else if (distDepan > batasDepanWall) {
          cntWallFront = 0;
        }

        if (distSide <= min(setpointWall + 3.0f, WALL_DETECT_MAX_CM) ||
            (distSide <= WALL_DETECT_MAX_CM && ++cntWallAda >= 2)) {
          pindahState(ST_UWALL_FOLLOW_PID, now);
          break;
        } else if (distSide > WALL_DETECT_MAX_CM) {
          cntWallAda = 0;
        }

        if (elapsed < 500UL || (wallStandaloneMode && elapsed >= 1400UL)) {
          setMotorWallHalus(wallSpeed, wallSpeed, 12.0f);
        } else {
          // Lengkung halus mengarah ke sisi dinding (arahMasuk) untuk menangkap dinding / garis
          const int vDalam = max(PWM_MIN_GERAK, wallSpeed - 14);
          const int vLuar  = min(195, wallSpeed + 10);
          if (arahMasuk > 0) setMotorWallHalus(vLuar, vDalam, 12.0f);
          else               setMotorWallHalus(vDalam, vLuar, 12.0f);
        }

        if (!wallStandaloneMode && elapsed >= 2600UL) {
          arahTerakhir = arahMasuk;
          obstaclePassCount++;
          tSelesaiAvoid = now;
          pindahState(ST_CARI_GARIS, now);
          break;
        }
      }
      break;
    }

    case ST_UWALL_FOLLOW_PID: {
      subStatusGaris = (wallSide < 0) ? "UW-FL" : "UW-FR";
      statusLabelUI  = (wallSide < 0) ? "SUSUR WALL KIRI (PID)" : "SUSUR WALL KANAN (PID)";

      if (!wallStandaloneMode) {
        float g[3]; bacaGelap(g);
        if (g[0] <= 0.05f && g[1] <= 0.05f && g[2] <= 0.05f) avoidLineLeft = true;
        if (avoidLineLeft && (avoidCorners >= 1 || (now - tAvoidTotalMulai > 1100UL))) {
          if (g[0] > SISI_ON || g[1] >= TENGAH_ADA || g[2] > SISI_ON) {
            pindahStateDenganRemWall(ST_UWALL_REJOIN_LINE, now);
            break;
          }
        }
      }

      if (wallTickReady) {
        const float distSide   = (wallSide < 0) ? distKiri : distKanan;
        const float wallLostCm = max((float)WALL_DETECT_MAX_CM, setpointWall + WALL_LOST_DELTA_CM);

        // Prioritas Keselamatan #1: Halangan di depan
        if (distDepan <= WALL_EMERGENCY_CM || (distDepan <= batasDepanWall && ++cntWallFront >= 2)) {
          pindahStateDenganRemWall(ST_UWALL_TURN_OUT, now);
          break;
        } else if (distDepan > batasDepanWall) {
          cntWallFront = 0;
        }

        // Deteksi sudut luar (dinding samping lepas selama 2 siklus berturut-turut)
        if (distSide > wallLostCm && distDepan > (batasDepanWall + 4.0f)) {
          if (++cntWallCorner >= 2) {
            pindahState(ST_UWALL_CORNER_CLEAR, now);
            break;
          }
        } else {
          cntWallCorner = 0;
        }

        jalankanWallPID(dtWall, wallSide);
      }
      break;
    }

    case ST_UWALL_CORNER_CLEAR: {
      subStatusGaris = "UW-CL";
      statusLabelUI  = "CLEARANCE SUDUT WALL";

      if (!wallStandaloneMode) {
        float g[3]; bacaGelap(g);
        if (g[0] <= 0.05f && g[1] <= 0.05f && g[2] <= 0.05f) avoidLineLeft = true;
        if (avoidLineLeft && (avoidCorners >= 1 || (now - tAvoidTotalMulai > 1100UL))) {
          if (g[0] > SISI_ON || g[1] >= TENGAH_ADA || g[2] > SISI_ON) {
            pindahStateDenganRemWall(ST_UWALL_REJOIN_LINE, now);
            break;
          }
        }
      }

      if (wallTickReady) {
        const float distSide = (wallSide < 0) ? distKiri : distKanan;
        if (distDepan <= WALL_EMERGENCY_CM || (distDepan <= batasDepanWall && ++cntWallFront >= 2)) {
          pindahStateDenganRemWall(ST_UWALL_TURN_OUT, now);
          break;
        } else if (distDepan > batasDepanWall) {
          cntWallFront = 0;
        }

        // Pembatalan false corner bila dinding samping muncul lagi (2x konfirmasi)
        if (distSide <= WALL_DETECT_MAX_CM - 2.0f) {
          if (++cntWallAda >= 2) {
            pindahState(ST_UWALL_FOLLOW_PID, now);
            break;
          }
        } else {
          cntWallAda = 0;
        }

        setMotorWallHalus(wallSpeed, wallSpeed, 16.0f);

        if (elapsed >= (unsigned long)wallClearanceMs) {
          pindahStateDenganRemWall(ST_UWALL_CORNER_WRAP, now);
          break;
        }
      }
      break;
    }

    case ST_UWALL_CORNER_WRAP: {
      subStatusGaris = (arahMasuk < 0) ? "UW-WL" : "UW-WR";
      statusLabelUI  = (arahMasuk < 0) ? "PIVOT SUDUT KIRI 90°" : "PIVOT SUDUT KANAN 90°";

      if (!wallStandaloneMode) {
        float g[3]; bacaGelap(g);
        if (g[0] <= 0.05f && g[1] <= 0.05f && g[2] <= 0.05f) avoidLineLeft = true;
        if (avoidLineLeft && (avoidCorners >= 1 || (now - tAvoidTotalMulai > 1100UL))) {
          if (g[0] > SISI_ON || g[1] >= TENGAH_ADA || g[2] > SISI_ON) {
            pindahStateDenganRemWall(ST_UWALL_REJOIN_LINE, now);
            break;
          }
        }
      }

      // Putar di tempat 90° (Tank Pivot: roda luar maju, roda dalam mundur)
      // Hanya bodi robot yang berputar di tempat tanpa melebar seperti busur mobil.
      putarTempat(arahMasuk);

      if (wallTickReady) {
        const float distSide = (wallSide < 0) ? distKiri : distKanan;
        if (distDepan <= WALL_EMERGENCY_CM || (distDepan <= batasDepanWall && ++cntWallFront >= 2)) {
          pindahStateDenganRemWall(ST_UWALL_TURN_OUT, now);
          break;
        } else if (distDepan > batasDepanWall) {
          cntWallFront = 0;
        }

        // Jika terlalu mepet dinding baru setelah sebagian pivot, langsung serahkan ke PID emergency repel
        if (elapsed >= 150UL && distSide < 5.5f) {
          avoidCorners++;
          pindahStateDenganRemWall(ST_UWALL_FOLLOW_PID, now);
          break;
        }

#if 0 // [ARCHIVE ARC CORNER] Belok busur melengkung kayak mobil (diganti Tank Pivot 90°)
        const int spdLuar  = min(195, wallSpeed + 28);
        const int spdDalam = max(PWM_MIN_GERAK, (int)(wallSpeed * faktorDalamWall));
        if (arahMasuk > 0) setMotorWallHalus(spdLuar, spdDalam, 22.0f);
        else               setMotorWallHalus(spdDalam, spdLuar, 22.0f);

        if (elapsed >= 200UL && distSide <= WALL_DETECT_MAX_CM - 2.0f) {
          if (++cntWallAda >= 2) {
            avoidCorners++;
            pindahState(ST_UWALL_FOLLOW_PID, now);
            break;
          }
        } else if (distSide > WALL_DETECT_MAX_CM - 2.0f) {
          cntWallAda = 0;
        }

        if (elapsed >= (unsigned long)durasiBelokWall) {
          avoidCorners++;
          pindahState(ST_UWALL_ACQUIRE, now);
          break;
        }
#endif

        const unsigned long targetPivotMs = max(220UL, msSudut(90.0f, arahMasuk));
        if (elapsed >= targetPivotMs) {
          avoidCorners++;
          pindahStateDenganRemWall((distSide <= WALL_DETECT_MAX_CM) ? ST_UWALL_FOLLOW_PID : ST_UWALL_ACQUIRE, now);
          break;
        }
      }
      break;
    }

    case ST_UWALL_REJOIN_LINE: {
      subStatusGaris = "JOIN ";
      statusLabelUI  = "KEMBALI KE GARIS";
      if (elapsed < 85UL) {
        setMotorWallHalus(wallSpeed, wallSpeed, 16.0f);
      } else {
        const unsigned long tTurn = elapsed - 85UL;
        float g[3]; bacaGelap(g);
        putarTempat(arahKeluar);

        const float gLead = (arahKeluar < 0) ? g[0] : g[2];
        const bool ketemuGaris = (tTurn >= 130UL) && (g[1] >= TENGAH_ADA || gLead >= 0.30f);
        if (ketemuGaris || tTurn >= 1500UL) {
          obstaclePassCount++;
          tSelesaiAvoid  = now;
          tKebalCrossbar = now + 1200UL;
          tKebalHindar   = now + 1500UL;
          arahTerakhir   = arahKeluar;
          if (ketemuGaris) {
            setLastMsg("Wall 30cm #%d dilewati (US 3-Sensor)! Kembali ke Line PID.", obstaclePassCount);
            pindahState(ST_IKUTI_GARIS, now);
            if (g[1] < TENGAH_ADA) zonaGaris = (arahKeluar < 0) ? ZONA_SENSOR_A : ZONA_SENSOR_C;
            if (REM_MS > 0) { remSampai = now + max(40UL, (unsigned long)(REM_MS * 75 / 100)); remR(); }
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
