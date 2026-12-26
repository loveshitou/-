#ifndef C6_MENU_H
#define C6_MENU_H


#ifdef __cplusplus
extern "C" {
#endif
/* 菜单调度模块：登录注册菜单与扁平化管理主菜单 */

/* 表 3-21 menu.h 函数声明（3 个；main 定义于 src/main.c） */
int readMenuChoice(int maxOption);
void showLoginMenu(void);
void showMainMenu(void);

#ifdef __cplusplus
}
#endif

#endif
