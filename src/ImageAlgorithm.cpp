#include "ImageAlgorithm.h"
#include <QDebug>


ImageAlgorithm::ImageAlgorithm(QObject *parent, bool useSahi, std::string trtFile)
    : QObject{parent}
{
    SahiCheck = useSahi;
    detector =  new YoloDetector(trtFile);
}

void ImageAlgorithm::setEnabled(bool enable)
{
    m_enabled.store(enable, std::memory_order_relaxed);
}


void ImageAlgorithm::onFrame(cv::Mat frame)
{
    // cv::Mat gray;
    // cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    // emit sendFrameResult(gray);
    if (!m_enabled.load()) {
        emit sendFrameResult(frame);
        return;  // 关闭状态不处理
    }
    if (frame.empty()) return;

    qDebug() << "VideoFunc emit image, size=" << frame.cols << frame.rows;

    std::vector<DetectionRect> res;
    if(SahiCheck==true){
        res = detector->inference_with_sahi(frame);
    }else{
        res = detector->inference_rect(frame);
    }

    // draw result on image
    YoloDetector::draw_image_rect(frame, res);
    qDebug()<<"res size"<<res.size();

    emit sendFrameResult(frame);
    emit sendDetectResult(res);

}

void ImageAlgorithm::onQFrame(const QImage &img)
{
    // cv::Mat gray;
    // cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    // emit sendFrameResult(gray);
    // qDebug() << "onQFrame";
    Mat frame = ImageConvert::QImageToMat(img).clone();
    if (frame.channels() == 1)
        cv::cvtColor(frame, frame, cv::COLOR_GRAY2BGR);
    // qDebug() << "VideoFunc emit image, size=" << frame.cols << frame.rows;
    // qDebug()<<m_enabled;
    if (!m_enabled.load()) {
        emit sendFrameResult(frame);
        return;  // 关闭状态不处理
    }
    if (frame.empty()) return;

    qDebug() << "1" ;

    std::vector<DetectionRect> res;
    if(SahiCheck==true){
        qDebug() << "2" ;
        res = detector->inference_with_sahi(frame);
        qDebug() << "3" ;
    }else{
        res = detector->inference_rect(frame);
    }

    // draw result on image
    YoloDetector::draw_image_rect(frame, res);
    qDebug()<<"res size"<<res.size();

    emit sendFrameResult(frame);
    emit sendDetectResult(res);

}



void ImageAlgorithm::processImg(cv::Mat frame)
{
    // cv::Mat gray;
    // cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    // emit sendFrameResult(gray);

    if (!m_enabled.load()) {
        emit sendFrameResult(frame);
        return;  // 关闭状态不处理
    }
    if (frame.empty()) return;

    qDebug() << "VideoFunc emit image, size=" << frame.cols << frame.rows;

    std::vector<DetectionRect> res;
    if(SahiCheck==true){
        res = detector->inference_with_sahi(frame);
    }else{
        res = detector->inference_rect(frame);
    }

    // draw result on image
    YoloDetector::draw_image_rect(frame, res);
    qDebug()<<"res size"<<res.size();

    emit sendFrameResult(frame);
    emit sendDetectResult(res);

}


std::vector<std::vector<cv::Point2f>> ImageAlgorithm::XldToOpenCV(const HObject &ho_Contours)
{
    HTuple count;
    CountObj(ho_Contours, &count);

    std::vector<std::vector<cv::Point2f>> result;

    for (int i = 1; i <= count.I(); i++)
    {
        HObject contour;
        SelectObj(ho_Contours, &contour, i);

        HTuple rows, cols;
        GetContourXld(contour, &rows, &cols);

        std::vector<cv::Point2f> pts;
        pts.reserve(rows.Length());

        for (int k = 0; k < rows.Length(); k++)
        {
            float y = rows[k].D();  // row
            float x = cols[k].D();  // col
            pts.emplace_back(x, y); // OpenCV uses (x,y)
        }

        result.push_back(pts);
    }

    return result;
}


Mat ImageAlgorithm::PaintMat(const std::vector<std::vector<cv::Point2f>> &vec_in, const Mat &input)
{
    Mat re = input.clone();
    for (auto &cont : vec_in)
    {
        for (size_t i = 1; i < cont.size(); i++)
        {
            cv::line(re, cont[i-1], cont[i], cv::Scalar(0, 255, 0), 2);
        }
    }
    return re;
}

