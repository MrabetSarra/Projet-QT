#ifndef CHARTSTATSDIALOG_H
#define CHARTSTATSDIALOG_H

#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QPaintEvent>
#include <QPainter>
#include <QWidget>
#include "command.h"

class ChartWidget : public QWidget
{
    Q_OBJECT

public:
    enum ChartType
    {
        PieChart,
        BarChart
    };

    explicit ChartWidget(QWidget *parent = nullptr);
    void setData(const QMap<QString, double> &data);
    void setChartType(ChartType type);
    void setTitle(const QString &title);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QMap<QString, double> chartData;
    ChartType chartType;
    QString chartTitle;
    QMap<QString, QString> statusColors;
    QStringList modernColors;

    void drawModernPieChart(QPainter &painter);
    void drawBarChart(QPainter &painter);
    void initializeColors();
    QString getColorForStatus(const QString &status);
};

class ChartStatsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ChartStatsDialog(QWidget *parent = nullptr);
    void refreshCharts();

private slots:
    void onClose();

private:
    QVBoxLayout *mainLayout;
    ChartWidget *statusChart;
    ChartWidget *monthlyChart;
    Command commandManager;

    void setupUI();
    QMap<QString, double> getStatusData();
    QMap<QString, double> getMonthlyData();
};

#endif // CHARTSTATSDIALOG_H
