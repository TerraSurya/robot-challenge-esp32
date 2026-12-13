#include "wifi_portal.h"
#include "advanced_tuning.h"
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <esp_random.h>
#include "config.h"
#include "robot_state.h"
#include "motor_driver.h"
#include "line_follower.h"
#include "mission_fsm.h"
#include "mission_editor.h"
#include "storage_nvs.h"
#include "serial_cli.h"
#include "web_ui.h"
#include "tuning_test.h"

static WebServer webServer(80);
static bool isApMode = false;
static char robotId[9], sesiWall[17];
static uint32_t idUjiWall = 0, revisiUjiWall = 0, revisiUrungWall = 0;
struct ParameterWall;
static const ParameterWall *parameterUjiWall = nullptr, *parameterUrungWall = nullptr;
static const char* perintahUjiWall = "";
static char arahKeluarUjiWall = 'l';
static int nilaiUrungWall = 0;

static bool ujiWallSelesai() {
  return parameterUjiWall && ujiGerakTuntas();
}

struct SampelRun {
  unsigned long ms;
  int kiri, kanan, langkah;
  float jarak;
  char fase[40];
};
static SampelRun rekaman[64];
static unsigned int rekamanJumlah = 0;
static unsigned long waktuRun = 0, waktuSampel = 0;
static bool merekam = false;
static char hasilRun[96] = "";

static void rekamRun() {
  const unsigned long now = millis();
  const bool aktif = robotAktif || modeManual;
  if (!aktif && !merekam) return;
  if (aktif && !merekam) {
    waktuRun = now;
    rekamanJumlah = 0;
    hasilRun[0] = '\0';
  } else if (aktif && now - waktuSampel < 100) {
    return;
  }
  waktuSampel = now;
  merekam = aktif;
  auto& sampel = rekaman[rekamanJumlah++ % 64];
  sampel = {now - waktuRun, lastPwmL, lastPwmR, langkahRancanganMisi(), distDepan, {}};
  strlcpy(sampel.fase, statusLabelUI, sizeof(sampel.fase));
  if (!aktif) strlcpy(hasilRun, lastLogMsg, sizeof(hasilRun));
}

static void kirimRekamanRun() {
  String json = "{\"run\":";
  json.reserve(6400);
  json += merekam ? "true" : "false";
  json += ",\"result\":\"";
  json += hasilRun;
  json += "\",\"samples\":[";
  const unsigned int awal = rekamanJumlah > 64 ? rekamanJumlah - 64 : 0;
  for (unsigned int i = awal; i < rekamanJumlah; ++i) {
    const auto& s = rekaman[i % 64];
    char bagian[120];
    snprintf(bagian, sizeof(bagian), "%s[%lu,\"%s\",%d,%d,%.1f,%d]",
             i == awal ? "" : ",", s.ms, s.fase, s.kiri, s.kanan, s.jarak, s.langkah);
    json += bagian;
  }
  json += "]}";
  webServer.send(200, "application/json", json);
}
static bool permintaanEditor() {
  return webServer.header("X-Robot-Editor") == "1";
}

static void sendCmdAckJson(bool ok = true) {
  char json[320];
  snprintf(json, sizeof(json),
    "{\"ok\":%s,\"run\":%s,\"man\":%s,\"rev\":%lu,\"session\":\"%s\","
    "\"wallRun\":%lu,\"wallDone\":%s,\"msg\":\"%s\"}",
    ok ? "true" : "false",
    (robotAktif || modeManual) ? "true" : "false",
    modeManual ? "true" : "false",
    (unsigned long)configRev, sesiWall, (unsigned long)idUjiWall, ujiWallSelesai() ? "true" : "false",
    lastLogMsg
  );
  webServer.send(200, "application/json", json);
}

static void handleRoot() {
  webServer.send_P(200, "text/html", PAGE_HTML);
}

static float ambangWallAuto() {
  return batasDepanWall + constrain((POWER_GARIS - 0.36f) * 15.0f, 0.0f, 6.0f);
}

