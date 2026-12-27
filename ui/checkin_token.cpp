#include "checkin_token.h"
#include <QLocale>
#include <QStringList>

static int tokenSignature(const QString &id, const QString &month, int day, qint64 ts)
{
    QString payload = QStringLiteral("%1|%2|%3|%4")
        .arg(id, month).arg(day).arg(ts);
    QByteArray bytes = payload.toUtf8();
    unsigned int h = 2166136261u; /* FNV-1a 32 位教学级校验 */
    for (int i = 0; i < bytes.size(); ++i) {
        h ^= (unsigned char)bytes.at(i);
        h *= 16777619u;
    }
    return (int)(h % 10000u);
}

QString buildCheckInToken(const QString &id, const QString &month, int day, qint64 nowSec)
{
    int sig = tokenSignature(id, month, day, nowSec);
    return QStringLiteral("C6CHECKIN|id=%1|month=%2|day=%3|ts=%4|sig=%5")
        .arg(id, month).arg(day).arg(nowSec)
        .arg(sig, 4, 10, QChar('0'));
}

int parseCheckInToken(const QString &text, CheckInToken *out)
{
    if (out == nullptr || !text.startsWith(QStringLiteral("C6CHECKIN|"))) return -1;
    QStringList parts = text.split('|');
    if (parts.size() != 6) return -1;
    QString id, month, day, ts, sig;
    for (int i = 1; i < parts.size(); ++i) {
        int eq = parts[i].indexOf('=');
        if (eq <= 0) return -1;
        QString k = parts[i].left(eq), v = parts[i].mid(eq + 1);
        if (k == "id") id = v;
        else if (k == "month") month = v;
        else if (k == "day") day = v;
        else if (k == "ts") ts = v;
        else if (k == "sig") sig = v;
        else return -1;
    }
    if (id.isEmpty() || month.isEmpty() || day.isEmpty() || ts.isEmpty() || sig.isEmpty()) return -1;
    bool ok = false;
    int d = day.toInt(&ok);
    if (!ok || d < 1 || d > 31) return -1;
    qint64 t = ts.toLongLong(&ok);
    if (!ok || t <= 0) return -1;
    int s = sig.toInt(&ok);
    if (!ok || s < 0 || s > 9999) return -1;
    out->id = id;
    out->month = month;
    out->day = d;
    out->ts = t;
    out->sig = s;
    return 0;
}

int verifyCheckInToken(const CheckInToken *t, qint64 nowSec, int toleranceSec)
{
    if (t == nullptr) return -1;
    if (t->sig != tokenSignature(t->id, t->month, t->day, t->ts)) return -1;
    qint64 diff = nowSec - t->ts;
    if (diff < 0) diff = -diff;
    if (diff > toleranceSec) return -2;
    return 0;
}
