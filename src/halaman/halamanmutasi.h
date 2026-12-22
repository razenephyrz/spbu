#ifndef HALAMANMUTASI_H
#define HALAMANMUTASI_H

#include <QWidget>
#include "ui_halamanmutasi.h"

// Halaman dibuat dari ui/halaman/halamanmutasi.ui.
// Akses widget lewat anggota `ui`, contoh: ui.btnMutKeluar.
class HalamanMutasi : public QWidget {
public:
    explicit HalamanMutasi(QWidget *parent = nullptr) : QWidget(parent) { ui.setupUi(this); }
    Ui::HalamanMutasi ui;
};

#endif // HALAMANMUTASI_H
