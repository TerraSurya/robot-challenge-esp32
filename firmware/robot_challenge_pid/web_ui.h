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
      <div class="sub mono">Tahap:#<b id="vStg">1</b><span id="vLck"></span> · Kotak:#<b id="vHit">0</b>/2 · Wall:#<b id="vObs">0</b>/2 · Zona:<b id="vSub">Z0-TB</b> (<span id="vPos">0.00</span>cm)</div>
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

  <!-- MAPPING 3 SENSOR ULTRASONIK (KIRI · DEPAN · KANAN) -->
  <div class="grid3">
    <div class="card" id="cardUL">
      <div class="row"><span class="lbl">US Kiri</span><span id="vUK" class="val mono">-</span></div>
      <div class="bar-bg"><div id="uTickL" class="tick" style="left:74%"></div><div id="uBarL" class="bar" style="width:0%"></div></div>
      <div class="sub mono" style="font-size:10px;margin-top:4px">Raw:<b id="vUKR">-</b></div>
      <div class="sub mono" style="font-size:10px"><b id="vUKSt">SIAGA</b></div>
    </div>
    <div class="card" id="cardUD">
      <div class="row"><span class="lbl">US Depan</span><span id="vUD" class="val mono">-</span></div>
      <div class="bar-bg"><div id="uTick" class="tick" style="left:60%"></div><div id="uBar" class="bar" style="width:0%"></div></div>
      <div class="sub mono" style="font-size:10px;margin-top:4px">Raw:<b id="vUDR">-</b> · B:<b id="vUB">20.0</b></div>
      <div class="sub mono" style="font-size:10px">Hit:<b id="vUH">0</b>/2 · <b id="vUSt">AMAN</b></div>
    </div>
    <div class="card" id="cardUR">
      <div class="row"><span class="lbl">US Kanan</span><span id="vUR" class="val mono">-</span></div>
      <div class="bar-bg"><div id="uTickR" class="tick" style="left:74%"></div><div id="uBarR" class="bar" style="width:0%"></div></div>
      <div class="sub mono" style="font-size:10px;margin-top:4px">Raw:<b id="vURR">-</b></div>
      <div class="sub mono" style="font-size:10px"><b id="vURSt">SIAGA</b></div>
    </div>
  </div>

  <details>
    <summary style="color:var(--ac);font-weight:600">📖 Cara Membaca Mapping Sensor &amp; Roda (Klik untuk buka) <span>▾</span></summary>
    <ul class="guide">
      <li><b>Kecepatan Roda (Skala 0–10):</b> <b>0.0 = Berhenti total</b>, <b>3.0 &amp; 5.0 = Keduanya bergerak</b> (kiri lebih pelan, kanan lebih cepat), negatif = mundur. PWM asli (0–255) juga ditampilkan di sebelahnya.</li>
      <li><b>Sensor Garis (Kiri/Tengah/Kanan):</b> Angka besar = <b>Gelap Aktif (%)</b> setelah deadband. <b>Mentah (%)</b> = pembacaan sebelum deadband 14%. Garis putih di bar menandai ambang aktif (<b>12%/14%</b>) dan garis pekat (<b>58%</b>).</li>
      <li><b>3 Sensor Ultrasonik (Kiri 19/21 · Depan 5/18 · Kanan 22/23):</b> Saat Line Following hanya <b>US Depan</b> yang aktif (0 overhead). Saat <b>Mode Wall</b>, sensor sisi dinding menyusuri obstacle (berangkat: <b>US Kanan</b>, pulang: <b>US Kiri</b>) dan sisi lawan menjadi <b>GUARD</b> anti-serempet.</li>
      <li><b>Kotak &amp; Wall (#0/2):</b> Penghitung kotak yang sudah didorong dan wall 30cm yang dilewati. Klik <b>↺ Ulang Misi (0)</b> untuk mengulang hitungan dari 0.</li>
    </ul>
  </details>

  <div class="row">
    <span id="msgBar" class="sub" style="color:var(--wn);flex:1">Menghubungkan ke ESP32...</span>
    <button class="btn" style="padding:5px 10px;font-size:11.5px" onclick="cmd('rmisi')">↺ Ulang Misi (0)</button>
  </div>

  <!-- PEMILIH TAHAP MISI & LOCK TESTING -->
  <div class="card" style="padding:8px 10px">
    <div class="row" style="margin-bottom:5px">
      <span class="lbl" style="font-size:11.5px">🎯 Tahap Awal START (Otomatis Mulai Dari Sini)</span>
      <span style="display:flex;gap:4px;align-items:center"><span id="usModeBadge" class="pill mono">US: TENGAH (F1)</span><span id="stgBadge" class="pill mono">Tahap #1</span></span>
    </div>
    <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:5px">
      <button id="stgB1" class="btn pri" style="padding:6px 3px;font-size:10.5px" onclick="setStageStart(1)">#1 Mundur+Kiri</button>
      <button id="stgB2" class="btn" style="padding:6px 3px;font-size:10.5px" onclick="setStageStart(2)">#2 Putar 180°</button>
      <button id="stgB3" class="btn" style="padding:6px 3px;font-size:10.5px" onclick="setStageStart(3)">#3 Belok Kanan</button>
      <button id="stgB4" class="btn" style="padding:6px 3px;font-size:10.5px" onclick="setStageStart(4)">#4 Finish</button>
    </div>
    <label class="chk" style="margin-top:6px"><input type="checkbox" id="stlck" onchange="sp('stlck',this.checked?1:0)"> <span><b>🔒 Kunci Tahap Ini</b> (Saat testing, tetap ulang di tahap terpilih tanpa harus ulang dari #1)</span></label>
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
      <div class="lbl" style="margin-bottom:6px;color:var(--wn)">🧱 Wall Follower Reaktif (Sensor-Driven 3-US)</div>
      <div class="sub" style="margin-bottom:8px">Sensor Kiri &amp; Kanan <b>hanya aktif di Mode Wall</b>. Alur berbasis sensor: <b>Depan Detect &rarr; Berhenti &rarr; Swing s/d Depan Lega</b> (+ Auto Back-Off jika masih detect) &rarr; <b>Susur Koridor 10–14 cm &amp; Pelurus Sudut Otomatis</b> s/d Samping Lepas &rarr; <b>Clearance &amp; Perpendicular-Lock Swing</b> &rarr; <b>Ketemu Garis Pasti Belok Kiri/Kanan</b>.</div>

      <div class="msec" style="margin-bottom:9px">
        <div class="row">
          <span class="lbl" style="font-size:11.5px">Live Telemetry Auto-Lock Wall</span>
          <span id="wTelSide" class="pill mono">SIAGA</span>
        </div>
        <div class="sub mono" style="margin-top:4px">
          Target AUTO:<b id="wTelSp">13.0</b> cm · Err:<b id="wTelErr">0.00</b> · PID:<b id="wTelPid">0.0</b> · Sudut:<b id="wTelCrn">0</b> · Garis:<b id="wTelLine">SIAP</b> · Ambang:<b id="wTelUb">20.0</b> cm
        </div>
      </div>

      <label class="row" style="margin-bottom:6px"><span class="lbl">Arah untuk Uji Front-Swing / 90°</span>
        <select id="wallDir"><option value="l">Kiri (Start)</option><option value="r">Kanan (Balik)</option></select>
      </label>

      <div class="row"><span class="lbl">Jarak Mulai Belok Depan (cm)</span><div class="step"><button onclick="step('bdp',-0.5)">-</button><span id="l_bdp" class="mono">20.0</span><button onclick="step('bdp',0.5)">+</button><button class="btn run-test" onclick="cmd('uji_bdp')" aria-label="Uji jarak mulai belok depan">Run</button></div></div>
      <input id="bdp" type="range" min="10" max="32" step="0.5" oninput="sp('bdp',this.value)">
      <div class="opt-note wn">
        <b>📌 Dipakai ketika:</b> Robot terlambat mendeteksi muka Wall 30cm (terlalu mepet saat mulai swing) atau mulai menghindar terlalu jauh.<br>
        <b>💡 Sebaiknya:</b> Standar <b>20.0 cm</b>. Naikkan ke <b>21–24 cm</b> jika hidung hampir menyerempet muka kotak.
      </div>

      <div class="opt-note ok" style="margin-top:8px">
        <b>⚡ Kecepatan Jalan Susur Wall = Tenaga Jalan Tab 1:</b> Saat menyusur lurus &amp; clearance bodi, robot otomatis memakai kecepatan default Tab 1 (<b>Tenaga Jalan</b>) lalu <b>berhenti penuh</b> setiap sebelum belok <b>Front-Swing pelan</b> di bawah.
      </div>

      <div class="row" style="margin-top:8px"><span class="lbl">Kecepatan Front-Swing Pelan (PWM)</span><div class="step"><button onclick="step('wswg',-2)">-</button><span id="l_wswg" class="mono">68</span><button onclick="step('wswg',2)">+</button><button class="btn run-test" onclick="cmd('uji_wswing')" aria-label="Uji kecepatan front swing">Run</button></div></div>
      <input id="wswg" type="range" min="52" max="130" step="2" oninput="sp('wswg',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Ayunan bodi depan saat belok wall (setelah berhenti) masih terlalu cepat atau kurang tenaga.<br>
        <b>💡 Sebaiknya:</b> Standar <b>68</b> (pelan &amp; halus agar pembacaan 40 Hz sensor US samping maksimal saat mengunci dinding).
      </div>

      <div class="row" style="margin-top:8px"><span class="lbl">Batas Aman / Uji Front-Swing 90° (ms)</span><div class="step"><button onclick="step('tbw',-20)">-</button><span id="l_tbw" class="mono">820</span><button onclick="step('tbw',20)">+</button><button class="btn run-test" onclick="cmd('uji_wswing')" aria-label="Uji front swing 90 derajat">Run</button></div></div>
      <input id="tbw" type="range" min="250" max="1800" step="20" oninput="sp('tbw',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Saat misi nyata, belok awal mengikuti <b>US Depan lega</b> &amp; belok sudut mengikuti <b>US Samping detect</b> tanpa menunggu timer. Nilai ini menjadi <b>batas aman maks ~90°</b> (bila dinding samping habis) &amp; durasi tombol <b>Run</b> tes swing.<br>
        <b>💡 Sebaiknya:</b> Standar <b>820 ms</b> (sesuaikan hingga tombol <b>Run</b> berayun pas ~90°).
      </div>

      <div class="row" style="margin-top:8px"><span class="lbl">Respons Belok Wall / Kp Wall</span><div class="step"><button onclick="step('kpw',-0.1)">-</button><span id="l_kpw" class="mono">2.40</span><button onclick="step('kpw',0.1)">+</button></div></div>
      <input id="kpw" type="range" min="0.20" max="4.00" step="0.10" oninput="sp('kpw',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Robot lambat kembali ke koridor <b>10–14 cm</b> saat keluar terlalu dekat/jauh (naikkan) atau agresif memantul (turunkan).<br>
        <b>💡 Sebaiknya:</b> Standar <b>2.40</b> (di dalam 10–14 cm otomatis melembut anti zig-zag).
      </div>

      <div class="row" style="margin-top:8px"><span class="lbl">Pelurus Sudut Wall / Kd Wall</span><div class="step"><button onclick="step('kdw',-0.05)">-</button><span id="l_kdw" class="mono">0.85</span><button onclick="step('kdw',0.05)">+</button></div></div>
      <input id="kdw" type="range" min="0.00" max="2.50" step="0.05" oninput="sp('kdw',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Hidung robot masih menabrak atau melenceng saat keluar belokan miring (naikkan untuk memperkuat <i>Heading-Rate Straightener</i>).<br>
        <b>💡 Sebaiknya:</b> Standar <b>0.85</b>. Naikkan ke <b>0.95–1.20</b> bila sudut belok awal sering tidak pas.
      </div>

      <div class="row" style="margin-top:8px"><span class="lbl">Jeda Lewati Sudut / Clearance Bodi (ms)</span><div class="step"><button onclick="step('wclr',-10)">-</button><span id="l_wclr" class="mono">340</span><button onclick="step('wclr',10)">+</button><button class="btn run-test" onclick="cmd('uji_wsudut')" aria-label="Uji clearance dan front swing 90 derajat sudut wall">Run</button></div></div>
      <input id="wclr" type="range" min="80" max="900" step="10" oninput="sp('wclr',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Karena bodi panjang &amp; sensor US di depan, setelah US lewat ujung kotak roda belakang masih harus maju sebelum Front-Swing. Naikkan bila roda belakang menyenggol sudut kotak; turunkan bila beloknya terlalu jauh lewat sudut.<br>
        <b>💡 Sebaiknya:</b> Standar <b>340 ms</b>. Klik <b>Run</b> untuk tes urutan <i>Maju Clearance (Tab 1) &rarr; Berhenti Penuh &rarr; Front-Swing Pelan 90°</i> secara langsung.
      </div>

      <!-- [ARCHIVE SETPOINT/WALL_SPEED/ARC CORNER] Slider wspd (diganti kecepatan Tab 1), spw (Auto-Lock) & wfd disembunyikan agar kompatibilitas config tetap terjaga -->
      <div style="display:none">
        <span id="l_wspd">92</span><input id="wspd" type="range" min="60" max="175" step="2" value="92">
        <span id="l_spw">13.0</span><input id="spw" type="range" min="7" max="22" step="0.5" value="13.0">
        <span id="l_wfd">0.68</span><input id="wfd" type="range" min="0.45" max="0.85" step="0.02" value="0.68">
      </div>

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
      <div class="sub">Dipakai untuk <b>Pivot 90° sudut Wall</b>, putar keluar, &amp; Putar 180°. Pastikan pas 90° lewat tombol <b>Uji 90°</b>.</div>

      <div class="wiz" style="margin-top:9px">
        <button class="btn" onclick="cmd('tes_av_l')">🧪 Tes Hindar Kiri (Start)</button>
        <button class="btn" onclick="cmd('tes_av_r')">🧪 Tes Hindar Kanan (Balik)</button>
      </div>
      <div class="wiz" style="margin-top:7px">
        <button class="btn pri" onclick="cmd('run_wall_l')">🧱 Susur Kiri (s/d Garis)</button>
        <button class="btn pri" onclick="cmd('run_wall_r')">🧱 Susur Kanan (s/d Garis)</button>
      </div>
      <div class="opt-note ok">
        <b>📌 Bedanya 2 baris tombol di atas:</b><br>
        • <b>🧪 Tes Hindar Kiri / Kanan:</b> Menjalankan mode Wall murni berbasis sensor lalu otomatis <b>kunci garis &amp; lanjut mengikuti garis</b>.<br>
        • <b>🧱 Susur Kiri / Kanan (s/d Garis):</b> Menyusur dinding dengan menjaga jarak aman lalu otomatis <b>mengakhiri Mode Wall &amp; berhenti tepat di garis</b> begitu sensor line menyentuh garis hitam!
      </div>

      <!-- [ARCHIVE STATIC WALL] Kontrol wall trapesium statis & panel koreksi/tenaga lama dikomentari (tidak dihapus).
           Versi penuh dapat dilihat di git branch: archive/static-wall-main
      <div class="row"><span class="lbl">Sudut Belok 1: Keluar Arena (°)</span><input id="ws1" ...></div>
      <div class="row"><span class="lbl">Durasi Maju 1: Buka Jalur (ms)</span><input id="tout" ...></div>
      <div class="row"><span class="lbl">Sudut Belok 2: Sejajar Wall (°)</span><input id="ws2" ...></div>
      <div class="row"><span class="lbl">Durasi Maju 2: Lewati Wall 30cm (ms)</span><input id="tpas" ...></div>
      <div class="row"><span class="lbl">Sudut Belok 3: Kembali Cari Garis (°)</span><input id="ws3" ...></div>
      <section id="wallCorrectionTitle">Koreksi dari hasil ukur (static)</section>
      <section id="powerTitle">Cek tenaga (static)</section>
      -->
    </div>

    <div class="card">
      <div class="lbl" style="margin-bottom:6px;color:var(--ac)">⬛ Garis Hitam Horizontal (3 Tahap: #1 → #2 → #3)</div>
      <div class="sub" style="margin-bottom:8px">Deteksi <i>Windowed 3-Sensor + Pre-Brake</i> (tahan banting meski masuk miring): <b>#1</b> Dorong → Mundur → Belok Kiri · <b>#2</b> Dorong → Mundur Aman → Putar 180° · <b>#3</b> Rem &amp; Berhenti Finish.</div>
      <div class="row"><span class="lbl">Durasi Dorong Kotak / x (ms)</span><div class="step"><button onclick="step('tpush',-20)">-</button><span id="l_tpush" class="mono">120</span><button onclick="step('tpush',20)">+</button></div></div>
      <input id="tpush" type="range" min="0" max="600" step="20" oninput="sp('tpush',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Robot mendorong kotak dari garis horizontal masuk ke area target (#1 dan #2).<br>
        <b>💡 Sebaiknya:</b> Standar <b>120 ms</b> (pakai tenaga dorong konstan agar tidak berubah walau <i>Kecepatan Jalan</i> diubah). Isi <b>0</b> jika ingin langsung rem di garis.
      </div>

      <div class="row" style="margin-top:8px"><span class="lbl">Batas Maks Mundur Tahap #1 (ms)</span><div class="step"><button onclick="step('tmund',-50)">-</button><span id="l_tmund" class="mono">2000</span><button onclick="step('tmund',50)">+</button></div></div>
      <input id="tmund" type="range" min="200" max="2500" step="50" oninput="sp('tmund',this.value)">
      <label class="chk"><input type="checkbox" id="bcab" checked onchange="sp('bcab',this.checked?1:0)"> <span><b>Belok kiri masuk cabang setelah mundur #1</b> (matikan hanya jika tes mundur lurus)</span></label>

      <div class="row" style="margin-top:8px"><span class="lbl">Mundur Aman Sebelum Putar 180° Tahap #2 (ms)</span><div class="step"><button onclick="step('taman',-20)">-</button><span id="l_taman" class="mono">220</span><button onclick="step('taman',20)">+</button></div></div>
      <input id="taman" type="range" min="0" max="600" step="20" oninput="sp('taman',this.value)">
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Bodi/kotak di Tahap #2 masih tersenggol saat mulai putar balik 180°. Naikkan +40 ms jika perlu ruang mundur lebih lega.
      </div>

      <label class="row" style="margin-top:8px"><span class="lbl">Arah Putar Balik 180° (Tahap #2)</span>
        <select id="pdir" onchange="sp('pdir',this.value)">
          <option value="1">Kanan (CW · Bawaan)</option>
          <option value="-1">Kiri (CCW)</option>
        </select>
      </label>

      <label class="row" style="margin-top:8px"><span class="lbl">Penanda Finish (Tahap #4)</span>
        <select id="mfin" onchange="sp('mfin',this.value)">
          <option value="1">Garis Hitam Horizontal #4 (Bawaan)</option>
          <option value="0">Garis Hitam #4 atau Area Putih</option>
          <option value="2">Area Putih Saja</option>
        </select>
      </label>

      <div class="wiz" style="margin-top:9px">
        <button class="btn" onclick="cmd('tes_t1')">🧪 Uji #1 (Dorong→Mundur→Kiri)</button>
        <button class="btn" onclick="cmd('tes_t2')">🧪 Uji #2 (Dorong→Aman→180°)</button>
      </div>

      <label class="chk"><input type="checkbox" id="sfin" checked onchange="sp('sfin',this.checked?1:0)"> <span><b>Berhenti otomatis di Finish (#4)</b></span></label>
      <div class="opt-note">
        <b>📌 Dipakai ketika:</b> Robot harus langsung mengerem &amp; berhenti di garis horizontal ke-4 (Finish).<br>
        <b>💡 Sebaiknya:</b> <b>Centang (ON)</b> saat lomba penuh maupun tes Finish #4.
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
        <li><b>Menyerempet muka/sudut depan Wall 30cm:</b> Naikkan <b>Jarak Mulai Belok Depan (bdp)</b> ke 21–24 cm di Tab 3, atau perpanjang <b>Durasi Front-Swing 90° (tbw)</b> agar ayunan cukup lebar.</li>
        <li><b>Goyang kiri-kanan saat menyusuri dinding:</b> Turunkan <b>Kp Wall</b> (-0.15) atau naikkan <b>Kd Wall</b> (+0.10) di Tab 3. Uji pakai tombol <b>🧱 Susur Kiri/Kanan Saja</b>.</li>
        <li><b>Roda belakang menyenggol sudut kotak saat Front-Swing 90°:</b> Naikkan <b>Clearance Bodi (wclr)</b> (+40–80 ms), lalu uji dengan <b>Run</b> pada <b>wclr</b> &amp; <b>tbw</b>.</li>
        <li><b>Kotak kurang masuk target:</b> Tambah <b>Durasi Maju Tanda Khusus (x)</b> (+40 ms) di Tab 3.</li>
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
    '<b>Tes 1 tahap tanpa ulang dari Start:</b> Gunakan pemilih <b>🎯 Tahap Awal START</b> (#1, #2, #3) &amp; centang <b>🔒 Kunci Tahap Ini</b>. Setiap tekan START robot langsung mulai dari tahap itu!',
    '<b>Pure Wall Following (Overdamped PD 12 cm):</b> Saat US tengah mendeteksi halangan (Fase 1 &amp; 2), sensor garis dimatikan <b>2 detik</b> lalu dinyalakan kembali agar langsung mendeteksi garis hitam &amp; belok (Kiri Fase 1 / Kanan Fase 2).',
    '<b>Uji garis horizontal (#1 / #2):</b> Klik <b>🧪 Uji #1</b> atau <b>🧪 Uji #2</b> di Tab 3 untuk menyetel <b>Dorong Kotak</b>, <b>Mundur #1</b>, dan <b>Mundur Aman #2</b>.'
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
  /* [ARCHIVE STATIC WALL] Grup tuning busur wall statis (dikomentari, arsip di branch archive/static-wall-main)
  ['Wall · Belok keluar','Atur busur pertama untuk menjauh dari halangan. Kedua roda tetap maju.',wallFields(1),'uji_ws1','Run belok keluar'],
  ['Wall · Sejajar','Atur busur kedua supaya badan robot sejajar dengan sisi Wall.',wallFields(2),'uji_ws2','Run belok sejajar'],
  ['Wall · Kembali','Atur busur kembali ke garis. Jika robot menyeberangi garis, cek fase ini sebelum mengubah fase keluar.',wallFields(3),'uji_ws3','Run belok kembali'],
  ['Wall · Kalibrasi','Faktor ini mengubah lama belok. Sudut di layar adalah target perkiraan dari durasi.',[
    ['wcl','Faktor durasi kiri','%',100,800,'Berlaku saat robot benar-benar membelok ke kiri. Naikkan jika sudut kiri kurang dan turunkan jika kebablasan.'],
    ['wcr','Faktor durasi kanan','%',100,800,'Berlaku saat robot benar-benar membelok ke kanan, termasuk fase sejajar pada Tes Hindar Kiri. Naikkan jika sudutnya kurang.']]],
  */
  ['Ikuti garis & Tikungan','Pengaturan ini bekerja saat robot mengikuti garis. Tes lurus membantu mengecek balans roda.',[
    ['slow','Pengurangan kecepatan saat belok','%',0,45,'Naikkan bila robot terlalu cepat masuk tikungan dan keluar garis. Turunkan bila robot melambat berlebihan.']], 'teslurus','Tes lurus'],
  ['Cari garis','Saat garis hilang, robot mencari dengan pulsa motor yang diselingi jeda.',[
    ['cp','PWM cari','PWM',62,145,'Besarnya tenaga setiap pulsa. Naikkan bila motor tidak bergerak. Turunkan bila robot meloncat terlalu jauh.'],
    ['con','Durasi pulsa','ms',30,500,'Berapa lama motor bergerak pada setiap pulsa. Pendekkan untuk koreksi kecil. Panjangkan bila robot perlu menyapu area lebih luas.'],
    ['coff','Jeda awal','ms',30,800,'Waktu antara pulsa di awal pencarian. Pendekkan agar robot lebih responsif. Panjangkan agar geraknya lebih tenang.'],
    ['ceco','Jeda hemat','ms',30,1000,'Jeda setelah pencarian berlangsung sekitar 6,8 detik. Panjangkan untuk mengurangi frekuensi pulsa.']], 'uji_cari','Run cari garis'],
  ['Tanda khusus','Uji mundur menunggu ketiga sensor mendeteksi hitam sebelum motor bergerak.',[
    ['blackms','Konfirmasi hitam','ms',15,1000,'Lama tiga sensor harus membaca hitam terus-menerus (standar cepat 22 ms). Naikkan bila noda sering memicu aksi. Turunkan bila tanda asli sering terlewat.'],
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

/* [ARCHIVE STATIC WALL] Helper koreksi hasil ukur manual & cek tenaga statis (tidak dihapus)
const wallTests={ ... };
... (arsip penuh di branch archive/static-wall-main)
*/
const wallTests={};
function sameWallConfig(a,b){ return a?.session && a.session===b?.session && a.rev===b.rev; }
function beginPowerChange(){}
function finishPowerChange(){ curRev=0; return loadConfig(); }
function resetPower(){}
function clearWallMeasurement(){}
function observeWallStatus(){}
function renderWallCorrection(){}
function setWallMeasurement(){}

function updateSideSensorUI(prefix, val, raw, sp, isWallSide, isGuardSide){
  const vEl=document.getElementById(prefix==='L'?'vUK':'vUR');
  const rEl=document.getElementById(prefix==='L'?'vUKR':'vURR');
  const bEl=document.getElementById('uBar'+prefix);
  const tEl=document.getElementById('uTick'+prefix);
  const sEl=document.getElementById(prefix==='L'?'vUKSt':'vURSt');
  const card=document.getElementById('cardU'+prefix);
  vEl.textContent=val>=900?'LAPANG':val.toFixed(1)+' cm';
  rEl.textContent=raw>=900?'OPEN':raw.toFixed(1)+'cm';
  tEl.style.left=Math.max(2, Math.min(98, Math.round((1 - Math.min(sp,50)/50)*100)))+'%';
  card.style.borderColor=isWallSide?'var(--ok)':isGuardSide?'var(--wn)':'var(--bd)';
  const tag=isWallSide?'WALL · ':isGuardSide?'GUARD · ':'';
  if(val>=900){
    bEl.style.width='0%'; bEl.className='bar';
    sEl.textContent=tag+'LAPANG'; sEl.style.color=isWallSide?'var(--wn)':'var(--mt)';
  }else{
    const prox=Math.max(5, Math.min(100, Math.round((1 - Math.min(val,50)/50)*100)));
    bEl.style.width=prox+'%';
    if(val<7.5){
      bEl.className='bar rev'; sEl.textContent=tag+'MEPET!'; sEl.style.color='var(--no)';
    }else if(val<=sp+4.0){
      bEl.className='bar act'; sEl.textContent=tag+'IDEAL'; sEl.style.color='var(--ok)';
    }else if(val<=22.0){
      bEl.className='bar blk'; sEl.textContent=tag+'TERBACA'; sEl.style.color='var(--wn)';
    }else{
      bEl.className='bar'; sEl.textContent=tag+'JAUH'; sEl.style.color='var(--ac)';
    }
  }
}

function applyStatus(d){
  isRun=!!d.run; isMan=!!d.man;
  document.getElementById('dot').className='dot'+(isRun?' on':'');
  const br=document.getElementById('btnRun');
  br.textContent=isRun?'STOP':'START';
  br.className='btn-run'+(isRun?' stop':'');
  document.getElementById('bSt').textContent=isMan?'MANUAL':d.st;
  document.getElementById('vHit').textContent=d.hit;
  document.getElementById('vObs').textContent=d.obs;
  if(d.stg!==undefined){
    document.getElementById('vStg').textContent=d.stg;
    document.getElementById('vLck').textContent=d.stlck?'🔒':'';
    const bdg=document.getElementById('stgBadge');
    if(bdg){
      const nm={1:'#1 Mundur+Kiri',2:'#2 Putar 180°',3:'#3 Belok Kanan',4:'#4 Finish'}[d.stg]||('Tahap #'+d.stg);
      bdg.textContent=nm+(d.stlck?' 🔒':'');
    }
  }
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
  document.getElementById('vUDR').textContent=udr>=900?'OPEN':udr.toFixed(1)+'cm';
  document.getElementById('vUB').textContent=ub.toFixed(1);
  document.getElementById('vUH').textContent=uh;
  document.getElementById('uTick').style.left=Math.max(2, Math.min(98, Math.round((1 - Math.min(ub,50)/50)*100)))+'%';
  const usm=(d.usm!==undefined)?d.usm:1;
  const wf=(d.wfase!==undefined)?d.wfase:1;
  const usBdg=document.getElementById('usModeBadge');
  if(usBdg){
    if(usm===0){
      usBdg.textContent='US: BYPASS OFF';
      usBdg.style.color='var(--wn)';
      usBdg.style.borderColor='var(--wn)';
    }else if(usm===2){
      usBdg.textContent='US: 3-US WALL (F'+wf+')';
      usBdg.style.color='var(--ok)';
      usBdg.style.borderColor='var(--ok)';
    }else{
      usBdg.textContent='US: TENGAH (F'+wf+')';
      usBdg.style.color='var(--ac)';
      usBdg.style.borderColor='var(--ac)';
    }
  }
  const uBar=document.getElementById('uBar');
  const uSt=document.getElementById('vUSt');
  if(d.run && usm===0){
    uBar.style.width='0%'; uBar.className='bar';
    uSt.textContent='BYPASS (OFF)'; uSt.style.color='var(--wn)';
  }else if(ud>=900){
    uBar.style.width='0%'; uBar.className='bar';
    uSt.textContent=(d.run && usm===1)?'TENGAH AKTIF':'AMAN';
    uSt.style.color=(d.run && usm===1)?'var(--ac)':'var(--mt)';
  }else{
    const prox=Math.max(5, Math.min(100, Math.round((1 - Math.min(ud,50)/50)*100)));
    uBar.style.width=prox+'%';
    if(ud<=13.0){
      uBar.className='bar rev'; uSt.textContent='DARURAT!'; uSt.style.color='var(--no)';
    }else if(uh>=2){
      uBar.className='bar blk'; uSt.textContent='PICU HINDAR!'; uSt.style.color='var(--wn)';
    }else if(ud<=ub){
      uBar.className='bar act'; uSt.textContent='TERDETEKSI'; uSt.style.color='var(--ok)';
    }else{
      uBar.className='bar'; uSt.textContent='JAUH'; uSt.style.color='var(--ac)';
    }
  }
  const activeSp=(d.wsp!==undefined)?Number(d.wsp):((currentConfig&&currentConfig.spw)?Number(currentConfig.spw):13.0);
  const ws=(d.wside!==undefined)?d.wside:0;
  updateSideSensorUI('L', d.uk!==undefined?d.uk:999, d.ukr!==undefined?d.ukr:999, activeSp, ws<0, ws>0);
  updateSideSensorUI('R', d.ur!==undefined?d.ur:999, d.urr!==undefined?d.urr:999, activeSp, ws>0, ws<0);
  const wSideEl=document.getElementById('wTelSide');
  if(wSideEl){
    wSideEl.textContent=ws<0?'SUSUR US KIRI':ws>0?'SUSUR US KANAN':(d.run && d.usm===0)?'US BYPASS':(d.run && d.usm===1)?'US TENGAH':'SIAGA';
    wSideEl.style.color=ws!==0?'var(--ok)':'var(--mt)';
    document.getElementById('wTelSp').textContent=activeSp.toFixed(1);
    document.getElementById('wTelErr').textContent=(d.werr!==undefined)?d.werr.toFixed(2):'0.00';
    document.getElementById('wTelPid').textContent=(d.wpid!==undefined)?d.wpid.toFixed(1):'0.0';
    document.getElementById('wTelCrn').textContent=(d.wcrn!==undefined)?d.wcrn:0;
    const wLineEl=document.getElementById('wTelLine');
    if(wLineEl){
      const siap=!!d.wline;
      wLineEl.textContent=siap?'SIAP':'TUNGGU';
      wLineEl.style.color=siap?'var(--ok)':'var(--wn)';
    }
    document.getElementById('wTelUb').textContent=ub.toFixed(1);
  }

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
    if(c.ub!==undefined){
      const ubEl=document.getElementById('wTelUb');
      if(ubEl) ubEl.textContent=Number(c.ub).toFixed(1);
    }
    ['pw','bal','kp','kd','kt','lu','dl','rm','mkf','bdp','spw','wspd','wswg','kpw','kdw','wclr','wfd','tbw','tpush','tmund','taman','pdir','mfin','mdk','mdl'].forEach(k=>{
      if(c[k]!==undefined){
        const el=document.getElementById(k); if(el)el.value=c[k];
        const lb=document.getElementById('l_'+k); if(lb)lb.textContent=c[k];
      }
    });
    ['lr','mt','bcab','sfin','stlck'].forEach(k=>{if(c[k]!==undefined){const el=document.getElementById(k);if(el)el.checked=!!c[k];}});
    if(c.stdef!==undefined) updateStageButtons(c.stdef);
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
  return isRun||isMan||motionPending||activePad||manualWanted||activeTab===8||activeTab===3?320:1200;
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

function updateStageButtons(stg){
  [1,2,3,4].forEach(n=>{
    const b=document.getElementById('stgB'+n);
    if(b) b.classList.toggle('pri', n===Number(stg));
  });
}
function setStageStart(stg){
  updateStageButtons(stg);
  sp('stdef', stg);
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
  motionPending=c.startsWith('uji_') || ['start','start_mission','teslurus','tes180','tes_t1','tes_t2','tes_av_l','tes_av_r','run_wall_l','run_wall_r','cal'].includes(c);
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
    if(isRun||isMan||c==='rmisi')schedulePoll(0);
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
