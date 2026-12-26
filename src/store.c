#include "store.h"
#include "auth.h"
#include <ctype.h>

#define C6_FILE_COUNT 7
#define C6_MAX_FIELDS 16

static const char *g_names[C6_FILE_COUNT] = {
    "accounts", "config", "students", "appliances", "leaves", "readings", "bills"
};

static const char *g_csvHeaders[C6_FILE_COUNT] = {
    "\xEF\xBB\xBF" "用户名,密码散列,角色,所属宿舍\n",
    "\xEF\xBB\xBF" "房间号,楼栋,床位数,水单价,电单价,公共占比\n",
    "\xEF\xBB\xBF" "学号,姓名,床位号,宿舍号\n",
    "\xEF\xBB\xBF" "学号,电器名称,功率W,日均小时\n",
    "\xEF\xBB\xBF" "月份,学号,起始日,结束日\n",
    "\xEF\xBB\xBF" "宿舍号,月份,水表上月,水表本月,电表上月,电表本月\n",
    "\xEF\xBB\xBF" "宿舍号,月份,学号,姓名,在宿天数,水费分,公共电费分,个人电器电费分,合计分,缴费状态,缴费时间\n"
};

static const char *g_txtHeaders[C6_FILE_COUNT] = {
    "用户名|密码散列|角色|所属宿舍\n",
    "房间号|楼栋|床位数|水单价|电单价|公共占比\n",
    "学号|姓名|床位号|宿舍号\n",
    "学号|电器名称|功率W|日均小时\n",
    "月份|学号|起始日|结束日\n",
    "宿舍号|月份|水表上月|水表本月|电表上月|电表本月\n",
    "宿舍号|月份|学号|姓名|在宿天数|水费分|公共电费分|个人电器电费分|合计分|缴费状态|缴费时间\n"
};

typedef struct DataSet {
    User *users;
    Room *rooms;
    Student *students;
    Reading *readings;
    Bill *bills;
} DataSet;

static Student *findStudentById(Student *head, const char *id);
static int isBlankCsvLine(const char *s);

static void initDataSet(DataSet *ds)
{
    ds->users = NULL;
    ds->rooms = NULL;
    ds->students = NULL;
    ds->readings = NULL;
    ds->bills = NULL;
}

static void freeDataSet(DataSet *ds)
{
    User *u = ds->users;
    Room *rm = ds->rooms;
    Student *s = ds->students;
    Reading *r = ds->readings;
    Bill *b = ds->bills;
    while (u != NULL) { User *n = u->next; free(u); u = n; }
    while (rm != NULL) { Room *n = rm->next; free(rm); rm = n; }
    while (s != NULL) {
        Student *sn = s->next;
        Appliance *a = s->appliances;
        LeaveSpan *l = s->leaves;
        while (a != NULL) { Appliance *an = a->next; free(a); a = an; }
        while (l != NULL) { LeaveSpan *ln = l->next; free(l); l = ln; }
        free(s);
        s = sn;
    }
    while (r != NULL) { Reading *n = r->next; free(r); r = n; }
    while (b != NULL) { Bill *n = b->next; free(b); b = n; }
    initDataSet(ds);
}

static DataSet snapshotGlobals(void)
{
    DataSet ds;
    ds.users = g_users;
    ds.rooms = g_rooms;
    ds.students = g_students;
    ds.readings = g_readings;
    ds.bills = g_bills;
    return ds;
}

static void applyDataSet(const DataSet *ds)
{
    g_users = ds->users;
    g_rooms = ds->rooms;
    g_students = ds->students;
    g_readings = ds->readings;
    g_bills = ds->bills;
}

static void makePath(char *out, int size, const char *dir, int idx, int isTxt)
{
    const char *base = (dir != NULL) ? dir : ".";
    if (isTxt) snprintf(out, (size_t)size, "%s/backup/%s.txt", base, g_names[idx]);
    else snprintf(out, (size_t)size, "%s/%s.csv", base, g_names[idx]);
}

