#include "pages.h"
#include <QIcon>
#include <QComboBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>

static QFrame *memberKpi(const QString &label, QLabel **valueOut, const QString &accent = QString())
{
    QFrame *f = new QFrame;
    f->setObjectName(accent.isEmpty() ? "kpiCard" : "kpiCard" + accent);
    QVBoxLayout *l = new QVBoxLayout(f);
    l->setContentsMargins(12, 9, 12, 9);
    l->setSpacing(2);
    QLabel *v = new QLabel("-", f);
    v->setObjectName(accent.isEmpty() ? "kpiValue" : "kpiValue" + accent);
    QLabel *cap = new QLabel(label, f);
    cap->setObjectName("kpiLabel");
    l->addWidget(v);
    l->addWidget(cap);
    *valueOut = v;
    return f;
}

PageMembers::PageMembers(QWidget *parent) : C6Page(parent)
{
    QVBoxLayout *lay = new QVBoxLayout(this);
    QLabel *title = new QLabel(QStringLiteral("宿舍成员与个人电器管理"), this);
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    QHBoxLayout *top = new QHBoxLayout;
    top->addWidget(new QLabel("当前宿舍"));
    m_roomSel = new QComboBox(this);
    top->addWidget(m_roomSel);
    top->addSpacing(16);
    QLabel *hint = new QLabel(QStringLiteral("功率 / 耗电 / 预估个人电费按最新抄表月份测算，口径与账单一致"), this);
    hint->setObjectName("hint");
    top->addWidget(hint, 1, Qt::AlignRight);
    lay->addLayout(top);

    QHBoxLayout *kpi = new QHBoxLayout;
    kpi->setSpacing(10);
    kpi->addWidget(memberKpi("宿舍成员", &m_kpiStudents), 1);
    kpi->addWidget(memberKpi("登记电器", &m_kpiAppliances), 1);
    kpi->addWidget(memberKpi("宿舍总功率 W", &m_kpiPower, "Purple"), 1);
    kpi->addWidget(memberKpi("月预估用电 kWh", &m_kpiKwh, "Amber"), 1);
    kpi->addWidget(memberKpi("预估个人电费 ¥", &m_kpiFee, "Green"), 1);
    lay->addLayout(kpi);

    m_table = new QTableWidget(0, 10, this);
    m_table->setHorizontalHeaderLabels({"学号", "姓名", "床位", "宿舍", "电器数",
                                        "总功率(W)", "日均耗电(kWh)", "在宿天数",
                                        "月预估用电(kWh)", "预估个人电费(¥)"});
    m_table->horizontalHeader()->setStretchLastSection(false);
    const int colWidths[10] = {76, 86, 56, 76, 66, 96, 112, 82, 128, 126};
    for (int c = 0; c < 10; ++c) m_table->setColumnWidth(c, colWidths[c]);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    lay->addWidget(m_table, 3);

    QFrame *detailCard = new QFrame(this);
    detailCard->setObjectName("card");
    QVBoxLayout *dl = new QVBoxLayout(detailCard);
    dl->setContentsMargins(12, 8, 12, 8);
    dl->setSpacing(6);
    m_detailTitle = new QLabel(QStringLiteral("个人电器明细"), detailCard);
    m_detailTitle->setObjectName("cardTitle");
    m_appTable = new QTableWidget(0, 6, detailCard);
    m_appTable->setHorizontalHeaderLabels({"电器名称", "功率(W)", "日均小时",
                                           "日耗电(kWh)", "在宿期耗电(kWh)", "功率占比"});
    m_appTable->horizontalHeader()->setStretchLastSection(false);
    const int appWidths[6] = {120, 84, 84, 108, 132, 96};
    for (int c = 0; c < 6; ++c) m_appTable->setColumnWidth(c, appWidths[c]);
    m_appTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_appTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_appTable->setShowGrid(false);
    m_appTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    dl->addWidget(m_detailTitle);
    dl->addWidget(m_appTable, 1);
    lay->addWidget(detailCard, 1);

    QGroupBox *grpStu = new QGroupBox(QStringLiteral("学生档案"), this);
    QHBoxLayout *sl = new QHBoxLayout(grpStu);
    m_id = new QLineEdit(grpStu); m_id->setPlaceholderText("学号");
    m_name = new QLineEdit(grpStu); m_name->setPlaceholderText("姓名");
    m_bed = new QLineEdit(grpStu); m_bed->setPlaceholderText("床位号");
    QPushButton *addS = new QPushButton(QStringLiteral("新增学生"), grpStu);
        addS->setIcon(QIcon(":/icons/act_add_cyan.svg"));
        addS->setIconSize(QSize(16, 16));
    addS->setObjectName("primaryBtn");
    QPushButton *delS = new QPushButton(QStringLiteral("删除学生"), grpStu);
        delS->setIcon(QIcon(":/icons/act_trash_pink.svg"));
        delS->setIconSize(QSize(16, 16));
    delS->setObjectName("dangerBtn");
    QPushButton *queryS = new QPushButton(QStringLiteral("查在校状态"), grpStu);
        queryS->setIcon(QIcon(":/icons/act_health_cyan.svg"));
        queryS->setIconSize(QSize(16, 16));
    sl->addWidget(m_id); sl->addWidget(m_name); sl->addWidget(m_bed);
    sl->addWidget(addS); sl->addWidget(delS); sl->addWidget(queryS);
    connect(queryS, &QPushButton::clicked, this, &PageMembers::onQueryPresence);
    lay->addWidget(grpStu);

    QGroupBox *grpApp = new QGroupBox(QStringLiteral("个人电器登记"), this);
    QHBoxLayout *al = new QHBoxLayout(grpApp);
    m_appId = new QLineEdit(grpApp); m_appId->setPlaceholderText("学号");
    m_appName = new QLineEdit(grpApp); m_appName->setPlaceholderText("电器名称");
    m_power = new QLineEdit(grpApp); m_power->setPlaceholderText("功率 W");
    m_hours = new QLineEdit(grpApp); m_hours->setPlaceholderText("日均小时");
    QPushButton *addA = new QPushButton(QStringLiteral("登记电器"), grpApp);
        addA->setIcon(QIcon(":/icons/act_add_cyan.svg"));
        addA->setIconSize(QSize(16, 16));
    addA->setObjectName("primaryBtn");
    QPushButton *delA = new QPushButton(QStringLiteral("删除电器"), grpApp);
        delA->setIcon(QIcon(":/icons/act_trash_pink.svg"));
        delA->setIconSize(QSize(16, 16));
    delA->setObjectName("dangerBtn");
    al->addWidget(m_appId); al->addWidget(m_appName); al->addWidget(m_power);
    al->addWidget(m_hours); al->addWidget(addA); al->addWidget(delA);
    lay->addWidget(grpApp);

    connect(m_roomSel, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PageMembers::refresh);
    connect(m_table, &QTableWidget::cellClicked, this, &PageMembers::onSelectStudent);
    connect(addS, &QPushButton::clicked, this, &PageMembers::onAddStudent);
    connect(delS, &QPushButton::clicked, this, &PageMembers::onDeleteStudent);
    connect(addA, &QPushButton::clicked, this, &PageMembers::onAddAppliance);
    connect(delA, &QPushButton::clicked, this, &PageMembers::onDeleteAppliance);
}

