#include "ui/helpers.h"
#include <QFrame>
#include <QLabel>
#include <QLocale>
#include <QLayoutItem>
#include <QVBoxLayout>
#include <QWidget>
namespace UiHelpers {
QString money(double amount)
{
    const QLocale locale(QLocale::Indonesian, QLocale::Indonesia);
    return QStringLiteral("Rp ") + locale.toString(amount, 'f', 0);
}

QString stdStringToQString(const std::string &value)
{
    return QString::fromUtf8(value.c_str());
}

std::string qStringToStdString(const QString &value)
{
    return value.toUtf8().toStdString();
}

QString dateToString(const QDate &date)
{
    return date.toString(Qt::ISODate);
}

QDate stringToDate(const std::string &value)
{
    return QDate::fromString(stdStringToQString(value), Qt::ISODate);
}

QLabel *makeLabel(const QString &text, const QString &style)
{
    auto *label = new QLabel(text);
    if (!style.isEmpty())
        label->setStyleSheet(style);
    return label;
}

QFrame *makePanel(QWidget *parent)
{
    auto *panel = new QFrame(parent);
    panel->setObjectName("panel");
    panel->setFrameShape(QFrame::NoFrame);
    return panel;
}

void clearLayout(QVBoxLayout *layout)
{
    while (QLayoutItem *item = layout->takeAt(0)) {
        if (QWidget *widget = item->widget())
            widget->deleteLater();
        delete item;
    }
}
}
