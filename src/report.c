#include "report.h"
#include "auth.h"

static void billToOut(const Bill *b, BillOut *out)
{
    snprintf(out->roomNo, sizeof(out->roomNo), "%s", b->roomNo);
    snprintf(out->month, sizeof(out->month), "%s", b->month);
    snprintf(out->id, sizeof(out->id), "%s", b->id);
    snprintf(out->name, sizeof(out->name), "%s", b->name);
    out->daysPresent = b->daysPresent;
    out->waterCents = b->waterCents;
    out->publicElecCents = b->publicElecCents;
    out->privateElecCents = b->privateElecCents;
    out->totalCents = b->totalCents;
    out->paid = b->paid;
    snprintf(out->paidTime, sizeof(out->paidTime), "%s", b->paidTime);
}

int queryBillsByMonth(const char *roomNo, const char *month, BillOut *out, int maxCount)
{
    const Bill *b;
    int count = 0;
    if (!hasPermission(g_currentUser, PERM_VIEW_ALL) &&
        !hasPermission(g_currentUser, PERM_VIEW_OWN)) return ERR_PERM_DENIED;
    if (!checkMemberScope(roomNo, NULL)) return ERR_PERM_DENIED;
    if (roomNo == NULL || month == NULL || out == NULL || maxCount < 1) return -1;
    for (b = g_bills; b != NULL; b = b->next) {
        if (strcmp(b->roomNo, roomNo) != 0 || strcmp(b->month, month) != 0) continue;
        if (count >= maxCount) return -1;
        billToOut(b, &out[count++]);
    }
    return count;
}

int queryBillsByStudent(const char *id, BillOut *out, int maxCount)
{
    const Bill *b;
    int count = 0;
    if (g_currentUser == NULL) return ERR_PERM_DENIED;
    if (g_currentUser->role == ROLE_MEMBER && strcmp(g_currentUser->username, id) != 0) {
        return ERR_PERM_DENIED;
    }
    if (!hasPermission(g_currentUser, PERM_VIEW_OWN)) return ERR_PERM_DENIED;
    if (id == NULL || out == NULL || maxCount < 1) return -1;
    for (b = g_bills; b != NULL; b = b->next) {
        if (strcmp(b->id, id) != 0) continue;
        if (count >= maxCount) return -1;
        billToOut(b, &out[count++]);
    }
    return count;
}

