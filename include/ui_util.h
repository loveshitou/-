#ifndef C6_UI_UTIL_H
#define C6_UI_UTIL_H


#ifdef __cplusplus
extern "C" {
#endif
#include <stdio.h>
#include "model.h"

/* 输入与显示工具：可整体替换为 GUI 实现 */

extern const char *g_uiClr;         /* 清屏并归位光标 */
extern const char *g_uiYel;         /* 黄色：数字与显示内容 */
extern const char *g_uiGrn;         /* 绿色：选项文字 */
extern const char *g_uiRst;         /* 重置颜色 */

void initConsoleUI(void);
void showStartupNotice(int migrated, int loadFailed);
void clearInputBuffer(void);
int readInt(const char *prompt, int *out);
int readDouble(const char *prompt, double *out);
int readLine(const char *prompt, char *buf, int size);
int isValidMonth(const char *month);
int daysInMonth(const char *month);
int parseCsvLine(char *line, char *fields[], int maxFields);
void formatMoney(long long cents, char *out, int size);
void printSeparator(int width);
void pauseScreen(void);
int getPermissionErrorText(int errCode, char *out, int size);

#ifdef __cplusplus
}
#endif

#endif