// Payload /status dengan mapping lengkap 3 sensor garis, 3 sensor ultrasonik & kecepatan roda
static void handleStatus() {
  int rssi = isApMode ? 0 : WiFi.RSSI();
  unsigned int hitam = 0;
  for (int i = 0; i < 3; i++) {
    if (gelapVal[i] > GELAP_PENUH) hitam |= 1U << i;
  }
  char json[1024];
  snprintf(json, sizeof(json),
    "{\"run\":%s,\"man\":%s,\"st\":\"%s\",\"sub\":\"%s\",\"zn\":%d,\"pos\":%.2f,"
    "\"stg\":%u,\"stdef\":%u,\"stlck\":%s,"
    "\"hit\":%d,\"obs\":%d,\"pl\":%d,\"pr\":%d,"
    "\"g\":[%d,%d,%d],\"m\":[%d,%d,%d],\"adc\":[%d,%d,%d],\"black\":%u,"
    "\"ud\":%.1f,\"udr\":%.1f,\"uh\":%d,\"ub\":%.1f,"
    "\"uk\":%.1f,\"ukr\":%.1f,\"ur\":%.1f,\"urr\":%.1f,"
    "\"wside\":%d,\"wsp\":%.1f,\"werr\":%.2f,\"wpid\":%.1f,\"wcrn\":%u,\"wline\":%d,\"usm\":%u,\"wfase\":%u,"
    "\"rssi\":%d,\"rev\":%lu,\"session\":\"%s\",\"wallRun\":%lu,\"wallDone\":%s,"
    "\"wallCommand\":\"%s\",\"wallDir\":\"%c\",\"wallRev\":%lu,"
    "\"missionStep\":%d,\"msg\":\"%s\"}",
    (robotAktif || modeManual) ? "true" : "false",
    modeManual ? "true" : "false",
    statusLabelUI, subStatusGaris, (int)zonaGaris, posGarisCm,
    (unsigned)tahapMisi, (unsigned)tahapMulaiDefault, kunciTahapUji ? "true" : "false",
    hitCount, obstaclePassCount,
    lastPwmL, lastPwmR,
    (int)(gelapVal[0] * 100.0f), (int)(gelapVal[1] * 100.0f), (int)(gelapVal[2] * 100.0f),
    (int)(mentah[0] * 100.0f), (int)(mentah[1] * 100.0f), (int)(mentah[2] * 100.0f),
    rawADC[0], rawADC[1], rawADC[2], hitam,
    distDepan, rawDistDepan, hitDepan, ambangWallAuto(),
    distKiri, rawDistKiri, distKanan, rawDistKanan,
    (int)wallSideAktif, setpointWallAktif, errorWall, pidWallOut, (unsigned)avoidCorners, avoidLineLeft ? 1 : 0, (unsigned)modeSensorUS, (unsigned)faseWallTarget,
    rssi, (unsigned long)configRev, sesiWall, (unsigned long)idUjiWall, ujiWallSelesai() ? "true" : "false",
    perintahUjiWall, arahKeluarUjiWall, (unsigned long)revisiUjiWall,
    langkahRancanganMisi(), lastLogMsg
  );
  webServer.send(200, "application/json", json);
}

