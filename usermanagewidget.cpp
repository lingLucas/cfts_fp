#include "usermanagewidget.h"
#include "ui_usermanagewidget.h"
#include "QMessageBox"
#include "QDateTime"

UserManageWidget::UserManageWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::UserManageWidget)
{
    ui->setupUi(this);
    connect(ui->pushButton_add, &QPushButton::clicked, this, &UserManageWidget::add_clicked);
    connect(ui->pushButton_modify, &QPushButton::clicked, this, &UserManageWidget::modify_clicked);
    connect(ui->pushButton_delete, &QPushButton::clicked, this, &UserManageWidget::delete_clicked);
    db = new DatabaseManager("D:/work/cfts_cuda_mc/database/manager.db");
}

UserManageWidget::~UserManageWidget()
{
    delete ui;
}


void UserManageWidget::add_clicked()
{
    QString user = ui->lineEdit_user->text();
    QString pwd  = ui->lineEdit_passwd->text();

    qDebug() << "user =" << user;
    qDebug() << "pwd  =" << pwd;
    if (user.isEmpty() || pwd.isEmpty()) {
        QMessageBox::warning(this, "输入错误", "用户名或密码不能为空！");
        return;
    }
    auto ret = QMessageBox::question(
        this,
        "确认",
        "确定要添加用户吗？",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
        );
    if (ret == QMessageBox::Yes) {
        qDebug() << "用户确认添加";
        QVariantMap data;
        data["username"] = user;
        data["passwd"] = pwd;   // 实际项目建议 hash
        data["role"] = "operator";
        data["create_time"] = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");

        if (!db->insert("manager", data)) {
            qDebug() << "插入失败:" << db->lastError();
        }
    } else {
        qDebug() << "用户取消操作";
    }
}

void UserManageWidget::modify_clicked()
{
    QString user = ui->lineEdit_user->text();
    QString pwd  = ui->lineEdit_passwd->text();
    qDebug() << "user =" << user;
    qDebug() << "pwd  =" << pwd;
    if(user == currentUser || currentRole == "admin"){
        if (user.isEmpty() || pwd.isEmpty()) {
            QMessageBox::warning(this, "输入错误", "用户名或密码不能为空！");
            return;
        }
        auto ret = QMessageBox::question(
            this,
            "确认",
            "确定要修改用户密码吗？",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No
            );

        if (ret == QMessageBox::Yes) {
            qDebug() << "用户确认修改";
            QVariantMap data;
            data["passwd"] = pwd;

            QString condition = QString("username='%1'").arg(user);

            bool ok = db->update("manager", data, condition);

            if (!ok) {
                qDebug() << "修改失败:" << db->lastError();
            } else {
                qDebug() << "密码修改成功";
            }
        } else {
            qDebug() << "用户取消操作";
        }
    }else{
        QMessageBox::warning(this, "权限错误", "没有权限更改密码");
    }

}


void UserManageWidget::delete_clicked()
{
    QString user = ui->lineEdit_user->text();
    QString pwd  = ui->lineEdit_passwd->text();
    qDebug() << "user =" << user;
    qDebug() << "pwd  =" << pwd;
    if (user.isEmpty() || pwd.isEmpty())  {
        QMessageBox::warning(this, "输入错误", "用户名或密码不能为空！");
        return;
    }
    auto ret = QMessageBox::question(
        this,
        "确认",
        "确定要删除用户吗？",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
        );

    if (ret == QMessageBox::Yes) {
        qDebug() << "用户确认删除";
        QString condition = QString("username='%1' AND passwd='%2'")
                                .arg(user)
                                .arg(pwd);
        qDebug()<<condition;
        auto res = db->select("manager", {}, condition);

        qDebug()<<res;
        auto res1 = db->select("manager", {}, "username='ling'");
        qDebug()<<"res1:"<<res1;
        auto res2 = db->select("manager", {}, "passwd='2'");
        qDebug()<<"res2:"<<res2;
        if(res.isEmpty()){
            QMessageBox::warning(this, "错误", "用户名密码错误！");
            return;
        }

        bool ok = db->remove("manager", condition);

        if (!ok) {
            qDebug() << "删除失败:" << db->lastError();
        } else {
            qDebug() << "用户删除成功:" << user;
        }
    } else {
        qDebug() << "用户取消操作";
    }
}


void UserManageWidget::setCurrentUser(const QString& username, const QString& role)
{
    currentUser = username;
    currentRole = role;
    qDebug()<<"currentUser"<< currentUser<<","<<currentRole;
    applyPermission();
}


void UserManageWidget::applyPermission()
{
    if(currentRole == "admin") {
        ui->pushButton_add->setEnabled(true);
        ui->pushButton_modify->setEnabled(true);
        ui->pushButton_delete->setEnabled(true);
    }
    else if(currentRole == "operator") {
        ui->pushButton_add->setEnabled(false);
        ui->pushButton_modify->setEnabled(true);   // 只能改自己密码
        ui->pushButton_delete->setEnabled(false);
    }
}
