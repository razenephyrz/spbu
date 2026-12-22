#include "budget.h"
#include <string>

using namespace std;

bool tanggalValid(const string& t) {
    if (t.size() != 10 || t[4] != '-' || t[7] != '-') return false;
    for (size_t i = 0; i < t.size(); i++)
        if (i != 4 && i != 7 && (t[i] < '0' || t[i] > '9')) {
            return false;
        }
    int bulan = (t[5] - '0') * 10 + (t[6] - '0');
    int hari = (t[8] - '0') * 10 + (t[9] - '0');
    return bulan >= 1 && bulan <= 12 && hari >= 1 && hari <= 31;
}

bool tahunKabisat(int tahun) {
    return tahun % 400 == 0 || (tahun % 4 == 0 && tahun % 100 != 0);
}

long nomorHari(const string& tanggal) {
    const int hariSebelumBulan[12] = {
        0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334
    };
    int tahun = stoi(tanggal.substr(0, 4));
    int bulan = stoi(tanggal.substr(5, 2));
    int hari = stoi(tanggal.substr(8, 2));

    long jumlahHari = tahun * 365L;
    jumlahHari += (tahun + 3) / 4 - (tahun + 99) / 100 + (tahun + 399) / 400;
    jumlahHari += hariSebelumBulan[bulan - 1] + hari;
    if (bulan > 2 && tahunKabisat(tahun)) jumlahHari++;
    return jumlahHari;
}

int selisihHari(const string& a, const string& b) {
    return nomorHari(b) - nomorHari(a);
}

// ---------- anggaran ----------
void reloadData() {
    DataAplikasi& data = dataAplikasi();
    data.pemasukanTetap = data.anggaran.uangBulanan;
    data.pengeluaranTetap = data.anggaran.biayaTetap;
    data.totalPemasukan = 0;
    data.totalPengeluaran = 0;

    for (const Pemasukan& pemasukan : data.daftarPemasukan)
        data.totalPemasukan += pemasukan.nominal;
    for (const Pengeluaran& pengeluaran : data.daftarPengeluaran)
        data.totalPengeluaran += pengeluaran.nominal;

    data.totalSaldo = data.pemasukanTetap + data.totalPemasukan;
    data.sisaSaldo = data.totalSaldo - data.pengeluaranTetap - data.totalPengeluaran;
}

bool setAnggaran(double uang, const string& mulai, const string& akhir) {
    if (uang < 0 || !tanggalValid(mulai) || !tanggalValid(akhir) ||
        selisihHari(mulai, akhir) < 0) {
        return false;
    }

    DataAplikasi& data = dataAplikasi();
    data.anggaran.uangBulanan = uang;
    data.anggaran.tanggalMulai = mulai;
    data.anggaran.tanggalAkhir = akhir;
    reloadData();
    return true;
}

bool setBiayaTetap(double biaya) {
    if (biaya < 0) return false;

    dataAplikasi().anggaran.biayaTetap = biaya;
    reloadData();
    return true;
}

JatahHarian hitungJatahHarian(const string& today) {
    JatahHarian jatah;
    DataAplikasi& data = dataAplikasi();
    if (!tanggalValid(data.anggaran.tanggalMulai) ||
        !tanggalValid(data.anggaran.tanggalAkhir)) {
        return jatah;
    }

    string acuan = today;
    if (selisihHari(acuan, data.anggaran.tanggalMulai) > 0)
        acuan = data.anggaran.tanggalMulai;

    int jumlahSisaHari = selisihHari(acuan, data.anggaran.tanggalAkhir) + 1;
    if (jumlahSisaHari > 1)
        jatah.sisaHari = jumlahSisaHari;

    for (const Pengeluaran& pengeluaran : data.daftarPengeluaran) {
        if (pengeluaran.tanggal == today)
            jatah.terpakaiHariIni += pengeluaran.nominal;
    }

    jatah.jatahHariIni = (data.sisaSaldo + jatah.terpakaiHariIni) / jatah.sisaHari;
    if (jatah.jatahHariIni > 0)
        jatah.persen = jatah.terpakaiHariIni / jatah.jatahHariIni * 100;
    else
        jatah.persen = 100;
    return jatah;
}

// ---------- transaksi ----------
int idPemasukanBaru() {
    int maks = 0;
    for (const Pemasukan& pemasukan : dataAplikasi().daftarPemasukan) {
        if (pemasukan.id > maks) maks = pemasukan.id;
    }
    return maks + 1;
}

int idPengeluaranBaru() {
    int maks = 0;
    for (const Pengeluaran& pengeluaran : dataAplikasi().daftarPengeluaran) {
        if (pengeluaran.id > maks) maks = pengeluaran.id;
    }
    return maks + 1;
}

