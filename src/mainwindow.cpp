#include "mainwindow.h"

#include <algorithm>
#include <set>

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QLayout>
#include <QLabel>
#include <QList>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTimer>
#include <QVector>

#include "budget.h"
#include "models.h"
#include "storage.h"
#include "ui_dialogkonfirmasi.h"
#include "ui_dialogtetap.h"
#include "ui_dialogtransaksi.h"
#include "ui_itemtetap.h"
#include "ui_itemtransaksi.h"
#include "ui_toast.h"

namespace {

const QString IncomeColor = "#287653";
const QString ExpenseColor = "#B94E43";

struct Transaction {
    int id;
    QString note;
    QString category;
    QString date;
    qint64 amount;
    bool income;
    QString color;
};

QString formatRupiah(qint64 amount) {
    QString digits = QString::number(qAbs(amount));
    for (int position = digits.length() - 3; position > 0; position -= 3) {
        digits.insert(position, '.');
    }
    return (amount < 0 ? "- Rp " : "Rp ") + digits;
}

QString csvField(QString value) {
    value.replace('\r', ' ');
    value.replace('\n', ' ');
    value.replace('"', "\"\"");
    return '"' + value + '"';
}

bool parseCsvLine(const QString &line, QStringList &fields) {
    fields.clear();
    QString field;
    bool quoted = false;
    for (qsizetype index = 0; index < line.size(); ++index) {
        const QChar character = line[index];
        if (quoted && character == '"' && index + 1 < line.size()
            && line[index + 1] == '"') {
            field += '"';
            ++index;
        } else if (character == '"') {
            quoted = !quoted;
        } else if (character == ',' && !quoted) {
            fields.append(field);
            field.clear();
        } else {
            field += character;
        }
    }
    if (quoted) return false;
    fields.append(field);
    return true;
}

QString displayDate(const QString &isoDate) {
    const QDate date = QDate::fromString(isoDate, Qt::ISODate);
    return date.isValid()
        ? QLocale(QLocale::Indonesian, QLocale::Indonesia).toString(date, "dd MMM yyyy")
        : isoDate;
}

std::string hariIni() {
    return QDate::currentDate().toString(Qt::ISODate).toStdString();
}

QString categoryColor(const QString &category) {
    static const QStringList colors = {
        "#C49A3A", "#477C83", "#76608B", "#B66A3F", "#A65E69", "#287653"};
    static const QStringList names = {
        "Makan", "Kos & Listrik", "Nongkrong", "Transport", "Tugas", "Freelance"};
    const int index = names.indexOf(category);
    return index >= 0 ? colors[index] : "#68736C";
}

qint64 parseAmount(const QString &text) {
    QString digits;
    for (QChar character : text) {
        if (character.isDigit()) {
            digits += character;
        }
    }
    return digits.toLongLong();
}

QVector<Transaction> backendTransactions() {
    QVector<Transaction> transactions;
    for (const Pemasukan &entry : dataAplikasi().daftarPemasukan) {
        transactions.append({entry.id, QString::fromStdString(entry.catatan),
                             QString::fromStdString(entry.kategori),
                             QString::fromStdString(entry.tanggal),
                             qRound64(entry.nominal), true, IncomeColor});
    }
    for (const Pengeluaran &entry : dataAplikasi().daftarPengeluaran) {
        const QString category = QString::fromStdString(entry.kategori);
        transactions.append({entry.id, QString::fromStdString(entry.catatan), category,
                             QString::fromStdString(entry.tanggal),
                             qRound64(entry.nominal), false, categoryColor(category)});
    }
    std::sort(transactions.begin(), transactions.end(),
              [](const Transaction &left, const Transaction &right) {
                  return left.date == right.date ? left.id > right.id
                                                 : left.date > right.date;
              });
    return transactions;
}

QFrame *createTransactionRow(const Transaction &transaction, bool showActions) {
    auto *row = new QFrame;
    Ui::ItemTransaksi ui;
    ui.setupUi(row);
    row->setProperty("transactionId", transaction.id);
    row->setProperty("income", transaction.income);

    const QString amountColor = transaction.income ? IncomeColor : ExpenseColor;
    const QString badgeColor = transaction.income ? "#E5EFE7" : "#F5E8E5";

    ui.itNote->setText(transaction.note.isEmpty() ? "-" : transaction.note);
    ui.itBadge->setText(transaction.category);
    ui.itDate->setText(displayDate(transaction.date));
    ui.itNominal->setText(
        (transaction.income ? "+ " : "- ") + formatRupiah(transaction.amount));
    ui.itNominal->setStyleSheet(
        QString("font-size:14px;font-weight:700;color:%1;").arg(amountColor));
    ui.itBadge->setStyleSheet(
        QString("background:%1;color:%2;border-radius:6px;padding:2px 8px;"
                "font-size:11px;font-weight:500;")
            .arg(badgeColor, amountColor));
    ui.itDot->setStyleSheet(
        QString("background:%1;border:none;border-radius:6px;").arg(transaction.color));
    ui.btnItEdit->setVisible(showActions);
    ui.btnItHapus->setVisible(showActions);

    return row;
}

QFrame *createFixedItem(const QString &category, const QString &note, qint64 amount,
                        bool income, const QString &color) {
    auto *item = new QFrame;
    Ui::ItemTetap ui;
    ui.setupUi(item);

    ui.tiKategori->setText(category);
    ui.tiCatatan->setText(note);
    ui.tiNominal->setText((income ? "+ " : "- ") + formatRupiah(amount));
    ui.tiNominal->setStyleSheet(
        QString("font-size:13px;font-weight:700;color:%1;")
            .arg(income ? IncomeColor : ExpenseColor));
    ui.tiDot->setStyleSheet(
        QString("background:%1;border:none;border-radius:5px;").arg(color));

    return item;
}

bool confirmAction(QWidget *parent, const QString &title, const QString &message) {
    QDialog dialog(parent);
    Ui::DialogKonfirmasi ui;
    ui.setupUi(&dialog);

    ui.lblKonfirmasiJudul->setText(title);
    ui.lblKonfirmasiPesan->setText(message);
    QObject::connect(ui.btnKonfBatal, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(ui.btnKonfOk, &QPushButton::clicked, &dialog, &QDialog::accept);

    return dialog.exec() == QDialog::Accepted;
}

bool showTransactionDialog(QWidget *parent, bool initialIncome, const QString &title,
                           Transaction &result, const Transaction *existing = nullptr) {
    QDialog dialog(parent);
    Ui::DialogTransaksi ui;
    ui.setupUi(&dialog);

    dialog.setWindowTitle(title);
    ui.dtHTitle->setText(title);
    ui.inTanggal->setDate(QDate::currentDate());

    const auto setTransactionType = [&](bool income) {
        const QString color = income ? IncomeColor : ExpenseColor;
        ui.lblRpPrefix->setStyleSheet(
            QString("font-size:14px;font-weight:700;color:%1;border:none;background:transparent;")
                .arg(color));
        ui.btnSimpanTx->setStyleSheet(
            QString("QPushButton{background:%1;color:#FFFFFF;border:1px solid transparent;"
                    "border-radius:5px;padding:10px 20px;font-size:14px;font-weight:600;}")
                .arg(color));
        ui.cbKategori->clear();
        ui.cbKategori->addItems(
            income
                ? QStringList{"Kiriman Ortu", "Freelance", "Beasiswa", "Lainnya (Tulis Sendiri...)"}
                : QStringList{"Makan", "Kos & Listrik", "Transport", "Nongkrong", "Tugas",
                              "Lainnya (Tulis Sendiri...)"});
    };

    (initialIncome ? ui.btnTxPemasukan : ui.btnTxPengeluaran)->setChecked(true);
    setTransactionType(initialIncome);
    QObject::connect(ui.btnTxPengeluaran, &QPushButton::clicked, &dialog,
                     [&] { setTransactionType(false); });
    QObject::connect(ui.btnTxPemasukan, &QPushButton::clicked, &dialog,
                     [&] { setTransactionType(true); });
    QObject::connect(ui.cbKategori, &QComboBox::currentTextChanged, &dialog,
                     [&](const QString &text) {
                         ui.wrapKategoriBaru->setVisible(text.startsWith("Lainnya"));
                     });
    QObject::connect(ui.inNominal, &QLineEdit::textEdited, &dialog,
                     [&](const QString &text) {
                         const qint64 amount = parseAmount(text);
                         ui.inNominal->setText(amount == 0 ? "" : formatRupiah(amount).mid(3));
                     });

    if (existing) {
        (existing->income ? ui.btnTxPemasukan : ui.btnTxPengeluaran)->setChecked(true);
        setTransactionType(existing->income);
        if (ui.cbKategori->findText(existing->category) < 0) {
            ui.cbKategori->insertItem(0, existing->category);
        }
        ui.cbKategori->setCurrentText(existing->category);
        ui.inNominal->setText(formatRupiah(existing->amount).mid(3));
        ui.inCatatan->setText(existing->note);
        const QDate existingDate = QDate::fromString(existing->date, Qt::ISODate);
        if (existingDate.isValid()) {
            ui.inTanggal->setDate(existingDate);
        }
    }

    QObject::connect(ui.btnTutup, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(ui.dtBatal, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(ui.btnSimpanTx, &QPushButton::clicked, &dialog, [&] {
        if (parseAmount(ui.inNominal->text()) <= 0) {
            ui.inNominal->setFocus();
            ui.inNominalBox->setStyleSheet(
                "QFrame#inNominalBox{background:#EEEFEA;border:1px solid #B94E43;"
                "border-radius:5px;}");
            return;
        }
        if (ui.cbKategori->currentText().startsWith("Lainnya")
            && ui.inKategoriBaru->text().trimmed().isEmpty()) {
            ui.inKategoriBaru->setFocus();
            return;
        }
        dialog.accept();
    });

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    result.income = ui.btnTxPemasukan->isChecked();
    result.id = existing ? existing->id : 0;
    result.amount = parseAmount(ui.inNominal->text());
    result.note = ui.inCatatan->text().trimmed();
    result.category = ui.cbKategori->currentText().startsWith("Lainnya")
            && !ui.inKategoriBaru->text().trimmed().isEmpty()
        ? ui.inKategoriBaru->text().trimmed()
        : ui.cbKategori->currentText();
    result.date = ui.inTanggal->date().toString(Qt::ISODate);
    result.color = result.income ? IncomeColor : "#68736C";
    return true;
}

bool showFixedItemsDialog(QWidget *parent, qint64 currentExpense, qint64 currentIncome,
                          qint64 &newExpense, qint64 &newIncome) {
    QDialog dialog(parent);
    Ui::DialogTetap ui;
    ui.setupUi(&dialog);

    qint64 totalExpense = 0;
    qint64 totalIncome = 0;
    bool saveRequested = false;
    const auto addItem = [&](const QString &category, const QString &note, qint64 amount,
                             bool income, const QString &color) {
        ui.lblTetapEmpty->hide();
        ui.tetapList->insertWidget(
            ui.tetapList->count() - 1,
            createFixedItem(category, note, amount, income, color));
        (income ? totalIncome : totalExpense) += amount;
        ui.lblTotalKeluarTetap->setText(formatRupiah(totalExpense));
        ui.lblTotalMasukTetap->setText(formatRupiah(totalIncome));
    };

    if (currentExpense > 0) {
        addItem("Pengeluaran Tetap", "Total yang tersimpan di backend",
                currentExpense, false, "#477C83");
    }
    if (currentIncome > 0) {
        addItem("Pemasukan Tetap", "Anggaran bulanan tersimpan di backend",
                currentIncome, true, IncomeColor);
    }

    const auto setTab = [&](bool income) {
        ui.lblFormTetap->setText(
            income ? "Tambah Pemasukan Tetap Baru" : "Tambah Pengeluaran Tetap Baru");
        ui.cbTetapKategori->clear();
        ui.cbTetapKategori->addItems(
            income
                ? QStringList{"Kiriman Ortu", "Beasiswa", "Lainnya (Tulis Sendiri...)"}
                : QStringList{"Kos & Listrik", "Makan", "Lainnya (Tulis Sendiri...)"});
    };

    QObject::connect(ui.btnTetapKeluar, &QPushButton::clicked, &dialog,
                     [&] { setTab(false); });
    QObject::connect(ui.btnTetapMasuk, &QPushButton::clicked, &dialog,
                     [&] { setTab(true); });
    QObject::connect(ui.cbTetapKategori, &QComboBox::currentTextChanged, &dialog,
                     [&](const QString &text) {
                         ui.wrapTetapBaru->setVisible(text.startsWith("Lainnya"));
                     });
    QObject::connect(ui.btnTambahTetap, &QPushButton::clicked, &dialog, [&] {
        const qint64 amount = parseAmount(ui.inTetapNominal->text());
        if (amount <= 0) {
            return;
        }

        if (ui.cbTetapKategori->currentText().startsWith("Lainnya")
            && ui.inTetapKategoriBaru->text().trimmed().isEmpty()) {
            ui.inTetapKategoriBaru->setFocus();
            return;
        }
        const bool income = ui.btnTetapMasuk->isChecked();
        const QString note = ui.inTetapCatatan->text().isEmpty()
            ? "Tanpa catatan"
            : ui.inTetapCatatan->text();
        const QString category = ui.cbTetapKategori->currentText().startsWith("Lainnya")
                && !ui.inTetapKategoriBaru->text().trimmed().isEmpty()
            ? ui.inTetapKategoriBaru->text().trimmed()
            : ui.cbTetapKategori->currentText();
        addItem(category, note, amount, income, "#68736C");
        ui.inTetapNominal->clear();
        ui.inTetapCatatan->clear();
        ui.inTetapKategoriBaru->clear();
    });
    QObject::connect(ui.inTetapNominal, &QLineEdit::textEdited, &dialog,
                     [&](const QString &text) {
                         const qint64 amount = parseAmount(text);
                         ui.inTetapNominal->setText(
                             amount == 0 ? "" : formatRupiah(amount).mid(3));
                     });
    QObject::connect(ui.btnTutup, &QPushButton::clicked, &dialog, &QDialog::reject);
    QObject::connect(ui.btnTutupTetap, &QPushButton::clicked, &dialog, &QDialog::accept);
                     QObject::connect(ui.btnCatatSemua, &QPushButton::clicked, &dialog, [&] {
                         saveRequested = true;
                         dialog.accept();
                     });

                     if (dialog.exec() != QDialog::Accepted || !saveRequested) {
                         return false;
                     }
                     newExpense = totalExpense;
                     newIncome = totalIncome;
                     return true;
}

} // namespace

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    ui_.setupUi(this);
    resize(1160, 760);

    setupNavigation();
    setupTransactions();
    setupCsv();
    refreshAll();
}

void MainWindow::setupNavigation() {
    auto &home = ui_.halamanBeranda->ui;
    const QVector<QPushButton *> navigationButtons = {
        ui_.navBeranda, ui_.navMutasi, ui_.navCsv};

    const auto navigateTo = [this, navigationButtons](int pageIndex) {
        navigationButtons[pageIndex]->setChecked(true);
        ui_.stackedWidget->setCurrentIndex(pageIndex);
    };

    for (int index = 0; index < navigationButtons.size(); ++index) {
        QObject::connect(navigationButtons[index], &QPushButton::clicked, this,
                         [this, index] { ui_.stackedWidget->setCurrentIndex(index); });
    }

    QObject::connect(home.btnLihatMutasi, &QPushButton::clicked, this,
                     [navigateTo] { navigateTo(1); });
    const QDate periodStart = QDate::fromString(
        QString::fromStdString(dataAplikasi().anggaran.tanggalMulai), Qt::ISODate);
    ui_.lblPeriodeAktif->setText(
        periodStart.isValid()
            ? QLocale(QLocale::Indonesian, QLocale::Indonesia)
                  .toString(periodStart, "MMMM yyyy")
            : "Anggaran belum diatur");
}

void MainWindow::setupTransactions() {
    auto &home = ui_.halamanBeranda->ui;
    auto &mutations = ui_.halamanMutasi->ui;
    mutations.dtMutHari->setDate(QDate::currentDate());
    mutations.dtMutBulan->setDate(QDate::currentDate());

    const auto connectAddButton = [this](QPushButton *button, bool income) {
        QObject::connect(button, &QPushButton::clicked, this,
                         [this, income] { addTransaction(income); });
    };
    connectAddButton(home.btnPengeluaranMain, false);
    connectAddButton(home.btnPemasukanMain, true);
    connectAddButton(mutations.btnMutKeluar, false);
    connectAddButton(mutations.btnMutMasuk, true);
    QObject::connect(home.btnAturTetap, &QPushButton::clicked, this, [this] {
        qint64 expense = 0;
        qint64 income = 0;
        if (!showFixedItemsDialog(this, qRound64(dataAplikasi().pengeluaranTetap),
                                  qRound64(dataAplikasi().pemasukanTetap), expense, income)) {
            return;
        }

        QDate start = QDate::fromString(
            QString::fromStdString(dataAplikasi().anggaran.tanggalMulai), Qt::ISODate);
        QDate end = QDate::fromString(
            QString::fromStdString(dataAplikasi().anggaran.tanggalAkhir), Qt::ISODate);
        if (!start.isValid() || !end.isValid()) {
            const QDate today = QDate::currentDate();
            start = QDate(today.year(), today.month(), 1);
            end = start.addMonths(1).addDays(-1);
        }
        if (!setAnggaran(income, start.toString(Qt::ISODate).toStdString(),
                         end.toString(Qt::ISODate).toStdString())
            || !setBiayaTetap(expense)) {
            QMessageBox::warning(this, "Anggaran tidak valid",
                                 "Backend menolak perubahan anggaran tetap.");
            return;
        }
        simpanData();
        refreshAll();
    });

    const auto updateFilters = [this] {
        auto &mutations = ui_.halamanMutasi->ui;
        mutations.dtMutHari->setVisible(mutations.btnModeHari->isChecked());
        mutations.dtMutBulan->setVisible(mutations.btnModeBulan->isChecked());
        refreshTransactions();
    };
    QObject::connect(mutations.btnModeSemua, &QPushButton::clicked, this, updateFilters);
    QObject::connect(mutations.btnModeHari, &QPushButton::clicked, this, updateFilters);
    QObject::connect(mutations.btnModeBulan, &QPushButton::clicked, this, updateFilters);
    QObject::connect(mutations.dtMutHari, &QDateEdit::dateChanged, this,
                     [this] { refreshTransactions(); });
    QObject::connect(mutations.dtMutBulan, &QDateEdit::dateChanged, this,
                     [this] { refreshTransactions(); });
    QObject::connect(mutations.cbMutTipe, &QComboBox::currentTextChanged, this,
                     [this] { refreshTransactions(); });
    QObject::connect(mutations.cbMutKategori, &QComboBox::currentTextChanged, this,
                     [this] { refreshTransactions(); });
}

void MainWindow::attachTransactionActions(QFrame *transactionRow) {
    auto *deleteButton = transactionRow->findChild<QPushButton *>("btnItHapus");
    auto *editButton = transactionRow->findChild<QPushButton *>("btnItEdit");

    QObject::connect(deleteButton, &QPushButton::clicked, this, [this, transactionRow] {
        if (!confirmAction(
                this, "Hapus Transaksi",
                "Transaksi ini akan dihapus permanen. Lanjutkan?")) {
            return;
        }

        const bool income = transactionRow->property("income").toBool();
        const int id = transactionRow->property("transactionId").toInt();
        if (!hapusTransaksi(income, id)) {
            QMessageBox::warning(this, "Transaksi tidak ditemukan",
                                 "Transaksi tidak dapat dihapus dari data backend.");
            return;
        }
        simpanData();
        refreshAll();
    });

    QObject::connect(editButton, &QPushButton::clicked, this, [this, transactionRow] {
        const bool income = transactionRow->property("income").toBool();
        const int id = transactionRow->property("transactionId").toInt();
        Transaction previous{};
        previous.id = id;
        previous.income = income;
        bool found = false;
        if (income) {
            for (const Pemasukan &entry : dataAplikasi().daftarPemasukan) {
                if (entry.id == id) {
                    previous.note = QString::fromStdString(entry.catatan);
                    previous.category = QString::fromStdString(entry.kategori);
                    previous.date = QString::fromStdString(entry.tanggal);
                    previous.amount = qRound64(entry.nominal);
                    previous.color = IncomeColor;
                    found = true;
                    break;
                }
            }
        } else {
            for (const Pengeluaran &entry : dataAplikasi().daftarPengeluaran) {
                if (entry.id == id) {
                    previous.note = QString::fromStdString(entry.catatan);
                    previous.category = QString::fromStdString(entry.kategori);
                    previous.date = QString::fromStdString(entry.tanggal);
                    previous.amount = qRound64(entry.nominal);
                    previous.color = categoryColor(previous.category);
                    found = true;
                    break;
                }
            }
        }
        if (!found) {
            QMessageBox::warning(this, "Transaksi tidak ditemukan",
                                 "Transaksi tidak dapat dibuka dari data backend.");
            refreshAll();
            return;
        }
        Transaction updated;
        if (!showTransactionDialog(this, previous.income, "Edit Transaksi",
                                   updated, &previous)) {
            return;
        }

        const bool saved = editTransaksi(
            updated.income, updated.id, updated.date.toStdString(),
            updated.category.toStdString(), updated.amount, updated.note.toStdString());
        if (!saved) {
            QMessageBox::warning(this, "Transaksi tidak valid",
                                 "Backend menolak perubahan transaksi.");
            return;
        }
        simpanData();
        refreshAll();
    });
}

void MainWindow::refreshTransactions() {
    auto &mutations = ui_.halamanMutasi->ui;
    while (mutations.mutasiList->count() > 1) {
        QLayoutItem *item = mutations.mutasiList->takeAt(0);
        delete item->widget();
        delete item;
    }

    const QString selectedCategory = mutations.cbMutKategori->currentText();
    const QString selectedType = mutations.cbMutTipe->currentText();
    const QSignalBlocker categoryBlocker(mutations.cbMutKategori);
    mutations.cbMutKategori->clear();
    mutations.cbMutKategori->addItem("Semua Kategori");
    std::set<QString> categories;
    for (const Transaction &transaction : backendTransactions()) {
        categories.insert(transaction.category);
    }
    for (const QString &category : categories) {
        mutations.cbMutKategori->addItem(category);
    }
    const int categoryIndex = mutations.cbMutKategori->findText(selectedCategory);
    mutations.cbMutKategori->setCurrentIndex(categoryIndex >= 0 ? categoryIndex : 0);

    std::set<int> allowedExpenseIds;
    if (mutations.btnModeHari->isChecked()) {
        for (const Pengeluaran &entry :
             filterHarian(mutations.dtMutHari->date().toString(Qt::ISODate).toStdString())) {
            allowedExpenseIds.insert(entry.id);
        }
    } else if (mutations.btnModeBulan->isChecked()) {
        for (const Pengeluaran &entry :
             filterBulanan(mutations.dtMutBulan->date().toString("yyyy-MM").toStdString())) {
            allowedExpenseIds.insert(entry.id);
        }
    } else {
        for (const Pengeluaran &entry : dataAplikasi().daftarPengeluaran) {
            allowedExpenseIds.insert(entry.id);
        }
    }

    if (selectedCategory != "Semua Kategori") {
        std::set<int> categoryExpenseIds;
        for (const Pengeluaran &entry :
             filterKategori(selectedCategory.toStdString())) {
            categoryExpenseIds.insert(entry.id);
        }
        for (auto it = allowedExpenseIds.begin(); it != allowedExpenseIds.end();) {
            if (categoryExpenseIds.find(*it) == categoryExpenseIds.end()) {
                it = allowedExpenseIds.erase(it);
            } else {
                ++it;
            }
        }
    }

    QVector<Transaction> visible;
    const QString selectedDay = mutations.dtMutHari->date().toString(Qt::ISODate);
    const QString selectedMonth = mutations.dtMutBulan->date().toString("yyyy-MM");
    for (const Transaction &transaction : backendTransactions()) {
        if (selectedType == "Pengeluaran" && transaction.income) continue;
        if (selectedType == "Pemasukan" && !transaction.income) continue;
        if (selectedCategory != "Semua Kategori"
            && transaction.category != selectedCategory) continue;
        if (mutations.btnModeHari->isChecked() && transaction.date != selectedDay) continue;
        if (mutations.btnModeBulan->isChecked()
            && !transaction.date.startsWith(selectedMonth)) continue;
        if (!transaction.income
            && allowedExpenseIds.find(transaction.id) == allowedExpenseIds.end()) continue;
        visible.append(transaction);
    }

    mutations.lblMutEmpty->setVisible(visible.isEmpty());
    for (const Transaction &transaction : visible) {
        auto *row = createTransactionRow(transaction, true);
        attachTransactionActions(row);
        mutations.mutasiList->insertWidget(mutations.mutasiList->count() - 1, row);
    }
    refreshTransactionTotals();
}

void MainWindow::refreshTransactionTotals() {
    auto &mutations = ui_.halamanMutasi->ui;
    int transactionCount = 0;
    qint64 totalExpense = 0;
    qint64 totalIncome = 0;
    for (int index = 0; index < mutations.mutasiList->count(); ++index) {
        auto *row = qobject_cast<QFrame *>(mutations.mutasiList->itemAt(index)->widget());
        if (!row || row->objectName() != "ItemTransaksi") continue;
        auto *amountLabel = row->findChild<QLabel *>("itNominal");
        if (!amountLabel) continue;
        ++transactionCount;
        const qint64 amount = parseAmount(amountLabel->text());
        if (row->property("income").toBool()) totalIncome += amount;
        else totalExpense += amount;
    }
    mutations.lblMutCount->setText(
        QString("Menampilkan %1 transaksi").arg(transactionCount));
    mutations.lblMutKeluar->setText(formatRupiah(totalExpense));
    mutations.lblMutMasuk->setText(formatRupiah(totalIncome));
    mutations.lblMutEmpty->setVisible(transactionCount == 0);
}

void MainWindow::refreshHome() {
    auto &home = ui_.halamanBeranda->ui;
    while (home.recentList->count() > 1) {
        QLayoutItem *item = home.recentList->takeAt(0);
        delete item->widget();
        delete item;
    }

    const QDate today = QDate::currentDate();
    home.lblTanggalBeranda->setText(
        QLocale(QLocale::Indonesian, QLocale::Indonesia)
            .toString(today, "dddd, dd MMMM yyyy"));
    home.stSaldoVal->setText(formatRupiah(qRound64(dataAplikasi().sisaSaldo)));
    home.stSaldoHint->setText("Setelah biaya tetap dan pengeluaran tercatat");

    const QString currentMonth = today.toString("yyyy-MM");
    qint64 monthlyIncome = qRound64(dataAplikasi().pemasukanTetap);
    qint64 monthlyExpense = 0;
    int incomeCount = 0;
    int expenseCount = 0;
    for (const Pemasukan &entry : dataAplikasi().daftarPemasukan) {
        if (QString::fromStdString(entry.tanggal).startsWith(currentMonth)) {
            monthlyIncome += qRound64(entry.nominal);
            ++incomeCount;
        }
    }
    for (const Pengeluaran &entry : dataAplikasi().daftarPengeluaran) {
        if (QString::fromStdString(entry.tanggal).startsWith(currentMonth)) {
            monthlyExpense += qRound64(entry.nominal);
            ++expenseCount;
        }
    }
    home.stIncVal->setText(formatRupiah(monthlyIncome));
    home.stIncHint->setText(QString("%1 transaksi masuk").arg(incomeCount));
    home.stExpVal->setText(formatRupiah(monthlyExpense));
    home.stExpHint->setText(QString("%1 transaksi keluar").arg(expenseCount));
    home.lblBarTetapSummary->setText(
        QString("Pemasukan tetap %1 · Pengeluaran tetap %2")
            .arg(formatRupiah(qRound64(dataAplikasi().pemasukanTetap)),
                 formatRupiah(qRound64(dataAplikasi().pengeluaranTetap))));

    const JatahHarian allowance = hitungJatahHarian(hariIni());
    const bool hasBudget =
        tanggalValid(dataAplikasi().anggaran.tanggalMulai)
        && tanggalValid(dataAplikasi().anggaran.tanggalAkhir);
    const qint64 dailyLimit = qRound64(allowance.jatahHariIni);
    const qint64 spentToday = qRound64(allowance.terpakaiHariIni);
    const qint64 remainingToday = qMax<qint64>(0, dailyLimit - spentToday);
    home.dailyAllowanceRemainingValue->setText(
        hasBudget ? formatRupiah(remainingToday) : "—");
    home.dailyAllowanceSpentValue->setText(formatRupiah(spentToday));

    const QVector<Transaction> transactions = backendTransactions();
    const int recentCount = qMin(5, static_cast<int>(transactions.size()));
    for (int index = 0; index < recentCount; ++index) {
        home.recentList->insertWidget(
            index, createTransactionRow(transactions[index], false));
    }
    home.lblRecentEmpty->setVisible(recentCount == 0);
}

void MainWindow::refreshAll() {
    refreshHome();
    refreshTransactions();
    refreshCsvPreview();
    const QDate periodStart = QDate::fromString(
        QString::fromStdString(dataAplikasi().anggaran.tanggalMulai), Qt::ISODate);
    ui_.lblPeriodeAktif->setText(
        periodStart.isValid()
            ? QLocale(QLocale::Indonesian, QLocale::Indonesia)
                  .toString(periodStart, "MMMM yyyy")
            : "Anggaran belum diatur");
}

void MainWindow::addTransaction(bool income) {
    Transaction transaction;
    if (!showTransactionDialog(this, income, "Catat Transaksi", transaction)) {
        return;
    }

    const bool saved = transaction.income
        ? tambahPemasukan(transaction.date.toStdString(), transaction.category.toStdString(),
                          transaction.amount, transaction.note.toStdString())
        : tambahPengeluaran(transaction.date.toStdString(), transaction.category.toStdString(),
                            transaction.amount, transaction.note.toStdString());
    if (!saved) {
        QMessageBox::warning(this, "Transaksi tidak valid",
                             "Backend menolak transaksi. Periksa tanggal, kategori, dan nominal.");
        return;
    }
    simpanData();
    refreshAll();
}

void MainWindow::setupCsv() {
    auto &csvPage = ui_.halamanCsv->ui;

    const auto showToast = [this](const QString &message, const QString &color) {
        auto *frame = new QFrame(this);
        Ui::Toast ui;
        ui.setupUi(frame);
        ui.toPesan->setText(message);
        frame->setStyleSheet(
            QString("QFrame#Toast{background:#FFFFFF;border:1px solid #C9CEC7;"
                    "border-left:4px solid %1;border-radius:5px;}")
                .arg(color));
        frame->adjustSize();
        frame->move(width() - frame->width() - 24, 24);
        frame->show();
        frame->raise();
        QTimer::singleShot(3000, frame, &QObject::deleteLater);
    };

    QObject::connect(csvPage.btnExpTransaksi, &QPushButton::clicked, this,
                     [this, &csvPage, showToast] {
                         const QString path = QFileDialog::getSaveFileName(
                             this, "Ekspor Transaksi", "transaksi.csv", "CSV (*.csv)");
                         if (path.isEmpty()) return;
                         QFile file(path);
                         if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
                             QMessageBox::warning(this, "Ekspor gagal", file.errorString());
                             return;
                         }
                         file.write(csvPage.prevTransaksi->toPlainText().toUtf8());
                         showToast("Transaksi berhasil diekspor.", IncomeColor);
                     });
    QObject::connect(csvPage.btnImpTransaksi, &QPushButton::clicked, this,
                     [this] {
                         const QString path = QFileDialog::getOpenFileName(
                             this, "Impor Transaksi", QString(), "CSV (*.csv)");
                         if (path.isEmpty()) return;
                         QFile file(path);
                         if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
                             QMessageBox::warning(this, "Impor gagal", file.errorString());
                             return;
                         }

                         const QStringList lines =
                             QString::fromUtf8(file.readAll()).split('\n');
                         QStringList header;
                         if (lines.isEmpty() || !parseCsvLine(lines.first(), header)
                             || header.size() != 6) {
                             QMessageBox::warning(
                                 this, "Format CSV tidak valid",
                                 "Gunakan kolom id,tanggal,tipe,kategori,nominal,catatan.");
                             return;
                         }
                         header[0].remove(QChar(0xFEFF));
                         const QStringList expected = {
                             "id", "tanggal", "tipe", "kategori", "nominal", "catatan"};
                         for (int index = 0; index < expected.size(); ++index) {
                             if (header[index].trimmed().compare(
                                     expected[index], Qt::CaseInsensitive) != 0) {
                                 QMessageBox::warning(
                                     this, "Format CSV tidak valid",
                                     "Gunakan kolom id,tanggal,tipe,kategori,nominal,catatan.");
                                 return;
                             }
                         }

                         QVector<Transaction> imported;
                         for (int index = 1; index < lines.size(); ++index) {
                             if (lines[index].trimmed().isEmpty()) continue;
                             QStringList fields;
                             bool amountValid = false;
                             if (!parseCsvLine(lines[index].trimmed(), fields)
                                 || fields.size() != 6) {
                                 imported.clear();
                                 break;
                             }
                             const QString type = fields[2].trimmed().toLower();
                             const bool income = type == "pemasukan";
                             const qint64 amount = fields[4].trimmed().toLongLong(&amountValid);
                             const QString date = fields[1].trimmed();
                             if ((!income && type != "pengeluaran") || !amountValid
                                 || amount <= 0 || !tanggalValid(date.toStdString())
                                 || fields[3].trimmed().isEmpty()) {
                                 imported.clear();
                                 break;
                             }
                             imported.append({0, fields[5], fields[3].trimmed(), date,
                                              amount, income,
                                              income ? IncomeColor : categoryColor(fields[3])});
                         }
                         if (imported.isEmpty() && lines.size() > 1) {
                             const bool hasRows = std::any_of(
                                 lines.cbegin() + 1, lines.cend(),
                                 [](const QString &line) { return !line.trimmed().isEmpty(); });
                             if (hasRows) {
                                 QMessageBox::warning(
                                     this, "Impor gagal",
                                     "CSV berisi baris yang tidak valid atau tidak memiliki transaksi.");
                                 return;
                             }
                         }
                         if (!confirmAction(
                                 this, "Ganti Transaksi",
                                 "Transaksi saat ini akan diganti dengan isi file CSV. Lanjutkan?")) {
                             return;
                         }
                         dataAplikasi().daftarPemasukan.clear();
                         dataAplikasi().daftarPengeluaran.clear();
                         for (const Transaction &transaction : imported) {
                             if (transaction.income) {
                                 tambahPemasukan(transaction.date.toStdString(),
                                                 transaction.category.toStdString(),
                                                 transaction.amount,
                                                 transaction.note.toStdString());
                             } else {
                                 tambahPengeluaran(transaction.date.toStdString(),
                                                   transaction.category.toStdString(),
                                                   transaction.amount,
                                                   transaction.note.toStdString());
                             }
                         }
                         simpanData();
                         refreshAll();
                         QMessageBox::information(this, "Impor selesai",
                                                  QString("%1 transaksi berhasil dimuat.")
                                                      .arg(imported.size()));
                     });
    QObject::connect(csvPage.btnExpTetap, &QPushButton::clicked, this,
                     [this, &csvPage, showToast] {
                         const QString path = QFileDialog::getSaveFileName(
                             this, "Ekspor Anggaran Tetap", "anggaran_tetap.csv",
                             "CSV (*.csv)");
                         if (path.isEmpty()) return;
                         QFile file(path);
                         if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
                             QMessageBox::warning(this, "Ekspor gagal", file.errorString());
                             return;
                         }
                         file.write(csvPage.prevTetap->toPlainText().toUtf8());
                         showToast("Anggaran tetap berhasil diekspor.", IncomeColor);
                     });
    QObject::connect(csvPage.btnImpTetap, &QPushButton::clicked, this,
                     [this, showToast] {
                         const QString path = QFileDialog::getOpenFileName(
                             this, "Impor Anggaran Tetap", QString(), "CSV (*.csv)");
                         if (path.isEmpty()) return;
                         QFile file(path);
                         if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
                             QMessageBox::warning(this, "Impor gagal", file.errorString());
                             return;
                         }
                         const QStringList lines =
                             QString::fromUtf8(file.readAll()).split('\n');
                         QStringList header;
                         if (lines.isEmpty() || !parseCsvLine(lines.first(), header)
                             || header.size() != 2 || header[0].trimmed() != "jenis"
                             || header[1].trimmed() != "nominal") {
                             QMessageBox::warning(this, "Format CSV tidak valid",
                                                  "Gunakan kolom jenis,nominal.");
                             return;
                         }
                         qint64 income = -1;
                         qint64 expense = -1;
                         for (int index = 1; index < lines.size(); ++index) {
                             if (lines[index].trimmed().isEmpty()) continue;
                             QStringList fields;
                             bool amountValid = false;
                             if (!parseCsvLine(lines[index].trimmed(), fields)
                                 || fields.size() != 2) {
                                 income = expense = -1;
                                 break;
                             }
                             const qint64 amount = fields[1].trimmed().toLongLong(&amountValid);
                             if (!amountValid || amount < 0) {
                                 income = expense = -1;
                                 break;
                             }
                             if (fields[0].trimmed() == "pemasukan_tetap") income = amount;
                             else if (fields[0].trimmed() == "pengeluaran_tetap") expense = amount;
                             else {
                                 income = expense = -1;
                                 break;
                             }
                         }
                         if (income < 0 || expense < 0) {
                             QMessageBox::warning(this, "Impor gagal",
                                                  "CSV harus berisi pemasukan_tetap dan "
                                                  "pengeluaran_tetap dengan nominal valid.");
                             return;
                         }
                         QDate start = QDate::fromString(
                             QString::fromStdString(dataAplikasi().anggaran.tanggalMulai),
                             Qt::ISODate);
                         QDate end = QDate::fromString(
                             QString::fromStdString(dataAplikasi().anggaran.tanggalAkhir),
                             Qt::ISODate);
                         if (!start.isValid() || !end.isValid()) {
                             start = QDate(QDate::currentDate().year(),
                                           QDate::currentDate().month(), 1);
                             end = start.addMonths(1).addDays(-1);
                         }
                         if (!confirmAction(this, "Ganti Anggaran Tetap",
                                            "Anggaran tetap saat ini akan diganti. Lanjutkan?")) {
                             return;
                         }
                         setAnggaran(income, start.toString(Qt::ISODate).toStdString(),
                                     end.toString(Qt::ISODate).toStdString());
                         setBiayaTetap(expense);
                         simpanData();
                         refreshAll();
                         showToast("Anggaran tetap berhasil diimpor.", IncomeColor);
                     });
    const auto connectCopy = [this, &csvPage, &showToast](
                                 QPushButton *button, QPlainTextEdit *preview) {
        QObject::connect(button, &QPushButton::clicked, this,
                         [preview, showToast] {
                             QApplication::clipboard()->setText(preview->toPlainText());
                             showToast("Pratinjau disalin ke clipboard.", "#456B56");
                         });
    };
    connectCopy(csvPage.btnSalinTransaksi, csvPage.prevTransaksi);
    connectCopy(csvPage.btnSalinTetap, csvPage.prevTetap);

    QObject::connect(csvPage.btnDataContoh, &QPushButton::clicked, this,
                     [this, showToast] {
        if (!confirmAction(this, "Muat Data Contoh",
                           "Data anggaran dan transaksi saat ini akan diganti. Lanjutkan?")) {
            return;
        }
        const QDate today = QDate::currentDate();
        const QDate start(today.year(), today.month(), 1);
        const QDate end = start.addMonths(1).addDays(-1);
        dataAplikasi().daftarPemasukan.clear();
        dataAplikasi().daftarPengeluaran.clear();
        setAnggaran(4500000, start.toString(Qt::ISODate).toStdString(),
                    end.toString(Qt::ISODate).toStdString());
        setBiayaTetap(1250000);
        tambahPemasukan(today.addDays(-5).toString(Qt::ISODate).toStdString(),
                        "Kiriman Ortu", 3500000, "Uang bulanan");
        tambahPemasukan(today.addDays(-2).toString(Qt::ISODate).toStdString(),
                        "Freelance", 500000, "Proyek desain");
        tambahPengeluaran(today.addDays(-3).toString(Qt::ISODate).toStdString(),
                          "Kos & Listrik", 900000, "Sewa kamar");
        tambahPengeluaran(today.addDays(-1).toString(Qt::ISODate).toStdString(),
                          "Makan", 45000, "Makan siang");
        tambahPengeluaran(today.toString(Qt::ISODate).toStdString(),
                          "Transport", 25000, "Perjalanan kampus");
        simpanData();
        refreshAll();
        showToast("Data contoh berhasil dimuat.", IncomeColor);
    });
    QObject::connect(csvPage.btnResetData, &QPushButton::clicked, this, [this, showToast] {
        if (confirmAction(this, "Reset Semua Data", "Semua data akan dihapus. Lanjutkan?")) {
            dataAplikasi().anggaran = AnggaranBulanan();
            dataAplikasi().daftarPemasukan.clear();
            dataAplikasi().daftarPengeluaran.clear();
            reloadData();
            simpanData();
            refreshAll();
            showToast("Data anggaran dan transaksi berhasil direset.", ExpenseColor);
        }
    });
}

