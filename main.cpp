#include "mainwindow.h"

#include <QApplication>
#include "loggerfunc.h"
#include <QDateTime>
#include "logindialog.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    LoginDialog login;
    QString currentUser;
    QString currentRole;

    // 接收登录信息
    QObject::connect(&login, &LoginDialog::loginSuccess,
                     [&](const QString& user, const QString& role){
                         currentUser = user;
                         currentRole = role;
                     });


    if (login.exec() != QDialog::Accepted) {
        return 0;   // 未登录直接退出
    }


    MainWindow w;

    // QString setpath = "logs/" + QDateTime::currentDateTime().toString("yyyyMMdd")+".log";
    // LoggerFunc::instance().setLogFilePath(setpath);
    // LoggerFunc::instance().setMaxFileSize(10 * 1024 * 1024);
    // LoggerFunc::instance().start();



    qInfo() << "主程序启动";

    w.getCurrentUser(currentUser, currentRole);
    w.setWindowTitle("坯料磁粉探伤自动识别系统");

    QPixmap src(":/icons/company.png");

    QPixmap scaled = src.scaled(
        256, 256,
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation
        );

    a.setWindowIcon(QIcon(scaled));


    w.show();

    return a.exec();
}
