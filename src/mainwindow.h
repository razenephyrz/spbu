#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include "ui_mainwindow.h"

class QFrame;

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void setupNavigation();
    void setupHome();
    void setupTransactions();
    void setupChart();
    void setupCsv();

    void attachTransactionActions(QFrame *transactionRow);
    void refreshAll();
    void refreshTransactions();
    void refreshHome();
    void refreshChart(bool income);
    void refreshCsvPreview();
    void refreshTransactionTotals();
    void addTransaction(bool income);

    Ui::MainWindow ui_;
    bool chartIncome_ = false;
};

#endif // MAINWINDOW_H
