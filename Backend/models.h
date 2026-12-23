#pragma once
// Struktur data dan state aplikasi.
#include <string>
#include <vector>

using namespace std;

struct AnggaranBulanan {
    double uangBulanan = 0;
    double biayaTetap = 0;
    string tanggalMulai;
    string tanggalAkhir;
};

struct Pengeluaran {
    int id = 0;
    string tanggal;
    string kategori;
    double nominal = 0;
    string catatan;
};

struct Pemasukan {
    int id = 0;
    string tanggal;
    string kategori;
    double nominal = 0;
    string catatan;
};

struct DataAplikasi {
    AnggaranBulanan anggaran;
    vector<Pemasukan> daftarPemasukan;
    vector<Pengeluaran> daftarPengeluaran;

    double totalSaldo = 0;
    double sisaSaldo = 0;
    double totalPemasukan = 0;
    double totalPengeluaran = 0;
    double pemasukanTetap = 0;
    double pengeluaranTetap = 0;
};

DataAplikasi& dataAplikasi();
