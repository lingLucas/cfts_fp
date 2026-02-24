#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "QTableWidget"
#include "QHeaderView"
#include "QDateTime"
#include "QMessageBox"
#include "QPixmap"
#include "QFileDialog"
#include "QCoreApplication"
#include "ImageConvert.h"
#include <QResource>
#include <QFile>
#include <QHBoxLayout>



MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    qRegisterMetaType<cv::Mat>("cv::Mat");
    ui->setupUi(this);
    initTableWidget();
    initUi();
    init_switch_algo();
    init_switch_save();
    initCameraMoudle();
    initImgaeWidget();

}

MainWindow::~MainWindow()
{
    cleanVideoEvent();
    delete ui;
}


void MainWindow::initTableWidget()
{
    ui->tableWidget->setRowCount(25);
    ui->tableWidget->setColumnCount(4);
    // ui->tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);

    QStringList headers = {"序号", "棒号", "坐标", "尺寸"};
    ui->tableWidget->setHorizontalHeaderLabels(headers);
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);

    ui->tableWidget->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);

    ui->tableWidget->setColumnWidth(0, 40);
    ui->tableWidget->setColumnWidth(1, 50);
    ui->tableWidget->setColumnWidth(3, 50);
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);

    ui->tableWidget->verticalHeader()->setVisible(false);

    ui->tableWidget->horizontalHeader()->setStyleSheet(
        "QHeaderView::section { "
        "background-color: #87CEFA;"     // 蓝色
        "color: white;"                  // 白色文字
        "font: bold 12px 'Microsoft YaHei';"
        "height: 32px;"
        "border: none;"
        "}"
    );
}


void MainWindow::init_switch_algo()
{
    SwitchButton *switchBtn = new SwitchButton(this);

    QHBoxLayout *layout = new QHBoxLayout(ui->widget_switch);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setAlignment(Qt::AlignLeft);

    layout->addWidget(switchBtn);
    connect(switchBtn, &SwitchButton::toggled, this, &MainWindow::on_switch_toggled);
}

void MainWindow::on_switch_toggled(bool checked)
{
    check_status = checked;
    qDebug() << "Switch state:" << check_status;
    // if (imageAlgorithm) {
    //     QMetaObject::invokeMethod(
    //         imageAlgorithm,
    //         "setEnabled",
    //         Qt::QueuedConnection,
    //         Q_ARG(bool, checked)
    //         );
    // }
    if (algoMgr) {
        algoMgr->setAlgorithmEnabled(checked);

    }
}


void MainWindow::init_switch_save()
{
    SwitchButton *switchBtn_save = new SwitchButton(this);

    QHBoxLayout *layout = new QHBoxLayout(ui->widget_switch_save);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setAlignment(Qt::AlignLeft);

    layout->addWidget(switchBtn_save);
    connect(switchBtn_save, &SwitchButton::toggled, this, &MainWindow::on_switch_toggled_save);
}

void MainWindow::on_switch_toggled_save(bool checked)
{
    // check_status = checked;
    qDebug() << "Switch save img state:" << checked;
    m_cameraManager->setSaveEnabled(checked);

}


void MainWindow::initImgaeWidget()
{
    ui->imageshow->setIndex(0);
    ui->imageshow_1->setIndex(1);
    ui->imageshow_2->setIndex(2);
    ui->imageshow_3->setIndex(3);

    connect(ui->imageshow, &Clickable::playClicked,
            this, &MainWindow::PlayIndexImageShow);
    connect(ui->imageshow_1, &Clickable::playClicked,
            this, &MainWindow::PlayIndexImageShow);
    connect(ui->imageshow_2, &Clickable::playClicked,
            this, &MainWindow::PlayIndexImageShow);
    connect(ui->imageshow_3, &Clickable::playClicked,
            this, &MainWindow::PlayIndexImageShow);

    connect(m_cameraManager, &CameraManager::cameraStateChanged,
            this, [this](int index, CameraState state)
            {
                Clickable* w = nullptr;
                switch (index) {
                case 0: w = ui->imageshow; break;
                case 1: w = ui->imageshow_1; break;
                case 2: w = ui->imageshow_2; break;
                case 3: w = ui->imageshow_3; break;
                default: return;
                }

                if (state == CameraState::Grabbing) {
                    w->setBtnState(Clickable::BtnState::Stop);
                } else {
                    w->setBtnState(Clickable::BtnState::Play);
                }
            });
}

