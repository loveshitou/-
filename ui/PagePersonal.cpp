#include "pages.h"
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QCategoryAxis>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QValueAxis>

PagePersonal::~PagePersonal() {}

PagePersonal::PagePersonal(QWidget *parent) : C6Page(parent)
{
    QVBoxLayout *lay = new QVBoxLayout(this);
    QLabel *title = new QLabel(QStringLiteral("个人水电消耗分析"), this);
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    QHBoxLayout *top = new QHBoxLayout;
    m_roomSel = new QComboBox(this);
    m_studentSel = new QComboBox(this);
    QPushButton *btn = new QPushButton(QStringLiteral("刷新图表"), this);
    btn->setObjectName("primaryBtn");
    top->addWidget(new QLabel("宿舍")); top->addWidget(m_roomSel);
    top->addWidget(new QLabel("成员")); top->addWidget(m_studentSel);
    top->addWidget(btn); top->addStretch();
    lay->addLayout(top);

    m_chart = new QChartView(this);
    m_chart->setRenderHint(QPainter::Antialiasing);
    lay->addWidget(m_chart, 1);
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
    if (id.isEmpty()) {
        m_summary->setText(QStringLiteral("当前宿舍暂无成员，无法绘制个人消耗图。"));
        m_chart->setChart(new QChart());
        return;
    }
    BillOut out[64];
    int n = queryBillsByStudent(id.toUtf8().constData(), out, 64);
    if (n < 0) { c6ui::warnErr(this, n); return; }

    QBarSet *set = new QBarSet(QStringLiteral("月度应缴（元）"));
    set->setColor(QColor("#00E5FF"));
    QStringList months;
    long long total = 0, paid = 0;
    for (int i = 0; i < n; ++i) {
        *set << (out[i].totalCents / 100.0);
        months << QString::fromUtf8(out[i].month);
        total += out[i].totalCents;
        if (out[i].paid) paid += out[i].totalCents;
    }
    QBarSeries *series = new QBarSeries();
    if (n > 0) series->append(set);
    else delete set;
    QChart *chart = new QChart();
    chart->setTitle(QStringLiteral("学号 %1 各月账单").arg(id));
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->addSeries(series);
    QCategoryAxis *axisX = new QCategoryAxis();
    for (int i = 0; i < months.size(); ++i) axisX->append(months[i], i + 1);
    series->attachAxis(axisX);
    QValueAxis *axisY = new QValueAxis();
    axisY->setTitleText(QStringLiteral("金额（元）"));
    axisY->setMin(0);
    series->attachAxis(axisY);
    chart->legend()->setVisible(true);
    m_chart->setChart(chart);
    m_summary->setText(n == 0
        ? QStringLiteral("%1 暂无账单记录，请先生成该宿舍对应月份账单。").arg(id)
        : QStringLiteral("共 %1 个月 · 累计应缴 ¥%2 · 已缴 ¥%3 · 未缴 ¥%4")
            .arg(n).arg(c6ui::money(total), c6ui::money(paid), c6ui::money(total - paid)));
}

void PagePersonal::resetRoom() { c6ui::fillRooms(m_roomSel, c6ui::activeRoom(), false); }
