// ============================================================================
//     ROBOT CHALLENGE HYBRID (v45 US-3SENSOR): 3x TCRT5000 + 3x HC-SR04 (ESP32)
//     Struktur Modular Multi-File | Mesin Stabil 7-Zona | Wall PID 3-Sensor
// ============================================================================
// Buka file ini di Arduino IDE. Seluruh modul (.h / .cpp) akan otomatis
// tampil sebagai tab terpisah yang rapi dan mudah dirawat.
// ============================================================================

#include <Arduino.h>
#include "config.h"
#include "robot_state.h"
#include "motor_driver.h"
#include "sensors.h"
#include "line_follower.h"
#include "mission_fsm.h"
#include "mission_editor.h"
#include "storage_nvs.h"
#include "serial_cli.h"
#include "wifi_portal.h"

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(50);

  initMotorDriver();
  initSensors();
  initStorageNVS();
  muatRancanganMisi();

  Serial.println(F("\n========================================================"));
  Serial.println(F(" Robot Challenge Hybrid (Modular v42 Stable) Siap!"));
  Serial.println(F("========================================================"));

  setupWiFiPortal();
  tampilSetelan();
  resetMisiPenuh();
}

void loop() {
  cekSerial();
  handleWiFiPortal();

  unsigned long now = millis();

  if (jalankanManual(now)) {
    // Perintah manual memegang kendali motor selama tombol ditahan.
  } else if (robotAktif && rancanganMisiAktif()) {
    jalankanRancanganMisi(now);
  } else if (robotAktif) {
    jalankanMisi(now);
  } else {
    // Tetap perbarui pembacaan 3 sensor garis & 3 sensor ultrasonik (round-robin) saat STOP
    static unsigned long tIdleRead = 0;
    if (now - tIdleRead >= 40) {
      tIdleRead = now;
      updateZonaPreviewIdle(now);
      updateSensorIdleRoundRobin();
    }
    stopR();
  }

  if (debugOn && (now - tDbg >= 150)) {
    tDbg = now;
    Serial.printf("[%s] Hit:%d Obs:%d | G:[%.2f,%.2f,%.2f] | Err:%.2f Out:%.2f | PWM:%d/%d\n",
                  subStatusGaris, hitCount, obstaclePassCount,
                  gelapVal[0], gelapVal[1], gelapVal[2],
                  errF, keluaran, lastPwmL, lastPwmR);
  }
}
