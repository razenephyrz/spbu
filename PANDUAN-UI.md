# Panduan UI Qt Designer — SPBU (gaya desktop Qt)

## Cara menjalankan (mulai dari sini)
Folder ini sudah berupa project Qt yang bisa langsung di-run.

1. Ekstrak `SPBU-UI.zip`.
2. Buka **Qt Creator** → **File → Open File or Project...**
3. Pilih **`CMakeLists.txt`** (di dalam folder `SPBU-UI`, sejajar dengan folder `ui` dan `src`).
4. Klik **Configure Project** (pilih kit Qt 6 yang terpasang), lalu tekan **Ctrl+R** (tombol ▶ Run).

Yang tampil adalah jendela SPBU dengan data yang dimuat backend. Klik menu di sidebar untuk pindah halaman. Tombol Pengeluaran/Pemasukan membuka dialog transaksi, `Atur →` mengatur anggaran bulanan dan biaya tetap, dan tombol Hapus membuka dialog konfirmasi. Perubahan transaksi dan anggaran disimpan oleh backend ke `anggaran.csv`, `pemasukan.csv`, dan `pengeluaran.csv` di working directory aplikasi. Filter, ringkasan, dan chart mengambil data backend.

Backend saat ini belum menyediakan penyimpanan target atau import/export target dan biaya tetap secara terpisah. Halaman Target dan tombol CSV terkait akan memberi tahu bahwa fungsi tersebut belum tersedia; target tidak diisi dengan data contoh.

Lewat terminal:
```bash
cmake -B build
cmake --build build
./build/spbu_ui_demo
```
Butuh Qt 6 (modul Widgets) dan CMake 3.16 atau lebih baru.

Untuk mengedit desain: di Qt Creator buka folder `ui/`, lalu double-click file `.ui` mana pun untuk masuk Design mode. Setelah itu Run lagi untuk melihat hasilnya.

Desain mengikuti proposal proyek: pengelolaan anggaran bulanan, biaya tetap, pencatatan transaksi, jatah aman harian, target kategori, ringkasan, dan pengelolaan CSV. Tampilan memakai gaya desktop Qt yang ringkas, dengan kontrol standar dan sudut tegas. Total **15 file `.ui`**.

## Struktur
```
ui/
├─ jendelautama.ui            kerangka: sidebar + QStackedWidget (5 halaman = promoted widget)
├─ ikon.qrc, ikon/            ikon panah dropdown (resource)
├─ halaman/                   satu file per menu
│   halamanberanda.ui  halamantarget.ui  halamanmutasi.ui  halamanchart.ui  halamancsv.ui
├─ komponen/                  baris/kartu yang dibuat berulang lewat kode
│   itemtransaksi.ui  kartutarget.ui  itemlegenda.ui  itemtetap.ui  toast.ui
└─ dialog/
    dialogtransaksi.ui  dialogtarget.ui  dialogtetap.ui  dialogkonfirmasi.ui
src/halaman/*.h             kelas HalamanXxx (header-only), membungkus Ui::HalamanXxx
src/doughnutchartwidget.*   DoughnutChartWidget dipindah dari jendelautama.* (untuk promoted widget)
src/main.cpp                titik masuk aplikasi
src/appstyle.cpp             Fusion style, palette, dan stylesheet global
src/demowindow.cpp           navigasi, dialog, dan adapter interaksi UI/backend
Backend/                     model, logika anggaran/transaksi, dan penyimpanan CSV
CMakeLists.txt              konfigurasi build (AUTOUIC/AUTORCC)
```
Buka file `.ui` satu per satu di Qt Designer. `jendelautama.ui` hanya menampilkan sidebar, karena halamannya adalah promoted widget (kotak kosong di Designer). Isi tiap halaman diedit di file `halaman/*.ui` masing-masing.

## Pasang ke project
Salin folder `ui/`, `src/halaman/`, dan `src/doughnutchartwidget.*` ke project aslimu, lalu tiru bagian `set(CMAKE_AUTO...)`, `CMAKE_AUTOUIC_SEARCH_PATHS`, dan daftar file di `CMakeLists.txt` folder ini. `src/main.cpp` bisa dijadikan contoh cara memakai tiap komponen.
Penting: `DoughnutChartWidget` sekarang ada di `doughnutchartwidget.h`. Hapus kelas itu dari `jendelautama.h/.cpp` supaya tidak ganda.

Jendela utama:
```cpp
#include "ui_jendelautama.h"          // di jendelautama.h:  Ui::JendelaUtama *ui;
ui = new Ui::JendelaUtama; ui->setupUi(this);
connect(ui->navBeranda, &QPushButton::clicked, this, [this]{ ui->stackedWidget->setCurrentIndex(0); });
// Target=1, Mutasi=2, Chart=3, Csv=4
auto &b = ui->halamanBeranda->ui;     // akses widget halaman, mis. b.stSaldoVal->setText(...)
```

