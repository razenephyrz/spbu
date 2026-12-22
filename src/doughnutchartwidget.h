#ifndef DOUGHNUTCHARTWIDGET_H
#define DOUGHNUTCHARTWIDGET_H

#include <QWidget>
#include <QString>
#include <QVector>

// Dipindahkan dari jendelautama.h agar bisa dipakai sebagai promoted widget di file .ui
class DoughnutChartWidget : public QWidget {
public:
    struct Segment {
        QString label;
        qint64 value;
        QString color;
    };

    explicit DoughnutChartWidget(QWidget *parent = nullptr);
    void setData(const QVector<Segment> &segs, const QString &title, const QString &value);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QVector<Segment> m_segments;
    QString m_title = "Total Pengeluaran";
    QString m_value = "Rp 0";
};

#endif // DOUGHNUTCHARTWIDGET_H