void PageMembers::refresh()
{
    c6ui::fillRooms(m_roomSel, c6ui::activeRoom());
    QString room = c6ui::currentRoom(m_roomSel);
    QString month = c6ui::latestMonth();
    QByteArray roomKey = room.toUtf8();
    QByteArray monthKey = month.toUtf8();

    /* 私人电费池口径与 billing.c::calcPools 保持一致 */
    Room *rm = findRoom(roomKey.data());
    Reading *rd = findReadingByMonth(roomKey.data(), monthKey.data());
    long long cpri = 0;
    if (rm != NULL && rd != NULL) {
        long long ce = (long long)((rd->eCurr - rd->ePrev) * rm->elecPrice * 100.0 + 0.5);
        long long cpub = (long long)(ce * rm->publicRatio + 0.5);
        cpri = ce - cpub;
    }

    Student *list[C6_MAX_MEMBERS];
    int cntApp[C6_MAX_MEMBERS];
    long long days[C6_MAX_MEMBERS];
    double powerSum[C6_MAX_MEMBERS], dailyWh[C6_MAX_MEMBERS], monthKwh[C6_MAX_MEMBERS];
    long long kw[C6_MAX_MEMBERS], pri[C6_MAX_MEMBERS];
    int n = 0;
    double totalPower = 0, totalKwh = 0;
    long long totalFee = 0;

    for (Student *s = g_students; s; s = s->next) {
        if (!room.isEmpty() && QString::fromUtf8(s->roomNo) != room) continue;
        if (n >= C6_MAX_MEMBERS) break;
        expandPresence(s, monthKey.data());
        int cnt = 0;
        double power = 0, daily = 0;
        for (Appliance *a = s->appliances; a; a = a->next) {
            ++cnt;
            power += a->power;
            daily += a->power * a->hoursPerDay;
        }
        list[n] = s;
        cntApp[n] = cnt;
        days[n] = s->daysPresent;
        powerSum[n] = power;
        dailyWh[n] = daily;
        monthKwh[n] = daily * s->daysPresent / 1000.0;
        kw[n] = (long long)(daily * s->daysPresent + 0.5);
        pri[n] = 0;
        totalPower += power;
        totalKwh += monthKwh[n];
        ++n;
    }

    if (rm != NULL && rd != NULL && n > 0) {
        long long sumK = 0;
        for (int i = 0; i < n; ++i) sumK += kw[i];
        if (sumK == 0) allocateByLargestRemainder(cpri, days, n, pri);
        else allocateByLargestRemainder(cpri, kw, n, pri);
    }

    m_table->setRowCount(0);
    for (int i = 0; i < n; ++i) {
        long long fee = pri[i];
        if (rm != NULL && rd == NULL) {
            fee = (long long)(monthKwh[i] * rm->elecPrice * (1.0 - rm->publicRatio) * 100.0 + 0.5);
        }
        totalFee += fee;
        int r = m_table->rowCount();
        m_table->insertRow(r);
        m_table->setItem(r, 0, new QTableWidgetItem(QString::fromUtf8(list[i]->id)));
        m_table->setItem(r, 1, new QTableWidgetItem(QString::fromUtf8(list[i]->name)));
        m_table->setItem(r, 2, new QTableWidgetItem(QString::number(list[i]->bedNo)));
        m_table->setItem(r, 3, new QTableWidgetItem(QString::fromUtf8(list[i]->roomNo)));
        m_table->setItem(r, 4, new QTableWidgetItem(QString::number(cntApp[i])));
        m_table->setItem(r, 5, new QTableWidgetItem(QString::number(powerSum[i], 'f', 0)));
        m_table->setItem(r, 6, new QTableWidgetItem(QString::number(dailyWh[i] / 1000.0, 'f', 2)));
        m_table->setItem(r, 7, new QTableWidgetItem(QString::number((int)days[i])));
        m_table->setItem(r, 8, new QTableWidgetItem(QString::number(monthKwh[i], 'f', 2)));
        m_table->setItem(r, 9, new QTableWidgetItem(c6ui::money(fee)));
    }
    int totalApps = 0;
    for (Student *s = g_students; s; s = s->next) {
        if (!room.isEmpty() && QString::fromUtf8(s->roomNo) != room) continue;
        for (Appliance *a = s->appliances; a; a = a->next) ++totalApps;
    }

    m_kpiStudents->setText(QStringLiteral("%1 人").arg(n));
    m_kpiAppliances->setText(QStringLiteral("%1 件").arg(totalApps));
    m_kpiPower->setText(QString::number(totalPower, 'f', 0));
    m_kpiKwh->setText(QString::number(totalKwh, 'f', 1));
    m_kpiFee->setText(c6ui::money(totalFee));

    bool found = false;
    for (int r = 0; r < m_table->rowCount(); ++r) {
        if (m_table->item(r, 0)->text() == m_selectedId) {
            m_table->selectRow(r);
            found = true;
            break;
        }
    }
    if (!found && m_table->rowCount() > 0) {
        m_table->selectRow(0);
        m_selectedId = m_table->item(0, 0)->text();
    } else if (!found) {
        m_selectedId.clear();
    }
    refreshApplianceDetail(m_selectedId);
}

