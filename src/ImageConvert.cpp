#include "ImageConvert.h"


ImageConvert::ImageConvert() {}



//Mat转图像
QImage ImageConvert::MatToQImage(const cv::Mat& mat)
{
    // 8-bits unsigned, NO. OF CHANNELS = 1
    if (mat.type() == CV_8UC1)
    {
        QImage image(mat.cols, mat.rows, QImage::Format_Indexed8);
        // Set the color table (used to translate colour indexes to qRgb values)
        image.setColorCount(256);
        for (int i = 0; i < 256; i++)
        {
            image.setColor(i, qRgb(i, i, i));
        }
        // Copy input Mat
        uchar *pSrc = mat.data;
        for (int row = 0; row < mat.rows; row++)
        {
            uchar *pDest = image.scanLine(row);
            memcpy(pDest, pSrc, mat.cols);
            pSrc += mat.step;
        }
        return image;
    }
    // 8-bits unsigned, NO. OF CHANNELS = 3
    else if (mat.type() == CV_8UC3)
    {
        // Copy input Mat
        const uchar *pSrc = (const uchar*)mat.data;
        // Create QImage with same dimensions as input Mat
        QImage image(pSrc, mat.cols, mat.rows, mat.step, QImage::Format_RGB888);
        return image.rgbSwapped();
    }
    else if (mat.type() == CV_8UC4)
    {
        // Copy input Mat
        const uchar *pSrc = (const uchar*)mat.data;
        // Create QImage with same dimensions as input Mat
        QImage image(pSrc, mat.cols, mat.rows, mat.step, QImage::Format_ARGB32);
        return image.copy();
    }
    else
    {
        return QImage();
    }
}


Mat ImageConvert::QImageToMat(const QImage &image, bool cloneImageData)
{
    switch (image.format())
    {
    // 8-bit, 4 channel (RGBA)
    case QImage::Format_ARGB32:
    case QImage::Format_ARGB32_Premultiplied:
    {
        cv::Mat mat(image.height(), image.width(),
                    CV_8UC4,
                    (void*)image.constBits(),
                    image.bytesPerLine());
        return (cloneImageData ? mat.clone() : mat);
    }

    // 8-bit, 3 channel (RGB888)
    case QImage::Format_RGB32:
    case QImage::Format_RGB888:
    {
        QImage swapped = image;
        if (image.format() == QImage::Format_RGB888)
            swapped = image.rgbSwapped(); // Qt是RGB，OpenCV默认BGR

        cv::Mat mat(swapped.height(), swapped.width(),
                    CV_8UC3,
                    (void*)swapped.constBits(),
                    swapped.bytesPerLine());
        return (cloneImageData ? mat.clone() : mat);
    }

    // 8-bit, 1 channel (grayscale)
    case QImage::Format_Indexed8:
    {
        cv::Mat mat(image.height(), image.width(),
                    CV_8UC1,
                    (void*)image.constBits(),
                    image.bytesPerLine());
        return (cloneImageData ? mat.clone() : mat);
    }
    case QImage::Format_Grayscale8:
    {
        cv::Mat mat(image.height(), image.width(),
                    CV_8UC1,
                    (void*)image.constBits(),
                    image.bytesPerLine());
        return (cloneImageData ? mat.clone() : mat);
    }

    default:
        qWarning() << "QImageToCvMat() - Unsupported QImage format:"
                   << image.format();
        return cv::Mat();
    }
}


