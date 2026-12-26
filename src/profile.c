#include "profile.h"
#include "auth.h"
#include "store.h"
#include <ctype.h>

static int validText(const char *s, int maxLen)
{
    if (s == NULL || s[0] == '\0' || (int)strlen(s) >= maxLen) return 0;
    while (*s) {
        unsigned char c = (unsigned char)*s++;
        if (c == ',' || c == '|' || iscntrl(c)) return 0;   /* CSV 与 txt 备份分隔符均需禁用 */
    }
    return 1;
}

static int validId(const char *s)
{
    if (!validText(s, C6_MAX_ID)) return 0;
    while (*s) {
        if (isspace((unsigned char)*s++)) return 0;
    }
    return 1;
}

static int validRoomParams(const char *building, int capacity,
                           double wp, double ep, double ratio)
{
    return validText(building, C6_MAX_NAME) && capacity >= 1 && capacity <= 8 &&
           wp > 0 && ep > 0 && ratio >= 0 && ratio <= 1;
}

int setRoomConfig(const char *roomNo, double wp, double ep, double ratio)
{
    Room *rm;
    if (!hasPermission(g_currentUser, PERM_ROOM_MANAGE)) return ERR_PERM_DENIED;
    rm = findRoom(roomNo);
    if (rm == NULL) return -1;
    if (wp <= 0 || ep <= 0 || ratio < 0 || ratio > 1) return -2;
    rm->waterPrice = wp;
    rm->elecPrice = ep;
    rm->publicRatio = ratio;
    return saveCsvAndBackup(g_dataDir) == 0 ? 0 : -4;
}

int addRoom(const char *roomNo, const char *building, int capacity,
            double wp, double ep, double ratio)
{
    Room *rm, **tail;
    if (!hasPermission(g_currentUser, PERM_ROOM_MANAGE)) return ERR_PERM_DENIED;
    if (!validText(roomNo, C6_MAX_ROOM) || !validRoomParams(building, capacity, wp, ep, ratio)) return -2;
    if (findRoom(roomNo) != NULL) return -1;
    rm = (Room *)calloc(1, sizeof(Room));
    if (rm == NULL) return -4;
    snprintf(rm->roomNo, sizeof(rm->roomNo), "%s", roomNo);
    snprintf(rm->building, sizeof(rm->building), "%s", building);
    rm->capacity = capacity;
    rm->waterPrice = wp;
    rm->elecPrice = ep;
    rm->publicRatio = ratio;
    tail = &g_rooms;
    while (*tail != NULL) tail = &(*tail)->next;
    *tail = rm;
    if (saveCsvAndBackup(g_dataDir) != 0) {
        Room **p = &g_rooms;
        while (*p != rm) p = &(*p)->next;
        *p = rm->next;
        free(rm);
        return -4;
    }
    return 0;
}

int updateRoom(const char *roomNo, const char *building, int capacity,
               double wp, double ep, double ratio)
{
    Room *rm;
    Student *s;
    if (!hasPermission(g_currentUser, PERM_ROOM_MANAGE)) return ERR_PERM_DENIED;
    rm = findRoom(roomNo);
    if (rm == NULL) return -1;
    if (!validRoomParams(building, capacity, wp, ep, ratio)) return -2;
    for (s = g_students; s != NULL; s = s->next) {
        if (strcmp(s->roomNo, roomNo) == 0 && s->bedNo > capacity) return -2;
    }
    snprintf(rm->building, sizeof(rm->building), "%s", building);
    rm->capacity = capacity;
    rm->waterPrice = wp;
    rm->elecPrice = ep;
    rm->publicRatio = ratio;
    return saveCsvAndBackup(g_dataDir) == 0 ? 0 : -4;
}

static int roomHasData(const char *roomNo)
{
    Student *s;
    Bill *b;
    for (s = g_students; s != NULL; s = s->next) {
        if (strcmp(s->roomNo, roomNo) == 0) return 1;
    }
    for (b = g_bills; b != NULL; b = b->next) {
        if (strcmp(b->roomNo, roomNo) == 0) return 1;
    }
    return 0;
}

