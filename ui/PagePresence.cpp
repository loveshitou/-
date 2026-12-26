#include "pages.h"
#include <QIcon>
#include <QDate>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QToolButton>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QCategoryAxis>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QValueAxis>

PagePresence::PagePresence(QWidget *parent) : C6Page(parent)
{
    QVBoxLayout *lay = new QVBoxLayout(this);
    QLabel *title = new QLabel(QStringLiteral("逐日在寝日历、离宿区间与在寝分布"), this);
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    QHBoxLayout *top = new QHBoxLayout;
    m_roomSel = new QComboBox(this);
    m_studentSel = new QComboBox(this);
    m_month = new QLineEdit(this);
    m_month->setPlaceholderText("YYYY-MM");
    m_month->setText("2026-12");
    QPushButton *load = new QPushButton(QStringLiteral("加载日历"), this);
        load->setIcon(QIcon(":/icons/act_search_white.svg"));
        load->setIconSize(QSize(16, 16));
    load->setObjectName("primaryBtn");
    top->addWidget(new QLabel("宿舍")); top->addWidget(m_roomSel);
    top->addWidget(new QLabel("成员")); top->addWidget(m_studentSel);
    top->addWidget(new QLabel("月份")); top->addWidget(m_month);
    top->addWidget(load);
    top->addStretch();
    lay->addLayout(top);

    QFrame *calCard = new QFrame(this);
    calCard->setObjectName("card");
    QVBoxLayout *calLay = new QVBoxLayout(calCard);
    QGridLayout *grid = new QGridLayout;
    for (int d = 1; d <= 31; ++d) {
        m_daysBtn[d] = new QToolButton(calCard);
        m_daysBtn[d]->setObjectName("dayCell");
        m_daysBtn[d]->setCheckable(true);
        m_daysBtn[d]->setProperty("day", d);
        m_daysBtn[d]->setText(QString::number(d));
        m_daysBtn[d]->setMinimumSize(64, 50);
        m_daysBtn[d]->setToolTip(QStringLiteral("%1 日：在寝/不在寝").arg(d));
        grid->addWidget(m_daysBtn[d], (d - 1) / 8, (d - 1) % 8);
        connect(m_daysBtn[d], &QToolButton::clicked, this, &PagePresence::onDayToggled);
    }
    calLay->addLayout(grid);

    QHBoxLayout *bottom = new QHBoxLayout;
    m_days = new QLabel(calCard);
    QPushButton *allOn = new QPushButton(QStringLiteral("整月全在寝"), calCard);
        allOn->setIcon(QIcon(":/icons/act_check_green.svg"));
        allOn->setIconSize(QSize(16, 16));
    allOn->setObjectName("successBtn");
    QPushButton *allOff = new QPushButton(QStringLiteral("整月全离宿"), calCard);
        allOff->setIcon(QIcon(":/icons/act_trash_pink.svg"));
        allOff->setIconSize(QSize(16, 16));
    allOff->setObjectName("dangerBtn");
    QPushButton *scan = new QPushButton(QStringLiteral("模拟扫码确认在校"), calCard);
        scan->setIcon(QIcon(":/icons/act_check_green.svg"));
        scan->setIconSize(QSize(16, 16));
    scan->setToolTip(QStringLiteral("模拟交互（无硬件对接）：切换当天在寝标记，调用 setDailyPresence"));
    bottom->addWidget(m_days);
    bottom->addStretch();
    bottom->addWidget(allOn);
    bottom->addWidget(allOff);
    bottom->addWidget(scan);
    calLay->addLayout(bottom);
    lay->addWidget(calCard);

    /* F-01：按起止日录入/删除离宿区间（调用现成 addLeaveSpan / deleteLeaveSpan） */
    QGroupBox *spanGrp = new QGroupBox(QStringLiteral("按起止日录入与删除离宿区间"), this);
    QHBoxLayout *spanLay = new QHBoxLayout(spanGrp);
    m_spanStart = new QSpinBox(spanGrp);
    m_spanEnd = new QSpinBox(spanGrp);
    m_spanStart->setRange(1, 31); m_spanEnd->setRange(1, 31);
    m_spanStart->setValue(10); m_spanEnd->setValue(16);
    QPushButton *addSpan = new QPushButton(QStringLiteral("录入离宿区间"), spanGrp);
        addSpan->setIcon(QIcon(":/icons/act_add_cyan.svg"));
        addSpan->setIconSize(QSize(16, 16));
    addSpan->setObjectName("primaryBtn");
    QPushButton *delSpan = new QPushButton(QStringLiteral("删除选中区间"), spanGrp);
        delSpan->setIcon(QIcon(":/icons/act_trash_pink.svg"));
        delSpan->setIconSize(QSize(16, 16));
    delSpan->setObjectName("dangerBtn");
    m_spanList = new QListWidget(spanGrp);
    m_spanList->setMaximumHeight(84);
    spanLay->addWidget(new QLabel("起始日")); spanLay->addWidget(m_spanStart);
    spanLay->addWidget(new QLabel("结束日")); spanLay->addWidget(m_spanEnd);
    spanLay->addWidget(addSpan); spanLay->addWidget(delSpan);
    spanLay->addWidget(m_spanList, 1);
    lay->addWidget(spanGrp);

    QLabel *ct = new QLabel(QStringLiteral("在寝天数分布（本宿舍当月）"), this);
    ct->setObjectName("cardTitle");
    lay->addWidget(ct);
    m_distChart = new QChartView(this);
    m_distChart->setRenderHint(QPainter::Antialiasing);
    m_distChart->setMinimumHeight(170);
    lay->addWidget(m_distChart, 1);

    connect(load, &QPushButton::clicked, this, &PagePresence::onLoad);
    connect(m_studentSel, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PagePresence::onLoad);
    connect(allOn, &QPushButton::clicked, this, &PagePresence::onAllOn);
    connect(allOff, &QPushButton::clicked, this, &PagePresence::onAllOff);
    connect(addSpan, &QPushButton::clicked, this, &PagePresence::onAddSpan);
    connect(delSpan, &QPushButton::clicked, this, &PagePresence::onDeleteSpan);
    connect(scan, &QPushButton::clicked, this, [this]() {
        if (!c6ui::validMonthInput(m_month, this)) return;
        QByteArray room = c6ui::currentRoom(m_roomSel).toUtf8();
        QByteArray month = m_month->text().trimmed().toUtf8();
        QDate today = QDate::currentDate();
        int day = (today.toString("yyyy-MM") == QString::fromUtf8(month.data()))
                      ? today.day() : 15;
        Student *s = findStudent(m_currentId.toUtf8().constData());
        expandPresence(s, month.data());
        int next = (s && day >= 1 && day <= 31 && s->present[day]) ? 0 : 1;
        int rc = setDailyPresence(room.data(), m_currentId.toUtf8().constData(),
                                  month.data(), day, next);
        if (rc != 0) { c6ui::warnErr(this, rc); return; }
        c6ui::info(this, QStringLiteral("模拟扫码完成：%1 日已设为%2（无硬件对接）")
                   .arg(day).arg(next ? "在寝" : "不在寝"));
        onLoad();
    });
}

