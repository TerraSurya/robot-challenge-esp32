# Dokumentasi Teknis & Laporan Lengkap: Robot Challenge Hybrid (ESP32)
**Sistem Navigasi Otonom Hybrid: Line Follower Topologis 7-Zona, Pure Overdamped PD Wall Follower 3-Ultrasonik, Manajemen Siklus Sensor (`ModeSensorUS`), Misi 4-Tahap, & Dashboard Web UI Real-Time**

---

## 1. Pendahuluan

Robot bergerak otonom (*Autonomous Mobile Robot*) pada lintasan kompetisi hibrida menghadapi tantangan yang jauh lebih kompleks dibandingkan robot pengikut garis (*line follower*) konvensional. Pada lintasan ini, robot tidak hanya dituntut mengikuti jalur garis hitam selebar $2{,}0\text{ cm}$ dengan tikungan tajam berbentuk huruf S maupun U, tetapi juga harus mampu:
1. Mendeteksi dan menyusuri rintangan dinding/kotak tiga dimensi (*wall/obstacle avoidance*) dari dua arah perjalanan yang berbeda (**Fase 1 Berangkat** dan **Fase 2 Pulang**) lalu kembali mengunci garis lintasan.
2. Membedakan antara **rintangan dinding (Wall)** yang harus dihindari dengan **kotak objek misi** yang justru harus didekati dan didorong pada titik tanda garis hitam horizontal tebal.
3. Mengambil keputusan navigasi yang tepat pada **percabangan/pertigaan** dan mengeksekusi **4 tahapan misi berurutan** (mendorong kotak, mundur mencari cabang kiri, putar balik $180^\circ$, sapuan belok kanan di simpang T, hingga berhenti presisi di garis Finish).

Tantangan tersebut semakin berat pada arsitektur perangkat keras berbiaya ekonomis (*low-cost 2WD differential drive*) yang **tidak dilengkapi sensor encoder roda maupun sensor inersia (IMU/kompas)**, menggunakan bodi memanjang dengan poros penggerak di belakang serta roda bebas (*caster wheel*) di depan, hanya mengandalkan **3 sensor garis analog inframerah (`TCRT5000`)** dengan celah buta fisik antar sensor, serta **3 sensor ultrasonik (`HC-SR04`)** yang ditempatkan di bagian depan bodi.

Untuk menjawab seluruh permasalahan tersebut tanpa menambah biaya komponen, firmware **`Robot Challenge Hybrid`** ini dirancang secara modular di atas mikrokontroler **ESP32** dengan menggabungkan:
- **Observer Topologis 7-Zona + Counter-Steer PD + Early Lead-Sensor Braking** untuk pelacakan garis lurus dan tikungan ekstrem bebas osilasi.
- **Pure Wall Following berbasis Dual-Zone Overdamped PD ($12\text{ cm}$) + Corner-Hinge + Mute Garis 2 Detik**, yang mengestimasi sudut kemiringan bodi dari turunan jarak satu sensor samping ($\dot{d}$) sehingga robot melaju sejajar dinding tanpa menceng-menceng dan tanpa lintasan melingkar.
- **Manajemen Siklus Hidup Sensor Ultrasonik (`ModeSensorUS`)**, yang mengaktifkan, menyalakan penuh, atau mem-*bypass* sensor ultrasonik secara cerdas sesuai fase misi sehingga kotak dorong tidak pernah salah terdeteksi sebagai dinding.
- **Mesin Negara Hingga (*Finite State Machine* / FSM) Misi 4-Tahap** yang terintegrasi penuh dengan **Dashboard Web UI Real-Time** dan penyimpanan permanen **NVS Flash**.

---

## 2. Tujuan

1. **Pelacakan Garis Presisi Tinggi dengan 3 Sensor:** Mengeliminasi masalah celah buta (*blind-gap* $1{,}6\text{ cm}$) pada array 3× `TCRT5000` (bentang total $7{,}0\text{ cm}$) menggunakan **Observer Topologis 7-Zona** dan kendali **Counter-Steer PD** berfrekuensi $100\text{ Hz}$ (`10 ms`).
2. **Pure Wall Following Stabil & Anti-Melingkar:** Merancang algoritma penyusuran dinding murni berbasis sensor menggunakan **3× `HC-SR04`** (Depan, Kiri, Kanan) pada koridor aman **$11\text{–}13\text{ cm}$** (pusat $12{,}0\text{ cm}$) yang menjaga kesejajaran bodi tanpa zig-zag, aman bagi bodi panjang melalui mekanisme *Short Corner-Step* & *Front-Swing* pelan, serta otomatis kembali ke garis hitam setelah jeda proteksi garis awal $2\text{ detik}$.
3. **Isolasi Interferensi Sensor Lintas Fase (`ModeSensorUS`):** Mengatur jadwal aktif/nonaktif (*bypass*) sensor ultrasonik secara ketat agar aktif mencari Wall di awal Fase 1, mati total (*bypass*) setelah melewati Wall Fase 1 selama mendorong Kotak #1 dan Kotak #2, aktif kembali (**US Tengah saja**) tepat setelah manuver **Putar $180^\circ$**, menyala penuh **3-US** selama Wall Fase 2, dan kembali *bypass* menuju garis Finish.
4. **Penyelesaian Misi 4-Tahap Berbasis Sensor:** Mengeksekusi secara otonom ke-4 titik deteksi 3-sensor garis hitam:
   - **Tahap `#1`:** Prioritas lurus melewati pertigaan awal $\rightarrow$ deteksi garis tebal #1 $\rightarrow$ dorong kotak $\rightarrow$ mundur lurus berbasis sensor hingga menangkap cabang kiri $\rightarrow$ *Tank Pivot* kiri.
   - **Tahap `#2`:** Deteksi garis tebal #2 $\rightarrow$ dorong kotak $\rightarrow$ mundur aman $\rightarrow$ Putar $180^\circ$ + aktivasi US Tengah Fase 2.
   - **Tahap `#3`:** Deteksi simpang horizontal/T #3 $\rightarrow$ rem instan tanpa kelewat $\rightarrow$ sapuan putar kanan hingga $>180^\circ$ sambil mengunci garis hitam menuju jalur akhir.
   - **Tahap `#4`:** Deteksi garis tebal #4 $\rightarrow$ pengereman aktif dan berhenti penuh (*Finish Stop*).
5. **Kemudahan Kalibrasi, Tuning, & Diagnostik Lapangan:** Menyediakan antarmuka **Web UI Real-Time** melalui WiFi (mode Station + fallback Access Point) beserta manajemen profil memori NVS (`Profil A/B/C`) dan fitur **Reset Misi Penuh** tanpa perlu memprogram ulang mikrokontroler di arena.

---

## 3. Komponen

### 3.1 Komponen Perangkat Keras (*Hardware*)

