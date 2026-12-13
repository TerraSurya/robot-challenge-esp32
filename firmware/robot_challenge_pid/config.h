#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ============================================================================
//              KONFIGURASI PIN & KONSTANTA DEFAULT SISTEM (ESP32)
// ============================================================================

// ---------- Pin Motor L298N ----------
#define ENA 14      // PWM Motor Roda KANAN
#define IN1 27
#define IN2 26
#define ENB 13      // PWM Motor Roda KIRI
#define IN3 25
#define IN4 33

// ---------- Pin Sensor Garis Analog AO (Identik line_follower_v41.ino) ----------
#define LINE_KIRI_A0    32
#define LINE_TENGAH_A0  34
#define LINE_KANAN_A0   35

// ---------- Pin 3x Sensor Ultrasonik HC-SR04 (Depan, Kiri, Kanan) ----------
#define TRIG_DEPAN 5
#define ECHO_DEPAN 18
#define TRIG_KIRI  19
#define ECHO_KIRI  21
#define TRIG_KANAN 22
#define ECHO_KANAN 23

#define BALIK_ARAH_GARIS 0
#define PWM_FREQ         1000
#define PWM_RES          8

// ---------- Geometri Fisik Array 3 Sensor (a __1.6cm__ b __1.5cm__ c = 7.0 cm) ----------
// Lebar garis hitam = 2.0 cm | Overhang sensor di depan poros roda = ~4-9 cm
#define POS_SENS_A_CM    (-2.90f)  // Titik tengah mata optik sensor Kiri (a)
#define POS_SENS_B_CM    ( 0.00f)  // Titik tengah mata optik sensor Tengah (b)
#define POS_SENS_C_CM    (+2.80f)  // Titik tengah mata optik sensor Kanan (c)
#define POS_GAP_AB_CM    (-1.45f)  // Titik tengah celah buta a__b (1.6 cm)
#define POS_GAP_BC_CM    (+1.40f)  // Titik tengah celah buta b__c (1.5 cm)
#define POS_OUT_L_CM     (-3.85f)  // Di luar tepi kiri sensor a (tikungan tajam)
#define POS_OUT_R_CM     (+3.75f)  // Di luar tepi kanan sensor c (tikungan tajam)
#define SKALA_NORM_CM    ( 3.00f)  // Normalisasi posCm -> error [-1.3 .. +1.3]

// ---------- Parameter Mesin Line Follower 7-Zona + Counter-Steer PD (Hybrid v44) ----------
#define SPEED_MAJU       255
#define POWER_DEFAULT    0.36f
#define PWM_MIN_GERAK    58        // Anti-stall lembut saat baterai lemah
#define PWM_KICK_START   92        // Pulsa pemecah gesekan statis awal (hanya dari diam)
#define KICK_START_MS    20
#define SOFT_START_MS    180       // Durasi ramp lembut agar roda tengah (caster) sempat melurus
#define REV_DEADTIME_MS  10        // Jeda aman H-Bridge sebelum membalik polaritas motor
#define BALANS_DEFAULT   0.05f
#define AUTO_TRIM_KI     0.045f    // Laju belajar bias jalan lurus Line Follower (lambat, anti-osilasi)
#define AUTO_TRIM_MAKS   0.10f     // Batas aman kompensasi auto-trim (+-10% diferensial)

#define KP_DEFAULT       0.55f     // Proporsional lembut untuk bentang lebar 7 cm
#define KD_DEFAULT       0.75f     // Counter-steer seimbang pelurus sudut bodi saat masuk tengah
#define EF_DEFAULT       0.55f     // Filter penghalus posisi zona
#define DF_DEFAULT       0.45f     // Filter penghalus komponen derivatif
#define BT_DEFAULT       0.55f     // Linearitas kurva kemudi
#define MIX_DEFAULT      0.65f     // Akselerasi kuadratik roda luar

#define PD_MS            10
#define OUT_MAKS         1.30f
#define OUT_NAIK         0.18f     // Setir naik halus (anti menyentak)
#define OUT_TURUN        0.85f     // Setir kembali cepat & izinkan counter-steer instan
#define LURUS_MIN        0.04f
#define SLOW_TIKUNG      0.18f
#define SKALA_MIN        0.72f
#define MUNDUR_DALAM     2.8f

// Poros Tengah & Kunci Lurus Rata
#define KT_DEFAULT       0.45f
#define EPS_SISI         0.025f
#define TURUN_MIN        0.08f
#define TMAKS_AWAL       0.80f
#define TMAKS_BAWAH      0.40f
#define TMAKS_DECAY      0.0002f