void MainWindow::initCameraMoudle()
{
    m_cameraManager = new CameraManager(this);

    algoMgr = new AlgoManager(this);

    // 绑定图像信号
    // connect(m_cameraManager, &CameraManager::imageReady,
    //         this, &MainWindow::onImageReady);

    connect(algoMgr, &AlgoManager::frameReady,
            this, &MainWindow::displayOpenCVImage,
            Qt::QueuedConnection);

    connect(m_cameraManager, &CameraManager::tripleExposureFrame,
            this, &MainWindow::onTripleExposureFrame);


    connect(m_cameraManager, &CameraManager::tripleExposureFrame,
            algoMgr, &AlgoManager::onQFrame,
            Qt::QueuedConnection);

    connect(algoMgr, &AlgoManager::resultReady,
            this, &MainWindow::onAlgoResult,
            Qt::QueuedConnection);

    connect(algoMgr, &AlgoManager::algorithmEnabledChanged,
            this, [](bool en){
                qDebug() << "Algorithm enabled =" << en;
            });

    // connect(m_cameraManager, &CameraManager::cameraStateChanged,
    //         this, [this](int index, CameraState state)
    //         {
    //             auto w = m_clickables[index];   // 你的 Clickable*
    //             if (!w) return;

    //             if (state == CameraState::Grabbing) {
    //                 w->setBtnState(Clickable::BtnState::Stop);
    //             } else {
    //                 w->setBtnState(Clickable::BtnState::Play);
    //             }
    //         });

    // 你的 QLabel
    m_views[0] = ui->imageshow;
    m_views[1] = ui->imageshow_1;
    m_views[2] = ui->imageshow_2;
    m_views[3] = ui->imageshow_3;

    for (auto* lbl : m_views) {
        lbl->setScaledContents(false);
        lbl->setAlignment(Qt::AlignCenter);

        // ✅ 保留 Expanding（不破坏布局）
        lbl->setSizePolicy(
            QSizePolicy::Expanding,
            QSizePolicy::Expanding);

        // 关键：禁止 QLabel 根据 pixmap 改 sizeHint
        lbl->setMinimumSize(1, 1);
        lbl->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    }

    // connect(this, &MainWindow::sendFrameToAlgo,
    //         imageAlgorithm, &ImageAlgorithm::processImg,
    //         Qt::QueuedConnection);

    // connect(imageAlgorithm, &ImageAlgorithm::sendFrameResult,
    //         this, &MainWindow::displayOpenCVImage,
    //         Qt::QueuedConnection);
}

void MainWindow::initUi()
{
    connect(ui->actionVideo, &QAction::triggered, this, &MainWindow::ActionVideoTriggered);
    connect(ui->actionConnect, &QAction::triggered, this, &MainWindow::ActionConnectTriggered);
    connect(ui->actionDisconnect, &QAction::triggered, this, &MainWindow::ActionDisconnectTriggered);
    connect(ui->actionFind, &QAction::triggered, this, &MainWindow::ActionFindTriggered);
    connect(ui->actionOpen, &QAction::triggered, this, &MainWindow::ActionOpenTriggered);
    connect(ui->actionStop, &QAction::triggered, this, &MainWindow::ActionStopTriggered);
    connect(ui->actionPic, &QAction::triggered, this, &MainWindow::ActionPicTriggered);
    connect(ui->actionManage, &QAction::triggered, this, &MainWindow::ActionManageTriggered);

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::updateTimeDisplay);
    timer->start(1000);
}

void MainWindow::cleanVideoEvent()
{
    if (videoFunc) {
        videoFunc->requestInterruption();
        if (!videoFunc->wait(3000)) { // 等待3秒，防止死锁
            qWarning() << "视频线程未能正常结束，强制终止！";
            videoFunc->terminate();
            videoFunc->wait();
        }
        disconnect(videoFunc, nullptr, nullptr, nullptr);
        videoFunc->deleteLater();
        videoFunc = nullptr;
    }
}

