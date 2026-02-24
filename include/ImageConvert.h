#ifndef IMAGECONVERT_H
#define IMAGECONVERT_H

#include <opencv2/opencv.hpp>
#include <QImage>
#include <QDebug>
#include <QThread>
#include <HalconCpp.h>
#include <HDevThread.h>
#include <HImage.h>
using namespace HalconCpp;

using namespace cv;

class ImageConvert
{
public:
    explicit ImageConvert();

    static Mat QImageToMat(const QImage &image, bool cloneImageData = true);
    static QImage MatToQImage(const cv::Mat& mat);


    static HObject QImage2HObject(const QImage &qimage);

    static bool Mat2HObject(const cv::Mat &in, HalconCpp::HObject &out);

    static Mat HObject2Mat(const HObject& ho_Image);

};

#endif // IMAGECONVERT_H