// Mode Tikung Tajam (Zona +-3) & Early Lead-Sensor Brake
#define LT_DEFAULT       0.85f
#define DT_DEFAULT       0.00f
#define RM_DEFAULT       80        // Durasi rem penuh (ms); Early brake otomatis 65%-nya
#define REM_TENGAH       0.18f
#define TIKUN_MAKS_MS    1500

// Pencarian Jalur Terakhir Hemat Baterai (Pulse-and-Coast tanpa Auto-Stop)
#define PWM_CARI_PULSE   88        // Torsi denyut di atas gesekan baterai lemah
#define CARI_ON_MS       85        // Denyut aktif motor (ms)
#define CARI_OFF_DEKAT   115       // Meluncur bebas arus 0 PWM tahap awal (~42% duty)
#define CARI_OFF_HEMAT   165       // Meluncur bebas arus 0 PWM tahap lanjut (~34% duty)

// Ambang Deteksi Gelap & Garis Hitam Horizontal (Patuh Geometri 7-Zona: 3 Sensor Serentak)
#define SUM_ADA              0.12f
#define GELAP_PENUH          0.58f
#define DEADBAND             0.14f
#define SISI_ON              0.12f
#define SISI_OFF             0.07f
#define TENGAH_ADA           0.14f

#define CROSSBAR_SIDE_MIN      0.42f     // Ambang gelap tegas sensor tepi (tahan lakban hitam mengkilap; aman di bentang 5.7cm)
#define CROSSBAR_MID_MIN       0.45f     // Ambang gelap tegas sensor tengah (B)
#define CROSSBAR_TILT_SIDE_MIN 0.35f     // Toleransi miring tipis: A & C tetap wajib gelap bersamaan
#define CROSSBAR_TILT_MID_MIN  0.45f     // Toleransi miring tipis sensor tengah (B)
#define CROSSBAR_SUM_MIN       1.35f     // Total minimal g[0]+g[1]+g[2] saat 3 sensor miring serentak
#define CROSSBAR_ARM_MS        60UL      // Arming cepat 60ms agar aman meski jarak pertigaan -> garis tebal dekat (~15cm)
#if 0 // [ARCHIVE CROSSBAR WINDOW] Jendela 75ms & pre-brake 2-sensor dinonaktifkan karena mengganggu 7-Zona
#define CROSSBAR_WINDOW_MS     75UL
#define CROSSBAR_PREBRAKE_MS   85UL
#endif

#define SEMUA_HITAM_MS       35        // Durasi konfirmasi 3 sensor hitam serentak (anti-noise & anti-bablas)
#define KALIB_MS             6000
#define TES_LURUS_MS         2000

// Putar 180 & Manuver
#define POWER_MANUVER_DEF 0.34f     // Torsi point-turn stabil di atas gesekan statis L298N
#define MS_DER_DEFAULT    4.44f     // Skala ms per derajat default (simetris kiri & kanan)
#define PUTAR_OFFSET_MS   35        // Kompensasi waktu pecah inersia awal dari posisi diam
#define REM_MANUVER_MS    50        // Durasi rem aktif H-Bridge seragam di akhir manuver Wall
#define HENTI_BALIK_MS    200
#define BALIK_MIN_FRAKSI  0.70f
#define BALIK_MAKS_FRAKSI 1.60f
#define KEBAL_BALIK_MS    1100

