#pragma once
#include <QObject>
#include <QMap>
#include <QThread>
#include <opencv2/opencv.hpp>
#include "infer.h"
// #include "AlgoResult.h"
#include "ImageAlgorithm.h"


class AlgoManager : public QObject
{
    Q_OBJECT
public:
    explicit AlgoManager(QObject* parent = nullptr);
    ~AlgoManager();

public slots:
    void onFrame(int camId, const cv::Mat& img);

    void onQFrame(int camId, int groupId,
                  int exposureIndex, const QImage& img);

    void setAlgorithmEnabled(bool enabled);

signals:
    void resultReady(const std::vector<DetectionRect> &res);
    void frameReady(const cv::Mat& img);
    void algorithmEnabledChanged(bool enabled);

private:
    struct AlgoCtx {
        ImageAlgorithm* worker;
        QThread* thread;
    };

    QMap<int, AlgoCtx> m_algos;
    void createAlgo(int camId);
};