bool tambahPemasukan(const string& tanggal, const string& kategori,
                     double nominal, const string& catatan) {
    if (!tanggalValid(tanggal) || kategori.empty() || nominal <= 0) return false;

    Pemasukan pemasukan;
    pemasukan.id = idPemasukanBaru();
    pemasukan.tanggal = tanggal;
    pemasukan.kategori = kategori;
    pemasukan.nominal = nominal;
    pemasukan.catatan = catatan;
    dataAplikasi().daftarPemasukan.push_back(pemasukan);
    reloadData();
    return true;
}

bool tambahPengeluaran(const string& tanggal, const string& kategori,
                       double nominal, const string& catatan) {
    if (!tanggalValid(tanggal) || kategori.empty() || nominal <= 0) return false;

    Pengeluaran pengeluaran;
    pengeluaran.id = idPengeluaranBaru();
    pengeluaran.tanggal = tanggal;
    pengeluaran.kategori = kategori;
    pengeluaran.nominal = nominal;
    pengeluaran.catatan = catatan;
    dataAplikasi().daftarPengeluaran.push_back(pengeluaran);
    reloadData();
    return true;
}

bool editTransaksi(bool pemasukan, int id, const string& tanggal,
                   const string& kategori, double nominal,
                   const string& catatan) {
    if (!tanggalValid(tanggal) || kategori.empty() || nominal <= 0) return false;

    DataAplikasi& data = dataAplikasi();
    if (pemasukan) {
        for (Pemasukan& transaksi : data.daftarPemasukan) {
            if (transaksi.id == id) {
                transaksi.tanggal = tanggal;
                transaksi.kategori = kategori;
                transaksi.nominal = nominal;
                transaksi.catatan = catatan;
                reloadData();
                return true;
            }
        }
    } else {
        for (Pengeluaran& transaksi : data.daftarPengeluaran) {
            if (transaksi.id == id) {
                transaksi.tanggal = tanggal;
                transaksi.kategori = kategori;
                transaksi.nominal = nominal;
                transaksi.catatan = catatan;
                reloadData();
                return true;
            }
        }
    }
    return false;
}

bool hapusTransaksi(bool pemasukan, int id) {
    DataAplikasi& data = dataAplikasi();
    bool ditemukan = false;

    if (pemasukan) {
        for (int i = 0; i < data.daftarPemasukan.size(); i++) {
            if (data.daftarPemasukan[i].id == id) {
                data.daftarPemasukan.erase(data.daftarPemasukan.begin() + i);
                ditemukan = true;
                break;
            }
        }
    } else {
        for (int i = 0; i < data.daftarPengeluaran.size(); i++) {
            if (data.daftarPengeluaran[i].id == id) {
                data.daftarPengeluaran.erase(data.daftarPengeluaran.begin() + i);
                ditemukan = true;
                break;
            }
        }
    }

    if (!ditemukan) return false;
    reloadData();
    return true;
}

// ---------- filter & ringkasan ----------
string hurufKecil(string teks) {
    for (size_t i = 0; i < teks.size(); i++)
        if (teks[i] >= 'A' && teks[i] <= 'Z')
            teks[i] = teks[i] - 'A' + 'a';
    return teks;
}

vector<Pengeluaran> filterKategori(const string& kategori) {
    vector<Pengeluaran> hasil;
    for (const Pengeluaran& pengeluaran : dataAplikasi().daftarPengeluaran) {
        if (hurufKecil(pengeluaran.kategori) == hurufKecil(kategori))
            hasil.push_back(pengeluaran);
    }
    return hasil;
}

vector<Pengeluaran> filterHarian(const string& tanggal) {
    vector<Pengeluaran> hasil;
    for (const Pengeluaran& pengeluaran : dataAplikasi().daftarPengeluaran) {
        if (pengeluaran.tanggal == tanggal)
            hasil.push_back(pengeluaran);
    }
    return hasil;
}

vector<Pengeluaran> filterBulanan(const string& tahunBulan) {
    vector<Pengeluaran> hasil;
    for (const Pengeluaran& pengeluaran : dataAplikasi().daftarPengeluaran) {
        if (pengeluaran.tanggal.compare(0, tahunBulan.size(), tahunBulan) == 0)
            hasil.push_back(pengeluaran);
    }
    return hasil;
}

map<string, double> ringkasanKategori() {
    map<string, double> total;
    for (const Pengeluaran& pengeluaran : dataAplikasi().daftarPengeluaran)
        total[pengeluaran.kategori] += pengeluaran.nominal;
    return total;
}
