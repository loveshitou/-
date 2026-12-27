#include "pages.h"
#include "chart_style.h"
#include <QIcon>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QCategoryAxis>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QValueAxis>
#include <algorithm>

PagePersonal::~PagePersonal() {}

PagePersonal::PagePersonal(QWidget *parent) : C6Page(parent)
{
    QVBoxLayout *lay = new QVBoxLayout(this);
    QLabel *title = new QLabel(QStringLiteral("个人水电消耗与多维度分析"), this);
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    QHBoxLayout *top = new QHBoxLayout;
    m_roomSel = new QComboBox(this);
    m_studentSel = new QComboBox(this);
    QPushButton *btn = new QPushButton(QStringLiteral("刷新图表"), this);
        btn->setIcon(QIcon(":/icons/act_search_white.svg"));
        btn->setIconSize(QSize(16, 16));
    btn->setObjectName("primaryBtn");
    top->addWidget(new QLabel("宿舍")); top->addWidget(m_roomSel);
    top->addWidget(new QLabel("成员")); top->addWidget(m_studentSel);
    top->addWidget(btn); top->addStretch();
    lay->addLayout(top);

    m_chart = new QChartView(this);
    m_waterChart = new QChartView(this);
    m_elecChart = new QChartView(this);
    m_roomWaterChart = new QChartView(this);
    for (QChartView *v : {m_chart, m_waterChart, m_elecChart, m_roomWaterChart}) {
        v->setRenderHint(QPainter::Antialiasing);
        v->setMinimumHeight(185);
    }
    QGridLayout *grid = new QGridLayout;
    grid->setSpacing(10);
    grid->addWidget(m_chart, 0, 0);
    grid->addWidget(m_waterChart, 0, 1);
    grid->addWidget(m_elecChart, 1, 0);
    grid->addWidget(m_roomWaterChart, 1, 1);
    lay->addLayout(grid, 1);

    m_summary = new QLabel(this);
    m_summary->setWordWrap(true);
    lay->addWidget(m_summary);

    connect(m_roomSel, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PagePersonal::refresh);
    connect(m_studentSel, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PagePersonal::onRefresh);
    connect(btn, &QPushButton::clicked, this, &PagePersonal::onRefresh);
}

void PagePersonal::refresh()
{
    c6ui::fillRooms(m_roomSel, c6ui::activeRoom());
    QString room = c6ui::currentRoom(m_roomSel);
    QString prevId = m_studentSel->currentData().toString();
    QSignalBlocker blocker(m_studentSel);
    m_studentSel->clear();
    for (Student *s = g_students; s; s = s->next) {
        if (c6ui::isMember() && QString::fromUtf8(s->id) != QString::fromUtf8(g_currentUser->username))
            continue;
        if (!room.isEmpty() && QString::fromUtf8(s->roomNo) != room) continue;
        m_studentSel->addItem(QString::fromUtf8(s->id) + " " + QString::fromUtf8(s->name),
                              QString::fromUtf8(s->id));
    }
    int idx = m_studentSel->findData(prevId);
    if (idx >= 0) m_studentSel->setCurrentIndex(idx);
    blocker.unblock();
    onRefresh();
}