| No | Komponen | Jumlah | Fungsi Utama dalam Sistem |
| :-: | :--- | :-: | :--- |
| 1 | **ESP32 DevKit V1 (`ESP32-D0WD-V3`)** | 1 unit | Unit pemroses utama Dual-Core $240\text{ MHz}$, ADC 12-bit, PWM LEDC, WiFi Server, & NVS Flash. |
| 2 | **Driver Motor Dual H-Bridge `L298N`** | 1 unit | Penguat daya motor DC kiri & kanan dengan dukungan PWM kecepatan, balik arah, dan *Active Short-Circuit Brake*. |
| 3 | **Motor DC Gearbox Kuning + Roda Karet** | 2 unit | Penggerak diferensial belakang (*Rear-Wheel Drive* 2WD) kiri dan kanan (open-loop PWM). |
| 4 | **Roda Bebas (*Caster Wheel*) Depan** | 1 unit | Penumpu depan sasis panjang agar bodi dapat berputar bebas di tempat (*Tank Pivot* & *Front-Swing*). |
| 5 | **Sensor Garis Inframerah `TCRT5000` (Output Analog `AO`)** | 3 unit | Mendeteksi tingkat kegelapan permukaan lantai/garis hitam secara kontinu (Kiri `A`, Tengah `B`, Kanan `C`). |
| 6 | **Sensor Jarak Ultrasonik `HC-SR04`** | 3 unit | Mendeteksi jarak halangan depan (`US Depan`) serta jarak dinding samping kiri (`US Kiri`) dan kanan (`US Kanan`). |
| 7 | **Baterai Li-Ion / LiPo + Holder & Saklar** | 1 set | Sumber daya utama motor L298N dan sistem regulasi tegangan mikrokontroler/sensor. |
| 8 | **Sasis Panjang Custom + Bumper Depan** | 1 set | Rangka dudukan komponen dengan penempatan array `TCRT5000` di ujung terdepan dan 3× `HC-SR04` di bagian depan bodi. |

### 3.2 Perangkat Lunak & Pustaka (*Software Stack*)

| Modul / Pustaka | Keterangan |
| :--- | :--- |
| **Arduino Core for ESP32 (`v3.3.x`)** | Framework utama C++17, mendukung API baru `ledcAttach(pin, freq, res)` & `analogReadResolution(12)`. |
| **`WiFi.h`, `WebServer.h`, `ESPmDNS.h`** | Menyajikan portal Web UI responsif di port `80` (`http://robot.local` atau IP STA/AP). |
| **`Preferences.h` (NVS Flash)** | Penyimpanan non-volatil untuk kalibrasi sensor garis, parameter PID, tahap misi, kredensial WiFi, & 3 slot profil. |
| **`Arduino CLI`** | Kompilasi terotomasi dengan skema partisi khusus (`PartitionScheme=custom` / `partitions.csv`) dan flashing serial `COM6`. |

---

## 4. Wiring (Pengkabelan Lengkap)

### 4.1 Tabel Pemetaan Pin GPIO ESP32 (Sesuai `config.h`)

#### A. Driver Motor `L298N` $\leftrightarrow$ ESP32
| Pin `L298N` | GPIO ESP32 | Konstanta Kode | Fungsi & Catatan Teknis |
| :--- | :-: | :--- | :--- |
| **`ENA`** | **GPIO 14** | `ENA` | Sinyal PWM kecepatan **Motor Roda KANAN** ($1000\text{ Hz}$, 8-bit `0..255`). *(Lepas jumper ENA)* |
| **`IN1`** | **GPIO 27** | `IN1` | Kontrol arah H-Bridge Kanan A (`LOW` saat maju, `HIGH` saat mundur, `LOW` saat rem aktif). |
| **`IN2`** | **GPIO 26** | `IN2` | Kontrol arah H-Bridge Kanan B (`HIGH` saat maju, `LOW` saat mundur, `LOW` saat rem aktif). |
| **`ENB`** | **GPIO 13** | `ENB` | Sinyal PWM kecepatan **Motor Roda KIRI** ($1000\text{ Hz}$, 8-bit `0..255`). *(Lepas jumper ENB)* |
| **`IN3`** | **GPIO 25** | `IN3` | Kontrol arah H-Bridge Kiri A (`LOW` saat maju, `HIGH` saat mundur, `LOW` saat rem aktif). |
| **`IN4`** | **GPIO 33** | `IN4` | Kontrol arah H-Bridge Kiri B (`HIGH` saat maju, `LOW` saat mundur, `LOW` saat rem aktif). |

> **Catatan Rem Aktif (*Short-Circuit Brake*):** Saat mengerem (`remR()` atau kunci poros dalam pada `putarSwingWall()`), firmware memberi `INx = LOW, LOW` disertai **`ENA/ENB = 255 (HIGH)`** sehingga lilitan motor terkunci secara elektromagnetik oleh H-Bridge, menghentikan laju bodi jauh lebih presisi dibandingkan *coasting* (`PWM = 0`).

#### B. Array 3× Sensor Garis Analog `TCRT5000` $\leftrightarrow$ ESP32 (`ADC1`)
| Posisi Sensor | Pin Modul | GPIO ESP32 | Konstanta Kode | Posisi Geometri Fisik dari Titik Tengah |
| :--- | :-: | :-: | :--- | :--- |
| **Garis Kiri (`A`)** | `AO` | **GPIO 32** | `LINE_KIRI_A0` | $-2{,}90\text{ cm}$ (celah buta ke `B` = $1{,}6\text{ cm}$) |
| **Garis Tengah (`B`)** | `AO` | **GPIO 34** | `LINE_TENGAH_A0` | $0{,}00\text{ cm}$ *(input-only ADC1, bebas gangguan WiFi)* |
| **Garis Kanan (`C`)** | `AO` | **GPIO 35** | `LINE_KANAN_A0` | $+2{,}80\text{ cm}$ *(input-only ADC1, celah buta dari `B` = $1{,}5\text{ cm}$)* |
| `VCC` & `GND` | `VCC`, `GND` | `3.3V / 5V`, `GND` | — | Seluruh tiga sensor menggunakan `ADC1` agar pembacaan analog **tidak bentrok** saat WiFi aktif! |

#### C. Array 3× Sensor Ultrasonik `HC-SR04` $\leftrightarrow$ ESP32
| Posisi Sensor | Pin `TRIG` | Pin `ECHO` | Orientasi Fisik & Peran |
| :--- | :-: | :-: | :--- |
| **US Depan (Tengah)** | **GPIO 5** (`TRIG_DEPAN`) | **GPIO 18** (`ECHO_DEPAN`) | Menghadap lurus ke depan ($0^\circ$); mendeteksi Wall Fase 1 & 2 serta halangan depan saat Mode Wall. |
| **US Kiri** | **GPIO 19** (`TRIG_KIRI`) | **GPIO 21** (`ECHO_KIRI`) | Menghadap tegak lurus ke samping kiri ($-90^\circ$) di depan bodi; menyusur dinding pada **Wall Fase 2** & *Guard* pada Fase 1. |
| **US Kanan** | **GPIO 22** (`TRIG_KANAN`) | **GPIO 23** (`ECHO_KANAN`) | Menghadap tegak lurus ke samping kanan ($+90^\circ$) di depan bodi; menyusur dinding pada **Wall Fase 1** & *Guard* pada Fase 2. |

> **Penting — Distribusi Daya & Common Ground:**
> 1. **Common Ground Wajib:** Kutub negatif (`GND`) Baterai, terminal `GND` modul `L298N`, pin `GND` ESP32, serta `GND` seluruh sensor `TCRT5000` dan `HC-SR04` **wajib terhubung menjadi satu referensi ground yang sama**.
> 2. Modul `HC-SR04` standar membutuhkan suplai `VCC = 5V` agar daya pancar gelombang akustik stabil hingga $>50\text{ cm}$. Untuk keamanan jangka panjang pin GPIO ESP32 ($3{,}3\text{ V}$ logic), jalur `ECHO` disarankan melewati pembagi tegangan sederhana ($1\text{ k}\Omega$ seri + $2\text{ k}\Omega$ ke `GND`).

