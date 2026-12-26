#include "record.h"
#include "auth.h"
#include "store.h"

static int canEditPresence(const char *roomNo, const char *id)
{
    if (hasPermission(g_currentUser, PERM_RECORD_INPUT)) return 1;
    if (hasPermission(g_currentUser, PERM_SELF_PRESENCE) && checkMemberScope(roomNo, id)) return 1;
    return 0;
}

/* 将 present[] 的离宿日同步写回 leaves 链表，保证与离宿区间共用同一数据源 */
static void syncLeavesFromPresence(Student *s, const char *month, int n)
{
    LeaveSpan *l = s->leaves, *kept = NULL, **keptTail = &kept;
    int d, lo = 0;
    while (l != NULL) {
        LeaveSpan *next = l->next;
        if (strcmp(l->month, month) == 0) {
            free(l);
        } else {
            l->next = NULL;
            *keptTail = l;
            keptTail = &l->next;
        }
        l = next;
    }
    s->leaves = kept;
    for (d = 1; d <= n + 1; ++d) {
        int off = (d <= n) ? (s->present[d] == 0) : 0;
        if (off && lo == 0) lo = d;
        if (!off && lo != 0) {
            LeaveSpan *sp = (LeaveSpan *)calloc(1, sizeof(LeaveSpan));
            if (sp != NULL) {
                LeaveSpan **tail = &s->leaves;
                snprintf(sp->month, sizeof(sp->month), "%s", month);
                sp->start = lo;
                sp->end = d - 1;
                while (*tail != NULL) tail = &(*tail)->next;
                *tail = sp;
            }
            lo = 0;
        }
    }
}

int addLeaveSpan(const char *roomNo, const char *month, const char *id, int s, int e)
{
    Student *stu;
    LeaveSpan *sp, **tail;
    int dim;
    if (!canEditPresence(roomNo, id)) return ERR_PERM_DENIED;
    if (!isValidMonth(month)) return -1;
    stu = findStudent(id);
    if (stu == NULL || strcmp(stu->roomNo, roomNo) != 0) return -2;
    dim = daysInMonth(month);
    if (s < 1 || e > dim || s > e) return -3;
    sp = (LeaveSpan *)calloc(1, sizeof(LeaveSpan));
    if (sp == NULL) return -4;
    snprintf(sp->month, sizeof(sp->month), "%s", month);
    sp->start = s;
    sp->end = e;
    tail = &stu->leaves;
    while (*tail != NULL) tail = &(*tail)->next;
    *tail = sp;
    if (saveCsvAndBackup(g_dataDir) != 0) {
        LeaveSpan **p = &stu->leaves;
        while (*p != sp) p = &(*p)->next;
        *p = sp->next;
        free(sp);
        return -4;
    }
    return 0;
}

int deleteLeaveSpan(const char *roomNo, const char *month, const char *id, int index)
{
    Student *stu;
    LeaveSpan **p;
    int cnt = 0;
    if (!canEditPresence(roomNo, id)) return ERR_PERM_DENIED;
    stu = findStudent(id);
    if (stu == NULL || strcmp(stu->roomNo, roomNo) != 0 || month == NULL || index < 1) return -1;
    p = &stu->leaves;
    while (*p != NULL) {
        if (strcmp((*p)->month, month) == 0) {
            ++cnt;
            if (cnt == index) {
                LeaveSpan *sp = *p;
                *p = sp->next;
                free(sp);
                if (saveCsvAndBackup(g_dataDir) != 0) return -2;
                return 0;
            }
        }
        p = &(*p)->next;
    }
    return -1;
}

