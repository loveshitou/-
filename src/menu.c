#include "menu.h"
#include "common.h"
#include "auth.h"
#include "profile.h"
#include "record.h"
#include "billing.h"
#include "report.h"
#include "store.h"

#define C6_MAX_OUT 32

int readMenuChoice(int maxOption)
{
    for (;;) {
        int c;
        if (readInt("请选择：", &c) != 0) return -1;
        if (c >= 0 && c <= maxOption) return c;
        printf("无效选项，请输入 0~%d 之间的数字。\n", maxOption);
    }
}

static void printMenuItem(const char *num, const char *text)
{
    printf("%s%s%s %s%s%s\n", g_uiYel, num, g_uiRst, g_uiGrn, text, g_uiRst);
}

static void printErr(int rc)
{
    char msg[128];
    if (rc == 0) return;
    if (rc == ERR_PERM_DENIED) {
        getPermissionErrorText(rc, msg, (int)sizeof(msg));
        printf("%s\n", msg);
        return;
    }
    switch (rc) {
    case -1: printf("操作失败：记录不存在、月份非法或数据缺失。\n"); break;
    case -2: printf("操作失败：参数非法、记录已存在或宿舍内仍有数据。\n"); break;
    case -3: printf("操作失败：无可用学生或全员在宿天数为 0。\n"); break;
    case -4: printf("操作失败：写盘失败，请检查数据目录。\n"); break;
    case -5: printf("操作失败：角色或绑定宿舍无效。\n"); break;
    case -6: printf("操作失败：内存不足或写盘失败。\n"); break;
    default: printf("操作失败（错误码 %d）。\n", rc); break;
    }
}

static int isAdminSide(void)
{
    return g_currentUser != NULL && g_currentUser->role != ROLE_MEMBER;
}

static int isMember(void)
{
    return g_currentUser != NULL && g_currentUser->role == ROLE_MEMBER;
}

/* 成员自动锁定本宿舍；管理员/维护者可输入或沿用当前宿舍 */
static void inputRoomNo(const char *prompt, char *buf, int size)
{
    if (isMember()) {
        snprintf(buf, (size_t)size, "%s", g_currentUser->roomNo);
        return;
    }
    printf("%s（当前 %s，直接回车沿用）：", prompt,
           g_activeRoomNo[0] ? g_activeRoomNo : "未选择");
    if (readLine("", buf, size) != 0 || buf[0] == '\0') {
        snprintf(buf, (size_t)size, "%s", g_activeRoomNo);
    }
}

static void inputStudentId(const char *prompt, char *buf, int size, int forceSelf)
{
    if (isMember() && forceSelf) {
        snprintf(buf, (size_t)size, "%s", g_currentUser->username);
        return;
    }
    readLine(prompt, buf, size);
}

static void printBillTable(const BillOut *arr, int n, const char *title)
{
    int i;
    long long sumW = 0, sumP = 0, sumR = 0, sumT = 0, paidT = 0;
    int paidCnt = 0;
    char sw[32], sp[32], sr[32], st[32], paidStr[32];
    printf("\n%s\n", title);
    printSeparator(104);
    printf("%-10s %-10s %-10s %4s %10s %10s %12s %10s %6s %18s\n",
           "宿舍", "月份", "学号", "在宿", "水费", "公共电费", "个人电器电费", "合计", "缴费", "缴费时间");
    printSeparator(104);
    for (i = 0; i < n; ++i) {
        char w[32], p[32], r[32], t[32];
        formatMoney(arr[i].waterCents, w, sizeof(w));
        formatMoney(arr[i].publicElecCents, p, sizeof(p));
        formatMoney(arr[i].privateElecCents, r, sizeof(r));
        formatMoney(arr[i].totalCents, t, sizeof(t));
        printf("%-10s %-10s %-10s %4d %10s %10s %12s %10s %6s %18s\n",
               arr[i].roomNo, arr[i].month, arr[i].id, arr[i].daysPresent,
               w, p, r, t, arr[i].paid ? "已缴" : "未缴", arr[i].paidTime);
        sumW += arr[i].waterCents;
        sumP += arr[i].publicElecCents;
        sumR += arr[i].privateElecCents;
        sumT += arr[i].totalCents;
        if (arr[i].paid) { ++paidCnt; paidT += arr[i].totalCents; }
    }
    printSeparator(104);
    formatMoney(sumW, sw, sizeof(sw));
    formatMoney(sumP, sp, sizeof(sp));
    formatMoney(sumR, sr, sizeof(sr));
    formatMoney(sumT, st, sizeof(st));
    formatMoney(paidT, paidStr, sizeof(paidStr));
    printf("合计：水 %s + 公共电 %s + 个人电器电 %s = %s；缴费进度 %d/%d，已缴 %s\n",
           sw, sp, sr, st, paidCnt, n, paidStr);
    printf("核对：水费 %lld 分 + 电费 %lld 分 = 账单合计 %lld 分\n",
           sumW, sumP + sumR, sumT);
    printSeparator(104);
}

