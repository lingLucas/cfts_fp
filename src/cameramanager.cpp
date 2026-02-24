#include "cameramanager.h"
#include "GeneralGrab.h"
#include "GeneralGrabWithGrabber.h"

CameraManager::CameraManager(QObject *parent):QObject(parent)
{
    qDebug()<<"init camera";
    ItkManInitialize();
    probe();
    saver = new ImageSaver(this);

}

CameraManager::~CameraManager()
{
    for (auto& cam : m_cameras) {
        QMetaObject::invokeMethod(cam.worker, "close", Qt::BlockingQueuedConnection);
        cam.thread->quit();
        cam.thread->wait();
        // delete cam.worker;
        delete cam.thread;
    }
    ItkManTerminate();
}


bool CameraManager::probe()
{
    m_devices.clear();

    uint32_t count = 0;
    if (ItkManGetDeviceCount(&count) != ITKSTATUS_OK)
        return false;

    for (uint32_t i = 0; i < count; ++i) {
        ITKDEV_INFO info {};
        if (ItkManGetDeviceInfo(i, &info) != ITKSTATUS_OK)
            continue;

        if (QString(info.SerialNumber).isEmpty())
            continue;

        ItkCamera cam;
        cam.g_nIndex  = i;
        cam.g_devInfo = info;
        m_devices.push_back(cam);
    }

    return true;
}

QStringList CameraManager::GetDeviceList() const
{
    QStringList names;
    for (int i = 0; i < m_devices.size(); ++i)
        names << QString("%1 %2").arg(m_devices[i].g_devInfo.FullName, m_devices[i].g_devInfo.SerialNumber);
    return names;
}


void CameraManager::applyParams(int index, const CameraParams& params)
{
    if (!m_cameras.contains(index)) return;

    QMetaObject::invokeMethod(
        m_cameras[index].worker,
        "applyParams",
        Qt::QueuedConnection,
        Q_ARG(CameraParams, params)
        );
}


void CameraManager::createCamera(int index)
{
    if (m_cameras.contains(index))
        return;

    CamNode node;
    node.thread = new QThread;
    node.worker = new CameraWorker(index);

    node.worker->moveToThread(node.thread);

    connect(node.thread, &QThread::finished, node.worker, &QObject::deleteLater);

    connect(node.worker, &CameraWorker::imageReady,
            this, &CameraManager::imageReady);

    connect(node.worker, &CameraWorker::tripleExposureFrame,
            this, &CameraManager::tripleExposureFrame);

    connect(node.worker, &CameraWorker::opened,
            this, &CameraManager::onOpened);

    connect(node.worker, &CameraWorker::grabStarted,
            this, &CameraManager::onGrabStarted);

    connect(node.worker, &CameraWorker::grabStopped,
            this, &CameraManager::onGrabStopped);

    connect(node.worker, &CameraWorker::closed,
            this, &CameraManager::onClosed);

    connect(node.worker, &CameraWorker::tripleExposureFrame,
            saver,  &ImageSaver::saveTripleImage,
            Qt::QueuedConnection);

    node.thread->start();
    m_cameras[index] = node;
    m_states[index] = CameraState::Closed;

}


void CameraManager::startTripleExposureLoop(int index)
{
    if (!m_cameras.contains(index))
        return;

    if (m_states[index] != CameraState::Grabbing) {
        qWarning() << "camera not grabbing";
        return;
    }

    QMetaObject::invokeMethod(
        m_cameras[index].worker,
        "startTripleExposureLoop",
        Qt::QueuedConnection
        );
}


void CameraManager::stopTripleExposureLoop(int index)
{
    if (!m_cameras.contains(index))
        return;

    QMetaObject::invokeMethod(
        m_cameras[index].worker,
        "stopTripleExposureLoop",
        Qt::QueuedConnection
        );
}


void CameraManager::open(int index)
{
    if (!m_cameras.contains(index)){
        createCamera(index);
    }

    if (m_states[index] != CameraState::Closed &&
        m_states[index] != CameraState::Error)
        return;
    m_states[index] = CameraState::Opening;
    emit cameraStateChanged(index, CameraState::Opening);
    qDebug()<<" CameraState::Opening";
    QMetaObject::invokeMethod(m_cameras[index].worker,
                              "open",
                              Qt::QueuedConnection);
}