static char *trimField(char *s)
{
    char *p = s;
    size_t len;
    while (*p && isspace((unsigned char)*p)) ++p;
    len = strlen(p);
    while (len > 0 && isspace((unsigned char)p[len - 1])) p[--len] = '\0';
    if (s != p) memmove(s, p, len + 1);
    return s;
}

static int splitSepLine(char *line, char *fields[], int maxFields, char sep)
{
    char *p;
    int n = 0;
    size_t len;
    if (line == NULL || fields == NULL || maxFields < 1) return -1;
    len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = '\0';
    p = line;
    fields[n++] = p;
    for (; *p; ++p) {
        if (*p == sep) {
            *p = '\0';
            if (n >= maxFields) return -1;
            fields[n++] = p + 1;
        }
    }
    return n;
}

static User **userTail(User **head) { while (*head) head = &(*head)->next; return head; }
static Room **roomTail(Room **head) { while (*head) head = &(*head)->next; return head; }
static Student **studentTail(Student **head) { while (*head) head = &(*head)->next; return head; }
static Appliance **applianceTail(Appliance **head) { while (*head) head = &(*head)->next; return head; }
static LeaveSpan **leaveTail(LeaveSpan **head) { while (*head) head = &(*head)->next; return head; }
static Reading **readingTail(Reading **head) { while (*head) head = &(*head)->next; return head; }
static Bill **billTail(Bill **head) { while (*head) head = &(*head)->next; return head; }

static Student *findStudentById(Student *head, const char *id)
{
    Student *s;
    for (s = head; s != NULL; s = s->next) {
        if (strcmp(s->id, id) == 0) return s;
    }
    return NULL;
}