static void showRuleCompare(const char *roomNo, const char *month)
{
    RuleCompareOut cmp[C6_MAX_OUT];
    StatsOut stats;
    int n, i;
    long long sumDay = 0, sumAvg = 0, sumWeight = 0;
    n = compareAllocationRules(roomNo, month, cmp, C6_MAX_OUT);
    if (n < 0) { printErr(n == -2 ? ERR_PERM_DENIED : -1); return; }
    printf("\n%s %s 三种分摊规则对比（宿舍 %s）\n", month, "算法对比", roomNo);
    printSeparator(96);
    printf("%-10s %-10s %4s %12s %12s %12s %12s\n",
           "学号", "姓名", "在宿", "按日分摊", "平均分摊", "加权分摊", "加权-平均");
    printSeparator(96);
    for (i = 0; i < n; ++i) {
        char a[32], b[32], c[32], d[32];
        formatMoney(cmp[i].byDayCents, a, sizeof(a));
        formatMoney(cmp[i].byAvgCents, b, sizeof(b));
        formatMoney(cmp[i].byWeightCents, c, sizeof(c));
        formatMoney(cmp[i].diffCents, d, sizeof(d));
        printf("%-10s %-10s %4d %12s %12s %12s %12s\n",
               cmp[i].id, cmp[i].name, cmp[i].daysPresent, a, b, c, d);
        sumDay += cmp[i].byDayCents;
        sumAvg += cmp[i].byAvgCents;
        sumWeight += cmp[i].byWeightCents;
    }
    printSeparator(96);
    printf("三套总额守恒核对：按日 %lld 分 / 平均 %lld 分 / 加权 %lld 分\n",
           sumDay, sumAvg, sumWeight);
    if (collectStats(roomNo, month, &stats) == 0) {
        char paid[32], unpaid[32];
        formatMoney(stats.paidCents, paid, sizeof(paid));
        formatMoney(stats.unpaidCents, unpaid, sizeof(unpaid));
        printf("缴费统计：已缴 %d 人（%s），未缴 %d 人（%s）；宿舍数 %d，抄表记录 %d\n",
               stats.payerCount, paid, stats.unpaidCount, unpaid,
               stats.roomCount, stats.readingCount);
    }
    printSeparator(96);
}

/* 因接口契约不提供 updateReading，修改抄表时在此就地更新并调用 store 双写 */
static int updateExistingReading(const char *roomNo, const char *month,
                                 double w0, double w1, double e0, double e1)
{
    Reading *r;
    if (!hasPermission(g_currentUser, PERM_RECORD_INPUT) || !checkMemberScope(roomNo, NULL)) {
        return ERR_PERM_DENIED;
    }
    if (findRoom(roomNo) == NULL) return -1;
    r = findReadingByMonth(roomNo, month);
    if (r == NULL) return -1;
    if (w0 < 0 || w1 < w0 || e0 < 0 || e1 < e0) return -3;
    r->wPrev = w0;
    r->wCurr = w1;
    r->ePrev = e0;
    r->eCurr = e1;
    return saveCsvAndBackup(g_dataDir) == 0 ? 0 : -4;
}