void CameraManager::startGrab(int index)
{
    if (m_states[index] != CameraState::Opened)
        return;

    m_states[index] = CameraState::Grabbing;
    emit cameraStateChanged(index, CameraState::Grabbing);
    startTripleExposureLoop(index);
    qDebug()<<"camera "<<index<<" Grabbing";
    QMetaObject::invokeMethod(m_cameras[index].worker, "startGrab", Qt::QueuedConnection);
}

void CameraManager::stopGrab(int index)
{
    if (m_states[index] != CameraState::Grabbing)
        return;

    m_states[index] = CameraState::Stopping;
    emit cameraStateChanged(index, CameraState::Stopping);
    QMetaObject::invokeMethod(m_cameras[index].worker, "stopGrab", Qt::QueuedConnection);
}

void CameraManager::close(int index)
{
    if (!m_cameras.contains(index))
        return;

    if (m_states[index] != CameraState::Opened
        && m_states[index] != CameraState::Grabbing
        && m_states[index] != CameraState::Stopping )
        return;

    m_states[index] = CameraState::Closing;
    emit cameraStateChanged(index, CameraState::Closing);

    QMetaObject::invokeMethod(m_cameras[index].worker,
                              "close",
                              Qt::QueuedConnection);
}


// ================== slots from worker ==================

void CameraManager::onOpened(int index, bool ok)
{
    qDebug() << "onOpened args:" << index << ok;
    // ok=true;
    if (!ok) {
        qWarning() << "Camera open failed:" << index ;
        m_states[index] = CameraState::Error;
        emit cameraStateChanged(index, CameraState::Error);
        return;
    }
    qDebug()<<"camera "<<index<<" Opened";
    m_states[index] = CameraState::Opened;
    emit cameraStateChanged(index, CameraState::Opened);

    if (m_autoGrabAfterOpen.contains(index)) {
        m_autoGrabAfterOpen.remove(index);
        setExposureConfigFile(0, "D:/work/cfts_cuda_mc/config/expTime.txt");
        startGrab(index);

    }
}

void CameraManager::onGrabStarted(int index, bool ok)
{
    // ok=true;
    if (!ok) {
        qWarning() << "Grab start failed:" << index;
        m_states[index] = CameraState::Error;
        emit cameraStateChanged(index, CameraState::Error);
        return;
    }

    m_states[index] = CameraState::Grabbing;
    emit cameraStateChanged(index, CameraState::Grabbing);
}

void CameraManager::onGrabStopped(int index, bool ok)
{
    Q_UNUSED(ok);
    if (!ok) {
        qWarning() << "Grab stop failed:" << index;
        m_states[index] = CameraState::Error;
        emit cameraStateChanged(index, CameraState::Error);
        return;
    }

    qDebug()<<"camera "<<index<<" stopGrabed";
    m_states[index] = CameraState::Opened;
    emit cameraStateChanged(index, CameraState::Opened);
    // close(index);
}

void CameraManager::onClosed(int index, bool ok)
{
    Q_UNUSED(ok)
    qDebug()<<"camera "<<index<<" Closed";
    m_states[index] = CameraState::Closed;
    emit cameraStateChanged(index, CameraState::Closed);
}


void CameraManager::toggleCamera(int index)
{
    auto state = m_states.value(index, CameraState::Closed);
    qDebug() << "点击相机 index =" << index
             << "state =" << int(state);
    if (state == CameraState::Closed) {
        m_autoGrabAfterOpen.insert(index);
        open(index);
    }
    else if(state == CameraState::Opened){
        startGrab(index);
        // startTripleExposureLoop(index);
    }
    else if (state == CameraState::Grabbing) {
        stopGrab(index);
    }
}


void CameraManager::setExposureConfigFile(int index, const QString& path)
{
    if (!m_cameras.contains(index))
        return;

    QMetaObject::invokeMethod(
        m_cameras[index].worker,
        "setExposureConfigFile",
        Qt::QueuedConnection,
        Q_ARG(QString, path)
        );
}


void CameraManager::setSaveEnabled(bool enable)
{
    if (!saver) return;

    QMetaObject::invokeMethod(
        saver,
        "setSaveEnabled",
        Qt::QueuedConnection,
        Q_ARG(bool, enable)
        );
}
