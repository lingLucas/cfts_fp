#include "algomanager.h"
#include "ImageAlgorithm.h"
#include <QThread>

AlgoManager::AlgoManager(QObject* parent)
    : QObject(parent) {}

AlgoManager::~AlgoManager()
{
    for (auto& a : m_algos) {
        a.thread->quit();
        a.thread->wait();
        delete a.worker;
        delete a.thread;
    }
}

void AlgoManager::createAlgo(int camId)
{
    if (m_algos.contains(camId)) return;
    AlgoCtx node;
    node.thread = new QThread;
    node.worker = new ImageAlgorithm();
    node.worker->moveToThread(node.thread);

    connect(node.worker, &ImageAlgorithm::sendDetectResult,
            this, &AlgoManager::resultReady,
            Qt::QueuedConnection);

    connect(node.worker, &ImageAlgorithm::sendFrameResult,
            this, &AlgoManager::frameReady,
            Qt::QueuedConnection);

    node.thread->start();
    m_algos[camId] = node;
}

void AlgoManager::setAlgorithmEnabled(bool enabled)
{
    for (auto& ctx : m_algos) {
        QMetaObject::invokeMethod(
            ctx.worker,
            "setEnabled",
            Qt::QueuedConnection,
            Q_ARG(bool, enabled)
            );
    }

    emit algorithmEnabledChanged(enabled);
}

void AlgoManager::onFrame(int camId, const cv::Mat& img)
{
    createAlgo(camId);
    cv::Mat clone = img.clone();
    QMetaObject::invokeMethod(
        m_algos[camId].worker,
        "onFrame",
        Qt::QueuedConnection,
        // Q_ARG(int, camId),
        Q_ARG(cv::Mat, clone)
        );
}

void AlgoManager::onQFrame(int camId, int groupId,
                           int exposureIndex, const QImage& img)
{
    createAlgo(camId);
    QMetaObject::invokeMethod(
        m_algos[camId].worker,
        "onQFrame",
        Qt::QueuedConnection,
        // Q_ARG(int, camId),
        // Q_ARG(int, groupId),
        // Q_ARG(int, exposureIndex),
        Q_ARG(QImage, img)
        );
}
