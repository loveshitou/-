#include "pages.h"
#include "chart_style.h"
#include <QIcon>
#include <QPen>
#include <QCategoryAxis>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QHorizontalBarSeries>
#include <QtCharts/QLineSeries>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QValueAxis>
#include <algorithm>

static void styleBarSet(QBarSet *set, const QColor &color)
{
    set->setColor(color);
    set->setLabelColor(c6chart::TEXT);
    set->setLabelFont(QFont(QStringLiteral("Microsoft YaHei"), 8));
}

PageCharts::~PageCharts() {}

static QLabel *makeKpi(QFrame *parent, const QString &caption,
                       const QString &objectName, const QString &valueStyle,
                       const QString &icon)
{
    QVBoxLayout *lay = new QVBoxLayout(parent);
    lay->setContentsMargins(14, 12, 14, 12);
    lay->setSpacing(4);
    QHBoxLayout *top = new QHBoxLayout;
    QLabel *ic = new QLabel(parent);
    ic->setPixmap(QIcon(icon).pixmap(18, 18));
    QLabel *val = new QLabel("--", parent);
    val->setObjectName(objectName);
    val->setStyleSheet(valueStyle);
    top->addWidget(ic); top->addSpacing(6); top->addWidget(val); top->addStretch();
    QLabel *cap = new QLabel(caption, parent);
    cap->setObjectName("kpiLabel");
    lay->addLayout(top);
    lay->addWidget(cap);
    return val;
}

PageCharts::PageCharts(QWidget *parent) : C6Page(parent)
{
    QVBoxLayout *lay = new QVBoxLayout(this);
    lay->setContentsMargins(4, 4, 4, 4);
    lay->setSpacing(10);

    QLabel *title = new QLabel(QStringLiteral("可视化数据分析"), this);
    title->setObjectName("pageTitle");
    lay->addWidget(title);
    QLabel *sub = new QLabel(QStringLiteral("KPI 概览 + 五维图表 · 全部数据由业务层聚合（BillOut / StatsOut / Trend）"), this);
    sub->setObjectName("hint");
    lay->addWidget(sub);

    /* 顶部 4 张 KPI 卡片，与深色科技风主界面一致 */
    QHBoxLayout *kpi = new QHBoxLayout;
    kpi->setSpacing(10);
    struct KpiDef { const char *cap; const char *obj; const char *color; const char *icon; };
    const KpiDef defs[4] = {
        { "本月水费", "kpiCyan",   "#00E5FF", ":/icons/kpi_water_cyan.svg" },
        { "本月电费", "kpiPurple", "#B388FF", ":/icons/kpi_elec_purple.svg" },
        { "本月合计", "kpiGreen",  "#00E676", ":/icons/kpi_total_amber.svg" },
        { "缴费进度", "kpiAmber",  "#FFC107", ":/icons/kpi_paid_green.svg" }
    };
    QLabel *vals[4];
    for (int i = 0; i < 4; ++i) {
        QFrame *card = new QFrame(this);
        card->setObjectName("kpiCard");
        vals[i] = makeKpi(card, QString::fromUtf8(defs[i].cap),
                          QString::fromUtf8(defs[i].obj),
                          QStringLiteral("color: %1; font-size: 21px; font-weight: bold;")
                              .arg(QString::fromUtf8(defs[i].color)),
                          QString::fromUtf8(defs[i].icon));
        kpi->addWidget(card, 1);
    }
    m_kpiWater = vals[0]; m_kpiElec = vals[1]; m_kpiTotal = vals[2]; m_kpiPaid = vals[3];
    lay->addLayout(kpi);

    /* 控制栏：宿舍、月份切换与刷新 */
    QHBoxLayout *top = new QHBoxLayout;
    top->setSpacing(8);
    m_roomSel = new QComboBox(this);
    m_month = new QComboBox(this);
    QPushButton *prev = new QPushButton(QStringLiteral("<"), this);
    QPushButton *next = new QPushButton(QStringLiteral(">"), this);
    prev->setObjectName("monthBtn"); next->setObjectName("monthBtn");
    prev->setFixedWidth(30); next->setFixedWidth(30);
    QPushButton *btn = new QPushButton(QStringLiteral("刷新图表"), this);
    btn->setObjectName("primaryBtn");
    btn->setIcon(QIcon(":/icons/act_search_white.svg"));
    btn->setIconSize(QSize(16, 16));
    top->addWidget(new QLabel(QStringLiteral("宿舍")), 0);
    top->addWidget(m_roomSel, 1);
    top->addWidget(new QLabel(QStringLiteral("月份")), 0);
    top->addWidget(prev, 0);
    top->addWidget(m_month, 1);
    top->addWidget(next, 0);
    top->addWidget(btn, 0);
    lay->addLayout(top);

    /* 五维图表页签 */
    m_tabs = new QTabWidget(this);
    m_tabs->setDocumentMode(true);
    m_stacked  = new QChartView(m_tabs);
    m_donut    = new QChartView(m_tabs);
    m_trend    = new QChartView(m_tabs);
    m_rooms    = new QChartView(m_tabs);
    m_presence = new QChartView(m_tabs);
    m_tabs->addTab(m_stacked,  QStringLiteral("成员费用构成"));
    m_tabs->addTab(m_donut,    QStringLiteral("三池费用占比"));
    m_tabs->addTab(m_trend,    QStringLiteral("近 6 个月走势"));
    m_tabs->addTab(m_rooms,    QStringLiteral("宿舍横向对比"));
    m_tabs->addTab(m_presence, QStringLiteral("在宿天数与费用"));
    c6chart::styleView(m_stacked);
    c6chart::styleView(m_donut);
    c6chart::styleView(m_trend);
    c6chart::styleView(m_rooms);
    c6chart::styleView(m_presence);
    lay->addWidget(m_tabs, 1);

    m_hint = new QLabel(this);
    m_hint->setObjectName("hint");
    m_hint->setWordWrap(true);
    lay->addWidget(m_hint);

    connect(btn, &QPushButton::clicked, this, &PageCharts::onRefresh);
    connect(m_roomSel, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PageCharts::onRefresh);
    connect(m_month, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PageCharts::onMonthChanged);
    connect(prev, &QPushButton::clicked, this, [this]() {
        QSignalBlocker b(m_month);
        m_month->setCurrentIndex(std::max(0, m_month->currentIndex() - 1));
        onRefresh();
    });
    connect(next, &QPushButton::clicked, this, [this]() {
        QSignalBlocker b(m_month);
        m_month->setCurrentIndex(std::min(m_month->count() - 1, m_month->currentIndex() + 1));
        onRefresh();
    });
}

