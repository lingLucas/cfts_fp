#include "imagesaver.h"
#include <QtConcurrent>
#include <QDir>
#include <QFileInfo>

ImageSaver::ImageSaver(QObject* parent)
    : QObject(parent)
{
}

QString ImageSaver::makeFileName(int camIndex,
                                 int groupId,
                                 int expIdx)
{
    return QString("cam%1_group%2_exp%3.png")
    .arg(camIndex)
        .arg(groupId, 6, 10, QChar('0'))
        .arg(expIdx);
}

void ImageSaver::saveTripleImage(int camIndex,
                                 int groupId,
                                 int expIdx,
                                 const QImage& img)
{
    if (!m_saveEnabled.load())
        return;
    QImage copy = img.copy();
    QString ts = QDateTime::currentDateTime()
                     .toString("hhmmss");

    QString dir = QString("D:/capture/cam%1").arg(camIndex);
    QString path = dir + "/" + ts + "_" +makeFileName(
                       camIndex, groupId, expIdx);

    QtConcurrent::run([copy, path, dir]() {
        QDir().mkpath(dir);
        copy.save(path);
    });
}


void ImageSaver::setSaveEnabled(bool enable)
{
    m_saveEnabled.store(enable);
    qDebug() << "[ImageSaver] save enabled =" << enable;
}
