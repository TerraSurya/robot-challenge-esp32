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

static bool          remTransisiWall           = false;
static bool          jedaBerhentiSebelumSwing  = false;
static uint8_t       cntTerjepit3Sisi          = 0;
static float         prevSideWallSample = 999.0f;
static uint8_t       cntFrontClear             = 0;
static unsigned long tFrontClearMulai          = 0;
static uint8_t       wallBackoffCount          = 0;
static bool          rejoinKeluarGaris         = false;
static float         wrapMinDist               = 999.0f;
static uint8_t       specularGuardCnt          = 0;
static unsigned long tWallEvadeHoldUntil       = 0;
static unsigned long tAvoidPutihSejak          = 0;
static unsigned long wallPutihAccumMs          = 0;
static unsigned long tPutihSampelTerakhir      = 0;
static unsigned long tWallLineAktifMulai       = 0;
static uint8_t       cntWallLineHit            = 0;
static bool          p180KeluarGaris   = false;
static bool          cabangKeluarGaris = false;
static bool          mundurLepasGarisTebal = false;
static unsigned long tMundurLepasSejak = 0;
static unsigned long tMundurBrakeMulai = 0;
static unsigned long tAmanBrakeMulai   = 0;

static void bersihkanFlagRuntimeMisi() {
  remTransisiWall = false;
  jedaBerhentiSebelumSwing = false;
  remSampai = 0;
  tengahMaks = TMAKS_AWAL;
  hitDepan = 0;
  cntWallCorner = 0;
  cntWallAda = 0;
  cntWallFront = 0;
  cntTerjepit3Sisi = 0;
  cntFrontClear = 0;
  tFrontClearMulai = 0;
  wallBackoffCount = 0;
  rejoinKeluarGaris = false;
  wrapMinDist = 999.0f;
  specularGuardCnt = 0;
  tWallEvadeHoldUntil = 0;
  tAvoidPutihSejak = 0;
  wallPutihAccumMs = 0;
  tPutihSampelTerakhir = 0;
  tWallLineAktifMulai = 0;
  cntWallLineHit = 0;
  avoidLineLeft = false;
  avoidCorners = 0;
  arahHindar = -1;
  wallSideAktif = 0;
  wallStandaloneMode = false;
  setpointWallAktif = setpointWall;
  tSelesaiAvoid = 0;
  tAvoidTotalMulai = 0;
  cabangGanjilKetemu = false;
  tCabangKetemu = 0;
  cabangKeluarGaris = false;
  mundurLepasGarisTebal = false;
  tMundurLepasSejak = 0;
  p180KeluarGaris = false;
  tMundurBrakeMulai = 0;
  tAmanBrakeMulai = 0;
  hitamPenuhSejak = 0;
  finishPutihSejak = 0;
  putihSejak = 0;
}

// Deteksi permukaan dinding padat secara otomatis (tanpa atur jarak manual):
// Valid bila berada di jangkauan efektif kotak 30cm (5..30 cm) & stabil antar 2 sampel.
static bool catatDeteksiDindingSamping(float distSide) {
  const bool inRange = (distSide >= WALL_AUTO_DETECT_MIN_CM && distSide <= WALL_AUTO_DETECT_MAX_CM);
  if (inRange) {
    const bool stabil = (prevSideWallSample < 75.0f) &&
                        (fabsf(distSide - prevSideWallSample) <= WALL_AUTO_STABLE_DIFF);
    if (stabil) {
      if (cntWallAda < 10) cntWallAda++;
    } else {
      cntWallAda = 1;
    }
    prevSideWallSample = distSide;
  } else {
    cntWallAda = 0;
    prevSideWallSample = 999.0f;
  }
  return (cntWallAda >= 2);
}

// Kunci otomatis jarak susur dinding ke koridor aman sesuai posisi aktual pasca-swing
static void kunciSetpointWallOtomatis(float distSide) {
  if (distSide >= WALL_AUTO_DETECT_MIN_CM && distSide <= WALL_AUTO_DETECT_MAX_CM) {
    setpointWallAktif = constrain(distSide, WALL_AUTO_SP_MIN_CM, WALL_AUTO_SP_MAX_CM);
  } else {
    setpointWallAktif = constrain(setpointWall, WALL_AUTO_SP_MIN_CM, WALL_AUTO_SP_MAX_CM);
  }
}

// [ARCHIVE STATIC WALL] Variabel bantu manuver trapesium statis (dikomentari, tidak dihapus)
#if 0
static bool          diagKoreksiAktif  = false;
static unsigned long tDiagKoreksiMulai = 0;
static uint8_t       diagKoreksiCount  = 0;
static uint8_t       sampelWallDekat   = 0;
#endif

static bool diManuverWall(StateMisi state) {
  return (state >= ST_UWALL_TURN_OUT && state <= ST_UWALL_FRONT_BACKOFF) ||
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
    wallBackoffCount = 0;
    tWallEvadeHoldUntil = 0;
    tAvoidPutihSejak = 0;
    wallPutihAccumMs = 0;
    tPutihSampelTerakhir = 0;
    tWallLineAktifMulai = 0;
    cntWallLineHit = 0;
  } else if (next == ST_UWALL_TURN_OUT && stateMisi != ST_UWALL_FRONT_BACKOFF) {
    wallBackoffCount = 0;
  }
  const bool butuhBerhentiSebelumSwing = (next == ST_UWALL_TURN_OUT || next == ST_UWALL_CORNER_WRAP);
  remTransisiWall          = (next == ST_UWALL_TURN_OUT && !diManuverWall(stateMisi));
  jedaBerhentiSebelumSwing = remTransisiWall && butuhBerhentiSebelumSwing;
  if (remTransisiWall) remR();

  stateMisi          = next;
  tStateMulai        = now;
  cntWallCorner      = 0;
  cntWallAda         = 0;
  cntWallFront       = 0;
  cntFrontClear      = 0;
  tFrontClearMulai   = 0;
  rejoinKeluarGaris  = false;
  wrapMinDist         = 999.0f;
  specularGuardCnt    = 0;
  tWallEvadeHoldUntil = 0;
  prevSideWallSample  = 999.0f;

  if (next == ST_IKUTI_GARIS) {
    resetPD();
    putihSejak       = 0;
    hitamPenuhSejak  = 0;
    finishPutihSejak = 0;
  }
  if (next == ST_UWALL_FOLLOW_PID) {
    resetWallPID();
  }
  if (next == ST_TANDA_MUNDUR) {
    tMundurBrakeMulai     = 0;
    mundurLepasGarisTebal = false;
    tMundurLepasSejak     = 0;
  }
  if (next == ST_GANJIL_CABANG_KIRI || next == ST_TAHAP3_BELOK_KANAN) {
    cabangKeluarGaris = false;
  }
  if (next == ST_GENAP_MUNDUR_AMAN) {
    tAmanBrakeMulai = 0;
  }
  if (next == ST_GENAP_PUTAR_180) {
    p180KeluarGaris = false;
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
  remTransisiWall          = true;
  jedaBerhentiSebelumSwing = (next == ST_UWALL_TURN_OUT || next == ST_UWALL_CORNER_WRAP);
}

