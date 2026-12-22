#ifndef DEMOWINDOW_H
#define DEMOWINDOW_H

#include <QMainWindow>

#include "ui_jendelautama.h"

class QFrame;

class DemoWindow : public QMainWindow {
public:
    explicit DemoWindow(QWidget *parent = nullptr);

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

    Ui::JendelaUtama ui_;
    bool chartIncome_ = false;
};

#endif // DEMOWINDOW_H