// ---------- Parameter Wall Follower 3-Sensor Ultrasonik (Obstacle Merah 30x30cm) ----------
#define WALL_SPEED_DEF         92      // Setara default jalan lurus Tab 1 (255 * 0.36)
#define WALL_SWING_SPEED_DEF   68      // Kecepatan khusus Front-Swing pelan setelah berhenti
#define WALL_PRE_SWING_STOP_MS 160     // Jeda berhenti penuh setelah rem sebelum mulai Front-Swing pelan
#define KP_WALL_DEF            2.20f   // Pure Overdamped PD: koreksi halus tanpa bantingan zig-zag
#define KI_WALL_DEF            0.10f   // Kompensasi drift mekanik ringan di dalam koridor lurus
#define KD_WALL_DEF            1.15f   // Damping sudut dominan (Heading-Rate Straightener -> rate = 0)
#define SETPOINT_WALL_DEF      12.0f   // Pusat koridor stabil Pure Wall (11-13 cm)
#define WALL_BAND_MIN_CM       11.0f   // Batas bawah koridor lurus stabil (cm)
#define WALL_BAND_MAX_CM       13.0f   // Batas atas koridor lurus stabil (cm)
#define BATAS_DEPAN_WALL_DEF   20.0f   // Jarak deteksi depan mulai belok keluar (cm)
#define FAKTOR_DALAM_WALL_DEF  0.68f   // [ARCHIVE ARC CORNER] Rasio roda dalam busur mobil lama
#define WALL_CLEARANCE_MS_DEF  240     // Short Corner-Step lewati jarak fisik US depan -> poros roda belakang (ms)
#define WALL_DETECT_MAX_CM     30.0f   // Batas efektif deteksi dinding samping
#define WALL_AUTO_DETECT_MIN_CM 2.0f   // Jarak minimal valid Auto-Lock (selaras blind-guard 2.0 cm)
#define WALL_AUTO_DETECT_MAX_CM WALL_DETECT_MAX_CM
#define WALL_AUTO_SP_MIN_CM    11.0f   // Rentang kunci halus di dalam koridor 11-13 cm
#define WALL_AUTO_SP_MAX_CM    13.0f
#define WALL_AUTO_STABLE_DIFF  4.5f    // Selisih maksimal 2 sampel untuk mengunci dinding padat
#define WALL_AUTO_LOST_DELTA   9.0f    // Delta lepas dinding otomatis di ujung sudut (cm)
#define WALL_AUTO_STEP_JUMP    8.5f    // Lonjakan jarak mendadak (step-jump) pemicu sudut luar (cm)
#define WALL_LOST_DELTA_CM     WALL_AUTO_LOST_DELTA
#define WALL_HARD_EVADE_CM     7.0f    // Batas darurat lindungi tabung HC-SR04 samping yg menonjol
#define WALL_MIN_SAFE_CM       8.5f    // Batas soft repel sisi dinding
#define WALL_GUARD_SAFE_CM     9.0f    // Batas guard sisi lawan (anti-serempet)
#define WALL_PID_OUT_MAX       28.0f   // Batas diferensial PWM Pure Wall (anti-menceng / anti-overshoot)
#define WALL_PURE_DEADBAND_CM  0.6f    // Deadband jarak halus agar bodi tidak bergetar di 12 cm
#define WALL_PURE_ERR_CLAMP_CM 6.0f    // Clamp error jarak agar respons proporsional tetap terkendali
#define WALL_WRAP_LOCK_CM      18.0f   // Jarak kunci dinding baru saat Corner-Hinge Front-Swing
#define WALL_PURE_LOST_CM      24.0f   // Ambang lepas dinding samping Pure Wall (cm)
#define WALL_WRAP_VALLEY_CM    1.5f    // Kenaikan dari titik terdekat tanda bodi tegak lurus 90°
#define WALL_POST_TURN_CRAWL_MS 350UL  // Maju pelan pasca-belok agar US sempat meluruskan bodi
#define WALL_EVADE_CORNER_HOLD_MS 320UL // Tahan deteksi sudut baru pasca Hard Evade / Repel agar tidak false-corner
#define WALL_FAST_APPROACH_RATE -8.0f  // Laju penyusutan jarak cepat (cm/s) pemicu evade dini 45°
#define WALL_SPECULAR_GUARD_CM 9.5f    // Jika <9.5cm lalu tiba-tiba hilang -> tolak false-corner, repel dulu
#define WALL_FAILSAFE_BLOCK_CM 10.0f   // Fail-safe balik arah bila sisi tujuan terblokir <10cm
#define WALL_FAILSAFE_OPEN_CM  22.0f   // Syarat sisi lawan lapang untuk fail-safe balik arah
#define WALL_EMERGENCY_CM      11.5f   // Batas depan darurat di mode Wall
#define CLEARANCE_WALL_MS      WALL_CLEARANCE_MS_DEF
#define DURASI_BELOK_WALL_DEF  820     // Batas atas aman Front-Swing 90° (ms) bila dinding tak kunjung ketemu
#define WALL_LOOP_MS           25