void MainWindow::onProbe()
{
    ui->comboBox_cameraList->clear();
    if (!m_cameraManager->probe()) {
        QMessageBox::warning(this, "Error", "Find cameras error!!!");
        return;
    }

    camList = m_cameraManager->GetDeviceList();
    camList = {"camera tk01 2456", "camera tk02 3579", "camera tk03 4138", "camera tk04 6412"};
    if (camList.size() > 0)
    {
        qDebug() << QString("Found %1 cameras:").arg(camList.size());
        ui->comboBox_cameraList->addItems(camList);
    }
    else{
        qDebug() << "Found no cameras!!!";
    }

}


void MainWindow::onTripleExposureFrame(int cam,
                                       int groupId,
                                       int exposureIndex,
                                       const QImage& img)
{
    if (cam < 0 || cam >= 4)
        return;

    m_views[cam]->setPixmap(
        QPixmap::fromImage(img)
            .scaled(m_views[cam]->size(),
                    Qt::KeepAspectRatio,
                    Qt::SmoothTransformation)
        );
    m_views[cam]->setAlignment(Qt::AlignCenter);

}

void MainWindow::onImageReady(int index, const QImage& img)
{
    if (index < 0 || index >= 4)
        return;

    m_views[index]->setPixmap(
        QPixmap::fromImage(img)
            .scaled(m_views[index]->size(),
                    Qt::KeepAspectRatio,
                    Qt::SmoothTransformation)
        );
    m_views[index]->setAlignment(Qt::AlignCenter);
}

void MainWindow::updateTimeDisplay()
{
    // 获取当前时间并格式化
    QString timeString = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    // 在 Label 上显示
    ui->label_time->setText(timeString);
}

void MainWindow::ActionFindTriggered()
{
    onProbe();
    QThread::msleep(1000);
    logMessageOutput(QString("搜索相机结束!"));
}

void MainWindow::ActionConnectTriggered()
{
    for(size_t i = 0; i < camList.size(); i++){
        auto state = m_cameraManager->m_states[i];

        if (state == CameraState::Closed) {
            m_cameraManager->open(i);
            logMessageOutput(QString("连接相机%1成功!").arg(i));
        }
        else{
            logMessageOutput(QString("连接相机%1失败!").arg(i));
        }
    }
}

void MainWindow::ActionDisconnectTriggered()
{
    for(size_t i = 0; i < camList.size(); i++){
        auto state = m_cameraManager->m_states[i];

        if (state == CameraState::Opened || state == CameraState::Grabbing) {
            m_cameraManager->close(i);
            logMessageOutput(QString("断开相机%1成功!").arg(i));
        }
        else{
            logMessageOutput(QString("断开相机%1失败!").arg(i));
        }
    }
}

void MainWindow::ActionOpenTriggered()
{
    for(size_t i = 0; i < camList.size(); i++){
        auto state = m_cameraManager->m_states[i];

        if (state == CameraState::Opened) {
            m_cameraManager->startGrab(i);
            logMessageOutput(QString("打开相机%1成功!").arg(i));
        }
        else{
            logMessageOutput(QString("打开相机%1失败!").arg(i));
        }
    }

}

void MainWindow::ActionStopTriggered()
{
    for(size_t i = 0; i < camList.size(); i++){
        auto state = m_cameraManager->m_states[i];

        if (state == CameraState::Grabbing ) {
            m_cameraManager->stopGrab(i);
            logMessageOutput(QString("关闭相机%1成功!").arg(i));
        }
        else{
            logMessageOutput(QString("关闭相机%1失败!").arg(i));
        }
    }
}


void MainWindow::ActionManageTriggered()
{
    if (!userManageWidget) {
        userManageWidget = new UserManageWidget(this);

        // 窗口属性（工业软件风格）
        userManageWidget->setWindowTitle("用户管理");
        userManageWidget->setWindowFlag(Qt::Window);   // 独立窗口
        userManageWidget->setAttribute(Qt::WA_DeleteOnClose, false); // 不自动删除
        userManageWidget->resize(900, 600);
    }
    userManageWidget->setCurrentUser(currentUser, currentRole);
    userManageWidget->show();
    userManageWidget->raise();    // 置顶
    userManageWidget->activateWindow();
}

void MainWindow::PlayIndexImageShow(int index)
{
    if (!m_cameraManager)
        return;

    m_cameraManager->toggleCamera(index);
}

