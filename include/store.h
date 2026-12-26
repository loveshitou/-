#ifndef C6_STORE_H
#define C6_STORE_H


#ifdef __cplusplus
extern "C" {
#endif
#include "common.h"

/* 公共支撑模块：CSV 主文件与 txt 备份双写、恢复、旧数据迁移 */

int loadAllFromCsv(const char *dir);
int saveAllToCsv(const char *dir);
int saveCsvAndBackup(const char *dir);
int backupAllToTxt(const char *dir);
int restoreAllFromTxt(const char *dir);
int migrateV2ToV3(const char *dir);

#ifdef __cplusplus
}
#endif

#endif
