#include "ui/mainwindow.h"
#include "ui/helpers.h"
#include "services/expense_service.h"
#include <QAbstractItemView>
#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>
using namespace UiHelpers;
QWidget *MainWindow::buildTransactionsPage()
{
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    auto *canvas = new QWidget;
    canvas->setObjectName("canvas");
    auto *layout = new QVBoxLayout(canvas);
    layout->setContentsMargins(32, 28, 32, 32);
    layout->setSpacing(16);

    auto *titleRow = new QHBoxLayout;
    titleRow->addWidget(makeLabel(QStringLiteral("Pengeluaran"),
                                  "font-size:24px;font-weight:650;"));
    titleRow->addStretch();
    auto *addButton = new QPushButton(QStringLiteral("+ Catat pengeluaran"));
    addButton->setObjectName("primaryButton");
    connect(addButton, &QPushButton::clicked, this, &MainWindow::addTransaction);
    titleRow->addWidget(addButton);
    layout->addLayout(titleRow);

    auto *toolbar = new QHBoxLayout;
    m_transactionSearch = new QLineEdit;
    m_transactionSearch->setPlaceholderText(QStringLiteral("Cari catatan atau kategori"));
    m_transactionSearch->setMinimumWidth(250);
    m_categoryFilter = new QComboBox;
    m_categoryFilter->addItem(QStringLiteral("Semua kategori"));
    m_categoryFilter->addItems({QStringLiteral("Makan"), QStringLiteral("Transport"),
                                QStringLiteral("Tugas"), QStringLiteral("Hiburan"),
                                QStringLiteral("Lainnya")});
    connect(m_transactionSearch, &QLineEdit::textChanged,
            this, &MainWindow::refreshTransactionTable);
    connect(m_categoryFilter, &QComboBox::currentTextChanged,
            this, &MainWindow::refreshTransactionTable);
    toolbar->addWidget(m_transactionSearch, 1);
    toolbar->addWidget(m_categoryFilter);
    layout->addLayout(toolbar);

    m_transactionTable = new QTableWidget;
    m_transactionTable->setColumnCount(5);
    m_transactionTable->setHorizontalHeaderLabels({
        QStringLiteral("Tanggal"), QStringLiteral("Kategori"), QStringLiteral("Catatan"),
        QStringLiteral("Nominal"), QStringLiteral("ID")
    });
    m_transactionTable->verticalHeader()->setVisible(false);
    m_transactionTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_transactionTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_transactionTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_transactionTable->setShowGrid(false);
    m_transactionTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_transactionTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_transactionTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_transactionTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_transactionTable->setColumnHidden(4, true);
    m_transactionTable->setMinimumHeight(480);
    layout->addWidget(m_transactionTable);

    auto *actions = new QHBoxLayout;
    actions->addStretch();
    auto *editButton = new QPushButton(QStringLiteral("Edit"));
    connect(editButton, &QPushButton::clicked, this, &MainWindow::editTransaction);
    actions->addWidget(editButton);
    auto *deleteButton = new QPushButton(QStringLiteral("Hapus"));
    deleteButton->setObjectName("dangerButton");
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::deleteTransaction);
    actions->addWidget(deleteButton);
    layout->addLayout(actions);
    layout->addStretch();

    scroll->setWidget(canvas);
    return scroll;
}

void MainWindow::refreshTransactionTable()
{
    if (!m_transactionTable)
        return;
    const QString query = m_transactionSearch ? m_transactionSearch->text().trimmed()
                                               : QString();
    const QString categoryFilter = m_categoryFilter
        ? m_categoryFilter->currentText()
        : QStringLiteral("Semua kategori");

    m_transactionTable->setRowCount(0);
    for (const Pengeluaran &pengeluaran : m_pengeluaran) {
        const QString category = stdStringToQString(pengeluaran.kategori);
        const QString note = stdStringToQString(pengeluaran.catatan);
        if (categoryFilter != QStringLiteral("Semua kategori") && category != categoryFilter)
            continue;
        if (!query.isEmpty()
            && !category.contains(query, Qt::CaseInsensitive)
            && !note.contains(query, Qt::CaseInsensitive))
            continue;

        const int row = m_transactionTable->rowCount();
        m_transactionTable->insertRow(row);
        const QDate date = stringToDate(pengeluaran.tanggal);
        const QStringList values{
            date.isValid() ? date.toString("d MMM yyyy") : QStringLiteral("-"),
            category,
            note,
            QStringLiteral("− %1").arg(money(pengeluaran.nominal)),
            QString::number(pengeluaran.id)
        };
        for (int column = 0; column < values.size(); ++column) {
            auto *item = new QTableWidgetItem(values.at(column));
            item->setTextAlignment(column == 3 ? (Qt::AlignRight | Qt::AlignVCenter)
                                               : (Qt::AlignLeft | Qt::AlignVCenter));
            if (column == 3)
                item->setFont(QFont(QStringLiteral("Segoe UI"), 10, QFont::DemiBold));
            m_transactionTable->setItem(row, column, item);
        }
        m_transactionTable->setRowHeight(row, 52);
    }
}