static int parseRecord(DataSet *ds, int idx, char *f[], int n)
{
    int i;
    for (i = 0; i < n; ++i) trimField(f[i]);
    if (strncmp(f[0], "\xEF\xBB\xBF", 3) == 0) {
        memmove(f[0], f[0] + 3, strlen(f[0] + 3) + 1);
    }
    switch (idx) {
    case 0: /* 用户名,密码散列,角色,所属宿舍 */
        if (n < 4 || f[0][0] == '\0' || f[1][0] == '\0') break;
        {
            User *u = (User *)calloc(1, sizeof(User));
            if (u == NULL) return -1;
            snprintf(u->username, sizeof(u->username), "%s", f[0]);
            snprintf(u->passHash, sizeof(u->passHash), "%s", f[1]);
            u->role = (int)strtol(f[2], NULL, 10);
            snprintf(u->roomNo, sizeof(u->roomNo), "%s", f[3]);
            *userTail(&ds->users) = u;
        }
        return 0;
    case 1: /* 房间号,楼栋,床位数,水单价,电单价,公共占比 */
        if (n < 6 || f[0][0] == '\0') break;
        {
            Room *rm = (Room *)calloc(1, sizeof(Room));
            if (rm == NULL) return -1;
            snprintf(rm->roomNo, sizeof(rm->roomNo), "%s", f[0]);
            snprintf(rm->building, sizeof(rm->building), "%s", f[1]);
            rm->capacity = (int)strtol(f[2], NULL, 10);
            rm->waterPrice = strtod(f[3], NULL);
            rm->elecPrice = strtod(f[4], NULL);
            rm->publicRatio = strtod(f[5], NULL);
            if (rm->capacity < 1 || rm->capacity > 8 || rm->waterPrice <= 0 ||
                rm->elecPrice <= 0 || rm->publicRatio < 0 || rm->publicRatio > 1) {
                free(rm);
                break;
            }
            *roomTail(&ds->rooms) = rm;
        }
        return 0;
    case 2: /* 学号,姓名,床位号,宿舍号 */
        if (n < 4 || f[0][0] == '\0' || f[1][0] == '\0') break;
        {
            Student *s = (Student *)calloc(1, sizeof(Student));
            if (s == NULL) return -1;
            snprintf(s->id, sizeof(s->id), "%s", f[0]);
            snprintf(s->name, sizeof(s->name), "%s", f[1]);
            s->bedNo = (int)strtol(f[2], NULL, 10);
            snprintf(s->roomNo, sizeof(s->roomNo), "%s", f[3]);
            *studentTail(&ds->students) = s;
        }
        return 0;
    case 3: /* 学号,电器名称,功率W,日均小时 */
        if (n < 4 || f[0][0] == '\0' || f[1][0] == '\0') break;
        {
            Student *s = findStudentById(ds->students, f[0]);
            Appliance *a;
            if (s == NULL) break;
            a = (Appliance *)calloc(1, sizeof(Appliance));
            if (a == NULL) return -1;
            snprintf(a->name, sizeof(a->name), "%s", f[1]);
            a->power = strtod(f[2], NULL);
            a->hoursPerDay = strtod(f[3], NULL);
            *applianceTail(&s->appliances) = a;
        }
        return 0;
    case 4: /* 月份,学号,起始日,结束日 */
        if (n < 4 || f[0][0] == '\0' || f[1][0] == '\0') break;
        {
            Student *s = findStudentById(ds->students, f[1]);
            LeaveSpan *l;
            if (s == NULL || !isValidMonth(f[0])) break;
            l = (LeaveSpan *)calloc(1, sizeof(LeaveSpan));
            if (l == NULL) return -1;
            snprintf(l->month, sizeof(l->month), "%s", f[0]);
            l->start = (int)strtol(f[2], NULL, 10);
            l->end = (int)strtol(f[3], NULL, 10);
            *leaveTail(&s->leaves) = l;
        }
        return 0;
    case 5: /* 宿舍号,月份,水表上月,水表本月,电表上月,电表本月 */
        if (n < 6 || f[0][0] == '\0' || !isValidMonth(f[1])) break;
        {
            Reading *r = (Reading *)calloc(1, sizeof(Reading));
            if (r == NULL) return -1;
            snprintf(r->roomNo, sizeof(r->roomNo), "%s", f[0]);
            snprintf(r->month, sizeof(r->month), "%s", f[1]);
            r->wPrev = strtod(f[2], NULL);
            r->wCurr = strtod(f[3], NULL);
            r->ePrev = strtod(f[4], NULL);
            r->eCurr = strtod(f[5], NULL);
            if (r->wPrev < 0 || r->wCurr < r->wPrev || r->ePrev < 0 || r->eCurr < r->ePrev) {
                free(r);
                break;
            }
            *readingTail(&ds->readings) = r;
        }
        return 0;
    case 6: /* 宿舍号,月份,学号,姓名,在宿天数,水费分,公共电费分,个人电器电费分,合计分,缴费状态,缴费时间 */
        if (n < 11 || f[0][0] == '\0' || f[1][0] == '\0' || f[2][0] == '\0') break;
        {
            Bill *b = (Bill *)calloc(1, sizeof(Bill));
            if (b == NULL) return -1;
            snprintf(b->roomNo, sizeof(b->roomNo), "%s", f[0]);
            snprintf(b->month, sizeof(b->month), "%s", f[1]);
            snprintf(b->id, sizeof(b->id), "%s", f[2]);
            snprintf(b->name, sizeof(b->name), "%s", f[3]);
            b->daysPresent = (int)strtol(f[4], NULL, 10);
            b->waterCents = strtoll(f[5], NULL, 10);
            b->publicElecCents = strtoll(f[6], NULL, 10);
            b->privateElecCents = strtoll(f[7], NULL, 10);
            b->totalCents = strtoll(f[8], NULL, 10);
            b->paid = (int)strtol(f[9], NULL, 10);
            snprintf(b->paidTime, sizeof(b->paidTime), "%s", f[10]);
            *billTail(&ds->bills) = b;
        }
        return 0;
    default:
        break;
    }
    return 0; /* 列数不符或取值非法：跳过该行 */
}

static int isBlankCsvLine(const char *s)
{
    while (*s) {
        if (*s != ' ' && *s != '\t' && *s != '\r' && *s != '\n') return 0;
        ++s;
    }
    return 1;
}