void MainWindow::displayOpenCVImage(const Mat &image)
{
    QImage qimg = ImageConvert::MatToQImage(image);

    // 创建QPixmap并显示
    QPixmap pixmap = QPixmap::fromImage(qimg);
    QSize targetSize = ui->imageshow->contentsRect().size();

    // 缩放图片以适应标签大小
    if (!pixmap.isNull()) {
        QSize labelSize = ui->imageshow->size();
        QPixmap scaledPixmap = pixmap.scaled(
            // labelSize.width(),
            // labelSize.height(),
            targetSize,
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation);
        // ✅ 设置 QLabel 内容居中
        ui->imageshow->setAlignment(Qt::AlignCenter);
        ui->imageshow->setPixmap(scaledPixmap);
    }
}

void MainWindow::displayQImage(const QImage &qimg)
{
    // 创建QPixmap并显示
    QPixmap pixmap = QPixmap::fromImage(qimg);

    // 缩放图片以适应标签大小
    if (!pixmap.isNull()) {
        QSize labelSize = ui->imageshow->size();
        QPixmap scaledPixmap = pixmap.scaled(
            labelSize.width(), labelSize.height(),
            Qt::KeepAspectRatio, Qt::SmoothTransformation);
        // ✅ 设置 QLabel 内容居中
        ui->imageshow->setAlignment(Qt::AlignCenter);
        ui->imageshow->setPixmap(scaledPixmap);
    }
}

void MainWindow::logMessageOutput(const QString &msg)
{
    QString time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    ui->log_output->setFont(QFont("Consolas", 9));
    ui->log_output->appendPlainText(QString("[%1] %2").arg(time, msg));
}

void MainWindow::ActionVideoTriggered()
{
    QString fileName = QFileDialog::getOpenFileName(this,
                                                    "打开视频",
                                                    "D:/项目/磁粉探伤/images/20251104/测试视频",
                                                    "视频文件 (*.mp4 *.h264)");
    if (fileName.isEmpty())
        return;
    if (videoFunc) {
        // 断开所有连接，避免处理旧信号
        disconnect(videoFunc, nullptr, this, nullptr);

        // 请求中断
        videoFunc->requestInterruption();
        videoFunc->quit();  // 退出事件循环

        // 等待线程结束（带超时）
        if (!videoFunc->wait(1000)) {  // 1秒超时
            qWarning() << "视频线程超时，强制终止";
            videoFunc->terminate();
            videoFunc->wait();
        }

        // 使用 deleteLater 安全删除
        videoFunc->deleteLater();
        videoFunc = nullptr;

        // 给 Qt 事件循环处理删除的时间
        QCoreApplication::processEvents();
    }
    // ---------- 创建 VideoFunc ----------
    videoFunc = new VideoFunc(this);
    videoFunc->setPath(fileName);

    // ---------- 视频 → AlgoManager ----------
    connect(videoFunc, &VideoFunc::sendImage,
            this,
            [this](const cv::Mat& img) {
                if (algoMgr) {
                    algoMgr->onFrame(0, img);  // camId = 0
                }
            },
            Qt::QueuedConnection);

    // ---------- 视频日志 ----------
    connect(videoFunc, &VideoFunc::logMessage,
            this, &MainWindow::logMessageOutput);

    connect(videoFunc, &QThread::finished,
            this, [this]() {
                videoFunc = nullptr;
                qDebug() << "视频线程安全退出";
                if (videoFunc) {
                    // videoFunc->deleteLater();
                    // videoFunc = nullptr;
                }
            });

    videoFunc->start();

}

