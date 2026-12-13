#include "mission_editor.h"
#include <Preferences.h>
#include "mission_fsm.h"
#include "motor_driver.h"
#include "sensors.h"

namespace {
enum Aksi { Ikuti, Cari, Wall, BelokWall, Maju, Mundur, Putar, Selesai, BukaWall, LewatiWall };
enum Syarat { Durasi, Jarak, Hitam, Putih, AksiSelesai };
struct Langkah {
  int aksi, syarat, nilai, batas, gagal;
};
constexpr int MAKS_LANGKAH = 16;
Langkah misi[MAKS_LANGKAH];
int jumlahLangkah = 0;
int langkahAktif = -1;
unsigned long mulaiLangkah, mulaiSyarat, sampelTerakhir;
bool syaratStabil = false;
uint8_t jarakDekat = 0;

bool valid(const Langkah& l) {
  if (l.aksi < Ikuti || l.aksi > LewatiWall || l.gagal < 0 || l.gagal > 1 ||
      l.batas < 250 || l.batas > 30000) return false;
  if (l.aksi == Ikuti) {
    if (l.syarat == Jarak) return l.nilai >= 14 && l.nilai <= 75;
    if (l.syarat == Hitam || l.syarat == Putih) return l.nilai >= 30 && l.nilai < l.batas;
    return l.syarat == Durasi && l.nilai >= 100 && l.nilai < l.batas;
  }
  if (l.syarat != AksiSelesai) return false;
  if (l.aksi == Wall || l.aksi == Putar || l.aksi == BukaWall || l.aksi == LewatiWall)
    return l.nilai == -1 || l.nilai == 1;
  if (l.aksi == BelokWall) return l.nilai >= 1 && l.nilai <= 6;
  return l.nilai == 0;
}

bool baca(const String& teks, Langkah* hasil, int& jumlah) {
  jumlah = 0;
  if (teks.length() > 640) return false;
  const char* baris = teks.c_str();
  while (*baris) {
    if (jumlah == MAKS_LANGKAH) return false;
    int bagian[5];
    for (int i = 0; i < 5; ++i) {
      char* akhir;
      const long nilai = strtol(baris, &akhir, 10);
      if (baris == akhir || nilai < -1 || nilai > 30000 ||
          (i < 4 && *akhir != ',') || (i == 4 && *akhir && *akhir != '\n')) return false;
      bagian[i] = (int)nilai;
      baris = i < 4 ? akhir + 1 : akhir;
    }
    const Langkah l{bagian[0], bagian[1], bagian[2], bagian[3], bagian[4]};
    if (!valid(l)) return false;
    hasil[jumlah++] = l;
    if (*baris == '\n') ++baris;
    else if (*baris) return false;
    if (l.aksi == Selesai && *baris) return false;
  }
  return !jumlah || hasil[jumlah - 1].aksi == Selesai;
}

void mulaiFase(unsigned long now) {
  mulaiLangkah = now;
  sampelTerakhir = now - US_MS;
  syaratStabil = false;
  jarakDekat = 0;
  const Langkah& l = misi[langkahAktif];
  switch (l.aksi) {
    case Ikuti: pindahState(ST_IKUTI_GARIS, now); break;
    case Cari: pindahState(ST_CARI_GARIS, now); break;
    case Wall:
      arahHindar = l.nilai;
      avoidLineLeft = false;
      pindahState(ST_AVOID_TURN_OUT, now);
      break;
    case BelokWall:
      arahHindar = l.nilai <= 3 ? -1 : 1;
      if (l.nilai % 3 == 1) pindahState(ST_AVOID_TURN_OUT, now);
      else pindahState(l.nilai % 3 == 2 ? ST_AVOID_TURN_PARALLEL : ST_AVOID_RETURN_DIAG, now);
      break;
    case BukaWall:
    case LewatiWall:
      arahHindar = l.nilai;
      pindahState(l.aksi == BukaWall ? ST_AVOID_OUT_STRAIGHT : ST_AVOID_PASS_PARALLEL, now);
      break;
    case Maju: pindahState(ST_PUSH_KOTAK, now); break;
    case Mundur: pindahState(ST_TANDA_MUNDUR, now); break;
  }
  setLastMsg("Misi: langkah %d/%d.", langkahAktif + 1, jumlahLangkah);
}

void selesai(unsigned long now, const char* pesan) {
  hentikanRobot(now);
  pindahState(ST_IKUTI_GARIS, now);
  setLastMsg("%s", pesan);
}
}

String bacaRancanganMisi() {
  String teks;
  for (int i = 0; i < jumlahLangkah; ++i) {
    const Langkah& l = misi[i];
    char baris[40];
    snprintf(baris, sizeof(baris), "%d,%d,%d,%d,%d\n", l.aksi, l.syarat, l.nilai, l.batas, l.gagal);
    teks += baris;
  }
  return teks;
}