// Payload /config hanya dipanggil saat halaman dibuka atau saat rev berubah
static void handleConfig() {
  float pwA = 0, kpA = 0, kdA = 0;
  float pwB = 0, kpB = 0, kdB = 0;
  float pwC = 0, kpC = 0, kdC = 0;
  const StatusProfil profilA = statusProfil('A', pwA, kpA, kdA);
  const StatusProfil profilB = statusProfil('B', pwB, kpB, kdB);
  const StatusProfil profilC = statusProfil('C', pwC, kpC, kdC);

  char json[1280];
  snprintf(json, sizeof(json),
    "{\"rev\":%lu,\"robot\":\"%s\",\"session\":\"%s\",\"wallUndo\":%s,"
    "\"pw\":%.2f,\"bal\":%.4f,\"kp\":%.2f,\"kd\":%.2f,\"kt\":%.2f,"
    "\"minL\":%.4f,\"minR\":%.4f,\"wcl\":%u,\"wcr\":%u,\"ub\":%.1f,"
    "\"lr\":%d,\"mt\":%d,\"lu\":%.2f,\"dl\":%.2f,\"rm\":%d,\"mkf\":%.4f,"
    "\"bdp\":%.1f,\"spw\":%.1f,\"wspd\":%d,\"wswg\":%d,\"kpw\":%.2f,\"kdw\":%.2f,"
    "\"wclr\":%d,\"wfd\":%.2f,\"tbw\":%d,"
    "\"tout\":%d,\"tpas\":%d,\"ws1\":%.2f,\"ws2\":%.2f,\"ws3\":%.2f,"
    "\"tpush\":%d,\"tmund\":%d,\"taman\":%d,\"pdir\":%d,\"mfin\":%u,"
    "\"stdef\":%u,\"stlck\":%d,\"mdk\":%.2f,\"mdl\":%.2f,\"bcab\":%d,\"sfin\":%d,"
    "\"cw\":[%d,%d,%d],\"cb\":[%d,%d,%d],"
    "\"prof\":[%d,%d,%d],"
    "\"pinfo\":[\"pw:%.2f kp:%.2f kd:%.2f\",\"pw:%.2f kp:%.2f kd:%.2f\",\"pw:%.2f kp:%.2f kd:%.2f\"]}",
    (unsigned long)configRev, robotId, sesiWall, parameterUrungWall && revisiUrungWall == configRev ? "true" : "false",
    POWER_GARIS, BALANS, Kp, Kd, KT,
    minPwmKiri(), minPwmKanan(), (unsigned)tuning.wallKiri, (unsigned)tuning.wallKanan, ambangWallAuto(),
    LURUS_RATA ? 1 : 0, MODE_TENGAH ? 1 : 0,
    LUAR_TIKUN, DALAM_TIKUN, REM_MS, MIN_KANAN_FAKTOR,
    batasDepanWall, setpointWall, wallSpeed, wallSwingSpeed, KpWall, KdWall,
    wallClearanceMs, faktorDalamWall, durasiBelokWall,
    avoidOutMs, avoidPassMs, wallSudut1, wallSudut2, wallSudut3,
    pushKotakMs, mundurGanjilMs, mundurAmanMs, ARAH_BALIK, (unsigned)modeFinish,
    (unsigned)tahapMulaiDefault, kunciTahapUji ? 1 : 0, MS_DER_KANAN, MS_DER_KIRI,
    belokCabangGanjil ? 1 : 0, stopDiFinish ? 1 : 0,
    calW[0], calW[1], calW[2], calB[0], calB[1], calB[2],
    (int)profilA, (int)profilB, (int)profilC,
    pwA, kpA, kdA, pwB, kpB, kdB, pwC, kpC, kdC
  );
  webServer.send(200, "application/json", json);
}

