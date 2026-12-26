#include "MainWindow.h"
#include "pages.h"
#include <QButtonGroup>
#include <QFrame>
#include <QIcon>
#include <QHBoxLayout>
#include <QLabel>
#include <QKeySequence>
#include <QPushButton>
#include <QShortcut>
#include <QStackedWidget>
#include <QVBoxLayout>

static const char *g_navIcons[11] = {
    "nav_info", "nav_sliders", "nav_building", "nav_users", "nav_calendar",
    "nav_meter", "nav_receipt", "nav_compare", "nav_user_chart", "nav_chart", "nav_database"
};

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowIcon(QIcon(":/icons/brand_cyan.svg"));
    setWindowTitle(QStringLiteral("C6 宿舍水电费分摊与账单系统 V3.0 — 可视化管理平台"));
    resize(1320, 820);
    setMinimumSize(1100, 700);

    QWidget *central = new QWidget(this);
    QHBoxLayout *root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    /* 左侧导航栏 */
    QFrame *nav = new QFrame(central);
    nav->setObjectName("navPanel");
    nav->setFixedWidth(240);
    QVBoxLayout *navLay = new QVBoxLayout(nav);
    navLay->setContentsMargins(8, 8, 8, 8);
    navLay->setSpacing(4);

    QLabel *brand = new QLabel(QStringLiteral("C6 宿舍账单系统"), nav);
    brand->setObjectName("brandTitle");
    QLabel *sub = new QLabel(QStringLiteral("V3.0 · 多宿舍与角色权限"), nav);
    sub->setObjectName("brandSub");
    navLay->addWidget(brand);
    navLay->addWidget(sub);
    navLay->addSpacing(12);

    const char *titles[11] = {
        "系统说明", "设置计费参数", "宿舍管理", "成员与电器", "逐日在寝日历",
        "月度抄表录入", "账单生成与缴费", "算法对比", "个人水电消耗",
        "可视化分析", "备份与切换宿舍"
    };
    m_navGroup = new QButtonGroup(this);
    m_navGroup->setExclusive(true);
    for (int i = 0; i < 11; ++i) {
        m_navButtons[i] = new QPushButton(QString::fromUtf8(titles[i]), nav);
        m_navButtons[i]->setObjectName("navBtn");
        m_navButtons[i]->setCheckable(true);
        m_navButtons[i]->setIcon(QIcon(QString(":/icons/%1_gray.svg").arg(g_navIcons[i])));
        m_navButtons[i]->setIconSize(QSize(20, 20));
        m_navGroup->addButton(m_navButtons[i], i);
        navLay->addWidget(m_navButtons[i]);
    }
    navLay->addStretch();

    QPushButton *logoutBtn = new QPushButton(QStringLiteral("退出登录"), nav);
    logoutBtn->setObjectName("dangerBtn");
    logoutBtn->setIcon(QIcon(":/icons/act_logout_pink.svg"));
    logoutBtn->setIconSize(QSize(16, 16));
    connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::onLogout);
    navLay->addWidget(logoutBtn);
    root->addWidget(nav);

    /* 右侧内容区 */
    QWidget *right = new QWidget(central);
    QVBoxLayout *rightLay = new QVBoxLayout(right);
    rightLay->setContentsMargins(14, 10, 14, 10);
    rightLay->setSpacing(10);

    QFrame *top = new QFrame(right);
    top->setObjectName("topBar");
    QHBoxLayout *topLay = new QHBoxLayout(top);
    m_userInfo = new QLabel(top);
    topLay->addWidget(m_userInfo);
    topLay->addStretch();
    m_badge = new QLabel(top);
    m_badge->setObjectName("statBadge");
    m_badge->setText(QStringLiteral("角色：%1  |  宿舍：%2")
        .arg(c6ui::roleName(g_currentUser ? g_currentUser->role : ROLE_MEMBER))
        .arg(c6ui::activeRoom().isEmpty() ? QStringLiteral("未选择") : c6ui::activeRoom()));
    topLay->addWidget(m_badge);
    rightLay->addWidget(top);

    m_pages = new QStackedWidget(right);
    m_pageWidgets[0] = new PageHome(m_pages);
    m_pageWidgets[1] = new PageRooms(m_pages);
    m_pageWidgets[2] = new PageMembers(m_pages);
    m_pageWidgets[3] = new PagePresence(m_pages);
    m_pageWidgets[4] = new PageReading(m_pages);
    m_pageWidgets[5] = new PageBills(m_pages);
    m_pageWidgets[6] = new PageCompare(m_pages);
    m_pageWidgets[7] = new PagePersonal(m_pages);
    m_pageWidgets[8] = new PageCharts(m_pages);
    m_pageWidgets[9] = new PageSystem(m_pages);
    for (int i = 0; i < 10; ++i) m_pages->addWidget(m_pageWidgets[i]);
    rightLay->addWidget(m_pages, 1);
    root->addWidget(right, 1);
    setCentralWidget(central);

    /* 按 hasPermission 统一口径隐藏导航项（仅友好性，业务层仍做权限拦截） */
    m_navButtons[1]->setVisible(hasPermission(g_currentUser, PERM_ROOM_MANAGE) == 1);
    m_navButtons[2]->setVisible(hasPermission(g_currentUser, PERM_ROOM_MANAGE) == 1);
    m_navButtons[3]->setVisible(hasPermission(g_currentUser, PERM_MEMBER_MANAGE) == 1);
    m_navButtons[4]->setVisible(hasPermission(g_currentUser, PERM_SELF_PRESENCE) == 1 ||
                                hasPermission(g_currentUser, PERM_RECORD_INPUT) == 1);
    m_navButtons[5]->setVisible(hasPermission(g_currentUser, PERM_RECORD_INPUT) == 1);
    m_navButtons[6]->setVisible(hasPermission(g_currentUser, PERM_VIEW_OWN) == 1);
    m_navButtons[7]->setVisible(hasPermission(g_currentUser, PERM_VIEW_OWN) == 1);
    m_navButtons[8]->setVisible(hasPermission(g_currentUser, PERM_VIEW_OWN) == 1);
    m_navButtons[9]->setVisible(hasPermission(g_currentUser, PERM_VIEW_OWN) == 1);
    m_navButtons[10]->setVisible(hasPermission(g_currentUser, PERM_DATA_BACKUP) == 1);
    m_userInfo->setText(QStringLiteral("当前用户：%1  |  权限由业务层统一校验")
        .arg(g_currentUser ? QString::fromUtf8(g_currentUser->username) : QString()));

    connect(qobject_cast<PageBills *>(m_pageWidgets[5]), &PageBills::compareRequested,
            this, [this]() { m_navButtons[7]->click(); });
    connect(qobject_cast<PageMembers *>(m_pageWidgets[2]), &PageMembers::jumpToPresence,
            this, [this](const QString &id) {
                m_navButtons[4]->click();
                qobject_cast<PagePresence *>(m_pageWidgets[3])->selectStudent(id);
            });

    /* 切换宿舍/恢复备份后统一刷新顶栏与全部页面 */
    for (int i = 0; i < 10; ++i) {
        connect(m_pageWidgets[i], &C6Page::globalDataChanged, this, [this]() {
            m_badge->setText(QStringLiteral("角色：%1  |  宿舍：%2")
                .arg(c6ui::roleName(g_currentUser ? g_currentUser->role : ROLE_MEMBER))
                .arg(c6ui::activeRoom().isEmpty() ? QStringLiteral("未选择") : c6ui::activeRoom()));
            m_lastActiveRoom = c6ui::activeRoom();
            for (int j = 0; j < 10; ++j) {
                m_pageWidgets[j]->resetRoom();
                m_pageWidgets[j]->refresh();
            }
        });
    }

    m_lastActiveRoom = c6ui::activeRoom();
    connect(m_navGroup, &QButtonGroup::idClicked, this, &MainWindow::onNavClicked);
    QShortcut *esc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(esc, &QShortcut::activated, this, [this]() { m_navButtons[0]->click(); });
    m_navButtons[0]->setChecked(true);
    onNavClicked(0);
}

