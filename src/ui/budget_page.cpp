#include "ui/mainwindow.h"
#include "ui/helpers.h"
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QWidget>
using namespace UiHelpers;
QWidget *MainWindow::buildBudgetPage()
{
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    auto *canvas = new QWidget;
    canvas->setObjectName("canvas");
    auto *layout = new QVBoxLayout(canvas);
    layout->setContentsMargins(32, 28, 32, 32);
    layout->setSpacing(16);

    auto *titleRow = new QHBoxLayout;
    titleRow->addWidget(makeLabel(QStringLiteral("Anggaran"),
                                  "font-size:24px;font-weight:650;"));
    titleRow->addStretch();
    auto *editButton = new QPushButton(QStringLiteral("Atur anggaran"));
    editButton->setObjectName("primaryButton");
    connect(editButton, &QPushButton::clicked, this, &MainWindow::openBudgetDialog);
    titleRow->addWidget(editButton);
    layout->addLayout(titleRow);

    auto *panel = makePanel();
    auto *panelLayout = new QFormLayout(panel);
    panelLayout->setContentsMargins(22, 20, 22, 20);
    panelLayout->setSpacing(16);
    panelLayout->setLabelAlignment(Qt::AlignLeft);

    auto *uangLabel = makeLabel(QStringLiteral("Rp 0"), "font-size:18px;font-weight:650;");
    uangLabel->setObjectName("uangBulananLabel");
    auto *tetapLabel = makeLabel(QStringLiteral("Rp 0"), "font-size:18px;font-weight:650;");
    tetapLabel->setObjectName("biayaTetapLabel");
    auto *bersihLabel = makeLabel(QStringLiteral("Rp 0"), "font-size:18px;font-weight:650;");
    bersihLabel->setObjectName("anggaranBersihLabel");
    auto *periodeLabel = makeLabel(QStringLiteral("-"), "font-size:15px;");
    periodeLabel->setObjectName("budgetPeriodLabel");
    panelLayout->addRow(QStringLiteral("Uang bulanan"), uangLabel);
    panelLayout->addRow(QStringLiteral("Biaya tetap"), tetapLabel);
    panelLayout->addRow(QStringLiteral("Anggaran bersih"), bersihLabel);
    panelLayout->addRow(QStringLiteral("Periode"), periodeLabel);
    layout->addWidget(panel);
    layout->addStretch();

    scroll->setWidget(canvas);
    return scroll;
}

void MainWindow::openBudgetDialog()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Atur Anggaran"));
    dialog.setModal(true);
    dialog.setMinimumWidth(430);
    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(24, 22, 24, 20);
    layout->setSpacing(14);
    layout->addWidget(makeLabel(QStringLiteral("Anggaran & Biaya Tetap"),
                                "font-size:19px;font-weight:650;"));

    auto *form = new QFormLayout;
    form->setContentsMargins(0, 8, 0, 4);
    form->setSpacing(12);
    auto *monthly = new QDoubleSpinBox;
    monthly->setRange(0.0, 1000000000.0);
    monthly->setDecimals(0);
    monthly->setSingleStep(100000.0);
    monthly->setGroupSeparatorShown(true);
    monthly->setSuffix(QStringLiteral(" rupiah"));
    monthly->setValue(m_anggaran.uangBulanan);
    auto *fixed = new QDoubleSpinBox;
    fixed->setRange(0.0, 1000000000.0);
    fixed->setDecimals(0);
    fixed->setSingleStep(50000.0);
    fixed->setGroupSeparatorShown(true);
    fixed->setSuffix(QStringLiteral(" rupiah"));
    fixed->setValue(m_anggaran.biayaTetap);
    auto *start = new QDateEdit(stringToDate(m_anggaran.tanggalMulai));
    start->setCalendarPopup(true);
    start->setDisplayFormat(QStringLiteral("d MMM yyyy"));
    auto *end = new QDateEdit(stringToDate(m_anggaran.tanggalAkhir));
    end->setCalendarPopup(true);
    end->setDisplayFormat(QStringLiteral("d MMM yyyy"));
    form->addRow(QStringLiteral("Uang bulanan"), monthly);
    form->addRow(QStringLiteral("Biaya tetap"), fixed);
    form->addRow(QStringLiteral("Tanggal mulai"), start);
    form->addRow(QStringLiteral("Tanggal akhir"), end);
    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Cancel | QDialogButtonBox::Save);
    buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("Simpan anggaran"));
    buttons->button(QDialogButtonBox::Save)->setObjectName("primaryButton");
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&dialog, monthly, fixed, start, end] {
        if (monthly->value() < fixed->value()) {
            QMessageBox::warning(&dialog, QStringLiteral("Anggaran tidak valid"),
                                 QStringLiteral("Uang bulanan tidak boleh lebih kecil dari biaya tetap."));
            return;
        }
        if (end->date() < start->date()) {
            QMessageBox::warning(&dialog, QStringLiteral("Tanggal tidak valid"),
                                 QStringLiteral("Tanggal akhir tidak boleh sebelum tanggal mulai."));
            return;
        }
        dialog.accept();
    });
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted)
        return;
    m_anggaran.uangBulanan = monthly->value();
    m_anggaran.biayaTetap = fixed->value();
    m_anggaran.tanggalMulai = qStringToStdString(dateToString(start->date()));
    m_anggaran.tanggalAkhir = qStringToStdString(dateToString(end->date()));
    refreshAll();
    simpanData();
}
