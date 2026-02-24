#ifndef USERMANAGEWIDGET_H
#define USERMANAGEWIDGET_H

#include <QWidget>
#include "DatabaseManager.h"

namespace Ui {
class UserManageWidget;
}

class UserManageWidget : public QWidget
{
    Q_OBJECT

public:
    explicit UserManageWidget(QWidget *parent = nullptr);
    ~UserManageWidget();

    // 接收登录用户信息
    void setCurrentUser(const QString& username, const QString& role);

private slots:
    void add_clicked();


    void modify_clicked();

    void delete_clicked();


private:
    void applyPermission();

    QString currentUser;
    QString currentRole;

private:
    Ui::UserManageWidget *ui;
    DatabaseManager *db;
};

#endif // USERMANAGEWIDGET_H
