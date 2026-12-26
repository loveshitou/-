#ifndef C6_PROFILE_H
#define C6_PROFILE_H


#ifdef __cplusplus
extern "C" {
#endif
#include "common.h"

/* 宿舍、档案与个人电器维护 */

int setRoomConfig(const char *roomNo, double wp, double ep, double ratio);
int addRoom(const char *roomNo, const char *building, int capacity,
            double wp, double ep, double ratio);
int updateRoom(const char *roomNo, const char *building, int capacity,
               double wp, double ep, double ratio);
int deleteRoom(const char *roomNo);
int addStudent(const char *roomNo, const char *id, const char *name, int bedNo);
int deleteStudent(const char *roomNo, const char *id);
int addAppliance(const char *roomNo, const char *id, const char *name,
                 double power, double hours);
int deleteAppliance(const char *roomNo, const char *id, const char *name);

#ifdef __cplusplus
}
#endif

#endif