### 4.2 Diagram Blok Pengkabelan Sistem

```mermaid
flowchart LR
    subgraph PWR["Catu Daya Utama"]
        BAT["Baterai Li-Ion / LiPo + Saklar"]
    end

    subgraph DRV["Penggerak Roda 2WD"]
        L298["Driver H-Bridge L298N"]
        MK["Motor DC Roda Kiri"]
        MR["Motor DC Roda Kanan"]
    end

    subgraph MCU["Unit Kendali Utama"]
        ESP["ESP32 DevKit V1<br/>Dual-Core 240 MHz + WiFi + NVS"]
    end

    subgraph LINE["Array 3x TCRT5000 (Bentang 7.0 cm)"]
        LA["Sensor Kiri A (AO -> GPIO 32)"]
        LB["Sensor Tengah B (AO -> GPIO 34)"]
        LC["Sensor Kanan C (AO -> GPIO 35)"]
    end

    subgraph US["Array 3x Ultrasonik HC-SR04"]
        UD["US Depan (TRIG 5 / ECHO 18)"]
        UL["US Kiri (TRIG 19 / ECHO 21)"]
        UR["US Kanan (TRIG 22 / ECHO 23)"]
    end

    BAT -->|"V_BAT & Common GND"| L298
    BAT -->|"5V / VIN & GND"| ESP
    L298 -->|"OUT3 / OUT4"| MK
    L298 -->|"OUT1 / OUT2"| MR

    ESP -->|"ENB(13), IN3(25), IN4(33)"| L298
    ESP -->|"ENA(14), IN1(27), IN2(26)"| L298

    LA & LB & LC -->|"Analog 12-bit (ADC1)"| ESP
    ESP <-->|"Trigger & Echo Pulse"| UD & UL & UR
```

---

## 5. Flowchart

### 5.1 Flowchart Utama Misi Penuh (4-Tahap + Siklus `ModeSensorUS` + 2 Fase Wall)

```mermaid
flowchart TD
    BOOT(["Power ON / Setup ESP32"]) --> INIT["Inisialisasi GPIO, PWM LEDC, ADC 12-bit,<br/>Muat Kalibrasi & Parameter NVS, Buka WiFi Portal"]
    INIT --> IDLE{"Status: STOP (Idle)<br/>Preview 7-Zona & Round-Robin 3-US"}
    IDLE -->|"Klik START di Web UI / Serial"| START["siapkanStartMisi()<br/>tahapMisi = 1 | faseWallTarget = 1<br/>modeSensorUS = US_MODE_DEPAN_SAJA"]

    START --> LF1["Line Follower 7-Zona (Tahap #1)<br/>Hanya US Tengah Aktif (40 Hz)"]
    LF1 -->|"US Tengah <= batasEfektif (2x sampel)"| WF1["Mode Wall Fase 1 (Hindar Kiri / Susur US Kanan)<br/>modeSensorUS = US_MODE_SEMUA_AKTIF (3-US ON)<br/>Mute Sensor Garis 2 Detik"]
    WF1 -->|">= 2 Detik & TCRT5000 Sentuh Garis Hitam"| RJ1["ST_UWALL_REJOIN_LINE<br/>Maju 200 ms + Tank Pivot KIRI Kunci Garis<br/>bypassSemuaSensorUS() -> US_MODE_BYPASS_SEMUA"]

    RJ1 --> JUNC1["Line Follower Menuju Tahap #1 (Semua US BYPASS)<br/>Lewat Pertigaan Cabang Kiri -> Priority-Bias LURUS"]
    JUNC1 -->|"3 Sensor Hitam Serentak (Garis Tebal #1)"| T1["Eksekusi Tahap #1:<br/>1. ST_PUSH_KOTAK (Dorong + Rem)<br/>2. ST_TANDA_MUNDUR (Lepas Garis Tebal -> Cari Cabang Kiri, Maks 2d)<br/>3. ST_GANJIL_CABANG_KIRI (Pivot Kiri Masuk Cabang)<br/>tahapMisi = 2 (US Tetap BYPASS)"]

    T1 --> LF2["Line Follower di Cabang Kiri (Tahap #2)<br/>Semua US Tetap BYPASS (Aman Dekati Kotak #2)"]
    LF2 -->|"3 Sensor Hitam Serentak (Garis Tebal #2)"| T2["Eksekusi Tahap #2:<br/>1. ST_PUSH_KOTAK (Dorong + Rem)<br/>2. ST_GENAP_MUNDUR_AMAN<br/>3. ST_GENAP_PUTAR_180 (Putar Balik 180°)<br/>aktifkanUsTengahFase2() -> US_MODE_DEPAN_SAJA (Fase 2)<br/>tahapMisi = 3"]

    T2 --> LF3["Line Follower Jalur Pulang (Tahap #3 / #4)<br/>Hanya US Tengah Aktif Mencari Wall Fase 2"]
    LF3 -->|"US Tengah <= batasEfektif (2x sampel)"| WF2["Mode Wall Fase 2 (Hindar Kanan / Susur US Kiri)<br/>modeSensorUS = US_MODE_SEMUA_AKTIF (3-US ON)<br/>Belok Kanan -> Susur Kiri -> Sudut Kiri -> Mute Garis 2d"]
    WF2 -->|">= 2 Detik & TCRT5000 Sentuh Garis Hitam"| RJ2["ST_UWALL_REJOIN_LINE<br/>Maju 200 ms + Tank Pivot KANAN Kunci Garis<br/>bypassSemuaSensorUS() -> US_MODE_BYPASS_SEMUA"]
    RJ2 --> LF3

    LF3 -->|"tahapMisi == 3 & 3 Sensor Hitam (Simpang T #3)"| T3["ST_TAHAP3_BELOK_KANAN:<br/>Rem 60ms + Stop 80ms (Tanpa Maju Kelewat)<br/>Sapuan Putar Kanan s/d >180° Cari & Kunci Garis Hitam<br/>tahapMisi = 4"]
    T3 --> LF3

    LF3 -->|"tahapMisi >= 4 & 3 Sensor Hitam (Garis Tebal #4)"| FIN(["ST_FINISH_STOP:<br/>Rem Aktif 85 ms -> Motor STOP Penuh -> Misi Selesai"])
```

### 5.2 Flowchart Sub-Sistem Pure Wall Following (Overdamped PD + Corner-Hinge)

