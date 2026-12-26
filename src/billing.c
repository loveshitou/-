#include "billing.h"
#include "auth.h"
#include "record.h"
#include "store.h"
#include <time.h>

int cmpRemainder(const void *a, const void *b)
{
    const Remainder *x = (const Remainder *)a;
    const Remainder *y = (const Remainder *)b;
    if (x->frac > y->frac) return -1;  /* 精确整数余数降序，同余数按成员下标升序，结果可复现 */
    if (x->frac < y->frac) return 1;
    return x->idx - y->idx;
}

int allocateByLargestRemainder(long long total, const long long weights[], int n, long long out[])
{
    long long sum = 0, used = 0, rest;
    int i;
    Remainder r[C6_MAX_MEMBERS];
    if (out != NULL && n > 0) {
        for (i = 0; i < n; ++i) out[i] = 0;
    }
    if (n < 1 || n > C6_MAX_MEMBERS || total < 0 || weights == NULL || out == NULL) return 0;
    for (i = 0; i < n; ++i) {
        if (weights[i] < 0) return 0;
        sum += weights[i];
    }
    if (sum == 0) return 0;
    for (i = 0; i < n; ++i) {
        long long base, frac;
#if defined(__SIZEOF_INT128__)
        __int128 prod = (__int128)total * (__int128)weights[i];
        base = (long long)(prod / sum);
        frac = (long long)(prod - (__int128)base * sum);
#else
        long double q = ((long double)total * (long double)weights[i]) / (long double)sum;
        base = (long long)q;
        frac = (long long)(((long double)total * (long double)weights[i]) - (long double)base * sum);
        if (frac < 0) frac = 0;
#endif
        out[i] = base;
        r[i].idx = i;
        r[i].frac = frac;
        used += base;
    }
    rest = total - used;
    if (rest < 0) rest = 0;
    if (rest > n) rest = n;
    qsort(r, (size_t)n, sizeof(Remainder), cmpRemainder);
    for (i = 0; i < rest; ++i) out[r[i].idx] += 1;
    return 1;
}

static void freeBillList(Bill *b)
{
    while (b != NULL) {
        Bill *next = b->next;
        free(b);
        b = next;
    }
}

/* 克隆不属于 (roomNo, month) 的账单，保证多宿舍互不干扰 */
static int cloneOtherBills(const Bill *src, const char *roomNo, const char *month, Bill **headOut)
{
    Bill *head = NULL, **tail = &head;
    const Bill *b;
    for (b = src; b != NULL; b = b->next) {
        Bill *copy;
        if (strcmp(b->roomNo, roomNo) == 0 && strcmp(b->month, month) == 0) continue;
        copy = (Bill *)malloc(sizeof(Bill));
        if (copy == NULL) { freeBillList(head); return -1; }
        *copy = *b;
        copy->next = NULL;
        *tail = copy;
        tail = &copy->next;
    }
    *headOut = head;
    return 0;
}

static void inheritPaidFlag(Bill *fresh, const Bill *old,
                            const char *roomNo, const char *month)
{
    const Bill *b;
    for (b = old; b != NULL; b = b->next) {
        if (strcmp(b->roomNo, roomNo) == 0 && strcmp(b->month, month) == 0 &&
            strcmp(b->id, fresh->id) == 0 && b->totalCents == fresh->totalCents) {
            fresh->paid = b->paid;
            snprintf(fresh->paidTime, sizeof(fresh->paidTime), "%s", b->paidTime);
            return;
        }
    }
}

/* 计算一个宿舍某月的三个费用池（分） */
static void calcPools(const Room *rm, const Reading *rd,
                      long long *cw, long long *ce, long long *cpub, long long *cpri)
{
    *cw = (long long)((rd->wCurr - rd->wPrev) * rm->waterPrice * 100.0 + 0.5);
    *ce = (long long)((rd->eCurr - rd->ePrev) * rm->elecPrice * 100.0 + 0.5);
    *cpub = (long long)(*ce * rm->publicRatio + 0.5);
    *cpri = *ce - *cpub;
}

