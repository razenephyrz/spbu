#include "ui/mainwindow.h"
#include "ui/helpers.h"
#include <QDir>
#include <QMessageBox>
#include <fstream>
#include <vector>
using namespace UiHelpers;
namespace {
const char *const budgetFileName="anggaran.csv";
const char *const expenseFileName="pengeluaran.csv";
std::vector<std::string> splitCsv(const std::string &line)
{
    std::vector<std::string> fields;
    std::string field;
    bool inQuotes = false;
    for (size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (c == '"') {
            if (inQuotes && i + 1 < line.size() && line[i + 1] == '"') {
                field.push_back('"');
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (c == ',' && !inQuotes) {
            fields.push_back(field);
            field.clear();
        } else {
            field.push_back(c);
        }
    }
    fields.push_back(field);
    return fields;
}

std::string escapeCsv(const std::string &value)
{
    bool needsQuotes = value.find(',') != std::string::npos
        || value.find('"') != std::string::npos
        || value.find('\n') != std::string::npos;
    if (!needsQuotes)
        return value;

    std::string escaped("\"");
    for (char c : value) {
        if (c == '"')
            escaped.push_back('"');
        escaped.push_back(c);
    }
    escaped.push_back('"');
    return escaped;
}
}

bool MainWindow::simpanKeCSV(const std::string &namaFile,
                             const std::vector<Pengeluaran> &daftar) const
{
    std::ofstream file(namaFile, std::ios::out | std::ios::trunc);
    if (!file.is_open())
        return false;

    for (const Pengeluaran &pengeluaran : daftar) {
        file << pengeluaran.id << ','
             << pengeluaran.tanggal << ','
             << escapeCsv(pengeluaran.kategori) << ','
             << std::fixed << pengeluaran.nominal << ','
             << escapeCsv(pengeluaran.catatan) << '\n';
    }
    return true;
}

bool MainWindow::muatDariCSV(const std::string &namaFile,
                             std::vector<Pengeluaran> &daftar)
{
    std::ifstream file(namaFile);
    if (!file.is_open())
        return false;

    daftar.clear();
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty())
            continue;
        const std::vector<std::string> fields = splitCsv(line);
        if (fields.size() < 5)
            continue;

        try {
            Pengeluaran pengeluaran;
            pengeluaran.id = std::stoi(fields[0]);
            pengeluaran.tanggal = fields[1];
            pengeluaran.kategori = fields[2];
            pengeluaran.nominal = std::stod(fields[3]);
            pengeluaran.catatan = fields[4];
            const QDate date = stringToDate(pengeluaran.tanggal);
            if (!date.isValid() || pengeluaran.nominal < 0)
                continue;
            daftar.push_back(pengeluaran);
        } catch (...) {
            continue;
        }
    }
    return true;
}

bool MainWindow::simpanAnggaranCSV() const
{
    const std::string fileName =
        QDir(m_dataDirectory).filePath(QString::fromLatin1(budgetFileName)).toStdString();
    std::ofstream file(fileName, std::ios::out | std::ios::trunc);
    if (!file.is_open())
        return false;
    file << m_anggaran.uangBulanan << ','
         << m_anggaran.biayaTetap << ','
         << m_anggaran.tanggalMulai << ','
         << m_anggaran.tanggalAkhir << '\n';
    return true;
}

bool MainWindow::muatAnggaranCSV()
{
    const std::string fileName =
        QDir(m_dataDirectory).filePath(QString::fromLatin1(budgetFileName)).toStdString();
    std::ifstream file(fileName);
    if (!file.is_open())
        return false;

    std::string line;
    if (!std::getline(file, line))
        return false;
    const std::vector<std::string> fields = splitCsv(line);
    if (fields.size() < 4)
        return false;

    try {
        AnggaranBulanan loaded;
        loaded.uangBulanan = std::stod(fields[0]);
        loaded.biayaTetap = std::stod(fields[1]);
        loaded.tanggalMulai = fields[2];
        loaded.tanggalAkhir = fields[3];
        if (loaded.uangBulanan < 0 || loaded.biayaTetap < 0)
            return false;
        if (!stringToDate(loaded.tanggalMulai).isValid()
            || !stringToDate(loaded.tanggalAkhir).isValid()
            || stringToDate(loaded.tanggalAkhir) < stringToDate(loaded.tanggalMulai))
            return false;
        m_anggaran = loaded;
        return true;
    } catch (...) {
        return false;
    }
}

void MainWindow::muatData()
{
    const QDate today = QDate::currentDate();
    m_anggaran = {
        1500000.0,
        600000.0,
        dateToString(today).toStdString(),
        dateToString(today.addMonths(1).addDays(-today.day())).toStdString()
    };
    muatAnggaranCSV();

    const std::string fileName =
        QDir(m_dataDirectory).filePath(QString::fromLatin1(expenseFileName)).toStdString();
    muatDariCSV(fileName, m_pengeluaran);
}

void MainWindow::simpanData()
{
    const std::string fileName =
        QDir(m_dataDirectory).filePath(QString::fromLatin1(expenseFileName)).toStdString();
    const bool expenseSaved = simpanKeCSV(fileName, m_pengeluaran);
    const bool budgetSaved = simpanAnggaranCSV();
    if (!expenseSaved || !budgetSaved) {
        QMessageBox::warning(this, QStringLiteral("Gagal menyimpan"),
                             QStringLiteral("Data tidak dapat disimpan ke folder aplikasi."));
    }
}
