#include "cameraworker.h"
#include "GeneralGrab.h"
#include "GeneralGrabWithGrabber.h"
#include <QDebug>

CameraWorker::CameraWorker(int camIndex, QObject *parent)
    : QObject{parent}
{
    m_ctx.g_nIndex = camIndex;
}

CameraWorker::~CameraWorker()
{
    closeImpl();
}

void CameraWorker::open()
{
    bool ok = openImpl();
    emit opened(m_ctx.g_nIndex, ok);
}

void CameraWorker::startGrab()
{
    bool ok = startGrabImpl();
    emit grabStarted(int(m_ctx.g_nIndex), ok);
}

void CameraWorker::stopGrab()
{
    bool ok = stopGrabImpl();
    emit grabStopped(int(m_ctx.g_nIndex), ok);
}


void CameraWorker::close()
{
    bool ok = closeImpl();
    emit closed(int(m_ctx.g_nIndex), ok);
}


bool CameraWorker::openImpl()
{
    uint32_t status;


    status = ItkDevOpen(m_ctx.g_nIndex, ITKDEV_VAL_ACCESS_MODE_EXCLUSIVE, &m_ctx.g_hCamera);
    qDebug() << "[openImpl] ItkDevOpen ret =" << status;
    if (status != ITKSTATUS_OK){
        qDebug()<<"status is not ok";
        return false;
    }

    qDebug()<<"status is ok";
    ITKDEV_INFO info{};
    status =  ItkManGetDeviceInfo(m_ctx.g_nIndex, &info);
    qDebug() << "[openImpl] ItkManGetDeviceInfo ret =" << status;

    m_ctx.g_devInfo = info;

    // // 判断接口类型
    // void* hwnfo = nullptr;
    // ITK_CXP_DEV_INFO cxp{};
    // ITK_GVB_DEV_INFO gvb{};
    // ITK_CL_DEV_INFO  cl{};

    // if (!strcmp(m_ctx.g_devInfo.DeviceClass, "CoaXPress")) {
    //     ItkManGetCXPDeviceInfo(m_ctx.g_nIndex, &cxp);
    //     hwnfo = &cxp;
    // } else if (!strcmp(m_ctx.g_devInfo.DeviceClass, "GigEVisionBoard")) {
    //     ItkManGetGVBDeviceInfo(m_ctx.g_nIndex, &gvb);
    //     hwnfo = &gvb;
    // } else if (!strcmp(m_ctx.g_devInfo.DeviceClass, "CameraLink")) {
    //     ItkManGetCLDeviceInfo(m_ctx.g_nIndex, &cl);
    //     hwnfo = &cl;
    // }
    // else {
    //     return true;
    // }

    // if (hwnfo) {
    //     m_ctx.g_hBoard = IKapOpenWithSpecificInfo(hwnfo);
    //     if (m_ctx.g_hBoard == INVALID_HANDLE_VALUE)
    //         return false;
    // }
    GetAllConfigureMethods(&m_ctx);
    configureCamera();

    return true;
}

bool CameraWorker::startGrabImpl()
{
    if (m_ctx.g_hBoard != INVALID_HANDLE_VALUE) {
        if (!ConfigureFrameGrabber(&m_ctx))
            return false;

        if (IKapRegisterCallback(
                m_ctx.g_hBoard,
                IKEvent_FrameReady,
                &CameraWorker::onFrameReady,
                this) != IKStatus_Success)
            return false;

        if (!StartGrabImage(&m_ctx))
            return false;
    } else {
        if (!CreateStreamAndBuffer(&m_ctx))
            return false;

        if (!ConfigureStream(&m_ctx))
            return false;

        if (ItkStreamRegisterCallback(
                m_ctx.g_hStream,
                ITKSTREAM_VAL_EVENT_TYPE_END_OF_FRAME,
                &CameraWorker::onEndOfFrame,
                this) != ITKSTATUS_OK)
            return false;

        if (ItkStreamStart(m_ctx.g_hStream, m_ctx.g_grabCount) != ITKSTATUS_OK)
            return false;
    }

    m_ctx.g_bGrabbing = true;
    return true;
}

bool CameraWorker::stopGrabImpl()
{
    if (!m_ctx.g_bGrabbing)
        return true;

    if (m_ctx.g_hBoard != INVALID_HANDLE_VALUE) {
        IKapUnRegisterCallback(m_ctx.g_hBoard, IKEvent_FrameReady);
        StopGrabImage(&m_ctx);
    } else {
        ItkStreamStop(m_ctx.g_hStream);
        ItkStreamUnregisterCallback(m_ctx.g_hStream,
                                    ITKSTREAM_VAL_EVENT_TYPE_END_OF_FRAME);
        ItkDevFreeStream(m_ctx.g_hStream);
    }

    ItkBufferFree(m_ctx.g_hCvtBuffer);
    m_ctx.g_bGrabbing = false;
    return true;
}

bool CameraWorker::closeImpl()
{
    stopGrabImpl();

    if (m_ctx.g_hCamera)
        ItkDevClose(m_ctx.g_hCamera);
        m_ctx.g_hCamera = nullptr;


    if (m_ctx.g_hBoard != INVALID_HANDLE_VALUE)
        IKapClose(m_ctx.g_hBoard);
    uint32_t camera_id = m_ctx.g_nIndex;
    m_ctx = ItkCamera{};
    m_ctx.g_nIndex = camera_id;
    return true;
}