void PageMembers::onSelectStudent(int row, int)
{
    if (row < 0 || row >= m_table->rowCount()) return;
    m_selectedId = m_table->item(row, 0)->text();
    refreshApplianceDetail(m_selectedId);
}

void PageMembers::refreshApplianceDetail(const QString &id)
{
    m_appTable->setRowCount(0);
    Student *s = findStudent(id.toUtf8().constData());
    if (s == NULL) {
        m_detailTitle->setText(QStringLiteral("个人电器明细（选择上方成员查看）"));
        return;
    }
    double power = 0;
    int appCount = 0;
    for (Appliance *a = s->appliances; a; a = a->next) { power += a->power; ++appCount; }
    m_detailTitle->setText(QStringLiteral("个人电器明细 — %1 (%2) · %3 件 · 总功率 %4 W")
        .arg(QString::fromUtf8(s->name), QString::fromUtf8(s->id))
        .arg(appCount).arg(QString::number(power, 'f', 0)));
    for (Appliance *a = s->appliances; a; a = a->next) {
        double wh = a->power * a->hoursPerDay;
        int r = m_appTable->rowCount();
        m_appTable->insertRow(r);
        m_appTable->setItem(r, 0, new QTableWidgetItem(QString::fromUtf8(a->name)));
        m_appTable->setItem(r, 1, new QTableWidgetItem(QString::number(a->power, 'f', 0)));
        m_appTable->setItem(r, 2, new QTableWidgetItem(QString::number(a->hoursPerDay, 'f', 1)));
        m_appTable->setItem(r, 3, new QTableWidgetItem(QString::number(wh / 1000.0, 'f', 2)));
        m_appTable->setItem(r, 4, new QTableWidgetItem(
            QString::number(wh * s->daysPresent / 1000.0, 'f', 1)));
        m_appTable->setItem(r, 5, new QTableWidgetItem(
            power > 0 ? QString::number(a->power * 100.0 / power, 'f', 1) + "%" : "0%"));
    }
}

