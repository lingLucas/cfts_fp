#ifndef CAMERAWORKER_H
#define CAMERAWORKER_H

#include <QObject>
#include "ItkCamera.h"
#include "FormatConvert.h"
#include "ConfigureCamera.h"
#include <QFile>
#include <QTextStream>
#include <QElapsedTimer>


class CameraWorker : public QObject
{
    Q_OBJECT
public:
    explicit CameraWorker(int camIndex, QObject *parent = nullptr);

    ~CameraWorker();

    static std::vector<double> loadExposureListFromTxt(const QString& path)
    {
        std::vector<double> exposures;

        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            qWarning() << "Failed to open exposure file:" << path;
            return exposures;
        }

        QTextStream in(&file);

        while (!in.atEnd()) {
            QString line = in.readLine().trimmed();

            if (line.isEmpty())
                continue;

            if (line.startsWith("#"))
                continue;

            bool ok = false;
            double val = line.toDouble(&ok);
            if (ok && val > 0) {
                exposures.push_back(val);
            }
        }

        file.close();
        return exposures;
    }

signals:
    void opened(int camIndex, bool ok);
    void grabStarted(int camIndex, bool ok);
    void closed(int camIndex, bool ok);
    void grabStopped(int index, bool ok);

    void imageReady(int camIndex, const QImage& img);
    // void error(QString msg);

    // 三曝光完成信号
    void tripleExposureFrame(int index, int groupId, int exposureIndex, const QImage& img);

public slots:
    void open();
    void close();
    void startGrab();
    void stopGrab();

    void applyParams(CameraParams params);

    Q_INVOKABLE void startTripleExposureLoop();
    Q_INVOKABLE void stopTripleExposureLoop();
    Q_INVOKABLE void setExposureConfigFile(const QString& path);


private:
    bool openImpl();
    bool closeImpl();
    bool startGrabImpl();
    bool stopGrabImpl();

    void configureCamera();
    void applyParamsInternal();

    // 帧处理统一入口
    void handleFrame(const QImage& img);

    static void CALLBACK onFrameReady(void* ctx);
    static void IKAPC_CC onEndOfFrame(uint32_t, void* ctx);

private:
    ItkCamera m_ctx;
    CameraParams m_params;

    // ===== 三曝光控制 =====
    bool m_tripleLoopEnabled  = true;
    int  m_exposureIndex = 0;
    int  m_skipFrames = 0;
    int m_groupId = 0;

    std::vector<double> m_exposureList;
    std::vector<QImage> m_exposureImages;

    QString m_exposureFile;


    bool m_waitingNextGroup = false;
    QElapsedTimer m_groupTimer;
    int m_groupIntervalMs = 200;

    bool m_waitingINGroup = false;
    QElapsedTimer m_groupTimer1;
    int m_groupINMs = 50;



};

#endif // CAMERAWORKER_H