```mermaid
flowchart TD
    ENTER(["Masuk Mode Wall (Fase 1: Kiri / Fase 2: Kanan)"]) --> INITW["modeSensorUS = US_MODE_SEMUA_AKTIF<br/>tWallLineAktifMulai = now + 2000 ms (Mute Garis 2d)"]
    INITW --> SUP{"Supervisor Garis:<br/>Sudah >= 2 Detik &<br/>TCRT5000 Kena Garis?"}
    SUP -->|"Ya"| REJOIN(["ST_UWALL_REJOIN_LINE:<br/>Advance 200ms -> Stop -> Tank Pivot Pelan<br/>(Kiri di Fase 1 / Kanan di Fase 2) -> bypassSemuaSensorUS()"])

    SUP -->|"Belum"| TURNOUT["ST_UWALL_TURN_OUT:<br/>Berhenti -> Front-Swing Pelan Keluar<br/>s/d US Depan Lega (>34 cm, 3 sampel + 100ms)"]
    TURNOUT -->|"Stuck >= 1450 ms"| BACKOFF["ST_UWALL_FRONT_BACKOFF:<br/>Mundur Ruang 260 ms -> Ulang Swing"]
    BACKOFF --> TURNOUT

    TURNOUT -->|"Depan Lega & US Samping Detect"| FOLLOW["ST_UWALL_FOLLOW_PID:<br/>Overdamped PD Koridor 11-13 cm (Target 12 cm)<br/>Hard Evade <7cm | Soft Repel <8.5cm | Guard Lawan <9cm"]
    TURNOUT -->|"Depan Lega & US Samping Belum Detect"| SEEK["ST_UWALL_ACQUIRE (Straight Seek):<br/>Maju Lurus Tenang (Anti-Melingkar)<br/>s/d US Samping Detect / Garis Ketemu"]

    SEEK -->|"US Samping Detect Stabil"| FOLLOW
    SEEK -->|"US Depan Terhalang"| TURNOUT
    FOLLOW -->|"US Depan Terhalang"| TURNOUT
    FOLLOW -->|"US Samping Lepas > 24 cm (2x)<br/>(Bukan Specular Drop)"| CLEAR["ST_UWALL_CORNER_CLEAR:<br/>Short Corner-Step 240 ms<br/>(Bawa Poros Roda Lewati Bibir Sudut)"]
    CLEAR --> WRAP["ST_UWALL_CORNER_WRAP:<br/>Berhenti -> Front-Swing Pelan ke Arah Dinding<br/>s/d US Samping <= 18 cm atau Lewat Titik Valley"]
    WRAP -->|"Dinding Baru Terkunci"| FOLLOW
    WRAP -->|"Batas ~95° Tanpa Dinding Baru"| SEEK
    FOLLOW & SEEK & CLEAR & WRAP -.->|"Setiap Siklus Cek Garis"| SUP
```

---

## 6. Algoritma, Arsitektur Modul, dan Penjelasan Kode

### 6.1 Struktur Modular Kode Sumber Firmware

Seluruh program dipecah secara rapi ke dalam modul-modul terpisah di direktori `firmware/robot_challenge_pid/` agar mudah dipelihara dan di-debug:

| Nama File | Tanggung Jawab Modul |
| :--- | :--- |
| `robot_challenge_pid.ino` | Titik masuk `setup()` & `loop()` non-blocking: orkestrasi Serial CLI, WiFi Portal, Manual Override, FSM Misi, dan pembacaan sensor idle. |
| `config.h` | Konstanta perangkat keras (pin GPIO), geometri sensor 7-Zona, parameter default Line PD, Pure Wall PD, timing manuver, WiFi, & NVS. |
| `robot_state.h` / `.cpp` | Definisi `enum StateMisi`, `ZonaGaris`, `ModeSensorUS`, serta seluruh variabel global konfigurasi dan telemetri *runtime*. |
| `sensors.h` / `.cpp` | Pembacaan ADC 8× *oversampling*, normalisasi kalibrasi garis, deteksi `semuaSensorHitam()`, filter `Median-3` + `EMA` + *Blind-Spot Guard* ultrasonik, dan gerbang `ModeSensorUS`. |
| `motor_driver.h` / `.cpp` | Abstraksi H-Bridge L298N: PWM LEDC, `TRIM` keseimbangan roda, *deadtime* balik arah, *kick-start* anti-macet, *active brake*, `putarSwingWall()`, `putarPivotWallPelan()`, dan slew-rate `setMotorWallHalus()`. |
| `line_follower.h` / `.cpp` | Mesin **Observer Topologis 7-Zona**, *Priority-Bias* pertigaan, *Counter-Steer PD*, *Early Lead-Sensor Brake*, *Adaptive Auto-Trim*, dan deteksi 4 tahap garis horizontal. |
| `wall_follower.h` / `.cpp` | Kontroler **Pure Overdamped PD Wall Follower** ($12\text{ cm}$), estimasi kemiringan bodi `rateWallFilt`, *Hard Evade*, *Soft Repel*, & *Opposite-Side Guard*. |
| `mission_fsm.h` / `.cpp` | Mesin Negara Misi Utama (`jalankanMisi`): transisi 4 Tahap, manuver Wall reaktif, mute garis 2 detik, siklus `ModeSensorUS`, mode manual, kalibrasi 6 detik, & `resetMisiPenuh()`. |
| `storage_nvs.h` / `.cpp` | Penyimpanan permanen Flash ESP32 (`Preferences`), manajemen 3 slot `Profil A/B/C`, reset pabrik, serta migrasi parameter otomatis lintas versi (`wpid_v5`, `junc_v6`). |
| `wifi_portal.h` / `.cpp` | Server HTTP asinkron/non-blocking (`/status`, `/config`, `/set`, `/cmd`, `/profile`, `/manual`, `/wifi`, `/mission`). |
| `web_ui.h` | Aplikasi *Single-Page Web Dashboard* (HTML5 + CSS + Vanilla JS) tersimpan di `PROGMEM` Flash. |
| `tuning_test.h` / `.cpp` | Rutin uji parsial terukur dari Tab 3 (uji `Front-Swing`, uji sudut $90^\circ$, uji jarak depan, siaga 3-sensor). |
| `mission_editor.h` / `.cpp` | Eksekutor langkah misi kustom yang dapat disusun pengguna dari tab Editor Misi Web UI. |
| `advanced_tuning.h` / `.cpp` | Parameter lanjutan terstruktur (`tandaKonfirmasi`, `finishKonfirmasi`, `tandaMundurPwm`, `manualRamp`). |
| `serial_cli.h` / `.cpp` | Antarmuka perintah cepat dan telemetri *live debug* melalui USB Serial Monitor (`115200 baud`). |

---

### 6.2 Pemrosesan Sinyal Sensor Garis & Ultrasonik (`sensors.cpp` & `sensors.h`)

#### A. Normalisasi Kalibrasi Garis & Deadband Lantai Putih
Setiap pembacaan kanal ADC 12-bit (`0..4095`) dirata-ratakan sebanyak 8 sampel (*oversampling*) untuk meredam derau listrik PWM motor, lalu dinormalisasi terhadap rentang kalibrasi putih ($W_i = \text{calW}[i]$) dan hitam ($B_i = \text{calB}[i]$) dengan *deadband* lantai putih $\delta = 0{,}14$:

$$d_i = \text{clip}\left(\frac{\text{ADC}_i - W_i}{B_i - W_i},\ 0,\ 1\right), \qquad g_i = \begin{cases} 0, & d_i \le 0{,}14 \\ \dfrac{d_i - 0{,}14}{1 - 0{,}14}, & d_i > 0{,}14 \end{cases}$$

Dengan transformasi ini, bayangan ringan atau sambungan spanduk putih ($d_i \le 14\%$) selalu menghasilkan $g_i = 0{,}00$, sedangkan garis hitam pekat menghasilkan $g_i \to 1{,}00$.

