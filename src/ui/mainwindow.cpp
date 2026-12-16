#include "ui/mainwindow.h"
#include "ui/helpers.h"
#include "services/expense_service.h"
#include "ui_mainwindow.h"
#include <QDir>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStyle>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>
#include <cmath>
using namespace UiHelpers;
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    m_dataDirectory = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                          .filePath(QStringLiteral("UAS"));
    QDir().mkpath(m_dataDirectory);
    muatData();
    buildInterface();
    refreshAll();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::buildInterface()
{
    setWindowTitle(QStringLiteral("Saku - Budgeting Anak Kos"));
    resize(1380, 900);
    setMinimumSize(980, 680);
    setStyleSheet(R"(
        QMainWindow, QWidget#canvas { background:#f7f8f7; color:#202522; }
        QWidget { font-family:"Segoe UI","Arial",sans-serif; font-size:14px; }
        QFrame#panel { background:#ffffff; border:1px solid #e6eae7; border-radius:8px; }
        QLabel { color:#202522; }
        QPushButton { min-height:34px; padding:0 14px; border:1px solid #d9dfdb;
                      border-radius:6px; background:#ffffff; color:#202522; font-weight:500; }
        QPushButton:hover { background:#f0f3f1; }
        QPushButton:pressed { background:#e4e9e5; }
        QPushButton#primaryButton { color:#ffffff; background:#202522; border-color:#202522; }
        QPushButton#primaryButton:hover { background:#39433d; }
        QPushButton#dangerButton { color:#a33b32; border-color:#eccfc9; background:#fffafa; }
        QPushButton#navButton { text-align:left; border:0; background:transparent;
                                color:#59635d; padding:0 12px; min-height:38px; }
        QPushButton#navButton:hover { background:#eef1ef; }
        QPushButton#navButton[active="true"] { background:#e9edea; color:#202522; font-weight:650; }
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateEdit {
            min-height:34px; padding:0 10px; border:1px solid #d4dbd6;
            border-radius:6px; background:#ffffff; color:#202522;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus, QDateEdit:focus {
            border:1px solid #477b62;
        }
        QTableWidget { background:#ffffff; border:1px solid #e6eae7; border-radius:8px;
                       gridline-color:#eef1ef; selection-background-color:#e9edea;
                       selection-color:#202522; }
        QHeaderView::section { background:#ffffff; border:0; border-bottom:1px solid #e6eae7;
                               color:#68716c; padding:10px 12px; font-size:12px; font-weight:500; }
        QTableWidget::item { padding:7px 10px; border-bottom:1px solid #f0f2f0; }
        QScrollArea { border:0; background:transparent; }
        QProgressBar { border:0; background:#edf0ee; border-radius:4px;
                       min-height:8px; max-height:8px; }
    )");

    auto *root = new QWidget;
    auto *rootLayout = new QHBoxLayout(root);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto *sidebar = new QWidget;
    sidebar->setFixedWidth(220);
    sidebar->setStyleSheet("background:#f7f8f7;border-right:1px solid #e6eae7;");
    auto *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(18, 22, 18, 18);
    sidebarLayout->setSpacing(7);
    sidebarLayout->addWidget(makeLabel(QStringLiteral("saku"),
                                      "font-size:24px;font-weight:700;letter-spacing:-1px;"));
    sidebarLayout->addWidget(makeLabel(QStringLiteral("Budget anak kos"),
                                      "color:#68716c;font-size:12px;margin-bottom:22px;"));

    const QStringList names{
        QStringLiteral("Dashboard"), QStringLiteral("Pengeluaran"), QStringLiteral("Anggaran")
    };
    for (int i = 0; i < names.size(); ++i) {
        auto *button = new QPushButton(names.at(i));
        button->setObjectName("navButton");
        button->setProperty("active", i == 0);
        button->setCursor(Qt::PointingHandCursor);
        connect(button, &QPushButton::clicked, this, [this, i] { setActivePage(i); });
        sidebarLayout->addWidget(button);
        m_navButtons.append(button);
    }
    sidebarLayout->addStretch();

    auto *periodFrame = new QFrame;
    periodFrame->setStyleSheet("border-top:1px solid #e6eae7;");
    auto *periodLayout = new QVBoxLayout(periodFrame);
    periodLayout->setContentsMargins(4, 14, 4, 0);
    periodLayout->setSpacing(4);
    periodLayout->addWidget(makeLabel(QStringLiteral("Periode aktif"),
                                      "font-size:12px;font-weight:600;"));
    periodLayout->addWidget(makeLabel(QStringLiteral("Anggaran bulanan"),
                                      "color:#68716c;font-size:12px;"));
    sidebarLayout->addWidget(periodFrame);

    m_pages = new QStackedWidget;
    m_dashboardPage = buildDashboard();
    m_transactionsPage = buildTransactionsPage();
    m_budgetPage = buildBudgetPage();
    m_pages->addWidget(m_dashboardPage);
    m_pages->addWidget(m_transactionsPage);
    m_pages->addWidget(m_budgetPage);

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(m_pages, 1);
    setCentralWidget(root);
}

void MainWindow::refreshAll()
{
    const double spent = totalPengeluaran();
    const double remaining = sisaSaldo();
    const int remainingDays = hitungSisaHari();
    const double daily = ExpenseService::hitungJatahHarian(m_anggaran, m_pengeluaran, remainingDays);
    const double netBudget = m_anggaran.uangBulanan - m_anggaran.biayaTetap;
    const double usage = netBudget > 0
        ? std::clamp(spent / netBudget * 100.0, 0.0, 100.0)
        : (spent > 0 ? 100.0 : 0.0);

    if (m_balanceValue)
        m_balanceValue->setText(money(remaining));
    if (m_spentValue)
        m_spentValue->setText(money(spent));
    if (m_dailyAllowanceValue)
        m_dailyAllowanceValue->setText(money(daily));
    if (m_remainingDaysValue)
        m_remainingDaysValue->setText(QStringLiteral("%1 hari tersisa").arg(remainingDays));

    if (m_budgetProgress) {
        m_budgetProgress->setRange(0, 100);
        m_budgetProgress->setValue(static_cast<int>(usage));
        applyProgressStyle(m_budgetProgress, usage);
    }
    if (m_statusValue) {
        if (usage < 70.0) {
            m_statusValue->setText(QStringLiteral("Aman"));
            m_statusValue->setStyleSheet("color:#247b50;font-size:14px;font-weight:650;");
        } else if (usage < 90.0) {
            m_statusValue->setText(QStringLiteral("Waspada"));
            m_statusValue->setStyleSheet("color:#92400e;font-size:14px;font-weight:650;");
        } else {
            m_statusValue->setText(QStringLiteral("Boros"));
            m_statusValue->setStyleSheet("color:#c4242a;font-size:14px;font-weight:650;");
        }
    }

    refreshCategorySummary();
    refreshTransactionTable();

    if (auto *period = findChild<QLabel *>("periodLabel")) {
        const QDate start = stringToDate(m_anggaran.tanggalMulai);
        const QDate end = stringToDate(m_anggaran.tanggalAkhir);
        period->setText(QStringLiteral("%1 – %2")
                            .arg(start.toString("d MMM yyyy"),
                                 end.toString("d MMM yyyy")));
    }
    if (auto *label = findChild<QLabel *>("uangBulananLabel"))
        label->setText(money(m_anggaran.uangBulanan));
    if (auto *label = findChild<QLabel *>("biayaTetapLabel"))
        label->setText(money(m_anggaran.biayaTetap));
    if (auto *label = findChild<QLabel *>("anggaranBersihLabel"))
        label->setText(money(netBudget));
    if (auto *label = findChild<QLabel *>("budgetPeriodLabel")) {
        const QDate start = stringToDate(m_anggaran.tanggalMulai);
        const QDate end = stringToDate(m_anggaran.tanggalAkhir);
        label->setText(QStringLiteral("%1 – %2")
                           .arg(start.toString("d MMM yyyy"),
                                end.toString("d MMM yyyy")));
    }
}

void MainWindow::applyProgressStyle(QProgressBar *progress, double value)
{
    QString color;
    if (value < 70.0)
        color = "#477b62";
    else if (value < 90.0)
        color = "#d58b28";
    else
        color = "#b84a42";
    progress->setStyleSheet(QStringLiteral(
        "QProgressBar { border:0; background:#edf0ee; border-radius:4px;"
        " min-height:8px; max-height:8px; }"
        "QProgressBar::chunk { background:%1; border-radius:4px; }").arg(color));
}

void MainWindow::setActivePage(int index)
{
    if (!m_pages)
        return;
    m_pages->setCurrentIndex(index);
    for (int i = 0; i < m_navButtons.size(); ++i) {
        m_navButtons.at(i)->setProperty("active", i == index);
        m_navButtons.at(i)->style()->unpolish(m_navButtons.at(i));
        m_navButtons.at(i)->style()->polish(m_navButtons.at(i));
    }
}

double MainWindow::totalPengeluaran() const
{
    double total = 0.0;
    const QDate start = stringToDate(m_anggaran.tanggalMulai);
    const QDate end = stringToDate(m_anggaran.tanggalAkhir);
    for (const Pengeluaran &pengeluaran : m_pengeluaran) {
        const QDate date = stringToDate(pengeluaran.tanggal);
        if (date.isValid() && date >= start && date <= end)
            total += pengeluaran.nominal;
    }
    return total;
}

double MainWindow::sisaSaldo() const
{
    return m_anggaran.uangBulanan - m_anggaran.biayaTetap - totalPengeluaran();
}

int MainWindow::hitungSisaHari() const
{
    const QDate today = QDate::currentDate();
    const QDate end = stringToDate(m_anggaran.tanggalAkhir);
    if (!end.isValid())
        return 1;
    return static_cast<int>(std::max<qint64>(1, today.daysTo(end) + 1));
}
