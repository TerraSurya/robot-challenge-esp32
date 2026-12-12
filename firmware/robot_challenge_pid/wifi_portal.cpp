#include "wifi_portal.h"
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include "config.h"
#include "robot_state.h"
#include "motor_driver.h"
#include "line_follower.h"
#include "mission_fsm.h"
#include "storage_nvs.h"
#include "serial_cli.h"
#include "web_ui.h"
#include "tuning_test.h"

static WebServer webServer(80);
static bool isApMode = false;

static void sendCmdAckJson(bool ok = true) {
  char json[220];
  snprintf(json, sizeof(json),
    "{\"ok\":%s,\"run\":%s,\"man\":%s,\"rev\":%lu,\"msg\":\"%s\"}",
    ok ? "true" : "false",
    (robotAktif || modeManual) ? "true" : "false",
    modeManual ? "true" : "false",
    (unsigned long)configRev,
    lastLogMsg
  );
  webServer.send(200, "application/json", json);
}

static void handleRoot() {
  webServer.send_P(200, "text/html", PAGE_HTML);
}

// Payload /status dibuat super ringan (~150 byte) agar lancar saat jarak jauh
static void handleStatus() {
  int rssi = isApMode ? 0 : WiFi.RSSI();
  unsigned int hitam = 0;
  for (int i = 0; i < 3; i++) {
    if (gelapVal[i] > GELAP_PENUH) hitam |= 1U << i;
  }
  char json[420];
  snprintf(json, sizeof(json),
    "{\"run\":%s,\"man\":%s,\"st\":\"%s\",\"hit\":%d,\"obs\":%d,"
    "\"pl\":%d,\"pr\":%d,\"g\":[%d,%d,%d],\"black\":%u,\"ud\":%.1f,\"uk\":%.1f,"
    "\"rssi\":%d,\"rev\":%lu,\"msg\":\"%s\"}",
    (robotAktif || modeManual) ? "true" : "false",
    modeManual ? "true" : "false",
    statusLabelUI, hitCount, obstaclePassCount,
    lastPwmL, lastPwmR,
    (int)(gelapVal[0] * 100.0f), (int)(gelapVal[1] * 100.0f), (int)(gelapVal[2] * 100.0f),
    hitam, distDepan, distKiri,
    rssi, (unsigned long)configRev, lastLogMsg
  );
  webServer.send(200, "application/json", json);
}

// Payload /config hanya dipanggil saat halaman dibuka atau saat rev berubah
static void handleConfig() {
  char json[580];
  snprintf(json, sizeof(json),
    "{\"rev\":%lu,\"pw\":%.2f,\"bal\":%.2f,\"kp\":%.2f,\"kd\":%.2f,\"kt\":%.2f,"
    "\"lr\":%d,\"mt\":%d,\"lu\":%.2f,\"dl\":%.2f,\"rm\":%d,\"mkf\":%.2f,"
    "\"bdp\":%.1f,\"tout\":%d,\"tpas\":%d,\"spw\":%.1f,\"wspd\":%d,\"kpw\":%.2f,\"kdw\":%.2f,"
    "\"tpush\":%d,\"tmund\":%d,\"mdk\":%.2f,\"mdl\":%.2f,\"bcab\":%d,\"sfin\":%d,"
    "\"angout\":%d,\"angpar\":%d,\"angret\":%d,"
    "\"prof\":[%d,%d,%d]}",
    (unsigned long)configRev,
    POWER_GARIS, BALANS, Kp, Kd, KT,
    LURUS_RATA ? 1 : 0, MODE_TENGAH ? 1 : 0,
    LUAR_TIKUN, DALAM_TIKUN, REM_MS, MIN_KANAN_FAKTOR,
    batasDepanWall, avoidOutMs, avoidPassMs, setpointWall, wallSpeed, KpWall, KdWall,
    pushKotakMs, mundurGanjilMs, MS_DER_KANAN, MS_DER_KIRI,
    belokCabangGanjil ? 1 : 0, stopDiFinish ? 1 : 0,
    sudutKeluarWall, sudutSejajarWall, sudutKembaliWall,
    (int)statusProfil('A'), (int)statusProfil('B'), (int)statusProfil('C')
  );
  webServer.send(200, "application/json", json);
}

