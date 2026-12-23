#include "storage.h"
#include "models.h"
#include "budget.h"

#include <cmath>
#include <exception>
#include <fstream>
#include <sstream>

using namespace std;

const string FILE_ANGGARAN = "anggaran.csv";
const string FILE_PENGELUARAN = "pengeluaran.csv";
const string FILE_PEMASUKAN = "pemasukan.csv";

string bersihkan(string teks) {
    for (size_t i = 0; i < teks.size(); i++) {
        if (teks[i] == ',') teks[i] = ';';
        if (teks[i] == '\n' || teks[i] == '\r') teks[i] = ' ';
    }
    return teks;
}

void bacaPengeluaran() {
    ifstream file(FILE_PENGELUARAN);
    string baris;
    while (getline(file, baris)) {
        stringstream bagian(baris);
        string id;
        string nominal;
        Pengeluaran transaksi;

        try {
            if (!getline(bagian, id, ',') ||
                !getline(bagian, transaksi.tanggal, ',') ||
                !getline(bagian, transaksi.kategori, ',') ||
                !getline(bagian, nominal, ',')) {
                continue;
            }

            getline(bagian, transaksi.catatan);
            if (!transaksi.catatan.empty() && transaksi.catatan.back() == '\r')
                transaksi.catatan.pop_back();

            transaksi.id = stoi(id);
            transaksi.nominal = stod(nominal);
            dataAplikasi().daftarPengeluaran.push_back(transaksi);
        } catch (const exception&) {
            continue;
        }
    }
}

void bacaPemasukan() {
    ifstream file(FILE_PEMASUKAN);
    string baris;
    while (getline(file, baris)) {
        stringstream bagian(baris);
        string id;
        string nominal;
        Pemasukan transaksi;

        try {
            if (!getline(bagian, id, ',') ||
                !getline(bagian, transaksi.tanggal, ',') ||
                !getline(bagian, transaksi.kategori, ',') ||
                !getline(bagian, nominal, ',')) {
                continue;
            }

            getline(bagian, transaksi.catatan);
            if (!transaksi.catatan.empty() && transaksi.catatan.back() == '\r')
                transaksi.catatan.pop_back();

            transaksi.id = stoi(id);
            transaksi.nominal = stod(nominal);
            dataAplikasi().daftarPemasukan.push_back(transaksi);
        } catch (const exception&) {
            continue;
        }
    }
}

void tulisTransaksi(ofstream& file, int id, const string& tanggal, const string& kategori, double nominal, const string& catatan) {
    file << id << ',' << tanggal << ',' << bersihkan(kategori) << ',' << llround(nominal) << ',' << bersihkan(catatan) << '\n';
}

void tulisPengeluaran() {
    ofstream file(FILE_PENGELUARAN);
    const vector<Pengeluaran>& daftar = dataAplikasi().daftarPengeluaran;
    for (const Pengeluaran& transaksi : daftar) {
        tulisTransaksi(file, transaksi.id, transaksi.tanggal, transaksi.kategori,
                       transaksi.nominal, transaksi.catatan);
    }
}

void tulisPemasukan() {
    ofstream file(FILE_PEMASUKAN);
    const vector<Pemasukan>& daftar = dataAplikasi().daftarPemasukan;
    for (const Pemasukan& transaksi : daftar) {
        tulisTransaksi(file, transaksi.id, transaksi.tanggal, transaksi.kategori,
                       transaksi.nominal, transaksi.catatan);
    }
}

bool muatData() {
    DataAplikasi& data = dataAplikasi();
    data.daftarPengeluaran.clear();
    data.daftarPemasukan.clear();
    data.anggaran = AnggaranBulanan();

    bool berhasil = false;
    ifstream file(FILE_ANGGARAN);
    string baris;
    string uang;
    string biaya;

    if (file && getline(file, baris)) {
        stringstream bagian(baris);
        try {
            if (getline(bagian, uang, ',') &&
                getline(bagian, biaya, ',') &&
                getline(bagian, data.anggaran.tanggalMulai, ',') &&
                getline(bagian, data.anggaran.tanggalAkhir)) {
                data.anggaran.uangBulanan = stod(uang);
                data.anggaran.biayaTetap = stod(biaya);
                  while (!data.anggaran.tanggalAkhir.empty() &&
                      (data.anggaran.tanggalAkhir.back() == '\r' ||
                       data.anggaran.tanggalAkhir.back() == ' ' ||
                       data.anggaran.tanggalAkhir.back() == '\t')) {
                    data.anggaran.tanggalAkhir.pop_back();
                }
                berhasil = true;
            }
        } catch (const exception&) {
            data.anggaran = AnggaranBulanan();
        }
    }

    bacaPengeluaran();
    bacaPemasukan();
    reloadData();
    return berhasil;
}

void simpanData() {
    DataAplikasi& data = dataAplikasi();
    ofstream file(FILE_ANGGARAN);
    file << llround(data.anggaran.uangBulanan) << ','
         << llround(data.anggaran.biayaTetap) << ','
         << data.anggaran.tanggalMulai << ','
         << data.anggaran.tanggalAkhir << '\n';

    tulisPengeluaran();
    tulisPemasukan();
}
