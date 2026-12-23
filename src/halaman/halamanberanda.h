#ifndef HALAMANBERANDA_H
#define HALAMANBERANDA_H

#include <QWidget>
#include "ui_halamanberanda.h"

class HalamanBeranda : public QWidget {
public:
    explicit HalamanBeranda(QWidget *parent = nullptr) : QWidget(parent) { ui.setupUi(this); }
    Ui::HalamanBeranda ui;
};

#endif
