#include "serial_cli.h"
#include "config.h"
#include "robot_state.h"
#include "motor_driver.h"
#include "sensors.h"
#include "line_follower.h"
#include "mission_fsm.h"
#include "storage_nvs.h"

void mulaiKalibrasi6Detik(unsigned long now) {
  hentikanRobot(now);
  for (int i = 0; i < 3; i++) {
    calMinTmp[i] = 4095;
    calMaxTmp[i] = 0;
  }
  robotAktif = true;
  pindahState(ST_KALIBRASI, now);
  setLastMsg("KALIBRASI 6 DETIK: Geser sensor melewati garis hitam & lantai putih!");
}

void tampilSetelan() {
  Serial.println(F("\n================ SETELAN ROBOT CHALLENGE v45 (US 3-SENSOR) ================"));
  Serial.printf("Status       : %s | Mode: %s | Tahap:#%u%s | Hit:#%d | Wall:#%d\n",
                robotAktif ? "RUN" : "STOP", statusLabelUI, (unsigned)tahapMisi,
                kunciTahapUji ? " (LOCK)" : "", hitCount, obstaclePassCount);
  Serial.printf("Kalibrasi AO : Putih=[%d, %d, %d] | Hitam=[%d, %d, %d]\n",
                calW[0], calW[1], calW[2], calB[0], calB[1], calB[2]);
  Serial.printf("Motor & Bal  : POWER=%.2f | BALANS=%+.2f (Trim L=%.2f R=%.2f) | MinR=%.2f\n",
                POWER_GARIS, BALANS, TRIM_KIRI, TRIM_KANAN, MIN_KANAN_FAKTOR);
  Serial.printf("PD Stabil    : Kp=%.2f | Kd=%.2f | KT=%.2f | Tengah=%s | Rata=%s\n",
                Kp, Kd, KT, MODE_TENGAH ? "ON" : "OFF", LURUS_RATA ? "ON" : "OFF");
  Serial.printf("Tikung & Rem : Luar=%.2f | Dalam=%.2f | Rem=%d ms\n",
                LUAR_TIKUN, DALAM_TIKUN, REM_MS);
  Serial.printf("Wall US 3x   : BatasDepan=%.1fcm | TargetAUTO=%.1fcm | Jalan(Tab1)=%d | SwingPelan=%d | KpW=%.2f KdW=%.2f\n",
                batasDepanWall, setpointWallAktif, kecepatanJalanWall(), wallSwingSpeed, KpWall, KdWall);
  Serial.printf("Sudut Wall   : Clearance=%dms | Swing90=%dms | FailSafe<%.0fcm\n",
                wallClearanceMs, durasiBelokWall, WALL_FAILSAFE_BLOCK_CM);
  Serial.printf("Skala Putar  : Kiri=%.2f | Kanan=%.2f ms/°\n", MS_DER_KIRI, MS_DER_KANAN);
  Serial.printf("Misi 3-Tahap : Start=#%u (%s) | Dorong=%dms | Mundur#1=%dms | Aman#2=%dms | P180=%s\n",
                (unsigned)tahapMulaiDefault, kunciTahapUji ? "KUNCI" : "AUTO",
                pushKotakMs, mundurGanjilMs, mundurAmanMs, (ARAH_BALIK > 0) ? "KANAN" : "KIRI");
  Serial.println(F("Shortcut v41 : [Spasi]=Run/Stop | n=Kalib 6d | p=Cek Garis | s=Cek US | f=Cek Profil"));
  Serial.println(F("               t=Tes Lurus 2d | q/e=Balans | z/x=Power | 1/2=Kp | 7/8=Kd"));
  Serial.println(F("               a/d=LuarTikun | j/l=DalamTikun | c/v=Rem | u=TesTanda | w=Debug"));
  Serial.println(F("=============================================================\n"));
}

void cekSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') continue;

    unsigned long now = millis();
    if (c == ' ') {
      if (robotAktif || modeManual) hentikanRobot(now);
      else { siapkanStartMisi(now); }
      setLastMsg("Robot: %s (Tahap #%u)", robotAktif ? "RUN" : "STOP", (unsigned)tahapMisi);
    } else if (c == 'n' || c == 'N') {
      mulaiKalibrasi6Detik(now);
    } else if (c == 'p' || c == 'P') {
      float g[3]; bacaGelap(g);
      Serial.printf("SENSOR AO | Kiri(32): %d (%.2f) | Tengah(34): %d (%.2f) | Kanan(35): %d (%.2f)\n",
                    rawADC[0], g[0], rawADC[1], g[1], rawADC[2], g[2]);
    } else if (c == 's' || c == 'S') {
      float dL = bacaJarak(TRIG_KIRI,  ECHO_KIRI,  8000UL);
      delayMicroseconds(US_CROSSTALK_US);
      float dD = bacaJarak(TRIG_DEPAN, ECHO_DEPAN, 8000UL);
      delayMicroseconds(US_CROSSTALK_US);
      float dR = bacaJarak(TRIG_KANAN, ECHO_KANAN, 8000UL);
      Serial.printf("ULTRASONIK 3x | Kiri(19/21): %.1f cm | Depan(5/18): %.1f cm | Kanan(22/23): %.1f cm\n",
                    dL, dD, dR);
    } else if (c == 't' || c == 'T') {
      hentikanRobot(now);
      robotAktif = true;
      pindahState(ST_TES_LURUS, now);
      setLastMsg("TES JALAN LURUS 2 detik (serong kanan->'q', serong kiri->'e').");
    } else if (c == 'q' || c == 'Q') {
      BALANS = constrain(BALANS + 0.01f, -0.30f, 0.30f); hitungTrim(); bumpConfigRev();
      setLastMsg("BALANS = %+.2f (Trim L:%.2f R:%.2f)", BALANS, TRIM_KIRI, TRIM_KANAN);
    } else if (c == 'e' || c == 'E') {
      BALANS = constrain(BALANS - 0.01f, -0.30f, 0.30f); hitungTrim(); bumpConfigRev();
      setLastMsg("BALANS = %+.2f (Trim L:%.2f R:%.2f)", BALANS, TRIM_KIRI, TRIM_KANAN);
    } else if (c == 'z' || c == 'Z' || c == 'x' || c == 'X') {
      POWER_GARIS = constrain(POWER_GARIS + ((c == 'x' || c == 'X') ? 0.02f : -0.02f), 0.20f, 0.60f);
      bumpConfigRev();
      setLastMsg("POWER_GARIS = %.2f", POWER_GARIS);
    } else if (c == '1' || c == '2') {
      Kp = constrain(Kp + (c == '2' ? 0.05f : -0.05f), 0.10f, 3.00f); bumpConfigRev();
      setLastMsg("Kp = %.2f", Kp);
    } else if (c == '7' || c == '8') {
      Kd = constrain(Kd + (c == '8' ? 0.05f : -0.05f), 0.00f, 3.00f); bumpConfigRev();
      setLastMsg("Kd = %.2f", Kd);
    } else if (c == 'g' || c == 'G' || c == 'h' || c == 'H') {
      KT = constrain(KT + ((c == 'h' || c == 'H') ? 0.05f : -0.05f), 0.0f, 1.0f); bumpConfigRev();
      setLastMsg("KT = %.2f", KT);
    } else if (c == 'k' || c == 'K') {
      MODE_TENGAH = !MODE_TENGAH; bumpConfigRev();
      setLastMsg("MODE_TENGAH = %s", MODE_TENGAH ? "ON" : "OFF");
    } else if (c == 'o' || c == 'O') {
      LURUS_RATA = !LURUS_RATA; bumpConfigRev();
      setLastMsg("LURUS_RATA = %s", LURUS_RATA ? "ON" : "OFF");
    } else if (c == 'a' || c == 'A' || c == 'd' || c == 'D') {
      LUAR_TIKUN = constrain(LUAR_TIKUN + ((c == 'd' || c == 'D') ? 0.05f : -0.05f), 0.40f, 1.50f); bumpConfigRev();
      setLastMsg("LUAR_TIKUN = %.2f", LUAR_TIKUN);
    } else if (c == 'j' || c == 'J' || c == 'l' || c == 'L') {
      DALAM_TIKUN = constrain(DALAM_TIKUN + ((c == 'l' || c == 'L') ? 0.05f : -0.05f), 0.00f, 1.20f); bumpConfigRev();
      setLastMsg("DALAM_TIKUN = %.2f", DALAM_TIKUN);
    } else if (c == 'c' || c == 'C' || c == 'v' || c == 'V') {
      REM_MS = constrain(REM_MS + ((c == 'v' || c == 'V') ? 20 : -20), 0, 300); bumpConfigRev();
      setLastMsg("REM_MS = %d ms", REM_MS);
    } else if (c == '5' || c == '6') {
      MIN_KANAN_FAKTOR = constrain(MIN_KANAN_FAKTOR + (c == '5' ? 0.05f : -0.05f), 0.50f, 1.50f); bumpConfigRev();
      setLastMsg("MIN_KANAN_FAKTOR = %.2f", MIN_KANAN_FAKTOR);
    } else if (c == 'u' || c == 'U') {
      hentikanRobot(now);
      robotAktif = true;
      pindahState(ST_PUSH_KOTAK, now);
      setLastMsg("Tes Tanda Khusus: Maju %dms -> Mundur %dms -> Cari Pelan.", pushKotakMs, mundurGanjilMs);
    } else if (c == 'm' || c == 'M') {
      simpanSemuaKeFlash();
    } else if (c == 'r' || c == 'R') {
      resetKeDefaultV41();
    } else if (c == '0') {
      tahapMulaiDefault = 1;
      kunciTahapUji     = false;
      resetMisiPenuh();
      bumpConfigRev();
      setLastMsg("Misi direset penuh & STOP (Tahap #1, Kotak=0, Wall=0).");
    } else if (c == 'w' || c == 'W') {
      debugOn = !debugOn;
      setLastMsg("Debug Live = %s", debugOn ? "ON" : "OFF");
    } else if (c == 'f' || c == 'F') {
      cetakSemuaProfilSerial();
    } else if (c == 'b' || c == 'B') {
      tampilSetelan();
    }
  }
}