int generateBills(const char *roomNo, const char *month)
{
    Room *rm;
    Reading *rd;
    Student *list[C6_MAX_MEMBERS];
    long long days[C6_MAX_MEMBERS], kw[C6_MAX_MEMBERS];
    long long water[C6_MAX_MEMBERS], pub[C6_MAX_MEMBERS], pri[C6_MAX_MEMBERS];
    long long sumD = 0, sumK = 0, cw, ce, cpub, cpri;
    int n = 0, i;
    Bill *newHead = NULL, **newTail = &newHead;
    Bill *candidate, **candTail;
    Bill *oldHead;

    if (!hasPermission(g_currentUser, PERM_BILL_GENERATE) || !checkMemberScope(roomNo, NULL)) {
        return ERR_PERM_DENIED;
    }
    if (!isValidMonth(month)) return -1;
    rm = findRoom(roomNo);
    rd = findReadingByMonth(roomNo, month);
    if (rm == NULL || rd == NULL) return -2;
    if (g_students == NULL) return -3;

    for (i = 0; i < C6_MAX_MEMBERS; ++i) { days[i] = 0; kw[i] = 0; }
    {
        Student *s;
        for (s = g_students; s != NULL; s = s->next) {
            Appliance *a;
            double daily = 0.0;
            if (strcmp(s->roomNo, roomNo) != 0) continue;
            if (n >= C6_MAX_MEMBERS) return -3;
            expandPresence(s, month);
            for (a = s->appliances; a != NULL; a = a->next) {
                daily += a->power * a->hoursPerDay;
            }
            list[n] = s;
            days[n] = s->daysPresent;
            kw[n] = (long long)(daily * s->daysPresent + 0.5);
            sumD += days[n];
            sumK += kw[n];
            ++n;
        }
    }
    if (n == 0 || sumD == 0) return -3;

    calcPools(rm, rd, &cw, &ce, &cpub, &cpri);
    if (!allocateByLargestRemainder(cw, days, n, water) ||
        !allocateByLargestRemainder(cpub, days, n, pub)) return -3;
    if (sumK == 0) {
        if (!allocateByLargestRemainder(cpri, days, n, pri)) return -3;
    } else {
        if (!allocateByLargestRemainder(cpri, kw, n, pri)) return -3;
    }

    for (i = 0; i < n; ++i) {
        Bill *b = (Bill *)calloc(1, sizeof(Bill));
        if (b == NULL) { freeBillList(newHead); return -3; }
        snprintf(b->roomNo, sizeof(b->roomNo), "%s", roomNo);
        snprintf(b->month, sizeof(b->month), "%s", month);
        snprintf(b->id, sizeof(b->id), "%s", list[i]->id);
        snprintf(b->name, sizeof(b->name), "%s", list[i]->name);
        b->daysPresent = (int)days[i];
        b->waterCents = water[i];
        b->publicElecCents = pub[i];
        b->privateElecCents = pri[i];
        b->totalCents = water[i] + pub[i] + pri[i];
        inheritPaidFlag(b, g_bills, roomNo, month);
        *newTail = b;
        newTail = &b->next;
    }

    if (cloneOtherBills(g_bills, roomNo, month, &candidate) != 0) {
        freeBillList(newHead);
        return -3;
    }
    candTail = &candidate;
    while (*candTail != NULL) candTail = &(*candTail)->next;
    *candTail = newHead;
    oldHead = g_bills;
    g_bills = candidate;
    if (saveCsvAndBackup(g_dataDir) != 0) {
        g_bills = oldHead;
        freeBillList(candidate);
        return -4;
    }
    freeBillList(oldHead);
    return 0;
}

int markBillPaid(const char *roomNo, const char *month, const char *id, const User *opUser)
{
    const User *op = (opUser != NULL) ? opUser : g_currentUser;
    Bill *b;
    int allowed = 0;
    if (op != NULL && hasPermission(op, PERM_BILL_PAY)) {
        allowed = checkMemberScope(roomNo, NULL);
    } else if (op != NULL && hasPermission(op, PERM_SELF_PAY) &&
               checkMemberScope(roomNo, id)) {
        allowed = 1;
    }
    if (!allowed) return ERR_PERM_DENIED;
    for (b = g_bills; b != NULL; b = b->next) {
        if (strcmp(b->roomNo, roomNo) == 0 && strcmp(b->month, month) == 0 &&
            strcmp(b->id, id) == 0) break;
    }
    if (b == NULL) return -1;
    if (b->paid) return -2;
    {
        time_t now = time(NULL);
        struct tm *lt = localtime(&now);
        if (lt != NULL) strftime(b->paidTime, sizeof(b->paidTime), "%Y-%m-%d %H:%M", lt);
        else snprintf(b->paidTime, sizeof(b->paidTime), "1970-01-01 00:00");
    }
    b->paid = 1;
    if (saveCsvAndBackup(g_dataDir) != 0) {
        b->paid = 0;
        b->paidTime[0] = '\0';
        return -4;
    }
    return 0;
}

