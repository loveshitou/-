#include "pages.h"
#include <QIcon>
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QCategoryAxis>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QValueAxis>
#include <algorithm>

static QFrame *chartKpi(const QString &label, QLabel **out, const QString &icon,
                        const QString &accent = QString())
{
    QFrame *f = new QFrame;
    f->setObjectName(accent.isEmpty() ? "kpiCard" : "kpiCard" + accent);
    QVBoxLayout *l = new QVBoxLayout(f);
    l->setContentsMargins(12, 8, 12, 8);
    l->setSpacing(2);
    QHBoxLayout *top = new QHBoxLayout;
    QLabel *ic = new QLabel(f);
    ic->setPixmap(QIcon(icon).pixmap(18, 18));
    QLabel *v = new QLabel("¥0.00", f);
    v->setObjectName(accent.isEmpty() ? "kpiValue" : "kpiValue" + accent);
    top->addWidget(ic); top->addSpacing(6); top->addWidget(v); top->addStretch();
    QLabel *cap = new QLabel(label, f);
    cap->setObjectName("kpiLabel");
    l->addLayout(top);
    l->addWidget(cap);
    *out = v;
    return f;
}

PageCharts::~PageCharts() {}

PageCharts::PageCharts(QWidget *parent) : C6Page(parent)
{
    QVBoxLayout *lay = new QVBoxLayout(this);
    lay->setContentsMargins(6, 6, 6, 6);
    lay->setSpacing(8);

    QLabel *title = new QLabel(QStringLiteral("可视化数据分析（同屏多图）"), this);
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    QHBoxLayout *top = new QHBoxLayout;
    m_roomSel = new QComboBox(this);
    m_month = new QLineEdit(this);
    m_month->setText("2026-12");
    QPushButton *btn = new QPushButton(QStringLiteral("刷新图表"), this);
        btn->setIcon(QIcon(":/icons/act_search_white.svg"));
        btn->setIconSize(QSize(16, 16));
    btn->setObjectName("primaryBtn");
    top->addWidget(new QLabel("宿舍")); top->addWidget(m_roomSel);
    top->addWidget(new QLabel("月份")); top->addWidget(m_month);
    top->addWidget(btn); top->addStretch();
    lay->addLayout(top);

    QHBoxLayout *kpi = new QHBoxLayout;
    kpi->setSpacing(10);
    kpi->addWidget(chartKpi("当月水费", &m_kpiWater, ":/icons/kpi_water_cyan.svg"), 1);
    kpi->addWidget(chartKpi("当月电费", &m_kpiElec, ":/icons/kpi_elec_purple.svg", "Purple"), 1);
    kpi->addWidget(chartKpi("总费用", &m_kpiTotal, ":/icons/kpi_total_amber.svg", "Amber"), 1);
    kpi->addWidget(chartKpi("已缴金额", &m_kpiPaid, ":/icons/kpi_paid_green.svg", "Green"), 1);
    lay->addLayout(kpi);

    m_bar = new QChartView(this);
    m_pie = new QChartView(this);
    m_line = new QChartView(this);
    m_roomBar = new QChartView(this);
    for (QChartView *v : {m_bar, m_pie, m_line, m_roomBar}) {
        v->setRenderHint(QPainter::Antialiasing);
        v->setMinimumHeight(185);
    }
    QGridLayout *grid = new QGridLayout;
    grid->setSpacing(10);
    grid->addWidget(m_bar, 0, 0);
    grid->addWidget(m_pie, 0, 1);
    grid->addWidget(m_line, 1, 0);
    grid->addWidget(m_roomBar, 1, 1);
    lay->addLayout(grid, 1);

    m_hint = new QLabel(this);
    m_hint->setObjectName("hint");
    lay->addWidget(m_hint);

    connect(btn, &QPushButton::clicked, this, &PageCharts::onRefresh);
}

void PageCharts::refresh()
{
    c6ui::fillRooms(m_roomSel, c6ui::activeRoom());
    onRefresh();
}

