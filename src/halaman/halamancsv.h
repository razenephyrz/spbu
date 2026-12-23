#ifndef HALAMANCSV_H
#define HALAMANCSV_H

#include <QWidget>
#include "ui_halamancsv.h"

class HalamanCsv : public QWidget {
public:
    explicit HalamanCsv(QWidget *parent = nullptr) : QWidget(parent) { ui.setupUi(this); }
    Ui::HalamanCsv ui;
};

#endif // HALAMANCSV_H