void MainWindow::ActionPicTriggered()
{
    QString fileName = QFileDialog::getOpenFileName(this,
                                                    "打开图片",
                                                    "D:/项目/磁粉探伤/images/20251029/30light/3000_6",
                                                    "图片文件 (*.png *.jpg *.jpeg *.bmp *.gif *.tiff)");

    if (fileName.isEmpty()) {
        return;
    }

    if (!imageAlgorithm) {
        QMessageBox::warning(this, "错误", "图像算法对象未初始化");
        return;
    }

    // cv::Mat image = cv::imread(fileName.toLocal8Bit().constData(),cv::IMREAD_GRAYSCALE);
    cv::Mat image = cv::imread(fileName.toLocal8Bit().constData());
    if (image.empty()) {
        QMessageBox::warning(this, "错误", "无法加载图片文件: " + fileName);
        return;
    }

    cv::Mat image2 = cv::imread("D:/datasets/baw/detect/rgb/ori/11.bmp");
    QImage qimg = ImageConvert::MatToQImage(image2);

    // 创建QPixmap并显示
    QPixmap pixmap = QPixmap::fromImage(qimg);
    QSize targetSize = ui->imageshow_1->contentsRect().size();

    // 缩放图片以适应标签大小
    if (!pixmap.isNull()) {
        QSize labelSize = ui->imageshow_1->size();
        QPixmap scaledPixmap = pixmap.scaled(
            // labelSize.width(),
            // labelSize.height(),
            targetSize,
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation);
        // ✅ 设置 QLabel 内容居中
        ui->imageshow_1->setAlignment(Qt::AlignCenter);
        ui->imageshow_1->setPixmap(scaledPixmap);
    }
    cv::Mat image3 = cv::imread("D:/datasets/baw/detect/rgb/ori/12.bmp");

    QImage qimg1 = ImageConvert::MatToQImage(image3);

    // 创建QPixmap并显示
    QPixmap pixmap1 = QPixmap::fromImage(qimg1);
    QSize targetSize1 = ui->imageshow_2->contentsRect().size();

    // 缩放图片以适应标签大小
    if (!pixmap1.isNull()) {
        QSize labelSize1 = ui->imageshow_2->size();
        QPixmap scaledPixmap1 = pixmap1.scaled(
            // labelSize.width(),
            // labelSize.height(),
            targetSize,
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation);
        // ✅ 设置 QLabel 内容居中
        ui->imageshow_2->setAlignment(Qt::AlignCenter);
        ui->imageshow_2->setPixmap(scaledPixmap1);
    }


    cv::Mat image4 = cv::imread("D:/datasets/baw/detect/images/_90du.bmp");

    QImage qimg2 = ImageConvert::MatToQImage(image4);

    // 创建QPixmap并显示
    QPixmap pixmap2 = QPixmap::fromImage(qimg2);
    QSize targetSize2 = ui->imageshow_3->contentsRect().size();

    // 缩放图片以适应标签大小
    if (!pixmap2.isNull()) {
        QSize labelSize1 = ui->imageshow_3->size();
        QPixmap scaledPixmap2 = pixmap2.scaled(
            // labelSize.width(),
            // labelSize.height(),
            targetSize,
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation);
        // ✅ 设置 QLabel 内容居中
        ui->imageshow_3->setAlignment(Qt::AlignCenter);
        ui->imageshow_3->setPixmap(scaledPixmap2);
    }

    HObject imgout;
    if (!ImageConvert::Mat2HObject(image, imgout)) {
        QMessageBox::warning(this, "错误", "图片格式转换失败");
        return;
    }

    try {
        std::vector<std::vector<cv::Point2f>> re_halcon = imageAlgorithm->findBarFlaw(imgout);
        Mat paint_re = imageAlgorithm->PaintMat(re_halcon,  image);
        displayOpenCVImage(paint_re);
    } catch (...) {
        QMessageBox::critical(this, "错误", "图像处理过程中发生异常");
    }
}

void MainWindow::readFrame()
{
    cv::Mat frame;
    if (!cap.read(frame) && cap.isOpened()) {
        timer->stop();
        cap.release();
        QMessageBox::information(this, "结束", "视频播放完毕！");
        return;
    }
    frameCount++;
    QImage qimg = ImageConvert::MatToQImage(frame);
    QString msg = QString("frame=%1 ,检测到缺陷数量%2").arg(frameCount).arg(20);
    // logMessageOutput(msg);
    qDebug()<<msg;
    QPixmap pix = QPixmap::fromImage(qimg);
    ui->imageshow->setAlignment(Qt::AlignCenter);
    ui->imageshow->setPixmap(pix.scaled(ui->imageshow->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}


void MainWindow::onAlgoResult(const std::vector<DetectionRect> &res)
{
    qDebug()<<"get result"<<res.size();
}


void MainWindow::getCurrentUser(const QString& user, const QString& role)
{
    currentUser = user;
    currentRole = role;

    // 分发给子模块
    // userManageWidget->setCurrentUser(currentUser, currentRole);

    // 应用主界面权限
    // applyPermission(role);
}
