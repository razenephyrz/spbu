#include "ui/mainwindow.h"
#include "ui/helpers.h"
#include "services/expense_service.h"
#include <QDialog>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWidget>
#include <map>
#include <string>
using namespace UiHelpers;
QWidget *MainWindow::buildDashboard()
{
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    auto *canvas = new QWidget;
    canvas->setObjectName("canvas");
    auto *layout = new QVBoxLayout(canvas);
    layout->setContentsMargins(32, 28, 32, 32);
    layout->setSpacing(16);

    auto *titleRow = new QHBoxLayout;
    titleRow->addWidget(makeLabel(QStringLiteral("Dashboard"),
                                  "font-size:24px;font-weight:650;"));
    titleRow->addStretch();
    auto *budgetButton = new QPushButton(QStringLiteral("Atur anggaran"));
    budgetButton->setCursor(Qt::PointingHandCursor);
    connect(budgetButton, &QPushButton::clicked, this, &MainWindow::openBudgetDialog);
    titleRow->addWidget(budgetButton);
    auto *addButton = new QPushButton(QStringLiteral("+ Catat pengeluaran"));
    addButton->setObjectName("primaryButton");
    addButton->setCursor(Qt::PointingHandCursor);
    connect(addButton, &QPushButton::clicked, this, &MainWindow::addTransaction);
    titleRow->addWidget(addButton);
    layout->addLayout(titleRow);

    auto *leadPanel = makePanel();
    auto *leadLayout = new QHBoxLayout(leadPanel);
    leadLayout->setContentsMargins(22, 20, 22, 20);
    leadLayout->setSpacing(24);

    auto *dailyBlock = new QWidget;
    auto *dailyLayout = new QVBoxLayout(dailyBlock);
    dailyLayout->setContentsMargins(0, 0, 0, 0);
    dailyLayout->setSpacing(8);
    dailyLayout->addWidget(makeLabel(QStringLiteral("Jatah aman hari ini"),
                                     "color:#68716c;font-size:13px;"));
    m_dailyAllowanceValue = makeLabel(QStringLiteral("Rp 0"),
                                      "font-size:34px;font-weight:650;");
    dailyLayout->addWidget(m_dailyAllowanceValue);
    m_remainingDaysValue = makeLabel(QStringLiteral("0 hari tersisa"),
                                     "color:#68716c;font-size:13px;");
    dailyLayout->addWidget(m_remainingDaysValue);
    leadLayout->addWidget(dailyBlock, 2);

    auto *statusBlock = new QWidget;
    auto *statusLayout = new QVBoxLayout(statusBlock);
    statusLayout->setContentsMargins(0, 0, 0, 0);
    statusLayout->setSpacing(10);
    auto *statusRow = new QHBoxLayout;
    statusRow->addWidget(makeLabel(QStringLiteral("Status anggaran"),
                                   "color:#68716c;font-size:13px;"));
    statusRow->addStretch();
    m_statusValue = makeLabel(QStringLiteral("Aman"),
                              "font-size:14px;font-weight:650;");
    statusRow->addWidget(m_statusValue);
    statusLayout->addLayout(statusRow);
    m_budgetProgress = new QProgressBar;
    m_budgetProgress->setRange(0, 100);
    m_budgetProgress->setValue(0);
    m_budgetProgress->setTextVisible(false);
    statusLayout->addWidget(m_budgetProgress);
    leadLayout->addWidget(statusBlock, 3);
    layout->addWidget(leadPanel);

    auto *kpiRow = new QHBoxLayout;
    kpiRow->setSpacing(16);
    auto *balancePanel = makePanel();
    auto *balanceLayout = new QVBoxLayout(balancePanel);
    balanceLayout->setContentsMargins(20, 17, 20, 17);
    balanceLayout->setSpacing(8);
    balanceLayout->addWidget(makeLabel(QStringLiteral("Sisa saldo"),
                                       "color:#68716c;font-size:13px;"));
    m_balanceValue = makeLabel(QStringLiteral("Rp 0"),
                               "font-size:23px;font-weight:650;");
    balanceLayout->addWidget(m_balanceValue);
    kpiRow->addWidget(balancePanel, 1);

    auto *spentPanel = makePanel();
    auto *spentLayout = new QVBoxLayout(spentPanel);
    spentLayout->setContentsMargins(20, 17, 20, 17);
    spentLayout->setSpacing(8);
    spentLayout->addWidget(makeLabel(QStringLiteral("Total pengeluaran"),
                                     "color:#68716c;font-size:13px;"));
    m_spentValue = makeLabel(QStringLiteral("Rp 0"),
                             "font-size:23px;font-weight:650;");
    spentLayout->addWidget(m_spentValue);
    kpiRow->addWidget(spentPanel, 1);

    auto *mostPanel = makePanel();
    auto *mostLayout = new QVBoxLayout(mostPanel);
    mostLayout->setContentsMargins(20, 17, 20, 17);
    mostLayout->setSpacing(8);
    mostLayout->addWidget(makeLabel(QStringLiteral("Kategori terboros"),
                                   "color:#68716c;font-size:13px;"));
    m_mostSpentCategoryValue = makeLabel(QStringLiteral("-"),
                                         "font-size:18px;font-weight:650;");
    m_mostSpentValue = makeLabel(QStringLiteral("Rp 0"),
                                 "color:#68716c;font-size:13px;");
    mostLayout->addWidget(m_mostSpentCategoryValue);
    mostLayout->addWidget(m_mostSpentValue);
    kpiRow->addWidget(mostPanel, 1);
    layout->addLayout(kpiRow);

    auto *bottomRow = new QHBoxLayout;
    bottomRow->setSpacing(16);

    auto *categoryPanel = makePanel();
    auto *categoryPanelLayout = new QVBoxLayout(categoryPanel);
    categoryPanelLayout->setContentsMargins(20, 17, 20, 18);
    categoryPanelLayout->setSpacing(10);
    auto *categoryTitle = new QHBoxLayout;
    categoryTitle->addWidget(makeLabel(QStringLiteral("Pengeluaran per kategori"),
                                       "font-size:15px;font-weight:650;"));
    categoryTitle->addStretch();
    auto *summaryButton = new QPushButton(QStringLiteral("Lihat ringkasan"));
    summaryButton->setFlat(true);
    summaryButton->setStyleSheet("border:0;color:#477b62;padding:0;font-weight:650;");
    connect(summaryButton, &QPushButton::clicked, this, &MainWindow::openSummaryDialog);
    categoryTitle->addWidget(summaryButton);
    categoryPanelLayout->addLayout(categoryTitle);
    m_categoryLayout = new QVBoxLayout;
    m_categoryLayout->setSpacing(9);
    categoryPanelLayout->addLayout(m_categoryLayout);
    bottomRow->addWidget(categoryPanel, 1);

    auto *quickPanel = makePanel();
    auto *quickLayout = new QVBoxLayout(quickPanel);
    quickLayout->setContentsMargins(20, 17, 20, 18);
    quickLayout->setSpacing(12);
    quickLayout->addWidget(makeLabel(QStringLiteral("Rincian periode"),
                                     "font-size:15px;font-weight:650;"));
    auto *periodLabel = makeLabel(QStringLiteral(""), "color:#68716c;font-size:13px;");
    periodLabel->setObjectName("periodLabel");
    quickLayout->addWidget(periodLabel);
    quickLayout->addStretch();
    bottomRow->addWidget(quickPanel, 1);
    layout->addLayout(bottomRow);
    layout->addStretch();

    scroll->setWidget(canvas);
    return scroll;
}