static void handleSet() {
  if (rancanganMisiAktif()) {
    setLastMsg("Hentikan misi sebelum mengubah setelan.");
    sendCmdAckJson(false);
    return;
  }
  String k = webServer.arg("k");
  float  v = webServer.arg("v").toFloat();

  if      (k == "pw")    POWER_GARIS       = constrain(v, 0.18f, 0.65f);
  else if (k == "bal")   { BALANS          = constrain(v, -0.30f, 0.30f); hitungTrim(); }
  else if (k == "mkf")   MIN_KANAN_FAKTOR  = constrain(v, 0.50f, 1.50f);
  else if (k == "kp")    Kp                = constrain(v, 0.10f, 3.00f);
  else if (k == "kd")    Kd                = constrain(v, 0.00f, 3.00f);
  else if (k == "kt")    KT                = constrain(v, 0.00f, 1.00f);
  else if (k == "lr")    LURUS_RATA        = (v > 0.5f);
  else if (k == "mt")    MODE_TENGAH       = (v > 0.5f);
  else if (k == "lu")    LUAR_TIKUN        = constrain(v, 0.40f, 1.50f);
  else if (k == "dl")    DALAM_TIKUN       = constrain(v, 0.00f, 1.20f);
  else if (k == "rm")    REM_MS            = constrain((int)v, 0, 300);
  else if (k == "bdp")   batasDepanWall    = constrain(v, 8.0f, 35.0f);
  else if (k == "tout")  avoidOutMs        = constrain((int)v, 250, 1500);
  else if (k == "tpas")  avoidPassMs       = constrain((int)v, 400, 2200);
  else if (k == "ws1")   wallSudut1        = constrain(v, 30.0f, 135.0f);
  else if (k == "ws2")   wallSudut2        = constrain(v, 30.0f, 135.0f);
  else if (k == "ws3")   wallSudut3        = constrain(v, 30.0f, 135.0f);
  else if (k == "spw")   { setpointWall    = constrain(v, 7.0f, 22.0f); setpointWallAktif = setpointWall; }
  else if (k == "wspd")  wallSpeed         = constrain((int)v, PWM_MIN_GERAK + 4, 175);
  else if (k == "wswg")  wallSwingSpeed    = constrain((int)v, 52, 150);
  else if (k == "kpw")   KpWall            = constrain(v, 0.10f, 4.00f);
  else if (k == "kdw")   KdWall            = constrain(v, 0.00f, 2.50f);
  else if (k == "wclr")  wallClearanceMs   = constrain((int)v, 40, 900);
  else if (k == "wfd")   faktorDalamWall   = constrain(v, 0.45f, 0.85f);
  else if (k == "tbw")   durasiBelokWall   = constrain((int)v, 250, 1800);
  else if (k == "tpush") pushKotakMs       = constrain((int)v, 0, 800);
  else if (k == "tmund") mundurGanjilMs    = constrain((int)v, 200, 2500);
  else if (k == "taman") mundurAmanMs      = constrain((int)v, 0, 600);
  else if (k == "pdir")  ARAH_BALIK        = (v < 0.0f) ? -1 : 1;
  else if (k == "mfin")  modeFinish        = (uint8_t)constrain((int)v, 0, 2);
  else if (k == "stdef") {
    tahapMulaiDefault = (uint8_t)constrain((int)v, 1, 4);
    if (!robotAktif) resetMisiPenuh();
  }
  else if (k == "stlck") kunciTahapUji     = (v > 0.5f);
  else if (k == "mdk")   MS_DER_KANAN      = constrain(v, 2.00f, 10.00f);
  else if (k == "mdl")   MS_DER_KIRI       = constrain(v, 2.00f, 10.00f);
  else if (k == "bcab")  belokCabangGanjil = (v > 0.5f);
  else if (k == "sfin")  stopDiFinish      = (v > 0.5f);

  bumpConfigRev();
  setLastMsg("Diubah: %s = %.2f", k.c_str(), v);
  sendCmdAckJson();
}

struct ParameterWall {
  const char* kunci;
  int minimum, maksimum, langkah;
  int* umum;
  uint16_t* faktor;

  int nilai() const { return umum ? *umum : *faktor; }
  void atur(int nilaiBaru) const {
    if (umum) *umum = nilaiBaru;
    else *faktor = nilaiBaru;
  }
};

static const ParameterWall majuBuka{"tout", 250, 1500, 10, &avoidOutMs, nullptr};
static const ParameterWall majuLewat{"tpas", 400, 2200, 25, &avoidPassMs, nullptr};
static const ParameterWall cepatWall{"wspd", PWM_MIN_GERAK + 4, 160, 2, &wallSpeed, nullptr};
static const ParameterWall faktorKiri{"wcl", 100, 800, 1, nullptr, &tuning.wallKiri};
static const ParameterWall faktorKanan{"wcr", 100, 800, 1, nullptr, &tuning.wallKanan};