int exportMonthReport(const char *roomNo, const char *month, const char *outPath)
{
    Room *rm;
    const Bill *b;
    FILE *fp;
    long long sumW = 0, sumP = 0, sumR = 0, sumT = 0, paidCents = 0;
    int count = 0, paidCount = 0;
    char sw[32], sp[32], sr[32], st[32], spaid[32];

    if (!hasPermission(g_currentUser, PERM_BILL_GENERATE) || !checkMemberScope(roomNo, NULL)) {
        return ERR_PERM_DENIED;
    }
    if (roomNo == NULL || month == NULL || outPath == NULL || outPath[0] == '\0') return -2;
    rm = findRoom(roomNo);
    if (rm == NULL) return -1;
    for (b = g_bills; b != NULL; b = b->next) {
        if (strcmp(b->roomNo, roomNo) == 0 && strcmp(b->month, month) == 0) ++count;
    }
    if (count == 0) return -1;
    fp = fopen(outPath, "w");
    if (fp == NULL) return -2;
    fprintf(fp, "C6 宿舍水电费月度报表\n");
    fprintf(fp, "============================================================\n");
    fprintf(fp, "宿舍：%s（%s）    月份：%s\n", rm->roomNo, rm->building, month);
    fprintf(fp, "水单价：%.2f 元/吨    电单价：%.2f 元/度    公共占比：%.2f\n",
            rm->waterPrice, rm->elecPrice, rm->publicRatio);
    fprintf(fp, "分摊模型：总表加权估算（水费/公共电费按在宿天数，个人电器电费按在宿天数×功率×日均小时）\n");
    fprintf(fp, "------------------------------------------------------------\n");
    fprintf(fp, "%-10s %-10s %6s %10s %10s %12s %10s %6s %18s\n",
            "学号", "姓名", "在宿天数", "水费", "公共电费", "个人电器电费", "合计", "缴费", "缴费时间");
    for (b = g_bills; b != NULL; b = b->next) {
        if (strcmp(b->roomNo, roomNo) != 0 || strcmp(b->month, month) != 0) continue;
        formatMoney(b->waterCents, sw, sizeof(sw));
        formatMoney(b->publicElecCents, sp, sizeof(sp));
        formatMoney(b->privateElecCents, sr, sizeof(sr));
        formatMoney(b->totalCents, st, sizeof(st));
        fprintf(fp, "%-10s %-10s %6d %10s %10s %12s %10s %6s %18s\n",
                b->id, b->name, b->daysPresent, sw, sp, sr, st,
                b->paid ? "已缴" : "未缴", b->paidTime);
        sumW += b->waterCents;
        sumP += b->publicElecCents;
        sumR += b->privateElecCents;
        sumT += b->totalCents;
        if (b->paid) { ++paidCount; paidCents += b->totalCents; }
    }
    formatMoney(sumW, sw, sizeof(sw));
    formatMoney(sumP, sp, sizeof(sp));
    formatMoney(sumR, sr, sizeof(sr));
    formatMoney(sumT, st, sizeof(st));
    formatMoney(paidCents, spaid, sizeof(spaid));
    fprintf(fp, "------------------------------------------------------------\n");
    fprintf(fp, "%-28s %10s %10s %12s %10s\n", "合计", sw, sp, sr, st);
    fprintf(fp, "总账核对：水费 %lld 分 + 电费 %lld 分 = %lld 分\n", sumW, sumP + sumR, sumT);
    fprintf(fp, "缴费进度：%d/%d 人已缴，已缴 %s\n", paidCount, count, spaid);
    fprintf(fp, "说明：金额采用整数「分」与最大余数法分摊，逐池守恒、每人尾差 < 1 分。\n");
    {
        int err = ferror(fp);
        if (fclose(fp) != 0 || err) return -2;
    }
    return 0;
}

int listRooms(Room *out[], int maxCount)
{
    Room *rm;
    int count = 0;
    if (out == NULL || maxCount < 1) return -1;
    if (g_currentUser != NULL && g_currentUser->role == ROLE_MEMBER) {
        rm = findRoom(g_currentUser->roomNo);
        if (rm != NULL) {
            if (count >= maxCount) return -1;
            out[count++] = rm;
        }
        return count;
    }
    for (rm = g_rooms; rm != NULL; rm = rm->next) {
        if (count >= maxCount) return -1;
        out[count++] = rm;
    }
    return count;
}

int collectStats(const char *roomNo, const char *month, StatsOut *out)
{
    const Bill *b;
    const Reading *r;
    const Room *rm;
    int count = 0, readingCount = 0, roomCount = 0;
    if (!hasPermission(g_currentUser, PERM_VIEW_ALL) &&
        !hasPermission(g_currentUser, PERM_VIEW_OWN)) return -2;
    if (!checkMemberScope(roomNo, NULL)) return -2;
    if (roomNo == NULL || month == NULL || out == NULL) return -1;
    for (b = g_bills; b != NULL; b = b->next) {
        if (strcmp(b->roomNo, roomNo) != 0 || strcmp(b->month, month) != 0) continue;
        ++count;
        out->totalWaterCents += b->waterCents;
        out->totalElecCents += (double)(b->publicElecCents + b->privateElecCents);
        if (b->paid) {
            ++out->payerCount;
            out->paidCents += b->totalCents;
        } else {
            ++out->unpaidCount;
            out->unpaidCents += b->totalCents;
        }
    }
    if (count == 0) return -1;
    for (r = g_readings; r != NULL; r = r->next) ++readingCount;
    for (rm = g_rooms; rm != NULL; rm = rm->next) ++roomCount;
    out->readingCount = readingCount;
    out->roomCount = roomCount;
    return 0;
}
