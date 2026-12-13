#ifndef WEB_UI_H
#define WEB_UI_H

#include <Arduino.h>

const char PAGE_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="id"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>Robot Challenge Studio</title>
<style>
  :root{--bg:#0f1116;--sf:#171a21;--sf2:#1f242f;--bd:#2a303d;--tx:#f3f4f6;--mt:#94a3b8;--ac:#3b82f6;--ok:#22c55e;--no:#ef4444;--wn:#f59e0b}
  *{box-sizing:border-box;font-family:system-ui,-apple-system,sans-serif;-webkit-tap-highlight-color:transparent}
  body{margin:0;padding:12px;background:var(--bg);color:var(--tx);font-size:13px}
  .wrap{max-width:460px;margin:0 auto;display:flex;flex-direction:column;gap:9px;padding-bottom:28px}
  .hd{display:flex;justify-content:space-between;align-items:center;gap:8px;padding-bottom:9px;border-bottom:1px solid var(--bd)}
  .title{display:flex;align-items:center;gap:6px;font-weight:700;font-size:15px}
  .dot{width:9px;height:9px;border-radius:50%;background:var(--no)}
  .dot.on{background:var(--ok)}
  .pill{font-size:11px;font-weight:700;padding:2px 8px;border-radius:999px;background:var(--sf);border:1px solid var(--bd);color:var(--ac)}
  .pill.sig{color:var(--ok)}
  .mono{font-family:ui-monospace,SFMono-Regular,monospace;font-variant-numeric:tabular-nums}
  .sub{font-size:11.5px;color:var(--mt);margin-top:2px;line-height:1.4}
  .sub b{color:var(--tx)}
  .opt-note{background:var(--bg);border-left:3px solid var(--ac);border-radius:0 7px 7px 0;padding:6px 8px;margin-top:6px;font-size:11.2px;color:var(--mt);line-height:1.45}
  .opt-note b{color:var(--tx)}
  .opt-note.ok{border-left-color:var(--ok)}
  .opt-note.wn{border-left-color:var(--wn)}
  .btn-run{border:0;border-radius:9px;padding:10px 16px;font-size:13px;font-weight:700;color:#fff;cursor:pointer;background:var(--ok);min-width:84px}
  .btn-run.stop{background:var(--no)}
  .btn-run:disabled,.btn:disabled{opacity:.5;cursor:not-allowed}
  .grid2{display:grid;grid-template-columns:1fr 1fr;gap:8px}
  .grid3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:7px}
  .card{background:var(--sf);border:1px solid var(--bd);border-radius:10px;padding:10px 11px}
  .row{display:flex;justify-content:space-between;align-items:center;gap:6px}
  .lbl{font-weight:600;font-size:12.5px}
  .val{font-weight:700;font-size:13px;color:var(--ac)}
  .bar-bg{height:7px;background:var(--bd);border-radius:99px;margin-top:6px;overflow:hidden;position:relative}
  .bar{height:100%;background:var(--ac);transition:width .1s}
  .bar.blk{background:var(--wn)}
  .bar.act{background:var(--ok)}
  .bar.rev{background:var(--no)}
  .tick{position:absolute;top:0;bottom:0;width:2px;background:#ffffff66;z-index:2}
  .map-tbl{width:100%;border-collapse:collapse;font-size:11px;margin-top:6px}
  .map-tbl th,.map-tbl td{padding:4px 6px;border-bottom:1px solid var(--bd);text-align:left}
  .map-tbl th{color:var(--mt);font-weight:600}
  .zrow{display:grid;grid-template-columns:repeat(7,1fr);gap:3px;margin-top:6px}
  .zcell{background:var(--bg);border:1px solid var(--bd);border-radius:5px;padding:3px 0;text-align:center;font-size:10px;color:var(--mt);font-weight:700}
  .zcell.on{background:var(--ac);border-color:var(--ac);color:#fff}
  .tabs{display:grid;grid-template-columns:repeat(4,1fr);background:var(--sf);border:1px solid var(--bd);border-radius:10px;padding:3px;gap:3px}
  .tab{border:0;background:transparent;color:var(--mt);padding:8px 2px;border-radius:7px;font-size:11.5px;font-weight:700;cursor:pointer}
  .tab.act{background:var(--ac);color:#fff}
  .ctrl{display:flex;flex-direction:column;gap:8px}
  .hide{display:none!important}
  .step{display:flex;align-items:center;gap:6px}
  .step button{width:30px;height:28px;border-radius:7px;border:1px solid var(--bd);background:var(--sf2);color:#fff;font-weight:700;font-size:15px;cursor:pointer}
  .step .run-test{width:auto;padding:0 8px;font-size:12px}
  .step span{min-width:44px;text-align:center;font-weight:700}
  input[type=range]{width:100%;margin:7px 0 2px;accent-color:var(--ac);height:5px}
  .btn{border:1px solid var(--bd);border-radius:8px;padding:9px 10px;background:var(--sf2);color:var(--tx);font-weight:600;font-size:12px;cursor:pointer}
  .btn.pri{background:var(--ac);border-color:var(--ac);color:#fff}
  .btn.wrn{background:var(--wn);border-color:var(--wn);color:#111;font-weight:700}
  .btn.no{border-color:#7f1d1d;color:#fca5a5}
  input[type=number],select{min-width:0;min-height:36px;padding:7px 8px;border:1px solid var(--bd);border-radius:7px;background:var(--sf2);color:var(--tx);color-scheme:dark}
  .wiz{display:grid;grid-template-columns:1fr 1fr;gap:7px}
  .chk{display:flex;align-items:flex-start;gap:8px;font-size:12px;margin-top:8px;cursor:pointer;line-height:1.35}
  .actbar{display:grid;grid-template-columns:1.3fr 1fr;gap:8px}
  .toast{position:fixed;bottom:14px;left:50%;transform:translateX(-50%);background:#1e293b;border:1px solid var(--ac);color:#fff;padding:7px 14px;border-radius:999px;font-size:12px;font-weight:600;opacity:0;pointer-events:none;transition:opacity .18s;z-index:50;white-space:nowrap}
  .toast.show{opacity:1}
  details{background:var(--sf);border:1px solid var(--bd);border-radius:10px;padding:9px 11px}
  summary{cursor:pointer;font-weight:700;font-size:12px;color:var(--wn);list-style:none;display:flex;justify-content:space-between;align-items:center}
  summary::-webkit-details-marker{display:none}
  .guide{margin:8px 0 0;padding-left:16px;color:var(--mt);font-size:12px;line-height:1.5}
  .guide b{color:var(--tx)}
  .dpad{display:grid;grid-template-columns:repeat(3,64px);gap:7px;justify-content:center;margin:8px 0}
  .gbtn{height:50px;border:1px solid var(--bd);background:var(--sf2);color:#fff;border-radius:10px;font-size:18px;font-weight:700;cursor:pointer;user-select:none;touch-action:none}
  .gbtn:active,.gbtn.on{background:var(--ac)}
  .info-btn{width:30px;height:30px;border-radius:50%;border:1px solid var(--ac);background:#1d4ed822;color:#93c5fd;font-weight:800;font-size:14px;cursor:pointer;display:inline-flex;align-items:center;justify-content:center;flex-shrink:0}
  .modal{position:fixed;inset:0;background:rgba(10,12,18,.88);z-index:80;display:none;align-items:center;justify-content:center;padding:14px}
  .modal.open{display:flex}
  .mbox{background:var(--sf);border:1px solid var(--bd);border-radius:14px;max-width:440px;width:100%;max-height:85vh;overflow-y:auto;padding:14px;display:flex;flex-direction:column;gap:10px}
  .mhd{display:flex;justify-content:space-between;align-items:center;padding-bottom:8px;border-bottom:1px solid var(--bd)}
  .msec{background:var(--bg);border:1px solid var(--bd);border-radius:9px;padding:9px 11px}
  .msec b{color:var(--tx)}
  .hd{position:sticky;top:0;z-index:4;background:var(--bg);padding:10px 0}
  .hd>div:first-child{min-width:0;flex:1}
  .hd .title{flex-wrap:wrap}
  .hd>div:last-child{flex-shrink:0}
  .row>.lbl{min-width:0;flex:1}
  .step{flex-shrink:0;gap:4px}
  .step .btn{width:auto;padding:0 6px;font-size:11px;white-space:nowrap}
  .step .run-test{padding:0 6px;font-size:11px}
  .mission-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(125px,1fr));gap:8px}
  .mission-grid[hidden]{display:none}
  .mission-grid label{display:grid;gap:4px}
  .mission-grid input,.mission-grid select{width:100%;min-height:36px}
  .advanced-fields{grid-template-columns:repeat(auto-fit,minmax(min(100%,240px),1fr));margin:10px 0}
  .advanced-field{padding:10px;border:1px solid var(--bd);border-radius:8px}
  .advanced-field .sub{margin:5px 0;line-height:1.45}
  .advanced-field label{font-weight:600}
  .mission-actions{display:flex;gap:6px;flex-wrap:wrap;margin-top:10px}
  .run-table{width:100%;border-collapse:collapse;text-align:left}
  .run-table td,.run-table th{padding:6px;border-bottom:1px solid var(--bd)}
  @media(max-width:390px){
    body{padding:8px}
    .hd{gap:5px;align-items:flex-start}
    .hd .title{gap:4px;font-size:13px}
    .hd>div:last-child{gap:4px!important}
    .info-btn{width:28px;height:28px}
    .btn-run{min-width:66px;padding:9px 8px;font-size:12px}
  }
</style></head><body><div class="wrap">

  <!-- HEADER STATUS & KONEKSI -->
  <div class="hd">
    <div>
      <div class="title">
        <span id="dot" class="dot"></span>Robot Challenge
        <span id="bSt" class="pill mono">SIAP</span>
        <span id="bSig" class="pill sig mono">-- ms</span>
      </div>
      <div class="sub mono">Kotak:#<b id="vHit">0</b>/2 · Wall:#<b id="vObs">0</b>/2 · Zona:<b id="vSub">Z0-TB</b> (<span id="vPos">0.00</span>cm)</div>
    </div>
    <div style="display:flex;align-items:center;gap:7px">
      <button class="info-btn" onclick="openInfo(true)" title="Panduan Tuning">i</button>
      <button id="btnRun" class="btn-run" onclick="toggleRun()">START</button>
      <button class="btn no" onclick="stopManual()">STOP</button>
    </div>
  </div>

  <!-- MAPPING KECEPATAN RODA KIRI & KANAN (TERPISAH & PRESISI) -->
  <div class="card" style="border-color:#3b82f655">
    <div class="row" style="margin-bottom:6px">
      <span class="lbl">⚙️ Mapping Kecepatan Roda (Skala 0–10 &amp; PWM)</span>
      <span id="wDiff" class="pill mono" style="font-size:10px">BERHENTI</span>
    </div>
    <div class="grid2">
      <div style="background:var(--bg);border:1px solid var(--bd);border-radius:8px;padding:8px">
        <div class="row"><span class="lbl">Roda Kiri</span><span id="wL_st" class="pill mono" style="font-size:10px">BERHENTI</span></div>
        <div class="row" style="margin-top:4px">
          <span id="wL_sc" class="val mono" style="font-size:18px">0.0</span>
          <span class="sub mono">PWM: <b id="pL">0</b></span>
        </div>
        <div class="bar-bg"><div id="wL_bar" class="bar" style="width:0%"></div></div>
      </div>
      <div style="background:var(--bg);border:1px solid var(--bd);border-radius:8px;padding:8px">
        <div class="row"><span class="lbl">Roda Kanan</span><span id="wR_st" class="pill mono" style="font-size:10px">BERHENTI</span></div>
        <div class="row" style="margin-top:4px">
          <span id="wR_sc" class="val mono" style="font-size:18px">0.0</span>
          <span class="sub mono">PWM: <b id="pR">0</b></span>
        </div>
        <div class="bar-bg"><div id="wR_bar" class="bar" style="width:0%"></div></div>
      </div>
    </div>
    <div class="row" style="margin-top:7px">
      <span class="sub"><b>Rekam Kondisi Jalan</b> (otomatis terisi saat robot jalan)</span>
      <button class="btn" style="padding:3px 8px;font-size:10.5px" onclick="resetSnap()">Reset</button>
    </div>
    <table class="map-tbl mono">
      <thead><tr><th>Kondisi</th><th>Kiri (0–10)</th><th>Kanan (0–10)</th><th>Keterangan</th></tr></thead>
      <tbody id="snapBody">
        <tr><td>Lurus</td><td>-</td><td>-</td><td>Belum terekam</td></tr>
        <tr><td>Tikung Kiri</td><td>-</td><td>-</td><td>Belum terekam</td></tr>
        <tr><td>Tikung Kanan</td><td>-</td><td>-</td><td>Belum terekam</td></tr>
        <tr><td>Cari / Hindar</td><td>-</td><td>-</td><td>Belum terekam</td></tr>
      </tbody>
    </table>
  </div>

  <!-- MAPPING SENSOR LINE FOLLOWER (SENSITIVITAS, MENTAH, ADC, 7-ZONA) -->
  <div class="grid3">
    <div class="card">
      <div class="row"><span class="lbl">Kiri (A)</span><span id="g0" class="val mono">0%</span></div>
      <div class="bar-bg"><div class="tick" style="left:12%" title="Ambang Aktif 12%"></div><div class="tick" style="left:58%" title="Pekat 58%"></div><div id="b0" class="bar" style="width:0%"></div></div>
      <div class="sub" id="t0" style="font-weight:700">PUTIH</div>
      <div class="sub mono" style="font-size:10px">Mentah:<b id="m0">0%</b> · ADC:<b id="a0">0</b></div>
      <div class="sub mono" style="font-size:9.5px" id="c0">W:- B:-</div>
    </div>
    <div class="card">
      <div class="row"><span class="lbl">Tengah (B)</span><span id="g1" class="val mono">0%</span></div>
      <div class="bar-bg"><div class="tick" style="left:14%" title="Ambang Aktif 14%"></div><div class="tick" style="left:58%" title="Pekat 58%"></div><div id="b1" class="bar" style="width:0%"></div></div>
      <div class="sub" id="t1" style="font-weight:700">PUTIH</div>
      <div class="sub mono" style="font-size:10px">Mentah:<b id="m1">0%</b> · ADC:<b id="a1">0</b></div>
      <div class="sub mono" style="font-size:9.5px" id="c1">W:- B:-</div>
    </div>
    <div class="card">
      <div class="row"><span class="lbl">Kanan (C)</span><span id="g2" class="val mono">0%</span></div>
      <div class="bar-bg"><div class="tick" style="left:12%" title="Ambang Aktif 12%"></div><div class="tick" style="left:58%" title="Pekat 58%"></div><div id="b2" class="bar" style="width:0%"></div></div>
      <div class="sub" id="t2" style="font-weight:700">PUTIH</div>
      <div class="sub mono" style="font-size:10px">Mentah:<b id="m2">0%</b> · ADC:<b id="a2">0</b></div>
      <div class="sub mono" style="font-size:9.5px" id="c2">W:- B:-</div>
    </div>
  </div>

  <!-- PETA POSISI GARIS 7-ZONA -->
  <div class="card" style="padding:8px 11px">
    <div class="row"><span class="lbl">Peta Posisi Garis 7-Zona</span><span class="sub mono">Deadband:14% | Aktif Sisi:12% Tengah:14%</span></div>
    <div class="zrow mono" id="zRow">
      <div class="zcell" data-z="-3">-3 LK</div>
      <div class="zcell" data-z="-2">-2 SA</div>
      <div class="zcell" data-z="-1">-1 CA</div>
      <div class="zcell on" data-z="0">0 TB</div>
      <div class="zcell" data-z="1">+1 CB</div>
      <div class="zcell" data-z="2">+2 SC</div>
      <div class="zcell" data-z="3">+3 RK</div>
    </div>
  </div>

  <!-- MAPPING SENSOR ULTRASONIK (SENSITIVITAS & HIT) -->
  <div class="grid2">
    <div class="card">
      <div class="row"><span class="lbl">Ultrasonik Depan</span><span id="vUD" class="val mono">-</span></div>
      <div class="bar-bg"><div id="uTick" class="tick" style="left:40%"></div><div id="uBar" class="bar" style="width:0%"></div></div>
      <div class="sub mono" style="font-size:10.5px;margin-top:4px">Mentah:<b id="vUDR">-</b> · Batas:<b id="vUB">20.0</b>cm</div>
      <div class="sub mono" style="font-size:10.5px">Hit:<b id="vUH">0</b>/3 · <b id="vUSt">AMAN</b></div>
    </div>
    <div class="card">
      <div class="row"><span class="lbl">Ultrasonik Kiri</span><span id="vUK" class="val mono" style="color:var(--mt)">BYPASS</span></div>
      <div class="sub" style="margin-top:6px">Sensor fisik kiri dinonaktifkan (bypass) agar tidak memblokir pembacaan.</div>
    </div>
  </div>

  <details>
    <summary style="color:var(--ac);font-weight:600">📖 Cara Membaca Mapping Sensor &amp; Roda (Klik untuk buka) <span>▾</span></summary>
    <ul class="guide">
      <li><b>Kecepatan Roda (Skala 0–10):</b> <b>0.0 = Berhenti total</b>, <b>3.0 &amp; 5.0 = Keduanya bergerak</b> (kiri lebih pelan, kanan lebih cepat), negatif = mundur. PWM asli (0–255) juga ditampilkan di sebelahnya.</li>
      <li><b>Sensor Garis (Kiri/Tengah/Kanan):</b> Angka besar = <b>Gelap Aktif (%)</b> setelah deadband. <b>Mentah (%)</b> = pembacaan sebelum deadband 14%. Garis putih di bar menandai ambang aktif (<b>12%/14%</b>) dan garis pekat (<b>58%</b>).</li>
      <li><b>Ultrasonik Depan:</b> Menampilkan jarak terfilter &amp; jarak mentah. Deteksi memicu hindar setelah <b>Hit = 3/3</b> di bawah batas efektif (atau darurat <b>&lt;13 cm</b> pada 2/3 hit).</li>
      <li><b>Kotak &amp; Wall (#0/2):</b> Penghitung kotak yang sudah didorong dan wall 30cm yang dilewati. Klik <b>↺ Ulang Misi (0)</b> untuk mengulang hitungan dari 0.</li>
    </ul>
  </details>

  <div class="row">
    <span id="msgBar" class="sub" style="color:var(--wn);flex:1">Menghubungkan ke ESP32...</span>
    <button class="btn" style="padding:5px 10px;font-size:11.5px" onclick="cmd('rmisi')">↺ Ulang Misi (0)</button>
  </div>

  <nav class="tabs" aria-label="Navigasi utama">
    <button id="navControl" class="tab" onclick="tab(8)">Kendali</button>
    <button id="navTuning" class="tab" onclick="tab(1)">Tuning</button>
    <button id="navMission" class="tab" onclick="tab(5)">Editor Misi</button>
    <button id="navProfiles" class="tab" onclick="tab(4)">Profil &amp; Riwayat</button>
  </nav>
  <div class="tabs">
    <button id="tb1" class="tab" onclick="tab(1)">Awal &amp; Lurus</button>
    <button id="tb2" class="tab" onclick="tab(2)">Tikungan</button>
    <button id="tb3" class="tab" onclick="tab(3)">Tanda &amp; Wall</button>
    <button id="tb4" class="tab" onclick="tab(4)">Profil</button>
    <button id="tb6" class="tab" onclick="tab(6)">Riwayat Run</button>
    <button id="tb7" class="tab" onclick="tab(7)">Lanjutan</button>
  </div>

  <!-- TAB 1: WIZARD PERSIAPAN & LURUS STABIL -->
  <div id="pn1" class="ctrl">
    <div class="card" style="border-color:#3b82f655">
      <div class="lbl" style="margin-bottom:6px">🧭 Langkah Persiapan Wajib Sebelum Jalan</div>
      <div class="wiz">
        <button class="btn wrn" onclick="cmd('cal')">① Kalibrasi Garis (6d)</button>
        <button class="btn" onclick="cmd('teslurus')">② Tes Jalan Lurus (2d)</button>
      </div>
      <div class="opt-note wn">
        <b>① Kalibrasi Garis (6d):</b><br>
        • <b>📌 Dipakai ketika:</b> Baru menyalakan robot, pindah lokasi/cahaya lampu, atau ganti arena.<br>
        • <b>💡 Sebaiknya:</b> <b>Wajib dilakukan di awal!</b> Tekan lalu geser sensor depan bolak-balik di atas hitam &amp; putih selama 6 detik sampai Putih = <b>0%</b> dan Hitam = <b>&gt;80%</b>.<br><br>
        <b>② Tes Jalan Lurus (2d):</b><br>
        • <b>📌 Dipakai ketika:</b> Mobil di jalan lurus terasa selalu miring/condong ke satu sisi.<br>
        • <b>💡 Sebaiknya:</b> Taruh di lantai kosong tanpa garis lalu tekan. Jika serong kanan naikkan <b>Balans (+)</b>, jika serong kiri turunkan <b>Balans (-)</b>.
      </div>
    </div>

    <div class="card">
      <div class="row"><span class="lbl">Kecepatan Jalan</span><div class="step"><button onclick="step('pw',-0.01)">-</button><span id="l_pw" class="mono">0.30</span><button onclick="step('pw',0.01)">+</button></div></div>
      <input id="pw" type="range" min="0.20" max="0.55" step="0.01" oninput="sp('pw',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Baterai baru dicas penuh (mobil terlalu ngebut/bablas di tikungan) atau baterai mulai lemah (mobil terasa pelan/berat).<br>
        <b>💡 Sebaiknya:</b> Standar aman <b>0.30–0.36</b>. Turunkan ke <b>0.26–0.30</b> bila sering bablas di tikungan tajam; naikkan ke <b>0.38–0.44</b> hanya jika jalur sudah stabil.
      </div>
    </div>

    <div class="card">
      <div class="row"><span class="lbl">Keseimbangan Lurus (Balans)</span><div class="step"><button onclick="step('bal',-0.01)">-</button><span id="l_bal" class="mono">0.05</span><button onclick="step('bal',0.01)">+</button></div></div>
      <input id="bal" type="range" min="-0.25" max="0.25" step="0.01" oninput="sp('bal',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Saat diuji dengan tombol <b>② Tes Jalan Lurus</b> di lantai kosong, mobil melenceng sendiri ke kiri atau ke kanan.<br>
        <b>💡 Sebaiknya:</b> Jika serong ke <b>KANAN</b> naikkan <b>(+)</b> bertahap (+0.02); jika serong ke <b>KIRI</b> turunkan <b>(-)</b> sampai jalan lurus tanpa garis.
      </div>
    </div>

    <div class="card">
      <div class="row"><span class="lbl">Kekuatan Belok Garis (Kp)</span><div class="step"><button onclick="step('kp',-0.05)">-</button><span id="l_kp" class="mono">0.60</span><button onclick="step('kp',0.05)">+</button></div></div>
      <input id="kp" type="range" min="0.10" max="2.00" step="0.05" oninput="sp('kp',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Mobil mengayun/zigzag kiri-kanan di lurusan, atau kurang cepat berbelok saat garis bergeser ke sensor pinggir.<br>
        <b>💡 Sebaiknya:</b> Standar 7-Zona <b>0.55–0.60</b>. Turunkan ke <b>0.45–0.50</b> jika masih mengayun di lurusan; naikkan ke <b>0.70–0.85</b> jika kurang responsif di tikungan lengkung.
      </div>
    </div>

    <div class="card">
      <div class="row"><span class="lbl">Balas-Setir / Peredam Zigzag (Kd)</span><div class="step"><button onclick="step('kd',-0.05)">-</button><span id="l_kd" class="mono">1.05</span><button onclick="step('kd',0.05)">+</button></div></div>
      <input id="kd" type="range" min="0.00" max="2.50" step="0.05" oninput="sp('kd',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Mobil memantul kiri-kanan (sensor Kiri &harr; Kanan) setelah kembali ke Tengah, atau bodi bergetar halus.<br>
        <b>💡 Sebaiknya:</b> Standar 7-Zona <b>0.75–1.05</b>. Naikkan ke <b>1.15–1.35</b> jika masih memantul melewati garis tengah; turunkan jika setir terasa kaku/bergetar.
      </div>
    </div>

    <div class="card">
      <div class="row"><span class="lbl">Koreksi Dini Sensor Tengah (KT)</span><div class="step"><button onclick="step('kt',-0.05)">-</button><span id="l_kt" class="mono">0.45</span><button onclick="step('kt',0.05)">+</button></div></div>
      <input id="kt" type="range" min="0.00" max="1.00" step="0.05" oninput="sp('kt',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Garis masih di bawah sensor Tengah tetapi mulai bergeser ke celah kosong kiri/kanan (1,6 / 1,5 cm).<br>
        <b>💡 Sebaiknya:</b> Standar <b>0.45</b>. Turunkan ke <b>0.25–0.35</b> jika di lurusan masih terasa goyang; naikkan ke <b>0.55–0.65</b> agar posisi lebih cepat ditahan di tengah.
      </div>
      <label class="chk"><input type="checkbox" id="lr" checked onchange="sp('lr',this.checked?1:0)"> <span><b>Kunci Lurus Rata</b></span></label>
      <div class="opt-note ok">
        <b>📌 Dipakai ketika:</b> Menginginkan kedua roda berputar sama cepat saat mobil sudah tenang di tengah garis B.<br>
        <b>💡 Sebaiknya:</b> <b>Selalu centang (ON)</b> agar jalan lurus tidak terganggu koreksi kecil.
      </div>
      <label class="chk"><input type="checkbox" id="mt" checked onchange="sp('mt',this.checked?1:0)"> <span><b>Poros Sensor Tengah</b></span></label>
      <div class="opt-note ok">
        <b>📌 Dipakai ketika:</b> Ingin mengoreksi posisi lebih dini sebelum garis jatuh ke celah kosong antar sensor.<br>
        <b>💡 Sebaiknya:</b> <b>Selalu centang (ON)</b> untuk menjaga garis tetap di tengah sensor B.
      </div>
    </div>
  </div>

  <!-- TAB 2: TIKUNGAN & REM PENAHAN -->
  <div id="pn2" class="ctrl hide">
    <div class="card">
      <div class="row"><span class="lbl">Kecepatan Roda Luar Tikungan</span><div class="step"><button onclick="step('lu',-0.05)">-</button><span id="l_lu" class="mono">0.85</span><button onclick="step('lu',0.05)">+</button></div></div>
      <input id="lu" type="range" min="0.40" max="1.40" step="0.05" oninput="sp('lu',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Mobil melebar/meluncur terlalu kencang di tikungan tajam, atau terlalu lambat berputar di belokan 90°.<br>
        <b>💡 Sebaiknya:</b> Standar <b>0.85</b>. Turunkan ke <b>0.65–0.75</b> bila terlalu liar/bablas; naikkan ke <b>0.95–1.10</b> bila lambat berbelok.
      </div>
    </div>

    <div class="card">
      <div class="row"><span class="lbl">Tarikan Mundur Roda Dalam</span><div class="step"><button onclick="step('dl',-0.05)">-</button><span id="l_dl" class="mono">0.00</span><button onclick="step('dl',0.05)">+</button></div></div>
      <input id="dl" type="range" min="0.00" max="1.00" step="0.05" oninput="sp('dl',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Belokan U atau tikungan tajam masih terlalu lebar saat roda dalam hanya diam (`0.00`).<br>
        <b>💡 Sebaiknya:</b> Standar <b>0.00</b>. Naikkan ke <b>0.10–0.25</b> hanya jika belokan U kurang patah dan butuh putaran di tempat.
      </div>
    </div>

    <div class="card">
      <div class="row"><span class="lbl">Lama Rem Penahan Keluar Tikung (ms)</span><div class="step"><button onclick="step('rm',-10)">-</button><span id="l_rm" class="mono">80</span><button onclick="step('rm',10)">+</button></div></div>
      <input id="rm" type="range" min="0" max="240" step="10" oninput="sp('rm',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Keluar dari tikungan tajam bodi mobil masih kelewat jauh/goyang karena sisa putaran.<br>
        <b>💡 Sebaiknya:</b> Standar <b>80 ms</b>. Naikkan ke <b>100–130 ms</b> bila keluar tikungan kebablasan; turunkan ke <b>40–60 ms</b> bila rem terasa terlalu kasar.
      </div>
    </div>

    <div class="card">
      <div class="row"><span class="lbl">Faktor Tenaga Awal Roda Kanan</span><div class="step"><button onclick="step('mkf',-0.05)">-</button><span id="l_mkf" class="mono">1.00</span><button onclick="step('mkf',0.05)">+</button></div></div>
      <input id="mkf" type="range" min="0.60" max="1.40" step="0.05" oninput="sp('mkf',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Roda kanan sering macet/tidak berputar saat berjalan pelan atau saat baterai melemah.<br>
        <b>💡 Sebaiknya:</b> Biarkan <b>1.00</b> jika normal; naikkan ke <b>1.10–1.20</b> bila roda kanan terasa lebih berat dibanding roda kiri.
      </div>
    </div>
  </div>

  <!-- TAB 3: MISI KOTAK & WALL MERAH 30CM -->
  <div id="pn3" class="ctrl hide">
    <div class="card">
      <div class="lbl">Uji 3 Sensor Garis</div>
      <p class="sub">Saat STOP, pilih aksi lalu posisikan ketiga sensor di atas garis hitam dalam 30 detik. Robot menjalankan satu aksi lalu berhenti.</p>
      <div class="wiz">
        <button class="btn" onclick="cmd('uji_mundur')">Siaga Mundur</button>
        <button class="btn" onclick="cmd('uji_putar')">Siaga Putar Balik 180°</button>
      </div>
    </div>
    <div class="card">
      <div class="lbl" style="margin-bottom:6px;color:var(--wn)">🧱 Pengaturan Hindar Wall Merah (30 cm)</div>
      <div class="sub" style="margin-bottom:8px"><b>Belok keluar → Maju → Belok sejajar → Maju → Belok kembali ke garis</b>. Kedua roda tetap maju saat belok.</div>
      <p class="sub">Tekan Run saat STOP. Uji jarak memakai ambang dasar saat robot diam. Sudut adalah perkiraan dari durasi belok. Uji tiap sudut di lantai sebelum Tes Hindar penuh.</p>
      <label class="row"><span class="lbl">Arah keluar untuk uji sudut</span>
        <select id="wallDir"><option value="l">Kiri (Start)</option><option value="r">Kanan (Balik)</option></select>
      </label>
      <div class="row"><span class="lbl">Jarak Mulai Belok Depan (cm)</span><div class="step"><button onclick="step('bdp',-0.5)">-</button><span id="l_bdp" class="mono">20.0</span><button onclick="step('bdp',0.5)">+</button><button class="btn run-test" onclick="cmd('uji_bdp')" aria-label="Uji jarak mulai belok depan">Run</button></div></div>
      <input id="bdp" type="range" min="10" max="32" step="0.5" oninput="sp('bdp',this.value)">
      <div class="opt-note wn">
        <b>📌 Dipakai ketika:</b> Hidung robot menabrak atau menyerempet sudut depan wall 30x30cm karena telat belok, atau belok terlalu jauh (otomatis kompensasi kecepatan).<br>
        <b>💡 Sebaiknya:</b> Standar <b>20.0 cm</b>. Naikkan ke <b>21–24 cm</b> bila masih terlalu dekat dengan wall; turunkan ke <b>16–18 cm</b> bila terlalu cepat menghindar.
      </div>

      <div class="row" style="margin-top:8px"><span class="lbl">Sudut Belok 1: Keluar Arena (°)</span><div class="step"><button onclick="step('ws1',-5)">-</button><span id="l_ws1" class="mono">90</span><button onclick="step('ws1',5)">+</button><button class="btn run-test" onclick="cmd('uji_ws1')" aria-label="Uji sudut belok keluar arena">Run</button></div></div>
      <input id="ws1" type="range" min="30" max="135" step="5" oninput="sp('ws1',this.value)">

      <div class="row" style="margin-top:8px"><span class="lbl">Durasi Maju 1: Buka Jalur (ms)</span><div class="step"><button onclick="step('tout',-20)">-</button><span id="l_tout" class="mono">680</span><button onclick="step('tout',20)">+</button><button class="btn run-test" onclick="cmd('uji_tout')" aria-label="Uji durasi maju buka jalur">Run</button></div></div>
      <input id="tout" type="range" min="250" max="1500" step="10" oninput="sp('tout',this.value)">

      <div class="row" style="margin-top:8px"><span class="lbl">Sudut Belok 2: Sejajar Wall (°)</span><div class="step"><button onclick="step('ws2',-5)">-</button><span id="l_ws2" class="mono">90</span><button onclick="step('ws2',5)">+</button><button class="btn run-test" onclick="cmd('uji_ws2')" aria-label="Uji sudut belok sejajar Wall">Run</button></div></div>
      <input id="ws2" type="range" min="30" max="135" step="5" oninput="sp('ws2',this.value)">

      <div class="row" style="margin-top:8px"><span class="lbl">Durasi Maju 2: Lewati Wall 30cm (ms)</span><div class="step"><button onclick="step('tpas',-25)">-</button><span id="l_tpas" class="mono">1350</span><button onclick="step('tpas',25)">+</button><button class="btn run-test" onclick="cmd('uji_tpas')" aria-label="Uji durasi maju lewati Wall">Run</button></div></div>
      <input id="tpas" type="range" min="400" max="2200" step="25" oninput="sp('tpas',this.value)">

      <div class="row" style="margin-top:8px"><span class="lbl">Sudut Belok 3: Kembali Cari Garis (°)</span><div class="step"><button onclick="step('ws3',-5)">-</button><span id="l_ws3" class="mono">90</span><button onclick="step('ws3',5)">+</button><button class="btn run-test" onclick="cmd('uji_ws3')" aria-label="Uji sudut belok kembali cari garis">Run</button></div></div>
      <input id="ws3" type="range" min="30" max="135" step="5" oninput="sp('ws3',this.value)">
      <div class="opt-note wn">
        <b>💡 Tips Tuning Sudut &amp; Durasi Wall:</b><br>
        • Jika arah robot kurang berbelok saat Run, naikkan sudut sedikit. Turunkan sudut bila robot kebablasan.<br>
        • Sesuaikan <b>Durasi Maju 1 (tout)</b> agar jarak aman dari sisi kotak, dan <b>Durasi Maju 2 (tpas)</b> agar bodi belakang melewati kotak 30cm sebelum belok ke-3.
      </div>

      <div class="row" style="margin-top:8px"><span class="lbl">Kecepatan Manuver Hindar</span><div class="step"><button onclick="step('wspd',-2)">-</button><span id="l_wspd" class="mono">78</span><button onclick="step('wspd',2)">+</button><button class="btn run-test" onclick="cmd('uji_wspd')" aria-label="Uji kecepatan manuver hindar">Run</button></div></div>
      <input id="wspd" type="range" min="62" max="160" step="2" oninput="sp('wspd',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Gerakan memutari wall terasa terlalu pelan (baterai lemah) atau terlalu cepat/liar.<br>
        <b>💡 Sebaiknya:</b> Standar <b>78</b>. Jaga di kisaran <b>72–88</b> agar durasi `tout` dan `tpas` konsisten.
      </div>

      <section class="msec" style="margin-top:10px" aria-labelledby="wallCorrectionTitle">
        <h3 class="lbl" id="wallCorrectionTitle" style="margin:0 0 4px">Koreksi dari hasil ukur</h3>
        <div id="wallThreshold" class="sub">Memuat ambang Wall…</div>
        <div id="wallFactors" class="sub"></div>
        <p class="sub" id="wallMeasurementLabel">Tekan Run pada uji maju, kecepatan, atau belok 1–3 di atas. Ukur sendiri setelah robot berhenti.</p>
        <div class="mission-grid" id="wallMeasurementInputs" hidden>
          <label><span id="wallTargetLabel">Target (cm)</span><input id="wallTarget" type="number" step="any" inputmode="decimal"></label>
          <label><span id="wallActualLabel">Hasil ukur (cm)</span><input id="wallActual" type="number" step="any" inputmode="decimal"></label>
        </div>
        <p class="sub" id="wallSuggestion"></p>
        <div class="mission-actions">
          <button class="btn pri" id="wallApply" onclick="writeWallCorrection('apply')" disabled>Terapkan saran</button>
          <button class="btn" id="wallUndo" onclick="writeWallCorrection('undo')" disabled>Urungkan koreksi</button>
        </div>
        <p class="sub">Saat STOP, terapkan satu koreksi maks. 10% ke RAM lalu uji ulang. Gunakan simpan setelan atau profil untuk menyimpan permanen.</p>
        <div class="sub" id="wallCorrectionStatus" role="status"></div>
      </section>

      <section class="msec" style="margin-top:10px" aria-labelledby="powerTitle">
        <h3 class="lbl" id="powerTitle" style="margin:0">Cek tenaga</h3>
        <p class="sub">Tekan Run di Kecepatan Manuver Hindar 3 kali. Catat jarak tiap uji 1 detik penuh. Abaikan uji yang dihentikan lebih awal.</p>
        <p class="sub">Saat baterai penuh, simpan median sebagai acuan robot ini di browser. Ulangi dengan lantai, beban, PWM, balans dan batas minimum roda yang sama.</p>
        <div class="mission-grid" id="powerTrials" style="grid-template-columns:repeat(3,minmax(0,1fr))">
          <label>1 (cm)<input type="number" step="any" inputmode="decimal" disabled></label>
          <label>2 (cm)<input type="number" step="any" inputmode="decimal" disabled></label>
          <label>3 (cm)<input type="number" step="any" inputmode="decimal" disabled></label>
        </div>
        <p class="sub" id="powerStatus" role="status">Memuat setelan…</p>
        <button class="btn" id="powerSave" disabled>Simpan acuan penuh</button>
        <p class="sub">Peringatan jika median turun ≥15%. Slip dan gesekan juga berpengaruh. Ini perkiraan performa, bukan voltmeter. PWM tidak berubah otomatis.</p>
      </section>

      <div class="row" style="margin-top:8px">
        <label class="lbl" for="mdl">Skala Putar Kiri (ms/°)</label>
        <div class="step"><button onclick="step('mdl',-0.1)">-</button><span class="mono" id="l_mdl">4.44</span><button onclick="step('mdl',0.1)">+</button><button class="btn" onclick="cmd('uji_ang90')" aria-label="Uji putar 90 derajat">Uji 90°</button></div>
      </div>
      <input id="mdl" type="range" min="2.50" max="9.00" step="0.05" oninput="sp('mdl',this.value)">
      <div class="row" style="margin-top:8px">
        <label class="lbl" for="mdk">Skala Putar Kanan (ms/°)</label>
        <div class="step"><button onclick="step('mdk',-0.1)">-</button><span class="mono" id="l_mdk">4.44</span><button onclick="step('mdk',0.1)">+</button></div>
      </div>
      <input id="mdk" type="range" min="2.50" max="9.00" step="0.05" oninput="sp('mdk',this.value)">
      <div class="sub">Samakan putaran 90° Kiri &amp; Kanan dengan <b>Uji 90°</b> (ubah arah keluar di atas).</div>
      <div class="wiz" style="margin-top:8px">
        <button class="btn" onclick="cmd('tes_av_l')">🧪 Tes Hindar Kiri (Start)</button>
        <button class="btn" onclick="cmd('tes_av_r')">🧪 Tes Hindar Kanan (Balik)</button>
      </div>
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Uji urutan lengkap arah berangkat (Kiri) atau pulang (Kanan). Robot langsung mulai bergerak.<br>
        <b>💡 Sebaiknya:</b> Tekan setelah mengubah `tout` atau `tpas` untuk melihat lintasannya langsung.
      </div>
    </div>

    <div class="card">
      <div class="lbl" style="margin-bottom:6px;color:var(--ac)">⬛ Pengaturan Tanda Khusus (3 Sensor Hitam)</div>
      <div class="sub" style="margin-bottom:8px">Algo Ganjil/Genap dinonaktifkan: saat 3 sensor hitam, robot maju (x) → mundur (y) → kecepatan terpelan cari jalur.</div>
      <div class="row"><span class="lbl">Durasi Maju Tanda Khusus / x (ms)</span><span id="l_tpush" class="val mono">120</span></div>
      <input id="tpush" type="range" min="0" max="600" step="20" oninput="sp('tpush',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Setelah 3 sensor menyentuh garis hitam tidur, robot perlu maju sebentar sebelum mundur.<br>
        <b>💡 Sebaiknya:</b> Standar <b>120 ms</b>. Sesuaikan durasi maju (x) sebelum fase mundur dimulai.
      </div>

      <div class="row" style="margin-top:8px"><span class="lbl">Durasi Mundur Tanda Khusus / y (ms)</span><span id="l_tmund" class="val mono">620</span></div>
      <input id="tmund" type="range" min="250" max="1500" step="30" oninput="sp('tmund',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Robot mundur (y) setelah tanda khusus sebelum masuk mode kecepatan terpelan untuk mencari jalur belok atau lurus.<br>
        <b>💡 Sebaiknya:</b> Standar <b>620 ms</b>. Sesuaikan agar saat berhenti mundur posisi sensor siap mencari jalur berikutnya dengan pelan.
      </div>

      <div class="sub"><button class="btn" style="padding:4px 9px;font-size:11px;margin-top:4px" onclick="cmd('tes180')">🧪 Uji Maju (x) → Mundur (y) → Cari Pelan</button></div>

      <div style="display:none">
        <input type="checkbox" id="bcab" checked onchange="sp('bcab',this.checked?1:0)">
      </div>
      <label class="chk"><input type="checkbox" id="sfin" checked onchange="sp('sfin',this.checked?1:0)"> <span><b>Berhenti otomatis tepat di garis Finish setelah misi selesai</b></span></label>
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Robot harus berhenti otomatis di zona putih Finish setelah melewati 2 kotak dan 2 wall 30cm.<br>
        <b>💡 Sebaiknya:</b> <b>Centang (ON)</b> saat lomba penuh; matikan hanya saat tes jalur tanpa Finish.
      </div>
    </div>
  </div>

  <!-- TAB 4: PROFIL MEMORI A/B/C & MANUAL D-PAD -->
  <div id="pn4" class="ctrl hide">
    <div class="card">
      <div class="lbl" style="margin-bottom:6px">💾 Slot Profil Eksperimen (A / B / C)</div>
      <div class="opt-note" style="margin-bottom:8px">
        <b>📌 Dipakai ketika:</b> Ingin menyimpan hingga 3 resep setelan berbeda (misal Profil A pelan aman, Profil B ngebut, Profil C baterai lemah) untuk coba-coba.<br>
        <b>💡 Bedanya dengan &quot;Simpan Permanen ke Robot&quot;:</b><br>
        • <b>Simpan di Profil A/B/C:</b> Menyimpan setelan ke <i>laci eksperimen</i>. Klik <b>Muat</b> hanya memuat ke RAM sementara untuk tes jalan <b>tanpa merusak setelan utama</b>.<br>
        • <b>Simpan Permanen ke Robot (Flash Utama):</b> Menjadikan setelan aktif sekarang sebagai <b>setelan default saat robot dinyalakan ulang</b>.
      </div>
      <div id="profList" style="display:flex;flex-direction:column;gap:6px">
        <div class="sub">Memuat daftar profil...</div>
      </div>
    </div>

  </div>
  <div id="pn8" class="ctrl hide">
    <div class="card">
      <div class="row">
        <span class="lbl">🕹 Uji Gerak Manual</span>
        <span id="modeStatus" class="sub">Kendali: AUTO</span>
      </div>
      <div class="dpad">
        <div></div><button class="gbtn" data-m="fwd" aria-label="Maju">▲</button><div></div>
        <button class="gbtn" data-m="left" aria-label="Belok kiri">◀</button><button class="gbtn" data-m="stop" aria-label="Hentikan robot" style="background:#7f1d1d">■</button><button class="gbtn" data-m="right" aria-label="Belok kanan">▶</button>
        <div></div><button class="gbtn" data-m="rev" aria-label="Mundur">▼</button><div></div>
      </div>
      <div class="sub" style="text-align:center">Tahan arah untuk mengambil alih. Lepas untuk melanjutkan Auto jika sedang berjalan. Tombol ■ menghentikan robot.</div>
    </div>
  </div>

  <div id="pn5" class="ctrl hide">
    <div class="card">
      <div class="row"><b>Editor Misi</b><span id="missionStatus" class="pill">Belum dimuat</span></div>
      <p class="sub">Susun aksi dan syarat selesai. Terapkan saat STOP.</p>
      <div class="mission-actions">
        <button class="btn" onclick="loadMission()">Muat tersimpan</button>
        <button class="btn" onclick="templateMission()">Templat latihan</button>
        <button class="btn" onclick="addMissionStep()">Tambah langkah</button>
      </div>
      <div id="missionSteps"></div>
      <div class="mission-actions">
        <button class="btn pri" onclick="applyMission()">Terapkan &amp; simpan</button>
        <button class="btn" onclick="if(!missionEdited)cmd('start_mission');else showToast('Terapkan draf terlebih dahulu.',false)">Jalankan misi tersimpan</button>
      </div>
    </div>
  </div>
  <div id="pn6" class="ctrl hide">
    <div class="card">
      <b>Riwayat Run terakhir</b>
      <p id="runResult" class="sub">Belum ada Run.</p>
      <div style="overflow:auto"><table class="run-table"><thead><tr><th>Waktu</th><th>Fase</th><th>PWM Kiri/Kanan</th><th>Depan</th></tr></thead>
      <tbody id="runSamples"></tbody></table></div>
    </div>
  </div>

  <div id="pn7" class="ctrl hide">
    <div class="card">
      <div class="row"><b>Tuning per mode</b><span id="advancedStatus" class="pill">Belum dimuat</span></div>
      <p class="sub">Ubah angka saat STOP. Tombol Terapkan mengubah setelan aktif.</p>
      <div id="advancedGroups"></div>
    </div>
  </div>

  <!-- SIMPAN PERMANEN & RESET -->
  <div class="actbar">
    <button class="btn pri" onclick="cmd('save')">💾 Simpan Permanen ke Robot</button>
    <button class="btn no" onclick="if(confirm('Reset ke standar stabil v41?'))cmd('reset')">↺ Reset Standar v41</button>
  </div>
  <div class="opt-note wn">
    <b>📌 Dipakai ketika:</b> Selesai menyetel slider (klik <b>Simpan Permanen</b>) atau ingin mengembalikan semua angka ke standar awal (klik <b>Reset Standar</b>).<br>
    <b>💡 Sebaiknya:</b> <b>Wajib klik Simpan Permanen</b> agar setelan tersimpan di memori robot dan tidak hilang saat baterai dimatikan.
  </div>

  <!-- PANDUAN GEJALA KONTEKSTUAL PER TAB -->
  <details open>
    <summary id="gTitle">🩺 Panduan Cepat Mengatasi Masalah (Tab 1) <span>▾</span></summary>
    <ol id="gList" class="guide"></ol>
  </details>
</div>

<div id="toast" class="toast">✓ Terkirim</div>

<!-- MODAL BULLET INFO PANDUAN TUNING LENGKAP -->
<div id="infoModal" class="modal" onclick="if(event.target===this)openInfo(false)">
  <div class="mbox">
    <div class="mhd">
      <span style="font-weight:700;font-size:14px">ⓘ Panduan Tuning Robot Challenge</span>
      <button class="btn" style="padding:4px 10px" onclick="openInfo(false)">✕ Tutup</button>
    </div>
    <div class="msec">
      <div class="lbl" style="color:var(--wn);margin-bottom:4px">1. Urutan Wajib Sebelum Jalan</div>
      <ol class="guide" style="margin-top:4px">
        <li>Klik <b>① Kalibrasi Garis (6d)</b> di Tab 1, lalu geser sensor depan melintasi garis hitam &amp; lantai putih selama 6 detik. Pastikan di putih = <b>0%</b> dan di hitam = <b>&gt;80%</b>.</li>
        <li>Taruh di lantai kosong, klik <b>② Tes Jalan Lurus (2d)</b>. Jika serong kanan naikkan <b>Balans (+)</b>, jika serong kiri turunkan <b>Balans (-)</b>.</li>
        <li>Klik <b>💾 Simpan Permanen ke Robot</b> agar setelan tidak hilang saat baterai dicabut.</li>
      </ol>
    </div>
    <div class="msec">
      <div class="lbl" style="color:var(--ac);margin-bottom:4px">2. Kamus Gejala &amp; Solusi Cepat</div>
      <ul class="guide" style="margin-top:4px">
        <li><b>Memantul kiri-kanan (a &harr; c) di jalan lurus:</b> Turunkan <b>Kp</b> ke 0.45–0.55 dan naikkan <b>Balas-Setir (Kd)</b> ke 1.15–1.35 agar bodi langsung lurus sebelum menyeberang tengah.</li>
        <li><b>Keluar tikungan tajam goyang/kebablasan:</b> Naikkan <b>Lama Rem Penahan</b> (Tab 2) ke 100–130 ms (otomatis memperkuat <i>Early Brake</i> di sensor tepi!).</li>
        <li><b>Melebar di tikungan U/C:</b> Turunkan <b>Kecepatan Roda Luar</b> (0.75) atau naikkan <b>Tarikan Mundur Roda Dalam</b> (0.15).</li>
        <li><b>Menyerempet sudut depan Wall Merah 30cm:</b> Naikkan <b>Jarak Mulai Belok Depan (bdp)</b> (misal 20 cm) atau tambah <b>Durasi Buka Keluar Arena (tout)</b> (+40–80 ms) di Tab 3.</li>
        <li><b>Menyenggol sisi samping/belakang Wall 30cm saat masuk garis:</b> Naikkan <b>Durasi Lurus Lewati Wall 30cm (tpas)</b> (+50–100 ms) di Tab 3.</li>
        <li><b>Kotak kurang masuk target:</b> Tambah <b>Dorong Ekstra Masuk Kotak</b> (+40 ms) di Tab 3.</li>
        <li><b>Putar 180° kurang/kelebihan:</b> Klik <b>Uji Putar 180°</b> lalu atur <b>Skala Putar 180°</b>.</li>
      </ul>
    </div>
  </div>
</div>

<script>
let isRun=false, isMan=false, curRev=0, activeProf='', busyReq=false, pollTmr=null, slTmr=null, toastTmr=null;
let activeTab=8, pollInFlight=false, pollController=null, pollResumeImmediate=false;
let historyLastLoad=0, lastHistoryRun=null, historyRefreshPending=false;
let manualWanted=null, manualSent=null, manualBusy=false, activePad=null;
let commandVersion=0, commandRequest=null, motionPending=false;
const pendingSettings=new Map();
let settingsRequest=null, settingsRefreshRequest=null, configRequestVersion=0;
let currentConfig=null, statusConfigLoad=null, wallMeasurement=null, writingWallCorrection=false;
const GUIDES={
  1:[
    '<b>Wajib sebelum jalan:</b> Tekan <b>① Kalibrasi Garis (6d)</b> dan geser sensor di atas garis hitam & putih agar bar Putih=0% dan Hitam=&gt;80%.',
    '<b>Masih zig-zag di jalan lurus:</b> Pastikan <b>Kunci Lurus Rata</b> aktif, turunkan <b>Kp</b> (-0.10), atau turunkan <b>KT</b> ke 0.35.',
    '<b>Jalan lurus selalu condong ke satu sisi:</b> Lakukan <b>② Tes Jalan Lurus (2d)</b> di lantai kosong lalu atur <b>Balans</b>.'
  ],
  2:[
    '<b>Keluar tikungan langsung goyang/kebablasan:</b> Naikkan <b>Lama Rem Penahan (ms)</b> dari 80 ke 100–120 ms.',
    '<b>Robot melebar/keluar jalur di tikungan huruf U/C:</b> Turunkan <b>Roda Luar</b> (0.75) atau naikkan <b>Tarikan Mundur Roda Dalam</b> (0.15).'
  ],
  3:[
    '<b>Menyerempet sudut depan Wall 30cm:</b> Naikkan <b>Jarak Mulai Belok Depan (bdp)</b> (misal 20 cm) atau tambah <b>Durasi Buka Keluar Arena (tout)</b> agar bukaan trapesium keluar arena lebih lebar.',
    '<b>Menyenggol sisi/belakang Wall 30cm saat kembali ke garis:</b> Naikkan <b>Durasi Lurus Lewati Wall 30cm (tpas)</b> (+50–100 ms). Gunakan tombol <b>🧪 Tes Hindar Kiri/Kanan</b> untuk uji langsung.',
    '<b>Uji tanda khusus:</b> Gunakan <b>Siaga Mundur</b> atau <b>Siaga Putar Balik 180°</b> untuk melihat respons terhadap tiga sensor hitam. Gunakan <b>Uji Maju → Mundur → Cari Pelan</b> untuk menguji urutan misi.'
  ],
  4:[
    '<b>Tips aman di lapangan:</b> Simpan setelan yang sudah stabil ke <b>Profil A</b> sebelum mencoba kecepatan lebih tinggi di <b>Profil B</b>.',
    '<b>Saat Auto berjalan:</b> Tahan salah satu arah di D-pad untuk mengoreksi posisi, lalu lepas untuk melanjutkan misi.'
  ]
};

function openInfo(show){
  document.getElementById('infoModal').classList.toggle('open', show);
}

function showToast(txt, ok=true){
  const t=document.getElementById('toast');
  t.textContent=txt; t.style.borderColor=ok?'var(--ok)':'var(--no)';
  t.classList.add('show'); clearTimeout(toastTmr);
  toastTmr=setTimeout(()=>t.classList.remove('show'),1400);
}

function tab(n){
  const previous=activeTab;
  activeTab=n;
  const kelompok=n===8?'Control':n===5?'Mission':n===4||n===6?'Profiles':'Tuning';
  for(const menu of ['Control','Tuning','Mission','Profiles']){
    const el=document.getElementById('nav'+menu);
    el.classList.toggle('act',menu===kelompok);
    if(menu===kelompok) el.setAttribute('aria-current','page'); else el.removeAttribute('aria-current');
  }
  for(let i=1;i<=8;i++){
    const button=document.getElementById('tb'+i);
    if(button){
      button.classList.toggle('act',i===n);
      button.hidden=(i===4||i===6)?kelompok!=='Profiles':kelompok!=='Tuning';
    }
    document.getElementById('pn'+i).classList.toggle('hide',i!==n);
  }
  document.getElementById('gTitle').innerHTML='🩺 Panduan Cepat (Tab '+n+') <span>▾</span>';
  document.getElementById('gList').innerHTML=(GUIDES[n]||[]).map(x=>'<li>'+x+'</li>').join('');
  if(n===5 && !missionLoaded && !missionEdited) loadMission();
  if(n===6){
    if(historyLoading)historyRefreshPending=true;
    if(!flushHistoryRefresh())loadRunHistory();
  }
  if(n===7) loadAdvanced();
  if(previous!==n) schedulePoll(0);
}

function wallFields(fase){
  return [
    ['wi'+fase,'Roda dalam','PWM',62,100,'Target PWM roda di sisi dalam busur. Turunkan untuk memperketat belokan. Naikkan bila roda dalam tersendat atau belokan terlalu rapat.'],
    ['wo'+fase,'Roda luar','PWM',66,120,'Target PWM roda di sisi luar busur. Naikkan bila robot kurang berbelok. Turunkan bila geraknya terlalu cepat. Nilainya harus minimal 4 PWM di atas roda dalam.'],
    ['we'+fase,'Ramp masuk','ms',40,800,'Waktu membentuk selisih PWM saat mulai belok. Naikkan bila awal belok menyentak. Turunkan bila robot terlambat mulai membelok.'],
    ['wx'+fase,'Ramp keluar','ms',40,800,'Waktu mengurangi selisih PWM menjelang lurus. Naikkan bila robot tersentak saat keluar. Turunkan bila belokan melemah terlalu dini.']
  ];
}
const advancedGroups=[
  ['Wall · Belok keluar','Atur busur pertama untuk menjauh dari halangan. Kedua roda tetap maju.',wallFields(1),'uji_ws1','Run belok keluar'],
  ['Wall · Sejajar','Atur busur kedua supaya badan robot sejajar dengan sisi Wall.',wallFields(2),'uji_ws2','Run belok sejajar'],
  ['Wall · Kembali','Atur busur kembali ke garis. Jika robot menyeberangi garis, cek fase ini sebelum mengubah fase keluar.',wallFields(3),'uji_ws3','Run belok kembali'],
  ['Wall · Kalibrasi','Faktor ini mengubah lama belok. Sudut di layar adalah target perkiraan dari durasi.',[
    ['wcl','Faktor durasi kiri','%',100,800,'Berlaku saat robot benar-benar membelok ke kiri. Naikkan jika sudut kiri kurang dan turunkan jika kebablasan.'],
    ['wcr','Faktor durasi kanan','%',100,800,'Berlaku saat robot benar-benar membelok ke kanan, termasuk fase sejajar pada Tes Hindar Kiri. Naikkan jika sudutnya kurang.']]],
  ['Ikuti garis & Tikungan','Pengaturan ini bekerja saat robot mengikuti garis. Tes lurus membantu mengecek balans roda.',[
    ['slow','Pengurangan kecepatan saat belok','%',0,45,'Naikkan bila robot terlalu cepat masuk tikungan dan keluar garis. Turunkan bila robot melambat berlebihan.']], 'teslurus','Tes lurus'],
  ['Cari garis','Saat garis hilang, robot mencari dengan pulsa motor yang diselingi jeda.',[
    ['cp','PWM cari','PWM',62,145,'Besarnya tenaga setiap pulsa. Naikkan bila motor tidak bergerak. Turunkan bila robot meloncat terlalu jauh.'],
    ['con','Durasi pulsa','ms',30,500,'Berapa lama motor bergerak pada setiap pulsa. Pendekkan untuk koreksi kecil. Panjangkan bila robot perlu menyapu area lebih luas.'],
    ['coff','Jeda awal','ms',30,800,'Waktu antara pulsa di awal pencarian. Pendekkan agar robot lebih responsif. Panjangkan agar geraknya lebih tenang.'],
    ['ceco','Jeda hemat','ms',30,1000,'Jeda setelah pencarian berlangsung sekitar 6,8 detik. Panjangkan untuk mengurangi frekuensi pulsa.']], 'uji_cari','Run cari garis'],
  ['Tanda khusus','Uji mundur menunggu ketiga sensor mendeteksi hitam sebelum motor bergerak.',[
    ['blackms','Konfirmasi hitam','ms',30,1000,'Lama tiga sensor harus membaca hitam terus-menerus. Naikkan bila noda sering memicu aksi. Turunkan bila tanda asli sering terlewat.'],
    ['revpwm','PWM mundur','PWM',0,150,'Tenaga mundur setelah tanda terbaca. Isi 0 untuk otomatis, atau 58–150 untuk override. Turunkan bila mundur terasa menyentak.']], 'uji_mundur','Run mundur'],
  ['Finish','Untuk uji sensor, geser robot dari garis ke area putih dengan tangan.',[
    ['finms','Konfirmasi putih','ms',80,1800,'Lama tiga sensor harus membaca putih. Naikkan bila robot berhenti di celah putih pendek. Turunkan bila terlambat berhenti di finish.']], 'uji_finish','Uji sensor finish'],
  ['Manual','Uji dari D-pad di Kendali. Untuk PWM, 0 memakai nilai otomatis.',[
    ['mf','PWM maju','PWM',0,160,'Isi 0 atau 58–160. Turunkan untuk kontrol maju yang lebih pelan.'],
    ['mr','PWM mundur','PWM',0,160,'Isi 0 atau 58–160. Atur terpisah bila tenaga mundur terasa berbeda dari maju.'],
    ['mtu','PWM putar','PWM',0,160,'Isi 0 atau 58–160. Turunkan bila putaran D-pad terlalu cepat.'],
    ['mramp','Ramp manual','ms',0,800,'Waktu perubahan perintah motor. Naikkan agar mulai bergerak lebih halus. Nilai 0 menerapkan perintah PWM langsung.'],
    ['mtime','Batas waktu D-pad','ms',500,1200,'Lama menunggu perintah sebelum kendali Manual dilepas. Jika Manual mengambil alih misi otomatis, misi itu berlanjut setelah Manual dilepas. Gunakan STOP untuk menghentikan semuanya.']]]
];
async function loadAdvanced(){
  const status=document.getElementById('advancedStatus');
  try{
    const data=await fetchJSON('/advanced',{},2000);
    document.getElementById('advancedGroups').innerHTML='<label>Arah uji Wall <select onchange="document.getElementById(\'wallDir\').value=this.value"><option value="l">Kiri</option><option value="r">Kanan</option></select></label>'+
      advancedGroups.map(([title,summary,fields,run,runLabel])=>'<details><summary>'+title+'</summary><p class="sub">'+summary+'</p>'+
        '<div class="mission-grid advanced-fields">'+fields.map(([id,label,unit,min,max,help])=>
          '<div class="advanced-field"><label for="adv_'+id+'">'+label+' ('+unit+')</label>'+
          '<p class="sub" id="tip_'+id+'">'+help+' Rentang '+min+'–'+max+' '+unit+'.</p>'+
          '<input id="adv_'+id+'" type="number" step="1" min="'+min+'" max="'+max+'" aria-describedby="tip_'+id+'" value="'+Number(data[id])+'">'+
          '<button class="btn" aria-label="Terapkan '+label+'" onclick="applyAdvanced(\''+id+'\')">Terapkan</button></div>').join('')+
        '</div>'+(run?'<button class="btn pri" onclick="cmd(\''+run+'\')">'+runLabel+'</button>':'')+'</details>').join('');
    document.querySelector('#advancedGroups select').value=document.getElementById('wallDir').value;
    status.textContent='Setelan aktif';
  }catch(e){status.textContent='Belum terkonfirmasi';}
}
async function applyAdvanced(key){
  if(busyReq||isRun)return showToast('Robot harus STOP.',false);
  const input=document.getElementById('adv_'+key);
  if(!input.value || !input.reportValidity())return;
  busyReq=true;
  beginPowerChange();
  try{
    const result=await fetchJSON('/advanced?k='+encodeURIComponent(key)+'&v='+encodeURIComponent(input.value),{method:'POST',headers:{'X-Robot-Editor':'1'}},2000);
    showToast(result.msg,result.ok);
    if(result.ok){
      document.getElementById('advancedStatus').textContent='Diterapkan';
    }
  }catch(e){showToast('Setelan belum terkonfirmasi.',false);}
  finally{await finishPowerChange();busyReq=false;}
}

const missionActions=['Ikuti garis','Cari garis','Hindar Wall penuh','Belok Wall','Dorong','Mundur','Putar 180°','Selesai','Buka jalur Wall','Lewati Wall'];
const missionConditions=['Durasi (ms)','Jarak depan (cm)','3 sensor hitam (ms)','3 sensor putih (ms)'];
let missionDraft=[], missionLoaded=false, missionEdited=false;
function editMission(){
  missionEdited=true;
  document.getElementById('missionStatus').textContent='Draf';
  renderMission();
}
function renderMission(){
  const options=(names,v,values=names.map((_,i)=>i))=>names.map((name,i)=>'<option value="'+values[i]+'"'+(values[i]===v?' selected':'')+'>'+name+'</option>').join('');
  document.getElementById('missionSteps').innerHTML=missionDraft.map(([a,c,v,t,f],i)=>{
    const select=(field,items)=>'<select onchange="setMissionField('+i+','+field+',this.value)">'+items+'</select>';
    const number=(field,value)=>'<input type="number" step="1" value="'+value+'" onchange="setMissionField('+i+','+field+',this.value)">';
    const choices=a===3?['Keluar kiri','Sejajar kiri','Kembali kiri','Keluar kanan','Sejajar kanan','Kembali kanan']:['Kiri','Kanan'];
    const values=a===3?[1,2,3,4,5,6]:[-1,1];
    return '<div class="card"><b>Langkah '+(i+1)+'</b><div class="mission-grid">'+
      '<label>Aksi'+select(0,options(missionActions,a))+'</label>'+
      (a===0?'<label>Syarat selesai'+select(1,options(missionConditions,c))+'</label><label>Nilai'+number(2,v)+'</label>':'')+
      ([2,3,6,8,9].includes(a)?'<label>Arah / fase'+select(2,options(choices,v,values))+'</label>':'')+
      (a===7?'':'<label>Batas waktu (ms)'+number(3,t)+'</label><label>Jika gagal'+select(4,options(['STOP','Lewati langkah'],f))+'</label>')+
      '</div><div class="mission-actions"><button class="btn" onclick="moveMission('+i+',-1)">Naik</button>'+
      '<button class="btn" onclick="moveMission('+i+',1)">Turun</button><button class="btn" onclick="duplicateMission('+i+')">Duplikat</button>'+
      '<button class="btn no" onclick="removeMission('+i+')">Hapus</button></div></div>';
  }).join('');
}
function setMissionField(i,k,v){
  const step=missionDraft[i];
  step[k]=Number(v);
  if(k===0){step[1]=step[0]===0?0:4;step[2]=step[0]===0?1000:step[0]===3?1:[2,6,8,9].includes(step[0])?-1:0;}
  if(k===1) step[2]=[1000,28,55,260][step[1]];
  editMission();
}
function addMissionStep(){
  if(missionDraft.length>=16)return showToast('Maksimal 16 langkah.',false);
  const n=missionDraft.length;
  missionDraft.splice(n&&missionDraft[n-1][0]===7?n-1:n,0,[0,0,1000,10000,0]);
  editMission();
}
function moveMission(i,delta){
  const j=i+delta;
  if(j<0||j>=missionDraft.length)return;
  [missionDraft[i],missionDraft[j]]=[missionDraft[j],missionDraft[i]];
  editMission();
}
function duplicateMission(i){
  if(missionDraft.length>=16)return showToast('Maksimal 16 langkah.',false);
  missionDraft.splice(i+1,0,[...missionDraft[i]]);editMission();
}
function removeMission(i){missionDraft.splice(i,1);editMission();}
function templateMission(){
  if(missionEdited&&!confirm('Ganti draf dengan templat?'))return;
  missionDraft=[[0,1,28,15000,0],[2,4,-1,20000,0],[0,2,55,15000,0],[4,4,0,3000,0],[5,4,0,3500,0],[0,3,260,15000,0],[7,4,0,1000,0]];
  editMission();
}
async function loadMission(){
  if(missionEdited&&!confirm('Muat misi tersimpan dan ganti draf?'))return;
  try{
    const res=await fetch('/mission',{cache:'no-store',signal:AbortSignal.timeout(2500)});
    if(!res.ok)throw new Error();
    const text=(await res.text()).trim();
    missionDraft=text?text.split('\n').map(line=>line.split(',').map(Number)):[];
    missionLoaded=true;missionEdited=false;
    document.getElementById('missionStatus').textContent=text?'Tersimpan':'Kosong';
    renderMission();
  }catch(e){showToast('Gagal memuat misi.',false);}
}
async function applyMission(){
  if(isRun||busyReq)return showToast('Hentikan robot sebelum menerapkan misi.',false);
  if(!missionDraft.length||missionDraft[missionDraft.length-1][0]!==7)
    return showToast('Tambahkan aksi Selesai sebagai langkah terakhir.',false);
  busyReq=true;
  try{
    await flushSettings();
    const result=await fetchJSON('/mission',{method:'POST',headers:{'Content-Type':'text/plain','X-Robot-Editor':'1'},body:missionDraft.map(s=>s.join(',')).join('\n')},2500);
    if(result.ok){missionEdited=false;document.getElementById('missionStatus').textContent='Tersimpan';}
    showToast(result.msg,result.ok);
  }catch(e){showToast('Penyimpanan misi belum terkonfirmasi.',false);}
  finally{busyReq=false;}
}

let historyLoading=false;
function flushHistoryRefresh(){
  if(!historyRefreshPending || historyLoading || document.hidden || activeTab!==6)return false;
  historyRefreshPending=false;
  loadRunHistory();
  return true;
}

async function loadRunHistory(){
  if(historyLoading || document.hidden || activeTab!==6)return;
  historyLoading=true;
  historyLastLoad=Date.now();
  try{
    const d=await fetchJSON('/run-history',{},1500);
    document.getElementById('runResult').textContent=d.run?'Run berlangsung':d.result||'Belum ada Run.';
    document.getElementById('runSamples').replaceChildren(...d.samples.slice().reverse().map(([ms,fase,kiri,kanan,jarak,langkah])=>{
      const tr=document.createElement('tr');
      const row=[(ms/1000).toFixed(1)+' s',(langkah?'Langkah '+langkah+' · ':'')+fase,kiri+'/'+kanan,jarak>=900?'—':jarak+' cm'];
      row.forEach(value=>{const td=document.createElement('td');td.textContent=value;tr.append(td);});
      return tr;
    }));
  }catch(e){document.getElementById('runResult').textContent='Riwayat belum terkonfirmasi.';}
  finally{
    historyLoading=false;
    flushHistoryRefresh();
  }
}

async function fetchJSON(url, opts={}, timeoutMs=1500, retries=0){
  const ac=new AbortController();
  const tid=setTimeout(()=>ac.abort(), timeoutMs);
  const externalSignal=opts.signal;
  const requestOpts={...opts};
  delete requestOpts.signal;
  const abortFromCaller=()=>ac.abort();
  if(externalSignal?.aborted)ac.abort();
  else externalSignal?.addEventListener('abort',abortFromCaller,{once:true});
  try{
    const r=await fetch(url, {...requestOpts, signal:ac.signal, cache:'no-store'});
    clearTimeout(tid);
    if(!r.ok) throw new Error('HTTP '+r.status);
    return await r.json();
  }catch(e){
    clearTimeout(tid);
    if(retries>0) return fetchJSON(url, opts, timeoutMs, retries-1);
    throw e;
  }finally{
    externalSignal?.removeEventListener('abort',abortFromCaller);
  }
}

const snap={lurus:null,kiri:null,kanan:null,cari:null};
function pwmToScale(p){ return (p/255*10).toFixed(1); }
function wheelNote(l,r){
  if(l===0 && r===0) return 'Keduanya Berhenti';
  if(l===0 && r>0) return 'Kiri Berhenti, Kanan Jalan';
  if(r===0 && l>0) return 'Kanan Berhenti, Kiri Jalan';
  if(l<0 && r>0) return 'Pivot Kiri (Kiri Mundur)';
  if(r<0 && l>0) return 'Pivot Kanan (Kanan Mundur)';
  if(l<0 && r<0) return 'Keduanya Mundur';
  if(Math.abs(l-r)<=12) return 'Keduanya Jalan Seimbang';
  return (l<r)?'Belok Kiri (Keduanya Jalan)':'Belok Kanan (Keduanya Jalan)';
}
function renderSnap(){
  const rows=[
    ['Lurus',snap.lurus],
    ['Tikung Kiri',snap.kiri],
    ['Tikung Kanan',snap.kanan],
    ['Cari / Hindar',snap.cari]
  ];
  document.getElementById('snapBody').innerHTML=rows.map(([nm,v])=>{
    if(!v) return `<tr><td>${nm}</td><td>-</td><td>-</td><td style="color:var(--mt)">Belum terekam</td></tr>`;
    return `<tr><td><b>${nm}</b></td><td><b>${pwmToScale(v.l)}</b> (${v.l})</td><td><b>${pwmToScale(v.r)}</b> (${v.r})</td><td>${wheelNote(v.l,v.r)}</td></tr>`;
  }).join('');
}
function resetSnap(){ snap.lurus=snap.kiri=snap.kanan=snap.cari=null; renderSnap(); }

function updateWheelUI(side, pwm){
  const sc=pwmToScale(pwm);
  const stEl=document.getElementById('w'+side+'_st');
  const scEl=document.getElementById('w'+side+'_sc');
  const barEl=document.getElementById('w'+side+'_bar');
  document.getElementById('p'+side).textContent=pwm;
  scEl.textContent=sc;
  const pct=Math.min(100, Math.round(Math.abs(pwm)/255*100));
  barEl.style.width=pct+'%';
  if(pwm===0){
    stEl.textContent='BERHENTI'; stEl.style.color='var(--mt)';
    barEl.className='bar';
  }else if(pwm>0){
    stEl.textContent='MAJU'; stEl.style.color='var(--ok)';
    barEl.className='bar act';
  }else{
    stEl.textContent='MUNDUR'; stEl.style.color='var(--no)';
    barEl.className='bar rev';
  }
}

const wallTests={
  uji_tout:{label:'Maju 1 · Buka jalur',key:'tout'},
  uji_tpas:{label:'Maju 2 · Lewati Wall',key:'tpas'},
  uji_wspd:{label:'Kecepatan · Maju 1 detik',key:'wspd'},
  uji_ws1:{label:'Belok 1 · Keluar',angle:'ws1'},
  uji_ws2:{label:'Belok 2 · Sejajar',angle:'ws2'},
  uji_ws3:{label:'Belok 3 · Kembali',angle:'ws3'}
};

function wallCorrectionKey(command,dir){
  const test=wallTests[command];
  if(!test?.angle)return test?.key;
  const belokKiri=(test.angle==='ws1')===(dir==='l');
  return belokKiri?'wcl':'wcr';
}

function nextWallValue(old,target,actual,min,max,step){
  if(![old,target,actual].every(n=>Number.isFinite(n)&&n>0))return null;
  const lowest=Math.ceil((Math.max(min,old*9/10)-min)/step);
  const highest=Math.floor((Math.min(max,old*11/10)-min)/step);
  if(lowest>highest)return null;
  const index=Math.round((old*(target/actual)-min)/step);
  const value=min+step*Math.max(lowest,Math.min(highest,index));
  return Math.sign(value-old)===Math.sign(target-actual)?value:old;
}

function sameWallConfig(a,b){
  return a?.session && a.session===b?.session && a.rev===b.rev;
}

const powerInputs=[...document.querySelectorAll('#powerTrials input')];
const powerSave=document.getElementById('powerSave');
const powerStatus=document.getElementById('powerStatus');
const powerKeys=['wspd','bal','mkf','minL','minR'];
const median=values=>[...values].sort((a,b)=>a-b)[1];
let powerConfig=null;
let replacePower=null;
let powerChanging=false;

function beginPowerChange(){
  powerChanging=true;
  resetPower(null);
}

function finishPowerChange(){
  powerChanging=false;
  curRev=0;
  return loadConfig();
}

function resetPower(c){
  if(c && sameWallConfig(powerConfig,c) && powerConfig.robot===c.robot &&
     powerKeys.every(k=>powerConfig[k]===c[k]))return;
  powerConfig=c?.robot && c.session && c.rev && powerKeys.every(k=>Number.isFinite(c[k]))?c:null;
  for(const input of powerInputs){
    input.value='';
    input.disabled=!powerConfig;
  }
  renderPower();
}

function renderPower(save=false){
  powerSave.disabled=true;
  const confirmed=replacePower;
  replacePower=null;
  const c=powerConfig;
  if(!c){
    powerSave.textContent='Simpan acuan penuh';
    powerStatus.textContent='Menunggu setelan robot. Ulangi pengukuran setelah setelan atau sesi berubah.';
    return;
  }
  const key='wall.power.v1.'+c.robot;
  let raw,base;
  try{
    raw=localStorage.getItem(key);
  }catch(e){
    powerStatus.textContent='Penyimpanan browser terblokir.';
    return;
  }
  try{base=JSON.parse(raw);}catch(e){base=null;}
  powerSave.textContent=raw===null?'Simpan acuan penuh':'Ganti acuan penuh';
  const valid=Number.isFinite(base?.cm) && base.cm>0 && powerKeys.every(k=>Number.isFinite(base[k]));
  const match=valid && powerKeys.every(k=>base[k]===c[k]);
  const info=raw===null?'Belum ada acuan.':!valid?'Acuan rusak.':match?'Acuan '+base.cm+' cm.':
    'Setelan berbeda. Acuan memakai PWM '+base.wspd+', balans '+base.bal+', faktor '+base.mkf+', minimum kiri/kanan '+base.minL+'/'+base.minR+'.';
  const values=powerInputs.map(input=>input.valueAsNumber);
  if(!values.every(v=>Number.isFinite(v) && v>0)){
    powerStatus.textContent=info+' Isi tiga jarak positif.';
    return;
  }
  const cm=median(values);
  if((Math.max(...values)-Math.min(...values))/cm>0.15+Number.EPSILON){
    powerStatus.textContent='Selisih terjauh dan terdekat melebihi 15% median. Ulangi tiga uji.';
    return;
  }
  powerSave.disabled=false;
  if(save){
    if(valid && confirmed!==raw){
      replacePower=raw;
      powerSave.textContent='Timpa acuan dengan '+cm+' cm';
      powerStatus.textContent='Baterai penuh? Tekan lagi untuk mengganti acuan '+base.cm+' cm.';
      return;
    }
    const {wspd,bal,mkf,minL,minR}=c;
    try{
      localStorage.setItem(key,JSON.stringify({cm,wspd,bal,mkf,minL,minR}));
      for(const input of powerInputs)input.value='';
      powerSave.textContent='Ganti acuan penuh';
      powerSave.disabled=true;
      powerStatus.textContent='Acuan '+cm+' cm tersimpan. Masukkan tiga hasil baru untuk membandingkan.';
    }catch(e){
      powerStatus.textContent='Gagal menyimpan acuan. Periksa penyimpanan browser.';
    }
    return;
  }
  powerStatus.textContent='Median '+cm+' cm. '+info;
  if(match){
    const pct=Number(((cm/base.cm-1)*100).toFixed(2));
    const sign=pct<0?'−':pct>0?'+':'';
    powerStatus.textContent+=' Jarak '+sign+Math.abs(pct)+'%.';
    if(cm/base.cm<=0.85+Number.EPSILON)
      powerStatus.textContent+=' Performa turun. Cek roda dan lantai. Jika sama, periksa atau cas baterai.';
  }
}
for(const input of powerInputs)input.addEventListener('input',()=>renderPower());
powerSave.addEventListener('click',()=>renderPower(true));

function setWallMeasurement(command,dir,run,config){
  if(!wallTests[command] || !run || !config?.session)return;
  wallMeasurement={command,dir,run,config,done:false};
  const angle=wallTests[command].angle;
  document.getElementById('wallTarget').value=angle?config[angle]:'';
  document.getElementById('wallActual').value='';
  document.getElementById('wallCorrectionStatus').textContent='';
}

function clearWallMeasurement(message){
  if(!wallMeasurement)return;
  wallMeasurement=null;
  document.getElementById('wallCorrectionStatus').textContent=message;
}

function observeWallStatus(d){
  if(powerConfig && d.rev && !sameWallConfig(powerConfig,d))resetPower(null);
  if(wallMeasurement){
    if(!sameWallConfig(wallMeasurement.config,d) || wallMeasurement.run!==d.wallRun){
      clearWallMeasurement('Setelan, sesi, atau uji berubah. Ulangi Run.');
    }else if(!d.run){
      if(d.wallDone)wallMeasurement.done=true;
      else clearWallMeasurement('Uji berhenti sebelum selesai. Ulangi Run.');
    }
  }
  if(!wallMeasurement && !d.run && d.wallDone && d.wallRev===d.rev &&
     sameWallConfig(currentConfig,d) && !pendingSettings.size && !settingsRequest){
    setWallMeasurement(d.wallCommand,d.wallDir,d.wallRun,currentConfig);
    if(wallMeasurement)wallMeasurement.done=true;
  }
  renderWallCorrection();
}

function wallSuggestion(){
  const sample=wallMeasurement;
  if(!sample?.done)return null;
  const k=wallCorrectionKey(sample.command,sample.dir);
  const old=sample.config[k];
  const slider=document.getElementById(k);
  const angle=k==='wcl'||k==='wcr';
  const unit=angle?'%':k==='wspd'?' PWM':' ms';
  const name=angle?'Faktor durasi '+(k==='wcl'?'kiri':'kanan'):k==='wspd'?'Kecepatan':'Durasi maju';
  const target=Number(document.getElementById('wallTarget').value);
  const actual=Number(document.getElementById('wallActual').value);
  const next=angle && actual>360?null:nextWallValue(old,target,actual,
      slider?Number(slider.min):100,slider?Number(slider.max):800,slider?Number(slider.step):1);
  return {k,old,next,name,unit};
}

function renderWallCorrection(){
  const sample=wallMeasurement;
  const ready=sample?.done;
  const target=document.getElementById('wallTarget');
  const actual=document.getElementById('wallActual');
  const k=sample?wallCorrectionKey(sample.command,sample.dir):null;
  const angle=k==='wcl'||k==='wcr';
  const arah=k==='wcl'?'kiri':'kanan';
  document.getElementById('wallMeasurementInputs').hidden=!ready;
  target.readOnly=angle;
  document.getElementById('wallTargetLabel').textContent=angle?'Target fase (°)':k==='wspd'?'Target jarak 1 detik (cm)':'Target jarak (cm)';
  document.getElementById('wallActualLabel').textContent=angle?'Sudut terukur (°)':'Jarak terukur (cm)';
  document.getElementById('wallMeasurementLabel').textContent=sample
    ?wallTests[sample.command].label+(angle?' · Belok '+arah:'')+(ready?'':' · Uji berlangsung…')
    :'Tekan Run pada uji maju, kecepatan, atau belok 1–3 di atas. Ukur sendiri setelah robot berhenti.';

  const s=wallSuggestion();
  let hint='';
  if(s){
    if(s.next===null){
      if(actual.value || actual.validity.badInput || target.validity.badInput)
        hint=angle?'Isi sudut lebih dari 0° hingga 360°.':'Isi target dan jarak terukur dengan angka lebih dari nol.';
    }else if(s.next===s.old){
      hint='Nilai '+s.old+s.unit+' tetap dalam batas koreksi.';
    }else{
      hint=s.name+' '+s.old+s.unit+' → '+s.next+s.unit+'.';
    }
    if(angle)hint+=(hint?' ':'')+'Faktor '+arah+' berlaku pada semua fase yang berbelok ke '+arah+'.';
  }
  document.getElementById('wallSuggestion').textContent=hint;
  const locked=isRun||isMan||motionPending||activePad||!!manualWanted||busyReq||pendingSettings.size||!!settingsRequest;
  document.getElementById('wallApply').disabled=!!locked || !s || s.next===null || s.next===s.old ||
    !sameWallConfig(sample.config,currentConfig);
  document.getElementById('wallUndo').disabled=!!locked || !currentConfig?.wallUndo;
}

async function writeWallCorrection(action){
  if(isRun || isMan || busyReq || motionPending || activePad || manualWanted || pendingSettings.size || settingsRequest)return;
  const sample=wallMeasurement;
  const c=currentConfig;
  if(!c?.session)return;
  const params=new URLSearchParams({action,rev:c.rev,session:c.session});
  if(action==='apply'){
    const s=wallSuggestion();
    if(!s || s.next===null || s.next===s.old || !sameWallConfig(sample.config,c))return;
    params.set('run',sample.run);
    params.set('k',s.k);
    params.set('v',s.next);
  }else if(!c.wallUndo)return;
  writingWallCorrection=true;
  beginPowerChange();
  busyReq=true;
  ++configRequestVersion;
  const status=document.getElementById('wallCorrectionStatus');
  status.textContent='Memeriksa setelan robot…';
  renderWallCorrection();
  try{
    const d=await fetchJSON('/wall-correction?'+params,{method:'POST'},2000);
    if(d.ok || !sameWallConfig(c,d) || (sample && (!d.wallDone || sample.run!==d.wallRun)))
      clearWallMeasurement(d.msg);
    status.textContent=d.msg;
  }catch(e){
    status.textContent='Koreksi belum terkonfirmasi. Memuat ulang setelan.';
  }finally{
    await finishPowerChange();
    writingWallCorrection=false;
    busyReq=false;
    if(pendingSettings.size)flushSettings().catch(()=>showToast('Gagal mengirim setelan.',false));
    renderWallCorrection();
  }
}

document.getElementById('wallTarget').addEventListener('input',renderWallCorrection);
document.getElementById('wallActual').addEventListener('input',renderWallCorrection);

function applyStatus(d){
  isRun=!!d.run; isMan=!!d.man;
  document.getElementById('dot').className='dot'+(isRun?' on':'');
  const br=document.getElementById('btnRun');
  br.textContent=isRun?'STOP':'START';
  br.className='btn-run'+(isRun?' stop':'');
  document.getElementById('bSt').textContent=isMan?'MANUAL':d.st;
  document.getElementById('vHit').textContent=d.hit;
  document.getElementById('vObs').textContent=d.obs;
  document.getElementById('vSub').textContent=d.sub||'-';
  document.getElementById('vPos').textContent=(d.pos!==undefined)?d.pos.toFixed(2):'0.00';
  document.getElementById('msgBar').textContent=d.msg;
  document.getElementById('modeStatus').textContent='Kendali: '+(isMan?'MANUAL':isRun?'AUTO':'SIAGA');

  updateWheelUI('L', d.pl);
  updateWheelUI('R', d.pr);
  const wd=document.getElementById('wDiff');
  wd.textContent=wheelNote(d.pl, d.pr);

  if(isRun && !isMan && (d.pl!==0 || d.pr!==0)){
    const stU=(d.st||'').toUpperCase();
    const rec={l:d.pl, r:d.pr};
    if(stU.includes('CARI') || stU.includes('HINDAR') || stU.includes('WALL') || stU.includes('MUNDUR')){
      snap.cari=rec;
    }else if((d.zn!==undefined && d.zn<=-2) || stU.includes('KIRI')){
      snap.kiri=rec;
    }else if((d.zn!==undefined && d.zn>=2) || stU.includes('KANAN')){
      snap.kanan=rec;
    }else if(d.zn===0 || stU.includes('TENGAH')){
      snap.lurus=rec;
    }
    renderSnap();
  }

  const thr=[12,14,12];
  for(let i=0;i<3;i++){
    const v=d.g[i];
    const m=(d.m&&d.m[i]!==undefined)?d.m[i]:v;
    const adc=(d.adc&&d.adc[i]!==undefined)?d.adc[i]:0;
    document.getElementById('g'+i).textContent=v+'%';
    document.getElementById('m'+i).textContent=m+'%';
    document.getElementById('a'+i).textContent=adc;
    const brEl=document.getElementById('b'+i);
    brEl.style.width=v+'%';
    const tEl=document.getElementById('t'+i);
    if((d.black & (1<<i))!==0){
      brEl.className='bar blk'; tEl.textContent='PEKAT (>58%)'; tEl.style.color='var(--wn)';
    }else if(v>=thr[i]){
      brEl.className='bar act'; tEl.textContent='AKTIF (>'+thr[i]+'%)'; tEl.style.color='var(--ok)';
    }else if(m>=14){
      brEl.className='bar'; tEl.textContent='TEPI TIPIS'; tEl.style.color='var(--ac)';
    }else{
      brEl.className='bar'; tEl.textContent='PUTIH (<14%)'; tEl.style.color='var(--mt)';
    }
  }

  if(d.zn!==undefined){
    document.querySelectorAll('#zRow .zcell').forEach(el=>{
      el.classList.toggle('on', parseInt(el.dataset.z,10)===d.zn);
    });
  }

  const ud=d.ud, udr=(d.udr!==undefined)?d.udr:ud, ub=(d.ub!==undefined)?d.ub:20.0, uh=(d.uh!==undefined)?d.uh:0;
  document.getElementById('vUD').textContent=ud>=900?'LAPANG':ud.toFixed(1)+' cm';
  document.getElementById('vUDR').textContent=udr>=900?'TIMEOUT':udr.toFixed(1)+'cm';
  document.getElementById('vUB').textContent=ub.toFixed(1);
  document.getElementById('vUH').textContent=uh;
  document.getElementById('uTick').style.left=Math.max(2, Math.min(98, Math.round((1 - Math.min(ub,50)/50)*100)))+'%';
  const uBar=document.getElementById('uBar');
  const uSt=document.getElementById('vUSt');
  if(ud>=900){
    uBar.style.width='0%'; uBar.className='bar';
    uSt.textContent='AMAN'; uSt.style.color='var(--mt)';
  }else{
    const prox=Math.max(5, Math.min(100, Math.round((1 - Math.min(ud,50)/50)*100)));
    uBar.style.width=prox+'%';
    if(ud<=13.0){
      uBar.className='bar rev'; uSt.textContent='DARURAT <13cm'; uSt.style.color='var(--no)';
    }else if(uh>=3){
      uBar.className='bar blk'; uSt.textContent='PICU HINDAR!'; uSt.style.color='var(--wn)';
    }else if(ud<=ub){
      uBar.className='bar act'; uSt.textContent='TERDETEKSI'; uSt.style.color='var(--ok)';
    }else{
      uBar.className='bar'; uSt.textContent='JAUH'; uSt.style.color='var(--ac)';
    }
  }
  document.getElementById('vUK').textContent=d.uk>=900?'BYPASS':d.uk.toFixed(1)+' cm';

  observeWallStatus(d);
  if(d.rev && (!sameWallConfig(currentConfig,d) || d.rev!==curRev) &&
     !busyReq && !pendingSettings.size && !settingsRequest && !statusConfigLoad){
    statusConfigLoad=loadConfig().finally(()=>{statusConfigLoad=null;});
  }
}

async function loadConfig(){
  const version=++configRequestVersion;
  try{
    const c=await fetchJSON('/config',{},2000,1);
    if(version!==configRequestVersion || pendingSettings.size || settingsRequest) return;
    curRev=c.rev;
    currentConfig=c;
    // flushSettings may fetch a snapshot before the profile or reset takes effect.
    if(!powerChanging)resetPower(c);
    if(wallMeasurement && !sameWallConfig(wallMeasurement.config,c))
      clearWallMeasurement('Setelan atau sesi robot berubah. Ulangi Run.');
    if(c.session){
      document.getElementById('wallThreshold').textContent='Ambang dasar '+c.bdp+' cm · AUTO '+c.ub+' cm';
      document.getElementById('wallFactors').textContent='Faktor belok maju · Kiri '+c.wcl+'% · Kanan '+c.wcr+'%';
    }
    renderWallCorrection();
    ['pw','bal','kp','kd','kt','lu','dl','rm','mkf','bdp','tout','tpas','ws1','ws2','ws3','wspd','tpush','tmund','mdk','mdl'].forEach(k=>{
      if(c[k]!==undefined){
        const el=document.getElementById(k); if(el)el.value=c[k];
        const lb=document.getElementById('l_'+k); if(lb)lb.textContent=c[k];
      }
    });
    ['lr','mt','bcab','sfin'].forEach(k=>{if(c[k]!==undefined){const el=document.getElementById(k);if(el)el.checked=!!c[k];}});
    if(c.cw && c.cb){
      for(let i=0;i<3;i++){
        const el=document.getElementById('c'+i);
        if(el) el.textContent='W:'+c.cw[i]+' B:'+c.cb[i];
      }
    }
    if(c.prof){
      document.getElementById('profList').innerHTML=['A','B','C'].map((s,idx)=>{
        const status=c.prof[idx];
        const tersimpan=status===1;
        const info=(tersimpan&&c.pinfo&&c.pinfo[idx])?c.pinfo[idx]:'';
        const akt=(tersimpan&&activeProf===s)?' <span class="pill sig" style="font-size:10px;padding:1px 6px">AKTIF</span>':'';
        return `<div class="row" style="background:var(--bg);border:1px solid ${tersimpan&&activeProf===s?'var(--ok)':'var(--bd)'};padding:8px 10px;border-radius:8px">
          <div>
            <div><b>Profil ${s}</b>${akt} <span class="sub">${['Kosong','Tersimpan','Rusak'][status]}</span></div>
            ${info?`<div class="sub mono" style="font-size:10.5px">${info}</div>`:''}
          </div>
          <div style="display:flex;gap:5px;flex-shrink:0">
            <button class="btn" style="padding:5px 8px" onclick="prof('save','${s}')">${status===0?'Simpan':'Timpa'}</button>
            <button class="btn pri" style="padding:5px 8px" ${tersimpan?'':'disabled'} onclick="prof('load','${s}')">Muat</button>
            <button class="btn no" style="padding:5px 8px" ${status!==0?'':'disabled'} onclick="prof('clear','${s}')">Hapus</button>
          </div>
        </div>`;
      }).join('');
    }
  }catch(e){}
}

function pollInterval(){
  return isRun||isMan||motionPending||activePad||manualWanted||activeTab===8?320:1200;
}

function schedulePoll(delay=pollInterval()){
  clearTimeout(pollTmr);
  pollTmr=null;
  if(document.hidden)return;
  if(pollInFlight){if(delay===0)pollResumeImmediate=true;return;}
  pollResumeImmediate=false;
  pollTmr=setTimeout(()=>{pollTmr=null;pollLoop();},delay);
}

async function pollLoop(){
  if(document.hidden || pollInFlight)return;
  pollInFlight=true;
  const controller=new AbortController();
  pollController=controller;
  try{
    if(!busyReq){
      const t0=Date.now();
      const version=commandVersion;
      try{
        const d=await fetchJSON('/status',{signal:controller.signal},1500,0);
        if(version===commandVersion && !busyReq && !document.hidden){
          const lat=Math.max(1,Date.now()-t0);
          const sig=document.getElementById('bSig');
          sig.textContent=(d.rssi?d.rssi+'dBm · ':'')+lat+'ms';
          sig.style.color=(lat>450)?'var(--wn)':'var(--ok)';
          const moving=!!d.run||!!d.man;
          applyStatus(d);
          if(activeTab===6){
            if(lastHistoryRun===null)lastHistoryRun=moving;
            else if(lastHistoryRun && !moving){
              if(historyLoading || document.hidden || activeTab!==6)historyRefreshPending=true;
              else loadRunHistory();
            }
            if(moving && Date.now()-historyLastLoad>=2400)loadRunHistory();
            lastHistoryRun=moving;
          }
        }
      }catch(e){
        if(!document.hidden && !controller.signal.aborted){
          document.getElementById('bSig').textContent='Belum terkonfirmasi';
          document.getElementById('bSig').style.color='var(--no)';
        }
      }
    }
  }finally{
    if(pollController===controller)pollController=null;
    pollInFlight=false;
    if(!document.hidden){
      const resume=pollResumeImmediate;
      pollResumeImmediate=false;
      schedulePoll(resume?0:pollInterval());
    }
  }
}

function step(k,d){
  const el=document.getElementById(k);
  const st=parseFloat(el.step)||0.01;
  const dec=st<0.1?2:(st<1?1:0);
  const nv=Math.max(parseFloat(el.min),Math.min(parseFloat(el.max),parseFloat(el.value)+d)).toFixed(dec);
  el.value=nv; sp(k,nv);
}

function sp(k,v){
  const lb=document.getElementById('l_'+k); if(lb)lb.textContent=v;
  pendingSettings.set(k,v);
  resetPower(null);
  clearWallMeasurement('Setelan diubah. Ulangi Run.');
  renderWallCorrection();
  clearTimeout(slTmr);
  if(!writingWallCorrection)
    slTmr=setTimeout(()=>flushSettings().catch(()=>showToast('Gagal mengirim setelan.',false)),140);
}

async function flushSettings(){
  clearTimeout(slTmr);
  if(!settingsRequest && pendingSettings.size){
    const request=(async()=>{
      while(pendingSettings.size){
        const [k,v]=pendingSettings.entries().next().value;
        const res=await fetchJSON('/set?k='+encodeURIComponent(k)+'&v='+encodeURIComponent(v),{method:'POST'},1800,1);
        if(pendingSettings.get(k)===v) pendingSettings.delete(k);
        curRev=res.rev||curRev;
      }
    })();
    settingsRequest=request;
  }
  const request=settingsRequest;
  if(!request){if(settingsRefreshRequest)await settingsRefreshRequest;return;}
  try{await request;}
  finally{if(settingsRequest===request)settingsRequest=null;}
  if(pendingSettings.size)return flushSettings();
  if(!settingsRefreshRequest)
    settingsRefreshRequest=loadConfig().finally(()=>{settingsRefreshRequest=null;});
  await settingsRefreshRequest;
}

function toggleRun(){
  if(isRun || motionPending || activePad || manualWanted){
    stopManual();
  } else {
    cmd('start');
  }
}

async function cmd(c){
  if(busyReq || manualWanted==='stop') return;
  const version=++commandVersion;
  motionPending=c.startsWith('uji_') || ['start','start_mission','teslurus','tes180','tes_av_l','tes_av_r','cal'].includes(c);
  if(motionPending){
    document.getElementById('btnRun').textContent='STOP';
    schedulePoll(0);
  }
  busyReq=true; showToast('Mengirim perintah...');
  if(c==='reset')beginPowerChange();
  renderWallCorrection();
  try{
    await flushSettings();
    if(version!==commandVersion) return;
    const dir=document.getElementById('wallDir').value;
    commandRequest=fetchJSON('/cmd?c='+encodeURIComponent(c)+'&dir='+dir,{method:'POST',headers:{'X-Robot-Editor':'1'}},2000);
    const res=await commandRequest;
    if(version!==commandVersion) return;
    isRun=!!res.run; isMan=!!res.man;
    const br=document.getElementById('btnRun');
    br.textContent=isRun?'STOP':'START';
    br.className='btn-run'+(isRun?' stop':'');
    document.getElementById('msgBar').textContent=res.msg||'OK';
    showToast(res.msg||'OK',res.ok);
    if(res.ok && wallTests[c]){
      clearWallMeasurement('Memeriksa setelan untuk hasil uji…');
      if(!sameWallConfig(currentConfig,res)) await loadConfig();
      if(version===commandVersion && sameWallConfig(currentConfig,res)){
        setWallMeasurement(c,dir,res.wallRun,currentConfig);
      }
    }else if(c!=='reset' && res.rev && res.rev!==curRev) loadConfig();
  }catch(e){
    showToast('Gagal mengirim perintah.',false);
  }finally{
    if(c==='reset')await finishPowerChange();
    commandRequest=null; motionPending=false; busyReq=false; renderWallCorrection();
    if(isRun||isMan)schedulePoll(0);
  }
}

async function prof(act,slot){
  if(busyReq || (act==='clear' && !confirm('Hapus setelan di Profil '+slot+'?'))) return;
  busyReq=true;
  ++configRequestVersion;
  if(act==='load')beginPowerChange();
  showToast('Memproses Profil '+slot+'...');
  try{
    await flushSettings();
    const res=await fetchJSON('/profile?a='+act+'&s='+slot,{method:'POST'},2000);
    if(res.ok){
      if(act==='save' || act==='load') activeProf=slot;
      else if(act==='clear' && activeProf===slot) activeProf='';
    }
    document.getElementById('msgBar').textContent=res.msg;
    showToast(res.msg,res.ok);
  }catch(e){showToast('Gagal mengakses profil atau mengirim setelan.',false);}
  finally{
    if(act==='load')await finishPowerChange();
    else await loadConfig();
    busyReq=false;
  }
}

async function sendManual(){
  if(manualBusy || !manualWanted) return;
  manualBusy=true;
  const action=manualWanted;
  manualSent=action;
  try{
    const response=await fetch('/manual?a='+action,{method:'POST',cache:'no-store',keepalive:true,signal:AbortSignal.timeout(800)});
    if(!response.ok && manualWanted===action){
      if(activePad) releasePad();
      showToast('Kendali manual gagal. Cek status robot.',false);
    }
  }catch(e){
    if(action==='stop') showToast('Perintah STOP gagal dikirim.',false);
  }finally{
    manualBusy=false;
    if((action==='stop' || action==='release') && manualWanted===action) manualWanted=null;
    if(manualWanted && manualWanted!==manualSent) sendManual();
  }
}

function releasePad(){
  if(!activePad) return;
  activePad.classList.remove('on');
  activePad=null;
  manualWanted='release';
  sendManual();
}

function stopManual(){
  const version=++commandVersion;
  const outstanding=commandRequest;
  if(activePad) activePad.classList.remove('on');
  activePad=null;
  manualWanted='stop';
  sendManual();
  if(outstanding) outstanding.catch(()=>{}).then(()=>{
    if(commandVersion!==version) return;
    manualWanted='stop';
    sendManual();
  });
}

setInterval(sendManual,180);
window.addEventListener('blur',releasePad);
document.addEventListener('visibilitychange',()=>{
  if(document.hidden){
    clearTimeout(pollTmr);
    pollTmr=null;
    pollResumeImmediate=false;
    pollController?.abort();
    releasePad();
  }else{
    pollResumeImmediate=true;
    schedulePoll(0);
    flushHistoryRefresh();
  }
});
document.querySelectorAll('.gbtn').forEach(b=>{
  const action=b.dataset.m;
  if(action==='stop'){
    b.addEventListener('click',stopManual);
    return;
  }
  const begin=()=>{
    if(activePad || manualWanted==='stop') return;
    activePad=b;
    b.classList.add('on');
    manualWanted=action;
    schedulePoll(0);
    sendManual();
  };
  b.addEventListener('pointerdown',e=>{
    if(!e.isPrimary || e.button!==0) return;
    e.preventDefault();
    b.setPointerCapture(e.pointerId);
    begin();
  });
  ['pointerup','pointercancel','lostpointercapture','blur'].forEach(event=>{
    b.addEventListener(event,()=>{if(activePad===b) releasePad();});
  });
  b.addEventListener('keydown',e=>{
    if(e.key===' ' || e.key==='Enter'){e.preventDefault();if(!e.repeat) begin();}
  });
  b.addEventListener('keyup',e=>{
    if((e.key===' ' || e.key==='Enter') && activePad===b){e.preventDefault();releasePad();}
  });
});

tab(8); loadConfig(); pollLoop();
</script></body></html>
)rawliteral";

#endif
