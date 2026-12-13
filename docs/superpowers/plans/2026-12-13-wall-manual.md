# Wall Manual Tuning Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal** — Bantu pengguna mengoreksi manuver dari hasil ukur manual dan melihat penurunan performa.

**Architecture** — Dashboard menghitung saran dan menyimpan acuan per robot di browser. Portal memeriksa STOP serta versi setelan sebelum menerapkan satu perubahan ke RAM.

**Tech Stack** — C++ Arduino ESP32, HTML, JavaScript bawaan, Node dan Chromium untuk simulasi.

**Spec** — [Rancangan yang disetujui](../specs/2026-12-13-wall-manual-design.md)

## Global Constraints

Gunakan cabang lokal `feat/wall-manual-tuning` dan push ke fork TerraSurya. Pengujian hanya lewat browser simulasi dan pemeriksaan statis. Pertahankan kendali STOP, D-pad dan simpan profil eksplisit.

## Review Focus

- Arah belokan kedua dan ketiga mengikuti kebalikan arah keluar.
- Hasil lama gugur setelah setelan berubah atau robot berganti sesi.
- Nilai terlalu kecil atau batas slider tidak boleh melampaui koreksi 10%.
- Pengukuran tidak konsisten dan penyimpanan browser gagal harus terlihat.
- Kembali ke halaman tersembunyi tidak menggandakan polling atau menunda STOP.

## Task 1 — Saran dan penerapan

File `firmware/robot_challenge_pid/web_ui.h` dan `firmware/robot_challenge_pid/wifi_portal.cpp`. Tes lokal sementara di `/tmp/wall-manual-check.cjs`.

- [ ] Simulasikan dashboard dengan `node /tmp/wall-manual-check.cjs correction`. Awalnya panel belum ada. Periksa `assert.equal(next(1000,30,20),1100)`, nilai nol ditolak, arah keluar kiri memetakan fase 2 dan 3 ke `wcr`.
- [ ] Perluas `handleConfig()` dengan faktor, identitas robot dan sesi. Periksa revisi serta STOP ketika menerapkan dan mengurungkan lewat POST. Tolak konflik dengan pesan dan muat ulang konfigurasi.
- [ ] Hitung saran satu parameter berdasarkan target dan aktual, batasi ±10% dan rentang slider. Tampilkan ambang dasar dan AUTO. Tampilkan faktor arah, kaitannya dengan fase lain dan tombol urungkan.
- [ ] Jalankan ulang tes termasuk penolakan revisi, START, serta pergantian sesi. Commit setelah lulus.

## Task 2 — Cek tenaga

Di `firmware/robot_challenge_pid/web_ui.h`, gunakan identitas robot dan setelan dari langkah 1.

- [ ] Jalankan `node /tmp/wall-manual-check.cjs performance`. Harapkan gagal sebelum ada panel. Uji median dengan `assert.equal(median([39,41,40]),40)` dan penurunan 40 ke 34 cm menghasilkan peringatan.
- [ ] Validasi tiga jarak uji satu detik, sebaran ≤15% median dan kesamaan PWM, balans serta faktor minimum. Simpan acuan per robot lewat localStorage. Jelaskan cara mengukur dan arti peringatan.
- [ ] Uji ulang penyimpanan terblokir, data tidak valid, penggantian acuan dan perubahan PWM. Commit setelah lulus.

## Task 3 — Lalu lintas dashboard

Di `firmware/robot_challenge_pid/web_ui.h`, gunakan `pollLoop()`, `loadRunHistory()` dan status gerak yang sudah ada.

- [ ] Jalankan `node /tmp/wall-manual-check.cjs polling`. Uji `assert.equal(hiddenRequests,0)` dan satu loop setelah tab aktif kembali.
- [ ] Targetkan interval 1,2 detik saat STOP di luar pemantauan sensor, 320 ms saat aktif. Ambil riwayat saat tab dibuka, saat bergerak secara terbatas dan setelah selesai.
- [ ] Uji kembali STOP dan D-pad, cek tampilan seluler, jalankan `git diff --check` lalu commit. Verifikasi SHA setelah push cabang ke fork.
