#include "chartstatsdialog.h"
#include <QPainter>
#include <QFontMetrics>
#include <QApplication>
#include <QDate>
#include <QSqlQuery>
#include <QDebug>
#include <cmath>

// ChartWidget Implementation
ChartWidget::ChartWidget(QWidget *parent)
    : QWidget(parent), chartType(PieChart)
{
    setMinimumSize(350, 300);
    initializeColors();
}

void ChartWidget::initializeColors()
{
    // Status-specific colors
    statusColors["En attente"] = "#f39c12"; // Orange
    statusColors["En cours"] = "#3498db";   // Blue
    statusColors["Livré"] = "#2ecc71";      // Green
    statusColors["Annulé"] = "#e74c3c";     // Red

    // Modern color palette for other charts
    modernColors << "#3498db" << "#e74c3c" << "#2ecc71" << "#f39c12"
                 << "#9b59b6" << "#1abc9c" << "#34495e" << "#95a5a6"
                 << "#e67e22" << "#8e44ad";
}

QString ChartWidget::getColorForStatus(const QString &status)
{
    if (statusColors.contains(status))
    {
        return statusColors[status];
    }
    return modernColors[qHash(status) % modernColors.size()];
}

void ChartWidget::setData(const QMap<QString, double> &data)
{
    chartData = data;
    update();
}

void ChartWidget::setChartType(ChartType type)
{
    chartType = type;
    update();
}

void ChartWidget::setTitle(const QString &title)
{
    chartTitle = title;
    update();
}

void ChartWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Draw title
    if (!chartTitle.isEmpty())
    {
        painter.setFont(QFont("Segoe UI", 14, QFont::Bold));
        painter.setPen(QColor("#2c3e50"));
        painter.drawText(rect().adjusted(10, 10, -10, -10), Qt::AlignTop | Qt::AlignHCenter, chartTitle);
    }

    if (chartData.isEmpty())
    {
        painter.setFont(QFont("Segoe UI", 11));
        painter.setPen(QColor("#7f8c8d"));
        painter.drawText(rect(), Qt::AlignCenter, "Aucune donnée disponible");
        return;
    }

    if (chartType == PieChart)
    {
        drawModernPieChart(painter);
    }
    else
    {
        drawBarChart(painter);
    }
}

void ChartWidget::drawModernPieChart(QPainter &painter)
{
    double total = 0;
    for (auto it = chartData.begin(); it != chartData.end(); ++it)
    {
        total += it.value();
    }

    if (total <= 0)
        return;

    // Calculate center and radius
    QPoint center = rect().center();
    center.setY(center.y() + 20); // Offset for title
    int radius = qMin(width(), height()) / 3;

    QRect pieRect(center.x() - radius, center.y() - radius, radius * 2, radius * 2);

    int startAngle = 0;
    int colorIndex = 0;

    // Draw modern pie slices with shadow effect
    painter.save();

    // Draw shadow
    painter.setBrush(QColor(0, 0, 0, 30));
    painter.setPen(Qt::NoPen);
    QRect shadowRect = pieRect.adjusted(3, 3, 3, 3);
    for (auto it = chartData.begin(); it != chartData.end(); ++it)
    {
        double percentage = it.value() / total;
        int spanAngle = (int)(percentage * 360 * 16);
        painter.drawPie(shadowRect, startAngle, spanAngle);
        startAngle += spanAngle;
    }

    painter.restore();

    // Draw actual pie slices
    startAngle = 0;
    for (auto it = chartData.begin(); it != chartData.end(); ++it)
    {
        double percentage = it.value() / total;
        int spanAngle = (int)(percentage * 360 * 16);

        // Get appropriate color
        QString colorHex;
        if (chartTitle.contains("Statut"))
        {
            colorHex = getColorForStatus(it.key());
        }
        else
        {
            colorHex = modernColors[colorIndex % modernColors.size()];
        }

        QColor sliceColor(colorHex);

        // Create gradient for modern look
        QRadialGradient gradient(center, radius);
        gradient.setColorAt(0.0, sliceColor.lighter(120));
        gradient.setColorAt(1.0, sliceColor);

        painter.setBrush(gradient);
        painter.setPen(QPen(Qt::white, 3));
        painter.drawPie(pieRect, startAngle, spanAngle);

        startAngle += spanAngle;
        colorIndex++;
    }

    // Draw modern legend
    int legendX = width() - 180;
    int legendY = 80;
    colorIndex = 0;

    painter.setFont(QFont("Segoe UI", 10));

    for (auto it = chartData.begin(); it != chartData.end(); ++it)
    {
        // Get appropriate color
        QString colorHex;
        if (chartTitle.contains("Statut"))
        {
            colorHex = getColorForStatus(it.key());
        }
        else
        {
            colorHex = modernColors[colorIndex % modernColors.size()];
        }

        // Draw legend item with rounded rectangle
        QRect legendRect(legendX, legendY, 18, 18);
        painter.setBrush(QColor(colorHex));
        painter.setPen(QPen(QColor(colorHex).darker(120), 1));
        painter.drawRoundedRect(legendRect, 3, 3);

        // Draw text
        painter.setPen(QColor("#2c3e50"));
        double percentage = (it.value() / total) * 100;
        QString text = QString("%1: %2 (%3%)")
                           .arg(it.key())
                           .arg(QString::number(it.value(), 'f', 0))
                           .arg(QString::number(percentage, 'f', 1));
        painter.drawText(legendX + 25, legendY + 14, text);

        legendY += 30;
        colorIndex++;
    }
}

