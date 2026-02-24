#include "cameraworker.h"

CameraWorker::CameraWorker(int camIndex, QObject *parent)
    : QObject{parent}
{
    m_ctx.g_nIndex = camIndex;
}
