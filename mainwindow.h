#pragma once

#include <QDate>
#include <QMainWindow>
#include <QVector>

class ExpenseChart;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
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
    struct Transaction {
        QString title;
        QString category;
        QDate date;
        qint64 amount = 0;
        bool income = false;
    };

    void seedTransactions();
    void buildInterface();
    QWidget *buildOverviewPage();
    QWidget *buildTransactionsPage();
    QWidget *buildBudgetsPage();
    QWidget *buildPageShell(const QString &title, const QString &description,
                            QWidget **contentHost, QVBoxLayout **contentLayout);
    QWidget *makeTransactionRow(const Transaction &transaction);
    QWidget *makeCategoryRow(const QString &category, qint64 spent, qint64 budget);
    void refreshData();
    void refreshTransactionTable();
    void addTransaction();
    void setActivePage(int index);
    qint64 totalFor(bool income) const;
    qint64 spentForCategory(const QString &category) const;

    Ui::MainWindow *ui;
    QVector<Transaction> m_transactions;
    QStackedWidget *m_pages = nullptr;
    QVector<QPushButton *> m_navButtons;
    QLabel *m_balanceValue = nullptr;
    QLabel *m_spentValue = nullptr;
    QLabel *m_incomeValue = nullptr;
    QLabel *m_budgetRemainingValue = nullptr;
    QLabel *m_budgetSpentSummary = nullptr;
    QLabel *m_budgetIncomeSummary = nullptr;
    ExpenseChart *m_expenseChart = nullptr;
    QVBoxLayout *m_recentTransactionsLayout = nullptr;
    QVBoxLayout *m_budgetOverviewLayout = nullptr;
    QVBoxLayout *m_budgetPageLayout = nullptr;
    QTableWidget *m_transactionTable = nullptr;
    QLineEdit *m_transactionSearch = nullptr;
    QComboBox *m_transactionTypeFilter = nullptr;
    QWidget *m_overviewPage = nullptr;
    QWidget *m_transactionsPage = nullptr;
    QWidget *m_budgetsPage = nullptr;
};