static void catatLepasGarisAwal(unsigned long now, const float g[3]) {
  if (avoidLineLeft) return;
  const unsigned long dt = (tPutihSampelTerakhir == 0) ? 0UL : min(40UL, now - tPutihSampelTerakhir);
  tPutihSampelTerakhir = now;

  // Gunakan ambang putih yang konsisten dengan 7-Zona agar lantai keramik/bayangan tidak mereset permanen
  const bool diLantaiPutih = (g[0] < SISI_ON && g[1] < TENGAH_ADA && g[2] < SISI_ON);
  if (diLantaiPutih) {
    if (tAvoidPutihSejak == 0) tAvoidPutihSejak = now;
    wallPutihAccumMs = min(WALL_WHITE_CLEAR_MS + 100UL, wallPutihAccumMs + dt);
    if (wallPutihAccumMs >= WALL_WHITE_CLEAR_MS) avoidLineLeft = true;
  } else {
    const unsigned long penalti = dt * 2UL;
    wallPutihAccumMs = (wallPutihAccumMs > penalti) ? (wallPutihAccumMs - penalti) : 0UL;
    if (wallPutihAccumMs == 0) tAvoidPutihSejak = 0;
  }
}

static bool cekKetemuGarisWall(unsigned long now) {
  // Aturan Fase 1 & 2: sensor line dimatikan selama 2 detik (WALL_LINE_MUTE_MS)
  // sejak US tengah mendeteksi halangan, lalu dinyalakan lagi untuk mendeteksi garis hitam & belok.
  if (tWallLineAktifMulai != 0) {
    if ((long)(now - tWallLineAktifMulai) < 0) {
      avoidLineLeft  = false;
      cntWallLineHit = 0;
      return false;
    }
    tWallLineAktifMulai = 0;
    avoidLineLeft       = true;
  }

  float g[3];
  bacaGelap(g);
  catatLepasGarisAwal(now, g);
  if (!avoidLineLeft) {
    cntWallLineHit = 0;
    return false;
  }

  // Garis gelap tegas langsung 1 sampel keluar (kebal missed-line pasca Hard Evade / pulseIn);
  // pembacaan tipis/bayangan tetap disaring 2 sampel berturut-turut.
  const float sumG = g[0] + g[1] + g[2];
  const bool kenaGarisKuat  = (g[1] >= WALL_LINE_INSTANT_MID ||
                               g[0] >= WALL_LINE_INSTANT_SIDE ||
                               g[2] >= WALL_LINE_INSTANT_SIDE ||
                               sumG >= WALL_LINE_INSTANT_SUM);
  const bool kenaGarisTipis = (g[1] >= WALL_LINE_HIT_MID ||
                               g[0] >= WALL_LINE_HIT_SIDE ||
                               g[2] >= WALL_LINE_HIT_SIDE ||
                               sumG >= WALL_LINE_HIT_SUM);
  if (kenaGarisKuat || (kenaGarisTipis && ++cntWallLineHit >= WALL_LINE_HIT_COUNT)) {
    cntWallLineHit = 0;
    pindahStateDenganRemWall(ST_UWALL_REJOIN_LINE, now);
    return true;
  }
  if (!kenaGarisTipis) cntWallLineHit = 0;
  return false;
}

static void aktifkanModeUsUntukTahap(uint8_t tahap) {
  if (tahap >= 3) {
    faseWallTarget = 2;
    modeSensorUS   = US_MODE_DEPAN_SAJA;
  } else if (tahap == 2) {
    faseWallTarget = 1;
    modeSensorUS   = US_MODE_BYPASS_SEMUA;
  } else {
    faseWallTarget = 1;
    modeSensorUS   = US_MODE_DEPAN_SAJA;
  }
}

static void aktifkanUsTengahFase2(unsigned long now) {
  resetFilterWall();
  lastValidDepan = lastValidKiri = lastValidKanan = 999.0f;
  distDepan = distKiri = distKanan = 999.0f;
  rawDistDepan = rawDistKiri = rawDistKanan = 999.0f;
  hitDepan       = 0;
  faseWallTarget = 2;
  modeSensorUS   = US_MODE_DEPAN_SAJA;
  tKebalHindar   = now + 800UL;
}

static void bypassSemuaSensorUS() {
  modeSensorUS = US_MODE_BYPASS_SEMUA;
  hitDepan = 0;
  distDepan = distKiri = distKanan = 999.0f;
  rawDistDepan = rawDistKiri = rawDistKanan = 999.0f;
  lastValidDepan = lastValidKiri = lastValidKanan = 999.0f;
  resetFilterWall();
}

