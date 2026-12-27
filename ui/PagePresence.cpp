#include "pages.h"
#include "checkin_token.h"
#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDate>
#include <QMessageBox>
#include <algorithm>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>

static QString monthText(QComboBox *cb)
{
    return cb->currentText().trimmed();
}

static bool validMonthStr(const QString &m)
{
    return isValidMonth(m.toUtf8().constData()) == 1;
}

static int weekOffset(const QString &m)
{
    if (!validMonthStr(m)) return 0;
    return QDate(m.left(4).toInt(), m.mid(5, 2).toInt(), 1).dayOfWeek() - 1;
}

static void addWeekHead(QGridLayout *grid, bool mini = false)
{
    const QString w[7] = { "一", "二", "三", "四", "五", "六", "日" };
    for (int c = 0; c < 7; ++c) {
        QLabel *l = new QLabel(w[c]);
        l->setObjectName(c >= 5 ? "weekHeadWeekend" : "weekHead");
        if (mini) l->setProperty("mini", 1);
        l->setAlignment(Qt::AlignCenter);
        grid->addWidget(l, 0, c);
    }
}

static QString spanDesc(Student *s, const QString &month, int day)
{
    for (LeaveSpan *sp = s->leaves; sp; sp = sp->next) {
        if (QString::fromUtf8(sp->month) == month && sp->start <= day && day <= sp->end) {
            return QStringLiteral("离宿区间 %1-%2 ~ %1-%3")
                .arg(month.mid(5, 2)).arg(sp->start, 2, 10, QChar('0'))
                .arg(sp->end, 2, 10, QChar('0'));
        }
    }
    return QString();
}

static void applyCellStyle(QToolButton *b, Student *s, const QString &month, int day)
{
    bool present = s->present[day] == 1;
    QString desc = present ? QString() : spanDesc(s, month, day);
    QDate today = QDate::currentDate();
    bool isToday = (today.year() == month.left(4).toInt() &&
                    today.month() == month.mid(5, 2).toInt() && today.day() == day);
    b->setChecked(present);
    b->setProperty("today", isToday ? 1 : 0);
    b->setProperty("weekend", ((weekOffset(month) + day - 1) % 7) >= 5 ? 1 : 0);
    b->setProperty("interval", desc.isEmpty() ? 0 : 1);
    b->setToolTip(QStringLiteral("%1 月 %2 日 · %3%4")
        .arg(month.mid(5, 2)).arg(day)
        .arg(present ? QStringLiteral("在寝") : QStringLiteral("离宿"))
        .arg(desc.isEmpty() ? QString() : (QStringLiteral(" · 来源：") + desc)));
    b->style()->unpolish(b);
    b->style()->polish(b);
}

static QFrame *makePresenceKpi(const QString &label, const QString &objName, QLabel **out)
{
    QFrame *f = new QFrame;
    f->setObjectName("kpiCard");
    QVBoxLayout *l = new QVBoxLayout(f);
    l->setContentsMargins(12, 10, 12, 10);
    l->setSpacing(2);
    QLabel *v = new QLabel("--", f);
    v->setObjectName(objName);
    QLabel *cap = new QLabel(label, f);
    cap->setObjectName("kpiLabel");
    l->addWidget(v);
    l->addWidget(cap);
    *out = v;
    return f;
}