void PageCharts::onRefresh()
{
    if (!c6ui::validMonthInput(m_month, this)) return;
    QByteArray room = c6ui::currentRoom(m_roomSel).toUtf8();
    QByteArray month = m_month->text().trimmed().toUtf8();
    BillOut out[64];
    int n = queryBillsByMonth(room.data(), month.data(), out, 64);
    if (n < 0) { c6ui::warnErr(this, n); return; }

    /* 图 1：各成员费用柱状图 */
    QBarSet *set = new QBarSet(QStringLiteral("合计（元）"));
    set->setColor(QColor("#00E5FF"));
    QStringList names;
    long long sumWater = 0, sumElec = 0, sumPaid = 0;
    for (int i = 0; i < n; ++i) {
        *set << (out[i].totalCents / 100.0);
        names << QString::fromUtf8(out[i].name);
        sumWater += out[i].waterCents;
        sumElec += out[i].publicElecCents + out[i].privateElecCents;
        if (out[i].paid) sumPaid += out[i].totalCents;
    }
    m_kpiWater->setText("¥" + c6ui::money(sumWater));
    m_kpiElec->setText("¥" + c6ui::money(sumElec));
    m_kpiTotal->setText("¥" + c6ui::money(sumWater + sumElec));
    m_kpiPaid->setText("¥" + c6ui::money(sumPaid));

    QBarSeries *barSeries = new QBarSeries();
    if (n > 0) barSeries->append(set);
    else delete set;
    QChart *barChart = new QChart();
    barChart->setTitle(QStringLiteral("%1 · %2 各成员费用").arg(QString::fromUtf8(room.data()), QString::fromUtf8(month.data())));
    barChart->addSeries(barSeries);
    QCategoryAxis *ax = new QCategoryAxis();
    for (int i = 0; i < names.size(); ++i) ax->append(names[i], i + 1);
    barSeries->attachAxis(ax);
    QValueAxis *ay = new QValueAxis();
    ay->setTitleText(QStringLiteral("金额（元）")); ay->setMin(0);
    barSeries->attachAxis(ay);
    m_bar->setChart(barChart);

    /* 图 2：水电构成饼图 */
    QPieSeries *pieSeries = new QPieSeries();
    if (sumWater + sumElec > 0) {
        QPieSlice *ws = pieSeries->append(QStringLiteral("水费"), sumWater / 100.0);
        QPieSlice *es = pieSeries->append(QStringLiteral("电费"), sumElec / 100.0);
        ws->setColor(QColor("#00E5FF"));
        es->setColor(QColor("#7C4DFF"));
        ws->setLabelVisible(true);
        es->setLabelVisible(true);
    }
    QChart *pieChart = new QChart();
    pieChart->setTitle(QStringLiteral("%1 · %2 水电费构成").arg(QString::fromUtf8(room.data()), QString::fromUtf8(month.data())));
    pieChart->addSeries(pieSeries);
    m_pie->setChart(pieChart);

    /* 图 3：近 6 个月水费/电费走势折线图 */
    QStringList ms;
    for (Reading *r = g_readings; r; r = r->next) {
        if (QString::fromUtf8(r->roomNo) != QString::fromUtf8(room.data())) continue;
        QString m = QString::fromUtf8(r->month);
        if (!ms.contains(m)) ms << m;
    }
    std::sort(ms.begin(), ms.end());
    if (ms.size() > 6) ms = ms.mid(ms.size() - 6);
    QLineSeries *waterLine = new QLineSeries();
    waterLine->setName(QStringLiteral("水费（元）"));
    waterLine->setColor(QColor("#00E5FF"));
    QLineSeries *elecLine = new QLineSeries();
    elecLine->setName(QStringLiteral("电费（元）"));
    elecLine->setColor(QColor("#7C4DFF"));
    for (int i = 0; i < ms.size(); ++i) {
        double w = 0, e = 0;
        for (int j = 0; j < n; ++j) {
            if (QString::fromUtf8(out[j].month) == ms[i]) {
                w += out[j].waterCents / 100.0;
                e += (out[j].publicElecCents + out[j].privateElecCents) / 100.0;
            }
        }
        waterLine->append(i, w);
        elecLine->append(i, e);
    }
    QChart *lineChart = new QChart();
    lineChart->setTitle(QStringLiteral("%1 近 6 个月费用走势").arg(QString::fromUtf8(room.data())));
    if (!ms.isEmpty()) {
        lineChart->addSeries(waterLine);
        lineChart->addSeries(elecLine);
        QCategoryAxis *lx = new QCategoryAxis();
        for (int i = 0; i < ms.size(); ++i) lx->append(ms[i], i + 0.5);
        waterLine->attachAxis(lx);
        elecLine->attachAxis(lx);
        QValueAxis *ly = new QValueAxis();
        ly->setTitleText(QStringLiteral("金额（元）")); ly->setMin(0);
        waterLine->attachAxis(ly);
        elecLine->attachAxis(ly);
    }
    m_line->setChart(lineChart);

    /* 图 4：各宿舍总费用柱状图（跨宿舍对比，成员受业务层隔离） */
    QBarSet *roomSet = new QBarSet(QStringLiteral("宿舍总费用（元）"));
    roomSet->setColor(QColor("#7C4DFF"));
    QStringList roomNames;
    Room *rooms[C6_MAX_ROOM];
    int rcount = listRooms(rooms, C6_MAX_ROOM);
    for (int i = 0; i < rcount; ++i) {
        BillOut ro[64];
        int rn = queryBillsByMonth(rooms[i]->roomNo, month.data(), ro, 64);
        if (rn < 0) continue; /* 成员越权宿舍被业务层拦截，不计入 */
        long long sub = 0;
        for (int j = 0; j < rn; ++j) sub += ro[j].totalCents;
        *roomSet << (sub / 100.0);
        roomNames << QString::fromUtf8(rooms[i]->roomNo);
    }
    QBarSeries *roomSeries = new QBarSeries();
    if (roomNames.size() > 0) roomSeries->append(roomSet);
    else delete roomSet;
    QChart *roomChart = new QChart();
    roomChart->setTitle(QStringLiteral("%1 各宿舍总费用对比").arg(QString::fromUtf8(month.data())));
    roomChart->addSeries(roomSeries);
    QCategoryAxis *rx = new QCategoryAxis();
    for (int i = 0; i < roomNames.size(); ++i) rx->append(roomNames[i], i + 1);
    roomSeries->attachAxis(rx);
    QValueAxis *ry = new QValueAxis();
    ry->setTitleText(QStringLiteral("金额（元）")); ry->setMin(0);
    roomSeries->attachAxis(ry);
    roomChart->legend()->setVisible(false);
    m_roomBar->setChart(roomChart);

    m_hint->setText(n == 0 ? QStringLiteral("当前宿舍与月份暂无账单，图表为空态；请先生成账单。")
        : QStringLiteral("数据来自 BillOut/StatsOut：水费 ¥%1，电费 ¥%2，合计 ¥%3")
            .arg(c6ui::money(sumWater), c6ui::money(sumElec), c6ui::money(sumWater + sumElec)));
}

void PageCharts::resetRoom() { c6ui::fillRooms(m_roomSel, c6ui::activeRoom(), false); }