void MainWindow::refreshCategorySummary()
{
    const std::map<std::string, double> totals =
        ExpenseService::hitungTotalPerKategori(m_pengeluaran);
    if (m_categoryLayout)
        clearLayout(m_categoryLayout);

    std::string mostCategory;
    double mostAmount = 0.0;
    for (const auto &entry : totals) {
        if (entry.second > mostAmount) {
            mostAmount = entry.second;
            mostCategory = entry.first;
        }
        if (m_categoryLayout) {
            auto *row = new QWidget;
            auto *rowLayout = new QHBoxLayout(row);
            rowLayout->setContentsMargins(0, 0, 0, 0);
            rowLayout->addWidget(makeLabel(stdStringToQString(entry.first),
                                           "font-size:13px;font-weight:500;"));
            rowLayout->addStretch();
            rowLayout->addWidget(makeLabel(money(entry.second),
                                           "font-size:13px;font-weight:600;"));
            m_categoryLayout->addWidget(row);
        }
    }
    if (totals.empty()) {
        if (m_categoryLayout)
            m_categoryLayout->addWidget(makeLabel(QStringLiteral("Belum ada pengeluaran"),
                                                  "color:#68716c;font-size:13px;"));
    }
    if (m_mostSpentCategoryValue)
        m_mostSpentCategoryValue->setText(mostCategory.empty()
                                              ? QStringLiteral("-")
                                              : stdStringToQString(mostCategory));
    if (m_mostSpentValue)
        m_mostSpentValue->setText(mostAmount > 0 ? money(mostAmount)
                                                 : QStringLiteral("Rp 0"));
}

void MainWindow::openSummaryDialog()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Ringkasan Kategori"));
    dialog.setModal(true);
    dialog.setMinimumSize(430, 360);
    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(24, 22, 24, 20);
    layout->setSpacing(14);
    layout->addWidget(makeLabel(QStringLiteral("Ringkasan Kategori"),
                                "font-size:19px;font-weight:650;"));

    auto *table = new QTableWidget;
    table->setColumnCount(2);
    table->setHorizontalHeaderLabels({QStringLiteral("Kategori"), QStringLiteral("Total")});
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setShowGrid(false);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);

    const std::map<std::string, double> totals =
        ExpenseService::hitungTotalPerKategori(m_pengeluaran);
    table->setRowCount(static_cast<int>(totals.size()));
    int row = 0;
    std::string mostCategory;
    double mostAmount = 0.0;
    for (const auto &entry : totals) {
        table->setItem(row, 0, new QTableWidgetItem(stdStringToQString(entry.first)));
        auto *amount = new QTableWidgetItem(money(entry.second));
        amount->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        table->setItem(row, 1, amount);
        table->setRowHeight(row, 44);
        if (entry.second > mostAmount) {
            mostAmount = entry.second;
            mostCategory = entry.first;
        }
        ++row;
    }
    if (totals.empty())
        layout->addWidget(makeLabel(QStringLiteral("Belum ada pengeluaran"),
                                    "color:#68716c;font-size:13px;"));
    layout->addWidget(table);
    layout->addWidget(makeLabel(
        mostCategory.empty()
            ? QStringLiteral("Kategori terboros: -")
            : QStringLiteral("Kategori terboros: %1 (%2)")
                  .arg(stdStringToQString(mostCategory), money(mostAmount)),
        "font-size:14px;font-weight:650;"));

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    dialog.exec();
}
