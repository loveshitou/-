#include "auth.h"
#include "store.h"
#include <ctype.h>

static int validUsername(const char *s)
{
    size_t len;
    if (s == NULL) return 0;
    len = strlen(s);
    if (len < 1 || len >= C6_MAX_NAME) return 0;
    while (*s) {
        unsigned char c = (unsigned char)*s++;
        if (c == ',' || c == '|' || isspace(c) || iscntrl(c)) return 0;
    }
    return 1;
}

static int validPassword(const char *s)
{
    size_t len;
    if (s == NULL) return 0;
    len = strlen(s);
    if (len < 6 || len > 31) return 0;
    while (*s) {
        unsigned char c = (unsigned char)*s++;
        if (c == ',' || c == '|' || iscntrl(c)) return 0;
    }
    return 1;
}

unsigned int hashPassword(const char *plain)
{
    unsigned int h = 2166136261u; /* FNV-1a 32 位教学级散列 */
    if (plain == NULL) return 0;
    while (*plain) {
        h ^= (unsigned char)*plain++;
        h *= 16777619u;
    }
    return h;
}

User *findUser(const char *username)
{
    User *u;
    if (username == NULL) return NULL;
    for (u = g_users; u != NULL; u = u->next) {
        if (strcmp(u->username, username) == 0) return u;
    }
    return NULL;
}

int hasPermission(const User *u, Permission perm)
{
    if (u == NULL) return 0;
    switch (perm) {
    case PERM_ROOM_MANAGE:
    case PERM_MEMBER_MANAGE:
    case PERM_RECORD_INPUT:
    case PERM_BILL_GENERATE:
    case PERM_DATA_BACKUP:
    case PERM_VIEW_ALL:
        return (u->role == ROLE_ADMIN || u->role == ROLE_MAINTAINER) ? 1 : 0;
    case PERM_BILL_PAY:
        return (u->role == ROLE_ADMIN) ? 1 : 0;
    case PERM_VIEW_OWN:
        return 1;
    case PERM_SELF_PRESENCE:
    case PERM_SELF_PAY:
        return (u->role == ROLE_MEMBER || u->role == ROLE_ADMIN) ? 1 : 0;
    default:
        return 0;
    }
}

/* 成员数据隔离：强制限定在本宿舍与本人（成员用户名即学号绑定） */
int checkMemberScope(const char *roomNo, const char *id)
{
    const User *u = g_currentUser;
    if (u == NULL || u->role != ROLE_MEMBER) return 1;
    if (roomNo != NULL && strcmp(u->roomNo, roomNo) != 0) return 0;
    if (id != NULL && strcmp(u->username, id) != 0) return 0;
    return 1;
}

int selectActiveRoom(const User *u, char *outRoomNo, int size)
{
    if (u == NULL || outRoomNo == NULL || size <= 0) return -1;
    if (u->role == ROLE_MEMBER) {
        if (u->roomNo[0] == '\0' || (int)strlen(u->roomNo) + 1 > size) return -1;
        snprintf(outRoomNo, (size_t)size, "%s", u->roomNo);
        return 0;
    }
    if (g_activeRoomNo[0] != '\0' && findRoom(g_activeRoomNo) != NULL) {
        if ((int)strlen(g_activeRoomNo) + 1 > size) return -1;
        snprintf(outRoomNo, (size_t)size, "%s", g_activeRoomNo);
        return 0;
    }
    if (g_rooms != NULL) {
        if ((int)strlen(g_rooms->roomNo) + 1 > size) return -1;
        snprintf(outRoomNo, (size_t)size, "%s", g_rooms->roomNo);
        return 0;
    }
    return -1;
}

int registerUser(const char *username, const char *pwd, const char *pwdConfirm,
                 int role, const char *roomNo)
{
    User *u, **tail;
    if (!validUsername(username)) return -2;
    if (findUser(username) != NULL) return -1;
    if (!validPassword(pwd)) return -3;
    if (pwdConfirm == NULL || strcmp(pwd, pwdConfirm) != 0) return -4;
    /* 安全修复：自助注册仅允许宿舍成员，且用户名须为已建档学号，禁止自行注册管理员/维护者 */
    if (role != ROLE_MEMBER) return -5;
    {
        Student *stu = findStudent(username);
        if (stu == NULL) return -5;
        if (roomNo != NULL && roomNo[0] != '\0' && strcmp(stu->roomNo, roomNo) != 0) return -5;
        u = (User *)calloc(1, sizeof(User));
        if (u == NULL) return -6;
        snprintf(u->username, sizeof(u->username), "%s", username);
        snprintf(u->passHash, sizeof(u->passHash), "%08X", hashPassword(pwd));
        u->role = ROLE_MEMBER;
        snprintf(u->roomNo, sizeof(u->roomNo), "%s", stu->roomNo);
    }
    tail = &g_users;
    while (*tail != NULL) tail = &(*tail)->next;
    *tail = u;
    if (saveCsvAndBackup(g_dataDir) != 0) {
        User **p = &g_users;
        while (*p != u) p = &(*p)->next;
        *p = u->next;
        free(u);
        return -6;
    }
    return 0;
}

int loginUser(const char *username, const char *pwd, User **outUser)
{
    User *u;
    char hashBuf[16];
    char active[C6_MAX_ROOM];
    if (username == NULL || pwd == NULL) return -1;
    u = findUser(username);
    if (u == NULL) return -1;
    snprintf(hashBuf, sizeof(hashBuf), "%08X", hashPassword(pwd));
    if (strcmp(u->passHash, hashBuf) != 0) return -2;
    g_currentUser = u;
    if (selectActiveRoom(u, active, (int)sizeof(active)) == 0) {
        snprintf(g_activeRoomNo, sizeof(g_activeRoomNo), "%s", active);
    } else {
        g_activeRoomNo[0] = '\0';
    }
    if (outUser != NULL) *outUser = u;
    return 0;
}
