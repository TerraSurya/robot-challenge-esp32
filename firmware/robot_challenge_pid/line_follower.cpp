#include "line_follower.h"
#include "config.h"
#include "robot_state.h"
#include "motor_driver.h"
#include "sensors.h"
#include "mission_fsm.h"
#include "advanced_tuning.h"

// ============================================================================
//     OBSERVER TOPOLOGIS 7-ZONA + COUNTER-STEER PD + EARLY LEAD-SENSOR BRAKE
//     Khusus Geometri: a(-2.90cm) __1.6cm__ b(0.00cm) __1.5cm__ c(+2.80cm)
//     Rentang Luar = 7.0 cm | Lebar Garis Hitam = 2.0 cm | Poros Depan/Tengah
// ============================================================================

static unsigned long tZonaMulai         = 0;
static unsigned long tMasukB            = 0;
static unsigned long tTahanPalang       = 0;
#if 0 // [ARCHIVE CROSSBAR WINDOW]
static unsigned long tCrossHit[3]       = {0, 0, 0};
static unsigned long tCrossPreBrake     = 0;
#endif
static int8_t        sisiMasukB         = 0;     // -1 masuk B dari kiri, +1 dari kanan
static int8_t        arahDriftTerakhir  = +1;    // Memori arah geser halus terakhir (-1 / +1)
static float         peakGelapSisi      = 0.0f;
static float         counterSteerBias   = 0.0f;  // Pulsa pelurus sudut bodi saat masuk tengah B
static bool          dariZonaLuar       = false; // Apakah sebelumnya sempat mengenai sensor A/C?
static bool          sudahTengahPenuh   = false; // Apakah sudah mencapai puncak tengah B (>=55%)?
static bool          dariSisiKeCelah    = false;
static bool          probeCelahDibalik  = false;
static float         autoTrimLine       = 0.0f;  // Adaptive slow auto-trim untuk kompensasi drift baterai/caster
static bool          crossbarArmed      = false; // Hanya aktif setelah melaju lurus stabil >= CROSSBAR_ARM_MS
static unsigned long tLurusValidMulai   = 0;

static float bentukError(float e) {
  return e * (BENTUK + (1.0f - BENTUK) * fabs(e));
}

static void menujuTarget(float target) {
  float selisih = target - keluaran;
  bool naikSearah = (fabs(target) > fabs(keluaran)) && (target * keluaran >= 0.0f);
  if (naikSearah) keluaran += constrain(selisih, -OUT_NAIK, OUT_NAIK);
  else            keluaran += constrain(selisih, -OUT_TURUN, OUT_TURUN);
}

static void perbaruiLabelZona() {
  switch (zonaGaris) {
    case ZONA_LEPAS_KIRI:  subStatusGaris = "Z-3LK"; statusLabelUI = "TIKUNG TAJAM KIRI";  break;
    case ZONA_SENSOR_A:    subStatusGaris = "Z-2SA"; statusLabelUI = "TEPI KIRI (-2.9cm)"; break;
    case ZONA_CELAH_AB:    subStatusGaris = "Z-1CA"; statusLabelUI = "CELAH KIRI (-1.4cm)";break;
    case ZONA_TENGAH_B:    subStatusGaris = "Z0-TB"; statusLabelUI = "TENGAH (0.0cm)";     break;
    case ZONA_CELAH_BC:    subStatusGaris = "Z+1CB"; statusLabelUI = "CELAH KANAN (+1.4cm)";break;
    case ZONA_SENSOR_C:    subStatusGaris = "Z+2SC"; statusLabelUI = "TEPI KANAN (+2.8cm)";break;
    case ZONA_LEPAS_KANAN: subStatusGaris = "Z+3RK"; statusLabelUI = "TIKUNG TAJAM KANAN"; break;
  }
}