static void handleSet() {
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
  else if (k == "spw")   setpointWall      = constrain(v, 7.0f, 22.0f);
  else if (k == "wspd")  wallSpeed         = constrain((int)v, PWM_MIN_GERAK + 4, 160);
  else if (k == "kpw")   KpWall            = constrain(v, 0.10f, 4.00f);
  else if (k == "kdw")   KdWall            = constrain(v, 0.00f, 2.50f);
  else if (k == "angout") sudutKeluarWall = constrain((int)v, 15, 120);
  else if (k == "angpar") sudutSejajarWall = constrain((int)v, 15, 120);
  else if (k == "angret") sudutKembaliWall = constrain((int)v, 15, 120);
  else if (k == "tpush") pushKotakMs       = constrain((int)v, 0, 800);
  else if (k == "tmund") mundurGanjilMs    = constrain((int)v, 200, 2000);
  else if (k == "mdk")   MS_DER_KANAN      = constrain(v, 2.00f, 10.00f);
  else if (k == "mdl")   MS_DER_KIRI       = constrain(v, 2.00f, 10.00f);
  else if (k == "bcab")  belokCabangGanjil = (v > 0.5f);
  else if (k == "sfin")  stopDiFinish      = (v > 0.5f);

  bumpConfigRev();
  setLastMsg("Diubah: %s = %.2f", k.c_str(), v);
  sendCmdAckJson();
}

static void handleUjiTuning(const String& command, unsigned long now) {
  static const struct {
    const char* command;
    UjiTuning uji;
  } daftar[] = {
    {"uji_mundur", UjiTuning::TigaSensorMundur}, {"uji_putar", UjiTuning::TigaSensorPutar},
    {"uji_bdp", UjiTuning::WallJarak}, {"uji_tout", UjiTuning::WallBuka},
    {"uji_tpas", UjiTuning::WallLewat}, {"uji_wspd", UjiTuning::WallKecepatan},
    {"uji_angout", UjiTuning::WallKeluar}, {"uji_angpar", UjiTuning::WallSejajar},
    {"uji_angret", UjiTuning::WallKembali}, {"uji_ang90", UjiTuning::WallPutar90}
  };
  for (const auto& item : daftar) {
    if (command != item.command) continue;
    const bool ok = mulaiUjiTuning(item.uji, webServer.arg("dir") == "r" ? 1 : -1, now);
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
  } else if (c == "start" || c == "toggle") {
    if (!robotAktif && !modeManual) {
      if (stateMisi == ST_FINISH_STOP) resetMisiPenuh();
      robotAktif = true;
      resetPD();
      setLastMsg("Robot berjalan (AUTO).");
    }
  } else if (c == "cal") {
    mulaiKalibrasi6Detik(now);
  } else if (c == "teslurus") {
    hentikanRobot(now);
    robotAktif = true;
    pindahState(ST_TES_LURUS, now);
    setLastMsg("Tes jalan lurus 2 detik...");
  } else if (c == "tes180") {
    hentikanRobot(now);
    robotAktif = true;
    pindahState(ST_GENAP_PUTAR_180, now);
    setLastMsg("Tes putar balik 180 derajat...");
  } else if (c == "tes_av_l") {
    hentikanRobot(now);
    arahHindar = -1;
    avoidLineLeft = false;
    avoidCorners = 0;
    tAvoidTotalMulai = now;
    robotAktif = true;
    pindahState(ST_AVOID_TURN_OUT, now);
    setLastMsg("Tes Hindar KIRI (Luar Arena Start)...");
  } else if (c == "tes_av_r") {
    hentikanRobot(now);
    arahHindar = +1;
    avoidLineLeft = false;
    avoidCorners = 0;
    tAvoidTotalMulai = now;
    robotAktif = true;
    pindahState(ST_AVOID_TURN_OUT, now);
    setLastMsg("Tes Hindar KANAN (Luar Arena Balik)...");
  } else if (c == "rmisi") {
    const bool lanjut = robotAktif && stateMisi != ST_UJI_TUNING;
    hentikanRobot(now);
    resetMisiPenuh();
    robotAktif = lanjut;
    setLastMsg("Misi diulang dari 0 (Kotak=0, Wall=0).");
  } else if (c == "save") {
    simpanSemuaKeFlash();
  } else if (c == "reset") {
    resetKeDefaultV41();
  }
  sendCmdAckJson();
}

static void handleProfile() {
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
    if      (a == "fwd")   mulaiManual( spd,  spd, now);
    else if (a == "rev")   mulaiManual(-spd, -spd, now);
    else if (a == "left")  mulaiManual(-ptr,  ptr, now);
    else if (a == "right") mulaiManual( ptr, -ptr, now);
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

  webServer.on("/",        HTTP_GET,  handleRoot);
  webServer.on("/status",  HTTP_GET,  handleStatus);
  webServer.on("/config",  HTTP_GET,  handleConfig);
  webServer.on("/set",     HTTP_POST, handleSet);
  webServer.on("/cmd",     HTTP_POST, handleCmd);
  webServer.on("/profile", HTTP_POST, handleProfile);
  webServer.on("/manual",  HTTP_POST, handleManual);
  webServer.enableDelay(false); // TCP_NODELAY agar tombol merespons instan
  webServer.begin();
  wifiOk = true;
}

void handleWiFiPortal() {
  if (wifiOk) {
    webServer.handleClient();
  }
}