static const ParameterWall* parameterUntukUji(UjiTuning uji, int arahKeluar) {
  switch (uji) {
    case UjiTuning::WallBuka: return &majuBuka;
    case UjiTuning::WallLewat: return &majuLewat;
    case UjiTuning::WallKecepatan: return &cepatWall;
    case UjiTuning::WallKeluar: return arahKeluar < 0 ? &faktorKiri : &faktorKanan;
    case UjiTuning::WallSejajar:
    case UjiTuning::WallKembali: return arahKeluar < 0 ? &faktorKanan : &faktorKiri;
    default: return nullptr;
  }
}

static void handleWallCorrection() {
  const String aksi = webServer.arg("action");
  const bool urung = aksi == "undo";
  const char* pesan = nullptr;
  if (robotAktif || modeManual || rancanganMisiAktif()) {
    pesan = "Robot harus STOP untuk menerapkan atau mengurungkan koreksi.";
  } else if (webServer.arg("session") != sesiWall || webServer.arg("rev") != String(configRev)) {
    pesan = "Setelan atau sesi robot berubah. Ulangi Run.";
  } else if (urung) {
    if (!parameterUrungWall || revisiUrungWall != configRev) {
      pesan = "Koreksi sudah berubah atau tidak tersedia untuk diurungkan.";
    } else {
      parameterUrungWall->atur(nilaiUrungWall);
      parameterUrungWall = nullptr;
    }
  } else if (aksi != "apply" || !ujiWallSelesai() ||
             revisiUjiWall != configRev || webServer.arg("run") != String(idUjiWall) ||
             webServer.arg("k") != parameterUjiWall->kunci) {
    pesan = "Hasil uji sudah berubah atau belum selesai. Ulangi Run.";
  } else {
    const ParameterWall& parameter = *parameterUjiWall;
    const String teks = webServer.arg("v");
    const long baru = teks.toInt();
    const int lama = parameter.nilai();
    if (teks != String(baru) || baru < parameter.minimum || baru > parameter.maksimum || baru == lama ||
        (baru - parameter.minimum) % parameter.langkah || baru * 10 < lama * 9 || baru * 10 > lama * 11) {
      pesan = "Nilai koreksi melampaui batas parameter atau 10%.";
    } else {
      parameter.atur((int)baru);
      nilaiUrungWall = lama;
      parameterUrungWall = &parameter;
    }
  }
  if (pesan) {
    setLastMsg("%s", pesan);
    sendCmdAckJson(false);
    return;
  }
  bumpConfigRev();
  revisiUrungWall = configRev;
  setLastMsg(urung ? "Koreksi diurungkan. Ulangi Run untuk mengukur lagi."
                   : "Koreksi diterapkan di RAM. Ulangi Run untuk mengukur lagi.");
  sendCmdAckJson();
}

