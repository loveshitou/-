#include "report.h"
#include "auth.h"
#include <stdlib.h>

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
    fprintf(fp, "\xEF\xBB\xBF");   /* UTF-8 BOM，Excel 直接打开中文不乱码 */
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
    memset(out, 0, sizeof(*out));   /* 修复：调用方未初始化时不再累加脏值 */
    for (b = g_bills; b != NULL; b = b->next) {
        if (strcmp(b->roomNo, roomNo) != 0 || strcmp(b->month, month) != 0) continue;
        ++count;
        out->totalWaterCents += b->waterCents;
        out->totalElecCents += b->publicElecCents + b->privateElecCents;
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

static int cmpMonthStr(const void *a, const void *b)
{
    return strcmp((const char *)a, (const char *)b);
}

/* 近 N 个月趋势：逐月汇总水费/公共电费/个人电器电费/总额，供折线图直接消费 */
int collectMonthlyTrend(const char *roomNo, char months[][C6_MAX_MONTH],
                        long long waterCents[], long long pubCents[],
                        long long priCents[], long long totalCents[], int maxCount)
{
    char all[128][C6_MAX_MONTH];
    int nAll = 0, i, n, start;
    const Reading *r;
    const Bill *b;

    if (!hasPermission(g_currentUser, PERM_VIEW_ALL) &&
        !hasPermission(g_currentUser, PERM_VIEW_OWN)) return ERR_PERM_DENIED;
    if (!checkMemberScope(roomNo, NULL)) return ERR_PERM_DENIED;
    if (roomNo == NULL || months == NULL || waterCents == NULL || pubCents == NULL ||
        priCents == NULL || totalCents == NULL || maxCount < 1) return -1;

    for (r = g_readings; r != NULL; r = r->next) {
        if (strcmp(r->roomNo, roomNo) != 0 || r->month[0] == '\0') continue;
        for (i = 0; i < nAll; ++i) if (strcmp(all[i], r->month) == 0) break;
        if (i == nAll && nAll < 128) snprintf(all[nAll++], C6_MAX_MONTH, "%s", r->month);
    }
    for (b = g_bills; b != NULL; b = b->next) {
        if (strcmp(b->roomNo, roomNo) != 0 || b->month[0] == '\0') continue;
        for (i = 0; i < nAll; ++i) if (strcmp(all[i], b->month) == 0) break;
        if (i == nAll && nAll < 128) snprintf(all[nAll++], C6_MAX_MONTH, "%s", b->month);
    }
    if (nAll == 0) return 0;
    qsort(all, (size_t)nAll, C6_MAX_MONTH, cmpMonthStr);
    start = nAll > maxCount ? nAll - maxCount : 0;
    n = nAll - start;
    for (i = 0; i < n; ++i) {
        snprintf(months[i], C6_MAX_MONTH, "%s", all[start + i]);
        waterCents[i] = 0; pubCents[i] = 0; priCents[i] = 0; totalCents[i] = 0;
        for (b = g_bills; b != NULL; b = b->next) {
            if (strcmp(b->roomNo, roomNo) != 0 || strcmp(b->month, months[i]) != 0) continue;
            waterCents[i] += b->waterCents;
            pubCents[i] += b->publicElecCents;
            priCents[i] += b->privateElecCents;
            totalCents[i] += b->totalCents;
        }
    }
    return n;
}

/* 指定月份各宿舍横向对比：宿舍维度汇总，供横向柱状图直接消费 */
int collectRoomSummary(const char *month, RoomSummaryOut *out, int maxCount)
{
    Room *rooms[C6_MAX_ROOM];
    const Bill *b;
    const Student *s;
    int rn, count = 0, i;

    if (!hasPermission(g_currentUser, PERM_VIEW_ALL) &&
        !hasPermission(g_currentUser, PERM_VIEW_OWN)) return ERR_PERM_DENIED;
    if (month == NULL || out == NULL || maxCount < 1) return -1;
    rn = listRooms(rooms, C6_MAX_ROOM);
    if (rn < 0) return -1;
    for (i = 0; i < rn && count < maxCount; ++i) {
        RoomSummaryOut *o = &out[count];
        memset(o, 0, sizeof(*o));
        snprintf(o->roomNo, sizeof(o->roomNo), "%s", rooms[i]->roomNo);
        snprintf(o->building, sizeof(o->building), "%s", rooms[i]->building);
        for (s = g_students; s != NULL; s = s->next)
            if (strcmp(s->roomNo, rooms[i]->roomNo) == 0) ++o->memberCount;
        for (b = g_bills; b != NULL; b = b->next) {
            if (strcmp(b->roomNo, rooms[i]->roomNo) != 0 || strcmp(b->month, month) != 0) continue;
            o->waterCents += b->waterCents;
            o->elecCents += b->publicElecCents + b->privateElecCents;
            o->totalCents += b->totalCents;
            if (b->paid) o->paidCents += b->totalCents;
        }
        ++count;
    }
    return count;
}