#### B. Deteksi Garis Hitam Horizontal Tahan Kilap Lakban (`semuaSensorHitam`)
Karena jarak fisik antara sensor Kiri `A` ($-2{,}90\text{ cm}$) dan sensor Kanan `C` ($+2{,}80\text{ cm}$) adalah **$5{,}70\text{ cm}$**—jauh lebih lebar dari garis lurus biasa ($2{,}0\text{ cm}$)—maka garis lurus atau tikungan biasa tidak mungkin menggelapkan ketiga sensor secara serentak. Untuk mengatasi pantulan cahaya (*specular glare*) pada lakban hitam tebal yang mengkilap, digunakan syarat ganda yang aman:

```cpp
inline bool semuaSensorHitam(const float g[3]) {
  const bool penuhSerentak =
      (g[0] >= 0.42f) && (g[1] >= 0.45f) && (g[2] >= 0.42f);
  const bool miringSerentak =
      (g[0] >= 0.35f) && (g[1] >= 0.45f) && (g[2] >= 0.35f) &&
      ((g[0] + g[1] + g[2]) >= 1.35f);
  return penuhSerentak || miringSerentak;
}
```

Deteksi horizontal ini baru diizinkan (*armed*) setelah robot melaju stabil di garis lurus minimal `CROSSBAR_ARM_MS = 60 ms` dan dikonfirmasi selama `tandaKonfirmasi = 35 ms` sambil otomatis menurunkan kecepatan (*pre-slowdown*) agar tidak kebablasan.

#### C. Filter Ultrasonik 3-Lapis & Gerbang `ModeSensorUS`
Sensor `HC-SR04` memiliki kelemahan klasik: ketika objek berada terlalu dekat ($<3\text{ cm}$) atau sangat miring, pulsa gema hilang sehingga `pulseIn()` mengalami *timeout* dan terbaca seolah-olah ruang kosong (`999 cm`). Firmware mengatasinya melalui fungsi `bacaJarakFilterSensor()`:
1. **Blind-Spot Guard (`pakaiBlindGuard = true`):** Jika pembacaan sebelumnya sangat dekat (`< 5.5 cm`) lalu tiba-tiba terjadi *timeout* (`>= 900 cm`), selama maksimal 2 siklus nilai ditahan pada **`2.0 cm`** (darurat dekat), bukan `999 cm`.
2. **Filter Median 3-Sampel (`median3`):** Membuang *spike* tunggal akibat pantulan silang akustik.
3. **Exponential Moving Average (EMA):** Menghaluskan jarak dengan bobot $d_{\text{smooth}} = 0{,}65\,d_{\text{median}} + 0{,}35\,d_{\text{prev}}$.
4. **Anti-Crosstalk $2{,}5\text{ ms}$ & Warm-Ping $40\text{ Hz}$:** Saat `modeSensorUS == US_MODE_DEPAN_SAJA`, hanya `TRIG_DEPAN` yang di-ping setiap `25 ms` (termasuk tetap menjaga buffer tetap *warm* saat tikungan, dengan syarat pemicu cepat `hitDepan >= 2` atau $\approx 50\text{ ms}$). Saat `US_MODE_BYPASS_SEMUA`, fungsi langsung keluar (`0 ping`, beban CPU $0\%$). Saat `US_MODE_SEMUA_AKTIF` (Mode Wall), ketiga sensor (`Depan`, `Kiri`, `Kanan`) di-ping berurutan dengan jeda peredam gema `2500 µs`.

---

### 6.3 Observer Topologis 7-Zona, Priority-Bias Pertigaan & Counter-Steer PD (`line_follower.cpp`)

Dengan hanya 3 sensor pada bentang $7{,}0\text{ cm}$ dan lebar garis $2{,}0\text{ cm}$, terdapat dua celah fisik selebar $1{,}6\text{ cm}$ (`A–B`) dan $1{,}5\text{ cm}$ (`B–C`) di mana garis hitam dapat berada tepat di tengah celah sehingga ketiga sensor membaca putih `[0, 0, 0]`.

#### A. Pemetaan 7 Zona Topologis
`hitungObserver7Zona()` melacak riwayat transisi zona sehingga kondisi `[0, 0, 0]` dapat dibedakan secara pasti antara **Celah Dalam** vs **Lepas Luar (Tikungan Tajam)**:

| Kode Zona | Nama Enum | Estimasi Posisi ($x$) | Kondisi Pemicu Topologis |
| :-: | :--- | :-: | :--- |
| **`-3`** | `ZONA_LEPAS_KIRI` | $-3{,}85\text{ cm}$ | Sensor `A` tersapu pekat ($\ge 55\%$) & cepat ($<130\text{ ms}$) lalu hilang ke kiri. |
| **`-2`** | `ZONA_SENSOR_A` | $-2{,}00 \text{ s/d } -2{,}95\text{ cm}$ | Sensor Kiri `A` aktif murni `[A, 0, 0]`. |
| **`-1`** | `ZONA_CELAH_AB` | $-1{,}45\text{ cm}$ | Ketiga sensor putih `[0, 0, 0]` sesaat setelah turun dari sisi kiri `B` atau meluncur masuk dari `A`. |
| **`0`** | `ZONA_TENGAH_B` | $-0{,}85 \text{ s/d } +0{,}85\text{ cm}$ | Sensor Tengah `B` aktif (`onB`), dilengkapi interpolasi kemiringan *skirt* pra-deadband (`mentah[2] - mentah[0]`). |
| **`+1`** | `ZONA_CELAH_BC` | $+1{,}40\text{ cm}$ | Ketiga sensor putih `[0, 0, 0]` sesaat setelah turun dari sisi kanan `B` atau meluncur masuk dari `C`. |
| **`+2`** | `ZONA_SENSOR_C` | $+1{,}95 \text{ s/d } +2{,}85\text{ cm}$ | Sensor Kanan `C` aktif murni `[0, 0, C]`. |
| **`+3`** | `ZONA_LEPAS_KANAN` | $+3{,}75\text{ cm}$ | Sensor `C` tersapu pekat ($\ge 55\%$) & cepat ($<130\text{ ms}$) lalu hilang ke kanan. |

#### B. Priority-Bias Pertigaan Awal (Tahap #1)
Ketika robot pada **Tahap `#1`** melaju menuju garis hitam tebal pertama dan melewati pertigaan cabang kiri (`onA && onB && !onC`), perhitungan centroid biasa akan menarik posisi garis ke $-1{,}4\text{ cm}$ dan membelokkan robot masuk ke cabang kiri sebelum waktunya. Kode mengatasinya secara elegan tanpa penghitung pertigaan yang rapuh:

```cpp
if (onA || onC) {
  float sumG = g[0] + g[1] + g[2];
  if (onA && !onC && tahapMisi == 1 && g[1] >= 0.30f) {
    // Pertigaan cabang kiri di Tahap #1: PRIORITAS LURUS menuju garis tebal #1
    posGarisCm = 0.0f;
  } else {
    posGarisCm = (POS_SENS_A_CM * g[0] + POS_SENS_C_CM * g[2]) / sumG;
  }
  zonaGaris = ZONA_TENGAH_B;
  return triggerEarlyBrake;
}
```