void resetPD() {
  pdBaru             = true;
  dFilt              = 0.0f;
  keluaran           = 0.0f;
  targetSetir        = 0.0f;
  sisiKiri           = false;
  sisiKanan          = false;
  tepiSejak          = 0;
  arahTikung         = 0;
  remSampai          = 0;
  zonaGaris          = ZONA_TENGAH_B;
  posGarisCm         = 0.0f;
  tZonaMulai         = millis();
  tMasukB            = tZonaMulai;
  tTahanPalang       = 0;
#if 0 // [ARCHIVE CROSSBAR WINDOW]
  tCrossHit[0]       = 0;
  tCrossHit[1]       = 0;
  tCrossHit[2]       = 0;
  tCrossPreBrake     = 0;
#endif
  sisiMasukB         = 0;
  counterSteerBias   = 0.0f;
  dariZonaLuar       = false;
  sudahTengahPenuh   = true;
  dariSisiKeCelah    = false;
  probeCelahDibalik  = false;
  autoTrimLine       = 0.0f;
  crossbarArmed      = false;
  tLurusValidMulai   = 0;
  tengahMaks         = TMAKS_AWAL;
  resetDynamicLineTrim();
}

// Mengestimasi posisi kontinu garis (cm) lintas 7 zona & mengembalikan true bila
// terjadi tangkapan balik dari Zona +-3 (memicu Early Lead-Sensor Brake!)
static bool hitungObserver7Zona(const float g[3], unsigned long now) {
  bool onA = (g[0] >= SISI_ON);
  bool onB = (g[1] >= TENGAH_ADA);
  bool onC = (g[2] >= SISI_ON);
  bool triggerEarlyBrake = false;

  // --------------------------------------------------------------------------
  // KASUS 1: Sensor Tengah B Aktif (Termasuk Irisan Lebar / Palang)
  // --------------------------------------------------------------------------
  if (onB) {
    if (zonaGaris == ZONA_LEPAS_KIRI || zonaGaris == ZONA_LEPAS_KANAN) {
      triggerEarlyBrake = true;
    }

    // Bila dua sensor aktif secara bersamaan (tepi palang atau pertigaan cabang)
    if (onA || onC) {
      float sumG = g[0] + g[1] + g[2];
      if (onA && !onC && tahapMisi == 1 && g[1] >= 0.30f) {
        // Pertigaan cabang kiri di Tahap #1 (Gambar 1): PRIORITAS LURUS agar menyentuh garis tebal #1
        posGarisCm = 0.0f;
      } else {
        posGarisCm = (POS_SENS_A_CM * g[0] + POS_SENS_C_CM * g[2]) / sumG;
      }
      zonaGaris  = ZONA_TENGAH_B;
      perbaruiLabelZona();
      return triggerEarlyBrake;
    }

    // Transisi masuk ke Sensor Tengah B murni [0, B, 0]
    if (zonaGaris != ZONA_TENGAH_B) {
      sisiMasukB        = (zonaGaris < 0) ? -1 : +1;
      sudahTengahPenuh  = false;
      tMasukB           = now;
      tZonaMulai        = now;
      dariSisiKeCelah   = false;
      probeCelahDibalik = false;
      zonaGaris         = ZONA_TENGAH_B;
    }

    // Aktifkan pulsa Counter-Steer pelurus sudut bodi HANYA setelah garis benar-benar
    // masuk mantap ke tengah B (>= 55% puncak), agar tidak mental balik ke celah asal!
    if (!sudahTengahPenuh && mentah[1] >= 0.55f * tengahMaks) {
      sudahTengahPenuh = true;
      float magCS      = (dariZonaLuar ? 0.22f : 0.14f) * (Kd / 1.05f);
      counterSteerBias = -(float)sisiMasukB * magCS;
      dariZonaLuar     = false;
    }

    // Pelajari nilai puncak gelap sensor B saat sudah tenang di tengah
    if (sudahTengahPenuh && (now - tMasukB > 130)) {
      if (mentah[1] > tengahMaks) tengahMaks += 0.20f * (mentah[1] - tengahMaks);
      else                        tengahMaks -= TMAKS_DECAY;
      tengahMaks = constrain(tengahMaks, TMAKS_BAWAH, 1.0f);
    }

    // Baca petunjuk miring tipis pra-deadband
    float dSkirt = mentah[2] - mentah[0];
    if (dSkirt > EPS_SISI)       { tandaGeser = +1; arahDriftTerakhir = +1; }
    else if (dSkirt < -EPS_SISI) { tandaGeser = -1; arahDriftTerakhir = -1; }

    float rasioTurun = constrain(1.0f - (mentah[1] / tengahMaks), 0.0f, 1.0f);

    if (!sudahTengahPenuh) {
      posGarisCm = (float)sisiMasukB * (0.85f * rasioTurun);
    } else {
      if (LURUS_RATA && rasioTurun < 0.22f) {
        posGarisCm = 0.0f;
      } else if (MODE_TENGAH && rasioTurun >= TURUN_MIN) {
        int8_t arah = (tandaGeser != 0) ? tandaGeser : arahDriftTerakhir;
        posGarisCm = (float)arah * KT * 1.10f * rasioTurun;
      } else {
        posGarisCm = 0.0f;
      }
    }

    perbaruiLabelZona();
    return triggerEarlyBrake;
  }

  tTahanPalang = 0;

  // --------------------------------------------------------------------------
  // KASUS 2: Sensor Kiri A Aktif [A, 0, 0] -> Zona -2 (-2.05 s/d -2.95 cm)
  // --------------------------------------------------------------------------
  if (onA && !onC) {
    // EARLY LEAD-SENSOR BRAKE: baru saja kembali dari lepas luar kiri (-3)!
    if (zonaGaris == ZONA_LEPAS_KIRI) {
      triggerEarlyBrake = true;
    }
    if (zonaGaris != ZONA_SENSOR_A) {
      zonaGaris       = ZONA_SENSOR_A;
      tZonaMulai      = now;
      peakGelapSisi   = g[0];
      dariSisiKeCelah = false;
    } else if (g[0] > peakGelapSisi) {
      peakGelapSisi = g[0];
    }

    dariZonaLuar      = true;
    counterSteerBias  = 0.0f;
    arahTerakhir      = -1;
    arahDriftTerakhir = -1;
    tandaGeser        = -1;
    posGarisCm        = -2.00f - (0.95f * g[0]);
    perbaruiLabelZona();
    return triggerEarlyBrake;
  }

  // --------------------------------------------------------------------------
  // KASUS 3: Sensor Kanan C Aktif [0, 0, C] -> Zona +2 (+1.95 s/d +2.85 cm)
  // --------------------------------------------------------------------------
  if (onC && !onA) {
    // EARLY LEAD-SENSOR BRAKE: baru saja kembali dari lepas luar kanan (+3)!
    if (zonaGaris == ZONA_LEPAS_KANAN) {
      triggerEarlyBrake = true;
    }
    if (zonaGaris != ZONA_SENSOR_C) {
      zonaGaris       = ZONA_SENSOR_C;
      tZonaMulai      = now;
      peakGelapSisi   = g[2];
      dariSisiKeCelah = false;
    } else if (g[2] > peakGelapSisi) {
      peakGelapSisi = g[2];
    }

    dariZonaLuar      = true;
    counterSteerBias  = 0.0f;
    arahTerakhir      = +1;
    arahDriftTerakhir = +1;
    tandaGeser        = +1;
    posGarisCm        = +1.95f + (0.90f * g[2]);
    perbaruiLabelZona();
    return triggerEarlyBrake;
  }

  // --------------------------------------------------------------------------
  // KASUS 4: Ketiga Sensor Putih [0, 0, 0] -> Bedakan Celah Dalam vs Lepas Luar!
  // --------------------------------------------------------------------------
  counterSteerBias = 0.0f;
  if (zonaGaris == ZONA_TENGAH_B) {
    // Baru saja turun dari B -> PASTI masuk ke Celah Dalam (1.6cm / 1.5cm), BUKAN lepas jalur!
    if (mentah[2] > mentah[0] + 0.02f) {
      zonaGaris         = ZONA_CELAH_BC;
      probeCelahDibalik = false;
    } else if (mentah[0] > mentah[2] + 0.02f) {
      zonaGaris         = ZONA_CELAH_AB;
      probeCelahDibalik = false;
    } else if (sisiMasukB != 0 && (now - tMasukB < 1400)) {
      // Jika sempat melewati tengah penuh (sudahTengahPenuh) lalu keluar B, berarti tembus ke celah seberang!
      // Jika hanya menyerempet pinggir B (!sudahTengahPenuh), berarti masih jatuh di celah yang sama!
      if (sudahTengahPenuh) {
        zonaGaris = (sisiMasukB < 0) ? ZONA_CELAH_BC : ZONA_CELAH_AB;
      } else {
        zonaGaris = (sisiMasukB < 0) ? ZONA_CELAH_AB : ZONA_CELAH_BC;
      }
      probeCelahDibalik = false;
    } else {
      zonaGaris         = (arahDriftTerakhir >= 0) ? ZONA_CELAH_BC : ZONA_CELAH_AB;
      probeCelahDibalik = false;
    }
    tZonaMulai        = now;
    dariSisiKeCelah   = false;
    arahDriftTerakhir = (zonaGaris == ZONA_CELAH_BC) ? +1 : -1;
  } else if (zonaGaris == ZONA_SENSOR_A || zonaGaris == ZONA_SENSOR_C) {
    unsigned long durSisi = now - tZonaMulai;
    bool isKiri = (zonaGaris == ZONA_SENSOR_A);

    // Jika sensor luar tersapu pekat & cepat (<130ms) -> tikungan tajam keluar sensor luar!
    if (peakGelapSisi >= 0.55f && durSisi < 130) {
      zonaGaris       = isKiri ? ZONA_LEPAS_KIRI : ZONA_LEPAS_KANAN;
      dariSisiKeCelah = false;
    } else {
      // Selain itu: garis sedang meluncur kembali melintasi Celah Dalam menuju B
      zonaGaris       = isKiri ? ZONA_CELAH_AB : ZONA_CELAH_BC;
      dariSisiKeCelah = true;
    }
    tZonaMulai = now;
  } else if (zonaGaris == ZONA_CELAH_AB || zonaGaris == ZONA_CELAH_BC) {
    if (mentah[0] > mentah[2] + 0.035f && mentah[0] > 0.055f) {
      zonaGaris = ZONA_CELAH_AB;
    } else if (mentah[2] > mentah[0] + 0.035f && mentah[2] > 0.055f) {
      zonaGaris = ZONA_CELAH_BC;
    }

    unsigned long tDiCelah = now - tZonaMulai;
    if (dariSisiKeCelah) {
      // Beri waktu 250ms untuk melintasi celah 1.6cm secara landai; jika belum ketemu B -> tikungan tajam!
      if (tDiCelah >= 250) {
        zonaGaris       = (zonaGaris == ZONA_CELAH_AB) ? ZONA_LEPAS_KIRI : ZONA_LEPAS_KANAN;
        tZonaMulai      = now;
        dariSisiKeCelah = false;
      }
    } else {
      if (!probeCelahDibalik && tDiCelah >= 200) {
        zonaGaris         = (zonaGaris == ZONA_CELAH_AB) ? ZONA_CELAH_BC : ZONA_CELAH_AB;
        arahDriftTerakhir = (zonaGaris == ZONA_CELAH_BC) ? +1 : -1;
        probeCelahDibalik = true;
      }
    }
  }

  // Tetapkan posGarisCm sesuai zona aktif saat [0, 0, 0]
  switch (zonaGaris) {
    case ZONA_CELAH_AB:    posGarisCm = POS_GAP_AB_CM; break;
    case ZONA_CELAH_BC:    posGarisCm = POS_GAP_BC_CM; break;
    case ZONA_LEPAS_KIRI:  posGarisCm = POS_OUT_L_CM;  arahTerakhir = -1; break;
    case ZONA_LEPAS_KANAN: posGarisCm = POS_OUT_R_CM;  arahTerakhir = +1; break;
    default:               posGarisCm = 0.0f;          break;
  }

  perbaruiLabelZona();
  return false;
}