static int readDataFile(DataSet *ds, int idx, const char *dir, int isTxt, int required)
{
    char path[512];
    FILE *fp;
    char buf[1024];
    makePath(path, (int)sizeof(path), dir, idx, isTxt);
    fp = fopen(path, "r");
    if (fp == NULL) return required ? -1 : 0;
    if (fgets(buf, (int)sizeof(buf), fp) == NULL) { fclose(fp); return 0; }
    while (fgets(buf, (int)sizeof(buf), fp) != NULL) {
        char *f[C6_MAX_FIELDS];
        int n;
        if (strchr(buf, '\n') == NULL && !feof(fp)) {
            int c;
            while ((c = getc(fp)) != '\n' && c != EOF) {
            }
            continue;
        }
        if (isBlankCsvLine(buf)) continue;
        n = isTxt ? splitSepLine(buf, f, C6_MAX_FIELDS, '|')
                  : parseCsvLine(buf, f, C6_MAX_FIELDS);
        if (n < 1) continue;
        if (parseRecord(ds, idx, f, n) != 0) { fclose(fp); return -1; }
    }
    if (ferror(fp)) { fclose(fp); return -1; }
    fclose(fp);
    return 0;
}

static int writeDataFile(const char *path, int isTxt, int idx, const DataSet *ds)
{
    char sep = isTxt ? '|' : ',';
    char tmp[600];
    FILE *fp;
    snprintf(tmp, (int)sizeof(tmp), "%s.tmp", path);
    fp = fopen(tmp, "w");   /* 原子写：先写临时文件，再整体替换，避免中途失败留下半新半旧的库 */
    if (fp == NULL) return -1;
    fprintf(fp, "%s", isTxt ? g_txtHeaders[idx] : g_csvHeaders[idx]);
    switch (idx) {
    case 0: {
        const User *u;
        for (u = ds->users; u != NULL; u = u->next) {
            fprintf(fp, "%s%c%s%c%d%c%s\n", u->username, sep, u->passHash, sep,
                    u->role, sep, u->roomNo);
        }
        break;
    }
    case 1: {
        const Room *rm;
        for (rm = ds->rooms; rm != NULL; rm = rm->next) {
            fprintf(fp, "%s%c%s%c%d%c%.10g%c%.10g%c%.10g\n",
                    rm->roomNo, sep, rm->building, sep, rm->capacity, sep,
                    rm->waterPrice, sep, rm->elecPrice, sep, rm->publicRatio);
        }
        break;
    }
    case 2: {
        const Student *s;
        for (s = ds->students; s != NULL; s = s->next) {
            fprintf(fp, "%s%c%s%c%d%c%s\n", s->id, sep, s->name, sep,
                    s->bedNo, sep, s->roomNo);
        }
        break;
    }
    case 3: {
        const Student *s;
        const Appliance *a;
        for (s = ds->students; s != NULL; s = s->next) {
            for (a = s->appliances; a != NULL; a = a->next) {
                fprintf(fp, "%s%c%s%c%.10g%c%.10g\n",
                        s->id, sep, a->name, sep, a->power, sep, a->hoursPerDay);
            }
        }
        break;
    }
    case 4: {
        const Student *s;
        const LeaveSpan *l;
        for (s = ds->students; s != NULL; s = s->next) {
            for (l = s->leaves; l != NULL; l = l->next) {
                fprintf(fp, "%s%c%s%c%d%c%d\n", l->month, sep, s->id, sep,
                        l->start, sep, l->end);
            }
        }
        break;
    }
    case 5: {
        const Reading *r;
        for (r = ds->readings; r != NULL; r = r->next) {
            fprintf(fp, "%s%c%s%c%.10g%c%.10g%c%.10g%c%.10g\n",
                    r->roomNo, sep, r->month, sep, r->wPrev, sep,
                    r->wCurr, sep, r->ePrev, sep, r->eCurr);
        }
        break;
    }
    case 6: {
        const Bill *b;
        for (b = ds->bills; b != NULL; b = b->next) {
            fprintf(fp, "%s%c%s%c%s%c%s%c%d%c%lld%c%lld%c%lld%c%lld%c%d%c%s\n",
                    b->roomNo, sep, b->month, sep, b->id, sep, b->name, sep,
                    b->daysPresent, sep, b->waterCents, sep, b->publicElecCents, sep,
                    b->privateElecCents, sep, b->totalCents, sep, b->paid, sep, b->paidTime);
        }
        break;
    }
    default:
        fclose(fp);
        remove(tmp);
        return -1;
    }
    if (ferror(fp)) { fclose(fp); remove(tmp); return -1; }
    if (fclose(fp) != 0) { remove(tmp); return -1; }
    remove(path);
    if (rename(tmp, path) != 0) { remove(tmp); return -1; }
    return 0;
}