Pengeluaran readTransactionDialog(QWidget *parent, const QString &title,
                                  const Pengeluaran *existing)
{
    QDialog dialog(parent);
    dialog.setWindowTitle(title);
    dialog.setModal(true);
    dialog.setMinimumWidth(430);
    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(24, 22, 24, 20);
    layout->setSpacing(14);

    layout->addWidget(makeLabel(title, "font-size:19px;font-weight:650;"));
    layout->addWidget(makeLabel(QStringLiteral("Isi detail pengeluaran harian."),
                                "color:#68716c;font-size:13px;"));

    auto *form = new QFormLayout;
    form->setContentsMargins(0, 8, 0, 4);
    form->setSpacing(12);

    auto *date = new QDateEdit(QDate::currentDate());
    date->setCalendarPopup(true);
    date->setDisplayFormat(QStringLiteral("d MMM yyyy"));
    date->setMinimumDate(stringToDate(existing ? existing->tanggal
                                               : dateToString(QDate::currentDate()).toStdString()));
    date->setMaximumDate(QDate::currentDate().addDays(30));

    auto *category = new QComboBox;
    category->addItems({QStringLiteral("Makan"), QStringLiteral("Transport"),
                        QStringLiteral("Tugas"), QStringLiteral("Hiburan"),
                        QStringLiteral("Lainnya")});
    auto *amount = new QDoubleSpinBox;
    amount->setRange(1.0, 1000000000.0);
    amount->setDecimals(0);
    amount->setSingleStep(1000.0);
    amount->setGroupSeparatorShown(true);
    amount->setSuffix(QStringLiteral(" rupiah"));
    auto *note = new QLineEdit;
    note->setPlaceholderText(QStringLiteral("Contoh: Nasi Padang"));

    if (existing) {
        date->setDate(stringToDate(existing->tanggal));
        category->setCurrentText(stdStringToQString(existing->kategori));
        amount->setValue(existing->nominal);
        note->setText(stdStringToQString(existing->catatan));
    }

    form->addRow(QStringLiteral("Tanggal"), date);
    form->addRow(QStringLiteral("Kategori"), category);
    form->addRow(QStringLiteral("Nominal"), amount);
    form->addRow(QStringLiteral("Catatan"), note);
    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Cancel | QDialogButtonBox::Save);
    buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("Simpan"));
    buttons->button(QDialogButtonBox::Save)->setObjectName("primaryButton");
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&dialog, note] {
        if (note->text().trimmed().isEmpty()) {
            note->setFocus();
            note->setPlaceholderText(QStringLiteral("Catatan wajib diisi"));
            return;
        }
        dialog.accept();
    });
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted)
        return {};

    Pengeluaran result;
    if (existing)
        result.id = existing->id;
    result.tanggal = qStringToStdString(dateToString(date->date()));
    result.kategori = qStringToStdString(category->currentText());
    result.nominal = amount->value();
    result.catatan = qStringToStdString(note->text().trimmed());
    return result;
}

void MainWindow::addTransaction()
{
    Pengeluaran pengeluaran = readTransactionDialog(this,
                                                     QStringLiteral("Tambah Pengeluaran"), nullptr);
    if (pengeluaran.tanggal.empty())
        return;
    ExpenseService::tambahPengeluaran(m_pengeluaran, pengeluaran);
    refreshAll();
    simpanData();
}

void MainWindow::editTransaction()
{
    if (!m_transactionTable)
        return;
    const int row = m_transactionTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("Pilih transaksi"),
                                 QStringLiteral("Pilih satu baris transaksi untuk diedit."));
        return;
    }
    const int id = m_transactionTable->item(row, 4)->text().toInt();
    auto it = std::find_if(m_pengeluaran.begin(), m_pengeluaran.end(),
                           [id](const Pengeluaran &item) { return item.id == id; });
    if (it == m_pengeluaran.end())
        return;

    Pengeluaran updated = readTransactionDialog(this,
                                                QStringLiteral("Edit Pengeluaran"), &(*it));
    if (updated.tanggal.empty())
        return;
    *it = updated;
    refreshAll();
    simpanData();
}

void MainWindow::deleteTransaction()
{
    if (!m_transactionTable)
        return;
    const int row = m_transactionTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("Pilih transaksi"),
                                 QStringLiteral("Pilih satu baris transaksi untuk dihapus."));
        return;
    }
    const int id = m_transactionTable->item(row, 4)->text().toInt();
    const auto answer = QMessageBox::question(this, QStringLiteral("Hapus transaksi"),
                                              QStringLiteral("Hapus transaksi yang dipilih?"),
                                              QMessageBox::Yes | QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;
    if (ExpenseService::hapusPengeluaran(m_pengeluaran, id)) {
        refreshAll();
        simpanData();
    }
}
