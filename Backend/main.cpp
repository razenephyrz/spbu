// Budgeting Anak Kos - titik masuk program.
#include "budget.h"
#include "storage.h"
#include "ui.h"
#include <iostream>

int main() {
    if (!muatData()) {
        std::cout << "Selamat datang! Atur anggaran periode ini dulu.\n";
        aturAnggaran();
    }
    jalankanMenu();
    return 0;
}
