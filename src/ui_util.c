#include "ui_util.h"
#include <ctype.h>
#include <float.h>
#include <limits.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#endif

const char *g_uiClr = "";
const char *g_uiYel = "";
const char *g_uiGrn = "";
const char *g_uiRst = "";

void initConsoleUI(void)
{
    int enable = 0;
#ifdef _WIN32
    system("chcp 65001 >nul");
    {
        HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode = 0;
        if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode)) {
            if (SetConsoleMode(h, mode | 0x0004)) enable = 1;
        }
    }
#endif
    if (!enable && (getenv("WT_SESSION") != NULL || getenv("TERM") != NULL)) enable = 1;
    if (enable) {
        g_uiClr = "\033[2J\033[H";
        g_uiYel = "\033[33m";
        g_uiGrn = "\033[32m";
        g_uiRst = "\033[0m";
    }
}

static int readRawLine(char *buf, int size, int *tooLong)
{
    int i = 0;
    int c;
    *tooLong = 0;
    if (buf == NULL || size <= 0) return -1;
    while ((c = getchar()) != EOF) {
        if (c == '\n') break;
        if (i < size - 1) buf[i++] = (char)c;
        else *tooLong = 1;
    }
    if (c == EOF && i == 0) return -1;
    buf[i] = '\0';
    return 0;
}

void showStartupNotice(int migrated, int loadFailed)
{
    if (migrated) printf("检测到 V2.2 旧格式数据，已自动迁移为 V3.0（旧文件备份为 *.csv.v2）。\n");
    if (loadFailed) printf("警告：数据载入出现异常，已按空数据集启动。\n");
}

void clearInputBuffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

int readInt(const char *prompt, int *out)
{
    char buf[256];
    int tooLong;
    if (out == NULL) return -1;
    for (;;) {
        char *p, *end;
        long v;
        if (prompt != NULL) { printf("%s", prompt); fflush(stdout); }
        if (readRawLine(buf, (int)sizeof(buf), &tooLong) != 0) return -1;
        if (tooLong) { printf("输入过长，请重新输入。\n"); continue; }
        p = buf;
        while (*p && isspace((unsigned char)*p)) ++p;
        if (*p == '\0') { printf("输入不能为空，请重新输入。\n"); continue; }
        v = strtol(p, &end, 10);
        while (*end && isspace((unsigned char)*end)) ++end;
        if (p == end || *end != '\0' || v < INT_MIN || v > INT_MAX) {
            printf("输入无效，请输入整数。\n");
            continue;
        }
        *out = (int)v;
        return 0;
    }
}

int readDouble(const char *prompt, double *out)
{
    char buf[256];
    int tooLong;
    if (out == NULL) return -1;
    for (;;) {
        char *p, *end;
        double v;
        if (prompt != NULL) { printf("%s", prompt); fflush(stdout); }
        if (readRawLine(buf, (int)sizeof(buf), &tooLong) != 0) return -1;
        if (tooLong) { printf("输入过长，请重新输入。\n"); continue; }
        p = buf;
        while (*p && isspace((unsigned char)*p)) ++p;
        if (*p == '\0') { printf("输入不能为空，请重新输入。\n"); continue; }
        v = strtod(p, &end);
        while (*end && isspace((unsigned char)*end)) ++end;
        if (p == end || *end != '\0' || !(v == v) || v <= -DBL_MAX || v >= DBL_MAX) {
            printf("输入无效，请输入有效数字。\n");
            continue;
        }
        *out = v;
        return 0;
    }
}

int readLine(const char *prompt, char *buf, int size)
{
    int tooLong;
    if (buf == NULL || size <= 0) return -1;
    buf[0] = '\0';
    if (prompt != NULL) { printf("%s", prompt); fflush(stdout); }
    if (readRawLine(buf, size, &tooLong) != 0) return -1;
    if (tooLong) printf("输入过长，已自动截断。\n");
    return 0;
}

int isValidMonth(const char *month)
{
    int year, mon;
    if (month == NULL || strlen(month) != 7 || month[4] != '-') return 0;
    if (!isdigit((unsigned char)month[0]) || !isdigit((unsigned char)month[1]) ||
        !isdigit((unsigned char)month[2]) || !isdigit((unsigned char)month[3]) ||
        !isdigit((unsigned char)month[5]) || !isdigit((unsigned char)month[6])) return 0;
    year = (month[0] - '0') * 1000 + (month[1] - '0') * 100 +
           (month[2] - '0') * 10 + (month[3] - '0');
    mon = (month[5] - '0') * 10 + (month[6] - '0');
    return (year >= 2000 && year <= 2099 && mon >= 1 && mon <= 12) ? 1 : 0;
}

int daysInMonth(const char *month)
{
    static const int mdays[13] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int year, mon, leap;
    if (!isValidMonth(month)) return -1;
    year = (month[0] - '0') * 1000 + (month[1] - '0') * 100 +
           (month[2] - '0') * 10 + (month[3] - '0');
    mon = (month[5] - '0') * 10 + (month[6] - '0');
    leap = ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0);
    return (mon == 2 && leap) ? 29 : mdays[mon];
}

int parseCsvLine(char *line, char *fields[], int maxFields)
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
        if (*p == ',') {
            *p = '\0';
            if (n >= maxFields) return -1;
            fields[n++] = p + 1;
        }
    }
    return n;
}

void formatMoney(long long cents, char *out, int size)
{
    long long absCents = cents < 0 ? -cents : cents;
    if (out == NULL || size <= 0) return;
    if (cents < 0) snprintf(out, (size_t)size, "-¥%lld.%02lld", absCents / 100, absCents % 100);
    else snprintf(out, (size_t)size, "¥%lld.%02lld", absCents / 100, absCents % 100);
}

void printSeparator(int width)
{
    int i;
    if (width <= 0) return;
    for (i = 0; i < width; ++i) putchar('-');
    putchar('\n');
}

void pauseScreen(void)
{
    char buf[16];
    printf("\n按回车键继续...");
    fflush(stdout);
    if (fgets(buf, (int)sizeof(buf), stdin) == NULL) clearInputBuffer();
}

int getPermissionErrorText(int errCode, char *out, int size)
{
    const char *msg;
    if (out == NULL || size <= 0) return -1;
    if (errCode == ERR_PERM_DENIED) msg = "当前角色无权执行该操作";
    else msg = "操作失败，请检查输入或数据状态";
    if ((int)strlen(msg) + 1 > size) return -1;
    snprintf(out, (size_t)size, "%s", msg);
    return 0;
}
