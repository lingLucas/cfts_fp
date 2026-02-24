#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>

#include "DatabaseManager.h"
namespace Ui {
class LoginDialog;
}

class LoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LoginDialog(QWidget *parent = nullptr);
    ~LoginDialog();

private slots:
    void on_btnLogin_clicked();
    void on_btnLogout_clicked();

private:
    bool checkUser(const QString &user, const QString &pwd);
    QString checkUserRole(const QString &user, const QString &pwd);

signals:
    void loginSuccess(const QString& user, const QString& role);

private:
    Ui::LoginDialog *ui;
    DatabaseManager *db;
};

#endif // LOGINDIALOG_H
