#ifndef C6_MODEL_H
#define C6_MODEL_H


#ifdef __cplusplus
extern "C" {
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* V3.0 纯数据模型：结构体、枚举、全局状态、查找与释放（不依赖 UI） */

#define C6_MAX_NAME      32
#define C6_MAX_ID        20
#define C6_MAX_MONTH     8
#define C6_MAX_ROOM      16
#define C6_MAX_APPLIANCE 16
#define C6_MAX_MEMBERS   16
#define ERR_PERM_DENIED  (-3)

typedef enum {
    ROLE_ADMIN      = 0,   /* 管理员：全部权限，含缴费确认 */
    ROLE_MEMBER     = 1,   /* 宿舍成员：仅本宿舍只读 + 本人在寝标记 + 本人缴费 */
    ROLE_MAINTAINER = 2    /* 系统维护者：数据维护与备份恢复，不可缴费确认 */
} UserRole;

typedef enum {
    PERM_ROOM_MANAGE   = 1,
    PERM_MEMBER_MANAGE = 2,
    PERM_RECORD_INPUT  = 3,
    PERM_BILL_GENERATE = 4,
    PERM_BILL_PAY      = 5,
    PERM_DATA_BACKUP   = 6,
    PERM_VIEW_ALL      = 7,
    PERM_VIEW_OWN      = 8,
    PERM_SELF_PRESENCE = 9,
    PERM_SELF_PAY      = 10
} Permission;

typedef struct User {
    char username[C6_MAX_NAME];
    char passHash[16];              /* 8 位十六进制教学级散列 */
    int role;                       /* UserRole */
    char roomNo[C6_MAX_ROOM];       /* 成员角色绑定宿舍；管理员/维护者留空 */
    struct User *next;
} User;

typedef struct Room {
    char roomNo[C6_MAX_ROOM];       /* 主键，唯一 */
    char building[C6_MAX_NAME];     /* 楼栋，如 C6栋 */
    int capacity;                   /* 床位数 1~8 */
    double waterPrice;              /* 元/吨 */
    double elecPrice;               /* 元/度 */
    double publicRatio;             /* 公共用电占比 alpha，0~1 */
    struct Room *next;
} Room;

typedef struct Appliance {
    char name[C6_MAX_NAME];
    double power;                   /* W */
    double hoursPerDay;             /* 0~24 */
    struct Appliance *next;
} Appliance;

typedef struct LeaveSpan {
    char month[C6_MAX_MONTH];       /* YYYY-MM */
    int start, end;                 /* 闭区间 1..31 */
    struct LeaveSpan *next;
} LeaveSpan;

typedef struct Student {
    char id[C6_MAX_ID], name[C6_MAX_NAME];
    int bedNo;                      /* 1~8 */
    char roomNo[C6_MAX_ROOM];       /* 所属宿舍号，学号全校唯一 */
    Appliance *appliances;
    LeaveSpan *leaves;
    int present[32];                /* 下标 1..31：1 在宿，0 离宿 */
    int daysPresent;
    struct Student *next;
} Student;

typedef struct Reading {
    char roomNo[C6_MAX_ROOM];       /* 与 month 组成联合主键 */
    char month[C6_MAX_MONTH];       /* YYYY-MM */
    double wPrev, wCurr;            /* 水表上下月读数，吨 */
    double ePrev, eCurr;            /* 电表上下月读数，度 */
    struct Reading *next;
} Reading;

typedef struct Bill {
    char roomNo[C6_MAX_ROOM];       /* 与 month、id 组成联合主键 */
    char month[C6_MAX_MONTH], id[C6_MAX_ID], name[C6_MAX_NAME];
    int daysPresent;
    long long waterCents;
    long long publicElecCents;
    long long privateElecCents;
    long long totalCents;
    int paid;                       /* 0 未缴 / 1 已缴 */
    char paidTime[20];              /* YYYY-MM-DD HH:MM */
    struct Bill *next;
} Bill;

typedef struct Remainder {
    int idx;
    long long frac;                 /* 精确整数余数：total*w - base*sum，避免 double 精度误差 */
} Remainder;

/* 供控制台与未来 GUI 共用的输出结构体 */
typedef struct BillOut {
    char roomNo[C6_MAX_ROOM], month[C6_MAX_MONTH];
    char id[C6_MAX_ID], name[C6_MAX_NAME];
    int daysPresent;
    long long waterCents, publicElecCents, privateElecCents, totalCents;
    int paid;
    char paidTime[20];
} BillOut;

typedef struct RuleCompareOut {
    char roomNo[C6_MAX_ROOM], month[C6_MAX_MONTH];
    char id[C6_MAX_ID], name[C6_MAX_NAME];
    int daysPresent;
    long long byDayCents;           /* 按日分摊：每日费用按当日总在寝人数均分 */
    long long byAvgCents;           /* 平均分摊：按人天数占比 */
    long long byWeightCents;        /* 加权分摊：本系统公共+个人电器模型 */
    long long diffCents;            /* byWeightCents - byAvgCents */
} RuleCompareOut;

typedef struct StatsOut {
    long long totalWaterCents, totalElecCents;  /* 金额一律以整数「分」存储 */
    int payerCount, unpaidCount;
    long long paidCents, unpaidCents;
    int readingCount, roomCount;
} StatsOut;

/* 全局内存状态 */
extern User *g_users;
extern Student *g_students;
extern Reading *g_readings;
extern Bill *g_bills;
extern Room *g_rooms;
extern const User *g_currentUser;   /* 登录会话 */
extern char g_activeRoomNo[C6_MAX_ROOM];
extern const char *g_dataDir;

Room *findRoom(const char *roomNo);
Student *findStudent(const char *id);
Reading *findReadingByMonth(const char *roomNo, const char *month);
void freeAllData(void);

#ifdef __cplusplus
}
#endif

#endif
