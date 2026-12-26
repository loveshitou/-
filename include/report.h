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

#ifdef __cplusplus
}
#endif

#endif
