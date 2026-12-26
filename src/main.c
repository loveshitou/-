#include "common.h"
#include "menu.h"
#include "store.h"

int main(void)
{
    int migrated, loadFailed;
    initConsoleUI();
    migrated = (migrateV2ToV3(g_dataDir) == 0) ? 1 : 0;
    loadFailed = (loadAllFromCsv(g_dataDir) != 0) ? 1 : 0;
    showStartupNotice(migrated, loadFailed);
    showLoginMenu();
    freeAllData();
    return 0;
}
