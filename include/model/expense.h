#pragma once
#include <string>

struct AnggaranBulanan {
    double uangBulanan = 0.0;
    double biayaTetap = 0.0;
    std::string tanggalMulai;
    std::string tanggalAkhir;
};

struct Pengeluaran {
    int id = 0;
    std::string tanggal;
    std::string kategori;
    double nominal = 0.0;
    std::string catatan;
};