void mulaiHindarWallUltrasonik(int8_t arahDefault, bool standalone, unsigned long now) {
  hitDepan           = 0;
  modeSensorUS       = US_MODE_SEMUA_AKTIF;
  avoidLineLeft      = false;
  avoidCorners       = 0;
  cntWallCorner      = 0;
  cntWallAda         = 0;
  cntWallFront       = 0;
  cntTerjepit3Sisi   = 0;
  cntFrontClear      = 0;
  tFrontClearMulai   = 0;
  wallBackoffCount   = 0;
  rejoinKeluarGaris  = false;
  wrapMinDist        = 999.0f;
  specularGuardCnt   = 0;
  tAvoidPutihSejak   = 0;
  wallPutihAccumMs   = 0;
  tPutihSampelTerakhir = now;
  tWallLineAktifMulai  = 0;
  cntWallLineHit     = 0;
  tAvoidTotalMulai   = now;
  wallStandaloneMode = standalone;
  resetWallPID();
  resetFilterWall();

  // Baca ketiga sensor penuh sekali saat baru masuk mode Wall
  bacaSemuaSensorWallPenuh();

  // Aturan Fase 1 & 2 (dan standalone bila dipicu US tengah):
  // matikan sensor line selama 2 detik penuh sejak US tengah mendeteksi halangan,
  // setelah 2 detik nyalakan kembali agar langsung mendeteksi garis hitam & belok.
  if (!standalone || distDepan <= batasDepanWall) {
    tWallLineAktifMulai = now + WALL_LINE_MUTE_MS;
    avoidLineLeft       = false;
  } else {
    float gAwal[3];
    bacaGelap(gAwal);
    if (gAwal[0] < SISI_ON && gAwal[1] < TENGAH_ADA && gAwal[2] < SISI_ON) {
      avoidLineLeft    = true;
      wallPutihAccumMs = WALL_WHITE_CLEAR_MS;
    }
  }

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
    } else if (dSide >= WALL_AUTO_DETECT_MIN_CM && dSide <= WALL_AUTO_DETECT_MAX_CM) {
      kunciSetpointWallOtomatis(dSide);
      pindahState(ST_UWALL_FOLLOW_PID, now);
    } else {
      pindahState(ST_UWALL_ACQUIRE, now);
    }
    setLastMsg("Mode Susur Wall %s AUTO-LOCK (US %s | Target %.1fcm).",
               (wallSideAktif < 0) ? "KIRI" : "KANAN",
               (wallSideAktif < 0) ? "KIRI" : "KANAN", setpointWallAktif);
  } else {
    pindahState(ST_UWALL_TURN_OUT, now);
  }
}

void resetMisiPenuh() {
  const unsigned long now = millis();
  hentikanRobot(now);
  resetFilterWall();
  resetWallPID();
  lastValidDepan = 999.0f;
  lastValidKiri  = 999.0f;
  lastValidKanan = 999.0f;
  tahapMisi         = constrain(tahapMulaiDefault, (uint8_t)1, (uint8_t)4);
  hitCount          = (tahapMisi > 1) ? (int)(tahapMisi - 1) : 0;
  obstaclePassCount = (tahapMisi >= 3) ? 1 : 0;
  aktifkanModeUsUntukTahap(tahapMisi);
  arahTerakhir      = 0;
  tKebalCrossbar    = 0;
  tKebalHindar      = 0;
  modePelanSampai   = 0;
  statusLabelUI     = "LURUS STABIL";
  pindahState(ST_IKUTI_GARIS, now);
}

void siapkanStartMisi(unsigned long now) {
  batalRancanganMisi();
  bersihkanFlagRuntimeMisi();
  resetFilterWall();
  resetWallPID();
  lastValidDepan = 999.0f;
  lastValidKiri  = 999.0f;
  lastValidKanan = 999.0f;
  tahapMisi         = constrain(tahapMulaiDefault, (uint8_t)1, (uint8_t)4);
  hitCount          = (tahapMisi > 1) ? (int)(tahapMisi - 1) : 0;
  obstaclePassCount = (tahapMisi >= 3) ? 1 : 0;
  aktifkanModeUsUntukTahap(tahapMisi);
  arahTerakhir      = 0;
  tKebalCrossbar    = now + 450UL;
  tKebalHindar      = now + 450UL;
  modePelanSampai   = 0;
  statusLabelUI     = "LURUS STABIL";
  robotAktif        = true;
  pindahState(ST_IKUTI_GARIS, now);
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
  batalRancanganMisi();
  modeManual = false;
  robotAktif = false;
  stopR();
  resetDynamicLineTrim();
  bersihkanFlagRuntimeMisi();
  if (stateMisi != ST_IKUTI_GARIS) pindahState(ST_IKUTI_GARIS, now);
  else resetPD();
}

