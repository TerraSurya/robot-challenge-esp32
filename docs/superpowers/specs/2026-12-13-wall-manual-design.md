# Tuning Wall dari hasil ukur manual

Robot bergerak berdasarkan waktu dan PWM. Pengguna ingin lintasan yang konsisten saat tenaga berubah, dengan perangkat yang sudah terpasang. Sensor depan membaca halangan. Firmware belum mengukur tegangan, putaran roda, atau sudut aktual.

## Pilihan pendekatan

Pengguna memilih mengukur jarak dan sudut sendiri. Uji ultrasonik otomatis perlu dinding datar dan arah yang tepat. Pemantauan saat AUTO mencampur perubahan tenaga dengan variasi lintasan. Input manual memungkinkan percobaan di lantai yang sama dan perbandingan dengan acuan yang jelas.

## Alur yang diusulkan

1. Di tab Wall, pilih jenis uji dan arah. Gunakan tombol Run yang ada. Panel hanya menghitung setelah pengguna memasukkan hasil pengukuran. Panel menampilkan ambang dasar serta ambang AUTO yang dipengaruhi daya garis.
2. Untuk dua fase maju, bandingkan jarak target dan aktual dalam cm untuk mengoreksi durasi. Untuk uji kecepatan satu detik, gunakan jarak tempuh sebagai perkiraan kecepatan rata-rata dan sarankan PWM. Untuk ketiga belokan maju, bandingkan sudut terukur dengan target fase untuk mengoreksi faktor durasi arah sebenarnya. Fase kedua dan ketiga berlawanan dengan arah keluar. Tampilkan bahwa faktor memengaruhi semua belokan Wall ke arah itu. Uji putar di tempat tetap terpisah.
3. Saran awal memakai nilai lama dikali target dibagi hasil ukur, dibatasi ±10% per percobaan dan rentang parameter. Tampilkan sebelum dan sesudah, tolak nilai tidak valid, dan minta uji ulang. Pengguna menerapkan atau mengurungkan satu perubahan saat STOP. Robot memeriksa revisi setelan. Simpan permanen dan profil A/B/C tetap tindakan eksplisit.
4. Untuk cek tenaga, masukkan tiga jarak hasil uji kecepatan satu detik saat baterai penuh. Simpan median di browser untuk robot ini. Ulangi tiga kali dengan permukaan, beban, PWM, balans dan batas minimum roda yang sama. Abaikan uji yang dihentikan lebih awal. Bila setelan berbeda, minta acuan yang cocok. Tolak kelompok ukur dengan sebaran lebih dari 15% median. Usulan awal peringatan jika median turun setidaknya 15% adalah “Performa turun. Cek roda dan lantai. Jika sama, periksa atau cas baterai.” Ini indikator performa dengan ambang empiris. Penyebab lain termasuk slip, gesekan dan beban. Hasil tidak mengubah tenaga otomatis.
5. Kurangi permintaan status ketika STOP, jeda saat halaman tersembunyi dan segarkan ketika kembali. Batasi pengambilan riwayat ke tab terkait. Jaga pembaruan saat bergerak, tombol STOP, pelepasan D-pad, kontrol manual dan pembacaan sensor robot.

## Pemeriksaan

Gunakan simulasi input dan respons web untuk mengecek koreksi, arah, validasi, acuan hilang atau berbeda, pengurungan, penolakan saat bergerak, penyegaran status dan STOP. Periksa kode firmware secara statis. Pengguna menunda kompilasi serta upload. Akurasi fisik dan konsumsi daya perlu pengukuran di robot.
