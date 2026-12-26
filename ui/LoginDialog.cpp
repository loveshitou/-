#include "LoginDialog.h"
#include <QButtonGroup>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QVBoxLayout>

LoginDialog::LoginDialog(QWidget *parent) : QDialog(parent)
{
    setWindowIcon(QIcon(":/icons/brand_cyan.svg"));
    setWindowTitle(QStringLiteral("C6 宿舍水电费分摊与账单系统 V3.0 — 登录"));
    setFixedSize(660, 560);

    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(16, 16, 16, 16);

    QFrame *card = new QFrame(this);
    card->setObjectName("loginCard");
    QVBoxLayout *main = new QVBoxLayout(card);
    main->setContentsMargins(34, 24, 34, 20);
    main->setSpacing(10);

    QHBoxLayout *heroLay = new QHBoxLayout;
    QLabel *logo = new QLabel(card);
    logo->setPixmap(QIcon(":/icons/brand_cyan.svg").pixmap(44, 44));
    QVBoxLayout *heroTxt = new QVBoxLayout;
    QLabel *hero = new QLabel(QStringLiteral("宿舍水电费分摊与账单系统"), card);
    hero->setObjectName("heroTitle");
    QLabel *heroSub = new QLabel(QStringLiteral("DORMITORY UTILITY BILLING / SETTLEMENT SYSTEM"), card);
    heroSub->setObjectName("heroSub");
    heroTxt->addWidget(hero);
    heroTxt->addWidget(heroSub);
    heroLay->addStretch();
    heroLay->addWidget(logo);
    heroLay->addLayout(heroTxt);
    heroLay->addStretch();
    QLabel *line = new QLabel(card);
    line->setObjectName("divider");
    main->addLayout(heroLay);
    main->addWidget(line);

    m_title = new QLabel(QStringLiteral("系统登录"), card);
    m_title->setObjectName("cardTitle");
    m_title->setAlignment(Qt::AlignCenter);
    main->addWidget(m_title);
    main->addSpacing(4);

    /* 三张角色快速选择卡片 */
    m_roleGroup = new QButtonGroup(this);
    m_roleGroup->setExclusive(true);
    const int roles[3] = { ROLE_MEMBER, ROLE_MAINTAINER, ROLE_ADMIN };
    const QString roleIcons[3] = { "role_member", "role_maintainer", "role_admin" };
    const QString labels[3] = {
        QStringLiteral("宿舍成员\nMEMBER · 在寝与缴费"),
        QStringLiteral("系统维护者\nMAINTAINER · 数据维护"),
        QStringLiteral("管理员\nADMIN · 全部权限")
    };
    QHBoxLayout *roleLay = new QHBoxLayout;
    roleLay->setSpacing(12);
    for (int i = 0; i < 3; ++i) {
        m_roleCards[i] = new QPushButton(labels[i], card);
        m_roleCards[i]->setObjectName("roleCard");
        m_roleCards[i]->setCheckable(true);
        m_roleCards[i]->setIcon(QIcon(QString(":/icons/%1_gray.svg").arg(roleIcons[i])));
        m_roleCards[i]->setIconSize(QSize(28, 28));
        m_roleCards[i]->setMinimumHeight(72);
        m_roleGroup->addButton(m_roleCards[i], i);
        roleLay->addWidget(m_roleCards[i]);
    }
    main->addLayout(roleLay);
    connect(m_roleGroup, QOverload<int>::of(&QButtonGroup::idClicked),
            this, &LoginDialog::onRoleCardClicked);

    m_user = new QLineEdit(card);
    m_user->setPlaceholderText(QStringLiteral("用户名 / 成员请填本人学号"));
    m_pwd = new QLineEdit(card);
    m_pwd->setEchoMode(QLineEdit::Password);
    m_pwd->setPlaceholderText(QStringLiteral("请输入密码"));
    m_confirm = new QLineEdit(card);
    m_confirm->setEchoMode(QLineEdit::Password);
    m_role = new QComboBox(card);
    m_role->addItem(QStringLiteral("0 - 管理员"), ROLE_ADMIN);
    m_role->addItem(QStringLiteral("1 - 宿舍成员"), ROLE_MEMBER);
    m_role->addItem(QStringLiteral("2 - 系统维护者"), ROLE_MAINTAINER);
    m_room = new QLineEdit(card);
    m_room->setPlaceholderText(QStringLiteral("仅成员需填写，如 C601"));

    QFormLayout *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(8);
    form->addRow(QStringLiteral("用户名"), m_user);
    form->addRow(QStringLiteral("密码"), m_pwd);
    m_lblConfirm = new QLabel(QStringLiteral("确认密码"), card);
    m_lblRole = new QLabel(QStringLiteral("角色"), card);
    m_lblRoom = new QLabel(QStringLiteral("所属宿舍"), card);
    form->addRow(m_lblConfirm, m_confirm);
    form->addRow(m_lblRole, m_role);
    form->addRow(m_lblRoom, m_room);
    m_confirm->hide();
    m_role->hide();
    m_room->hide();
    m_lblConfirm->hide();
    m_lblRole->hide();
    m_lblRoom->hide();
    main->addLayout(form);

    m_submit = new QPushButton(QStringLiteral("登 录"), card);
    m_submit->setObjectName("primaryBtn");
    m_submit->setIcon(QIcon(":/icons/act_check_green.svg"));
    m_submit->setIconSize(QSize(16, 16));
    m_registerToggle = new QPushButton(QStringLiteral("没有账号？注册新账号"), card);
    m_registerToggle->setCheckable(true);
    connect(m_submit, &QPushButton::clicked, this, &LoginDialog::onSubmit);
    connect(m_registerToggle, &QPushButton::toggled, this, &LoginDialog::onModeChanged);
    main->addWidget(m_submit);
    main->addWidget(m_registerToggle);
    main->addStretch();

    QLabel *tip = new QLabel(QStringLiteral(
        "预置账号：admin / maintainer / S1 / T1，密码均为 123456  |  选择角色卡片后可注册同角色账号"), card);
    tip->setObjectName("hint");
    tip->setAlignment(Qt::AlignCenter);
    tip->setWordWrap(true);
    main->addWidget(tip);

    outer->addWidget(card);
    m_submit->setDefault(true);
    m_roleCards[0]->setChecked(true);
    onRoleCardClicked(0);
    setTabOrder(m_user, m_pwd);
    setTabOrder(m_pwd, m_confirm);
    setTabOrder(m_confirm, m_role);
    setTabOrder(m_role, m_room);
    setTabOrder(m_room, m_submit);
}

