#include "doughnutchartwidget.h"

#include <QFont>
#include <QPainter>
#include <QPen>
#include <QtMath>

DoughnutChartWidget::DoughnutChartWidget(QWidget *parent) : QWidget(parent) {
    setMinimumSize(280, 280);
}

void DoughnutChartWidget::setData(
    const QVector<Segment> &segments, const QString &title, const QString &value) {
    m_segments = segments;
    m_title = title;
    m_value = value;
    update();
}

void DoughnutChartWidget::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    qint64 total = 0;
    for (const Segment &segment : m_segments) {
        total += segment.value;
    }

    const int widgetWidth = width();
    const int widgetHeight = height();
    const int chartSize = qMin(widgetWidth, widgetHeight) - 48;
    const QRectF chartRect(
        (widgetWidth - chartSize) / 2.0,
        (widgetHeight - chartSize) / 2.0,
        chartSize,
        chartSize);
    const int penWidth = 28;

    if (total <= 0) {
        QPen pen(QColor("#E5E9F0"), penWidth);
        pen.setCapStyle(Qt::FlatCap);
        painter.setPen(pen);
        painter.drawEllipse(chartRect);
    } else {
        int startAngle = 90 * 16;
        for (const Segment &segment : m_segments) {
            const int spanAngle =
                -qRound((double(segment.value) / double(total)) * 360.0 * 16.0);
            QPen pen(QColor(segment.color), penWidth);
            pen.setCapStyle(Qt::FlatCap);
            painter.setPen(pen);
            painter.drawArc(chartRect, startAngle, spanAngle);
            startAngle += spanAngle;
        }
    }

    painter.setPen(QColor("#64748B"));
    painter.setFont(QFont("Segoe UI", 9));
    painter.drawText(QRectF(0, widgetHeight / 2.0 - 22, widgetWidth, 20), Qt::AlignCenter, m_title);
    painter.setPen(QColor("#2D3748"));
    painter.setFont(QFont("Segoe UI", 13, QFont::Bold));
    painter.drawText(
        QRectF(0, widgetHeight / 2.0, widgetWidth, 26), Qt::AlignCenter, m_value);
}