void ChartWidget::drawBarChart(QPainter &painter)
{
    if (chartData.isEmpty())
        return;

    QRect chartRect = rect().adjusted(80, 80, -40, -60);

    // Find max value
    double maxValue = 0;
    for (auto it = chartData.begin(); it != chartData.end(); ++it)
    {
        maxValue = qMax(maxValue, it.value());
    }

    if (maxValue <= 0)
        return;

    // Draw grid lines
    painter.setPen(QPen(QColor("#ecf0f1"), 1));
    for (int i = 0; i <= 5; ++i)
    {
        int y = chartRect.bottom() - (int)((double)i / 5 * chartRect.height());
        painter.drawLine(chartRect.left(), y, chartRect.right(), y);
    }

    // Draw axes
    painter.setPen(QPen(QColor("#34495e"), 2));
    painter.drawLine(chartRect.bottomLeft(), chartRect.topLeft());     // Y axis
    painter.drawLine(chartRect.bottomLeft(), chartRect.bottomRight()); // X axis

    // Draw modern bars with gradient
    int barCount = chartData.size();
    int barWidth = chartRect.width() / (barCount + 1);
    int x = chartRect.left() + barWidth / 2;
    int colorIndex = 0;

    painter.setFont(QFont("Segoe UI", 9, QFont::Bold));

    for (auto it = chartData.begin(); it != chartData.end(); ++it)
    {
        double percentage = it.value() / maxValue;
        int barHeight = (int)(percentage * chartRect.height());

        QRect barRect(x - barWidth / 3, chartRect.bottom() - barHeight, barWidth * 2 / 3, barHeight);

        // Create gradient for bars
        QLinearGradient gradient(barRect.topLeft(), barRect.bottomLeft());
        QColor barColor(modernColors[colorIndex % modernColors.size()]);
        gradient.setColorAt(0.0, barColor.lighter(130));
        gradient.setColorAt(1.0, barColor);

        painter.setBrush(gradient);
        painter.setPen(QPen(barColor.darker(120), 1));
        painter.drawRoundedRect(barRect, 4, 4);

        // Draw value on top of bar
        painter.setPen(QColor("#2c3e50"));
        painter.drawText(barRect.adjusted(-20, -20, 20, -5), Qt::AlignCenter,
                         QString::number(it.value(), 'f', 0));

        // Draw label below bar
        QRect labelRect(x - barWidth / 2, chartRect.bottom() + 10, barWidth, 25);
        painter.drawText(labelRect, Qt::AlignCenter | Qt::TextWordWrap, it.key());

        x += barWidth;
        colorIndex++;
    }

    // Draw Y-axis labels
    painter.setFont(QFont("Segoe UI", 9));
    painter.setPen(QColor("#7f8c8d"));
    for (int i = 0; i <= 5; ++i)
    {
        double value = (maxValue / 5) * i;
        int y = chartRect.bottom() - (int)((double)i / 5 * chartRect.height());
        painter.drawText(QRect(10, y - 10, 60, 20), Qt::AlignRight | Qt::AlignVCenter,
                         QString::number(value, 'f', 0));
    }
}

