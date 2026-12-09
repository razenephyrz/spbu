#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPainter>
#include <QPushButton>
#include <QProgressBar>
#include <QScrollArea>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <algorithm>

namespace {

const QColor ink("#202522");
const QColor muted("#68716c");
const QColor accent("#477b62");
const QColor grid("#e7ebe8");
const qint64 monthlyBudget = 3000000;

QString money(qint64 amount)
{
    const QLocale idLocale(QLocale::Indonesian, QLocale::Indonesia);
    return QStringLiteral("Rp ") + idLocale.toString(amount);
}

QLabel *makeLabel(const QString &text, const QString &style = QString())
{
    auto *label = new QLabel(text);
    if (!style.isEmpty())
        label->setStyleSheet(style);
    return label;
}

QFrame *makePanel(QWidget *parent = nullptr)
{
    auto *panel = new QFrame(parent);
    panel->setObjectName("panel");
    panel->setFrameShape(QFrame::NoFrame);
    return panel;
}

QWidget *makeKpi(const QString &title, QLabel **valueOutput, bool emphasize = false)
{
    auto *container = new QWidget;
    auto *layout = new QVBoxLayout(container);
    layout->setContentsMargins(20, 17, 20, 17);
    layout->setSpacing(8);
    layout->addWidget(makeLabel(title, "color:#68716c;font-size:13px;"));

    auto *value = makeLabel(QStringLiteral("Rp 0"),
                            QStringLiteral("color:#202522;font-size:%1px;font-weight:%2;")
                                .arg(emphasize ? 25 : 21)
                                .arg(emphasize ? 650 : 550));
    value->setObjectName("kpiValue");
    layout->addWidget(value);
    *valueOutput = value;
    return container;
}

void clearLayout(QVBoxLayout *layout)
{
    while (QLayoutItem *item = layout->takeAt(0)) {
        if (QWidget *widget = item->widget())
            widget->deleteLater();
        delete item;
    }
}

QString monthTitle(const QDate &date)
{
    return QLocale(QLocale::Indonesian, QLocale::Indonesia).toString(date, "MMMM yyyy");
}

} // namespace

class ExpenseChart final : public QWidget
{
public:
    explicit ExpenseChart(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setMinimumHeight(218);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    }

    void setValues(const QVector<qint64> &values)
    {
        m_values = values;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.fillRect(rect(), Qt::white);

        const int left = 66;
        const int right = 12;
        const int top = 16;
        const int bottom = 36;
        const QRectF plot(left, top, qMax(1, width() - left - right),
                          qMax(1, height() - top - bottom));
        const qint64 maxValue = 1500000;

        QFont axisFont = painter.font();
        axisFont.setPixelSize(11);
        painter.setFont(axisFont);
        painter.setPen(muted);
        const QVector<qint64> ticks{0, 500000, 1000000, 1500000};
        for (qint64 tick : ticks) {
            const qreal y = plot.bottom() - (qreal(tick) / maxValue) * plot.height();
            painter.setPen(QPen(grid, 1));
            painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));
            painter.setPen(muted);
            QString tickText = tick == 0 ? QStringLiteral("0")
                              : tick >= 1000000 ? QStringLiteral("%1 jt").arg(tick / 1000000)
                                                : QStringLiteral("%1 rb").arg(tick / 1000);
            painter.drawText(QRectF(0, y - 9, left - 10, 18), Qt::AlignRight | Qt::AlignVCenter,
                             tickText);
        }

        const QStringList labels{QStringLiteral("1–7"), QStringLiteral("8–14"),
                                 QStringLiteral("15–21"), QStringLiteral("22–akhir")};
        const int count = qMin(labels.size(), m_values.size());
        const qreal slot = plot.width() / qMax(1, count);
        const qreal barWidth = qMin<qreal>(46, slot * 0.42);
        for (int i = 0; i < count; ++i) {
            const qreal barHeight = (qreal(m_values.at(i)) / maxValue) * plot.height();
            const QRectF bar(plot.left() + i * slot + (slot - barWidth) / 2,
                             plot.bottom() - barHeight, barWidth, barHeight);
            painter.setPen(Qt::NoPen);
            painter.setBrush(accent);
            painter.drawRoundedRect(bar, 3, 3);
            painter.setPen(muted);
            painter.drawText(QRectF(plot.left() + i * slot, plot.bottom() + 8, slot, 20),
                             Qt::AlignHCenter | Qt::AlignTop, labels.at(i));
        }
    }

