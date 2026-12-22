#pragma once
// Struktur data dan state aplikasi.
#include <string>
#include <vector>

struct AnggaranBulanan {
    double uangBulanan = 0;
    double biayaTetap = 0;
    std::string tanggalMulai;
    std::string tanggalAkhir;
};

struct Pengeluaran {
    int id = 0;
    std::string tanggal;
    std::string kategori;
    double nominal = 0;
    std::string catatan;
};

struct Pemasukan {
    int id = 0;
    std::string tanggal;
    std::string kategori;
    double nominal = 0;
    std::string catatan;
};

struct DataAplikasi {
    AnggaranBulanan anggaran;
    std::vector<Pemasukan> daftarPemasukan;
    std::vector<Pengeluaran> daftarPengeluaran;

    double totalSaldo = 0;
    double sisaSaldo = 0;
    double totalPemasukan = 0;
    double totalPengeluaran = 0;
    double pemasukanTetap = 0;
    double pengeluaranTetap = 0;
};

DataAplikasi& dataAplikasi();