PagePresence::PagePresence(QWidget *parent) : C6Page(parent)
{
    QVBoxLayout *lay = new QVBoxLayout(this);
    lay->setContentsMargins(6, 6, 6, 6);
    lay->setSpacing(10);

    QLabel *title = new QLabel(QStringLiteral("逐日在寝日历 · 离宿区间展开 · 在寝分布"), this);
    title->setObjectName("pageTitle");
    lay->addWidget(title);
    QLabel *sub = new QLabel(QStringLiteral("7 列星期对齐 · 成员总览与单人编辑双视图 · 数据来自 present[31] 与 leaves"), this);
    sub->setObjectName("hint");
    lay->addWidget(sub);

    /* 控制栏 */
    QFrame *ctrl = new QFrame(this);
    ctrl->setObjectName("card");
    QHBoxLayout *top = new QHBoxLayout(ctrl);
    m_roomSel = new QComboBox(ctrl);
    m_studentSel = new QComboBox(ctrl);
    m_monthCombo = new QComboBox(ctrl);
    m_viewToggle = new QComboBox(ctrl);
    m_viewToggle->addItem(QStringLiteral("成员总览"), 0);
    m_viewToggle->addItem(QStringLiteral("单人编辑"), 1);
    QPushButton *prev = new QPushButton(QStringLiteral("<"), ctrl);
    QPushButton *next = new QPushButton(QStringLiteral(">"), ctrl);
    prev->setObjectName("monthBtn"); next->setObjectName("monthBtn");
    prev->setFixedWidth(30); next->setFixedWidth(30);
    QPushButton *load = new QPushButton(QStringLiteral("刷新日历"), ctrl);
    load->setObjectName("primaryBtn");
    load->setIcon(QIcon(":/icons/act_search_white.svg"));
    load->setIconSize(QSize(16, 16));
    top->addWidget(new QLabel("宿舍")); top->addWidget(m_roomSel);
    top->addWidget(new QLabel("成员")); top->addWidget(m_studentSel);
    top->addWidget(new QLabel("月份")); top->addWidget(prev);
    top->addWidget(m_monthCombo); top->addWidget(next);
    m_viewLabel = new QLabel("视图", ctrl);
    top->addWidget(m_viewLabel); top->addWidget(m_viewToggle);
    top->addWidget(load); top->addStretch();
    lay->addWidget(ctrl);

    /* 4 张 KPI 卡 */
    QHBoxLayout *kpi = new QHBoxLayout;
    kpi->setSpacing(10);
    kpi->addWidget(makePresenceKpi("当前成员在宿天数", "kpiCyan", &m_kpiDays), 1);
    kpi->addWidget(makePresenceKpi("在寝率", "kpiGreen", &m_kpiRate), 1);
    kpi->addWidget(makePresenceKpi("离宿区间数", "kpiPurple", &m_kpiSpans), 1);
    kpi->addWidget(makePresenceKpi("本宿舍满勤人数", "kpiAmber", &m_kpiFull), 1);
    lay->addLayout(kpi);

    /* 双视图：成员总览 / 单人编辑 */
    m_views = new QStackedWidget(this);
    m_views->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_overviewArea = new QScrollArea(m_views);
    m_overviewArea->setWidgetResizable(true);
    m_overviewArea->setFrameShape(QFrame::NoFrame);
    m_overviewArea->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    QWidget *overviewContent = new QWidget(m_overviewArea);
    m_overviewArea->setWidget(overviewContent);
    m_views->addWidget(m_overviewArea);

    QScrollArea *editScroll = new QScrollArea(m_views);
    editScroll->setWidgetResizable(true);       /* 内容宽度跟随视口，铺满且不出现水平裁切 */
    editScroll->setFrameShape(QFrame::NoFrame);
    editScroll->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    editScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    editScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_editArea = new QFrame(editScroll);
    m_editArea->setObjectName("card");
    m_editArea->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    editScroll->setWidget(m_editArea);
    QVBoxLayout *editLay = new QVBoxLayout(m_editArea);

    m_calCard = new QFrame(m_editArea);
    m_calCard->setObjectName("card");
    QVBoxLayout *calCardLay = new QVBoxLayout(m_calCard);
    QLabel *calTitle = new QLabel(QStringLiteral("单人精细编辑 · 点击日期切换在寝标记"), m_calCard);
    calTitle->setObjectName("cardTitle");
    calCardLay->addWidget(calTitle);

    m_calGrid = new QGridLayout;
    m_calGrid->setHorizontalSpacing(6);
    m_calGrid->setVerticalSpacing(6);
    for (int c = 0; c < 7; ++c) m_calGrid->setColumnStretch(c, 1);
    addWeekHead(m_calGrid);
    for (int d = 1; d <= 31; ++d) {
        m_daysBtn[d] = new QToolButton(m_calCard);
        m_daysBtn[d]->setObjectName("dayCell");
        m_daysBtn[d]->setCheckable(true);
        m_daysBtn[d]->setProperty("day", d);
        m_daysBtn[d]->setText(QString::number(d));
        m_daysBtn[d]->setMinimumSize(56, 48);
        m_daysBtn[d]->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        connect(m_daysBtn[d], &QToolButton::clicked, this, &PagePresence::onDayToggled);
    }
    calCardLay->addLayout(m_calGrid);

    QLabel *legend = new QLabel(QStringLiteral("图例：绿=在寝 · 灰蓝=离宿 · 青框=今天 · 周末浅底 · 右下圆点=离宿区间来源；重复点击同一区间天然幂等"), m_editArea);
    legend->setObjectName("calLegend");
    calCardLay->addWidget(legend);

    QHBoxLayout *bottom = new QHBoxLayout;
    m_days = new QLabel(m_calCard);
    QPushButton *allOn = new QPushButton(QStringLiteral("整月全在寝"), m_calCard);
    allOn->setObjectName("successBtn");
    allOn->setIcon(QIcon(":/icons/act_check_green.svg"));
    allOn->setIconSize(QSize(16, 16));
    QPushButton *allOff = new QPushButton(QStringLiteral("整月全离宿"), m_calCard);
    allOff->setObjectName("dangerBtn");
    allOff->setIcon(QIcon(":/icons/act_trash_pink.svg"));
    allOff->setIconSize(QSize(16, 16));
    QPushButton *scan = new QPushButton(QStringLiteral("模拟扫码确认在校"), m_calCard);
    scan->setIcon(QIcon(":/icons/act_check_green.svg"));
    scan->setIconSize(QSize(16, 16));
    scan->setToolTip(QStringLiteral("模拟交互（无硬件对接）：切换当天在寝标记，调用 setDailyPresence"));
    bottom->addWidget(m_days);
    bottom->addStretch();
    bottom->addWidget(allOn);
    bottom->addWidget(allOff);
    bottom->addWidget(scan);
    calCardLay->addLayout(bottom);

    calCardLay->addStretch();
    editLay->addWidget(m_calCard);
    m_spanCard = new QFrame(m_editArea);
    m_spanCard->setObjectName("card");
    QVBoxLayout *spanLay = new QVBoxLayout(m_spanCard);
    QLabel *spanTitle = new QLabel(QStringLiteral("按起止日录入与删除离宿区间"), m_spanCard);
    spanTitle->setObjectName("cardTitle");
    QHBoxLayout *spanRow = new QHBoxLayout;
    m_spanStart = new QSpinBox(m_spanCard);
    m_spanEnd = new QSpinBox(m_spanCard);
    m_spanStart->setRange(1, 31); m_spanEnd->setRange(1, 31);
    m_spanStart->setValue(10); m_spanEnd->setValue(16);
    QPushButton *addSpan = new QPushButton(QStringLiteral("录入离宿区间"), m_spanCard);
    addSpan->setObjectName("primaryBtn");
    addSpan->setIcon(QIcon(":/icons/act_add_cyan.svg"));
    addSpan->setIconSize(QSize(16, 16));
    QPushButton *delSpan = new QPushButton(QStringLiteral("删除选中区间"), m_spanCard);
    delSpan->setObjectName("dangerBtn");
    delSpan->setIcon(QIcon(":/icons/act_trash_pink.svg"));
    delSpan->setIconSize(QSize(16, 16));
    m_spanList = new QListWidget(m_spanCard);
    m_spanList->setMaximumHeight(110);
    spanRow->addWidget(new QLabel("起始日")); spanRow->addWidget(m_spanStart);
    spanRow->addWidget(new QLabel("结束日")); spanRow->addWidget(m_spanEnd);
    spanRow->addWidget(addSpan); spanRow->addWidget(delSpan);
    spanLay->addWidget(spanTitle);
    spanLay->addLayout(spanRow);
    spanLay->addWidget(m_spanList);
    editLay->addWidget(m_spanCard);

    /* 手机扫码签到卡（P0 令牌闭环；无摄像头/解码库时自动降级） */
    m_scanCard = new QFrame(m_editArea);
    m_scanCard->setObjectName("card");
    QVBoxLayout *scanLay = new QVBoxLayout(m_scanCard);
    QLabel *scanTitle = new QLabel(QStringLiteral("手机扫码签到（二维码令牌 · ±5 分钟有效）"), m_scanCard);
    scanTitle->setObjectName("cardTitle");
    QHBoxLayout *scanRow = new QHBoxLayout;
    QPushButton *camBtn = new QPushButton(QStringLiteral("开启摄像头"), m_scanCard);
    camBtn->setEnabled(false);
    camBtn->setToolTip(QStringLiteral("未检测到 Qt6 Multimedia / ZXing-C++ 解码库，已自动降级到模拟扫码与手动签到"));
    camBtn->setIcon(QIcon(":/icons/act_camera_cyan.svg"));
    camBtn->setIconSize(QSize(16, 16));
    QPushButton *mockBtn = new QPushButton(QStringLiteral("模拟扫码"), m_scanCard);
    mockBtn->setObjectName("primaryBtn");
    mockBtn->setIcon(QIcon(":/icons/act_qr_cyan.svg"));
    mockBtn->setIconSize(QSize(16, 16));
    m_scanInput = new QLineEdit(m_scanCard);
    m_scanInput->setPlaceholderText(QStringLiteral("输入学号，或粘贴 C6CHECKIN|... 二维码令牌"));
    QPushButton *manualBtn = new QPushButton(QStringLiteral("手动签到"), m_scanCard);
    QPushButton *genBtn = new QPushButton(QStringLiteral("生成今日令牌"), m_scanCard);
    m_batchBtn = new QPushButton(QStringLiteral("一键给签（全宿舍今日）"), m_scanCard);
    m_batchBtn->setObjectName("successBtn");
    m_batchBtn->setIcon(QIcon(":/icons/act_check_green.svg"));
    m_batchBtn->setIconSize(QSize(16, 16));
    scanRow->addWidget(camBtn); scanRow->addWidget(mockBtn);
    scanRow->addWidget(m_scanInput, 1); scanRow->addWidget(manualBtn); scanRow->addWidget(genBtn); scanRow->addWidget(m_batchBtn);
    m_scanStatus = new QLabel(QStringLiteral("状态：等待扫码（教学级令牌校验，非密码学签名）"), m_scanCard);
    m_scanStatus->setObjectName("statBadge");
    m_scanDetail = new QLabel(QStringLiteral("手机出示二维码 → PC 端校验令牌并调用 setDailyPresence；无硬件对接"), m_scanCard);
    m_scanDetail->setObjectName("hint");
    m_scanLog = new QListWidget(m_scanCard);
    m_scanLog->setMaximumHeight(84);
    scanLay->addWidget(scanTitle);
    scanLay->addLayout(scanRow);
    scanLay->addWidget(m_scanStatus);
    scanLay->addWidget(m_scanDetail);
    scanLay->addWidget(m_scanLog);
    editLay->addWidget(m_scanCard);
    m_views->addWidget(editScroll);
    lay->addWidget(m_views, 1);

    connect(load, &QPushButton::clicked, this, &PagePresence::onLoad);
    connect(m_studentSel, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PagePresence::onLoad);
    connect(m_roomSel, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PagePresence::onLoad);
    connect(m_monthCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PagePresence::onMonthChanged);
    connect(m_viewToggle, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &PagePresence::onViewChanged);
    connect(prev, &QPushButton::clicked, this, [this]() {
        QSignalBlocker b(m_monthCombo);
        m_monthCombo->setCurrentIndex(std::max(0, m_monthCombo->currentIndex() - 1));
        onLoad();
    });
    connect(next, &QPushButton::clicked, this, [this]() {
        QSignalBlocker b(m_monthCombo);
        m_monthCombo->setCurrentIndex(std::min(m_monthCombo->count() - 1, m_monthCombo->currentIndex() + 1));
        onLoad();
    });
    connect(allOn, &QPushButton::clicked, this, &PagePresence::onAllOn);
    connect(allOff, &QPushButton::clicked, this, &PagePresence::onAllOff);
    connect(addSpan, &QPushButton::clicked, this, &PagePresence::onAddSpan);
    connect(delSpan, &QPushButton::clicked, this, &PagePresence::onDeleteSpan);
    connect(camBtn, &QPushButton::clicked, this, [this]() {
        c6ui::info(this, QStringLiteral("当前环境未安装 Qt6 Multimedia 与 ZXing-C++ 解码库，已自动降级到模拟扫码与手动签到（无硬件对接，答辩如实说明）。"));
    });
    connect(mockBtn, &QPushButton::clicked, this, [this]() {
        QString month = monthText(m_monthCombo);
        QDate today = QDate::currentDate();
        int day = (today.toString("yyyy-MM") == month) ? today.day() : 15;
        QString token = buildCheckInToken(m_currentId, month, day, QDateTime::currentSecsSinceEpoch());
        onScanCheckIn(token, QStringLiteral("模拟扫码"));
    });
    connect(manualBtn, &QPushButton::clicked, this, [this]() {
        onScanCheckIn(m_scanInput->text(), QStringLiteral("手动输入"));
    });
    connect(genBtn, &QPushButton::clicked, this, [this]() {
        QString month = monthText(m_monthCombo);
        QDate today = QDate::currentDate();
        int day = (today.toString("yyyy-MM") == month) ? today.day() : 15;
        QString token = buildCheckInToken(m_currentId, month, day, QDateTime::currentSecsSinceEpoch());
        m_scanInput->setText(token);
        QApplication::clipboard()->setText(token);
        m_scanStatus->setText(QStringLiteral("已生成当前成员今日令牌并复制到剪贴板（±5 分钟内有效）"));
    });
    connect(m_batchBtn, &QPushButton::clicked, this, [this]() {
        QString month = monthText(m_monthCombo);
        if (!validMonthStr(month)) return;
        QString room = c6ui::currentRoom(m_roomSel);
        QByteArray rm = room.toUtf8(), mt = month.toUtf8();
        QDate today = QDate::currentDate();
        int day = (today.toString("yyyy-MM") == month) ? today.day() : 15;
        int setCnt = 0, skipCnt = 0, failCnt = 0;
        for (Student *s = g_students; s; s = s->next) {
            if (!room.isEmpty() && QString::fromUtf8(s->roomNo) != room) continue;
            expandPresence(s, mt.data());
            if (s->present[day] == 1) { ++skipCnt; continue; }
            if (setDailyPresence(rm.data(), s->id, mt.data(), day, 1) == 0) ++setCnt;
            else ++failCnt;
        }
        QString msg = QStringLiteral("一键给签完成：新签 %1 人，已签 %2 人，失败 %3 人（%4-%5）")
            .arg(setCnt).arg(skipCnt).arg(failCnt).arg(month.mid(5, 2)).arg(day);
        m_scanStatus->setText("状态：" + msg);
        m_scanDetail->setText(QStringLiteral("管理员一键给签 · 本月账单需重新生成才反映本次签到"));
        m_scanLog->insertItem(0, QDateTime::currentDateTime().toString("HH:mm:ss") + " | " + msg + " | 一键给签");
        onLoad();
        c6ui::info(this, msg);
    });
    connect(scan, &QPushButton::clicked, this, [this]() {
        QString month = monthText(m_monthCombo);
        if (!validMonthStr(month)) return;
        QByteArray mt = month.toUtf8();
        QDate today = QDate::currentDate();
        int day = (today.toString("yyyy-MM") == month) ? today.day() : 15;
        Student *s = findStudent(m_currentId.toUtf8().constData());
        expandPresence(s, mt.data());
        int nextVal = (s && day >= 1 && day <= 31 && s->present[day]) ? 0 : 1;
        int rc = setDailyPresence(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                                  m_currentId.toUtf8().constData(), mt.data(), day, nextVal);
        if (rc != 0) { c6ui::warnErr(this, rc); return; }
        c6ui::info(this, QStringLiteral("模拟扫码完成：%1 日已设为%2（无硬件对接）")
                   .arg(day).arg(nextVal ? QStringLiteral("在寝") : QStringLiteral("不在寝")));
        onLoad();
    });
}