private:
    QVector<qint64> m_values;
};

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    seedTransactions();
    buildInterface();
    refreshData();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::seedTransactions()
{
    const QDate today = QDate::currentDate();
    m_transactions = {
        {QStringLiteral("Gaji bulanan"), QStringLiteral("Gaji"), today.addDays(-2), 8500000, true},
        {QStringLiteral("Belanja bulanan"), QStringLiteral("Belanja"), today.addDays(-11), 620000, false},
        {QStringLiteral("Tagihan listrik"), QStringLiteral("Tagihan"), today.addDays(-10), 350000, false},
        {QStringLiteral("Makan siang"), QStringLiteral("Makanan"), today.addDays(-13), 112000, false},
        {QStringLiteral("Transportasi"), QStringLiteral("Transportasi"), today.addDays(-16), 42000, false},
        {QStringLiteral("Langganan musik"), QStringLiteral("Gaya hidup"), today.addDays(-17), 79000, false},
        {QStringLiteral("Kopi sore"), QStringLiteral("Makanan"), today.addDays(-20), 38000, false},
        {QStringLiteral("Transportasi"), QStringLiteral("Transportasi"), today.addDays(-22), 28000, false},
        {QStringLiteral("Makan malam"), QStringLiteral("Makanan"), today.addDays(-27), 85000, false},
        {QStringLiteral("Proyek desain"), QStringLiteral("Freelance"), today.addDays(-8), 1250000, true}
    };
    std::sort(m_transactions.begin(), m_transactions.end(),
              [](const Transaction &a, const Transaction &b) { return a.date > b.date; });
}

