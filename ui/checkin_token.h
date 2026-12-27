#ifndef C6_UI_CHECKIN_TOKEN_H
#define C6_UI_CHECKIN_TOKEN_H

#include <QString>

/* 教学级扫码签到令牌（非密码学签名）：
   C6CHECKIN|id=<学号>|month=<YYYY-MM>|day=<DD>|ts=<Unix时间戳>|sig=<4位校验> */

struct CheckInToken {
    QString id;
    QString month;
    int day;
    qint64 ts;
    int sig;
};

/* 返回 0 成功 / -1 格式非法 */
int parseCheckInToken(const QString &text, CheckInToken *out);

/* 教学级 FNV-1a 校验 + 有效期（默认 ±300 秒）
   返回 0 成功 / -1 签名错误 / -2 过期 */
int verifyCheckInToken(const CheckInToken *t, qint64 nowSec, int toleranceSec = 300);

/* 构造签到令牌（供模拟扫码、手动签到与测试生成） */
QString buildCheckInToken(const QString &id, const QString &month, int day, qint64 nowSec);

#endif
