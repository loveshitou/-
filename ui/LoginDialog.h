#ifndef C6_UI_LOGIN_DIALOG_H
#define C6_UI_LOGIN_DIALOG_H

#include <QDialog>
#include "common_ui.h"

class QLineEdit;
class QComboBox;
class QPushButton;
class QLabel;
class QButtonGroup;

class LoginDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LoginDialog(QWidget *parent = nullptr);

private slots:
    void onModeChanged(bool checked);
    void onRoleCardClicked(int id);
    void onSubmit();

private:
    QLabel *m_title;
    QLineEdit *m_user;
    QLineEdit *m_pwd;
    QLineEdit *m_confirm;
    QLineEdit *m_room;
    QComboBox *m_role;
    QButtonGroup *m_roleGroup;
    QPushButton *m_roleCards[3];
    QPushButton *m_submit;
    QPushButton *m_registerToggle;
    QLabel *m_lblConfirm;
    QLabel *m_lblRole;
    QLabel *m_lblRoom;
    bool m_registerMode = false;
};

#endif