void PagePresence::refresh()
{
    c6ui::fillRooms(m_roomSel, c6ui::activeRoom());
    QSignalBlocker blocker(m_studentSel);
    m_studentSel->clear();
    QString room = c6ui::currentRoom(m_roomSel);
    for (Student *s = g_students; s; s = s->next) {
        if (c6ui::isMember() && QString::fromUtf8(s->id) != QString::fromUtf8(g_currentUser->username))
            continue;
        if (!room.isEmpty() && QString::fromUtf8(s->roomNo) != room) continue;
        m_studentSel->addItem(QString::fromUtf8(s->id) + " " + QString::fromUtf8(s->name),
                              QString::fromUtf8(s->id));
    }
    blocker.unblock();
    onLoad();
}

void PagePresence::onLoad()
{
    if (!c6ui::validMonthInput(m_month, this)) return;
    m_currentId = m_studentSel->currentData().toString();
    Student *s = findStudent(m_currentId.toUtf8().constData());
    if (!s) { m_days->setText(QStringLiteral("请选择学生")); m_spanList->clear(); return; }
    QByteArray month = m_month->text().trimmed().toUtf8();
    expandPresence(s, month.data());
    int n = daysInMonth(month.data());
    for (int d = 1; d <= 31; ++d) {
        m_daysBtn[d]->setEnabled(d >= 1 && d <= n);
        m_daysBtn[d]->setVisible(d <= n);
        m_daysBtn[d]->setChecked(d >= 1 && d <= n && s->present[d] == 1);
    }
    m_days->setText(QStringLiteral("%1 · %2 在宿 %3 / %4 天")
        .arg(m_currentId, m_month->text().trimmed()).arg(s->daysPresent).arg(n));

    /* 刷新该生该月离宿区间列表（序号与 deleteLeaveSpan 的 index 一致） */
    m_spanList->clear();
    int idx = 0;
    for (LeaveSpan *sp = s->leaves; sp; sp = sp->next) {
        if (QString::fromUtf8(sp->month) != QString::fromUtf8(month.data())) continue;
        ++idx;
        QListWidgetItem *item = new QListWidgetItem(
            QString("%1. %2-%3 ~ %2-%4").arg(idx)
                .arg(QString::fromUtf8(month.data()).mid(5, 2))
                .arg(sp->start, 2, 10, QChar('0'))
                .arg(sp->end, 2, 10, QChar('0')));
        item->setData(Qt::UserRole, idx);
        m_spanList->addItem(item);
    }

    /* 在寝天数分布柱状图 */
    QBarSet *set = new QBarSet(QStringLiteral("在宿天数"));
    set->setColor(QColor("#00E676"));
    QStringList names;
    QString room = c6ui::currentRoom(m_roomSel);
    for (Student *st = g_students; st; st = st->next) {
        if (!room.isEmpty() && QString::fromUtf8(st->roomNo) != room) continue;
        expandPresence(st, month.data());
        *set << st->daysPresent;
        names << QString::fromUtf8(st->name);
    }
    QBarSeries *series = new QBarSeries();
    if (names.size() > 0) series->append(set);
    else delete set;
    QChart *chart = new QChart();
    chart->setTitle(QStringLiteral("%1 · %2 各成员在寝天数").arg(room, QString::fromUtf8(month.data())));
    chart->addSeries(series);
    QCategoryAxis *ax = new QCategoryAxis();
    for (int i = 0; i < names.size(); ++i) ax->append(names[i], i + 1);
    series->attachAxis(ax);
    QValueAxis *ay = new QValueAxis();
    ay->setTitleText(QStringLiteral("天数")); ay->setMin(0);
    if (n > 0) ay->setMax(n);
    series->attachAxis(ay);
    chart->legend()->setVisible(false);
    m_distChart->setChart(chart);
}

