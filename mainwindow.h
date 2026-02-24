#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "QTimer"
// #include "CameraOperationThread.h"
#include "VideoFunc.h"
#include <opencv2/opencv.hpp>
#include <opencv2/opencv_modules.hpp>
// #include "ImageAlgorithm.h"
#include "SwitchButton.h"
#include "cameramanager.h"
#include <QLabel>
#include <QThread>
#include "algomanager.h"
#include "usermanagewidget.h"

using namespace cv;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();


public:
    void getCurrentUser(const QString& user, const QString& role);

private slots:
    void ActionConnectTriggered();

    void ActionDisconnectTriggered();

    void ActionFindTriggered();

    void ActionOpenTriggered();

    void ActionStopTriggered();

    void ActionPicTriggered();

    void updateTimeDisplay();

    void ActionManageTriggered();

    // void onControlFinish(ITK_DEVICE_CONTROL_TYPE nType, bool bSuccess);

    void displayOpenCVImage(const cv::Mat &image);

    void displayQImage(const QImage &qimg);

    void logMessageOutput(const QString &msg);

    void readFrame();

    void on_switch_toggled(bool checked);

    void on_switch_toggled_save(bool checked);

    void ActionVideoTriggered();
    void PlayIndexImageShow(int index);
    void onImageReady(int index, const QImage& img);


    void onTripleExposureFrame(int cam,
                               int groupId,
                               int exposureIndex,
                               const QImage& img);


    void onAlgoResult(const std::vector<DetectionRect> &res);

private:  
    void initTableWidget();
    void initUi();
    void init_switch_algo();
    void init_switch_save();
    void initCameraMoudle();
    void cleanVideoEvent();
    void initImgaeWidget();
    void onProbe();


    Ui::MainWindow *ui;
    QTimer *timer;
    cv::VideoCapture cap;
    // DeviceControlThread* mCtrlThread;
    int frameCount;
    VideoFunc *videoFunc = nullptr;
    ImageAlgorithm *imageAlgorithm;
    QThread *algoThread;
    bool check_status = false;
    CameraManager *m_cameraManager = nullptr;
    QLabel* m_views[4];

    QStringList camList{};

    AlgoManager *algoMgr = nullptr;

    UserManageWidget *userManageWidget = nullptr;

    QString currentUser;
    QString currentRole;


};
#endif // MAINWINDOW_H