int addReading(const char *roomNo, const char *month,
               double w0, double w1, double e0, double e1)
{
    Reading *r, **tail;
    if (!hasPermission(g_currentUser, PERM_RECORD_INPUT) || !checkMemberScope(roomNo, NULL)) {
        return ERR_PERM_DENIED;
    }
    if (findRoom(roomNo) == NULL) return -1;
    if (!isValidMonth(month)) return -1;
    if (findReadingByMonth(roomNo, month) != NULL) return -2;
    if (w0 < 0 || w1 < w0 || e0 < 0 || e1 < e0) return -3;
    r = (Reading *)calloc(1, sizeof(Reading));
    if (r == NULL) return -4;
    snprintf(r->roomNo, sizeof(r->roomNo), "%s", roomNo);
    snprintf(r->month, sizeof(r->month), "%s", month);
    r->wPrev = w0;
    r->wCurr = w1;
    r->ePrev = e0;
    r->eCurr = e1;
    tail = &g_readings;
    while (*tail != NULL) tail = &(*tail)->next;
    *tail = r;
    if (saveCsvAndBackup(g_dataDir) != 0) {
        Reading **p = &g_readings;
        while (*p != r) p = &(*p)->next;
        *p = r->next;
        free(r);
        return -4;
    }
    return 0;
}

int updateReading(const char *roomNo, const char *month,
                  double w0, double w1, double e0, double e1)
{
    Reading *r;
    double ow0, ow1, oe0, oe1;
    if (!hasPermission(g_currentUser, PERM_RECORD_INPUT) || !checkMemberScope(roomNo, NULL)) {
        return ERR_PERM_DENIED;
    }
    if (findRoom(roomNo) == NULL || !isValidMonth(month)) return -1;
    r = findReadingByMonth(roomNo, month);
    if (r == NULL) return -1;
    if (w0 < 0 || w1 < w0 || e0 < 0 || e1 < e0) return -3;
    ow0 = r->wPrev; ow1 = r->wCurr; oe0 = r->ePrev; oe1 = r->eCurr;
    r->wPrev = w0; r->wCurr = w1; r->ePrev = e0; r->eCurr = e1;
    if (saveCsvAndBackup(g_dataDir) != 0) {
        r->wPrev = ow0; r->wCurr = ow1; r->ePrev = oe0; r->eCurr = oe1;
        return -4;
    }
    return 0;
}

void expandPresence(Student *s, const char *month)
{
    int d, n = daysInMonth(month);
    LeaveSpan *sp;
    if (s == NULL || n < 0) return;
    for (d = 0; d <= 31; ++d) s->present[d] = (d >= 1 && d <= n) ? 1 : 0;
    for (sp = s->leaves; sp != NULL; sp = sp->next) {
        int lo, hi;
        if (strcmp(sp->month, month) != 0) continue;
        lo = sp->start > 1 ? sp->start : 1;
        hi = sp->end < n ? sp->end : n;
        for (d = lo; d <= hi; ++d) s->present[d] = 0;
    }
    s->daysPresent = 0;
    for (d = 1; d <= n; ++d) s->daysPresent += s->present[d];
}

int setDailyPresence(const char *roomNo, const char *id,
                     const char *month, int day, int onDuty)
{
    Student *stu;
    int n, d;
    if (!canEditPresence(roomNo, id)) return ERR_PERM_DENIED;
    n = daysInMonth(month);
    if (n < 0 || day < 1 || day > n || (onDuty != 0 && onDuty != 1)) return -1;
    stu = findStudent(id);
    if (stu == NULL || strcmp(stu->roomNo, roomNo) != 0) return -2;
    expandPresence(stu, month);
    stu->present[day] = onDuty;
    stu->daysPresent = 0;
    for (d = 1; d <= n; ++d) stu->daysPresent += stu->present[d];
    syncLeavesFromPresence(stu, month, n);
    return saveCsvAndBackup(g_dataDir) == 0 ? 0 : -4;
}

int setAllPresence(const char *roomNo, const char *id, const char *month, int onDuty)
{
    Student *stu;
    int n, d;
    if (!canEditPresence(roomNo, id)) return ERR_PERM_DENIED;
    n = daysInMonth(month);
    if (n < 0 || (onDuty != 0 && onDuty != 1)) return -1;
    stu = findStudent(id);
    if (stu == NULL || strcmp(stu->roomNo, roomNo) != 0) return -2;
    expandPresence(stu, month);
    for (d = 1; d <= n; ++d) stu->present[d] = onDuty;
    stu->daysPresent = onDuty ? n : 0;
    syncLeavesFromPresence(stu, month, n);
    return saveCsvAndBackup(g_dataDir) == 0 ? 0 : -4;
}