int deleteRoom(const char *roomNo)
{
    Room **p = &g_rooms;
    if (!hasPermission(g_currentUser, PERM_ROOM_MANAGE)) return ERR_PERM_DENIED;
    while (*p != NULL && strcmp((*p)->roomNo, roomNo) != 0) p = &(*p)->next;
    if (*p == NULL) return -1;
    if (roomHasData(roomNo)) return -2;
    {
        Room *rm = *p;
        *p = rm->next;
        free(rm);
    }
    if (saveCsvAndBackup(g_dataDir) != 0) return -4;
    if (strcmp(g_activeRoomNo, roomNo) == 0) g_activeRoomNo[0] = '\0';
    return 0;
}

int addStudent(const char *roomNo, const char *id, const char *name, int bedNo)
{
    Room *rm;
    Student *s, **tail;
    if (!hasPermission(g_currentUser, PERM_MEMBER_MANAGE) || !checkMemberScope(roomNo, NULL)) {
        return ERR_PERM_DENIED;
    }
    rm = findRoom(roomNo);
    if (rm == NULL) return -2;
    if (!validId(id) || !validText(name, C6_MAX_NAME) || bedNo < 1 || bedNo > rm->capacity) return -2;
    if (findStudent(id) != NULL) return -1;
    s = (Student *)calloc(1, sizeof(Student));
    if (s == NULL) return -4;
    snprintf(s->id, sizeof(s->id), "%s", id);
    snprintf(s->name, sizeof(s->name), "%s", name);
    s->bedNo = bedNo;
    snprintf(s->roomNo, sizeof(s->roomNo), "%s", roomNo);
    tail = &g_students;
    while (*tail != NULL) tail = &(*tail)->next;
    *tail = s;
    if (saveCsvAndBackup(g_dataDir) != 0) {
        Student **p = &g_students;
        while (*p != s) p = &(*p)->next;
        *p = s->next;
        free(s);
        return -4;
    }
    return 0;
}

int deleteStudent(const char *roomNo, const char *id)
{
    Student **p = &g_students;
    Student *s;
    if (!hasPermission(g_currentUser, PERM_MEMBER_MANAGE) || !checkMemberScope(roomNo, NULL)) {
        return ERR_PERM_DENIED;
    }
    while (*p != NULL && strcmp((*p)->id, id) != 0) p = &(*p)->next;
    if (*p == NULL || strcmp((*p)->roomNo, roomNo) != 0) return -1;
    s = *p;
    *p = s->next;
    {
        Appliance *a = s->appliances;
        LeaveSpan *l = s->leaves;
        while (a != NULL) { Appliance *an = a->next; free(a); a = an; }
        while (l != NULL) { LeaveSpan *ln = l->next; free(l); l = ln; }
    }
    free(s);
    return saveCsvAndBackup(g_dataDir) == 0 ? 0 : -4;
}

int addAppliance(const char *roomNo, const char *id, const char *name,
                 double power, double hours)
{
    Student *s;
    Appliance *a, **tail;
    if (!hasPermission(g_currentUser, PERM_MEMBER_MANAGE) || !checkMemberScope(roomNo, NULL)) {
        return ERR_PERM_DENIED;
    }
    s = findStudent(id);
    if (s == NULL || strcmp(s->roomNo, roomNo) != 0) return -1;
    if (!validText(name, C6_MAX_NAME) || power <= 0 || hours < 0 || hours > 24) return -2;
    a = (Appliance *)calloc(1, sizeof(Appliance));
    if (a == NULL) return -4;
    snprintf(a->name, sizeof(a->name), "%s", name);
    a->power = power;
    a->hoursPerDay = hours;
    tail = &s->appliances;
    while (*tail != NULL) tail = &(*tail)->next;
    *tail = a;
    if (saveCsvAndBackup(g_dataDir) != 0) {
        Appliance **p = &s->appliances;
        while (*p != a) p = &(*p)->next;
        *p = a->next;
        free(a);
        return -4;
    }
    return 0;
}

int deleteAppliance(const char *roomNo, const char *id, const char *name)
{
    Student *s;
    Appliance **p;
    if (!hasPermission(g_currentUser, PERM_MEMBER_MANAGE) || !checkMemberScope(roomNo, NULL)) {
        return ERR_PERM_DENIED;
    }
    s = findStudent(id);
    if (s == NULL || strcmp(s->roomNo, roomNo) != 0 || name == NULL) return -1;
    p = &s->appliances;
    while (*p != NULL && strcmp((*p)->name, name) != 0) p = &(*p)->next;
    if (*p == NULL) return -1;
    {
        Appliance *a = *p;
        *p = a->next;
        free(a);
    }
    return saveCsvAndBackup(g_dataDir) == 0 ? 0 : -4;
}
