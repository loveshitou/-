#include <QApplication>
#include <QFile>
#include <QMessageBox>
#include <QDir>
#include <QTextStream>
#include "common.h"
#include "store.h"
#include "LoginDialog.h"
#include "MainWindow.h"

static void loadTheme(QApplication &app)
{
    QStringList paths;
    paths << QDir(QCoreApplication::applicationDirPath()).filePath("dark.qss")
          << QDir(QCoreApplication::applicationDirPath()).filePath("../../ui/dark.qss")
          << QDir::current().filePath("ui/dark.qss");
    for (const QString &p : paths) {
        QFile f(p);
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            app.setStyleSheet(QString::fromUtf8(f.readAll()));
            return;
        }
    }
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    Q_INIT_RESOURCE(resources);
    loadTheme(app);
    QCoreApplication::setOrganizationName("C6Dorm");
    QCoreApplication::setApplicationName("C6Billing_GUI");

    migrateV2ToV3(g_dataDir);
    bool loadFailed = (loadAllFromCsv(g_dataDir) != 0);
    if (loadFailed) {
        QMessageBox::warning(nullptr, QStringLiteral("提示"),
                             QStringLiteral("部分数据文件缺失或异常，已按空数据集启动。"));
    }

    for (;;) {
        LoginDialog login;
        if (login.exec() != QDialog::Accepted) break;
        MainWindow w;
        w.show();
        app.exec();
        g_currentUser = nullptr;
        if (!w.logoutRequested()) break;
    }

    saveCsvAndBackup(g_dataDir);
    freeAllData();
    return 0;
}