bool simpanRancanganMisi(const String& rancangan) {
  Langkah baru[MAKS_LANGKAH];
  int jumlah = 0;
  if (robotAktif || modeManual || !baca(rancangan, baru, jumlah)) return false;
  Preferences prefs;
  if (!prefs.begin("mission", false, "robot_cfg")) return false;
  const bool ok = rancangan.length() ? prefs.putString("urutan", rancangan) == rancangan.length() :
                  !prefs.isKey("urutan") || prefs.remove("urutan");
  prefs.end();
  if (!ok) return false;
  memcpy(misi, baru, jumlah * sizeof(Langkah));
  jumlahLangkah = jumlah;
  return true;
}

void muatRancanganMisi() {
  Preferences prefs;
  if (!prefs.begin("mission", true, "robot_cfg")) return;
  if (!baca(prefs.getString("urutan"), misi, jumlahLangkah)) jumlahLangkah = 0;
}

bool mulaiRancanganMisi(unsigned long now) {
  if (!jumlahLangkah || !calOK) return false;
  resetMisiPenuh();
  langkahAktif = 0;
  robotAktif = true;
  mulaiFase(now);
  return true;
}

bool rancanganMisiAktif() { return langkahAktif >= 0; }
int langkahRancanganMisi() { return langkahAktif < 0 ? 0 : langkahAktif + 1; }
void batalRancanganMisi() { langkahAktif = -1; }
void jedaRancanganMisi(unsigned long jeda) {
  mulaiLangkah += jeda;
  syaratStabil = false;
}

void jalankanRancanganMisi(unsigned long now) {
  const Langkah& l = misi[langkahAktif];
  const unsigned long elapsed = now - mulaiLangkah;
  bool lanjut = false;
  bool gagal = false;
  if (l.aksi == Selesai) {
    selesai(now, "Misi selesai.");
    return;
  }
  if ((l.aksi == Ikuti || l.aksi == Maju || l.aksi == Cari) && now - sampelTerakhir >= US_MS) {
    sampelTerakhir = now;
    updateSensorWall();
    if (wallTerlaluDekat(jarakDekat)) {
      selesai(now, "Misi dihentikan: Wall terlalu dekat.");
      return;
    }
  }
  if (l.aksi == Ikuti && (l.syarat == Hitam || l.syarat == Putih)) {
    float gelap[3];
    bacaGelap(gelap);
    const bool terdeteksi = l.syarat == Hitam ? semuaSensorHitam(gelap) :
        gelap[0] < SISI_ON && gelap[1] < TENGAH_ADA && gelap[2] < SISI_ON;
    if (terdeteksi && !syaratStabil) mulaiSyarat = now;
    syaratStabil = terdeteksi;
    lanjut = terdeteksi && now - mulaiSyarat >= (unsigned long)l.nilai;
  }
  if (elapsed >= (unsigned long)l.batas) {
    gagal = true;
    lanjut = false;
  } else if (lanjut) {
    // Syarat langkah tercapai sebelum mengeksekusi aksi navigasi berikutnya.
  } else if (l.aksi == Ikuti && l.syarat == Jarak &&
             distDepan > 0.5f && distDepan <= l.nilai) {
    lanjut = true;
  } else if (l.aksi == Putar) {
    lanjut = elapsed >= msSudut(180, l.nilai);
    if (!lanjut) putarTempat(l.nilai);
  } else {
    jalankanMisi(now);
    if (!rancanganMisiAktif() || !robotAktif) { batalRancanganMisi(); return; }
    if (l.aksi == Ikuti && stateMisi != ST_IKUTI_GARIS && stateMisi != ST_CARI_GARIS) {
      const bool tandaDiharapkan = l.syarat == Hitam && stateMisi == ST_PUSH_KOTAK &&
          syaratStabil && now - mulaiSyarat >= (unsigned long)l.nilai;
      if (!tandaDiharapkan) {
        selesai(now, "Aturan bawaan menghentikan langkah ikuti garis.");
        return;
      }
      lanjut = true;
    }
    switch (l.aksi) {
      case Ikuti: {
        if (l.syarat == Durasi) lanjut = elapsed >= (unsigned long)l.nilai;
        break;
      }
      case Cari: lanjut = stateMisi == ST_IKUTI_GARIS; break;
      case Wall:
        lanjut = stateMisi == ST_IKUTI_GARIS;
        gagal = stateMisi == ST_CARI_GARIS;
        break;
      case BelokWall:
        if (l.nilai % 3 == 1) lanjut = stateMisi == ST_AVOID_OUT_STRAIGHT;
        else if (l.nilai % 3 == 2) lanjut = stateMisi == ST_AVOID_PASS_PARALLEL;
        else lanjut = elapsed >= msSudutWall(wallSudut3, -arahHindar);
        break;
      case Maju: lanjut = stateMisi != ST_PUSH_KOTAK; break;
      case Mundur: lanjut = stateMisi != ST_TANDA_MUNDUR; break;
      case BukaWall: lanjut = stateMisi == ST_AVOID_TURN_PARALLEL; break;
      case LewatiWall: lanjut = stateMisi != ST_AVOID_PASS_PARALLEL; break;
    }
  }
  if (gagal && !l.gagal) {
    selesai(now, "Misi dihentikan: langkah gagal atau batas waktu habis.");
  } else if (lanjut || gagal) {
    stopR();
    if (++langkahAktif >= jumlahLangkah) selesai(now, "Misi selesai.");
    else mulaiFase(now);
  }
}
