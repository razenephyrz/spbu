// Budgeting Anak Kos - titik masuk program.
#include "budget.h"
#include "storage.h"
#include "ui.h"
#include <iostream>

using namespace std;

int main() {
    if (!muatData()) {
        cout << "Selamat datang! Atur anggaran periode ini dulu.\n";
        aturAnggaran();
    }
    jalankanMenu();
    return 0;
}
