#ifndef HALAMANMUTASI_H
#define HALAMANMUTASI_H

#include <QWidget>
#include "ui_halamanmutasi.h"

class HalamanMutasi : public QWidget {
public:
    explicit HalamanMutasi(QWidget *parent = nullptr) : QWidget(parent) { ui.setupUi(this); }
    Ui::HalamanMutasi ui;
};

#endif // HALAMANMUTASI_H