static int saveDataSet(const char *dir, int isTxt, const DataSet *ds)
{
    int i;
    for (i = 0; i < C6_FILE_COUNT; ++i) {
        char path[512];
        makePath(path, (int)sizeof(path), dir, i, isTxt);
        if (writeDataFile(path, isTxt, i, ds) != 0) return -1;
    }
    return 0;
}

int loadAllFromCsv(const char *dir)
{
    DataSet ds;
    int i;
    initDataSet(&ds);
    for (i = 0; i < C6_FILE_COUNT; ++i) {
        if (readDataFile(&ds, i, dir, 0, 0) != 0) { freeDataSet(&ds); return -1; }
    }
    applyDataSet(&ds);
    return 0;
}

int saveAllToCsv(const char *dir)
{
    DataSet view = snapshotGlobals();
    return saveDataSet(dir, 0, &view);
}

int saveCsvAndBackup(const char *dir)
{
    if (saveAllToCsv(dir) != 0) return -1;
    return backupAllToTxt(dir);
}

int backupAllToTxt(const char *dir)
{
    DataSet view = snapshotGlobals();
    return saveDataSet(dir, 1, &view);
}

int restoreAllFromTxt(const char *dir)
{
    DataSet ds, old;
    char savedUser[C6_MAX_NAME] = "";
    int i;
    initDataSet(&ds);
    for (i = 0; i < C6_FILE_COUNT; ++i) {
        if (readDataFile(&ds, i, dir, 1, 1) != 0) { freeDataSet(&ds); return -1; }
    }
    /* 关键修复：applyDataSet 会释放旧 g_users 链表，恢复前保存用户名，
       恢复后按用户名重新绑定 g_currentUser，避免 use-after-free 崩溃 */
    if (g_currentUser != NULL) snprintf(savedUser, sizeof(savedUser), "%s", g_currentUser->username);
    old = snapshotGlobals();
    applyDataSet(&ds);
    if (saveDataSet(dir, 0, &ds) != 0) {
        applyDataSet(&old);
        g_currentUser = findUser(savedUser);
        freeDataSet(&ds);
        return -1;
    }
    g_currentUser = findUser(savedUser);
    freeDataSet(&old);
    return 0;
}

static int copyPlainFile(const char *srcPath, const char *dstPath)
{
    FILE *fi = fopen(srcPath, "rb");
    FILE *fo;
    int c;
    if (fi == NULL) return -1;
    fo = fopen(dstPath, "wb");
    if (fo == NULL) { fclose(fi); return -1; }
    while ((c = getc(fi)) != EOF) {
        if (putc(c, fo) == EOF) { fclose(fi); fclose(fo); return -1; }
    }
    fclose(fi);
    return fclose(fo) == 0 ? 0 : -1;
}

static void writeTxtFromCsvLine(FILE *ftxt, const char *line)
{
    const char *p;
    for (p = line; *p && *p != '\r' && *p != '\n'; ++p) {
        putc(*p == ',' ? '|' : *p, ftxt);
    }
    putc('\n', ftxt);
}

