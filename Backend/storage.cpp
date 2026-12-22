#include "storage.h"
#include "models.h"
#include "budget.h"

#include <cmath>
#include <exception>
#include <fstream>
#include <sstream>

const std::string FILE_ANGGARAN = "anggaran.csv";
const std::string FILE_PENGELUARAN = "pengeluaran.csv";
const std::string FILE_PEMASUKAN = "pemasukan.csv";

std::string bersihkan(std::string teks) {
    for (std::size_t i = 0; i < teks.size(); i++) {
        if (teks[i] == ',') teks[i] = ';';
        if (teks[i] == '\n' || teks[i] == '\r') teks[i] = ' ';
    }
    return teks;
}

void bacaPengeluaran() {
    std::ifstream file(FILE_PENGELUARAN);
    std::string baris;
    while (std::getline(file, baris)) {
        std::stringstream bagian(baris);
        std::string id;
        std::string nominal;
        Pengeluaran transaksi;

        try {
            if (!std::getline(bagian, id, ',') ||
                !std::getline(bagian, transaksi.tanggal, ',') ||
                !std::getline(bagian, transaksi.kategori, ',') ||
                !std::getline(bagian, nominal, ',')) {
                continue;
            }

            std::getline(bagian, transaksi.catatan);
            if (!transaksi.catatan.empty() && transaksi.catatan.back() == '\r')
                transaksi.catatan.pop_back();

            transaksi.id = std::stoi(id);
            transaksi.nominal = std::stod(nominal);
            dataAplikasi().daftarPengeluaran.push_back(transaksi);
        } catch (const std::exception&) {
            continue;
        }
    }
}

void bacaPemasukan() {
    std::ifstream file(FILE_PEMASUKAN);
    std::string baris;
    while (std::getline(file, baris)) {
        std::stringstream bagian(baris);
        std::string id;
        std::string nominal;
        Pemasukan transaksi;

        try {
            if (!std::getline(bagian, id, ',') ||
                !std::getline(bagian, transaksi.tanggal, ',') ||
                !std::getline(bagian, transaksi.kategori, ',') ||
                !std::getline(bagian, nominal, ',')) {
                continue;
            }

            std::getline(bagian, transaksi.catatan);
            if (!transaksi.catatan.empty() && transaksi.catatan.back() == '\r')
                transaksi.catatan.pop_back();

            transaksi.id = std::stoi(id);
            transaksi.nominal = std::stod(nominal);
            dataAplikasi().daftarPemasukan.push_back(transaksi);
        } catch (const std::exception&) {
            continue;
        }
    }
}

void tulisTransaksi(std::ofstream& file, int id, const std::string& tanggal,
                    const std::string& kategori, double nominal,
                    const std::string& catatan) {
    file << id << ',' << tanggal << ',' << bersihkan(kategori) << ','
         << std::llround(nominal) << ',' << bersihkan(catatan) << '\n';
}

void tulisPengeluaran() {
    std::ofstream file(FILE_PENGELUARAN);
    const std::vector<Pengeluaran>& daftar = dataAplikasi().daftarPengeluaran;
    for (const Pengeluaran& transaksi : daftar) {
        tulisTransaksi(file, transaksi.id, transaksi.tanggal, transaksi.kategori,
                       transaksi.nominal, transaksi.catatan);
    }
}

void tulisPemasukan() {
    std::ofstream file(FILE_PEMASUKAN);
    const std::vector<Pemasukan>& daftar = dataAplikasi().daftarPemasukan;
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
    std::ifstream file(FILE_ANGGARAN);
    std::string baris;
    std::string uang;
    std::string biaya;

    if (file && std::getline(file, baris)) {
        std::stringstream bagian(baris);
        try {
            if (std::getline(bagian, uang, ',') &&
                std::getline(bagian, biaya, ',') &&
                std::getline(bagian, data.anggaran.tanggalMulai, ',') &&
                std::getline(bagian, data.anggaran.tanggalAkhir)) {
                data.anggaran.uangBulanan = std::stod(uang);
                data.anggaran.biayaTetap = std::stod(biaya);
                  while (!data.anggaran.tanggalAkhir.empty() &&
                      (data.anggaran.tanggalAkhir.back() == '\r' ||
                       data.anggaran.tanggalAkhir.back() == ' ' ||
                       data.anggaran.tanggalAkhir.back() == '\t')) {
                    data.anggaran.tanggalAkhir.pop_back();
                }
                berhasil = true;
            }
        } catch (const std::exception&) {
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
    std::ofstream file(FILE_ANGGARAN);
    file << std::llround(data.anggaran.uangBulanan) << ','
         << std::llround(data.anggaran.biayaTetap) << ','
         << data.anggaran.tanggalMulai << ','
         << data.anggaran.tanggalAkhir << '\n';

    tulisPengeluaran();
    tulisPemasukan();
}