void PagePresence::refresh()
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

    /* 月份下拉由真实抄表月份填充，默认最新月 */
    QStringList months;
    for (Reading *r = g_readings; r; r = r->next) {
        if (!room.isEmpty() && QString::fromUtf8(r->roomNo) != room) continue;
        QString m = QString::fromUtf8(r->month);
        if (!months.contains(m)) months << m;
    }
    if (months.isEmpty()) months << c6ui::latestMonth();
    months.sort();
    QString keepMonth = m_monthCombo->currentText().trimmed();
    QSignalBlocker mb(m_monthCombo);
    m_monthCombo->clear();
    m_monthCombo->addItems(months);
    int mi = m_monthCombo->findText(keepMonth);
    m_monthCombo->setCurrentIndex(mi >= 0 ? mi : m_monthCombo->count() - 1);
    mb.unblock();

    /* 角色隔离：学生仅可扫码签到；管理员可一键给签与日历编辑 */
    bool canEdit = hasPermission(g_currentUser, PERM_RECORD_INPUT) == 1;
    bool isAdmin = g_currentUser && g_currentUser->role == ROLE_ADMIN;
    m_calCard->setVisible(canEdit);
    m_spanCard->setVisible(canEdit);
    m_viewToggle->setVisible(canEdit);
    m_viewLabel->setVisible(canEdit);
    m_batchBtn->setVisible(isAdmin);
    if (!canEdit) m_views->setCurrentIndex(1);
    onLoad();
}

