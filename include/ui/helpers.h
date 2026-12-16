#pragma once
#include <QDate>
#include <QString>
#include <string>

class QFrame;
class QLabel;
class QVBoxLayout;
class QWidget;

namespace UiHelpers {

QString money(double amount);
QString stdStringToQString(const std::string &value);
std::string qStringToStdString(const QString &value);
QString dateToString(const QDate &date);
QDate stringToDate(const std::string &value);
QLabel *makeLabel(const QString &text, const QString &style = QString());
QFrame *makePanel(QWidget *parent = nullptr);
void clearLayout(QVBoxLayout *layout);

}