void CALLBACK CameraWorker::onFrameReady(void* ctx)
{
    auto* self = static_cast<CameraWorker*>(ctx);

    int idx = 0;
    IKAPBUFFERSTATUS status;
    IKapGetInfo(self->m_ctx.g_hBoard, IKP_CURRENT_BUFFER_INDEX, &idx);
    IKapGetBufferStatus(self->m_ctx.g_hBoard, idx, &status);

    if (status.uFull) {
        QImage img = ImageFromGrabber(&self->m_ctx);
        emit self->imageReady(int(self->m_ctx.g_nIndex), img);
    }

    IKapReleaseBuffer(self->m_ctx.g_hBoard, idx);
}


void IKAPC_CC CameraWorker::onEndOfFrame(uint32_t, void* ctx)
{
    auto* self = static_cast<CameraWorker*>(ctx);

    ITKBUFFER buf = nullptr;
    uint32_t state = 0;

    ItkStreamGetPrm(self->m_ctx.g_hStream, ITKSTREAM_PRM_CURRENT_BUFFER_HANDLE, &buf);
    ItkBufferGetPrm(buf, ITKBUFFER_PRM_STATE, &state);

    if (state == ITKBUFFER_VAL_STATE_FULL) {
        QImage img = ImageFromItkBuffer(&self->m_ctx, buf);
        // qDebug()<<"djalkjdlajskdj";
        // emit self->imageReady(int(self->m_ctx.g_nIndex), img);
        self->handleFrame(img);
    }

    ItkStreamClearBuffer(self->m_ctx.g_hStream, buf);
}

void CameraWorker::configureCamera()
{
    // // 推荐顺序
    // SetChunkData(&m_ctx, false);

    if (m_params.width > 0)
        SetWidth(&m_ctx, m_params.width);

    if (m_params.height > 0)
        SetHeight(&m_ctx, m_params.height);

    applyParamsInternal();
}

void CameraWorker::applyParamsInternal()
{
    SetExposureTime(&m_ctx, m_params.exposure);
    SetDigitalGain(&m_ctx, m_params.gain);
    qDebug()<<"m_params.exposure:"<<m_params.exposure;
    double exposure = 0;
    GetExposureTime(&m_ctx, &exposure);
    qDebug()<<"exposure: "<<exposure;


    SetFrameRate(&m_ctx, m_params.frameRate);
     qDebug()<<"m_params.frameRate:"<<m_params.frameRate;
    double frameRate = 0;
    GetFrameRate(&m_ctx, &frameRate);
    qDebug()<<"frameRate: "<<frameRate;
    // SetChunkData(&m_ctx, m_params.chunkEnable);
}


void CameraWorker::applyParams(CameraParams params)
{
    m_params = params;
    applyParamsInternal();
}


// ===================== 三曝光入口 =====================

void CameraWorker::startTripleExposureLoop()
{
    // 曝光序列（单位 us）
    if (!m_exposureFile.isEmpty()) {
        m_exposureList = loadExposureListFromTxt(m_exposureFile);
        qWarning() << "Exposure file found.";
    }

    if (m_exposureList.empty()) {
        // fallback
        m_exposureList = { 2000, 4000, 6000 };
        qWarning() << "Exposure file empty, use default.";
    }

    m_exposureIndex = 0;
    m_groupId = 0;
    m_skipFrames = 1;
    m_tripleLoopEnabled = true;

    // 关闭自动曝光
    // SetAutoExposure(&m_ctx, false);

    // 设置第一档曝光
    SetExposureTime(&m_ctx, m_exposureList[0]);

    qDebug() << "[TripleLoop] started";
}

void CameraWorker::stopTripleExposureLoop()
{
    m_tripleLoopEnabled = false;
    qDebug() << "[TripleLoop] stopped";
}


// ===================== 三曝光核心逻辑 =====================

void CameraWorker::handleFrame(const QImage& img)
{
    // 普通模式
    // qDebug()<<"m_tripleExposureActive: "<<m_tripleLoopEnabled;
    if (!m_tripleLoopEnabled) {
        emit imageReady(int(m_ctx.g_nIndex), img);
        return;
    }


    // ===== 组间等待 =====
    if (m_waitingNextGroup) {
        if (m_groupTimer.elapsed() < m_groupIntervalMs) {
            return;   // 还没到时间，不采
        }
        // 时间到，开始新一组
        m_waitingNextGroup = false;
        m_exposureIndex = 0;
        SetExposureTime(&m_ctx, m_exposureList[0]);
        m_skipFrames = 1;
        return;
    }
    // 切曝光后丢弃一帧
    if (m_skipFrames > 0) {
        m_skipFrames--;
        return;
    }

    // ===== 组内 50ms 等待 =====
    if (m_waitingINGroup) {
        if (m_groupTimer1.elapsed() < m_groupINMs)
            return;

        m_waitingINGroup = false;
        // 时间到了，允许发帧
    }

    // 当前曝光索引
    int expIndex = m_exposureIndex;

    if (expIndex == 0) {
        ++m_groupId;
    }

    // 把图像和曝光编号一起发出去
    // emit imageReady(int(m_ctx.g_nIndex), img);
    emit tripleExposureFrame(
        int(m_ctx.g_nIndex),
        m_groupId,
        expIndex,
        img
        );

    // 切换到下一曝光
    m_exposureIndex++;
    if (m_exposureIndex >= (int)m_exposureList.size()){
        // m_exposureIndex = 0;
        m_waitingNextGroup = true;
        m_groupTimer.restart();
        return;
    }


    SetExposureTime(&m_ctx, m_exposureList[m_exposureIndex]);
    // double exposure = 0;
    // GetExposureTime(&m_ctx, &exposure);
    // qDebug()<<"exposure: "<<exposure;

    // 给下一档曝光一个缓冲帧
    m_skipFrames = 1;
    m_waitingINGroup = true;
    m_groupTimer1.restart();
}





void CameraWorker::setExposureConfigFile(const QString& path)
{
    m_exposureFile = path;
}


