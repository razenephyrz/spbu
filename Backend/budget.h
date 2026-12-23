#pragma once
// Modul logika bisnis: perhitungan saldo, transaksi, filter, ringkasan.
#include "models.h"
#include <map>
#include <string>
#include <vector>

using namespace std;

struct JatahHarian {
    int sisaHari = 1;
    double jatahHariIni = 0;     // batas aman pengeluaran hari ini
    double terpakaiHariIni = 0;
    double persen = 0;           // terpakai / jatah * 100
};

// --- tanggal ---
bool tanggalValid(const string& t);
int selisihHari(const string& a, const string& b);  // b - a

// --- anggaran ---
void reloadData();                              
bool setAnggaran(double uang, const string& mulai, const string& akhir);
bool setBiayaTetap(double biaya);
JatahHarian hitungJatahHarian(const string& today);

// --- transaksi ---
bool tambahPemasukan(const string& tgl, const string& kat, double nominal, const string& cat);
bool tambahPengeluaran(const string& tgl, const string& kat, double nominal, const string& cat);
bool editTransaksi(bool pemasukan, int id, const string& tgl, const string& kat,
                   double nominal, const string& cat);
bool hapusTransaksi(bool pemasukan, int id);

// --- filter & ringkasan (khusus pengeluaran) ---
vector<Pengeluaran> filterKategori(const string& kategori);
vector<Pengeluaran> filterHarian(const string& tanggal);
vector<Pengeluaran> filterBulanan(const string& tahunBulan);  // "YYYY-MM"
map<string, double> ringkasanKategori();