void showLoginMenu(void)
{
    for (;;) {
        int choice;
        printf("%s%s==============================\n", g_uiClr, g_uiYel);
        printf(" C6 宿舍水电费分摊与账单系统 V3.0\n");
        printf("==============================%s\n", g_uiRst);
        printMenuItem("1.", "登录");
        printMenuItem("2.", "注册");
        printMenuItem("0.", "退出系统");
        if (g_users == NULL) {
            printf("%s提示：当前尚无账号，请先选择 2 注册首个账号。%s\n", g_uiYel, g_uiRst);
        }
        printf("%s", g_uiYel);
        choice = readMenuChoice(2);
        if (choice < 0) { printf("%s", g_uiRst); return; }
        if (choice == 0) {
            if (saveCsvAndBackup(g_dataDir) == 0) printf("数据已保存，系统退出。\n");
            else printf("退出前保存数据失败，请检查数据目录。\n");
            printf("%s", g_uiRst);
            return;
        }
        if (choice == 1) {
            char username[C6_MAX_NAME], pwd[C6_MAX_NAME];
            int rc;
            if (readLine("用户名：", username, sizeof(username)) != 0) { printf("%s", g_uiRst); return; }
            if (readLine("密码：", pwd, sizeof(pwd)) != 0) { printf("%s", g_uiRst); return; }
            rc = loginUser(username, pwd, NULL);
            if (rc == 0) {
                printf("登录成功，欢迎你，%s！当前角色：%s，宿舍：%s\n",
                       username,
                       g_currentUser->role == ROLE_ADMIN ? "管理员" :
                       (g_currentUser->role == ROLE_MEMBER ? "宿舍成员" : "系统维护者"),
                       g_activeRoomNo[0] ? g_activeRoomNo : "未选择");
                showMainMenu();
            } else if (rc == -1) {
                printf("用户名不存在，请检查用户名（不要带空格）或先选择 2 注册。\n");
            } else {
                printf("密码错误，请重新输入（需与注册密码完全一致）。\n");
            }
        } else {
            char username[C6_MAX_NAME], pwd[C6_MAX_NAME], confirm[C6_MAX_NAME], room[C6_MAX_ROOM];
            int role = 0, rc;
            if (readLine("新用户名（成员请使用本人学号）：", username, sizeof(username)) != 0) { printf("%s", g_uiRst); return; }
            if (readLine("密码（6~31 位）：", pwd, sizeof(pwd)) != 0) { printf("%s", g_uiRst); return; }
            if (readLine("确认密码：", confirm, sizeof(confirm)) != 0) { printf("%s", g_uiRst); return; }
            if (readInt("角色（0 管理员 / 1 宿舍成员 / 2 系统维护者）：", &role) != 0) { printf("%s", g_uiRst); return; }
            room[0] = '\0';
            if (role == ROLE_MEMBER) {
                if (readLine("所属宿舍号：", room, sizeof(room)) != 0) { printf("%s", g_uiRst); return; }
            }
            rc = registerUser(username, pwd, confirm, role, room);
            if (rc == 0) printf("注册成功（用户名：%s），请选择 1 登录。\n", username);
            else printErr(rc);
        }
        printf("%s", g_uiRst);
    }
}