void MainWindow::onNavClicked(int id)
{
    for (int i = 0; i < 11; ++i) {
        m_navButtons[i]->setIcon(QIcon(QString(":/icons/%1_%2.svg")
            .arg(g_navIcons[i], i == id ? "cyan" : "gray")));
    }
    if (m_lastActiveRoom != c6ui::activeRoom()) {
        m_lastActiveRoom = c6ui::activeRoom();
        for (int i = 0; i < 10; ++i) m_pageWidgets[i]->resetRoom();
    }
    int page = 0;
    switch (id) {
    case 0: page = 0; break;                       /* 系统说明 */
    case 1: page = 1; qobject_cast<PageRooms *>(m_pageWidgets[1])->focusConfig(); break;
    case 2: page = 1; qobject_cast<PageRooms *>(m_pageWidgets[1])->focusRooms(); break;
    case 3: page = 2; break;                       /* 成员与电器 */
    case 4: page = 3; break;                       /* 逐日在寝日历 */
    case 5: page = 4; break;                       /* 抄表录入 */
    case 6: page = 5; break;                       /* 账单与缴费 */
    case 7: page = 6; break;                       /* 算法对比 */
    case 8: page = 7; break;                       /* 个人消耗 */
    case 9: page = 8; break;                       /* 可视化分析 */
    case 10: page = 9; break;                      /* 备份与切换宿舍 */
    default: return;
    }
    m_pages->setCurrentIndex(page);
    m_pageWidgets[page]->refresh();
}

void MainWindow::onLogout()
{
    m_logout = true;
    close();
}