HObject ImageConvert::QImage2HObject(const QImage &qimage)
{
    HObject hv_image;
    int width = qimage.width();
    int height = qimage.height();
    QImage::Format format = qimage.format();
    if(format == QImage::Format_RGB32 ||
        format == QImage::Format_ARGB32 ||
        format == QImage::Format_ARGB32_Premultiplied)
    {
        GenImageInterleaved(&hv_image,(Hlong)qimage.bits(),"bgrx",qimage.width(),qimage.height(),0,"byte",width, height, 0, 0, 8, 0);
    }
    else if(format == QImage::Format_RGB888)
    {
        GenImageInterleaved(&hv_image,(Hlong)qimage.bits(),"bgr",qimage.width(),qimage.height(),0,"byte",width, height, 0, 0, 8, 0);
    }
    else if(format == QImage::Format_Grayscale8 || format == QImage::Format_Indexed8)
    {
        GenImage1(&hv_image,"byte", width, height, (Hlong)qimage.bits());
    }
    return hv_image;
}

bool ImageConvert::Mat2HObject(const cv::Mat &in, HalconCpp::HObject &out)
{
    //转换
    int W = in.cols;
    int H = in.rows;
    if (in.type() == CV_8UC3)
    {
        std::vector<cv::Mat> vecM(3);
        cv::split(in, vecM);
        uchar* pR = vecM[2].data;
        uchar* pG = vecM[1].data;
        uchar* pB = vecM[0].data;
        for (int i = 0; i < H; i++)
        {
            memcpy(pR + W*i, vecM[2].data + vecM[2].step*i, W);
            memcpy(pG + W*i, vecM[1].data + vecM[1].step*i, W);
            memcpy(pB + W*i, vecM[0].data + vecM[0].step*i, W);
        }
        HalconCpp::GenImage3(&out, "byte", W, H, (Hlong)pR, (Hlong)pG, (Hlong)pB);
        return true;
    }
    else if (in.type() == CV_8UC1 || in.type() == CV_8U)
    {
        uchar* p = in.data;
        for (int i = 0; i < H; i++)
        {
            memcpy(p + W*i, in.data + in.step*i, W);
        }
        HalconCpp::GenImage1(&out, "byte", W, H, (Hlong)p);
        return true;
    }
    return false;
}


Mat ImageConvert::HObject2Mat(const HObject& ho_Image)
{
    HTuple hv_Pointer, hv_Type, hv_Width, hv_Height;

    // 1. 获取图像指针、类型、宽高
    GetImagePointer1(ho_Image, &hv_Pointer, &hv_Type, &hv_Width, &hv_Height);

    int width  = hv_Width.I();
    int height = hv_Height.I();
    unsigned char* ptr = (unsigned char*)hv_Pointer.L();

    // 2. 根据图像类型创建 Mat（灰度图）
    if (hv_Type.S() == "byte")
    {
        return cv::Mat(height, width, CV_8UC1, ptr).clone();
    }
    else
    {
        throw std::runtime_error("Unsupported image type: " + std::string(hv_Type.S()));
    }
}


cv::Mat HObject2Mat_RGB(const HObject& ho_Image)
{
    HTuple rPtr, gPtr, bPtr, type, width, height;

    // 获取 R G B 三个通道
    GetImagePointer3(ho_Image, &rPtr, &gPtr, &bPtr, &type, &width, &height);

    int w = width.I();
    int h = height.I();

    cv::Mat matR(h, w, CV_8UC1, (unsigned char*)rPtr.L());
    cv::Mat matG(h, w, CV_8UC1, (unsigned char*)gPtr.L());
    cv::Mat matB(h, w, CV_8UC1, (unsigned char*)bPtr.L());

    // Halcon 是 R-G-B，OpenCV 是 B-G-R，需要合并
    std::vector<cv::Mat> channels = { matB, matG, matR };
    cv::Mat result;
    cv::merge(channels, result);

    return result.clone();
}


// cv::Mat HObject2MatAuto(const HObject& ho_Image)
// {
//     HTuple channels;
//     CountChannels(ho_Image, &channels);

//     if (channels.I() == 1)
//         return HObject2Mat(ho_Image);
//     else if (channels.I() == 3)
//         return HObject2Mat_RGB(ho_Image);
//     else
//         throw std::runtime_error("Unsupported channel count.");
// }
