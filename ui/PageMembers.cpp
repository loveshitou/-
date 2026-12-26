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
    top->addStretch();
    lay->addLayout(top);

    m_table = new QTableWidget(0, 6, this);
    m_table->setHorizontalHeaderLabels({"学号", "姓名", "床位", "宿舍", "电器数", "在宿天数"});
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    lay->addWidget(m_table, 1);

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
    connect(addS, &QPushButton::clicked, this, &PageMembers::onAddStudent);
    connect(delS, &QPushButton::clicked, this, &PageMembers::onDeleteStudent);
    connect(addA, &QPushButton::clicked, this, &PageMembers::onAddAppliance);
    connect(delA, &QPushButton::clicked, this, &PageMembers::onDeleteAppliance);
}

void PageMembers::refresh()
{
    c6ui::fillRooms(m_roomSel, c6ui::activeRoom());
    QString room = c6ui::currentRoom(m_roomSel);
    m_table->setRowCount(0);
    for (Student *s = g_students; s; s = s->next) {
        if (!room.isEmpty() && QString::fromUtf8(s->roomNo) != room) continue;
        int cnt = 0;
        for (Appliance *a = s->appliances; a; a = a->next) ++cnt;
        int r = m_table->rowCount();
        m_table->insertRow(r);
        m_table->setItem(r, 0, new QTableWidgetItem(QString::fromUtf8(s->id)));
        m_table->setItem(r, 1, new QTableWidgetItem(QString::fromUtf8(s->name)));
        m_table->setItem(r, 2, new QTableWidgetItem(QString::number(s->bedNo)));
        m_table->setItem(r, 3, new QTableWidgetItem(QString::fromUtf8(s->roomNo)));
        m_table->setItem(r, 4, new QTableWidgetItem(QString::number(cnt)));
        m_table->setItem(r, 5, new QTableWidgetItem(QString::number(s->daysPresent)));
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