static void handleUjiTuning(const String& command, unsigned long now) {
  static const struct {
    const char* command;
    UjiTuning uji;
  } daftar[] = {
    {"uji_mundur", UjiTuning::TigaSensorMundur}, {"uji_putar", UjiTuning::TigaSensorPutar},
    {"uji_cari", UjiTuning::CariJalur}, {"uji_finish", UjiTuning::SensorFinish},
    {"uji_bdp", UjiTuning::WallJarak}, {"uji_wspd", UjiTuning::WallKecepatan},
    {"uji_wsudut", UjiTuning::WallSudut}, {"uji_wswing", UjiTuning::WallSwing90},
    {"uji_ang90", UjiTuning::WallPutar90},
    // [ARCHIVE STATIC WALL]
    {"uji_tout", UjiTuning::WallBuka}, {"uji_tpas", UjiTuning::WallLewat},
    {"uji_ws1", UjiTuning::WallKeluar}, {"uji_ws2", UjiTuning::WallSejajar},
    {"uji_ws3", UjiTuning::WallKembali}
  };
  for (const auto& item : daftar) {
    if (command != item.command) continue;
    const int arah = webServer.arg("dir") == "r" ? 1 : -1;
    const bool ok = mulaiUjiTuning(item.uji, arah, now);
    if (ok) {
      parameterUjiWall = parameterUntukUji(item.uji, arah);
      if (parameterUjiWall) {
        ++idUjiWall;
        perintahUjiWall = item.command;
        arahKeluarUjiWall = arah > 0 ? 'r' : 'l';
      }
      revisiUjiWall = configRev;
    }
    if (!ok) setLastMsg(robotAktif || modeManual ? "Hentikan robot sebelum memulai uji."
                                               : "Kalibrasi 3 sensor sebelum memulai uji.");
    sendCmdAckJson(ok);
    return;
  }
  webServer.send(400, "text/plain", "Uji tidak dikenal");
}

static void handleCmd() {
  String c = webServer.arg("c");
  unsigned long now = millis();

  if (c.startsWith("uji_")) {
    handleUjiTuning(c, now);
    return;
  }
  if (c == "stop" || (c == "toggle" && (robotAktif || modeManual))) {
    hentikanRobot(now);
    setLastMsg("Robot berhenti.");
  } else if (c == "start_mission") {
    const bool ok = permintaanEditor() && !robotAktif && !modeManual && mulaiRancanganMisi(now);
    if (!ok) setLastMsg("Misi tersimpan membutuhkan kalibrasi dan kondisi STOP.");
    sendCmdAckJson(ok);
    return;
  } else if (c == "start" || c == "toggle") {
    if (!robotAktif && !modeManual) {
      siapkanStartMisi(now);
      setLastMsg("Robot berjalan (Tahap #%u%s).", (unsigned)tahapMisi,
                 kunciTahapUji ? " · Terkunci Uji" : " · Auto 1→2→3");
    }
  } else if (c == "cal") {
    mulaiKalibrasi6Detik(now);
  } else if (c == "teslurus") {
    hentikanRobot(now);
    robotAktif = true;
    pindahState(ST_TES_LURUS, now);
    setLastMsg("Tes jalan lurus 2 detik...");
  } else if (c == "tes180" || c == "tes_t1") {
    hentikanRobot(now);
    tahapMisi = 1;
    cabangGanjilKetemu = false;
    robotAktif = true;
    pindahState(ST_PUSH_KOTAK, now);
    setLastMsg("Uji Tahap #1: Dorong (%dms) -> Mundur (%dms) -> Belok Kiri.", pushKotakMs, mundurGanjilMs);
  } else if (c == "tes_t2") {
    hentikanRobot(now);
    tahapMisi = 2;
    robotAktif = true;
    pindahState(ST_PUSH_KOTAK, now);
    setLastMsg("Uji Tahap #2: Dorong (%dms) -> Mundur Aman (%dms) -> Putar 180° (%s).",
               pushKotakMs, mundurAmanMs, (ARAH_BALIK > 0) ? "Kanan" : "Kiri");
  } else if (c == "tes_av_l") {
    if (!calOK) {
      setLastMsg("Kalibrasi 3 sensor garis dulu sebelum masuk Mode Wall!");
      sendCmdAckJson(false);
      return;
    }
    hentikanRobot(now);
    robotAktif = true;
    mulaiHindarWallUltrasonik(-1, false, now);
    setLastMsg("Tes Hindar KIRI (Susur US Kanan — Start)...");
  } else if (c == "tes_av_r") {
    if (!calOK) {
      setLastMsg("Kalibrasi 3 sensor garis dulu sebelum masuk Mode Wall!");
      sendCmdAckJson(false);
      return;
    }
    hentikanRobot(now);
    robotAktif = true;
    mulaiHindarWallUltrasonik(+1, false, now);
    setLastMsg("Tes Hindar KANAN (Susur US Kiri — Balik)...");
  } else if (c == "run_wall_l") {
    if (!calOK) {
      setLastMsg("Kalibrasi 3 sensor garis dulu sebelum masuk Mode Wall!");
      sendCmdAckJson(false);
      return;
    }
    // Mode Susur Wall KIRI (US Kiri): berakhir otomatis saat menyentuh garis hitam
    hentikanRobot(now);
    robotAktif = true;
    mulaiHindarWallUltrasonik(+1, true, now);
  } else if (c == "run_wall_r") {
    if (!calOK) {
      setLastMsg("Kalibrasi 3 sensor garis dulu sebelum masuk Mode Wall!");
      sendCmdAckJson(false);
      return;
    }
    // Mode Susur Wall KANAN (US Kanan): berakhir otomatis saat menyentuh garis hitam
    hentikanRobot(now);
    robotAktif = true;
    mulaiHindarWallUltrasonik(-1, true, now);
  } else if (c == "rmisi") {
    tahapMulaiDefault = 1;
    kunciTahapUji     = false;
    resetMisiPenuh();
    bumpConfigRev();
    setLastMsg("Misi direset penuh & STOP (Tahap #1, Kotak=0, Wall=0).");
  } else if (c == "save") {
    sendCmdAckJson(simpanSemuaKeFlash());
    return;
  } else if (c == "reset") {
    if (robotAktif || modeManual) {
      setLastMsg("Hentikan robot sebelum reset setelan.");
      sendCmdAckJson(false);
      return;
    }
    sendCmdAckJson(resetKeDefaultV41());
    return;
  }
  sendCmdAckJson();
}

