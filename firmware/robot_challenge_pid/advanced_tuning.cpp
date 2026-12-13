#include "advanced_tuning.h"

TuningLanjutan tuning;

namespace {
struct Kolom {
  const char* key;
  uint16_t* nilai;
  int minimum, maksimum;
};
const Kolom kolom[] = {
  {"wi1",&tuning.wall[0][0],62,100},{"wo1",&tuning.wall[0][1],66,120},
  {"we1",&tuning.wall[0][2],40,800},{"wx1",&tuning.wall[0][3],40,800},
  {"wi2",&tuning.wall[1][0],62,100},{"wo2",&tuning.wall[1][1],66,120},
  {"we2",&tuning.wall[1][2],40,800},{"wx2",&tuning.wall[1][3],40,800},
  {"wi3",&tuning.wall[2][0],62,100},{"wo3",&tuning.wall[2][1],66,120},
  {"we3",&tuning.wall[2][2],40,800},{"wx3",&tuning.wall[2][3],40,800},
  {"wcl",&tuning.wallKiri,100,800},{"wcr",&tuning.wallKanan,100,800},
  {"cp",&tuning.cariPwm,62,145},{"con",&tuning.cariOn,30,500},
  {"coff",&tuning.cariOff,30,800},{"ceco",&tuning.cariHemat,30,1000},
  {"slow",&tuning.tikungLambat,0,45},{"blackms",&tuning.tandaKonfirmasi,30,1000},
  {"revpwm",&tuning.tandaMundurPwm,0,150},{"finms",&tuning.finishKonfirmasi,80,1800},
  {"mf",&tuning.manualMaju,0,160},{"mr",&tuning.manualMundur,0,160},{"mtu",&tuning.manualPutar,0,160},
  {"mramp",&tuning.manualRamp,0,800},{"mtime",&tuning.manualTimeout,500,1200}
};
}

bool tuningValid(const TuningLanjutan& nilai) {
  const auto* base = reinterpret_cast<const char*>(&tuning);
  const auto* sumber = reinterpret_cast<const char*>(&nilai);
  for (const auto& k : kolom) {
    const auto jarak = reinterpret_cast<const char*>(k.nilai) - base;
    uint16_t angka;
    memcpy(&angka, sumber + jarak, sizeof(angka));
    if (angka < k.minimum || angka > k.maksimum || (k.minimum == 0 && angka != 0 &&
        angka < 58 && k.nilai != &tuning.tikungLambat && k.nilai != &tuning.manualRamp)) return false;
  }
  for (const auto& fase : nilai.wall) if (fase[1] < fase[0] + 4) return false;
  return true;
}

bool ubahTuningLanjutan(const String& key, const String& angka) {
  const char* awal = angka.c_str();
  char* akhir;
  const long nilai = strtol(awal, &akhir, 10);
  if (awal == akhir || *akhir) return false;
  for (const auto& k : kolom) {
    if (key != k.key || nilai < k.minimum || nilai > k.maksimum) continue;
    const uint16_t lama = *k.nilai;
    *k.nilai = nilai;
    if (tuningValid(tuning)) return true;
    *k.nilai = lama;
    return false;
  }
  return false;
}

String jsonTuningLanjutan() {
  String json = "{";
  for (const auto& k : kolom) {
    if (json.length() > 1) json += ',';
    json += '"';
    json += k.key;
    json += "\":";
    json += String(*k.nilai);
  }
  return json + '}';
}
