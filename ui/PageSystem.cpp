#include "pages.h"
#include <QIcon>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
#include <QUrl>
#include <QVBoxLayout>
#include <cmath>
#include "store.h"

PageSystem::PageSystem(QWidget *parent) : C6Page(parent)
{
    QVBoxLayout *lay = new QVBoxLayout(this);
    QLabel *title = new QLabel(QStringLiteral("数据备份、恢复、体检与切换宿舍"), this);
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    QLabel *desc = new QLabel(QStringLiteral(
        "每次关键修改自动双写 7 个 CSV 主文件与 backup/ 下 7 个 txt 备份；可从 txt 备份恢复并覆盖 CSV，恢复前需二次确认。"), this);
    desc->setObjectName("hint");
    desc->setWordWrap(true);
    lay->addWidget(desc);

    QHBoxLayout *bl = new QHBoxLayout;
    QPushButton *backup = new QPushButton(QStringLiteral("立即备份到 txt"), this);
        backup->setIcon(QIcon(":/icons/act_archive_green.svg"));
        backup->setIconSize(QSize(16, 16));
    backup->setObjectName("primaryBtn");
    QPushButton *restore = new QPushButton(QStringLiteral("从 txt 备份恢复"), this);
        restore->setIcon(QIcon(":/icons/act_rollback_pink.svg"));
        restore->setIconSize(QSize(16, 16));
    restore->setObjectName("dangerBtn");
    QPushButton *openData = new QPushButton(QStringLiteral("打开 data 目录"), this);
        openData->setIcon(QIcon(":/icons/act_folder_cyan.svg"));
        openData->setIconSize(QSize(16, 16));
    QPushButton *openBak = new QPushButton(QStringLiteral("打开备份目录"), this);
        openBak->setIcon(QIcon(":/icons/act_folder_cyan.svg"));
        openBak->setIconSize(QSize(16, 16));
    bl->addWidget(backup); bl->addWidget(restore);
    bl->addWidget(openData); bl->addWidget(openBak); bl->addStretch();
    lay->addLayout(bl);
    connect(openData, &QPushButton::clicked, this, [this]() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QDir::current().filePath("data")));
    });
    connect(openBak, &QPushButton::clicked, this, [this]() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QDir::current().filePath("data/backup")));
    });

    QHBoxLayout *dl = new QHBoxLayout;
    QPushButton *demo = new QPushButton(QStringLiteral("载入基准演示数据"), this);
        demo->setIcon(QIcon(":/icons/act_demo_green.svg"));
        demo->setIconSize(QSize(16, 16));
    demo->setObjectName("successBtn");
    QPushButton *check = new QPushButton(QStringLiteral("数据体检"), this);
        check->setIcon(QIcon(":/icons/act_health_cyan.svg"));
        check->setIconSize(QSize(16, 16));
    check->setObjectName("primaryBtn");
    dl->addWidget(demo); dl->addWidget(check); dl->addStretch();
    lay->addLayout(dl);

    QHBoxLayout *rl = new QHBoxLayout;
    m_roomSel = new QComboBox(this);
    QPushButton *sw = new QPushButton(QStringLiteral("切换当前宿舍"), this);
        sw->setIcon(QIcon(":/icons/act_switch_cyan.svg"));
        sw->setIconSize(QSize(16, 16));
    sw->setObjectName("primaryBtn");
    rl->addWidget(new QLabel("选择宿舍")); rl->addWidget(m_roomSel); rl->addWidget(sw); rl->addStretch();
    lay->addLayout(rl);

    m_status = new QLabel(this);
    m_status->setObjectName("hint");
    m_status->setWordWrap(true);
    lay->addWidget(m_status);
    lay->addStretch();

    connect(backup, &QPushButton::clicked, this, &PageSystem::onBackup);
    connect(restore, &QPushButton::clicked, this, &PageSystem::onRestore);
    connect(sw, &QPushButton::clicked, this, &PageSystem::onSwitchRoom);
    connect(demo, &QPushButton::clicked, this, &PageSystem::onDemo);
    connect(check, &QPushButton::clicked, this, &PageSystem::onCheckData);
}

void PageSystem::refresh()
{
    c6ui::fillRooms(m_roomSel, c6ui::activeRoom());
    m_status->setText(QStringLiteral("当前宿舍：%1    数据目录：%2")
        .arg(c6ui::activeRoom(), QString::fromUtf8(g_dataDir)));
}

void PageSystem::onBackup()
{
    int rc = backupAllToTxt(g_dataDir);
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    m_status->setText(QStringLiteral("已立即备份全部数据到 data/backup/。"));
    c6ui::info(this, m_status->text());
}

void PageSystem::onRestore()
{
    auto ret = QMessageBox::question(this, QStringLiteral("二次确认"),
        QStringLiteral("确定用 txt 备份覆盖内存数据与 CSV 主文件？此操作不可撤销。"));
    if (ret != QMessageBox::Yes) return;
    int rc = restoreAllFromTxt(g_dataDir);
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    m_status->setText(QStringLiteral("已从 txt 备份恢复，并同步覆盖 CSV 主文件。"));
    c6ui::info(this, m_status->text());
    refresh();
    emit globalDataChanged();
}