static void handleProfile() {
  if (robotAktif || modeManual) {
    setLastMsg("Hentikan robot sebelum mengubah profil.");
    sendCmdAckJson(false);
    return;
  }
  const String action = webServer.arg("a");
  const String slotArg = webServer.arg("s");
  const char slot = slotArg.length() == 1 ? slotArg.charAt(0) : '\0';
  if (action == "save") sendCmdAckJson(simpanProfil(slot));
  else if (action == "load") sendCmdAckJson(muatProfil(slot));
  else if (action == "clear") sendCmdAckJson(hapusProfil(slot));
  else {
    setLastMsg("Perintah profil tidak valid.");
    sendCmdAckJson(false);
  }
}

static void handleManual() {
  const String a = webServer.arg("a");
  const unsigned long now = millis();
  if (a == "release") {
    akhiriManual(now);
  } else if (a == "stop") {
    hentikanRobot(now);
    setLastMsg("Robot berhenti.");
  } else if (robotAktif && (stateMisi == ST_KALIBRASI || stateMisi == ST_UJI_TUNING ||
                            stateMisi == ST_TES_LURUS)) {
    webServer.send(409, "text/plain", "Hentikan uji sebelum kendali manual");
    return;
  } else {
    const int spd = (int)(SPEED_MAJU * POWER_GARIS);
    const int ptr = (int)(SPEED_MAJU * POWER_MANUVER);
    const int maju = tuning.manualMaju ? tuning.manualMaju : spd;
    const int mundur = tuning.manualMundur ? tuning.manualMundur : spd;
    const int putar = tuning.manualPutar ? tuning.manualPutar : ptr;
    if      (a == "fwd")   mulaiManual( maju,  maju, now);
    else if (a == "rev")   mulaiManual(-mundur, -mundur, now);
    else if (a == "left")  mulaiManual(-putar,  putar, now);
    else if (a == "right") mulaiManual( putar, -putar, now);
    else {
      webServer.send(400, "text/plain", "Arah tidak dikenal");
      return;
    }
  }
  webServer.send(200, "text/plain", "OK");
}