void MainWindow::buildInterface()
{
    setWindowTitle(QStringLiteral("Saku — Keuangan pribadi"));
    resize(1380, 900);
    setMinimumSize(980, 680);
    setStyleSheet(R"(
        QMainWindow, QWidget#canvas { background:#f7f8f7; color:#202522; }
        QWidget { font-family:"Segoe UI", "Arial", sans-serif; font-size:14px; }
        QFrame#panel { background:#ffffff; border:1px solid #e6eae7; border-radius:8px; }
        QLabel { color:#202522; }
        QPushButton { min-height:34px; padding:0 14px; border:1px solid #d9dfdb;
                      border-radius:6px; background:#ffffff; color:#202522; font-weight:500; }
        QPushButton:hover { background:#f0f3f1; }
        QPushButton:pressed { background:#e6ebe7; }
        QPushButton#primaryButton { color:#ffffff; background:#202522; border-color:#202522; }
        QPushButton#primaryButton:hover { background:#39433d; }
        QPushButton#navButton { text-align:left; border:0; background:transparent;
                                color:#59635d; padding:0 12px; min-height:38px; }
        QPushButton#navButton:hover { background:#eef1ef; }
        QPushButton#navButton[active="true"] { background:#e9edea; color:#202522; font-weight:600; }
        QLineEdit, QComboBox, QSpinBox, QDateEdit {
            min-height:34px; padding:0 10px; border:1px solid #d4dbd6;
            border-radius:6px; background:#ffffff; color:#202522;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDateEdit:focus {
            border:1px solid #477b62;
        }
        QTableWidget { background:#ffffff; border:1px solid #e6eae7; border-radius:8px;
                       gridline-color:#eef1ef; selection-background-color:#e9edea;
                       selection-color:#202522; }
        QHeaderView::section { background:#ffffff; border:0; border-bottom:1px solid #e6eae7;
                               color:#68716c; padding:10px 12px; font-size:12px; font-weight:500; }
        QTableWidget::item { padding:7px 10px; border-bottom:1px solid #f0f2f0; }
        QScrollArea { border:0; background:transparent; }
        QScrollBar:vertical { width:9px; background:transparent; margin:4px 1px; }
        QScrollBar::handle:vertical { background:#cbd2cd; border-radius:4px; min-height:28px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
        QProgressBar { border:0; background:#edf0ee; border-radius:4px; min-height:7px; max-height:7px; }
        QProgressBar::chunk { background:#477b62; border-radius:4px; }
    )");

    auto *root = new QWidget;
    auto *rootLayout = new QHBoxLayout(root);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto *sidebar = new QWidget;
    sidebar->setFixedWidth(226);
    sidebar->setStyleSheet("background:#f7f8f7;border-right:1px solid #e6eae7;");
    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(18, 22, 18, 18);
    sideLayout->setSpacing(8);

    auto *brand = new QLabel(QStringLiteral("saku"));
    brand->setStyleSheet("font-size:24px;font-weight:700;letter-spacing:-1px;color:#202522;");
    sideLayout->addWidget(brand);
    sideLayout->addWidget(makeLabel(QStringLiteral("Keuangan pribadi"),
                                    "color:#68716c;font-size:12px;margin-bottom:24px;"));
    sideLayout->addWidget(makeLabel(QStringLiteral("MENU"),
                                    "color:#68716c;font-size:11px;margin:0 12px 4px;"));

    const QStringList navNames{QStringLiteral("Ikhtisar"), QStringLiteral("Transaksi"),
                               QStringLiteral("Anggaran")};
    for (int i = 0; i < navNames.size(); ++i) {
        auto *button = new QPushButton(navNames.at(i));
        button->setObjectName("navButton");
        button->setProperty("active", i == 0);
        button->setCursor(Qt::PointingHandCursor);
        connect(button, &QPushButton::clicked, this, [this, i] { setActivePage(i); });
        sideLayout->addWidget(button);
        m_navButtons.append(button);
    }
    sideLayout->addStretch();
    auto *account = new QFrame;
    account->setStyleSheet("border-top:1px solid #e6eae7;");
    auto *accountLayout = new QVBoxLayout(account);
    accountLayout->setContentsMargins(4, 14, 4, 0);
    accountLayout->setSpacing(4);
    accountLayout->addWidget(makeLabel(QStringLiteral("Akun personal"),
                                       "font-weight:600;font-size:13px;"));
    accountLayout->addWidget(makeLabel(QStringLiteral("Ruang keuangan saya"),
                                       "color:#68716c;font-size:12px;"));
    sideLayout->addWidget(account);

    m_pages = new QStackedWidget;
    m_pages->setStyleSheet("background:#f7f8f7;");
    m_overviewPage = buildOverviewPage();
    m_transactionsPage = buildTransactionsPage();
    m_budgetsPage = buildBudgetsPage();
    m_pages->addWidget(m_overviewPage);
    m_pages->addWidget(m_transactionsPage);
    m_pages->addWidget(m_budgetsPage);

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(m_pages, 1);
    setCentralWidget(root);
}



QWidget *MainWindow::buildPageShell(const QString &title, const QString &description,
                                    QWidget **contentHost, QVBoxLayout **contentLayout)
{
    auto *scrollArea = new QScrollArea;
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);

    auto *canvas = new QWidget;
    canvas->setObjectName("canvas");
    auto *layout = new QVBoxLayout(canvas);
    layout->setContentsMargins(32, 28, 32, 32);
    layout->setSpacing(18);

    auto *titleLabel = makeLabel(title, "font-size:24px;font-weight:650;");
    layout->addWidget(titleLabel);
    layout->addWidget(makeLabel(description, "color:#68716c;font-size:13px;"));
    layout->addSpacing(2);
    *contentHost = canvas;
    *contentLayout = layout;
    scrollArea->setWidget(canvas);
    return scrollArea;
}

QWidget *MainWindow::buildOverviewPage()
{
    QWidget *host = nullptr;
    QVBoxLayout *layout = nullptr;
    QWidget *page = buildPageShell(QStringLiteral("Ikhtisar"),
                                   QStringLiteral("Ringkasan keuangan untuk %1.")
                                       .arg(monthTitle(QDate::currentDate())),
                                   &host, &layout);
    Q_UNUSED(host);

    auto *actionRow = new QHBoxLayout;
    actionRow->addStretch();
    auto *addButton = new QPushButton(QStringLiteral("+ Catat transaksi"));
    addButton->setObjectName("primaryButton");
    addButton->setCursor(Qt::PointingHandCursor);
    connect(addButton, &QPushButton::clicked, this, &MainWindow::addTransaction);
    actionRow->addWidget(addButton);
    layout->addLayout(actionRow);

    auto *kpiPanel = makePanel();
    auto *kpiLayout = new QHBoxLayout(kpiPanel);
    kpiLayout->setContentsMargins(0, 0, 0, 0);
    kpiLayout->setSpacing(0);
    kpiLayout->addWidget(makeKpi(QStringLiteral("Pengeluaran bulan ini"), &m_spentValue, true), 1);
    auto *separator1 = new QFrame;
    separator1->setFrameShape(QFrame::VLine);
    separator1->setStyleSheet("color:#e6eae7;");
    kpiLayout->addWidget(separator1);
    kpiLayout->addWidget(makeKpi(QStringLiteral("Pemasukan bulan ini"), &m_incomeValue), 1);
    auto *separator2 = new QFrame;
    separator2->setFrameShape(QFrame::VLine);
    separator2->setStyleSheet("color:#e6eae7;");
    kpiLayout->addWidget(separator2);
    kpiLayout->addWidget(makeKpi(QStringLiteral("Selisih bersih"), &m_balanceValue), 1);
    layout->addWidget(kpiPanel);

    auto *dataRow = new QHBoxLayout;
    dataRow->setSpacing(16);

    auto *chartPanel = makePanel();
    auto *chartLayout = new QVBoxLayout(chartPanel);
    chartLayout->setContentsMargins(20, 17, 20, 12);
    chartLayout->setSpacing(10);
    chartLayout->addWidget(makeLabel(QStringLiteral("Pengeluaran per minggu"),
                                     "font-size:15px;font-weight:600;"));
    chartLayout->addWidget(makeLabel(QStringLiteral("Rupiah · %1").arg(monthTitle(QDate::currentDate())),
                                     "color:#68716c;font-size:12px;"));
    m_expenseChart = new ExpenseChart;
    chartLayout->addWidget(m_expenseChart, 1);
    dataRow->addWidget(chartPanel, 7);

    auto *categoryPanel = makePanel();
    auto *categoryLayout = new QVBoxLayout(categoryPanel);
    categoryLayout->setContentsMargins(20, 17, 20, 18);
    categoryLayout->setSpacing(13);
    categoryLayout->addWidget(makeLabel(QStringLiteral("Anggaran bulanan"),
                                        "font-size:15px;font-weight:600;"));
    auto *remainingLine = new QHBoxLayout;
    remainingLine->addWidget(makeLabel(QStringLiteral("Sisa anggaran"),
                                       "color:#68716c;font-size:12px;"));
    remainingLine->addStretch();
    m_budgetRemainingValue = makeLabel(QStringLiteral("Rp 0"),
                                       "font-size:16px;font-weight:600;");
    remainingLine->addWidget(m_budgetRemainingValue);
    categoryLayout->addLayout(remainingLine);
    auto *totalLine = new QHBoxLayout;
    m_budgetSpentSummary = makeLabel(QStringLiteral("Terpakai Rp 0"),
                                     "color:#68716c;font-size:12px;");
    m_budgetIncomeSummary = makeLabel(QStringLiteral("dari Rp 3.000.000"),
                                      "color:#68716c;font-size:12px;");
    totalLine->addWidget(m_budgetSpentSummary);
    totalLine->addStretch();
    totalLine->addWidget(m_budgetIncomeSummary);
    categoryLayout->addLayout(totalLine);
    auto *overallProgress = new QProgressBar;
    overallProgress->setObjectName("overallBudgetProgress");
    overallProgress->setRange(0, 100);
    overallProgress->setTextVisible(false);
    categoryLayout->addWidget(overallProgress);
    m_budgetOverviewLayout = new QVBoxLayout;
    m_budgetOverviewLayout->setSpacing(12);
    categoryLayout->addLayout(m_budgetOverviewLayout);
    dataRow->addWidget(categoryPanel, 5);
    layout->addLayout(dataRow);

    auto *recentPanel = makePanel();
    auto *recentPanelLayout = new QVBoxLayout(recentPanel);
    recentPanelLayout->setContentsMargins(20, 17, 20, 16);
    recentPanelLayout->setSpacing(7);
    auto *recentTitle = new QHBoxLayout;
    recentTitle->addWidget(makeLabel(QStringLiteral("Transaksi terbaru"),
                                     "font-size:15px;font-weight:600;"));
    recentTitle->addStretch();
    auto *viewAll = new QPushButton(QStringLiteral("Lihat semua"));
    viewAll->setFlat(true);
    viewAll->setStyleSheet("border:0;color:#477b62;padding:0 4px;font-weight:600;");
    connect(viewAll, &QPushButton::clicked, this, [this] { setActivePage(1); });
    recentTitle->addWidget(viewAll);
    recentPanelLayout->addLayout(recentTitle);
    m_recentTransactionsLayout = new QVBoxLayout;
    m_recentTransactionsLayout->setSpacing(0);
    recentPanelLayout->addLayout(m_recentTransactionsLayout);
    layout->addWidget(recentPanel);
    layout->addStretch(1);
    return page;
}

QWidget *MainWindow::buildTransactionsPage()
{
    QWidget *host = nullptr;
    QVBoxLayout *layout = nullptr;
    QWidget *page = buildPageShell(QStringLiteral("Transaksi"),
                                   QStringLiteral("Semua pemasukan dan pengeluaran bulan %1.")
                                       .arg(monthTitle(QDate::currentDate())),
                                   &host, &layout);
    Q_UNUSED(host);

    auto *toolbar = new QHBoxLayout;
    m_transactionSearch = new QLineEdit;
    m_transactionSearch->setPlaceholderText(QStringLiteral("Cari transaksi"));
    m_transactionSearch->setMinimumWidth(240);
    m_transactionTypeFilter = new QComboBox;
    m_transactionTypeFilter->addItems({QStringLiteral("Semua transaksi"),
                                       QStringLiteral("Pengeluaran"),
                                       QStringLiteral("Pemasukan")});
    auto *newButton = new QPushButton(QStringLiteral("+ Catat transaksi"));
    newButton->setObjectName("primaryButton");
    connect(newButton, &QPushButton::clicked, this, &MainWindow::addTransaction);
    connect(m_transactionSearch, &QLineEdit::textChanged, this, &MainWindow::refreshTransactionTable);
    connect(m_transactionTypeFilter, &QComboBox::currentIndexChanged,
            this, &MainWindow::refreshTransactionTable);
    toolbar->addWidget(m_transactionSearch, 1);
    toolbar->addWidget(m_transactionTypeFilter);
    toolbar->addStretch();
    toolbar->addWidget(newButton);
    layout->addLayout(toolbar);

    m_transactionTable = new QTableWidget;
    m_transactionTable->setColumnCount(5);
    m_transactionTable->setHorizontalHeaderLabels({QStringLiteral("Tanggal"),
                                                    QStringLiteral("Transaksi"),
                                                    QStringLiteral("Kategori"),
                                                    QStringLiteral("Jenis"),
                                                    QStringLiteral("Jumlah")});
    m_transactionTable->verticalHeader()->setVisible(false);
    m_transactionTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_transactionTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_transactionTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_transactionTable->setShowGrid(false);
    m_transactionTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_transactionTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_transactionTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_transactionTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_transactionTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_transactionTable->setMinimumHeight(480);
    layout->addWidget(m_transactionTable);
    layout->addStretch(1);
    return page;
}

QWidget *MainWindow::buildBudgetsPage()
{
    QWidget *host = nullptr;
    QVBoxLayout *layout = nullptr;
    QWidget *page = buildPageShell(QStringLiteral("Anggaran"),
                                   QStringLiteral("Pantau batas pengeluaran bulanan berdasarkan kategori."),
                                   &host, &layout);
    Q_UNUSED(host);

    auto *summary = makePanel();
    auto *summaryLayout = new QVBoxLayout(summary);
    summaryLayout->setContentsMargins(20, 17, 20, 17);
    summaryLayout->setSpacing(8);
    summaryLayout->addWidget(makeLabel(QStringLiteral("Anggaran total bulan ini"),
                                       "color:#68716c;font-size:13px;"));
    auto *summaryNumbers = new QHBoxLayout;
    auto *summaryValue = makeLabel(money(monthlyBudget),
                                   "font-size:23px;font-weight:650;");
    summaryNumbers->addWidget(summaryValue);
    summaryNumbers->addSpacing(12);
    summaryNumbers->addWidget(makeLabel(QStringLiteral("ditetapkan untuk 5 kategori"),
                                        "color:#68716c;font-size:13px;"));
    summaryNumbers->addStretch();
    summaryLayout->addLayout(summaryNumbers);
    layout->addWidget(summary);

    auto *categoryPanel = makePanel();
    auto *categoryPanelLayout = new QVBoxLayout(categoryPanel);
    categoryPanelLayout->setContentsMargins(20, 18, 20, 20);
    categoryPanelLayout->setSpacing(0);
    categoryPanelLayout->addWidget(makeLabel(QStringLiteral("Rincian kategori"),
                                             "font-size:15px;font-weight:600;margin-bottom:10px;"));
    m_budgetPageLayout = new QVBoxLayout;
    m_budgetPageLayout->setSpacing(0);
    categoryPanelLayout->addLayout(m_budgetPageLayout);
    layout->addWidget(categoryPanel);
    layout->addStretch(1);
    return page;
}

QWidget *MainWindow::makeTransactionRow(const Transaction &transaction)
{
    auto *row = new QWidget;
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 10, 0, 10);
    layout->setSpacing(12);

    auto *details = new QVBoxLayout;
    details->setSpacing(3);
    details->addWidget(makeLabel(transaction.title, "font-weight:550;"));
    details->addWidget(makeLabel(QStringLiteral("%1 · %2")
                                     .arg(transaction.category,
                                          QLocale(QLocale::Indonesian, QLocale::Indonesia)
                                              .toString(transaction.date, "d MMM")),
                                 "color:#68716c;font-size:12px;"));
    layout->addLayout(details, 1);

    auto *amount = makeLabel(QStringLiteral("%1%2")
                                 .arg(transaction.income ? QStringLiteral("+") : QStringLiteral("−"),
                                      money(transaction.amount)),
                             QStringLiteral("font-weight:600;color:%1;")
                                 .arg(transaction.income ? "#477b62" : "#202522"));
    amount->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    layout->addWidget(amount);

    auto *separator = new QFrame;
    separator->setFrameShape(QFrame::HLine);
    separator->setStyleSheet("color:#eef1ef;");
    auto *container = new QWidget;
    auto *containerLayout = new QVBoxLayout(container);
    containerLayout->setContentsMargins(0, 0, 0, 0);
    containerLayout->setSpacing(0);
    containerLayout->addWidget(row);
    containerLayout->addWidget(separator);
    return container;
}

QWidget *MainWindow::makeCategoryRow(const QString &category, qint64 spent, qint64 budget)
{
    auto *row = new QWidget;
    auto *layout = new QVBoxLayout(row);
    layout->setContentsMargins(0, 6, 0, 6);
    layout->setSpacing(7);
    auto *topLine = new QHBoxLayout;
    topLine->addWidget(makeLabel(category, "font-size:13px;font-weight:500;"));
    topLine->addStretch();
    topLine->addWidget(makeLabel(money(spent), "font-size:12px;font-weight:600;"));
    topLine->addWidget(makeLabel(QStringLiteral(" / %1").arg(money(budget)),
                                 "font-size:12px;color:#68716c;"));
    layout->addLayout(topLine);
    auto *progress = new QProgressBar;
    progress->setRange(0, 100);
    progress->setValue(budget > 0 ? qMin(100, int(spent * 100 / budget)) : 0);
    progress->setTextVisible(false);
    layout->addWidget(progress);
    return row;
}

void MainWindow::refreshData()
{
    const qint64 spent = totalFor(false);
    const qint64 income = totalFor(true);
    const qint64 net = income - spent;
    if (m_spentValue)
        m_spentValue->setText(money(spent));
    if (m_incomeValue)
        m_incomeValue->setText(money(income));
    if (m_balanceValue)
        m_balanceValue->setText(money(net));

    if (m_budgetRemainingValue)
        m_budgetRemainingValue->setText(money(qMax<qint64>(0, monthlyBudget - spent)));
    if (m_budgetSpentSummary)
        m_budgetSpentSummary->setText(QStringLiteral("Terpakai %1").arg(money(spent)));
    if (m_budgetIncomeSummary)
        m_budgetIncomeSummary->setText(QStringLiteral("dari %1").arg(money(monthlyBudget)));

    if (auto *progress = findChild<QProgressBar *>(QStringLiteral("overallBudgetProgress"))) {
        progress->setValue(int(qMin<qint64>(100, spent * 100 / monthlyBudget)));
    }

    QVector<qint64> weekly(4, 0);
    const QDate today = QDate::currentDate();
    for (const Transaction &transaction : m_transactions) {
        if (transaction.income || transaction.date.month() != today.month()
            || transaction.date.year() != today.year())
            continue;
        const int week = qBound(0, (transaction.date.day() - 1) / 7, 3);
        weekly[week] += transaction.amount;
    }
    if (m_expenseChart)
        m_expenseChart->setValues(weekly);

    const QList<QPair<QString, qint64>> categories{
        {QStringLiteral("Belanja"), 1000000},
        {QStringLiteral("Makanan"), 600000},
        {QStringLiteral("Transportasi"), 400000},
        {QStringLiteral("Tagihan"), 700000},
        {QStringLiteral("Gaya hidup"), 300000}
    };
    if (m_budgetOverviewLayout) {
        clearLayout(m_budgetOverviewLayout);
        for (const auto &entry : categories)
            m_budgetOverviewLayout->addWidget(
                makeCategoryRow(entry.first, spentForCategory(entry.first), entry.second));
    }
    if (m_budgetPageLayout) {
        clearLayout(m_budgetPageLayout);
        for (const auto &entry : categories) {
            m_budgetPageLayout->addWidget(
                makeCategoryRow(entry.first, spentForCategory(entry.first), entry.second));
            auto *rule = new QFrame;
            rule->setFrameShape(QFrame::HLine);
            rule->setStyleSheet("color:#eef1ef;");
            m_budgetPageLayout->addWidget(rule);
        }
    }

    if (m_recentTransactionsLayout) {
        clearLayout(m_recentTransactionsLayout);
        const int count = qMin(5, m_transactions.size());
        for (int i = 0; i < count; ++i)
            m_recentTransactionsLayout->addWidget(makeTransactionRow(m_transactions.at(i)));
    }
    refreshTransactionTable();
}

void MainWindow::refreshTransactionTable()
{
    if (!m_transactionTable)
        return;
    const QString query = m_transactionSearch ? m_transactionSearch->text().trimmed()
                                               : QString();
    const int filter = m_transactionTypeFilter ? m_transactionTypeFilter->currentIndex() : 0;
    m_transactionTable->setRowCount(0);
    for (const Transaction &transaction : m_transactions) {
        if (!query.isEmpty()
            && !transaction.title.contains(query, Qt::CaseInsensitive)
            && !transaction.category.contains(query, Qt::CaseInsensitive))
            continue;
        if (filter == 1 && transaction.income)
            continue;
        if (filter == 2 && !transaction.income)
            continue;

        const int row = m_transactionTable->rowCount();
        m_transactionTable->insertRow(row);
        const QString date = QLocale(QLocale::Indonesian, QLocale::Indonesia)
                                 .toString(transaction.date, "d MMM yyyy");
        const QStringList values{date, transaction.title, transaction.category,
                                 transaction.income ? QStringLiteral("Pemasukan")
                                                    : QStringLiteral("Pengeluaran"),
                                 QStringLiteral("%1%2").arg(transaction.income ? "+" : "−",
                                                            money(transaction.amount))};
        for (int column = 0; column < values.size(); ++column) {
            auto *item = new QTableWidgetItem(values.at(column));
            if (column == 4) {
                item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
                item->setFont(QFont(QStringLiteral("Segoe UI"), 10, QFont::DemiBold));
                if (transaction.income)
                    item->setForeground(accent);
            }
            m_transactionTable->setItem(row, column, item);
        }
        m_transactionTable->setRowHeight(row, 54);
    }
}

void MainWindow::addTransaction()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Catat transaksi"));
    dialog.setModal(true);
    dialog.setMinimumWidth(390);
    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(24, 22, 24, 20);
    layout->setSpacing(14);

    auto *heading = makeLabel(QStringLiteral("Transaksi baru"),
                              "font-size:19px;font-weight:650;");
    layout->addWidget(heading);
    layout->addWidget(makeLabel(QStringLiteral("Tambahkan pemasukan atau pengeluaran ke catatanmu."),
                                "color:#68716c;font-size:13px;"));

    auto *form = new QFormLayout;
    form->setContentsMargins(0, 8, 0, 4);
    form->setVerticalSpacing(12);
    form->setLabelAlignment(Qt::AlignLeft);

    auto *title = new QLineEdit;
    title->setPlaceholderText(QStringLiteral("Contoh: Makan siang"));
    auto *amount = new QSpinBox;
    amount->setRange(1, 1000000000);
    amount->setSingleStep(10000);
    amount->setSuffix(QStringLiteral(" rupiah"));
    amount->setGroupSeparatorShown(true);
    auto *category = new QComboBox;
    category->addItems({QStringLiteral("Makanan"), QStringLiteral("Transportasi"),
                        QStringLiteral("Belanja"), QStringLiteral("Tagihan"),
                        QStringLiteral("Gaya hidup"), QStringLiteral("Gaji"),
                        QStringLiteral("Freelance"), QStringLiteral("Lainnya")});
    auto *type = new QComboBox;
    type->addItems({QStringLiteral("Pengeluaran"), QStringLiteral("Pemasukan")});
    auto *date = new QDateEdit(QDate::currentDate());
    date->setCalendarPopup(true);
    date->setDisplayFormat(QStringLiteral("d MMM yyyy"));
    date->setMinimumDate(QDate::currentDate().addDays(1 - QDate::currentDate().day()));
    date->setMaximumDate(QDate::currentDate());
    connect(type, &QComboBox::currentIndexChanged, &dialog, [category](int index) {
        category->clear();
        if (index == 1) {
            category->addItems({QStringLiteral("Gaji"), QStringLiteral("Freelance"),
                                QStringLiteral("Lainnya")});
        } else {
            category->addItems({QStringLiteral("Makanan"), QStringLiteral("Transportasi"),
                                QStringLiteral("Belanja"), QStringLiteral("Tagihan"),
                                QStringLiteral("Gaya hidup"), QStringLiteral("Lainnya")});
        }
    });

    form->addRow(QStringLiteral("Nama"), title);
    form->addRow(QStringLiteral("Jumlah"), amount);
    form->addRow(QStringLiteral("Kategori"), category);
    form->addRow(QStringLiteral("Jenis"), type);
    form->addRow(QStringLiteral("Tanggal"), date);
    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Cancel | QDialogButtonBox::Save);
    buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("Simpan transaksi"));
    buttons->button(QDialogButtonBox::Save)->setObjectName("primaryButton");
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&dialog, title] {
        if (title->text().trimmed().isEmpty()) {
            title->setFocus();
            title->setPlaceholderText(QStringLiteral("Nama transaksi wajib diisi"));
            return;
        }
        dialog.accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted)
        return;
    const bool isIncome = type->currentIndex() == 1;
    m_transactions.append({title->text().trimmed(), category->currentText(),
                           date->date(), amount->value(), isIncome});
    std::sort(m_transactions.begin(), m_transactions.end(),
              [](const Transaction &a, const Transaction &b) { return a.date > b.date; });
    refreshData();
}

void MainWindow::setActivePage(int index)
{
    m_pages->setCurrentIndex(index);
    for (int i = 0; i < m_navButtons.size(); ++i) {
        m_navButtons.at(i)->setProperty("active", i == index);
        m_navButtons.at(i)->style()->unpolish(m_navButtons.at(i));
        m_navButtons.at(i)->style()->polish(m_navButtons.at(i));
    }
}

qint64 MainWindow::totalFor(bool income) const
{
    qint64 total = 0;
    const QDate today = QDate::currentDate();
    for (const Transaction &transaction : m_transactions) {
        if (transaction.income == income && transaction.date.month() == today.month()
            && transaction.date.year() == today.year())
            total += transaction.amount;
    }
    return total;
}

qint64 MainWindow::spentForCategory(const QString &category) const
{
    qint64 total = 0;
    const QDate today = QDate::currentDate();
    for (const Transaction &transaction : m_transactions) {
        if (!transaction.income && transaction.category == category
            && transaction.date.month() == today.month()
            && transaction.date.year() == today.year())
            total += transaction.amount;
    }
    return total;
}