#### C. Counter-Steer PD, Early Lead-Sensor Brake & Adaptive Auto-Trim
1. **Counter-Steer PD:** Posisi garis ternormalisasi $e = x / 3{,}00$ difilter EMA, lalu dikombinasikan dengan turunan $\dot{e}$ serta pulsa pelurus sudut bodi (`counterSteerBias`) yang aktif tepat ketika garis masuk mantap ke puncak sensor `B` ($\ge 55\%\cdot\text{tengahMaks}$), mencegah *overshoot* melintasi garis.
2. **Early Lead-Sensor Braking:** Saat robot memutar tajam di `ZONA_LEPAS_KIRI/KANAN`, begitu sensor tepi terluar (`A` atau `C`) pertama kali menyentuh garis kembali ($2{,}9\text{ cm}$ sebelum garis mencapai tengah!), H-Bridge langsung memberikan rem aktif singkat ($65\%\times\text{REM\_MS}$) untuk memangkas momentum sudut putar.
3. **Adaptive Slow Auto-Trim (`autoTrimLine`):** Ketika robot berada lurus tenang di sensor `B`, integrator lambat (`AUTO_TRIM_KI = 0.045`, dibatasi $\pm 10\%$) mempelajari bias kemiringan roda *caster* atau ketimpangan motor secara otomatis sehingga jalan lurus tetap rata seperti rel.

---

### 6.4 Pure Wall Following: Overdamped PD $12\text{ cm}$ + Corner-Hinge (`wall_follower.cpp` & `mission_fsm.cpp`)

#### A. Prinsip Overdamped PD dengan Estimasi Laju Kemiringan (*Virtual Rear-Sensor*)
Karena robot hanya memiliki **1 sensor ultrasonik per sisi samping**, sudut orientasi bodi $\theta$ terhadap dinding diestimasi dari laju perubahan jarak samping terhadap waktu:

$$\dot{d}_{\text{raw}} = \text{clip}\left(\frac{d_{\text{side}}(t) - d_{\text{side}}(t - \Delta t)}{\Delta t},\ -40,\ +40\right), \qquad \dot{d}_{\text{filt}} = 0{,}45\,\dot{d}_{\text{raw}} + 0{,}55\,\dot{d}_{\text{filt,prev}}$$

- $\dot{d}_{\text{filt}} < 0 \Rightarrow$ hidung robot miring mendekati dinding.
- $\dot{d}_{\text{filt}} > 0 \Rightarrow$ hidung robot miring menjauhi dinding.
- $\dot{d}_{\text{filt}} \approx 0 \Rightarrow$ bodi robot **sejajar lurus ($0^\circ$)** dengan permukaan dinding.

Hukum kemudi Dual-Zone Overdamped PD bekerja pada target $d_{\text{sp}} = 12{,}0\text{ cm}$ (koridor lurus **$11{,}0\text{–}13{,}0\text{ cm}$**) dengan batas error $\pm 6{,}0\text{ cm}$ dan *deadband* $\pm 0{,}6\text{ cm}$:

$$e_w = \text{clip}(d_{\text{side}} - d_{\text{sp}},\ -6{,}0,\ +6{,}0), \qquad K_{p,\text{eff}} = \begin{cases} 0{,}25\,K_{p,w}, & 11{,}0 \le d_{\text{side}} \le 13{,}0 \\ K_{p,w}, & \text{di luar koridor} \end{cases}$$

$$u_{\text{wall}} = \text{clip}\left(K_{p,\text{eff}}\,e_w + K_{d,w}\,\dot{d}_{\text{filt}} + I_w,\ -28,\ +28\right)$$

Dengan $K_{p,w} = 2{,}20$ dan $K_{d,w} = 1{,}15$ (rasio redaman tinggi / *overdamped*), begitu robot masuk ke koridor $11\text{–}13\text{ cm}$, gaya belok proporsional mengecil menjadi seperempatnya sementara komponen derivatif $K_{d,w}\dot{d}_{\text{filt}}$ tetap bekerja $100\%$ meluruskan bodi hingga $\dot{d}_{\text{filt}} \to 0$. Hasilnya robot melaju lurus rata mengikuti kontur dinding tanpa menceng-menceng.

#### B. Lapisan Keselamatan Bertingkat & Anti-Melingkar
1. **Hard Evade (`< 7.0 cm`) & Soft Repel (`7.0–8.5 cm`):** Melindungi tabung fisik `HC-SR04` samping yang sedikit menonjol di tepi bumper kayu; otomatis melunak bila $\dot{d}_{\text{filt}} > 2{,}5\text{ cm/s}$ (bodi sudah menjauh).
2. **Specular Drop Guard & Evade Hold (`320 ms`):** Menolak deteksi sudut luar palsu apabila jarak sebelumnya sangat dekat (`< 9.5 cm`) lalu tiba-tiba hilang akibat pantulan miring gelombang ultrasonik.
3. **Opposite-Side Guard (`< 9.0 cm`):** Sensor ultrasonik sisi lawan mencegah koreksi yang dapat menyerempet penghalang di sisi seberang pada lorong sempit.
4. **Front-Swing Poros Rem Aktif (`putarSwingWall`) & Short Corner-Step (`240 ms`):**
   - Saat depan terhalang (`ST_UWALL_TURN_OUT`), robot berhenti penuh sejenak lalu mengunci roda belakang dalam dengan *active brake* sementara roda luar mengayun pelan (`wallSwingSpeed = 68 PWM`) sampai `US Depan` benar-benar lega ($>34\text{ cm}$ selama 3 sampel + $100\text{ ms}$), dilengkapi *Auto Back-Off* mundur ruang otomatis bila buntu.
   - Saat dinding samping habis di ujung sudut (`ST_UWALL_CORNER_CLEAR` $\rightarrow$ `ST_UWALL_CORNER_WRAP`), robot maju lurus pendek **`240 ms`** (seukuran jarak fisik sensor depan ke poros roda belakang kuning agar roda belakang tidak menyenggol bibir sudut), lalu melakukan *Front-Swing* pelan masuk hingga sensor samping mengunci permukaan dinding berikutnya (`<= 18 cm` atau melewati titik terdekat *valley*).
   - Apabila batas ayunan sudut ($\approx 95^\circ$) tercapai namun dinding baru tidak ada (`ST_UWALL_ACQUIRE`), robot **melaju lurus tenang** (*Straight Seek*, tidak berputar melingkar!) hingga menemukan dinding atau memotong garis hitam lintasan.

#### C. Aturan Mute Sensor Garis 2 Detik & Rejoin Pivot (`WALL_LINE_MUTE_MS = 2000 ms`)
Begitu `US Tengah` memicu masuk Mode Wall (baik pada Fase 1 maupun Fase 2), pembacaan keluar garis (`cekKetemuGarisWall`) **dimatikan penuh selama $2000\text{ ms}$** agar robot bebas berayun meninggalkan garis awal tanpa salah memicu keluar dini. Tepat setelah $2\text{ detik}$, sensor garis aktif kembali: begitu menyentuh garis hitam, robot masuk `ST_UWALL_REJOIN_LINE` (maju `200 ms` membawa poros roda kuning tepat ke atas garis $\rightarrow$ berhenti $\rightarrow$ *Tank Pivot* pelan ke **Kiri pada Fase 1** atau ke **Kanan pada Fase 2** hingga garis terkunci), lalu memanggil `bypassSemuaSensorUS()`.

---

### 6.5 Siklus Hidup Ultrasonik (`ModeSensorUS`) & Logika Misi 4-Tahap (`mission_fsm.cpp`)

