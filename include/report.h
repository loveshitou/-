#ifndef C6_REPORT_H
#define C6_REPORT_H


#ifdef __cplusplus
extern "C" {
#endif
#include "common.h"

/* 结构化查询、宿舍枚举、统计与报表导出 */

int queryBillsByMonth(const char *roomNo, const char *month,
                      BillOut *out, int maxCount);
int queryBillsByStudent(const char *id, BillOut *out, int maxCount);
int exportMonthReport(const char *roomNo, const char *month, const char *outPath);
int listRooms(Room *out[], int maxCount);
int collectStats(const char *roomNo, const char *month, StatsOut *out);

/* 可视化分析用结构化聚合：GUI 只渲染，不自行遍历全局链表 */
typedef struct RoomSummaryOut {
    char roomNo[C6_MAX_ROOM], building[C6_MAX_NAME];
    int memberCount;
    long long waterCents, elecCents, totalCents, paidCents;
} RoomSummaryOut;

int collectMonthlyTrend(const char *roomNo, char months[][C6_MAX_MONTH],
                        long long waterCents[], long long pubCents[],
                        long long priCents[], long long totalCents[], int maxCount);
int collectRoomSummary(const char *month, RoomSummaryOut *out, int maxCount);

#ifdef __cplusplus
}
#endif

#endif