// Dipanggil saat STOP agar pengguna bisa menggeser robot dengan tangan & melihat Zona di Web UI
void updateZonaPreviewIdle(unsigned long now) {
  float g[3];
  bacaGelap(g);
  hitungObserver7Zona(g, now);
}

void prosesIkutiGaris(unsigned long now) {
  // 1. Tahan fase REM AKTIF jika sedang mengerem pasca tikungan tajam
  if (remSampai != 0) {
    if (now < remSampai) {
      remR();
      subStatusGaris = "REM  ";
      statusLabelUI  = "REM PENAHAN";
      return;
    }
    remSampai = 0;
  }

  // 2. Cek Wall Merah 30cm di depan (hanya saat modeSensorUS == US_MODE_DEPAN_SAJA)
  //    Tetap panggil cekObstacleDepan() saat tikungan agar buffer filter US hangat;
  //    trigger masuk Wall diizinkan saat tidak tikung tajam ATAU darurat <= 14 cm.
  bool sedangTikungTajam = (zonaGaris == ZONA_LEPAS_KIRI || zonaGaris == ZONA_LEPAS_KANAN);
  if (cekObstacleDepan(now) && (!sedangTikungTajam || distDepan <= 14.0f)) {
    const float dAwal = distDepan;
    const int8_t arahDefault = (faseWallTarget >= 2) ? +1 : -1;
    mulaiHindarWallUltrasonik(arahDefault, false, now);
    if (arahHindar == arahDefault) {
      setLastMsg("Wall Fase %u (%.1fcm)! Hindar %s -> 3-US ON.",
                 (unsigned)faseWallTarget, dAwal, (arahHindar < 0) ? "KIRI" : "KANAN");
    }
    return;
  }

  // 3. Baca 3 sensor garis (oversampling 8x + deadband 14%)
  float g[3];
  bacaGelap(g);

  bool semuaPutih = (g[0] < SISI_ON && g[1] < TENGAH_ADA && g[2] < SISI_ON);

  updateSisi(g);

  // 4. Deteksi Garis Hitam Horizontal Patuh Geometri 7-Zona:
  //    Rentang A(-2.9cm)..C(+2.8cm) = 5.7cm >> lebar garis 2.0cm, sehingga hanya sah
  //    apabila KETIGA sensor (A, B, DAN C) gelap SERENTAK pada pembacaan saat ini.
  //    Jika hanya 1 atau 2 sensor yang gelap ([A,B] atau [B,C]), TIDAK BOLEH memotong
  //    Observer 7-Zona agar pelacakan garis lurus & tikungan bekerja murni 100%.
  const bool sensorTerangkat = calOK &&
                               (rawADC[0] > calB[0] + 380) &&
                               (rawADC[1] > calB[1] + 380) &&
                               (rawADC[2] > calB[2] + 380);
  if (sedangTikungTajam || now < tKebalCrossbar || sensorTerangkat) {
    crossbarArmed    = false;
    tLurusValidMulai = 0;
    hitamPenuhSejak  = 0;
  } else {
    const bool garisLurusValid = (g[1] >= 0.30f && g[0] < 0.20f && g[2] < 0.20f);
    if (!crossbarArmed) {
      if (garisLurusValid) {
        if (tLurusValidMulai == 0) tLurusValidMulai = now;
        if (now - tLurusValidMulai >= CROSSBAR_ARM_MS) {
          crossbarArmed = true;
        }
      } else {
        tLurusValidMulai = 0;
      }
    }

    if (crossbarArmed && semuaSensorHitam(g)) {
      if (hitamPenuhSejak == 0) hitamPenuhSejak = now;
      if (now - hitamPenuhSejak >= tuning.tandaKonfirmasi) {
        hitamPenuhSejak  = 0;
        crossbarArmed    = false;
        tLurusValidMulai = 0;
        hitCount++;

        if (tahapMisi >= 4 && stopDiFinish && modeFinish != 2) {
          remR();
          setLastMsg("FINISH (#4)! Garis hitam horizontal terdeteksi (%s).",
                     kunciTahapUji ? "Kunci Uji" : "Tuntas");
          pindahState(ST_FINISH_STOP, now);
          return;
        }
        if (tahapMisi == 3) {
          remR();
          setLastMsg("Garis #3! Ketiga sensor deteksi -> Belok Kanan menuju Tahap #4.");
          pindahState(ST_TAHAP3_BELOK_KANAN, now);
          return;
        }
        if (tahapMisi == 1) {
          setLastMsg("Garis #1! Dorong (%dms) -> Mundur -> Belok Kiri.", pushKotakMs);
        } else {
          setLastMsg("Garis #%u! Dorong (%dms) -> Mundur Aman -> Putar 180°.",
                     (unsigned)tahapMisi, pushKotakMs);
        }
        pindahState(ST_PUSH_KOTAK, now);
        return;
      }
      subStatusGaris = "PRE-H";
      statusLabelUI  = "KONFIRMASI GARIS HORIZONTAL";
      terapkan(0.0f, min(POWER_GARIS, POWER_PELAN_DEF));
      return;
    }
    hitamPenuhSejak = 0;
#if 0 // [ARCHIVE CROSSBAR WINDOW] Dinonaktifkan karena mengunci setir 85ms saat 2 sensor kena garis lurus
    const bool k0 = (g[0] >= CROSSBAR_SIDE_MIN);
    const bool k1 = (g[1] >= CROSSBAR_MID_MIN);
    const bool k2 = (g[2] >= CROSSBAR_SIDE_MIN);
    if (k0) tCrossHit[0] = now;
    if (k1) tCrossHit[1] = now;
    if (k2) tCrossHit[2] = now;
    const bool duaSebelah = (k1 && (k0 || k2));
    if (duaSebelah) {
      if (tCrossPreBrake == 0) tCrossPreBrake = now;
      if (now - tCrossPreBrake <= CROSSBAR_PREBRAKE_MS) {
        terapkan(0.0f, min(POWER_GARIS, POWER_PELAN_DEF));
        return;
      }
    }
#endif
  }

  // 5. Cek Titik FINISH Putih (hanya bila modeFinish == 0 [keduanya] atau == 2 [putih saja])
  bool dariLurusTengah = (zonaGaris == ZONA_TENGAH_B || zonaGaris == ZONA_CELAH_AB || zonaGaris == ZONA_CELAH_BC);
  if (semuaPutih && stopDiFinish && modeFinish != 1 && tahapMisi >= 4 &&
      (now - tSelesaiAvoid > 250) && !sedangTikungTajam && dariLurusTengah) {
    if (finishPutihSejak == 0) finishPutihSejak = now;
    if (now - finishPutihSejak >= tuning.finishKonfirmasi) {
      remR();
      setLastMsg("FINISH! Robot berhenti tepat di garis Finish.");
      pindahState(ST_FINISH_STOP, now);
      return;
    }
  } else {
    finishPutihSejak = 0;
  }

  // 6. Jalankan Observer 7-Zona & Cek Early Lead-Sensor Braking!
  bool earlyBrake = hitungObserver7Zona(g, now);
  if (earlyBrake && REM_MS > 0) {
    // Rem awal begitu sensor luar (A/C) menangkap garis kembali 2.9 cm sebelum B!
    unsigned long durasiEarly = max(30UL, (unsigned long)(REM_MS * 65 / 100));
    remSampai      = now + durasiEarly;
    keluaran       = 0.0f;
    dFilt          = 0.0f;
    pdBaru         = true;
    subStatusGaris = "E-REM";
    statusLabelUI  = "REM AWAL TEPI";
    remR();
    return;
  }

  // 7. Penanganan Khusus Zona +-3 (Tikungan Tajam di Luar Bentang 7 cm)
  if (zonaGaris == ZONA_LEPAS_KIRI || zonaGaris == ZONA_LEPAS_KANAN) {
    int arah = (zonaGaris == ZONA_LEPAS_KIRI) ? -1 : +1;
    arahTikung = arah;
    if (now - tZonaMulai >= TIKUN_MAKS_MS) {
      arahTikung = 0;
      pindahState(ST_CARI_GARIS, now);
      return;
    }
    putarTikung(arah);
    return;
  }
  arahTikung = 0;

  // Pengaman jika tertahan di celah putih terlalu lama tanpa menyentuh sensor manapun
  unsigned long batasPutihMs = (now < modePelanSampai) ? 950UL : 650UL;
  if (semuaPutih && (now - tZonaMulai >= batasPutihMs)) {
    pindahState(ST_CARI_GARIS, now);
    return;
  }

  // 8. Kendali Kontinu Counter-Steer PD (Zona -2, -1, 0, +1, +2)
  if (now - tPD >= PD_MS) {
    tPD = now;
    float errNorm = posGarisCm / SKALA_NORM_CM;

    if (pdBaru) {
      errF    = errNorm;
      lastErr = errNorm;
      dFilt   = 0.0f;
      pdBaru  = false;
    }

    errF += ERR_FILTER * (errNorm - errF);
    float dRaw = (errF - lastErr) * (20.0f / PD_MS);
    lastErr = errF;
    dFilt += D_FILTER * (dRaw - dFilt);

    // Peluruhan eksponensial pulsa Counter-Steer pelurus sudut bodi (~140 ms)
    counterSteerBias *= 0.88f;
    if (fabs(counterSteerBias) < 0.015f) counterSteerBias = 0.0f;

    // Adaptive slow auto-trim hanya saat pelacakan lurus/landai (Zona -1..+1), beku saat tikungan
    if (abs((int)zonaGaris) <= 1 && counterSteerBias == 0.0f && tTahanPalang == 0) {
      autoTrimLine = constrain(autoTrimLine + AUTO_TRIM_KI * errF * (PD_MS / 1000.0f),
                               -AUTO_TRIM_MAKS, AUTO_TRIM_MAKS);
      setDynamicLineTrim(autoTrimLine);
    }

    float target = constrain(Kp * bentukError(errF) + Kd * dFilt + counterSteerBias, -0.88f, 0.88f);

    // Kunci lurus rata HANYA setelah pulsa Counter-Steer selesai & tenang di tengah B
    bool tenangDiTengah = (zonaGaris == ZONA_TENGAH_B) && sudahTengahPenuh &&
                          (counterSteerBias == 0.0f) && (now - tMasukB > 180) && (fabs(posGarisCm) < 0.05f);
    if (LURUS_RATA && tenangDiTengah && fabs(dFilt) < 0.03f) {
      target      = 0.0f;
      keluaran    = 0.0f;
      targetSetir = 0.0f;
    } else {
      targetSetir = target;
      menujuTarget(target);
    }
  }

  if (now < modePelanSampai) {
    subStatusGaris = "PELAN";
    statusLabelUI  = "CARI JALUR PELAN";
    terapkan(keluaran, min(POWER_GARIS, POWER_PELAN_DEF));
  } else {
    terapkan(keluaran);
  }
}

