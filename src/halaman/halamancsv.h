#ifndef HALAMANCSV_H
#define HALAMANCSV_H

#include <QWidget>
#include "ui_halamancsv.h"

// Halaman dibuat dari ui/halaman/halamancsv.ui.
// Akses widget lewat anggota `ui`, contoh: ui.btnExpTransaksi.
class HalamanCsv : public QWidget {
public:
    explicit HalamanCsv(QWidget *parent = nullptr) : QWidget(parent) { ui.setupUi(this); }
    Ui::HalamanCsv ui;
};

#endif // HALAMANCSV_H