static int convertV2Line(FILE *fcsv, FILE *ftxt, int idx, const char *line)
{
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s", line);
    {
        size_t len = strlen(buf);
        while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) buf[--len] = '\0';
    }
    if (buf[0] == '\0') return 0;
    switch (idx) {
    case 0: /* 用户名,密码散列 -> 补 ,0, */
        fprintf(fcsv, "%s,0,\n", buf);
        fprintf(ftxt, "%s|0|\n", buf);
        break;
    case 1: { /* 房间号,水单价,电单价,公共占比 -> C601,C6栋,6,... */
        char *f[8];
        int n = parseCsvLine(buf, f, 8);
        if (n < 4) return 0;
        fprintf(fcsv, "C601,C6栋,6,%s,%s,%s\n", f[1], f[2], f[3]);
        fprintf(ftxt, "C601|C6栋|6|%s|%s|%s\n", f[1], f[2], f[3]);
        break;
    }
    case 2: /* 学号,姓名,床位号 -> 补 ,C601 */
        fprintf(fcsv, "%s,C601\n", buf);
        fprintf(ftxt, "%s|C601\n", buf);
        break;
    case 5: /* 月份,... -> 开头补 C601, */
        fprintf(fcsv, "C601,%s\n", buf);
        fprintf(ftxt, "C601|%s\n", buf);
        break;
    case 6: /* 月份,... -> 开头补 C601,、末尾补 ,0, */
        fprintf(fcsv, "C601,%s,0,\n", buf);
        fprintf(ftxt, "C601|%s|0|\n", buf);
        break;
    default: /* appliances / leaves 列不变 */
        fprintf(fcsv, "%s\n", buf);
        writeTxtFromCsvLine(ftxt, buf);
        break;
    }
    return 0;
}

/* V2.2 -> V3.0 迁移：旧 CSV 备份为 *.csv.v2，再按新列生成 CSV 与 txt */
int migrateV2ToV3(const char *dir)
{
    char oldPath[512], bakPath[512], tmpCsv[512], newTxt[512], line[1024];
    FILE *fi, *fcsv, *ftxt;
    int i;
    const char *base = (dir != NULL) ? dir : ".";

    snprintf(oldPath, sizeof(oldPath), "%s/accounts.csv", base);
    fi = fopen(oldPath, "r");
    if (fi == NULL) return -1;
    if (fgets(line, sizeof(line), fi) != NULL && strstr(line, "角色") != NULL) {
        fclose(fi);
        return -1; /* 已是 V3.0 */
    }
    fclose(fi);

    for (i = 0; i < C6_FILE_COUNT; ++i) {
        snprintf(oldPath, sizeof(oldPath), "%s/%s.csv", base, g_names[i]);
        snprintf(bakPath, sizeof(bakPath), "%s/%s.csv.v2", base, g_names[i]);
        if (copyPlainFile(oldPath, bakPath) != 0) return -1;
        snprintf(tmpCsv, sizeof(tmpCsv), "%s/%s.csv.v3tmp", base, g_names[i]);
        makePath(newTxt, (int)sizeof(newTxt), base, i, 1);
        fi = fopen(oldPath, "r");
        fcsv = fopen(tmpCsv, "w");
        ftxt = fopen(newTxt, "w");
        if (fi == NULL || fcsv == NULL || ftxt == NULL) {
            if (fi) fclose(fi);
            if (fcsv) fclose(fcsv);
            if (ftxt) fclose(ftxt);
            return -1;
        }
        fprintf(fcsv, "%s", g_csvHeaders[i]);
        fprintf(ftxt, "%s", g_txtHeaders[i]);
        if (fgets(line, sizeof(line), fi) != NULL) {
            while (fgets(line, sizeof(line), fi) != NULL) {
                convertV2Line(fcsv, ftxt, i, line);
            }
        }
        if (ferror(fi) || ferror(fcsv) || ferror(ftxt)) {
            fclose(fi); fclose(fcsv); fclose(ftxt);
            return -1;
        }
        fclose(fi);
        if (fclose(fcsv) != 0 || fclose(ftxt) != 0) return -1;
        if (remove(oldPath) != 0 || rename(tmpCsv, oldPath) != 0) return -1;
    }
    return 0;
}