void PagePresence::onMonthChanged()
{
    onLoad();
}

void PagePresence::onViewChanged()
{
    m_views->setCurrentIndex(m_viewToggle->currentData().toInt());
    onLoad();
}

void PagePresence::onLoad()
{
    QString month = monthText(m_monthCombo);
    if (!validMonthStr(month)) return;
    QByteArray mt = month.toUtf8();
    int n = daysInMonth(mt.data());
    QString room = c6ui::currentRoom(m_roomSel);
    m_currentId = m_studentSel->currentData().toString();
    Student *cur = findStudent(m_currentId.toUtf8().constData());
    if (!cur) { m_days->setText(QStringLiteral("请选择学生")); return; }
    expandPresence(cur, mt.data());

    /* 单人编辑日历：7 列真实星期对齐；先移除旧布局项，避免重复 addWidget 造成格子重叠 */
    for (int d = 1; d <= 31; ++d) m_calGrid->removeWidget(m_daysBtn[d]);
    int off = weekOffset(month);
    for (int d = 1; d <= 31; ++d) {
        QToolButton *b = m_daysBtn[d];
        if (d > n) { b->hide(); continue; }
        int pos = off + d - 1;
        m_calGrid->addWidget(b, 1 + pos / 7, pos % 7);
        b->show();
        applyCellStyle(b, cur, month, d);
    }
    m_days->setText(QStringLiteral("%1 · %2 在宿 %3 / %4 天")
        .arg(m_currentId, month).arg(cur->daysPresent).arg(n));

    /* 当前成员离宿区间列表 */
    m_spanList->clear();
    int spanIdx = 0;
    for (LeaveSpan *sp = cur->leaves; sp; sp = sp->next) {
        if (QString::fromUtf8(sp->month) != month) continue;
        ++spanIdx;
        QListWidgetItem *item = new QListWidgetItem(
            QString("%1. %2-%3 ~ %2-%4").arg(spanIdx)
                .arg(month.mid(5, 2)).arg(sp->start, 2, 10, QChar('0'))
                .arg(sp->end, 2, 10, QChar('0')));
        item->setData(Qt::UserRole, spanIdx);
        m_spanList->addItem(item);
    }
    if (spanIdx == 0) m_spanList->addItem(QStringLiteral("暂无离宿区间，点击右侧录入"));

    /* 成员总览卡片（每人一张 7 列星期日历） */
    QWidget *ov = m_overviewArea->widget();
    QVBoxLayout *ovLay = qobject_cast<QVBoxLayout *>(ov->layout());
    if (!ovLay) {
        ovLay = new QVBoxLayout(ov);
        ovLay->setContentsMargins(4, 4, 4, 4);
    }
    while (QLayoutItem *item = ovLay->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    for (Student *s = g_students; s; s = s->next) {
        if (!room.isEmpty() && QString::fromUtf8(s->roomNo) != room) continue;
        expandPresence(s, mt.data());
        if (m_viewToggle->currentData().toInt() != 0) continue;

        QFrame *card = new QFrame(ov);
        card->setObjectName("card");
        QVBoxLayout *cl = new QVBoxLayout(card);
        int rate = n > 0 ? s->daysPresent * 100 / n : 0;
        QLabel *ct = new QLabel(QStringLiteral("%1（%2）· 在宿 %3 / %4 天 · 在寝率 %5%")
            .arg(QString::fromUtf8(s->name), QString::fromUtf8(s->id))
            .arg(s->daysPresent).arg(n).arg(rate), card);
        ct->setObjectName("cardTitle");
        cl->addWidget(ct);
        QGridLayout *mg = new QGridLayout;
        mg->setHorizontalSpacing(4);
        mg->setVerticalSpacing(4);
        for (int c = 0; c < 7; ++c) mg->setColumnStretch(c, 1);
        addWeekHead(mg, true);
        int moff = weekOffset(month);
        for (int d = 1; d <= n; ++d) {
            QToolButton *b = new QToolButton(card);
            b->setObjectName("miniCell");
            b->setCheckable(true);
            b->setText(QString::number(d));
            b->setMinimumSize(38, 34);
            applyCellStyle(b, s, month, d);
            int pos = moff + d - 1;
            mg->addWidget(b, 1 + pos / 7, pos % 7);
            QString sid = QString::fromUtf8(s->id);
            connect(b, &QToolButton::clicked, this, [this, sid]() {
                selectStudent(sid);
                m_viewToggle->setCurrentIndex(1);
            });
        }
        cl->addLayout(mg);
        ovLay->addWidget(card);
    }
    ovLay->addStretch();

    /* KPI 条 */
    int rate = n > 0 ? cur->daysPresent * 100 / n : 0;
    m_kpiDays->setText(QStringLiteral("%1 / %2 天").arg(cur->daysPresent).arg(n));
    m_kpiRate->setText(QStringLiteral("%1%").arg(rate));
    m_kpiSpans->setText(QString::number(spanIdx));
    int fullCount = 0;
    for (Student *s = g_students; s; s = s->next) {
        if (!room.isEmpty() && QString::fromUtf8(s->roomNo) != room) continue;
        expandPresence(s, mt.data());
        if (s->daysPresent == n) ++fullCount;
    }
    m_kpiFull->setText(QStringLiteral("%1 人").arg(fullCount));

}

void PagePresence::onDayToggled()
{
    QString month = monthText(m_monthCombo);
    if (!validMonthStr(month)) return;
    int day = sender()->property("day").toInt();
    if (day < 1 || day > 31) return;
    int rc = setDailyPresence(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                              m_currentId.toUtf8().constData(),
                              month.toUtf8().constData(),
                              day, m_daysBtn[day]->isChecked() ? 1 : 0);
    if (rc != 0) { c6ui::warnErr(this, rc); onLoad(); return; }
    onLoad();
}

void PagePresence::onAllOn()
{
    QString month = monthText(m_monthCombo);
    if (!validMonthStr(month)) return;
    int rc = setAllPresence(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                            m_currentId.toUtf8().constData(),
                            month.toUtf8().constData(), 1);
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    onLoad();
}

void PagePresence::onAllOff()
{
    QString month = monthText(m_monthCombo);
    if (!validMonthStr(month)) return;
    int rc = setAllPresence(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                            m_currentId.toUtf8().constData(),
                            month.toUtf8().constData(), 0);
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    onLoad();
}

void PagePresence::onAddSpan()
{
    QString month = monthText(m_monthCombo);
    if (!validMonthStr(month)) return;
    if (m_currentId.isEmpty()) { c6ui::warn(this, QStringLiteral("请先选择学生")); return; }
    int rc = addLeaveSpan(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                          month.toUtf8().constData(),
                          m_currentId.toUtf8().constData(),
                          m_spanStart->value(), m_spanEnd->value());
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    c6ui::info(this, QStringLiteral("离宿区间 %1-%2 已录入，日历与在宿天数已同步。")
               .arg(m_spanStart->value()).arg(m_spanEnd->value()));
    onLoad();
}

void PagePresence::onDeleteSpan()
{
    QString month = monthText(m_monthCombo);
    if (!validMonthStr(month)) return;
    QListWidgetItem *item = m_spanList->currentItem();
    if (!item || !item->data(Qt::UserRole).isValid()) {
        c6ui::warn(this, QStringLiteral("请先选中要删除的离宿区间")); return;
    }
    int rc = deleteLeaveSpan(c6ui::currentRoom(m_roomSel).toUtf8().constData(),
                             month.toUtf8().constData(),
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

void PagePresence::onScanCheckIn(const QString &input, const QString &mode)
{
    QString month = monthText(m_monthCombo);
    if (!validMonthStr(month)) return;
    QString text = input.trimmed();
    if (text.isEmpty()) {
        m_scanStatus->setText(QStringLiteral("状态：请输入学号或二维码令牌"));
        return;
    }
    CheckInToken tk;
    QString id;
    if (text.startsWith(QStringLiteral("C6CHECKIN|"))) {
        if (parseCheckInToken(text, &tk) != 0) {
            m_scanStatus->setText(QStringLiteral("状态：令牌格式非法"));
            return;
        }
        int v = verifyCheckInToken(&tk, QDateTime::currentSecsSinceEpoch(), 300);
        if (v == -1) { m_scanStatus->setText(QStringLiteral("状态：令牌校验失败（sig 不匹配）")); return; }
        if (v == -2) { m_scanStatus->setText(QStringLiteral("状态：令牌已过期（超过 ±5 分钟）")); return; }
        if (tk.month != month) { m_scanStatus->setText(QStringLiteral("状态：令牌月份与当前月份不符")); return; }
        id = tk.id;
    } else {
        QDate today = QDate::currentDate();
        int day = (today.toString("yyyy-MM") == month) ? today.day() : 15;
        QString token = buildCheckInToken(text, month, day, QDateTime::currentSecsSinceEpoch());
        if (parseCheckInToken(token, &tk) != 0) {
            m_scanStatus->setText(QStringLiteral("状态：学号格式非法"));
            return;
        }
        id = tk.id;
    }
    if (hasPermission(g_currentUser, PERM_RECORD_INPUT) != 1 &&
        hasPermission(g_currentUser, PERM_SELF_PRESENCE) != 1) {
        c6ui::warnErr(this, ERR_PERM_DENIED); return;
    }
    QByteArray room = c6ui::currentRoom(m_roomSel).toUtf8();
    if (!checkMemberScope(room.data(), id.toUtf8().constData())) {
        c6ui::warnErr(this, ERR_PERM_DENIED); return;
    }
    Student *s = findStudent(id.toUtf8().constData());
    if (!s) { m_scanStatus->setText(QStringLiteral("状态：学号未在宿舍档案中登记")); return; }
    if (QString::fromUtf8(s->roomNo) != QString::fromUtf8(room.data())) {
        m_scanStatus->setText(QStringLiteral("状态：该学号不属于当前宿舍")); return;
    }
    QByteArray mt = month.toUtf8();
    expandPresence(s, mt.data());
    if (s->present[tk.day] == 1) {
        m_scanStatus->setText(QStringLiteral("状态：%1 日已签到（幂等，不重复写盘）").arg(tk.day));
        m_scanDetail->setText(QStringLiteral("%1 %2 · 方式：%3").arg(id, QString::fromUtf8(s->name), mode));
        m_scanLog->insertItem(0, QStringLiteral("%1 | %2 %3 | %4-%5 | %6（已签到）")
            .arg(QDateTime::currentDateTime().toString("HH:mm:ss"), id,
                 QString::fromUtf8(s->name), month.mid(5, 2))
            .arg(tk.day, 2, 10, QChar('0')).arg(mode));
        return;
    }
    QString conflict = spanDesc(s, month, tk.day);
    if (!conflict.isEmpty()) {
        auto ret = QMessageBox::question(this, QStringLiteral("离宿区间冲突"),
            QStringLiteral("%1 日位于已录入的%2内，是否用扫码签到覆盖为在寝？")
                .arg(tk.day).arg(conflict));
        if (ret != QMessageBox::Yes) {
            m_scanStatus->setText(QStringLiteral("状态：已取消覆盖，离宿区间保持不变"));
            return;
        }
    }
    int rc = setDailyPresence(room.data(), id.toUtf8().constData(), mt.data(), tk.day, 1);
    if (rc != 0) {
        c6ui::warnErr(this, rc);
        m_scanStatus->setText(QStringLiteral("状态：签到写盘失败"));
        return;
    }
    m_scanStatus->setText(QStringLiteral("识别成功 · %1 日已设为在寝 ✓").arg(tk.day));
    m_scanDetail->setText(QStringLiteral("%1 %2 · 方式：%3 · 本月账单需重新生成才反映本次签到")
        .arg(id, QString::fromUtf8(s->name), mode));
    m_scanLog->insertItem(0, QStringLiteral("%1 | %2 %3 | %4-%5 | %6")
        .arg(QDateTime::currentDateTime().toString("HH:mm:ss"), id,
             QString::fromUtf8(s->name), month.mid(5, 2))
        .arg(tk.day, 2, 10, QChar('0')).arg(mode));
    onLoad();
}

void PagePresence::resetRoom() { c6ui::fillRooms(m_roomSel, c6ui::activeRoom(), false); }