void showMainMenu(void)
{
    for (;;) {
        int choice;
        printf("%s%s========== 管理主菜单（宿舍 %s）==========%s\n",
               g_uiClr, g_uiYel, g_activeRoomNo[0] ? g_activeRoomNo : "未选择", g_uiRst);
        if (isAdminSide()) {
            printMenuItem(" 1.", "设置指定宿舍计费参数");
            printMenuItem(" 2.", "宿舍管理（新增/修改/删除/查询）");
            printMenuItem(" 3.", "学生档案维护");
            printMenuItem(" 4.", "个人电器登记与删除");
        }
        printMenuItem(" 5.", "离宿区间与在寝标记（成员仅本人）");
        if (isAdminSide()) {
            printMenuItem(" 6.", "月度抄表录入与修改");
            printMenuItem(" 7.", "生成当月账单（最大余数法分摊）");
        }
        printMenuItem(" 8.", "查询账单与导出报表");
        if (g_currentUser->role != ROLE_MAINTAINER) printMenuItem(" 9.", "缴费确认（成员仅本人）");
        printMenuItem("10.", "算法对比与统计");
        if (isAdminSide()) {
            printMenuItem("11.", "立即备份全部数据到 txt");
            printMenuItem("12.", "从 txt 备份恢复数据");
            printMenuItem("13.", "切换当前宿舍");
        }
        printMenuItem(" 0.", "退出登录");
        if (!isMember() && g_rooms == NULL) {
            printf("%s提示：当前尚无宿舍，请先选择 2 宿舍管理 → 1 新增宿舍。%s\n", g_uiYel, g_uiRst);
        }
        printf("%s", g_uiYel);
        choice = readMenuChoice(13);
        if (choice < 0 || choice == 0) { printf("%s", g_uiRst); return; }

        switch (choice) {
        case 1: { /* 设置宿舍计费参数 */
            char room[C6_MAX_ROOM], tmp[80];
            double wp, ep, ratio;
            Room *rm;
            if (!isAdminSide()) { printErr(ERR_PERM_DENIED); break; }
            inputRoomNo("宿舍号", room, sizeof(room));
            rm = findRoom(room);
            if (rm == NULL) { printErr(-1); break; }
            if (readDouble("水单价（元/吨）：", &wp) != 0) { printf("%s", g_uiRst); return; }
            if (readDouble("电单价（元/度）：", &ep) != 0) { printf("%s", g_uiRst); return; }
            snprintf(tmp, sizeof(tmp), "公共用电占比 α（当前 %.2f）：", rm->publicRatio);
            if (readDouble(tmp, &ratio) != 0) { printf("%s", g_uiRst); return; }
            {
                int rc = setRoomConfig(room, wp, ep, ratio);
                if (rc == 0) printf("宿舍 %s 参数已更新。\n", room);
                else printErr(rc);
            }
            break;
        }
        case 2: { /* 宿舍管理 */
            int op;
            char room[C6_MAX_ROOM], building[C6_MAX_NAME];
            int capacity;
            double wp, ep, ratio;
            if (!isAdminSide()) { printErr(ERR_PERM_DENIED); break; }
            printf("%s1.%s 新增宿舍  %s2.%s 修改宿舍  %s3.%s 删除宿舍  %s4.%s 宿舍列表  %s0.%s 返回%s：",
                   g_uiYel, g_uiGrn, g_uiYel, g_uiGrn, g_uiYel, g_uiGrn,
                   g_uiYel, g_uiGrn, g_uiYel, g_uiGrn, g_uiYel);
            op = readMenuChoice(4);
            if (op < 0) { printf("%s", g_uiRst); return; }
            if (op == 0) break;
            if (op == 4) {
                Room *rooms[C6_MAX_ROOM];
                int cnt = listRooms(rooms, C6_MAX_ROOM), i;
                if (cnt < 0) { printErr(-1); break; }
                printf("宿舍列表（共 %d 间）：\n", cnt);
                for (i = 0; i < cnt; ++i) {
                    printf("  %-10s %-12s 床位 %d  水 %.2f 元/吨  电 %.2f 元/度  α=%.2f\n",
                           rooms[i]->roomNo, rooms[i]->building, rooms[i]->capacity,
                           rooms[i]->waterPrice, rooms[i]->elecPrice, rooms[i]->publicRatio);
                }
                break;
            }
            if (readLine("宿舍号：", room, sizeof(room)) != 0) { printf("%s", g_uiRst); return; }
            if (op == 3) {
                int rc = deleteRoom(room);
                if (rc == 0) printf("宿舍 %s 已删除。\n", room);
                else printErr(rc);
                break;
            }
            if (readLine("楼栋：", building, sizeof(building)) != 0) { printf("%s", g_uiRst); return; }
            if (readInt("床位数（1~8）：", &capacity) != 0) { printf("%s", g_uiRst); return; }
            if (readDouble("水单价（元/吨）：", &wp) != 0) { printf("%s", g_uiRst); return; }
            if (readDouble("电单价（元/度）：", &ep) != 0) { printf("%s", g_uiRst); return; }
            if (readDouble("公共占比 α（0~1）：", &ratio) != 0) { printf("%s", g_uiRst); return; }
            {
                int rc = (op == 1) ? addRoom(room, building, capacity, wp, ep, ratio)
                                   : updateRoom(room, building, capacity, wp, ep, ratio);
                if (rc == 0) printf("宿舍 %s %s成功。\n", room, op == 1 ? "新增" : "修改");
                else printErr(rc);
            }
            break;
        }
        case 3: { /* 学生档案 */
            int op;
            char room[C6_MAX_ROOM], id[C6_MAX_ID], name[C6_MAX_NAME];
            int bed;
            if (!isAdminSide()) { printErr(ERR_PERM_DENIED); break; }
            printf("%s1.%s 新增学生  %s2.%s 删除学生  %s0.%s 返回%s：",
                   g_uiYel, g_uiGrn, g_uiYel, g_uiGrn, g_uiYel, g_uiGrn, g_uiYel);
            op = readMenuChoice(2);
            if (op < 0) { printf("%s", g_uiRst); return; }
            if (op == 0) break;
            inputRoomNo("宿舍号", room, sizeof(room));
            if (readLine("学号：", id, sizeof(id)) != 0) { printf("%s", g_uiRst); return; }
            if (op == 2) {
                int rc = deleteStudent(room, id);
                if (rc == 0) printf("学生 %s 已删除。\n", id);
                else printErr(rc);
                break;
            }
            if (readLine("姓名：", name, sizeof(name)) != 0) { printf("%s", g_uiRst); return; }
            if (readInt("床位号：", &bed) != 0) { printf("%s", g_uiRst); return; }
            {
                int rc = addStudent(room, id, name, bed);
                if (rc == 0) printf("学生 %s 已新增到宿舍 %s。\n", id, room);
                else printErr(rc);
            }
            break;
        }
        case 4: { /* 个人电器 */
            int op;
            char room[C6_MAX_ROOM], id[C6_MAX_ID], name[C6_MAX_NAME];
            double power, hours;
            if (!isAdminSide()) { printErr(ERR_PERM_DENIED); break; }
            printf("%s1.%s 登记电器  %s2.%s 删除电器  %s0.%s 返回%s：",
                   g_uiYel, g_uiGrn, g_uiYel, g_uiGrn, g_uiYel, g_uiGrn, g_uiYel);
            op = readMenuChoice(2);
            if (op < 0) { printf("%s", g_uiRst); return; }
            if (op == 0) break;
            inputRoomNo("宿舍号", room, sizeof(room));
            if (readLine("学号：", id, sizeof(id)) != 0) { printf("%s", g_uiRst); return; }
            if (readLine("电器名称：", name, sizeof(name)) != 0) { printf("%s", g_uiRst); return; }
            if (op == 1) {
                if (readDouble("额定功率（W）：", &power) != 0) { printf("%s", g_uiRst); return; }
                if (readDouble("日均使用小时（0~24）：", &hours) != 0) { printf("%s", g_uiRst); return; }
                {
                    int rc = addAppliance(room, id, name, power, hours);
                    if (rc == 0) printf("电器 %s 已登记。\n", name);
                    else printErr(rc);
                }
            } else {
                int rc = deleteAppliance(room, id, name);
                if (rc == 0) printf("电器 %s 已删除。\n", name);
                else printErr(rc);
            }
            break;
        }
        case 5: { /* 离宿区间与逐日在寝 */
            int op;
            char room[C6_MAX_ROOM], id[C6_MAX_ID], month[C6_MAX_MONTH];
            printf("%s1.%s 录入离宿区间  %s2.%s 删除离宿区间  %s3.%s 逐日在寝标记  %s4.%s 整月在寝设置  %s0.%s 返回%s：",
                   g_uiYel, g_uiGrn, g_uiYel, g_uiGrn, g_uiYel, g_uiGrn,
                   g_uiYel, g_uiGrn, g_uiYel, g_uiGrn, g_uiYel);
            op = readMenuChoice(4);
            if (op < 0) { printf("%s", g_uiRst); return; }
            if (op == 0) break;
            inputRoomNo("宿舍号", room, sizeof(room));
            inputStudentId("学号：", id, sizeof(id), 1);
            if (readLine("月份（YYYY-MM）：", month, sizeof(month)) != 0) { printf("%s", g_uiRst); return; }
            if (op == 1 || op == 2) {
                if (op == 1) {
                    int s, e, rc;
                    if (readInt("离宿起始日：", &s) != 0) { printf("%s", g_uiRst); return; }
                    if (readInt("离宿结束日：", &e) != 0) { printf("%s", g_uiRst); return; }
                    rc = addLeaveSpan(room, month, id, s, e);
                    if (rc == 0) printf("离宿区间已登记。\n");
                    else printErr(rc);
                } else {
                    int idx, rc;
                    printf("请输入该生该月离宿区间序号（从 1 开始，可查看 data/leaves.csv）。\n");
                    if (readInt("序号：", &idx) != 0) { printf("%s", g_uiRst); return; }
                    rc = deleteLeaveSpan(room, month, id, idx);
                    if (rc == 0) printf("离宿区间已删除。\n");
                    else printErr(rc);
                }
            } else if (op == 3) {
                int day, onDuty, rc;
                if (readInt("日期（1~31）：", &day) != 0) { printf("%s", g_uiRst); return; }
                if (readInt("在寝状态（1 在寝 / 0 不在寝）：", &onDuty) != 0) { printf("%s", g_uiRst); return; }
                rc = setDailyPresence(room, id, month, day, onDuty);
                if (rc == 0) printf("%s %d 日在寝标记已更新。\n", month, day);
                else printErr(rc);
            } else {
                int onDuty, rc;
                if (readInt("整月在寝设置（1 全在寝 / 0 全离宿）：", &onDuty) != 0) { printf("%s", g_uiRst); return; }
                rc = setAllPresence(room, id, month, onDuty);
                if (rc == 0) printf("%s 整月在寝标记已更新。\n", month);
                else printErr(rc);
            }
            break;
        }
        case 6: { /* 月度抄表 */
            int op;
            char room[C6_MAX_ROOM], month[C6_MAX_MONTH];
            double w0, w1, e0, e1;
            int rc;
            if (!isAdminSide()) { printErr(ERR_PERM_DENIED); break; }
            printf("%s1.%s 录入月度抄表  %s2.%s 修改月度抄表  %s0.%s 返回%s：",
                   g_uiYel, g_uiGrn, g_uiYel, g_uiGrn, g_uiYel, g_uiGrn, g_uiYel);
            op = readMenuChoice(2);
            if (op < 0) { printf("%s", g_uiRst); return; }
            if (op == 0) break;
            inputRoomNo("宿舍号", room, sizeof(room));
            if (readLine("月份（YYYY-MM）：", month, sizeof(month)) != 0) { printf("%s", g_uiRst); return; }
            if (op == 2 && findReadingByMonth(room, month) == NULL) {
                printf("该宿舍该月尚无抄表记录，请先选择录入。\n");
                break;
            }
            if (readDouble("水表上月读数（吨）：", &w0) != 0) { printf("%s", g_uiRst); return; }
            if (readDouble("水表本月读数（吨）：", &w1) != 0) { printf("%s", g_uiRst); return; }
            if (readDouble("电表上月读数（度）：", &e0) != 0) { printf("%s", g_uiRst); return; }
            if (readDouble("电表本月读数（度）：", &e1) != 0) { printf("%s", g_uiRst); return; }
            rc = (op == 1) ? addReading(room, month, w0, w1, e0, e1)
                           : updateExistingReading(room, month, w0, w1, e0, e1);
            if (rc == 0) printf("%s %s 抄表已保存并双份落盘。\n", room, month);
            else if (rc == -3) printf("操作失败：读数不能为负且本月读数不得小于上月读数。\n");
            else printErr(rc);
            break;
        }
        case 7: { /* 生成账单 */
            char room[C6_MAX_ROOM], month[C6_MAX_MONTH];
            BillOut out[C6_MAX_OUT];
            int cnt;
            if (!isAdminSide()) { printErr(ERR_PERM_DENIED); break; }
            inputRoomNo("结算宿舍号", room, sizeof(room));
            if (readLine("结算月份（YYYY-MM）：", month, sizeof(month)) != 0) { printf("%s", g_uiRst); return; }
            {
                int rc = generateBills(room, month);
                if (rc != 0) { printErr(rc); break; }
            }
            cnt = queryBillsByMonth(room, month, out, C6_MAX_OUT);
            if (cnt > 0) {
                char title[128];
                snprintf(title, sizeof(title), "%s %s 月度账单明细", room, month);
                printBillTable(out, cnt, title);
            }
            break;
        }
        case 8: { /* 查询与导出 */
            int op;
            printf("%s1.%s 按月份查询  %s2.%s 按学号查询  %s3.%s 导出月度文本报表  %s0.%s 返回%s：",
                   g_uiYel, g_uiGrn, g_uiYel, g_uiGrn, g_uiYel, g_uiGrn, g_uiYel, g_uiGrn, g_uiYel);
            op = readMenuChoice(3);
            if (op < 0) { printf("%s", g_uiRst); return; }
            if (op == 0) break;
            if (op == 1 || op == 3) {
                char room[C6_MAX_ROOM], month[C6_MAX_MONTH];
                inputRoomNo("宿舍号", room, sizeof(room));
                if (readLine("月份（YYYY-MM）：", month, sizeof(month)) != 0) { printf("%s", g_uiRst); return; }
                if (op == 1) {
                    BillOut out[C6_MAX_OUT];
                    int cnt = queryBillsByMonth(room, month, out, C6_MAX_OUT);
                    if (cnt < 0) printErr(cnt);
                    else if (cnt == 0) printf("%s %s 暂无账单记录。\n", room, month);
                    else {
                        char title[128];
                        snprintf(title, sizeof(title), "%s %s 月度账单明细", room, month);
                        printBillTable(out, cnt, title);
                    }
                } else {
                    char path[256], defPath[256];
                    snprintf(defPath, sizeof(defPath), "report_%s_%s.txt", room, month);
                    printf("输出路径（直接回车使用默认 %s）：", defPath);
                    if (readLine("", path, sizeof(path)) != 0) { printf("%s", g_uiRst); return; }
                    if (path[0] == '\0') snprintf(path, sizeof(path), "%s", defPath);
                    {
                        int rc = exportMonthReport(room, month, path);
                        if (rc == 0) printf("报表已导出：%s\n", path);
                        else printErr(rc);
                    }
                }
            } else {
                char id[C6_MAX_ID];
                BillOut out[C6_MAX_OUT];
                int cnt;
                inputStudentId("学号：", id, sizeof(id), 0);
                cnt = queryBillsByStudent(id, out, C6_MAX_OUT);
                if (cnt < 0) printErr(cnt);
                else if (cnt == 0) printf("学号 %s 暂无账单记录。\n", id);
                else {
                    char title[64];
                    snprintf(title, sizeof(title), "学号 %s 各月账单", id);
                    printBillTable(out, cnt, title);
                }
            }
            break;
        }
        case 9: { /* 缴费确认 */
            char room[C6_MAX_ROOM], month[C6_MAX_MONTH], id[C6_MAX_ID];
            int rc;
            if (g_currentUser->role == ROLE_MAINTAINER) { printErr(ERR_PERM_DENIED); break; }
            inputRoomNo("宿舍号", room, sizeof(room));
            if (readLine("账单月份（YYYY-MM）：", month, sizeof(month)) != 0) { printf("%s", g_uiRst); return; }
            inputStudentId("学号：", id, sizeof(id), 1);
            rc = markBillPaid(room, month, id, g_currentUser);
            if (rc == 0) printf("%s %s %s 缴费已确认。\n", room, month, id);
            else if (rc == -2) printf("该账单已缴费，无需重复确认。\n");
            else printErr(rc);
            break;
        }
        case 10: { /* 算法对比与统计 */
            char room[C6_MAX_ROOM], month[C6_MAX_MONTH];
            inputRoomNo("宿舍号", room, sizeof(room));
            if (readLine("月份（YYYY-MM）：", month, sizeof(month)) != 0) { printf("%s", g_uiRst); return; }
            showRuleCompare(room, month);
            break;
        }
        case 11:
            if (!isAdminSide()) { printErr(ERR_PERM_DENIED); break; }
            if (backupAllToTxt(g_dataDir) == 0) printf("已立即备份全部数据到 data/backup/。\n");
            else printf("备份失败，请检查 data/backup/ 目录。\n");
            break;
        case 12: {
            char confirm[16];
            if (!isAdminSide()) { printErr(ERR_PERM_DENIED); break; }
            printf("警告：将用 txt 备份覆盖内存数据与 CSV 主文件，确认继续？(输入 yes 确认)：");
            if (readLine("", confirm, sizeof(confirm)) != 0) { printf("%s", g_uiRst); return; }
            if (strcmp(confirm, "yes") != 0 && strcmp(confirm, "YES") != 0) {
                printf("已取消恢复。\n");
            } else if (restoreAllFromTxt(g_dataDir) == 0) {
                printf("已从 txt 备份恢复，并同步覆盖 CSV 主文件。\n");
            } else {
                printf("恢复失败：备份缺失或损坏，原内存数据未变。\n");
            }
            break;
        }
        case 13: {
            char room[C6_MAX_ROOM];
            if (!isAdminSide()) { printErr(ERR_PERM_DENIED); break; }
            if (readLine("切换到宿舍号：", room, sizeof(room)) != 0) { printf("%s", g_uiRst); return; }
            if (findRoom(room) == NULL) { printf("宿舍 %s 不存在。\n", room); break; }
            snprintf(g_activeRoomNo, sizeof(g_activeRoomNo), "%s", room);
            printf("当前宿舍已切换为 %s。\n", room);
            break;
        }
        default:
            printErr(ERR_PERM_DENIED);
            break;
        }
        printf("%s", g_uiRst);
    }
}
