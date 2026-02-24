#include "logindialog.h"
#include "ui_logindialog.h"
#include "QDateTime"
#include "QUuid"
#include "QFile"
#include <QCryptographicHash>

#include <QMessageBox>

LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::LoginDialog)
{
    ui->setupUi(this);

    // ===== 窗口属性 =====
    setWindowTitle("用户登录");
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setFixedSize(size());   // 固定大小（工业软件常见）
    QPixmap src(":/icons/company.png");
    QPixmap scaled = src.scaled( 256, 256, Qt::KeepAspectRatio, Qt::SmoothTransformation );
    setWindowIcon(QIcon(scaled));

    // ===== 密码不可见 =====
    ui->lineEdit_password->setEchoMode(QLineEdit::Password);

    // ===== 回车直接登录 =====
    connect(ui->lineEdit_password, &QLineEdit::returnPressed,
            this, &LoginDialog::on_btnLogin_clicked);

    connect(ui->pushButton_login, &QPushButton::clicked,
            this, &LoginDialog::on_btnLogin_clicked);

    connect(ui->pushButton_logout, &QPushButton::clicked,
            this, &LoginDialog::on_btnLogout_clicked);

    db = new DatabaseManager("D:/work/cfts_cuda_mc/database/manager.db");
}

LoginDialog::~LoginDialog()
{
    delete ui;
}

void LoginDialog::on_btnLogin_clicked()
{
    QString user = ui->lineEdit_user->text().trimmed();
    QString pwd  = ui->lineEdit_password->text();

    // if (user.isEmpty() || pwd.isEmpty()) {
    //     QMessageBox::warning(this, "提示", "用户名或密码不能为空");
    //     return;
    // }

    // if (checkUser(user, pwd)) {
    //     accept();   // ⭐ 登录成功，关闭对话框，返回 QDialog::Accepted
    // } else {
    //     QMessageBox::critical(this, "登录失败", "用户名或密码错误");
    //     ui->lineEdit_password->clear();
    //     ui->lineEdit_password->setFocus();
    // }


    if(user.isEmpty() || pwd.isEmpty()) {
        QMessageBox::warning(this, "错误", "用户名或密码不能为空！");
        return;
    }

    QString role = checkUserRole(user, pwd);

    if(role.isEmpty()) {
        QMessageBox::warning(this, "登录失败", "用户名或密码错误！");
        return;
    }

    qDebug() << "登录成功, 角色 =" << role;

    // 登录成功 → 传递用户信息给主界面
    emit loginSuccess(user, role);   // 信号
    accept();
}

void LoginDialog::on_btnLogout_clicked()
{
    reject();   // 取消登录
}


QString LoginDialog::checkUserRole(const QString &user, const QString &pwd)
{
    // hash 密码
    // QString pwdHash = QString(
    //     QCryptographicHash::hash(pwd.toUtf8(), QCryptographicHash::Sha256).toHex()
    //     );

    QString condition = QString("username='%1' AND passwd='%2'")
                            .arg(user)
                            .arg(pwd);

    auto res = db->select("manager", {}, condition);

    if (res.isEmpty()) {
        return "";  // 登录失败
    }

    // 取角色
    return res.first().value("role").toString();
}

bool LoginDialog::checkUser(const QString &user, const QString &pwd)
{
    // ===== 示例：先写死，后面可换数据库 / 文件 =====
    QString condition = QString("username='%1' AND passwd='%2'")
                            .arg(user)
                            .arg(pwd);

    auto res = db->select("manager", {}, condition);

    return !res.isEmpty();
}