void PageSystem::onSwitchRoom()
{
    QString room = c6ui::currentRoom(m_roomSel);
    if (findRoom(room.toUtf8().constData()) == nullptr) {
        c6ui::warn(this, QStringLiteral("宿舍 %1 不存在。").arg(room));
        return;
    }
    snprintf(g_activeRoomNo, sizeof(g_activeRoomNo), "%s", room.toUtf8().constData());
    m_status->setText(QStringLiteral("当前宿舍已切换为 %1，所有页面已同步。").arg(room));
    c6ui::info(this, m_status->text());
    refresh();
    emit globalDataChanged();
}

/* E-02 一键演示：按基准口径生成 C601 2026-12 账单（11200 分） */
void PageSystem::onDemo()
{
    if (hasPermission(g_currentUser, PERM_BILL_GENERATE) != 1) {
        c6ui::warnErr(this, ERR_PERM_DENIED); return;
    }
    Room *rm = findRoom("C601");
    if (!rm || std::fabs(rm->waterPrice - 5.0) > 1e-6 ||
        std::fabs(rm->elecPrice - 0.6) > 1e-6 || std::fabs(rm->publicRatio - 0.5) > 1e-6) {
        c6ui::warn(this, QStringLiteral("基准演示要求 C601 参数为：水价 5.00、电价 0.60、公共占比 0.50。"));
        return;
    }
    int rc = generateBills("C601", "2026-12");
    if (rc != 0) { c6ui::warnErr(this, rc); return; }
    BillOut out[16];
    int n = queryBillsByMonth("C601", "2026-12", out, 16);
    long long sum = 0;
    QStringList detail;
    for (int i = 0; i < n; ++i) {
        sum += out[i].totalCents;
        detail << QStringLiteral("%1 %2").arg(QString::fromUtf8(out[i].name))
                   .arg(out[i].totalCents);
    }
    m_status->setText(QStringLiteral("基准演示已生成：C601 2026-12 合计 %1 分（期望 11200 分）").arg(sum));
    c6ui::info(this, QStringLiteral("基准演示完成（单位：分）：\n%1\n合计 %2 分（期望 3604 / 3199 / 0 / 4397，合计 11200 分）")
               .arg(detail.join("  |  ")).arg(sum));
}

/* E-03 数据体检：只检测不修改数据 */
void PageSystem::onCheckData()
{
    QStringList issues;
    for (Reading *r = g_readings; r; r = r->next) {
        if (r->wPrev < 0 || r->wCurr < r->wPrev || r->ePrev < 0 || r->eCurr < r->ePrev)
            issues << QStringLiteral("读数倒挂：%1 %2").arg(QString::fromUtf8(r->roomNo),
                                                        QString::fromUtf8(r->month));
        for (Reading *q = r->next; q; q = q->next) {
            if (strcmp(r->roomNo, q->roomNo) == 0 && strcmp(r->month, q->month) == 0)
                issues << QStringLiteral("重复抄表主键：%1 %2").arg(QString::fromUtf8(r->roomNo),
                                                            QString::fromUtf8(r->month));
        }
    }
    for (Student *s = g_students; s; s = s->next) {
        if (!findRoom(s->roomNo))
            issues << QStringLiteral("孤儿学生：%1 所属宿舍 %2 不存在").arg(
                QString::fromUtf8(s->id), QString::fromUtf8(s->roomNo));
    }
    for (Bill *b = g_bills; b; b = b->next) {
        if (!findRoom(b->roomNo) || !findStudent(b->id))
            issues << QStringLiteral("孤儿账单：%1 %2 %3").arg(QString::fromUtf8(b->roomNo),
                QString::fromUtf8(b->month), QString::fromUtf8(b->id));
        if (b->waterCents + b->publicElecCents + b->privateElecCents != b->totalCents)
            issues << QStringLiteral("账单不守恒：%1 %2 %3").arg(QString::fromUtf8(b->roomNo),
                QString::fromUtf8(b->month), QString::fromUtf8(b->id));
        for (Bill *q = b->next; q; q = q->next) {
            if (strcmp(b->roomNo, q->roomNo) == 0 && strcmp(b->month, q->month) == 0 &&
                strcmp(b->id, q->id) == 0)
                issues << QStringLiteral("重复账单主键：%1 %2 %3").arg(QString::fromUtf8(b->roomNo),
                    QString::fromUtf8(b->month), QString::fromUtf8(b->id));
        }
    }
    QString report = QStringLiteral("数据体检报告（只检测，不修改数据）\n检查项：重复主键、孤儿记录、读数倒挂、账单守恒\n\n");
    report += issues.isEmpty() ? QStringLiteral("结果：全部通过，未发现问题。\n")
                               : (QStringLiteral("发现 %1 项异常：\n").arg(issues.size()) +
                                  issues.join("\n") + "\n");
    QFile f("data_check_report.txt");
    if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        f.write(QByteArray("\xEF\xBB\xBF"));
        f.write(report.toUtf8());
        f.close();
    }
    m_status->setText(issues.isEmpty() ? QStringLiteral("数据体检通过，报告已写入 data_check_report.txt。")
        : QStringLiteral("数据体检发现 %1 项异常，详见 data_check_report.txt。").arg(issues.size()));
    c6ui::info(this, report.size() > 1400 ? report.left(1400) + QStringLiteral("\n\n完整报告见 data_check_report.txt")
                                           : report);
}

void PageSystem::resetRoom() { c6ui::fillRooms(m_roomSel, c6ui::activeRoom(), false); }
