#ifndef HALAMANCHART_H
#define HALAMANCHART_H

#include <QWidget>
#include "ui_halamanchart.h"

class HalamanChart : public QWidget {
public:
    explicit HalamanChart(QWidget *parent = nullptr) : QWidget(parent) { ui.setupUi(this); }
    Ui::HalamanChart ui;
};

#endif // HALAMANCHART_H
