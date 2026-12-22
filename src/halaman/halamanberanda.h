#ifndef HALAMANBERANDA_H
#define HALAMANBERANDA_H

#include <QWidget>
#include "ui_halamanberanda.h"

// Halaman dibuat dari ui/halaman/halamanberanda.ui.
// Akses widget lewat anggota `ui`, contoh: ui.btnPengeluaranMain.
class HalamanBeranda : public QWidget {
public:
    explicit HalamanBeranda(QWidget *parent = nullptr) : QWidget(parent) { ui.setupUi(this); }
    Ui::HalamanBeranda ui;
};

#endif // HALAMANBERANDA_H