void PagePersonal::onRefresh()
{
    QString id = m_studentSel->currentData().toString();
    QString room = c6ui::currentRoom(m_roomSel);

    /* 图 1：个人各月水费/电费堆叠柱状图（与可视化页同一视觉语言） */
    QBarSet *billW = new QBarSet(QStringLiteral("水费"));
    QBarSet *billE = new QBarSet(QStringLiteral("电费"));
    billW->setColor(c6chart::CYAN);
    billE->setColor(c6chart::PURPLE);
    QStringList months;
    long long total = 0, paid = 0;
    if (!id.isEmpty()) {
        BillOut out[64];
        int n = queryBillsByStudent(id.toUtf8().constData(), out, 64);
        if (n < 0) { c6ui::warnErr(this, n); return; }
        for (int i = 0; i < n; ++i) {
            *billW << (out[i].waterCents / 100.0);
            *billE << ((out[i].publicElecCents + out[i].privateElecCents) / 100.0);
            months << QString::fromUtf8(out[i].month);
            total += out[i].totalCents;
            if (out[i].paid) paid += out[i].totalCents;
        }
    }
    QBarSeries *series = new QBarSeries();
    if (!months.isEmpty()) { series->append(billW); series->append(billE); }
    else { delete billW; delete billE; }
    QChart *chart = new QChart();
    c6chart::styleChart(chart, QStringLiteral("学号 %1 各月水电费用构成").arg(id.isEmpty() ? "-" : id));
    chart->addSeries(series);
    QBarCategoryAxis *axisX = new QBarCategoryAxis();
    axisX->append(months);
    QValueAxis *axisY = new QValueAxis();
    axisY->setMin(0);
    chart->addAxis(axisX, Qt::AlignBottom);
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisX);
    series->attachAxis(axisY);
    c6chart::styleAxes(axisX, axisY, QStringLiteral("金额（元）"));
    c6chart::styleView(m_chart);
    m_chart->setChart(chart);

    /* 收集所选宿舍的抄表记录（按月份排序） */
    QStringList mList;
    QList<Reading *> rList;
    for (Reading *r = g_readings; r; r = r->next) {
        if (!room.isEmpty() && QString::fromUtf8(r->roomNo) != room) continue;
        QString m = QString::fromUtf8(r->month);
        if (!mList.contains(m)) mList << m;
        rList << r;
    }
    std::sort(mList.begin(), mList.end());

    /* 图 2：所选宿舍累计用水柱状图（吨） */
    QBarSet *wSet = new QBarSet(QStringLiteral("用水量（吨）"));
    wSet->setColor(QColor("#00E676"));
    for (const QString &m : mList) {
        double sum = 0;
        for (Reading *r : rList) {
            if (QString::fromUtf8(r->month) == m) sum += (r->wCurr - r->wPrev);
        }
        *wSet << sum;
    }
    QBarSeries *wSeries = new QBarSeries();
    if (!mList.isEmpty()) wSeries->append(wSet);
    else delete wSet;
    QChart *wChart = new QChart();
    c6chart::styleChart(wChart, QStringLiteral("%1 累计用水（按月份）").arg(room.isEmpty() ? "-" : room), false);
    wChart->addSeries(wSeries);
    QBarCategoryAxis *wx = new QBarCategoryAxis();
    wx->append(mList);
    QValueAxis *wy = new QValueAxis();
    wy->setTitleText(QStringLiteral("吨")); wy->setMin(0);
    wChart->addAxis(wx, Qt::AlignBottom);
    wChart->addAxis(wy, Qt::AlignLeft);
    wSeries->attachAxis(wx);
    wSeries->attachAxis(wy);
    wChart->legend()->setVisible(false);
    c6chart::styleAxes(wx, wy, QStringLiteral("吨"));
    c6chart::styleView(m_waterChart);
    m_waterChart->setChart(wChart);

    /* 图 3：所选宿舍累计用电柱状图（度） */
    QBarSet *eSet = new QBarSet(QStringLiteral("用电量（度）"));
    eSet->setColor(QColor("#7C4DFF"));
    for (const QString &m : mList) {
        double sum = 0;
        for (Reading *r : rList) {
            if (QString::fromUtf8(r->month) == m) sum += (r->eCurr - r->ePrev);
        }
        *eSet << sum;
    }
    QBarSeries *eSeries = new QBarSeries();
    if (!mList.isEmpty()) eSeries->append(eSet);
    else delete eSet;
    QChart *eChart = new QChart();
    c6chart::styleChart(eChart, QStringLiteral("%1 累计用电（按月份）").arg(room.isEmpty() ? "-" : room), false);
    eChart->addSeries(eSeries);
    QBarCategoryAxis *ex = new QBarCategoryAxis();
    ex->append(mList);
    QValueAxis *ey = new QValueAxis();
    ey->setTitleText(QStringLiteral("度")); ey->setMin(0);
    eChart->addAxis(ex, Qt::AlignBottom);
    eChart->addAxis(ey, Qt::AlignLeft);
    eSeries->attachAxis(ex);
    eSeries->attachAxis(ey);
    eChart->legend()->setVisible(false);
    c6chart::styleAxes(ex, ey, QStringLiteral("度"));
    c6chart::styleView(m_elecChart);
    m_elecChart->setChart(eChart);

    /* 图 4：各宿舍每月用水对比（多系列柱状图） */
    QBarSeries *cmpSeries = new QBarSeries();
    QStringList allMonths;
    for (Reading *r = g_readings; r; r = r->next) {
        QString rm = QString::fromUtf8(r->roomNo);
        if (c6ui::isMember() && rm != QString::fromUtf8(g_currentUser->roomNo)) continue;
        QString m = QString::fromUtf8(r->month);
        if (!allMonths.contains(m)) allMonths << m;
    }
    std::sort(allMonths.begin(), allMonths.end());
    Room *rooms[C6_MAX_ROOM];
    int rcount = listRooms(rooms, C6_MAX_ROOM);
    for (int i = 0; i < rcount; ++i) {
        QString rno = QString::fromUtf8(rooms[i]->roomNo);
        if (c6ui::isMember() && rno != QString::fromUtf8(g_currentUser->roomNo)) continue;
        QBarSet *bs = new QBarSet(rno);
        for (const QString &m : allMonths) {
            double sum = 0;
            for (Reading *r = g_readings; r; r = r->next) {
                if (QString::fromUtf8(r->roomNo) == rno && QString::fromUtf8(r->month) == m)
                    sum += (r->wCurr - r->wPrev);
            }
            *bs << sum;
        }
        cmpSeries->append(bs);
    }
    QChart *cmpChart = new QChart();
    c6chart::styleChart(cmpChart, QStringLiteral("各宿舍每月用水对比（吨）"));
    cmpChart->addSeries(cmpSeries);
    QBarCategoryAxis *cx = new QBarCategoryAxis();
    cx->append(allMonths);
    QValueAxis *cy = new QValueAxis();
    cy->setTitleText(QStringLiteral("吨")); cy->setMin(0);
    cmpChart->addAxis(cx, Qt::AlignBottom);
    cmpChart->addAxis(cy, Qt::AlignLeft);
    cmpSeries->attachAxis(cx);
    cmpSeries->attachAxis(cy);
    c6chart::styleAxes(cx, cy, QStringLiteral("吨"));
    c6chart::styleView(m_roomWaterChart);
    m_roomWaterChart->setChart(cmpChart);

    m_summary->setText(id.isEmpty()
        ? QStringLiteral("当前宿舍暂无成员，仅展示水电抄表分析图。")
        : QStringLiteral("%1 共 %2 个月账单 · 累计应缴 ¥%3 · 已缴 ¥%4 · 未缴 ¥%5")
            .arg(id).arg(months.size()).arg(c6ui::money(total), c6ui::money(paid),
                                            c6ui::money(total - paid)));
}

void PagePersonal::resetRoom() { c6ui::fillRooms(m_roomSel, c6ui::activeRoom(), false); }
