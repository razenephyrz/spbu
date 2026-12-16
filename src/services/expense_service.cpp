#include "services/expense_service.h"

#include <algorithm>

namespace ExpenseService {

double hitungJatahHarian(const AnggaranBulanan &anggaran,
                         const std::vector<Pengeluaran> &daftar,
                         int sisaHari)
{
    double sisa = anggaran.uangBulanan - anggaran.biayaTetap;
    for (const Pengeluaran &pengeluaran : daftar)
        sisa -= pengeluaran.nominal;
    if (sisaHari <= 0)
        return sisa;
    return sisa / sisaHari;
}

void tambahPengeluaran(std::vector<Pengeluaran> &daftar,
                       const Pengeluaran &pengeluaran)
{
    int nextId = 1;
    for (const Pengeluaran &existing : daftar)
        nextId = std::max(nextId, existing.id + 1);
    Pengeluaran copy = pengeluaran;
    copy.id = nextId;
    daftar.push_back(copy);
}

bool hapusPengeluaran(std::vector<Pengeluaran> &daftar, int id)
{
    auto it = std::find_if(daftar.begin(), daftar.end(),
                           [id](const Pengeluaran &item) { return item.id == id; });
    if (it == daftar.end())
        return false;
    daftar.erase(it);
    return true;
}

std::map<std::string, double> hitungTotalPerKategori(
    const std::vector<Pengeluaran> &daftar)
{
    std::map<std::string, double> totals;
    for (const Pengeluaran &pengeluaran : daftar)
        totals[pengeluaran.kategori] += pengeluaran.nominal;
    return totals;
}
}
