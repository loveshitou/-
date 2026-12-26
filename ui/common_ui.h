#ifndef C6_UI_COMMON_H
#define C6_UI_COMMON_H

#include <QComboBox>
#include <QSignalBlocker>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QString>
#include <QTableWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>
#include "common.h"
#include "auth.h"
#include "profile.h"
#include "record.h"
#include "billing.h"
#include "report.h"
#include "store.h"

namespace c6ui {

inline QString money(long long cents)
{
    return QString::number(cents / 100) + "." +
           QString::number(cents % 100).rightJustified(2, '0');
}

inline QString yuan(double cents)
{
    return QString::number(cents / 100.0, 'f', 2);
}

inline QString roleName(int role)
{
    if (role == ROLE_ADMIN) return QStringLiteral("管理员");
    if (role == ROLE_MEMBER) return QStringLiteral("宿舍成员");
    if (role == ROLE_MAINTAINER) return QStringLiteral("系统维护者");
    return QStringLiteral("未知角色");
}

inline QString errText(int rc)
{
    char buf[128];
    if (rc == ERR_PERM_DENIED && getPermissionErrorText(rc, buf, (int)sizeof(buf)) == 0) {
        return QString::fromUtf8(buf);
    }
    switch (rc) {
    case -1: return QStringLiteral("操作失败：记录不存在、月份非法或数据缺失");
    case -2: return QStringLiteral("操作失败：参数非法、记录重复或宿舍内仍有数据");
    case -3: return QStringLiteral("操作失败：前置数据不足或全员在宿天数为 0");
    case -4: return QStringLiteral("操作失败：写盘失败，请检查 data 目录权限");
    case -5: return QStringLiteral("操作失败：角色或绑定宿舍无效");
    case -6: return QStringLiteral("操作失败：内存不足或写盘失败");
    default: return QStringLiteral("操作失败（错误码 %1）").arg(rc);
    }
}

inline void warn(QWidget *parent, const QString &msg)
{
    QMessageBox::warning(parent, QStringLiteral("提示"), msg);
}

inline void warnErr(QWidget *parent, int rc)
{
    warn(parent, errText(rc));
}

inline void info(QWidget *parent, const QString &msg)
{
    QMessageBox::information(parent, QStringLiteral("提示"), msg);
}

/* 填充宿舍下拉框；成员固定仅显示本宿舍 */
inline int fillRooms(QComboBox *cb, const QString &current = QString(), bool keepCurrent = true)
{
    QSignalBlocker blocker(cb); /* 防止 clear/addItem 触发 currentIndexChanged 造成递归刷新 */
    QString keep = keepCurrent ? cb->currentData().toString() : QString();
    QString target = keep.isEmpty() ? current : keep;
    cb->clear();
    Room *rooms[C6_MAX_ROOM];
    int n = listRooms(rooms, C6_MAX_ROOM);
    if (n < 0) return 0;
    for (int i = 0; i < n; ++i) {
        cb->addItem(QString::fromUtf8(rooms[i]->roomNo) + " (" +
                    QString::fromUtf8(rooms[i]->building) + ")",
                    QString::fromUtf8(rooms[i]->roomNo));
    }
    if (!target.isEmpty()) {
        int idx = cb->findData(target);
        if (idx >= 0) cb->setCurrentIndex(idx);
    }
    return n;
}

inline QString currentRoom(QComboBox *cb)
{
    return cb->currentData().toString();
}

inline bool isAdminSide()
{
    return hasPermission(g_currentUser, PERM_ROOM_MANAGE) == 1;
}

inline bool isMember()
{
    return g_currentUser && g_currentUser->role == ROLE_MEMBER;
}

inline QString activeRoom()
{
    return QString::fromUtf8(g_activeRoomNo);
}

/* 统一月份格式校验（复用业务层 isValidMonth） */
inline bool validMonthInput(QLineEdit *edit, QWidget *parent)
{
    QByteArray m = edit->text().trimmed().toUtf8();
    if (isValidMonth(m.data())) return true;
    warn(parent, QStringLiteral("月份格式非法：应为 YYYY-MM 且月份在 01~12 之间（如 2026-12）。"));
    edit->setFocus();
    return false;
}

inline QString latestMonth()
{
    QString m;
    for (Reading *r = g_readings; r; r = r->next) {
        QString cur = QString::fromUtf8(r->month);
        if (cur > m) m = cur;
    }
    return m.isEmpty() ? QStringLiteral("2026-12") : m;
}

} // namespace c6ui

#endif
