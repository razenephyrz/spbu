#pragma once

#include "model/expense.h"
#include <QMainWindow>
#include <QString>
#include <QVector>
#include <string>
#include <vector>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QProgressBar;
class QStackedWidget;
class QTableWidget;
class QVBoxLayout;
class QWidget;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    bool simpanKeCSV(const std::string &namaFile,
                     const std::vector<Pengeluaran> &daftar) const;
    bool muatDariCSV(const std::string &namaFile, std::vector<Pengeluaran> &daftar);
    bool simpanAnggaranCSV() const;
    bool muatAnggaranCSV();
    void muatData();
    void simpanData();

    void buildInterface();
    QWidget *buildDashboard();
    QWidget *buildTransactionsPage();
    QWidget *buildBudgetPage();
    void refreshAll();
    void refreshTransactionTable();
    void refreshCategorySummary();
    void addTransaction();
    void editTransaction();
    void deleteTransaction();
    void openBudgetDialog();
    void openSummaryDialog();
    void setActivePage(int index);
    double totalPengeluaran() const;
    double sisaSaldo() const;
    int hitungSisaHari() const;
    void applyProgressStyle(QProgressBar *progress, double value);

    Ui::MainWindow *ui;
    AnggaranBulanan m_anggaran;
    std::vector<Pengeluaran> m_pengeluaran;
    QString m_dataDirectory;
    QStackedWidget *m_pages = nullptr;
    QVector<QPushButton *> m_navButtons;
    QLabel *m_balanceValue = nullptr;
    QLabel *m_dailyAllowanceValue = nullptr;
    QLabel *m_spentValue = nullptr;
    QLabel *m_remainingDaysValue = nullptr;
    QLabel *m_statusValue = nullptr;
    QLabel *m_mostSpentValue = nullptr;
    QLabel *m_mostSpentCategoryValue = nullptr;
    QProgressBar *m_budgetProgress = nullptr;
    QVBoxLayout *m_categoryLayout = nullptr;
    QTableWidget *m_transactionTable = nullptr;
    QLineEdit *m_transactionSearch = nullptr;
    QComboBox *m_categoryFilter = nullptr;
    QWidget *m_dashboardPage = nullptr;
    QWidget *m_transactionsPage = nullptr;
    QWidget *m_budgetPage = nullptr;
};
