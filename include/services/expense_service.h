#pragma once
#include "model/expense.h"
#include <map>
#include <vector>

namespace ExpenseService {

double hitungJatahHarian(const AnggaranBulanan &anggaran,
                         const std::vector<Pengeluaran> &daftar,
                         int sisaHari);
void tambahPengeluaran(std::vector<Pengeluaran> &daftar,
                       const Pengeluaran &pengeluaran);
bool hapusPengeluaran(std::vector<Pengeluaran> &daftar, int id);
std::map<std::string, double> hitungTotalPerKategori(
    const std::vector<Pengeluaran> &daftar);

}
