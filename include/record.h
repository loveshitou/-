#ifndef C6_RECORD_H
#define C6_RECORD_H


#ifdef __cplusplus
extern "C" {
#endif
#include "common.h"

/* 抄表、离宿区间与逐日在寝标记 */

int addLeaveSpan(const char *roomNo, const char *month, const char *id, int s, int e);
int deleteLeaveSpan(const char *roomNo, const char *month, const char *id, int index);
int addReading(const char *roomNo, const char *month,
               double w0, double w1, double e0, double e1);
int updateReading(const char *roomNo, const char *month,
                  double w0, double w1, double e0, double e1);
void expandPresence(Student *s, const char *month);
int setDailyPresence(const char *roomNo, const char *id,
                     const char *month, int day, int onDuty);
int setAllPresence(const char *roomNo, const char *id,
                   const char *month, int onDuty);

#ifdef __cplusplus
}
#endif

#endif
