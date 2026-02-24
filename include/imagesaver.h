#pragma once
#include <QObject>
#include <QImage>

class ImageSaver : public QObject
{
    Q_OBJECT
public:
    explicit ImageSaver(QObject* parent = nullptr);

public slots:
    void saveTripleImage(
        int camIndex,
        int groupId,
        int exposureIndex,
        const QImage& img
        );


    void setSaveEnabled(bool enable);

private:
    QString makeFileName(
        int camIndex,
        int groupId,
        int exposureIndex
        );

    std::atomic_bool m_saveEnabled {false};
};