void PageMembers::onAddStudent()
{
    int rc = addStudent(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                        m_id->text().trimmed().toUtf8().constData(),
                        m_name->text().trimmed().toUtf8().constData(),
                        m_bed->text().trimmed().toInt());
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    c6ui::info(this, QStringLiteral("学生新增成功。"));
    m_id->clear(); m_name->clear(); m_bed->clear();
    refresh();
}

void PageMembers::onDeleteStudent()
{
    int rc = deleteStudent(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                           m_id->text().trimmed().toUtf8().constData());
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    c6ui::info(this, QStringLiteral("学生已删除。"));
    refresh();
}

void PageMembers::onAddAppliance()
{
    int rc = addAppliance(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                          m_appId->text().trimmed().toUtf8().constData(),
                          m_appName->text().trimmed().toUtf8().constData(),
                          m_power->text().trimmed().toDouble(),
                          m_hours->text().trimmed().toDouble());
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    c6ui::info(this, QStringLiteral("电器已登记。"));
    m_appName->clear();
    refresh();
}

void PageMembers::onDeleteAppliance()
{
    int rc = deleteAppliance(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                             m_appId->text().trimmed().toUtf8().constData(),
                             m_appName->text().trimmed().toUtf8().constData());
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    c6ui::info(this, QStringLiteral("电器已删除。"));
    refresh();
}

void PageMembers::onQueryPresence()
{
    QByteArray id = m_id->text().trimmed().toUtf8();
    Student *s = findStudent(id.data());
    if (!s) {
        c6ui::warn(this, QStringLiteral("未找到学号 %1 的学生。").arg(QString::fromUtf8(id.data())));
        return;
    }
    QString month = c6ui::latestMonth();
    expandPresence(s, month.toUtf8().constData());
    QString spans;
    int idx = 0;
    for (LeaveSpan *sp = s->leaves; sp; sp = sp->next) {
        if (QString::fromUtf8(sp->month) != month) continue;
        spans += QStringLiteral("  %1. %2-%3 ~ %2-%4\n").arg(++idx)
            .arg(month.mid(5, 2)).arg(sp->start, 2, 10, QChar('0'))
            .arg(sp->end, 2, 10, QChar('0'));
    }
    if (spans.isEmpty()) spans = QStringLiteral("  无\n");
    QMessageBox box(QMessageBox::Information, QStringLiteral("在校状态查询"),
        QStringLiteral("学号：%1    姓名：%2\n宿舍：%3    床位：%4\n月份：%5    在宿：%6 / %7 天\n离宿区间：\n%8")
            .arg(QString::fromUtf8(s->id), QString::fromUtf8(s->name),
                 QString::fromUtf8(s->roomNo)).arg(s->bedNo)
            .arg(month).arg(s->daysPresent).arg(daysInMonth(month.toUtf8().constData()))
            .arg(spans), QMessageBox::Ok, this);
    QPushButton *jump = box.addButton(QStringLiteral("跳转到在寝日历"), QMessageBox::ActionRole);
    box.exec();
    if (box.clickedButton() == jump) emit jumpToPresence(QString::fromUtf8(s->id));
}

void PageMembers::resetRoom() { c6ui::fillRooms(m_roomSel, c6ui::activeRoom(), false); }
