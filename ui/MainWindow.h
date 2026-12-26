#ifndef C6_UI_MAIN_WINDOW_H
#define C6_UI_MAIN_WINDOW_H

#include <QMainWindow>
#include "common_ui.h"

class QStackedWidget;
class QButtonGroup;
class QLabel;
class QPushButton;
class C6Page;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    bool logoutRequested() const { return m_logout; }

private slots:
    void onNavClicked(int id);
    void onLogout();

private:
    QStackedWidget *m_pages;
    QButtonGroup *m_navGroup;
    QLabel *m_userInfo, *m_badge;
    QPushButton *m_navButtons[11];
    C6Page *m_pageWidgets[10];
    QString m_lastActiveRoom;
    bool m_logout = false;
};

#endif
