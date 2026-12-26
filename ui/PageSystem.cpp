#include "pages.h"
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QDesktopServices>
#include <QDir>
#include <QMessageBox>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>
#include "store.h"

PageSystem::PageSystem(QWidget *parent) : C6Page(parent)
{
    QVBoxLayout *lay = new QVBoxLayout(this);
    QLabel *title = new QLabel(QStringLiteral("数据备份、恢复与切换宿舍"), this);
    title->setObjectName("pageTitle");
    lay->addWidget(title);

    QLabel *desc = new QLabel(QStringLiteral(
        "每次关键修改自动双写 7 个 CSV 主文件与 backup/ 下 7 个 txt 备份；可从 txt 备份恢复并覆盖 CSV，恢复前需二次确认。"), this);
    desc->setObjectName("hint");
    desc->setWordWrap(true);
    lay->addWidget(desc);

    QHBoxLayout *bl = new QHBoxLayout;
    QPushButton *backup = new QPushButton(QStringLiteral("立即备份到 txt"), this);
    backup->setObjectName("primaryBtn");
    QPushButton *restore = new QPushButton(QStringLiteral("从 txt 备份恢复"), this);
    restore->setObjectName("dangerBtn");
    bl->addWidget(backup); bl->addWidget(restore);
    QPushButton *openData = new QPushButton(QStringLiteral("打开 data 目录"), this);
    QPushButton *openBak = new QPushButton(QStringLiteral("打开备份目录"), this);
    bl->addWidget(openData); bl->addWidget(openBak); bl->addStretch();
    lay->addLayout(bl);
    connect(openData, &QPushButton::clicked, this, [this]() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QDir::current().filePath("data")));
    });
    connect(openBak, &QPushButton::clicked, this, [this]() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QDir::current().filePath("data/backup")));
    });

    QHBoxLayout *rl = new QHBoxLayout;
    m_roomSel = new QComboBox(this);
    QPushButton *sw = new QPushButton(QStringLiteral("切换当前宿舍"), this);
    sw->setObjectName("primaryBtn");
    rl->addWidget(new QLabel("选择宿舍")); rl->addWidget(m_roomSel); rl->addWidget(sw); rl->addStretch();
    lay->addLayout(rl);

    m_status = new QLabel(this);
    m_status->setObjectName("hint");
    lay->addWidget(m_status);
    lay->addStretch();

    connect(backup, &QPushButton::clicked, this, &PageSystem::onBackup);
    connect(restore, &QPushButton::clicked, this, &PageSystem::onRestore);
    connect(sw, &QPushButton::clicked, this, &PageSystem::onSwitchRoom);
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
}

void PageSystem::resetRoom() { c6ui::fillRooms(m_roomSel, c6ui::activeRoom(), false); }