#### A. Tabel Transisi `ModeSensorUS`
| Fase Perjalanan | Nilai `modeSensorUS` | Sensor US yang Di-Ping | Tujuan Desain |
| :--- | :--- | :--- | :--- |
| **START Awal (Tahap #1)** | `US_MODE_DEPAN_SAJA` (`F1`) | Hanya **US Tengah** ($40\text{ Hz}$) | Siaga mendeteksi Wall Fase 1 dengan beban loop minimal. |
| **Selama Wall Fase 1** | `US_MODE_SEMUA_AKTIF` (`F1`) | **Tengah + Kiri + Kanan** | Menyusur penuh Wall Fase 1 (Hindar Kiri / Susur Kanan). |
| **Pasca Wall #1 $\rightarrow$ Tahap #1 $\rightarrow$ Tahap #2** | `US_MODE_BYPASS_SEMUA` | **MATI TOTAL (0 Ping)** | Bebas mendekati & mendorong Kotak #1 dan Kotak #2 tanpa salah terdeteksi sebagai Wall! |
| **Selesai Putar $180^\circ$ (`ST_GENAP_PUTAR_180`)** | `US_MODE_DEPAN_SAJA` (`F2`) | Hanya **US Tengah** ($40\text{ Hz}$) | **Syarat tunggal re-aktivasi US** untuk mencari Wall Fase 2 di jalur pulang. |
| **Selama Wall Fase 2** | `US_MODE_SEMUA_AKTIF` (`F2`) | **Tengah + Kiri + Kanan** | Menyusur penuh Wall Fase 2 (Hindar Kanan / Susur Kiri / Rejoin Kanan). |
| **Pasca Wall #2 Menuju Finish (#4)** | `US_MODE_BYPASS_SEMUA` | **MATI TOTAL (0 Ping)** | Laju akhir menuju garis Finish bebas gangguan objek tepi arena. |

#### B. Eksekusi Detail Misi 4-Tahap Garis Hitam
1. **Tahap `#1` (Pertigaan Awal & Kotak #1):**
   - Lewat pertigaan cabang kiri dengan *Priority-Bias* lurus $\rightarrow$ 3 sensor mendeteksi garis tebal #1 $\rightarrow$ `ST_PUSH_KOTAK` mendorong kotak (`pushKotakMs = 120 ms` dengan tenaga konstan `POWER_PUSH_DEF = 0.36`) + rem `90 ms`.
   - Masuk `ST_TANDA_MUNDUR` (*Sensor-Driven*): robot mundur lurus dengan koreksi penstabil kecil, menunggu kedua sensor tepi lepas penuh dari garis hitam tebal (`mundurLepasGarisTebal`, putih $\ge 80\text{ ms}$), lalu begitu sensor kiri `A` menyentuh cabang kiri (`g[0] >= 0.22 && g[2] < 0.14`) langsung mengerem tepat di simpang (dengan batas *timeout* aman `2000 ms`).
   - Masuk `ST_GANJIL_CABANG_KIRI`: *Tank Pivot* kiri hingga mengunci garis cabang kiri, menaikkan `tahapMisi = 2` (status US tetap `BYPASS`).
2. **Tahap `#2` (Kotak #2 & Putar Balik $180^\circ$):**
   - Ketiga sensor mendeteksi garis tebal #2 $\rightarrow$ `ST_PUSH_KOTAK` $\rightarrow$ `ST_GENAP_MUNDUR_AMAN` (`220 ms` memberi ruang putar aman dari kotak) $\rightarrow$ `ST_GENAP_PUTAR_180` (putar di tempat dua-fase berbasis sensor garis ke arah kanan CW, mengaktifkan `aktifkanUsTengahFase2()`, dan menaikkan `tahapMisi = 3`).
3. **Tahap `#3` (Simpang T / Horizontal ke-3 — Sapuan Putar Kanan Cari Garis):**
   - Ketiga sensor mendeteksi garis horizontal/T ke-3 $\rightarrow$ masuk `ST_TAHAP3_BELOK_KANAN`:
   ```cpp
   // Langsung rem 60 ms + diam 80 ms (tanpa maju dulu agar tidak kelewat garis T),
   // lalu putar kanan menyapu hingga >180° sambil terus memantau ketiga sensor garis.
   putarTempat(+1);
   if (!cabangKeluarGaris) {
     if ((tTurn >= 100UL && g[0] < 0.12f && g[1] < 0.12f && g[2] < 0.12f) || tTurn >= 280UL)
       cabangKeluarGaris = true;
     break;
   }
   const bool ketemuGaris = (tTurn >= 180UL) &&
                            (g[1] >= TENGAH_ADA || g[2] >= 0.22f || (tTurn >= 420UL && g[0] >= 0.24f));
   ```
   - Dengan sapuan penuh hingga $>180^\circ$ berbasis sensor, meskipun posisi berhenti robot sedikit maju di atas simpang T, sensor tetap menangkap garis cabang kanan secara andal dan menaikkan `tahapMisi = 4`.
4. **Tahap `#4` (Garis Tebal Akhir — Finish Stop):**
   - Ketiga sensor mendeteksi garis hitam tebal ke-4 $\rightarrow$ masuk `ST_FINISH_STOP` (rem elektromagnetik `85 ms` lalu `stopR()` dan `robotAktif = false`).

---

### 6.6 Penggerak Motor Anti-Stall, Penyimpanan NVS, & Web UI (`motor_driver.cpp`, `storage_nvs.cpp`, `web_ui.h`)

- **Proteksi Brownout & Anti-Stall (`olahAntiMacetRoda`):** Saat roda harus berbalik arah dari maju ke mundur (atau sebaliknya), H-Bridge diberi jeda mati `REV_DEADTIME_MS = 10 ms` (`PWM = 0`) agar tidak terjadi lonjakan arus balik yang me-*reset* ESP32. Sebaliknya, saat roda mulai bergerak dari kondisi diam (`prevDir == 0`), diberikan pulsa `PWM_KICK_START = 92` selama `20 ms` untuk memecah gesekan statis gearbox kuning tanpa menimbulkan efek menyentak saat berjalan.
- **Keseimbangan Roda (`BALANS`):** Menghitung faktor `TRIM_KIRI` dan `TRIM_KANAN` secara proporsional untuk mengkompensasi perbedaan RPM alami antara motor DC kiri dan kanan.
- **Dashboard Web UI & Reset Misi Penuh:** Menyajikan bar visual ketiga sensor garis, indikator aktif 7-Zona, ketiga bar jarak ultrasonik, **badge live `US: TENGAH (F1/F2)` / `US: BYPASS OFF` / `US: 3-US WALL`**, pemilih langsung **Tahap Awal START (`#1`, `#2`, `#3`, `#4`) + `🔒 Kunci Tahap`**, tombol **`↺ Ulang Misi (0)`** yang mereset tuntas seluruh flag, filter US, PID, dan tahap kembali ke `#1`, serta **3 Slot Profil Eksperimen (`A/B/C`)** di Flash NVS.

---

## 7. Hasil

### 7.1 Hasil Kompilasi & Penggunaan Memori ESP32

Berdasarkan kompilasi final menggunakan `arduino-cli` dengan skema partisi kustom (`--warnings default`):
- **Status Kompilasi:** Sukses (`Exit Code 0`, **`0 Error`**, **`0 Warning`**).
- ** Ukuran Program Flash (*Sketch*):** `1.136.347 bytes` (**`6%`** dari kapasitas ruang aplikasi partisi `16.777.216 bytes`).
- **Penggunaan RAM Dinamis Global:** `55.124 bytes` (**`16%`** dari `327.680 bytes`, menyisakan `272.556 bytes` RAM bebas untuk *stack* dan koneksi HTTP Web UI).

### 7.2 Ringkasan Hasil Pengujian Fungsional di Arena Fisik

| No | Skenario Uji Lintasan | Perilaku Aktual Robot di Arena | Status |
| :-: | :--- | :--- | :-: |
| 1 | **Jalan Lurus & Tikungan S / U** | Observer 7-Zona + *Early Brake* + *Auto-Trim* menjaga robot tetap mulus di atas garis $2\text{ cm}$ tanpa terlempar keluar tikungan tajam. | **Berhasil** |
| 2 | **Wall Fase 1 + Mute Garis 2d + Rejoin Kiri** | `US Tengah` mendeteksi rintangan $\rightarrow$ 3-US aktif & garis di-mute 2 detik $\rightarrow$ susur koridor $11\text{–}13\text{ cm}$ stabil tanpa menceng $\rightarrow$ ketemu garis hitam & pivot kiri kembali ke jalur. | **Berhasil** |
| 3 | **Bypass US Pasca Wall #1 & Pertigaan #1** | Badge berubah ke `US: BYPASS OFF`; robot melewati pertigaan cabang kiri dengan **tetap lurus** dan mendekati Kotak #1 tanpa salah memicu Mode Wall. | **Berhasil** |
| 4 | **Tahap #1 (Garis Tebal #1 $\rightarrow$ Dorong $\rightarrow$ Mundur $\rightarrow$ Kiri)** | Lakban hitam tebal terdeteksi serentak $\rightarrow$ kotak terdorong $\rightarrow$ mundur lurus berhenti tepat saat sensor kiri menangkap cabang $\rightarrow$ pivot kiri masuk cabang (`Tahap #2`). | **Berhasil** |
| 5 | **Tahap #2 (Garis Tebal #2 $\rightarrow$ Putar $180^\circ$ $\rightarrow$ Re-aktivasi US)** | Setelah dorong & mundur aman, robot berputar $180^\circ$ mengunci jalur pulang dan mengaktifkan kembali **`US: TENGAH (F2)`** (`Tahap #3`). | **Berhasil** |
| 6 | **Wall Fase 2 (Belok Kanan $\rightarrow$ Susur Kiri $\rightarrow$ Rejoin Kanan)** | `US Tengah` ($40\text{ Hz}$, `hit >= 2`) responsif menangkap Wall Fase 2 pasca tikungan $\rightarrow$ belok kanan $\rightarrow$ susur US kiri $\rightarrow$ ketemu garis hitam & pivot kanan. | **Berhasil** |
| 7 | **Tahap #3 (Simpang T $\rightarrow$ Sapuan Putar Kanan Cari Garis)** | Ketiga sensor mendeteksi simpang #3 $\rightarrow$ langsung rem tanpa kelewat $\rightarrow$ sapuan putar kanan menangkap garis cabang kanan secara konsisten (`Tahap #4`). | **Berhasil** |
| 8 | **Tahap #4 (Finish) & Fitur Reset Misi (`↺ Ulang Misi`)** | Berhenti penuh tepat di garis hitam tebal #4; tombol Reset Misi mengembalikan seluruh counter, filter US, dan tahap kembali ke `#1` secara instan. | **Berhasil** |

---

## 8. Kesimpulan

1. **Observer Topologis 7-Zona** berhasil melampaui batas resolusi fisik 3 sensor garis `TCRT5000` dengan membedakan celah buta internal ($1{,}6\text{ cm}$) dari kondisi keluar jalur eksternal, sehingga pelacakan garis lurus maupun tikungan ekstrem berjalan stabil tanpa osilasi.
2. **Pure Wall Following berbasis Dual-Zone Overdamped PD ($K_p=2{,}20,\ K_d=1{,}15$ pada koridor $11\text{–}13\text{ cm}$)** terbukti mampu menjaga bodi panjang 2WD tetap sejajar dengan permukaan dinding hanya menggunakan 1 sensor ultrasonik per sisi melalui pemanfaatan laju perubahan jarak ($\dot{d}_{\text{filt}}$) sebagai *virtual rear-sensor*, dikombinasikan dengan *Short Corner-Step* (`240 ms`), *Front-Swing* pelan, dan *Straight Seek* anti-melingkar.
3. **Arsitektur Siklus Hidup Ultrasonik (`ModeSensorUS`)** menyelesaikan konflik klasik antara penghindaran dinding dan pendorongan objek misi: mematikan seluruh ping ultrasonik (*bypass*) pasca Wall Fase 1 dan hanya menyalakan kembali `US Tengah` tepat setelah manuver Putar $180^\circ$ menjamin kotak dorong #1 dan #2 tidak pernah salah dikenali sebagai dinding.
4. **Sistem Misi 4-Tahap** dengan *Priority-Bias* lurus di pertigaan Tahap #1, mundur pencari cabang berbasis sensor, serta sapuan putar kanan pencari garis hingga $>180^\circ$ di Tahap #3 memberikan toleransi tinggi terhadap variasi momentum dan posisi berhenti robot di lintasan nyata.
5. **Integrasi Dashboard Web UI Real-Time & Profil NVS** mempercepat proses tuning lapangan secara signifikan serta memudahkan pengujian per tahap (`#1` s/d `#4`) tanpa harus mengulang dari titik awal.

---

## 9. Saran

1. **Kompensasi Otomatis Tegangan Baterai (*Battery Voltage Feedforward*):** Karena penggerak menggunakan motor DC open-loop tanpa encoder, lonjakan tegangan baterai sesaat setelah pengisian penuh ($\approx +15\text{–}20\%$) meningkatkan kecepatan translasi dan kecepatan sudut putar. Menambahkan 2 buah resistor pembagi tegangan dari kutub positif baterai ke satu pin `ADC1` ESP32 akan memungkinkan firmware menurunkan skala PWM secara otomatis ($PWM_{\text{kompensasi}} = PWM \times V_{\text{ref}} / V_{\text{bat}}$) sehingga performa robot identik baik saat baterai penuh maupun saat mulai melemah.
2. **Penambahan *Debounced Auto-Save* NVS pada Web UI:** Menambahkan penyimpanan otomatis ke Flash NVS dengan jeda tenang (*debounce*) $3\text{–}5\text{ detik}$ setelah perubahan slider terakhir di Web UI (saat robot berstatus `STOP`) agar hasil tuning lapangan tidak hilang ketika saklar daya dimatikan untuk pengisian baterai tanpa menekan tombol Simpan.
3. **Penambahan Encoder Roda Optis atau IMU Murah (`MPU6050`):** Apabila di tahap pengembangan berikutnya anggaran komponen memungkinkan, penambahan *gyroscope* sumbu-$Z$ (`MPU6050` via I2C) akan membuat sudut putar $90^\circ$ dan $180^\circ$ serta pelurusan jalan lurus presisi hingga $<2^\circ$ tanpa dipengaruhi kelicinan permukaan spanduk maupun fluktuasi tegangan baterai.
4. **Pemasangan Pembagi Tegangan pada Pin `ECHO` & Tudung Pelindung Cahaya `TCRT5000`:** Menambahkan *shroud*/pelindung samping kecil di sekitar mata sensor `TCRT5000` akan semakin menstabilkan pembacaan analog terhadap perubahan lampu ruangan atau pantulan silau lakban hitam.
