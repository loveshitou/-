#ifndef C6_CHART_STYLE_H
#define C6_CHART_STYLE_H

/* V3.1 可视化统一视觉规范：沿用 dark.qss 深色科技风色板，
   保证所有图表与左侧导航、KPI 卡片、表格处在同一套视觉语言内。 */

#include <QAbstractAxis>
#include <QBrush>
#include <QCategoryAxis>
#include <QChart>
#include <QChartView>
#include <QColor>
#include <QFont>
#include <QFrame>
#include <QGradient>
#include <QLinearGradient>
#include <QPainter>
#include <QString>
#include <QValueAxis>

namespace c6chart {

static const QColor BG      = QColor("#0B1220");
static const QColor CARD    = QColor("#111C2E");
static const QColor BORDER  = QColor("#1E3A5F");
static const QColor TEXT    = QColor("#E6F1FF");
static const QColor MUTED   = QColor("#8FA8C8");
static const QColor CYAN    = QColor("#00E5FF");   /* 水费 */
static const QColor PURPLE  = QColor("#7C4DFF");   /* 公共电费 */
static const QColor AMBER   = QColor("#FFC107");   /* 个人电器电费 */
static const QColor GREEN   = QColor("#00E676");   /* 合计 / 已缴 */
static const QColor PINK    = QColor("#FF4081");   /* 差额 / 欠费 */

inline void styleChart(QChart *chart, const QString &title, bool showLegend = true)
{
    if (chart == nullptr) return;
    chart->setTitle(title);
    chart->setTitleFont(QFont(QStringLiteral("Microsoft YaHei"), 14, QFont::Bold));
    chart->setTitleBrush(QBrush(TEXT));
    QLinearGradient grad(0, 0, 0, 1);
    grad.setCoordinateMode(QGradient::ObjectBoundingMode);
    grad.setColorAt(0.0, QColor("#132238"));
    grad.setColorAt(1.0, QColor("#0E192B"));
    chart->setBackgroundBrush(QBrush(grad));
    chart->setBackgroundRoundness(8);
    chart->setPlotAreaBackgroundVisible(false);
    chart->setDropShadowEnabled(false);
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->legend()->setVisible(showLegend);
    chart->legend()->setAlignment(Qt::AlignBottom);
    chart->legend()->setFont(QFont(QStringLiteral("Microsoft YaHei"), 10));
    chart->legend()->setLabelColor(TEXT);
    chart->legend()->setBackgroundVisible(false);
}

inline void styleAxes(QAbstractAxis *axisX, QAbstractAxis *axisY,
                      const QString &yTitle = QStringLiteral("金额（元）"))
{
    if (axisX != nullptr) {
        axisX->setLabelsColor(MUTED);
        axisX->setLabelsFont(QFont(QStringLiteral("Microsoft YaHei"), 9));
        axisX->setLinePenColor(BORDER);
        axisX->setGridLineVisible(false);
        axisX->setMinorGridLineVisible(false);
    }
    if (axisY != nullptr) {
        axisY->setLabelsColor(MUTED);
        axisY->setLabelsFont(QFont(QStringLiteral("Microsoft YaHei"), 9));
        axisY->setLinePenColor(BORDER);
        axisY->setGridLineColor(QColor(30, 58, 95, 150));
        axisY->setMinorGridLineVisible(false);
        if (!yTitle.isEmpty()) {
            axisY->setTitleText(yTitle);
            axisY->setTitleBrush(QBrush(MUTED));
            axisY->setTitleFont(QFont(QStringLiteral("Microsoft YaHei"), 10));
        }
    }
}

inline void styleView(QChartView *view)
{
    if (view == nullptr) return;
    view->setRenderHint(QPainter::Antialiasing);
    view->setBackgroundBrush(QBrush(CARD));
    view->setFrameShape(QFrame::NoFrame);
}

} // namespace c6chart

#endif
