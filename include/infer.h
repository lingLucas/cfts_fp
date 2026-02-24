#ifndef INFER_H
#define INFER_H

#include <opencv2/opencv.hpp>
#include "public.h"
#include "config.h"
#include "types.h"
#include "SAHI.h"

using namespace nvinfer1;
using namespace detect;


class YoloDetector
{
public:
    YoloDetector(
        const std::string trtFile,
        int gpuId=kGpuId,
        float nmsThresh=kNmsThresh,
        float confThresh=kConfThresh,
        int numClass=kNumClass
    );
    ~YoloDetector();

    std::vector<Detection> inference(cv::Mat& img);
    static void draw_image(cv::Mat& img, std::vector<Detection>& inferResult);

    std::vector<DetectionRect> inference_rect(cv::Mat& img);

    static void draw_image_rect(cv::Mat& img, std::vector<DetectionRect>& inferResult);

    std::vector<DetectionRect> inference_with_sahi(cv::Mat& img);

private:
    void get_engine();

private:
    Logger              gLogger;
    std::string         trtFile_;

    int                 numClass_;
    float               nmsThresh_;
    float               confThresh_;

    ICudaEngine *       engine;
    IRuntime *          runtime;
    IExecutionContext * context;

    cudaStream_t        stream;

    float *             outputData;
    std::vector<void *> vBufferD;
    float *             transposeDevice;
    float *             decodeDevice;

    int                 OUTPUT_CANDIDATES;  // 8400: 80 * 80 + 40 * 40 + 20 * 20
};

#endif  // INFER_H