void jalankanMisi(unsigned long now) {
  unsigned long elapsed = now - tStateMulai;
  const int8_t arahKeluar = (arahHindar >= 0) ? +1 : -1;
  const int8_t arahMasuk  = -arahKeluar;
  const int8_t wallSide   = (wallSideAktif != 0) ? wallSideAktif : arahMasuk;

  const int baseWallSpd   = kecepatanJalanWall();
  const bool pantauGarisWall = diManuverWall(stateMisi) && (stateMisi != ST_UWALL_REJOIN_LINE);

  // Zero Blind-Spot Line Supervisor #1: cek garis SEBELUM rem transisi, jeda swing, atau ping US!
  if (pantauGarisWall && cekKetemuGarisWall(now)) return;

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
  if (pantauGarisWall) {
    if (now - tWallLoop >= WALL_LOOP_MS) {
      dtWall = (float)(now - tWallLoop) / 1000.0f;
      tWallLoop = now;
      updateSensorWall(wallSide);
      wallTickReady = true;

      // Zero Blind-Spot Line Supervisor #2: cek ulang garis tepat setelah ping US (~18 ms)
      if (cekKetemuGarisWall(now)) return;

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

  // Jeda berhenti penuh pasca-rem sebelum mulai Front-Swing pelan (sesuai permintaan:
  // deteksi halangan / sudut -> berhenti dahulu -> baru swing pelan -> lanjut jalan biasa)
  if (jedaBerhentiSebelumSwing) {
    if (elapsed < WALL_PRE_SWING_STOP_MS) {
      subStatusGaris = "UW-ST";
      statusLabelUI  = "WALL: BERHENTI SEBELUM SWING";
      stopR();
      return;
    }
    jedaBerhentiSebelumSwing = false;
    tStateMulai = now;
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
      if (elapsed < (unsigned long)pushKotakMs) {
        subStatusGaris = "DORNG";
        statusLabelUI  = (tahapMisi == 1) ? "DORONG KOTAK (#1)" : "DORONG KOTAK (#2)";
        terapkan(0.0f, POWER_PUSH_DEF);
      } else if (elapsed < (unsigned long)pushKotakMs + 90UL) {
        subStatusGaris = "REM  ";
        statusLabelUI  = "REM PASCA DORONG";
        remR();
      } else {
        stopR();
        if (tahapMisi == 1) {
          cabangGanjilKetemu = false;
          pindahState(ST_TANDA_MUNDUR, now);
        } else {
          pindahState(ST_GENAP_MUNDUR_AMAN, now);
        }
      }
      break;
    }

    case ST_TANDA_MUNDUR: {
      subStatusGaris = "MUND ";
      statusLabelUI  = "MUNDUR CARI CABANG (#1)";
      if (tMundurBrakeMulai == 0) {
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

        // Opsi A (Sensor-Driven): tunggu lepas penuh dari garis hitam tebal dulu,
        // baru aktifkan sensor kiri (A) untuk berhenti tepat saat menemukan cabang kiri
        // (mundurGanjilMs = 2000 ms menjadi batas aman maksimal).
        if (!mundurLepasGarisTebal) {
          if (g[0] < SISI_OFF && g[2] < SISI_OFF) {
            if (tMundurLepasSejak == 0) tMundurLepasSejak = now;
            if (now - tMundurLepasSejak >= 80UL) mundurLepasGarisTebal = true;
          } else {
            tMundurLepasSejak = 0;
          }
        } else if (belokCabangGanjil && !cabangGanjilKetemu) {
          if (g[0] >= 0.22f && g[2] < 0.14f) {
            cabangGanjilKetemu = true;
            tCabangKetemu      = now;
          }
        }

        const bool cukupCabang = (cabangGanjilKetemu && (now - tCabangKetemu >= 65UL));
        const bool cukupWaktu  = (elapsed >= (unsigned long)mundurGanjilMs);
        if (cukupCabang || cukupWaktu) {
          tMundurBrakeMulai = now;
          remR();
        }
      } else {
        remR();
        if (now - tMundurBrakeMulai >= 60UL) {
          stopR();
          if (belokCabangGanjil) {
            pindahState(ST_GANJIL_CABANG_KIRI, now);
          } else {
            if (!kunciTahapUji && tahapMisi == 1) tahapMisi = 2;
            tKebalCrossbar  = now + max((unsigned long)KEBAL_BALIK_MS, (unsigned long)CARI_PELAN_MS_DEF);
            modePelanSampai = now + CARI_PELAN_MS_DEF;
            arahTerakhir    = 0;
            pindahState(ST_IKUTI_GARIS, now);
            setLastMsg("Mundur #1 selesai! Lanjut Tahap #%u (US tetap BYPASS s/d Putar 180°).", (unsigned)tahapMisi);
          }
        }
      }
      break;
    }

    case ST_GANJIL_CABANG_KIRI: {
      subStatusGaris = "CABNG";
      statusLabelUI  = "BELOK KIRI CABANG (#1)";
      float g[3];
      bacaGelap(g);
      putarTempat(-1);

      if (!cabangKeluarGaris) {
        if ((elapsed >= 120UL && g[0] < 0.10f && g[1] < 0.10f && g[2] < 0.10f) || elapsed >= 320UL) {
          cabangKeluarGaris = true;
        }
        break;
      }

      const bool ketemuCabang = (elapsed >= 200UL) && (g[1] >= TENGAH_ADA || g[0] >= 0.30f);
      if (ketemuCabang) {
        arahTerakhir    = -1;
        tKebalCrossbar  = now + KEBAL_BALIK_MS;
        modePelanSampai = now + 900UL;
        if (!kunciTahapUji && tahapMisi == 1) tahapMisi = 2;
        setLastMsg("Cabang kiri #1 masuk! Lanjut Tahap #%u (US tetap BYPASS s/d Putar 180°).",
                   (unsigned)tahapMisi);
        pindahState(ST_IKUTI_GARIS, now);
        if (g[1] < TENGAH_ADA) zonaGaris = ZONA_SENSOR_A;
        if (REM_MS > 0) { remSampai = now + max(40UL, (unsigned long)(REM_MS * 75 / 100)); remR(); }
      } else if (elapsed >= 1850UL) {
        arahTerakhir   = -1;
        tKebalCrossbar = now + KEBAL_BALIK_MS;
        if (!kunciTahapUji && tahapMisi == 1) tahapMisi = 2;
        pindahState(ST_CARI_GARIS, now);
      }
      break;
    }

    case ST_GENAP_MUNDUR_AMAN: {
      subStatusGaris = "AMAN ";
      statusLabelUI  = "MUNDUR AMAN (#2)";
      if (mundurAmanMs <= 0) {
        stopR();
        pindahState(ST_GENAP_PUTAR_180, now);
        break;
      }
      if (tAmanBrakeMulai == 0) {
        int base = tuning.tandaMundurPwm ? tuning.tandaMundurPwm :
                   max((int)PWM_MIN_GERAK + 14, (int)(SPEED_MAJU * POWER_MANUVER));
        setMotor(-(int)(base * TRIM_KIRI), -(int)(base * TRIM_KANAN));
        if (elapsed >= (unsigned long)mundurAmanMs) {
          tAmanBrakeMulai = now;
          remR();
        }
      } else {
        remR();
        if (now - tAmanBrakeMulai >= 60UL) {
          stopR();
          pindahState(ST_GENAP_PUTAR_180, now);
        }
      }
      break;
    }

    case ST_GENAP_PUTAR_180: {
      subStatusGaris = "P180 ";
      statusLabelUI  = (ARAH_BALIK > 0) ? "PUTAR 180° KANAN (#2)" : "PUTAR 180° KIRI (#2)";
      if (elapsed < HENTI_BALIK_MS) { stopR(); break; }

      unsigned long tp = elapsed - HENTI_BALIK_MS;
      float g[3];
      bacaGelap(g);

      if (!p180KeluarGaris) {
        if ((tp >= 160UL && g[0] < 0.08f && g[1] < 0.08f && g[2] < 0.08f) || tp >= 440UL) {
          p180KeluarGaris = true;
        }
        putarTempat(ARAH_BALIK);
        break;
      }

      unsigned long minPutar = max(380UL, (unsigned long)(msSudut(180.0f, ARAH_BALIK) * 0.55f));
      if (tp < minPutar) {
        putarTempat(ARAH_BALIK);
        break;
      }

      float gLead = (ARAH_BALIK > 0) ? g[2] : g[0];
      bool ketemu = (g[1] >= TENGAH_ADA) || (gLead >= 0.28f);
      if (ketemu) {
        arahTerakhir    = ARAH_BALIK;
        tKebalCrossbar  = now + KEBAL_BALIK_MS;
        modePelanSampai = now + 900UL;
        if (!kunciTahapUji && tahapMisi < 3) tahapMisi = 3;
        aktifkanUsTengahFase2(now);
        tKebalHindar    = now + 650UL;
        setLastMsg("Putar 180° selesai! US Tengah aktif -> cari Wall Fase 2.");
        pindahState(ST_IKUTI_GARIS, now);
        if (g[1] < TENGAH_ADA) zonaGaris = (ARAH_BALIK > 0) ? ZONA_SENSOR_C : ZONA_SENSOR_A;
        if (REM_MS > 0) { remSampai = now + max(45UL, (unsigned long)(REM_MS * 75 / 100)); remR(); }
        break;
      }

      if (tp >= 2600UL) {
        arahTerakhir   = ARAH_BALIK;
        tKebalCrossbar = now + KEBAL_BALIK_MS;
        if (!kunciTahapUji && tahapMisi < 3) tahapMisi = 3;
        aktifkanUsTengahFase2(now);
        tKebalHindar   = now + 650UL;
        pindahState(ST_CARI_GARIS, now);
        break;
      }

      putarTempat(ARAH_BALIK);
      break;
    }

    case ST_TAHAP3_BELOK_KANAN: {
      subStatusGaris = "T3-KR";
      statusLabelUI  = "TAHAP #3: PUTAR KANAN CARI GARIS";
      // Langsung rem & diam singkat (tanpa maju agar tidak kelewat garis T),
      // lalu putar kanan (sapuan hingga >180°) sambil terus mencari garis hitam sampai terkunci.
      const unsigned long tRemSelesai  = 60UL;
      const unsigned long tStopSelesai = tRemSelesai + 80UL;
      if (elapsed < tRemSelesai) {
        remR();
      } else if (elapsed < tStopSelesai) {
        stopR();
      } else {
        const unsigned long tTurn     = elapsed - tStopSelesai;
        const unsigned long maxTurnMs = max(2200UL, msSudut(200.0f, +1));
        float g[3];
        bacaGelap(g);
        putarTempat(+1);

        if (!cabangKeluarGaris) {
          if ((tTurn >= 100UL && g[0] < 0.12f && g[1] < 0.12f && g[2] < 0.12f) || tTurn >= 280UL) {
            cabangKeluarGaris = true;
          }
          break;
        }

        const bool ketemuGaris = (tTurn >= 180UL) &&
                                 (g[1] >= TENGAH_ADA || g[2] >= 0.22f || (tTurn >= 420UL && g[0] >= 0.24f));
        if (ketemuGaris) {
          arahTerakhir    = +1;
          tKebalCrossbar  = now + KEBAL_BALIK_MS;
          modePelanSampai = now + 900UL;
          if (!kunciTahapUji && tahapMisi < 4) tahapMisi = 4;
          setLastMsg("Tahap #3 garis terkunci (kanan)! Lanjut Tahap #%u (%s).",
                     (unsigned)tahapMisi, kunciTahapUji ? "Kunci Uji" : "Menuju Finish");
          pindahState(ST_IKUTI_GARIS, now);
          if (g[1] >= TENGAH_ADA)      zonaGaris = ZONA_TENGAH_B;
          else if (g[2] >= 0.22f)      zonaGaris = ZONA_SENSOR_C;
          else                         zonaGaris = ZONA_SENSOR_A;
          if (REM_MS > 0) { remSampai = now + max(40UL, (unsigned long)(REM_MS * 75 / 100)); remR(); }
        } else if (tTurn >= maxTurnMs) {
          arahTerakhir   = +1;
          tKebalCrossbar = now + KEBAL_BALIK_MS;
          if (!kunciTahapUji && tahapMisi < 4) tahapMisi = 4;
          pindahState(ST_CARI_GARIS, now);
        }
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
    //   ALGORITMA WALL FOLLOWER REAKTIF BERBASIS SENSOR (BODI PANJANG 3-US)
    //   1. Depan detect -> Berhenti -> Swing sampai Depan lega (+ Auto Back-Off)
    //   2. Susur dinding kecepatan Tab 1 sampai US Samping lepas
    //   3. Clearance bodi belakang -> Berhenti -> Swing sudut sesuai US Samping
    //   4. Ketemu garis hitam -> Berhenti -> Pastikan Swing Kiri/Kanan sejajar
    // ========================================================================
    case ST_UWALL_TURN_OUT: {
      subStatusGaris = (arahKeluar < 0) ? "UW-OL" : "UW-OR";
      statusLabelUI  = (arahKeluar < 0) ? "WALL: SWING KIRI (DEPAN LEGA)" : "WALL: SWING KANAN (DEPAN LEGA)";

      // Front-Swing pelan terus berjalan selama sensor depan masih mendeteksi halangan
      putarSwingWall(arahKeluar);
#if 0 // [ARCHIVE TANK PIVOT]
      putarTempat(arahKeluar);
#endif

      if (wallTickReady) {
        const float distSide       = (wallSide < 0) ? distKiri : distKanan;
        const float frontClearMin  = max(batasDepanWall + WALL_FRONT_CLEAR_MARGIN_CM, WALL_FRONT_CLEAR_MIN_CM);
        const bool  depanLega      = (distDepan > frontClearMin); // termasuk 999.0f (tidak ada halangan)
        const bool  dindingTerkunci = catatDeteksiDindingSamping(distSide);

        if (depanLega) {
          if (cntFrontClear < WALL_FRONT_CLEAR_COUNT) cntFrontClear++;
          if (cntFrontClear >= WALL_FRONT_CLEAR_COUNT && tFrontClearMulai == 0) {
            tFrontClearMulai = now;
          }
        } else {
          cntFrontClear    = 0;
          tFrontClearMulai = 0;
        }

        // Berhenti swing begitu sensor depan benar-benar lega (3x beruntun + 100 ms bersihkan sudut)
        if (cntFrontClear >= WALL_FRONT_CLEAR_COUNT &&
            tFrontClearMulai != 0 &&
            (now - tFrontClearMulai >= WALL_FRONT_CLEAR_SETTLE_MS)) {
          wallBackoffCount = 0;
          if (dindingTerkunci) {
            kunciSetpointWallOtomatis(distSide);
            pindahStateDenganRemWall(ST_UWALL_FOLLOW_PID, now);
          } else {
            pindahStateDenganRemWall(ST_UWALL_ACQUIRE, now);
          }
          break;
        }

        // Recovery Auto Back-Off bila terlalu mepet sehingga depan tetap terhalang meski sudah swing lama
        if (elapsed >= WALL_TURN_STUCK_MS) {
          if (wallBackoffCount < WALL_BACKOFF_MAX_RETRY) {
            wallBackoffCount++;
            setLastMsg("US Depan masih detect (%.1fcm)! Mundur ruang #%d.", distDepan, wallBackoffCount);
            pindahState(ST_UWALL_FRONT_BACKOFF, now);
            break;
          }
          const float dLawan = (arahKeluar < 0) ? distKanan : distKiri;
          if (!wallStandaloneMode && dLawan > WALL_FAILSAFE_OPEN_CM) {
            arahHindar       = -arahKeluar;
            wallSideAktif    = -wallSide;
            wallBackoffCount = 0;
            setLastMsg("Depan buntu! Balik arah hindar %s (sisi lapang %.1fcm).",
                       (arahHindar < 0) ? "KIRI" : "KANAN", dLawan);
            pindahStateDenganRemWall(ST_UWALL_TURN_OUT, now);
            break;
          }
          hentikanRobot(now);
          statusLabelUI = "STOP WALL BUNTU DEPAN";
          setLastMsg("Wall buntu: US Depan (%.1fcm) masih detect setelah %dx Back-Off.",
                     distDepan, WALL_BACKOFF_MAX_RETRY);
          break;
        }
      }
      break;
    }

    case ST_UWALL_FRONT_BACKOFF: {
      subStatusGaris = "UW-BK";
      statusLabelUI  = "WALL: MUNDUR RUANG (DEPAN)";
      const unsigned long tMulaiMundur  = WALL_BACKOFF_STOP_MS;
      const unsigned long tSelesaiMundur = tMulaiMundur + WALL_BACKOFF_MUNDUR_MS;
      const unsigned long tSelesaiRem    = tSelesaiMundur + REM_MANUVER_MS;
      const unsigned long tSelesaiStop   = tSelesaiRem + WALL_BACKOFF_STOP_MS;
      if (elapsed < tMulaiMundur) {
        stopR();
      } else if (elapsed < tSelesaiMundur) {
        const int revSpd = max(PWM_MIN_GERAK + 6, constrain(wallSwingSpeed, 58, 120));
        setMotor(-(int)lroundf((float)revSpd * TRIM_KIRI),
                 -(int)lroundf((float)revSpd * TRIM_KANAN));
      } else if (elapsed < tSelesaiRem) {
        remR();
      } else if (elapsed < tSelesaiStop) {
        stopR();
      } else {
        pindahState(ST_UWALL_TURN_OUT, now);
      }
      break;
    }

#if 0 // [ARCHIVE WALL_FSM_6STAGE] Logika ACQUIRE serong & counter avoidCorners lama (diarsipkan)
    case ST_UWALL_ACQUIRE: {
      const bool diFaseAkhirGaris = (!wallStandaloneMode && avoidCorners >= 2);
      const unsigned long lurusMs = (avoidCorners >= 1) ? 900UL : 550UL;
      if (diFaseAkhirGaris || elapsed < lurusMs || (wallStandaloneMode && elapsed >= 1800UL)) {
        setMotorWallHalus(baseWallSpd, baseWallSpd, 14.0f);
      } else {
        const int acqSpd = max(PWM_MIN_GERAK + 6, (int)lroundf((float)baseWallSpd * 0.78f));
        const int delta  = (avoidCorners >= 1) ? 6 : 10;
        const int vDalam = max(PWM_MIN_GERAK, acqSpd - delta);
        const int vLuar  = min(195, acqSpd + delta);
        if (arahMasuk > 0) setMotorWallHalus(vLuar, vDalam, 12.0f);
        else               setMotorWallHalus(vDalam, vLuar, 12.0f);
      }
      break;
    }
#endif

    // PURE WALL: STRAIGHT SEEK (maju lurus tenang tanpa serong melingkar sampai US samping kunci / garis ketemu)
    case ST_UWALL_ACQUIRE: {
      subStatusGaris = (wallSide < 0) ? "UW-SL" : "UW-SR";
      statusLabelUI  = (wallSide < 0) ? "PURE WALL: LURUS CARI DINDING KIRI" : "PURE WALL: LURUS CARI DINDING KANAN";

      if (wallTickReady) {
        const float distSide = (wallSide < 0) ? distKiri : distKanan;
        if (distDepan <= WALL_EMERGENCY_CM || (distDepan <= batasDepanWall && ++cntWallFront >= 2)) {
          pindahStateDenganRemWall(ST_UWALL_TURN_OUT, now);
          break;
        } else if (distDepan > batasDepanWall) {
          cntWallFront = 0;
        }

        // Kunci dinding segera setelah US samping mendeteksi permukaan dinding secara stabil
        if (catatDeteksiDindingSamping(distSide)) {
          kunciSetpointWallOtomatis(distSide);
          pindahState(ST_UWALL_FOLLOW_PID, now);
          break;
        }

        // Anti-Melingkar: selalu melaju lurus tenang (pakai TRIM) agar tidak berputar balik menjauhi garis
        const int seekSpd = max(PWM_MIN_GERAK + 6, (int)lroundf((float)baseWallSpd * 0.88f));
        setMotorWallHalus(seekSpd, seekSpd, 12.0f);

        if (!wallStandaloneMode && elapsed >= 3500UL) {
          arahTerakhir = arahMasuk;
          obstaclePassCount++;
          tSelesaiAvoid = now;
          bypassSemuaSensorUS();
          pindahState(ST_CARI_GARIS, now);
          break;
        }
      }
      break;
    }

    // PURE WALL: FOLLOW (Overdamped PD 12 cm, koridor 11-13 cm, tanpa counter sudut kaku)
    case ST_UWALL_FOLLOW_PID: {
      subStatusGaris = (wallSide < 0) ? "UW-FL" : "UW-FR";
      statusLabelUI  = (wallSide < 0) ? "PURE WALL: SUSUR KIRI (12cm)" : "PURE WALL: SUSUR KANAN (12cm)";

      if (wallTickReady) {
        const float distSide       = (wallSide < 0) ? distKiri : distKanan;
        const float wallLostAutoCm = max(WALL_PURE_LOST_CM, setpointWallAktif + WALL_AUTO_LOST_DELTA);
        const bool  stepJump       = (prevSideWallSample < 75.0f) &&
                                     ((distSide - prevSideWallSample) > WALL_AUTO_STEP_JUMP) &&
                                     (distSide > setpointWallAktif + 6.5f);

        // Prioritas Keselamatan #1: Halangan di depan -> Stop lalu Front-Swing sampai depan lega
        if (distDepan <= WALL_EMERGENCY_CM || (distDepan <= batasDepanWall && ++cntWallFront >= 2)) {
          pindahStateDenganRemWall(ST_UWALL_TURN_OUT, now);
          break;
        } else if (distDepan > batasDepanWall) {
          cntWallFront = 0;
        }

        // Cooldown pasca Hard Evade / Soft Repel (< 8.5 cm) agar pantulan miring tidak memicu sudut palsu
        if (distSide < WALL_MIN_SAFE_CM) {
          tWallEvadeHoldUntil = now + WALL_EVADE_CORNER_HOLD_MS;
        }

        // Proteksi Zona Buta 45° (Specular Drop Guard)
        if (prevSideWallSample < WALL_SPECULAR_GUARD_CM && distSide > wallLostAutoCm) {
          if (++specularGuardCnt <= 3) {
            tWallEvadeHoldUntil = now + WALL_EVADE_CORNER_HOLD_MS;
            const int crawlSpd = max(PWM_MIN_GERAK + 6, (int)lroundf((float)baseWallSpd * 0.74f));
            const int spdDalam = min(195, crawlSpd + 14);
            const int spdLuar  = max(PWM_MIN_GERAK, crawlSpd - 16);
            if (wallSide < 0) setMotorWallHalus(spdDalam, spdLuar, 16.0f);
            else              setMotorWallHalus(spdLuar, spdDalam, 16.0f);
            cntWallCorner = 0;
            break;
          }
        } else {
          specularGuardCnt = 0;
        }

        // Deteksi sudut luar murni (sensor samping lepas > 24 cm, 2 sampel berturut-turut)
        if ((distSide > wallLostAutoCm || stepJump) && distDepan > (batasDepanWall + 4.0f)) {
          if (now < tWallEvadeHoldUntil) {
            cntWallCorner = 0;
            setMotorWallHalus(baseWallSpd, baseWallSpd, 12.0f);
            break;
          }
          cntWallCorner++;
          if (cntWallCorner == 1) {
            setMotorWallHalus(baseWallSpd, baseWallSpd, 12.0f);
            break;
          }
          pindahState(ST_UWALL_CORNER_CLEAR, now);
          break;
        }
        cntWallCorner = 0;
        if (distSide < 75.0f) prevSideWallSample = distSide;
        else                  prevSideWallSample = 999.0f;

        jalankanWallPID(dtWall, wallSide, (elapsed < WALL_POST_TURN_CRAWL_MS));
      }
      break;
    }

    // PURE WALL: CORNER-HINGE TAHAP 1 (Short Corner-Step ~240 ms seukuran jarak US depan -> poros roda)
    case ST_UWALL_CORNER_CLEAR: {
      subStatusGaris = "UW-CL";
      statusLabelUI  = "PURE WALL: SHORT CORNER-STEP";

      if (wallTickReady) {
        const float distSide = (wallSide < 0) ? distKiri : distKanan;
        if (distDepan <= WALL_EMERGENCY_CM || (distDepan <= batasDepanWall && ++cntWallFront >= 2)) {
          pindahStateDenganRemWall(ST_UWALL_TURN_OUT, now);
          break;
        } else if (distDepan > batasDepanWall) {
          cntWallFront = 0;
        }

        // Pembatalan false corner di 120 ms awal bila dinding muncul kembali stabil
        if (elapsed < 120UL && distSide <= min(setpointWallAktif + 3.5f, 22.0f)) {
          if (++cntWallAda >= 2) {
            kunciSetpointWallOtomatis(distSide);
            pindahState(ST_UWALL_FOLLOW_PID, now);
            break;
          }
        } else {
          cntWallAda = 0;
        }

        setMotorWallHalus(baseWallSpd, baseWallSpd, 14.0f);

        if (elapsed >= (unsigned long)wallClearanceMs) {
          pindahStateDenganRemWall(ST_UWALL_CORNER_WRAP, now);
          break;
        }
      }
      break;
    }

    // PURE WALL: CORNER-HINGE TAHAP 2 (Front-Swing pelan berbasis sensor; jika dinding habis -> lurus tenang)
    case ST_UWALL_CORNER_WRAP: {
      subStatusGaris = (arahMasuk < 0) ? "UW-WL" : "UW-WR";
      statusLabelUI  = (arahMasuk < 0) ? "PURE WALL: SWING SUDUT KIRI" : "PURE WALL: SWING SUDUT KANAN";

      // Front-Swing pelan ke sisi dinding sampai sensor samping mengunci sisi baru
      putarSwingWall(arahMasuk);
#if 0 // [ARCHIVE TANK PIVOT]
      putarTempat(arahMasuk);
#endif

      if (wallTickReady) {
        const float distSide = (wallSide < 0) ? distKiri : distKanan;
        const unsigned long maxWrapMs = max(650UL, (unsigned long)durasiBelokWall + 60UL);

        if (distDepan <= WALL_EMERGENCY_CM || (distDepan <= batasDepanWall && ++cntWallFront >= 2)) {
          pindahStateDenganRemWall(ST_UWALL_TURN_OUT, now);
          break;
        } else if (distDepan > batasDepanWall) {
          cntWallFront = 0;
        }

        // Kunci dinding baru begitu US samping masuk <= 18 cm atau melewati titik terdekat (valley)
        if (catatDeteksiDindingSamping(distSide)) {
          if (distSide < wrapMinDist) wrapMinDist = distSide;
          const bool sudahKoridor = (distSide <= WALL_WRAP_LOCK_CM);
          const bool lewatValley  = (wrapMinDist < 28.0f && distSide >= (wrapMinDist + WALL_WRAP_VALLEY_CM));
          if (sudahKoridor || lewatValley) {
            kunciSetpointWallOtomatis(distSide);
            pindahStateDenganRemWall(ST_UWALL_FOLLOW_PID, now);
            break;
          }
        }

        // Batas sudut ~90-95°: jika tidak ada dinding baru, langsung lurus tenang (BUKAN melingkar)
        if (elapsed >= maxWrapMs) {
          pindahStateDenganRemWall(ST_UWALL_ACQUIRE, now);
          break;
        }
      }
      break;
    }

    case ST_UWALL_REJOIN_LINE: {
      subStatusGaris = (arahKeluar < 0) ? "UW-JL" : "UW-JR";
      statusLabelUI  = (arahKeluar < 0) ? "GARIS KETEMU: PIVOT KIRI" : "GARIS KETEMU: PIVOT KANAN";
      const unsigned long tSelesaiMaju = WALL_REJOIN_ADVANCE_MS;
      const unsigned long tSelesaiRem  = tSelesaiMaju + REM_MANUVER_MS;
      const unsigned long tMulaiPivot  = tSelesaiRem + WALL_PRE_SWING_STOP_MS;
      if (elapsed < tSelesaiMaju) {
        // Maju bawa poros kedua roda kuning tepat di atas garis hitam
        const int advSpd = max(PWM_MIN_GERAK + 6, (int)lroundf((float)baseWallSpd * 0.80f));
        setMotorWallHalus(advSpd, advSpd, 16.0f);
      } else if (elapsed < tSelesaiRem) {
        remR();
      } else if (elapsed < tMulaiPivot) {
        stopR();
      } else {
        const unsigned long tTurn = elapsed - tMulaiPivot;
        const unsigned long maxRejoinMs = max(1650UL, msSudut(160.0f, arahKeluar));
        float g[3]; bacaGelap(g);
        // Tank Pivot pelan dengan poros tepat di atas garis -> TCRT5000 menyapu langsung ke garis!
        putarPivotWallPelan(arahKeluar);
#if 0 // [ARCHIVE FRONT SWING REJOIN] Poros di roda dalam membuat TCRT5000 tergeser ~8cm dari garis
        putarSwingWall(arahKeluar);
#endif

        if (g[0] < SISI_ON && g[1] < TENGAH_ADA && g[2] < SISI_ON) {
          rejoinKeluarGaris = true;
        }
        const float gLead  = (arahKeluar < 0) ? g[0] : g[2];
        const float gOther = (arahKeluar < 0) ? g[2] : g[0];
        const bool garisKetemu = (g[1] >= TENGAH_ADA || gLead >= 0.20f || (tTurn >= 420UL && gOther >= 0.24f));
        const bool siapKunci   = (tTurn >= WALL_REJOIN_MIN_PIVOT_MS) &&
                                 (rejoinKeluarGaris || tTurn >= 320UL) &&
                                 garisKetemu;
        if (siapKunci || tTurn >= maxRejoinMs) {
          const bool wasStandalone = wallStandaloneMode;
          obstaclePassCount++;
          tSelesaiAvoid   = now;
          tKebalCrossbar  = now + 1200UL;
          tKebalHindar    = now + 1500UL;
          arahTerakhir    = arahKeluar;
          if (wasStandalone) {
            remR();
            hentikanRobot(now);
            statusLabelUI = siapKunci ? "WALL SELESAI DI GARIS" : "WALL SELESAI (TIMEOUT GARIS)";
            setLastMsg(siapKunci
                         ? "Mode Wall selesai: garis hitam terkunci (%s) & berhenti di garis."
                         : "Mode Wall berakhir di garis (timeout pivot rejoin).",
                       (arahKeluar < 0) ? "KIRI" : "KANAN");
          } else if (siapKunci) {
            bypassSemuaSensorUS();
            modePelanSampai = now + WALL_REJOIN_SOFT_LINE_MS;
            setLastMsg("Wall #%d selesai! Belok %s kunci garis -> Semua US BYPASS.",
                       obstaclePassCount, (arahKeluar < 0) ? "KIRI" : "KANAN");
            pindahState(ST_IKUTI_GARIS, now);
            if (g[1] >= TENGAH_ADA) zonaGaris = ZONA_TENGAH_B;
            else                    zonaGaris = (arahKeluar < 0) ? ZONA_SENSOR_A : ZONA_SENSOR_C;
            if (REM_MS > 0) { remSampai = now + max(40UL, (unsigned long)(REM_MS * 70 / 100)); remR(); }
          } else {
            bypassSemuaSensorUS();
            pindahState(ST_CARI_GARIS, now);
          }
        }
      }
      break;
    }

    case ST_FINISH_STOP:
      subStatusGaris = "FINSH";
      statusLabelUI  = "FINISH SELESAI";
      if (elapsed < 85UL) {
        remR();
      } else {
        stopR();
        robotAktif = false;
      }
      break;

    case ST_UJI_TUNING:
      jalankanUjiTuning(now);
      break;

    case ST_TES_LURUS: {
      subStatusGaris = "TES  ";
      statusLabelUI  = "TES JALAN LURUS";
      if (elapsed < TES_LURUS_MS) {
        resetDynamicLineTrim();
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
