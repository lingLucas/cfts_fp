#ifndef YOLOCLASSIFY_H
#define YOLOCLASSIFY_H
#include "NvInfer.h"
#include "opencv2/opencv.hpp"
#include "types.h"
#include "NvInferPlugin.h"
// #include "common.hpp"
#include "public.h"
#include "config.h"
using namespace cls;
class YoloClassify
{
public:
    explicit YoloClassify(const std::string engine_file_path, int gpuId=kGpuId);

    ~YoloClassify();
    void make_pipe(bool warmup = true);

    void copy_from_Mat(const cv::Mat& image);

    void copy_from_Mat(const cv::Mat& image, const cv::Size& size);

    void infer();

    void postprocess(std::vector<ClassifyObject>& objs);

    static void draw_objects(const cv::Mat&                  image,
                             cv::Mat&                        res,
                             const std::vector<ClassifyObject>&      objs,
                             const std::vector<std::string>& CLASS_NAMES);

    int                  num_bindings;
    int                  num_inputs  = 0;
    int                  num_outputs = 0;
    std::vector<Binding> input_bindings;
    std::vector<Binding> output_bindings;
    std::vector<void*>   host_ptrs;
    std::vector<void*>   device_ptrs;

private:
    nvinfer1::ICudaEngine*       engine  = nullptr;
    nvinfer1::IRuntime*          runtime = nullptr;
    nvinfer1::IExecutionContext* context = nullptr;
    cudaStream_t                 stream  = nullptr;
    // Logger                       gLogger{nvinfer1::ILogger::Severity::kERROR};
    Logger              gLogger;
};

#endif // YOLOCLASSIFY_H
