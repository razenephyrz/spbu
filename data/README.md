# Data penyimpanan

Aplikasi menyimpan `anggaran.csv` dan `pengeluaran.csv` di lokasi `AppDataLocation` milik pengguna (subdirektori `UAS`), agar data pribadi tidak masuk ke repositori.

`anggaran.csv` berisi satu baris: uang bulanan, biaya tetap, tanggal mulai, dan tanggal akhir. `pengeluaran.csv` berisi ID, tanggal ISO, kategori, nominal, dan catatan; teks yang mengandung koma atau tanda kutip menggunakan escaping CSV.
