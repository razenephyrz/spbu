#ifndef HALAMANCHART_H
#define HALAMANCHART_H

#include <QWidget>
#include "ui_halamanchart.h"

// Halaman dibuat dari ui/halaman/halamanchart.ui.
// Akses widget lewat anggota `ui`, contoh: ui.btnChartKeluar.
class HalamanChart : public QWidget {
public:
    explicit HalamanChart(QWidget *parent = nullptr) : QWidget(parent) { ui.setupUi(this); }
    Ui::HalamanChart ui;
};

#endif // HALAMANCHART_H