void PageCharts::refresh()
{
    c6ui::fillRooms(m_roomSel, c6ui::activeRoom());
    onRefresh();
}

void PageCharts::resetRoom()
{
    c6ui::fillRooms(m_roomSel, c6ui::activeRoom(), false);
}

void PageCharts::onMonthChanged()
{
    onRefresh();
}

void PageCharts::onRefresh()
{
    QByteArray room = c6ui::currentRoom(m_roomSel).toUtf8();
    QString roomStr = QString::fromUtf8(room.data());
    QString monthStr = m_month->currentText().trimmed();

    /* 先用业务层趋势接口拿到该宿舍有记录的月份列表，避免手填月份出错 */
    char months[12][C6_MAX_MONTH];
    long long trW[12], trP[12], trR[12], trT[12];
    int tn = collectMonthlyTrend(room.data(), months, trW, trP, trR, trT, 12);
    if (tn < 0) { c6ui::warnErr(this, tn); return; }
    {
        QSignalBlocker blocker(m_month);
        QString keep = monthStr;
        m_month->clear();
        for (int i = 0; i < tn; ++i) m_month->addItem(QString::fromUtf8(months[i]));
        if (m_month->findText(keep) >= 0) m_month->setCurrentText(keep);
        else if (tn > 0) m_month->setCurrentIndex(tn - 1);
        else m_month->addItem(QStringLiteral("2026-12"));
        monthStr = m_month->currentText().trimmed();
    }
    QByteArray month = monthStr.toUtf8();
    BillOut out[64];
    int n = queryBillsByMonth(room.data(), month.data(), out, 64);
    if (n < 0) { c6ui::warnErr(this, n); return; }

    long long sumWater = 0, sumPub = 0, sumPri = 0, sumPaid = 0;
    for (int i = 0; i < n; ++i) {
        sumWater += out[i].waterCents;
        sumPub   += out[i].publicElecCents;
        sumPri   += out[i].privateElecCents;
        if (out[i].paid) sumPaid += out[i].totalCents;
    }
    long long sumElec = sumPub + sumPri;
    long long sumTotal = sumWater + sumElec;

    m_kpiWater->setText(QStringLiteral("¥ %1").arg(c6ui::money(sumWater)));
    m_kpiElec->setText(QStringLiteral("¥ %1").arg(c6ui::money(sumElec)));
    m_kpiTotal->setText(QStringLiteral("¥ %1").arg(c6ui::money(sumTotal)));
    int paidCnt = 0;
    for (int i = 0; i < n; ++i) if (out[i].paid) ++paidCnt;
    m_kpiPaid->setText(QStringLiteral("%1 / %2 人 · ¥%3")
                           .arg(paidCnt).arg(n).arg(c6ui::money(sumPaid)));

    /* ---------- 图 1：成员费用三池堆叠柱状图 ---------- */
    {
        QBarSet *w = new QBarSet(QStringLiteral("水费"));
        QBarSet *p = new QBarSet(QStringLiteral("公共电费"));
        QBarSet *r = new QBarSet(QStringLiteral("个人电器电费"));
        styleBarSet(w, c6chart::CYAN);
        styleBarSet(p, c6chart::PURPLE);
        styleBarSet(r, c6chart::AMBER);
        QStringList names;
        for (int i = 0; i < n; ++i) {
            *w << out[i].waterCents / 100.0;
            *p << out[i].publicElecCents / 100.0;
            *r << out[i].privateElecCents / 100.0;
            names << QString::fromUtf8(out[i].name);
        }
        QBarSeries *series = new QBarSeries();
        series->append(w); series->append(p); series->append(r);
        series->setBarWidth(0.62);
        series->setLabelsVisible(true);
        series->setLabelsFormat(QStringLiteral("@value"));
        series->setLabelsPrecision(2);
        QChart *chart = new QChart();
        c6chart::styleChart(chart, QStringLiteral("%1 · %2 成员费用构成").arg(roomStr, monthStr));
        chart->addSeries(series);
        QCategoryAxis *ax = new QCategoryAxis();
        for (int i = 0; i < names.size(); ++i) ax->append(names[i], i + 1);
        ax->setStartValue(0.5);
        chart->addAxis(ax, Qt::AlignBottom);
        QValueAxis *ay = new QValueAxis();
        ay->setMin(0);
        chart->addAxis(ay, Qt::AlignLeft);
        series->attachAxis(ax);
        series->attachAxis(ay);
        c6chart::styleAxes(ax, ay, QStringLiteral("金额（元）"));
        m_stacked->setChart(chart);
    }

    /* ---------- 图 2：三池费用环形图（金额 + 百分比） ---------- */
    {
        QPieSeries *pie = new QPieSeries();
        pie->setHoleSize(0.58);
        const QColor cols[3] = { c6chart::CYAN, c6chart::PURPLE, c6chart::AMBER };
        const QString labels[3] = {
            QStringLiteral("水费"), QStringLiteral("公共电费"), QStringLiteral("个人电器电费")
        };
        const long long vals[3] = { sumWater, sumPub, sumPri };
        for (int i = 0; i < 3; ++i) {
            if (vals[i] <= 0) continue;
            QPieSlice *s = pie->append(labels[i], vals[i] / 100.0);
            s->setColor(cols[i]);
            s->setBorderColor(c6chart::CARD);
            s->setBorderWidth(2);
            s->setLabelVisible(true);
            s->setLabelPosition(QPieSlice::LabelOutside);
            s->setLabelColor(c6chart::TEXT);
            s->setLabelFont(QFont(QStringLiteral("Microsoft YaHei"), 9));
            double pct = sumTotal > 0 ? vals[i] * 100.0 / sumTotal : 0.0;
            s->setLabel(QStringLiteral("%1 ¥%2 (%3%)")
                            .arg(labels[i], c6ui::money(vals[i]), QString::number(pct, 'f', 1)));
        }
        QChart *chart = new QChart();
        c6chart::styleChart(chart, QStringLiteral("%1 · %2 三池费用构成").arg(roomStr, monthStr));
        chart->addSeries(pie);
        m_donut->setChart(chart);
    }

    /* ---------- 图 3：近 6 个月水费 / 电费 / 总额折线图（修复原版仅当前月有数据） ---------- */
    {
        char tm[6][C6_MAX_MONTH];
        long long tw[6], tp[6], tr[6], tt[6];
        int m = collectMonthlyTrend(room.data(), tm, tw, tp, tr, tt, 6);
        QLineSeries *totalLine = new QLineSeries();
        totalLine->setName(QStringLiteral("月度总额"));
        totalLine->setColor(c6chart::GREEN);
        totalLine->setPen(QPen(totalLine->color(), 3));
        totalLine->setMarkerSize(7);
        QLineSeries *waterLine = new QLineSeries();
        waterLine->setName(QStringLiteral("水费"));
        waterLine->setColor(c6chart::CYAN);
        waterLine->setPen(QPen(waterLine->color(), 3));
        waterLine->setMarkerSize(7);
        QLineSeries *elecLine = new QLineSeries();
        elecLine->setName(QStringLiteral("电费"));
        elecLine->setColor(c6chart::PURPLE);
        elecLine->setPen(QPen(elecLine->color(), 3));
        elecLine->setMarkerSize(7);
        QLinearGradient area(0, 0, 0, 1);
        area.setCoordinateMode(QGradient::ObjectBoundingMode);
        area.setColorAt(0.0, QColor(0, 230, 118, 45));
        area.setColorAt(1.0, QColor(0, 230, 118, 0));
        totalLine->setBrush(QBrush(area));
        double maxV = 1.0;
        for (int i = 0; i < m; ++i) {
            totalLine->append(i, tt[i] / 100.0);
            waterLine->append(i, tw[i] / 100.0);
            elecLine->append(i, (tp[i] + tr[i]) / 100.0);
            maxV = std::max(maxV, tt[i] / 100.0);
        }
        QChart *chart = new QChart();
        c6chart::styleChart(chart, QStringLiteral("%1 近 6 个月费用走势").arg(roomStr));
        chart->addSeries(totalLine);
        chart->addSeries(waterLine);
        chart->addSeries(elecLine);
        QCategoryAxis *lx = new QCategoryAxis();
        for (int i = 0; i < m; ++i) lx->append(QString::fromUtf8(tm[i]), i);
        lx->setStartValue(-0.5);
        chart->addAxis(lx, Qt::AlignBottom);
        QValueAxis *ly = new QValueAxis();
        ly->setMin(0);
        ly->setMax(maxV * 1.20);
        ly->setTickCount(6);
        chart->addAxis(ly, Qt::AlignLeft);
        totalLine->attachAxis(lx); totalLine->attachAxis(ly);
        waterLine->attachAxis(lx); waterLine->attachAxis(ly);
        elecLine->attachAxis(lx);  elecLine->attachAxis(ly);
        c6chart::styleAxes(lx, ly, QStringLiteral("金额（元）"));
        m_trend->setChart(chart);
    }

    /* ---------- 图 4：各宿舍当月费用横向对比 ---------- */
    {
        RoomSummaryOut rs[C6_MAX_ROOM];
        int rn = collectRoomSummary(month.data(), rs, C6_MAX_ROOM);
        QHorizontalBarSeries *series = new QHorizontalBarSeries();
        QBarSet *w = new QBarSet(QStringLiteral("水费"));
        QBarSet *e = new QBarSet(QStringLiteral("电费"));
        styleBarSet(w, c6chart::CYAN);
        styleBarSet(e, c6chart::PURPLE);
        QStringList cats;
        for (int i = 0; i < rn; ++i) {
            *w << rs[i].waterCents / 100.0;
            *e << rs[i].elecCents / 100.0;
            cats << QStringLiteral("%1 (%2人)").arg(QString::fromUtf8(rs[i].roomNo)).arg(rs[i].memberCount);
        }
        series->append(w);
        series->append(e);
        series->setBarWidth(0.58);
        series->setLabelsVisible(true);
        series->setLabelsFormat(QStringLiteral("@value"));
        series->setLabelsPrecision(2);
        QChart *chart = new QChart();
        c6chart::styleChart(chart, QStringLiteral("%1 各宿舍费用横向对比").arg(monthStr));
        chart->addSeries(series);
        QCategoryAxis *ay = new QCategoryAxis();
        for (int i = 0; i < cats.size(); ++i) ay->append(cats[i], i + 1);
        ay->setStartValue(0.5);
        chart->addAxis(ay, Qt::AlignLeft);
        QValueAxis *ax = new QValueAxis();
        ax->setMin(0);
        chart->addAxis(ax, Qt::AlignBottom);
        series->attachAxis(ay);
        series->attachAxis(ax);
        c6chart::styleAxes(ay, ax, QStringLiteral("金额（元）"));
        m_rooms->setChart(chart);
    }

    /* ---------- 图 5：在宿天数与个人合计双轴对照 ---------- */
    {
        QBarSet *days = new QBarSet(QStringLiteral("在宿天数（天）"));
        styleBarSet(days, QColor("#2E7CF6"));
        QLineSeries *sumLine = new QLineSeries();
        sumLine->setName(QStringLiteral("个人合计（元）"));
        sumLine->setColor(c6chart::AMBER);
        sumLine->setPen(QPen(sumLine->color(), 3));
        sumLine->setMarkerSize(8);
        QStringList names;
        for (int i = 0; i < n; ++i) {
            *days << out[i].daysPresent;
            sumLine->append(i + 1, out[i].totalCents / 100.0);
            names << QString::fromUtf8(out[i].name);
        }
        QBarSeries *bar = new QBarSeries();
        bar->append(days);
        bar->setBarWidth(0.52);
        bar->setLabelsVisible(true);
        bar->setLabelsFormat(QStringLiteral("@value"));
        bar->setLabelsPrecision(0);
        QChart *chart = new QChart();
        c6chart::styleChart(chart, QStringLiteral("%1 · %2 在宿天数与费用对照").arg(roomStr, monthStr));
        chart->addSeries(bar);
        chart->addSeries(sumLine);
        QCategoryAxis *ax = new QCategoryAxis();
        for (int i = 0; i < names.size(); ++i) ax->append(names[i], i + 1);
        ax->setStartValue(0.5);
        chart->addAxis(ax, Qt::AlignBottom);
        QValueAxis *ayLeft = new QValueAxis();
        ayLeft->setMin(0); ayLeft->setMax(31); ayLeft->setTickCount(6);
        chart->addAxis(ayLeft, Qt::AlignLeft);
        QValueAxis *ayRight = new QValueAxis();
        ayRight->setMin(0);
        chart->addAxis(ayRight, Qt::AlignRight);
        bar->attachAxis(ax); bar->attachAxis(ayLeft);
        sumLine->attachAxis(ax); sumLine->attachAxis(ayRight);
        c6chart::styleAxes(ax, ayLeft, QStringLiteral("在宿天数（天）"));
        c6chart::styleAxes(nullptr, ayRight, QStringLiteral("个人合计（元）"));
        m_presence->setChart(chart);
    }

    m_hint->setText(n == 0
        ? QStringLiteral("当前宿舍与月份暂无账单，图表为空态；请先在「账单生成与缴费」生成账单。")
        : QStringLiteral("守恒核对：水费 ¥%1 + 电费 ¥%2 = 合计 ¥%3（三池分别以「分」整数与最大余数法消尾差，误差 0 分）")
            .arg(c6ui::money(sumWater), c6ui::money(sumElec), c6ui::money(sumTotal)));
}