std::vector<std::vector<cv::Point2f>> ImageAlgorithm::findBarFlaw(const HObject &ho_Image)
{

    HObject  ho_ImgCrop, ho_ROI, ho_ImageMean;
    HObject  ho_Region, ho_RegionDifference, ho_RegionClosing;
    HObject  ho_ConnectedRegions, ho_SelectedRegions, ho_RegionUnion;
    HObject  ho_ImageReduced, ho_LinesXLD, ho_LinesMerged, ho_SelectedXLD;
    HObject  ho_UnionContours, ho_LinesResult, ho_SingleContour;
    HObject  ho_SingleLine, ho_Region1, ho_RegionUnion1, ho_Contours;
    HObject  ho_ContoursToOriginal;

    // Local control variables
    HTuple  hv_Width, hv_Height, hv_WidthCrop, hv_HeightCrop;
    HTuple  hv_Number, hv_k, hv_RowBegin, hv_ColBegin, hv_RowEnd;
    HTuple  hv_ColEnd, hv_Nr, hv_Nc, hv_Dist, hv_xl;
    HTuple  hv_RowOffset, hv_ColOffset, hv_HomMat2D, hv_HomMat2DTranslate;

    GetImageSize(ho_Image, &hv_Width, &hv_Height);
    hv_RowOffset = 120;
    hv_ColOffset = 30;

    CropRectangle1(ho_Image, &ho_ImgCrop, hv_RowOffset, hv_ColOffset, 320, 1284);
    GetImageSize(ho_ImgCrop, &hv_WidthCrop, &hv_HeightCrop);
    GenRectangle1(&ho_ROI, 55, 308, 98, 828);

    ScaleImage(ho_ImgCrop, &ho_ImgCrop, 1.2, 0);

    MeanImage(ho_ImgCrop, &ho_ImageMean, 31, 31);
    DynThreshold(ho_ImgCrop, ho_ImageMean, &ho_Region, 20, "light");
    Difference(ho_Region, ho_ROI, &ho_RegionDifference);
    ClosingRectangle1(ho_RegionDifference, &ho_RegionClosing, 1, 1);
    Connection(ho_RegionClosing, &ho_ConnectedRegions);
    SelectShape(ho_ConnectedRegions, &ho_SelectedRegions, "area", "and", 30, 3000);
    Union1(ho_SelectedRegions, &ho_RegionUnion);
    ReduceDomain(ho_ImgCrop, ho_RegionUnion, &ho_ImageReduced);
    LinesGauss(ho_ImageReduced, &ho_LinesXLD, 0.7, 3, 18, "light", "true", "bar-shaped",
               "true");
    UnionCollinearContoursXld(ho_LinesXLD, &ho_LinesMerged, 20, 2, 2, 0.1, "attr_keep");
    SelectShapeXld(ho_LinesMerged, &ho_SelectedXLD, "contlength", "and", 50, 1000);
    UnionAdjacentContoursXld(ho_SelectedXLD, &ho_UnionContours, 10, 0.1, "attr_keep");

    GenEmptyObj(&ho_LinesResult);
    CountObj(ho_UnionContours, &hv_Number);

    for (hv_k=1; hv_k.Continue(hv_Number, 1); hv_k += 1)
    {
        SelectObj(ho_UnionContours, &ho_SingleContour, hv_k);
        FitLineContourXld(ho_SingleContour, "tukey", -1, 0, 8, 5, &hv_RowBegin, &hv_ColBegin,
                          &hv_RowEnd, &hv_ColEnd, &hv_Nr, &hv_Nc, &hv_Dist);

        hv_xl = hv_Nc/hv_Nr;
        if (0 != (int((hv_xl.TupleAbs())<0.1)))
        {
            GenContourPolygonXld(&ho_SingleLine, hv_RowBegin.TupleConcat(hv_RowEnd), hv_ColBegin.TupleConcat(hv_ColEnd));
            ConcatObj(ho_LinesResult, ho_SingleLine, &ho_LinesResult);
        }
    }

    GenRegionContourXld(ho_LinesResult, &ho_Region1, "filled");
    Union1(ho_Region1, &ho_RegionUnion1);
    GenContourRegionXld(ho_RegionUnion1, &ho_Contours, "center");
    HomMat2dIdentity(&hv_HomMat2D);
    HomMat2dTranslate(hv_HomMat2D, hv_RowOffset, hv_ColOffset, &hv_HomMat2DTranslate);

    AffineTransContourXld(ho_Contours, &ho_ContoursToOriginal, hv_HomMat2DTranslate);
    std::vector<std::vector<cv::Point2f>> xld_result = XldToOpenCV(ho_ContoursToOriginal);

    std::cout << xld_result.size() << std::endl;
    return xld_result;
}


int ImageAlgorithm::findRectBarFlawAi(cv::Mat &image, bool useSahi)
{
    // std::string trtFile = "D:/work/v8trt_cuda/engine/yolov8s.engine";
    // YoloDetector detector(trtFile);
    std::vector<DetectionRect> res;
    if(useSahi==true){
        res = detector->inference_with_sahi(image);
    }else{
        res = detector->inference_rect(image);
    }

    // draw result on image
    YoloDetector::draw_image_rect(image, res);
    return 0;
}