void MainWindow::refreshCsvPreview() {
    auto &csvPage = ui_.halamanCsv->ui;
    QStringList transactionLines = {
        "id,tanggal,tipe,kategori,nominal,catatan"};
    for (const Pemasukan &entry : dataAplikasi().daftarPemasukan) {
        transactionLines.append(
            QString("%1,%2,pemasukan,%3,%4,%5")
                .arg(entry.id)
                .arg(QString::fromStdString(entry.tanggal))
                .arg(csvField(QString::fromStdString(entry.kategori)))
                .arg(qRound64(entry.nominal))
                .arg(csvField(QString::fromStdString(entry.catatan))));
    }
    for (const Pengeluaran &entry : dataAplikasi().daftarPengeluaran) {
        transactionLines.append(
            QString("%1,%2,pengeluaran,%3,%4,%5")
                .arg(entry.id)
                .arg(QString::fromStdString(entry.tanggal))
                .arg(csvField(QString::fromStdString(entry.kategori)))
                .arg(qRound64(entry.nominal))
                .arg(csvField(QString::fromStdString(entry.catatan))));
    }
    csvPage.prevTransaksi->setPlainText(transactionLines.join('\n'));
    csvPage.prevTetap->setPlainText(
        QString("jenis,nominal\npemasukan_tetap,%1\npengeluaran_tetap,%2")
            .arg(qRound64(dataAplikasi().pemasukanTetap))
            .arg(qRound64(dataAplikasi().pengeluaranTetap)));
}