int compareAllocationRules(const char *roomNo, const char *month,
                           RuleCompareOut *out, int maxCount)
{
    Room *rm;
    Reading *rd;
    Student *list[C6_MAX_MEMBERS];
    long long days[C6_MAX_MEMBERS], kw[C6_MAX_MEMBERS];
    long long water[C6_MAX_MEMBERS], pub[C6_MAX_MEMBERS], pri[C6_MAX_MEMBERS];
    long long byDay[C6_MAX_MEMBERS], byAvg[C6_MAX_MEMBERS], byWeight[C6_MAX_MEMBERS];
    long long sumD = 0, sumK = 0, cw, ce, cpub, cpri;
    long long dayCost[32], dayWeights[32], dailyAlloc[C6_MAX_MEMBERS];
    int n = 0, i, d, nDays;

    if (!hasPermission(g_currentUser, PERM_VIEW_ALL) &&
        !hasPermission(g_currentUser, PERM_VIEW_OWN)) return -2;
    if (!checkMemberScope(roomNo, NULL)) return -2;
    if (!isValidMonth(month)) return -1;
    rm = findRoom(roomNo);
    rd = findReadingByMonth(roomNo, month);
    nDays = daysInMonth(month);
    if (rm == NULL || rd == NULL || nDays < 28 || out == NULL || maxCount < 1) return -1;
    {
        Student *s;
        for (s = g_students; s != NULL; s = s->next) {
            Appliance *a;
            double daily = 0.0;
            if (strcmp(s->roomNo, roomNo) != 0) continue;
            if (n >= C6_MAX_MEMBERS || n >= maxCount) return -1;
            expandPresence(s, month);
            for (a = s->appliances; a != NULL; a = a->next) {
                daily += a->power * a->hoursPerDay;
            }
            list[n] = s;
            days[n] = s->daysPresent;
            kw[n] = (long long)(daily * s->daysPresent + 0.5);
            byDay[n] = 0;
            sumD += days[n];
            sumK += kw[n];
            ++n;
        }
    }
    if (n == 0 || sumD == 0) return -1;
    calcPools(rm, rd, &cw, &ce, &cpub, &cpri);
    if (!allocateByLargestRemainder(cw, days, n, water) ||
        !allocateByLargestRemainder(cpub, days, n, pub)) return -1;
    if (sumK == 0) {
        if (!allocateByLargestRemainder(cpri, days, n, pri)) return -1;
    } else {
        if (!allocateByLargestRemainder(cpri, kw, n, pri)) return -1;
    }
    if (!allocateByLargestRemainder(cw + ce, days, n, byAvg)) return -1;

    /* 按日分摊：先把总账逐日均分（余数补前若干天），再把当日费用按当日总在宿人数均分；
       全员离宿日无分摊对象，其费用按有效日原费用权重顺延分配，保证三套规则总额均守恒 */
    {
        long long base = (cw + ce) / nDays, rem = (cw + ce) % nDays;
        long long orphan = 0, carry[C6_MAX_MEMBERS];
        int valid[C6_MAX_MEMBERS], nv = 0;
        for (d = 1; d <= nDays; ++d) {
            dayCost[d - 1] = base + (d <= rem ? 1 : 0);
            dayWeights[d - 1] = 0;
        }
        for (d = 1; d <= nDays; ++d) {
            int any = 0;
            for (i = 0; i < n; ++i) if (list[i]->present[d]) { any = 1; break; }
            if (any) valid[nv++] = d - 1;
            else orphan += dayCost[d - 1];
        }
        if (nv > 0 && orphan > 0) {
            /* 全员离宿日费用按成员在有效日的承担权重顺延分配（人数 ≤16，避免超出分配器上限） */
            long long personW[C6_MAX_MEMBERS];
            for (i = 0; i < n; ++i) {
                long long w = 0;
                for (d = 0; d < nv; ++d)
                    if (list[i]->present[valid[d] + 1]) w += dayCost[valid[d]];
                personW[i] = w > 0 ? w : 1;
            }
            if (!allocateByLargestRemainder(orphan, personW, n, carry)) return -1;
            for (i = 0; i < n; ++i) byDay[i] += carry[i];
        }
        for (d = 1; d <= nDays; ++d) {
            int any = 0;
            for (i = 0; i < n; ++i) {
                dayWeights[i] = list[i]->present[d] ? 1 : 0;
                if (dayWeights[i]) any = 1;
            }
            if (!any || dayCost[d - 1] <= 0) continue;
            if (!allocateByLargestRemainder(dayCost[d - 1], dayWeights, n, dailyAlloc)) return -1;
            for (i = 0; i < n; ++i) byDay[i] += dailyAlloc[i];
        }
    }

    for (i = 0; i < n; ++i) {
        byWeight[i] = water[i] + pub[i] + pri[i];
        snprintf(out[i].roomNo, sizeof(out[i].roomNo), "%s", roomNo);
        snprintf(out[i].month, sizeof(out[i].month), "%s", month);
        snprintf(out[i].id, sizeof(out[i].id), "%s", list[i]->id);
        snprintf(out[i].name, sizeof(out[i].name), "%s", list[i]->name);
        out[i].daysPresent = (int)days[i];
        out[i].byDayCents = byDay[i];
        out[i].byAvgCents = byAvg[i];
        out[i].byWeightCents = byWeight[i];
        out[i].diffCents = byWeight[i] - byAvg[i];
    }
    return n;
}