## Komponen berulang (pengganti innerHTML di HTML)
```cpp
#include "ui_itemtransaksi.h"
auto *row = new QFrame; Ui::ItemTransaksi u; u.setupUi(row);
u.itNote->setText(tx.catatan);  u.itBadge->setText(tx.kategori);
u.itDot->setStyleSheet(QString("background:%1;border:none;border-radius:6px;").arg(warna));
u.btnItEdit->setVisible(true);            // true hanya di halaman Mutasi
b.recentList->addWidget(row);             // layout daftar
```
Warna nominal dan badge (hijau/merah) diatur lewat kode, seperti `text-income` / `text-expense` di HTML. Contoh lengkapnya ada di `src/main.cpp`.

## Progress bar target (hijau/kuning/merah)
```cpp
bar->setValue(qMin(100, pct));
bar->setProperty("status", pct > 100 || overDaily ? "merah" : pct >= 80 ? "kuning" : "hijau");
bar->style()->unpolish(bar); bar->style()->polish(bar);
```

## Daftar widget penting
| File | Widget |
|---|---|
| jendelautama | `navBeranda/navTarget/navMutasi/navChart/navCsv`, `stackedWidget`, `lblPeriodeAktif` |
| halamanberanda | `lblTanggalBeranda`, `stSaldoVal/stIncVal/stExpVal` (+`...Hint`), `btnBarTetap`→`barTetap` (`lblBarTetapSummary`, `btnAturTetap`), `btnPengeluaranMain`, `btnPemasukanMain`, `dashWarningPanel` (`lblWarnList`, `btnCekTarget`), `recentList`, `lblRecentEmpty`, `btnLihatMutasi` |
| halamantarget | `btnTambahTarget`, `lblTotalBulanan`, `lblTotalHarian`, `targetGrid`, `lblTargetEmpty` |
| halamanmutasi | `btnModeSemua/Hari/Bulan`, `dtMutHari`, `dtMutBulan`, `cbMutTipe`, `cbMutKategori`, `lblMutCount/Keluar/Masuk`, `mutasiList`, `lblMutEmpty`, `btnMutKeluar/Masuk` |
| halamanchart | `cbChartPeriode`, `btnChartKeluar/Masuk`, `chartWidget`, `legendList`, `lblLegendTitle` |
| halamancsv | `btnExp*`, `btnImp*` (Transaksi/Target/Tetap), `prev*`, `btnSalin*`, `btnDataContoh`, `btnResetData` |
| dialogtransaksi | `btnTxPengeluaran/Pemasukan`, `inNominal`, `inTanggal`, `cbKategori`, `wrapKategoriBaru`/`inKategoriBaru`, `inCatatan`, `btnSimpanTx`, `dtBatal`, `btnTutup` |
| dialogtarget | `inNamaTarget`, `inTargetNominal`, `lblBatasHarian`, `btnWarna1..12`, `btnSimpanTarget` |
| dialogtetap | `lblTotalKeluarTetap/MasukTetap`, `btnTetapKeluar/Masuk`, `cbTetapKategori`, `inTetapNominal`, `inTetapCatatan`, `btnTambahTetap`, `tetapList`, `btnCatatSemua`, `btnTutupTetap` |
| dialogkonfirmasi | `lblKonfirmasiJudul/Pesan`, `btnKonfBatal`, `btnKonfOk` |

## Yang perlu kamu isi lewat kode
- Format nominal otomatis `25.000` saat mengetik (`textChanged` → `formatRupiah`/`parseRupiah` yang sudah ada di `data.cpp`).
- Warna tombol Simpan dan awalan "Rp" di dialog transaksi mengikuti tipe (merah untuk pengeluaran, hijau untuk pemasukan), seperti `setTxModalType` di HTML.
- Menampilkan/menyembunyikan `wrapKategoriBaru` saat memilih "Lainnya (Tulis Sendiri...)".
- Menampilkan `dtMutHari` / `dtMutBulan` sesuai mode filter.
- Ikon SVG di sidebar HTML tidak dibawa. Tombol navigasi memakai teks saja.
- Toast: buat dari `toast.ui`, ubah warna garis kirinya per tipe, tampilkan sementara pakai `QTimer`.
- Latar overlay gelap di belakang modal HTML tidak ada di Qt. Cukup pakai `QDialog::exec()` (modal).


## Arah visual (Frontend)
- Gaya: aplikasi desktop Qt Widgets dengan Fusion style agar konsisten lintas sistem operasi.
- Palet: latar abu hangat `#EEEFEA`, permukaan putih `#FFFFFF`, teks hijau-arang `#26332D`, aksen hijau tua `#456B56`.
- Status anggaran tetap mengikuti proposal: hijau untuk aman, kuning untuk waspada, merah untuk melewati batas.
- Komponen dibuat lebih ringkas: radius kecil, garis pemisah tipis, tombol tegas, tabel sebagai area kerja utama.
- `src/demowindow.cpp` menghubungkan widget dengan modul backend; stylesheet global ada di `src/appstyle.cpp`.
- Jika backend diintegrasikan, pertahankan objectName widget di file `.ui`; ubah tampilan melalui Designer/QSS tanpa mengganti nama widget yang dipakai koneksi.
