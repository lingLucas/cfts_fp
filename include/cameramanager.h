#ifndef CAMERAMANAGER_H
#define CAMERAMANAGER_H

#include <QObject>
#include <QMap>
#include <QThread>
#include "CameraWorker.h"
#include <QDebug>
#include "imagesaver.h"
#include <opencv2/opencv.hpp>

enum class CameraState {
    Closed,     // 未打开 0
    Opening,    // 正在打开 1
    Opened,     // 已打开（未采集） 2
    Grabbing,   // 正在采集 3
    Stopping,    //正在停止采集 4
    Closing,    // 正在关闭 5
    Error       // 错误态 6
};

class CameraManager: public QObject
{
    Q_OBJECT
public:
    explicit CameraManager(QObject* parent = nullptr);
    ~CameraManager();

    bool probe();
    QStringList GetDeviceList() const;

    void open(int index);
    void startGrab(int index);
    void stopGrab(int index);
    void close(int index);

    void toggleCamera(int index);

    void applyParams(int index, const CameraParams& params);

    QVector<ItkCamera> m_devices;
    QMap<int, CameraState> m_states;
    QSet<int> m_autoGrabAfterOpen;

    void startTripleExposureLoop(int index);
    void stopTripleExposureLoop(int index);


    void setExposureConfigFile(int index, const QString& path);


signals:

    void cameraStateChanged(int index, CameraState state);
    void imageReady(int index, QImage img);

    void tripleExposureFrame(int index, int groupId, int exposureIndex, const QImage& img);

    void sendAlgoFrame(cv::Mat frame);

private slots:
    void onOpened(int index, bool ok);
    void onGrabStarted(int index, bool ok);
    void onGrabStopped(int index, bool ok);
    void onClosed(int index, bool ok);

public slots:
    void setSaveEnabled(bool enable);

private:
    struct CamNode {
        QThread* thread = nullptr;
        CameraWorker* worker = nullptr;
    };
    QMap<int, CamNode> m_cameras;

    void createCamera(int index);

    ImageSaver* saver = nullptr;




};

#endif // CAMERAMANAGER_H