void PagePresence::onDayToggled()
{
    if (!c6ui::validMonthInput(m_month, this)) return;
    int day = sender()->property("day").toInt();
    if (day < 1 || day > 31) return;
    int rc = setDailyPresence(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                              m_currentId.toUtf8().constData(),
                              m_month->text().trimmed().toUtf8().constData(),
                              day, m_daysBtn[day]->isChecked() ? 1 : 0);
    if (rc != 0) { c6ui::warnErr(this, rc); onLoad(); return; }
    onLoad();
}

void PagePresence::onAllOn()
{
    if (!c6ui::validMonthInput(m_month, this)) return;
    int rc = setAllPresence(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                            m_currentId.toUtf8().constData(),
                            m_month->text().trimmed().toUtf8().constData(), 1);
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    onLoad();
}

void PagePresence::onAllOff()
{
    if (!c6ui::validMonthInput(m_month, this)) return;
    int rc = setAllPresence(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                            m_currentId.toUtf8().constData(),
                            m_month->text().trimmed().toUtf8().constData(), 0);
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    onLoad();
}

void PagePresence::onAddSpan()
{
    if (!c6ui::validMonthInput(m_month, this)) return;
    if (m_currentId.isEmpty()) { c6ui::warn(this, QStringLiteral("请先选择学生")); return; }
    int rc = addLeaveSpan(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                          m_month->text().trimmed().toUtf8().constData(),
                          m_currentId.toUtf8().constData(),
                          m_spanStart->value(), m_spanEnd->value());
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    c6ui::info(this, QStringLiteral("离宿区间 %1-%2 已录入，日历与在宿天数已同步。")
               .arg(m_spanStart->value()).arg(m_spanEnd->value()));
    onLoad();
}

void PagePresence::onDeleteSpan()
{
    if (!c6ui::validMonthInput(m_month, this)) return;
    QListWidgetItem *item = m_spanList->currentItem();
    if (!item) { c6ui::warn(this, QStringLiteral("请先选中要删除的离宿区间")); return; }
    int rc = deleteLeaveSpan(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                             m_month->text().trimmed().toUtf8().constData(),
                             m_currentId.toUtf8().constData(),
                             item->data(Qt::UserRole).toInt());
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    c6ui::info(this, QStringLiteral("离宿区间已删除，日历与在宿天数已恢复。"));
    onLoad();
}

void PagePresence::selectStudent(const QString &id)
{
    int idx = m_studentSel->findData(id);
    if (idx >= 0) {
        m_studentSel->setCurrentIndex(idx);
        onLoad();
    }
}

void PagePresence::resetRoom() { c6ui::fillRooms(m_roomSel, c6ui::activeRoom(), false); }
