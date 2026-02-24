#ifndef IMAGEALGORITHM_H
#define IMAGEALGORITHM_H

#include <QObject>
#include <opencv2/opencv.hpp>
#include <HalconCpp.h>
#include <HDevThread.h>
#include "ImageConvert.h"
#include "infer.h"

using namespace HalconCpp;
class ImageAlgorithm : public QObject
{
    Q_OBJECT
public:
    explicit ImageAlgorithm(QObject *parent = nullptr, bool useSahi=true, std::string trtFile = "D:/work/py_projects/deep_learn/yolov8/runs/detect/train/weights/crack.engine");

    std::vector<std::vector<cv::Point2f>> findBarFlaw(const HObject &ho_Image);

    std::vector<std::vector<cv::Point2f>> XldToOpenCV(const HObject &ho_Contours);

    Mat PaintMat(const std::vector<std::vector<cv::Point2f>> &vec_in, const Mat &input);

    int findRectBarFlawAi(cv::Mat &image, bool useSahi);

    YoloDetector *detector;
    bool SahiCheck;

public slots:

    void processImg(cv::Mat frame);
    void setEnabled(bool enable);

    void onFrame(const cv::Mat img);

    void onQFrame(const QImage &img);

signals:
    void sendFrameResult(cv::Mat frame);

    void sendDetectResult(const std::vector<DetectionRect>& res);

private:
    std::atomic_bool m_enabled{false};

};

#endif // IMAGEALGORITHM_H
