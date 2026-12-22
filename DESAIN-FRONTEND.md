# Catatan Desain Frontend SPBU

## Acuan proposal
Antarmuka mengikuti proposal Desktop Budgeting Anak Kos: anggaran bulanan dan biaya tetap, transaksi harian, kalkulator Jatah Aman Harian, target kategori, mutasi, ringkasan kategori, serta data CSV. Halaman dan dialog yang ada dipertahankan agar selaras dengan rancangan widget pada proposal (bagian 9, halaman 17–18).

## Gaya visual
- Qt Widgets + Fusion style untuk tampilan desktop yang konsisten.
- Latar kerja: `#EEEFEA`; permukaan: `#FFFFFF`; teks: `#26332D`.
- Aksen navigasi: hijau tua `#456B56`; pemasukan: `#287653`; pengeluaran: `#B94E43`.
- Status anggaran: hijau `#287653`, kuning `#C49A3A`, merah `#B94E43`.
- Kategori memakai warna bumi yang lebih tegas dan tidak pastel.
- Radius kecil, border tipis, tombol ringkas, dan tabel sebagai area kerja.

## Batas perubahan
ObjectName dan tata letak pada file `.ui` dipertahankan. `src/demowindow.cpp` menghubungkan interaksi yang sudah ada ke API backend; perhitungan bisnis tetap berada di `Backend/`. Fitur UI yang belum didukung backend tidak menggunakan data contoh.

## File utama
- `src/appstyle.cpp`: Fusion style, palette aplikasi, dan QSS global.
- `src/demowindow.cpp`: navigasi, dialog, dan adapter interaksi UI/backend.
- `Backend/`: model, perhitungan anggaran, transaksi, dan penyimpanan CSV.
- `src/main.cpp`: titik masuk aplikasi.
- `ui/`: layout Qt Designer untuk jendela utama, halaman, komponen, dan dialog.
- `PANDUAN-UI.md`: cara membuka dan mengedit project.
