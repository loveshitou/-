#ifndef C6_AUTH_H
#define C6_AUTH_H


#ifdef __cplusplus
extern "C" {
#endif
#include "common.h"

/* 账号与权限模块：FR-00 登录注册、三角色权限与宿舍选择 */

unsigned int hashPassword(const char *plain);
User *findUser(const char *username);
int registerUser(const char *username, const char *pwd, const char *pwdConfirm,
                 int role, const char *roomNo);
int loginUser(const char *username, const char *pwd, User **outUser);
int hasPermission(const User *u, Permission perm);
int selectActiveRoom(const User *u, char *outRoomNo, int size);
int checkMemberScope(const char *roomNo, const char *id);

#ifdef __cplusplus
}
#endif

#endif