void LoginDialog::onRoleCardClicked(int id)
{
    const int roles[3] = { ROLE_MEMBER, ROLE_MAINTAINER, ROLE_ADMIN };
    const QString roleIcons[3] = { "role_member", "role_maintainer", "role_admin" };
    const QString tones[3] = { "cyan", "purple", "green" };
    if (id < 0 || id > 2) return;
    for (int i = 0; i < 3; ++i) {
        m_roleCards[i]->setIcon(QIcon(QString(":/icons/%1_%2.svg")
            .arg(roleIcons[i], i == id ? tones[i] : "gray")));
    }
    int idx = m_role->findData(roles[id]);
    if (idx >= 0) m_role->setCurrentIndex(idx);
    if (!m_registerMode) {
        const QString hints[3] = {
            QStringLiteral("成员学号，如 S1 / T1"),
            QStringLiteral("维护者用户名，如 maintainer"),
            QStringLiteral("管理员用户名，如 admin")
        };
        m_user->setPlaceholderText(hints[id]);
    }
}

void LoginDialog::onModeChanged(bool checked)
{
    m_registerMode = checked;
    m_title->setText(checked ? QStringLiteral("注册新账号") : QStringLiteral("系统登录"));
    m_submit->setText(checked ? QStringLiteral("注 册") : QStringLiteral("登 录"));
    m_registerToggle->setText(checked ? QStringLiteral("已有账号？返回登录") : QStringLiteral("没有账号？注册新账号"));
    m_confirm->setVisible(checked);
    m_role->setVisible(checked);
    m_room->setVisible(checked);
    m_lblConfirm->setVisible(checked);
    m_lblRole->setVisible(checked);
    m_lblRoom->setVisible(checked);
}

void LoginDialog::onSubmit()
{
    QByteArray user = m_user->text().trimmed().toUtf8();
    QByteArray pwd = m_pwd->text().toUtf8();
    if (m_registerMode) {
        QByteArray confirm = m_confirm->text().toUtf8();
        int role = m_role->currentData().toInt();
        QByteArray room = m_room->text().trimmed().toUtf8();
        int rc = registerUser(user.data(), pwd.data(), confirm.data(), role, room.data());
        if (rc != 0) { c6ui::warnErr(this, rc); return; }
        c6ui::info(this, QStringLiteral("注册成功，请登录。角色：%1").arg(c6ui::roleName(role)));
        m_registerToggle->setChecked(false);
        m_pwd->clear();
        m_confirm->clear();
        return;
    }
    User *u = nullptr;
    int rc = loginUser(user.data(), pwd.data(), &u);
    if (rc != 0) {
        c6ui::warn(this, rc == -1 ? QStringLiteral("用户名不存在，请先注册")
                                  : QStringLiteral("密码错误，请重新输入"));
        return;
    }
    accept();
}