// ChartStatsDialog Implementation
ChartStatsDialog::ChartStatsDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUI();
}

void ChartStatsDialog::setupUI()
{
    setWindowTitle("Statistiques des Commandes");
    setModal(true);
    resize(1000, 700);

    mainLayout = new QVBoxLayout(this);

    // Title
    QLabel *titleLabel = new QLabel("📊 Statistiques des Commandes");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 18px; font-weight: bold; margin: 10px; color: #2c3e50;");
    mainLayout->addWidget(titleLabel);

    // Charts layout
    QHBoxLayout *chartsLayout1 = new QHBoxLayout();

    // Status chart
    statusChart = new ChartWidget();
    statusChart->setChartType(ChartWidget::PieChart);
    statusChart->setTitle("Répartition par Statut");
    chartsLayout1->addWidget(statusChart);

    // Monthly chart
    monthlyChart = new ChartWidget();
    monthlyChart->setChartType(ChartWidget::BarChart);
    monthlyChart->setTitle("Commandes par Mois");
    chartsLayout1->addWidget(monthlyChart);

    mainLayout->addLayout(chartsLayout1);

    // Second row
    QHBoxLayout *chartsLayout2 = new QHBoxLayout();



    // Add spacer for centering
    chartsLayout2->addStretch();

    mainLayout->addLayout(chartsLayout2);

    // Close button
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    QPushButton *closeBtn = new QPushButton("Fermer");
    connect(closeBtn, &QPushButton::clicked, this, &ChartStatsDialog::onClose);
    buttonLayout->addWidget(closeBtn);
    mainLayout->addLayout(buttonLayout);

    // Styling
    setStyleSheet(R"(
        QDialog { background-color: #f8f9fa; }
        QPushButton {
            background-color: #3498db;
            color: white;
            border: none;
            padding: 10px 20px;
            border-radius: 5px;
            font-weight: bold;
        }
        QPushButton:hover { background-color: #2980b9; }
    )");
}

void ChartStatsDialog::refreshCharts()
{
    statusChart->setData(getStatusData());
    monthlyChart->setData(getMonthlyData());
}

QMap<QString, double> ChartStatsDialog::getStatusData()
{
    QMap<QString, double> data;
    QStringList statuses = commandManager.getStatusList();

    for (const QString &status : statuses)
    {
        int count = commandManager.getCommandCountByStatus(status);
        if (count > 0)
        {
            data[status] = count;
        }
    }

    return data;
}

QMap<QString, double> ChartStatsDialog::getMonthlyData()
{
    QMap<QString, double> data;

    QSqlQuery query;
    query.prepare(R"(
        SELECT TO_CHAR(DATE_COMMANDE, 'YYYY-MM') as month, COUNT(*) as count
        FROM COMMANDE 
        WHERE DATE_COMMANDE >= ADD_MONTHS(SYSDATE, -6)
        GROUP BY TO_CHAR(DATE_COMMANDE, 'YYYY-MM')
        ORDER BY month
    )");

    if (query.exec())
    {
        while (query.next())
        {
            QString month = query.value(0).toString();
            int count = query.value(1).toInt();
            data[month] = count;
        }
    }

    return data;
}


void ChartStatsDialog::onClose()
{
    accept();
}