// Parameter Wall Follower Reaktif (Sensor-Driven)
#define WALL_FRONT_CLEAR_MARGIN_CM 12.0f // Depan dianggap lega jika > max(batasDepanWall + 12, 34 cm)
#define WALL_FRONT_CLEAR_MIN_CM    34.0f // Ambang minimal jarak depan benar-benar lega (cm)
#define WALL_FRONT_CLEAR_COUNT     3     // Jumlah sampel beruntun depan lega (anti-noise HC-SR04)
#define WALL_FRONT_CLEAR_SETTLE_MS 100UL // Ayunan tipis pasca-lega agar ujung bodi tidak menyerempet sudut
#define WALL_TURN_STUCK_MS         1450UL // Batas waktu swing sebelum memicu Auto Back-Off jika depan tetap terhalang
#define WALL_BACKOFF_STOP_MS       120UL // Jeda diam sebelum & sesudah mundur ruang
#define WALL_BACKOFF_MUNDUR_MS     260UL // Durasi mundur pelan memberi ruang hidung (Auto Back-Off)
#define WALL_BACKOFF_MAX_RETRY     2     // Maksimal percobaan Auto Back-Off sebelum fail-safe / stop
#define WALL_WHITE_CLEAR_MS        120UL // Akumulasi waktu di lantai putih agar yakin lepas garis awal (mode standalone)
#define WALL_LINE_MUTE_MS          2000UL // Matikan sensor line selama 2 detik sejak US tengah detect halangan (Fase 1 & 2)
#define WALL_LINE_HIT_MID          0.20f // Ambang gelap tipis sensor tengah (B) untuk akhiri Mode Wall
#define WALL_LINE_HIT_SIDE         0.22f // Ambang gelap tipis sensor tepi (A/C) untuk akhiri Mode Wall
#define WALL_LINE_HIT_SUM          0.26f // Ambang gabungan tipis 3 sensor saat masuk garis miring
#define WALL_LINE_HIT_COUNT        2     // 2 sampel berturut-turut untuk pembacaan tipis (~2-3 ms)
#define WALL_LINE_INSTANT_MID      0.25f // Ambang gelap tegas sensor tengah -> 1 sampel langsung akhiri Wall
#define WALL_LINE_INSTANT_SIDE     0.28f // Ambang gelap tegas sensor tepi -> 1 sampel langsung akhiri Wall
#define WALL_LINE_INSTANT_SUM      0.34f // Ambang gabungan tegas -> 1 sampel langsung akhiri Wall
#define WALL_REJOIN_ADVANCE_MS     200UL // Maju bawa poros roda kuning tepat ke atas garis sebelum pivot rejoin
#define WALL_REJOIN_MIN_PIVOT_MS   180UL // Minimal durasi Tank Pivot pelan agar keluar dari garis tegak lurus
#define WALL_REJOIN_SOFT_LINE_MS   700UL // Mode pelan pasca-rejoin agar 7-Zona PD meluruskan bodi dulu
#define WALL_REJOIN_MIN_SWING_MS   300UL // [ARCHIVE REJOIN SWING] Durasi minimal swing rejoin lama

// [ARCHIVE STATIC WALL] Konstanta manuver trapesium statis (dipertahankan untuk arsip)
#define AVOID_OUT_MS_DEF       680
#define AVOID_PASS_MS_DEF      1350
#define WALL_SUDUT1_DEF        90.0f
#define WALL_SUDUT2_DEF        90.0f
#define WALL_SUDUT3_DEF        90.0f

#define US_MS                  25      // 40 Hz ping US Tengah agar responsif keluar tikungan 90°
#define US_TIMEOUT_DEPAN       3500UL
#define US_TIMEOUT_WALL        4200UL
#define US_CROSSTALK_US        2500    // Jeda akustik antar ping HC-SR04 (us)

// ---------- Parameter Misi 3-Tahap Garis Horizontal (#1 Mundur+Kiri -> #2 Putar 180 -> #3 Finish) ----------
#define PUSH_KOTAK_MS_DEF     120
#define POWER_PUSH_DEF        0.36f     // Tenaga dorong kotak konstan (tidak terpengaruh naik-turun POWER_GARIS)
#define MUNDUR_GANJIL_MS_DEF  2000      // Batas maks mundur aman (2 detik); berhenti lebih cepat saat sensor A kena cabang kiri
#define POWER_PELAN_DEF       0.24f
#define CARI_PELAN_MS_DEF     2800
#define MUNDUR_AMAN_180_MS    220

// ---------- WiFi & Keamanan Manual ----------
#define WIFI_SSID_DEF         "KucingGanas"
#define WIFI_PASS_DEF         "kucing22"
#define WIFI_AP_SSID          "RobotChallenge-ESP32"
#define WIFI_AP_PASS          "12345678"
#define WIFI_AP_CHANNEL       6
#define WIFI_HOSTNAME         "robot"
#define WIFI_TIMEOUT_MS       3000
#define MANUAL_DEADMAN_MS     1200

// ---------- Namespace NVS Flash ----------
#define NVS_MAIN_NS           "rob_chal_v5"
#define NVS_PROF_A            "rc_prof_a"
#define NVS_PROF_B            "rc_prof_b"
#define NVS_PROF_C            "rc_prof_c"

#endif