// ============================================================================
//     ECO PULSE-AND-COAST SEARCH: HEMAT BATERAI & ANTI-MACET TANPA AUTO-STOP
// ============================================================================
void prosesCariGaris(unsigned long now, unsigned long elapsed) {
  // Pantau 3 sensor secara kontinu (baik saat denyut ON maupun meluncur 0 PWM OFF!)
  float g[3];
  bacaGelap(g);
  if ((g[0] + g[1] + g[2]) > SUM_ADA) {
    pindahState(ST_IKUTI_GARIS, now);
    // Sinkronkan zona awal ke sensor yang pertama kali menemukan garis kembali
    if (g[0] >= SISI_ON && g[1] < TENGAH_ADA) {
      zonaGaris    = ZONA_SENSOR_A;
      arahTerakhir = -1;
    } else if (g[2] >= SISI_ON && g[1] < TENGAH_ADA) {
      zonaGaris    = ZONA_SENSOR_C;
      arahTerakhir = +1;
    } else {
      zonaGaris = ZONA_TENGAH_B;
    }
    if (REM_MS > 0) {
      remSampai = now + max(35UL, (unsigned long)(REM_MS * 55 / 100));
      remR();
    }
    setLastMsg("Jalur ditemukan kembali! Melanjutkan navigasi.");
    return;
  }

  // Arah utama pencarian mengikuti memori posisi garis terakhir yang terlihat
  int arahUtama = (arahTerakhir != 0) ? arahTerakhir : ((arahDriftTerakhir != 0) ? arahDriftTerakhir : 1);

  // Siklus Pulse-and-Coast: CARI_ON_MS ON + CARI_OFF_DEKAT / CARI_OFF_HEMAT OFF
  unsigned long offMs    = (elapsed < 6800UL) ? tuning.cariOff : tuning.cariHemat;
  unsigned long periodMs = tuning.cariOn + offMs;
  bool          pulseOn  = ((elapsed % periodMs) < tuning.cariOn);

  unsigned long cyc = elapsed % 6800UL;
  if (cyc < 2400UL) {
    subStatusGaris = "CARI1";
    statusLabelUI  = (arahUtama < 0) ? "CARI JALUR (KIRI)" : "CARI JALUR (KANAN)";
  } else if (cyc < 5400UL) {
    subStatusGaris = "CARI2";
    statusLabelUI  = "SAPU BALIK HEMAT";
  } else if (cyc < 6200UL) {
    subStatusGaris = "CARI3";
    statusLabelUI  = "LURUSKAN ARAH";
  } else {
    subStatusGaris = "MAJU~";
    statusLabelUI  = "MAJU CARI JALUR";
  }

  // Fase meluncur bebas arus (0 PWM = hemat baterai & cegah motor panas)
  if (!pulseOn) {
    stopR();
    return;
  }

  // Fase denyut bertenaga (mendapat Kick-Start dari setMotor saat mulai dari diam)
  int vK = max((int)ceilf(minPwmKiri())  + 8, (int)(tuning.cariPwm * TRIM_KIRI));
  int vR = max((int)ceilf(minPwmKanan()) + 8, (int)(tuning.cariPwm * TRIM_KANAN));

  if (cyc < 2400UL) {
    // Tahap 1 (0 - 2.4 dtk): Sapu ke arah garis terakhir terlihat
    if (arahUtama > 0) setMotor(vK, -vR); else setMotor(-vK, vR);
  } else if (cyc < 5400UL) {
    // Tahap 2 (2.4 - 5.4 dtk): Sapu balik cek sisi seberang (tikungan S)
    if (arahUtama > 0) setMotor(-vK, vR); else setMotor(vK, -vR);
  } else if (cyc < 6200UL) {
    // Tahap 3A (5.4 - 6.2 dtk): Kembalikan hadap bodi ke arah koridor utama
    if (arahUtama > 0) setMotor(vK, -vR); else setMotor(-vK, vR);
  } else {
    // Tahap 3B (6.2 - 6.8 dtk): Maju tipis berdenyut menyusuri jalur terakhir, lalu ulangi siklus!
    setMotor(vK, vR);
  }
}
