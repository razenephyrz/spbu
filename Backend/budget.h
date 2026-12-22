#pragma once
// Modul logika bisnis: perhitungan saldo, transaksi, filter, ringkasan.
#include "models.h"
#include <map>
#include <string>
#include <vector>

struct JatahHarian {
    int sisaHari = 1;
    double jatahHariIni = 0;     // batas aman pengeluaran hari ini
    double terpakaiHariIni = 0;
    double persen = 0;           // terpakai / jatah * 100
};

// --- tanggal ---
bool tanggalValid(const std::string& t);
int selisihHari(const std::string& a, const std::string& b);  // b - a

// --- anggaran ---
void reloadData();                              // hitung ulang semua total & saldo
bool setAnggaran(double uang, const std::string& mulai, const std::string& akhir);
bool setBiayaTetap(double biaya);
JatahHarian hitungJatahHarian(const std::string& today);

// --- transaksi ---
bool tambahPemasukan(const std::string& tgl, const std::string& kat, double nominal, const std::string& cat);
bool tambahPengeluaran(const std::string& tgl, const std::string& kat, double nominal, const std::string& cat);
bool editTransaksi(bool pemasukan, int id, const std::string& tgl, const std::string& kat,
                   double nominal, const std::string& cat);
bool hapusTransaksi(bool pemasukan, int id);

// --- filter & ringkasan (khusus pengeluaran) ---
std::vector<Pengeluaran> filterKategori(const std::string& kategori);
std::vector<Pengeluaran> filterHarian(const std::string& tanggal);
std::vector<Pengeluaran> filterBulanan(const std::string& tahunBulan);  // "YYYY-MM"
std::map<std::string, double> ringkasanKategori();