void setupWiFiPortal() {
  // Smart-Lock: matikan modem sleep & maksimalkan TX power (19.5 dBm)
  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);
  WiFi.setHostname(WIFI_HOSTNAME);

  // Coba konek ke Hotspot HP selama 3 detik
  WiFi.mode(WIFI_STA);
  WiFi.begin(wifiSsid, wifiPass);
  Serial.printf("[WIFI] Mencari hotspot '%s'", wifiSsid);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < WIFI_TIMEOUT_MS) {
    delay(250);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    isApMode = false;
    WiFi.setSleep(false);
    MDNS.begin(WIFI_HOSTNAME);
    Serial.printf("[WIFI-STA] Terhubung! Buka http://%s atau http://%s.local\n",
                  WiFi.localIP().toString().c_str(), WIFI_HOSTNAME);
  } else {
    // Jika hotspot tidak ada, kunci ke AP murni Channel 6 (bebas background scan!)
    isApMode = true;
    WiFi.disconnect(true);
    delay(50);
    WiFi.mode(WIFI_AP);
    WiFi.setSleep(false);
    WiFi.setTxPower(WIFI_POWER_19_5dBm);
    WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS, WIFI_AP_CHANNEL);
    Serial.printf("[WIFI-AP] Smart-Lock AP '%s' (pw: %s, Ch %d) -> http://%s\n",
                  WIFI_AP_SSID, WIFI_AP_PASS, WIFI_AP_CHANNEL, WiFi.softAPIP().toString().c_str());
  }

  static const char* headerEditor[] = {"X-Robot-Editor"};
  uint64_t mac = ESP.getEfuseMac();
  uint32_t id = 2166136261U;
  for (int i = 0; i < 6; ++i, mac >>= 8) id = (id ^ (mac & 0xff)) * 16777619U;
  snprintf(robotId, sizeof(robotId), "%08lx", (unsigned long)id);
  snprintf(sesiWall, sizeof(sesiWall), "%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random());
  webServer.collectHeaders(headerEditor, 1);
  webServer.on("/",        HTTP_GET,  handleRoot);
  webServer.on("/status",  HTTP_GET,  handleStatus);
  webServer.on("/run-history", HTTP_GET, kirimRekamanRun);
  webServer.on("/config",  HTTP_GET,  handleConfig);
  webServer.on("/set",     HTTP_POST, handleSet);
  webServer.on("/wall-correction", HTTP_POST, handleWallCorrection);
  webServer.on("/cmd",     HTTP_POST, handleCmd);
  webServer.on("/profile", HTTP_POST, handleProfile);
  webServer.on("/advanced", HTTP_GET, [] {
    webServer.send(200, "application/json", jsonTuningLanjutan());
  });
  webServer.on("/advanced", HTTP_POST, [] {
    const bool ok = permintaanEditor() && !robotAktif && !modeManual &&
        ubahTuningLanjutan(webServer.arg("k"), webServer.arg("v"));
    if (ok) bumpConfigRev();
    setLastMsg(ok ? "Tuning diterapkan." : "Nilai tidak valid atau robot belum STOP.");
    sendCmdAckJson(ok);
  });
  webServer.on("/mission", HTTP_GET, [] {
    webServer.send(200, "text/plain", bacaRancanganMisi());
  });
  webServer.on("/mission", HTTP_POST, [] {
    if (!permintaanEditor() || !webServer.hasArg("plain")) {
      webServer.send(400, "text/plain", "Draf misi diperlukan.");
      return;
    }
    const bool ok = simpanRancanganMisi(webServer.arg("plain"));
    setLastMsg(ok ? "Misi diterapkan dan disimpan." : "Draf tidak valid, robot masih berjalan, atau flash gagal.");
    sendCmdAckJson(ok);
  });
  webServer.on("/manual",  HTTP_POST, handleManual);
  webServer.enableDelay(false); // TCP_NODELAY agar tombol merespons instan
  webServer.begin();
  wifiOk = true;
}

void handleWiFiPortal() {
  rekamRun();
  if (wifiOk) {
    webServer.handleClient();
  }
}
