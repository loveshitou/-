#include "model.h"

/* V3.0 全局内存状态 */
User *g_users = NULL;
Student *g_students = NULL;
Reading *g_readings = NULL;
Bill *g_bills = NULL;
Room *g_rooms = NULL;
const User *g_currentUser = NULL;
char g_activeRoomNo[C6_MAX_ROOM] = "";
const char *g_dataDir = "./data";

Room *findRoom(const char *roomNo)
{
    Room *r;
    if (roomNo == NULL) return NULL;
    for (r = g_rooms; r != NULL; r = r->next) {
        if (strcmp(r->roomNo, roomNo) == 0) return r;
    }
    return NULL;
}

Student *findStudent(const char *id)
{
    Student *s;
    if (id == NULL) return NULL;
    for (s = g_students; s != NULL; s = s->next) {
        if (strcmp(s->id, id) == 0) return s;
    }
    return NULL;
}

Reading *findReadingByMonth(const char *roomNo, const char *month)
{
    Reading *r;
    if (roomNo == NULL || month == NULL) return NULL;
    for (r = g_readings; r != NULL; r = r->next) {
        if (strcmp(r->roomNo, roomNo) == 0 && strcmp(r->month, month) == 0) return r;
    }
    return NULL;
}

void freeAllData(void)
{
    User *u = g_users;
    while (u != NULL) { User *n = u->next; free(u); u = n; }
    g_users = NULL;

    Room *rm = g_rooms;
    while (rm != NULL) { Room *n = rm->next; free(rm); rm = n; }
    g_rooms = NULL;

    Student *s = g_students;
    while (s != NULL) {
        Student *sn = s->next;
        Appliance *a = s->appliances;
        LeaveSpan *l = s->leaves;
        while (a != NULL) { Appliance *an = a->next; free(a); a = an; }
        while (l != NULL) { LeaveSpan *ln = l->next; free(l); l = ln; }
        free(s);
        s = sn;
    }
    g_students = NULL;

    Reading *r = g_readings;
    while (r != NULL) { Reading *n = r->next; free(r); r = n; }
    g_readings = NULL;

    Bill *b = g_bills;
    while (b != NULL) { Bill *n = b->next; free(b); b = n; }
    g_bills = NULL;

    g_currentUser = NULL;
    g_activeRoomNo[0] = '\0';
}
