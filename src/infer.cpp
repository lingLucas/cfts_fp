#include <iostream>
#include <fstream>

#include <NvOnnxParser.h>

#include "infer.h"
#include "preprocess.h"
#include "postprocess.h"
#include "calibrator.h"
#include "utils.h"

using namespace nvinfer1;
using namespace detect;
namespace fs = std::filesystem;


YoloDetector::YoloDetector(
        const std::string trtFile,
        int gpuId,
        float nmsThresh,
        float confThresh,
        int numClass
    ): trtFile_(trtFile), nmsThresh_(nmsThresh), confThresh_(confThresh), numClass_(numClass)
{
    gLogger = Logger(ILogger::Severity::kERROR);
    cudaSetDevice(gpuId);

    CHECK(cudaStreamCreate(&stream));

    // load engine
    get_engine();

    context = engine->createExecutionContext(ExecutionContextAllocationStrategy::kSTATIC);

    // input
    const char* inputName = engine->getIOTensorName(0);
    context->setInputShape(
        inputName,
        nvinfer1::Dims4{1, 3, kInputH, kInputW}
        );

    // output
    const char* outputName = engine->getIOTensorName(1);
    nvinfer1::Dims outDims = context->getTensorShape(outputName);


    // context->setBindingDimensions(0, nvinfer1::Dims {4, {1, 3, kInputH, kInputW}});
    // // get engine output info
    // nvinfer1::Dims outDims = context->getBindingDimensions(1);  // [1, 84, 8400]

    OUTPUT_CANDIDATES = outDims.d[2];  // 8400
    int outputSize = 1;  // 84 * 8400
    for (int i = 0; i < outDims.nbDims; i++){
        outputSize *= outDims.d[i];
    }

    // prepare output data space on host
    outputData = new float[1 + kMaxNumOutputBbox * kNumBoxElement];
    // prepare input and output space on device
    vBufferD.resize(2, nullptr);
    CHECK(cudaMalloc(&vBufferD[0], 3 * kInputH * kInputW * sizeof(float)));
    CHECK(cudaMalloc(&vBufferD[1], outputSize * sizeof(float)));

    CHECK(cudaMalloc(&transposeDevice, outputSize * sizeof(float)));
    CHECK(cudaMalloc(&decodeDevice, (1 + kMaxNumOutputBbox * kNumBoxElement) * sizeof(float)));
}

void YoloDetector::get_engine(){
    // if (access(trtFile_.c_str(), F_OK) == 0){
    if (fs::exists(trtFile_.c_str())){
        std::ifstream engineFile(trtFile_, std::ios::binary);
        long int fsize = 0;

        engineFile.seekg(0, engineFile.end);
        fsize = engineFile.tellg();
        engineFile.seekg(0, engineFile.beg);
        std::vector<char> engineString(fsize);
        engineFile.read(engineString.data(), fsize);
        if (engineString.size() == 0) { std::cout << "Failed getting serialized engine!" << std::endl; return; }
        std::cout << "Succeeded getting serialized engine!" << std::endl;

        runtime = createInferRuntime(gLogger);
        engine = runtime->deserializeCudaEngine(engineString.data(), fsize);
        if (engine == nullptr) { std::cout << "Failed loading engine!" << std::endl; return; }
        std::cout << "Succeeded loading engine!" << std::endl;
    } else {
        IBuilder *            builder     = createInferBuilder(gLogger);
        INetworkDefinition *  network     = builder->createNetworkV2(1U << int(NetworkDefinitionCreationFlag::kEXPLICIT_BATCH));
        IOptimizationProfile* profile     = builder->createOptimizationProfile();
        IBuilderConfig *      config      = builder->createBuilderConfig();
        // config->setMaxWorkspaceSize(1 << 30);
        config->setMemoryPoolLimit(
            nvinfer1::MemoryPoolType::kWORKSPACE,
            1ULL << 30   // 1GB
            );
        IInt8Calibrator *     pCalibrator = nullptr;
        if (bFP16Mode){
            config->setFlag(BuilderFlag::kFP16);
        }
        if (bINT8Mode){
            config->setFlag(BuilderFlag::kINT8);
            int batchSize = 8;
            pCalibrator = new Int8EntropyCalibrator2(batchSize, kInputW, kInputH, calibrationDataPath.c_str(), cacheFile.c_str());
            config->setInt8Calibrator(pCalibrator);
        }

        nvonnxparser::IParser* parser = nvonnxparser::createParser(*network, gLogger);
        if (!parser->parseFromFile(onnxFile.c_str(), int(gLogger.reportableSeverity))){
            std::cout << std::string("Failed parsing .onnx file!") << std::endl;
            for (int i = 0; i < parser->getNbErrors(); ++i){
                auto *error = parser->getError(i);
                std::cout << std::to_string(int(error->code())) << std::string(":") << std::string(error->desc()) << std::endl;
            }
            return;
        }
        std::cout << std::string("Succeeded parsing .onnx file!") << std::endl;

        ITensor* inputTensor = network->getInput(0);
        profile->setDimensions(inputTensor->getName(), OptProfileSelector::kMIN, nvinfer1::Dims {4, {1, 3, kInputH, kInputW}});
        profile->setDimensions(inputTensor->getName(), OptProfileSelector::kOPT, nvinfer1::Dims {4, {1, 3, kInputH, kInputW}});
        profile->setDimensions(inputTensor->getName(), OptProfileSelector::kMAX, nvinfer1::Dims {4, {1, 3, kInputH, kInputW}});
        config->addOptimizationProfile(profile);

        IHostMemory *engineString = builder->buildSerializedNetwork(*network, *config);
        std::cout << "Succeeded building serialized engine!" << std::endl;

        runtime = createInferRuntime(gLogger);
        engine = runtime->deserializeCudaEngine(engineString->data(), engineString->size());
        if (engine == nullptr) { std::cout << "Failed building engine!" << std::endl; return; }
        std::cout << "Succeeded building engine!" << std::endl;

        if (bINT8Mode && pCalibrator != nullptr){
            delete pCalibrator;
        }

        std::ofstream engineFile(trtFile_, std::ios::binary);
        engineFile.write(static_cast<char *>(engineString->data()), engineString->size());
        std::cout << "Succeeded saving .plan file!" << std::endl;

        delete engineString;
        delete parser;
        delete config;
        delete network;
        delete builder;
    }
}

YoloDetector::~YoloDetector(){
    cudaStreamDestroy(stream);

    for (int i = 0; i < 2; ++i)
    {
        CHECK(cudaFree(vBufferD[i]));
    }

    CHECK(cudaFree(transposeDevice));
    CHECK(cudaFree(decodeDevice));

    delete [] outputData;

    delete context;
    delete engine;
    delete runtime;
}

std::vector<DetectionRect> YoloDetector::inference_rect(cv::Mat& img){
    if (img.empty()) return {};

    // put input on device, then letterbox、bgr to rgb、hwc to chw、normalize.
    preprocess(img, (float*)vBufferD[0], kInputH, kInputW, stream);

    // tensorrt inference
    // context->enqueueV2(vBufferD.data(), stream, nullptr);
    const char* inputName  = engine->getIOTensorName(0);
    const char* outputName = engine->getIOTensorName(1);

    // bind tensor address (必需!)
    context->setTensorAddress(inputName,  vBufferD[0]);
    context->setTensorAddress(outputName, vBufferD[1]);

    context->enqueueV3(stream);

    // transpose [1 84 8400] convert to [1 8400 84]
    transpose((float*)vBufferD[1], transposeDevice, OUTPUT_CANDIDATES, numClass_ + 4, stream);
    // convert [1 8400 84] to [1 7001]
    decode(transposeDevice, decodeDevice, OUTPUT_CANDIDATES, numClass_, confThresh_, kMaxNumOutputBbox, kNumBoxElement, stream);
    // cuda nms
    nms(decodeDevice, nmsThresh_, kMaxNumOutputBbox, kNumBoxElement, stream);

    CHECK(cudaMemcpyAsync(outputData, decodeDevice, (1 + kMaxNumOutputBbox * kNumBoxElement) * sizeof(float), cudaMemcpyDeviceToHost, stream));
    cudaStreamSynchronize(stream);

    std::vector<DetectionRect> vDetections;
    int count = std::min((int)outputData[0], kMaxNumOutputBbox);

    for (int i = 0; i < count; i++)
    {
        int pos = 1 + i * kNumBoxElement;
        int keepFlag = static_cast<int>(outputData[pos + 6]);

        if (keepFlag == 1)
        {
            DetectionRect det;

            // float x = outputData[pos + 0];
            // float y = outputData[pos + 1];
            // float w = outputData[pos + 2];
            // float h = outputData[pos + 3];

            // det.bbox = cv::Rect(
            //     static_cast<int>(x),
            //     static_cast<int>(y),
            //     static_cast<int>(w),
            //     static_cast<int>(h)
            //     );

            float x1 = outputData[pos + 0];
            float y1 = outputData[pos + 1];
            float x2 = outputData[pos + 2];
            float y2 = outputData[pos + 3];

            det.bbox = cv::Rect(
                static_cast<int>(x1),
                static_cast<int>(y1),
                static_cast<int>(x2 - x1),
                static_cast<int>(y2 - y1)
                );

            det.conf    = outputData[pos + 4];
            det.classId = static_cast<int>(outputData[pos + 5]);

            vDetections.push_back(det);
        }
    }
    for (size_t j = 0; j < vDetections.size(); j++){
        scale_bbox_rect(img, vDetections[j].bbox);
    }

    return vDetections;
}


void YoloDetector::draw_image_rect(
    cv::Mat& img,
    std::vector<DetectionRect>& inferResult)
{
    for (const auto& det : inferResult)
    {
        cv::Scalar bboxColor(
            255,
            255,
            0
            );


        // cv::Scalar bboxColor(
        //     get_random_int(),
        //     get_random_int(),
        //     get_random_int()
        //     );

        // 直接使用 Rect
        cv::rectangle(img, det.bbox, bboxColor, 2);

        std::string className = DET_CLASS_NAMES[det.classId];
        std::string labelStr =
            className + " " + cv::format("%.2f", det.conf);

        int baseLine = 0;
        cv::Size textSize = cv::getTextSize(
            labelStr,
            cv::FONT_HERSHEY_PLAIN,
            1.2,
            2,
            &baseLine
            );

        int x = det.bbox.x;
        int y = std::max(0, det.bbox.y - textSize.height - 4);

        // cv::rectangle(
        //     img,
        //     cv::Rect(x, y, textSize.width, textSize.height + baseLine),
        //     bboxColor,
        //     cv::FILLED
        //     );

        cv::putText(
            img,
            labelStr,
            cv::Point(x, y + textSize.height),
            cv::FONT_HERSHEY_PLAIN,
            1.2,
            cv::Scalar(255, 255, 255),
            2,
            cv::LINE_AA
            );
    }
}



std::vector<Detection> YoloDetector::inference(cv::Mat& img){
    if (img.empty()) return {};

    // put input on device, then letterbox、bgr to rgb、hwc to chw、normalize.
    preprocess(img, (float*)vBufferD[0], kInputH, kInputW, stream);

    // tensorrt inference
    // context->enqueueV2(vBufferD.data(), stream, nullptr);
    const char* inputName  = engine->getIOTensorName(0);
    const char* outputName = engine->getIOTensorName(1);

    // bind tensor address (必需!)
    context->setTensorAddress(inputName,  vBufferD[0]);
    context->setTensorAddress(outputName, vBufferD[1]);

    context->enqueueV3(stream);

    // transpose [1 84 8400] convert to [1 8400 84]
    transpose((float*)vBufferD[1], transposeDevice, OUTPUT_CANDIDATES, numClass_ + 4, stream);
    // convert [1 8400 84] to [1 7001]
    decode(transposeDevice, decodeDevice, OUTPUT_CANDIDATES, numClass_, confThresh_, kMaxNumOutputBbox, kNumBoxElement, stream);
    // cuda nms
    nms(decodeDevice, nmsThresh_, kMaxNumOutputBbox, kNumBoxElement, stream);

    CHECK(cudaMemcpyAsync(outputData, decodeDevice, (1 + kMaxNumOutputBbox * kNumBoxElement) * sizeof(float), cudaMemcpyDeviceToHost, stream));
    cudaStreamSynchronize(stream);

    std::vector<Detection> vDetections;
    int count = std::min((int)outputData[0], kMaxNumOutputBbox);
    for (int i = 0; i < count; i++){
        int pos = 1 + i * kNumBoxElement;
        int keepFlag = (int)outputData[pos + 6];
        if (keepFlag == 1){
            Detection det;
            memcpy(det.bbox, &outputData[pos], 4 * sizeof(float));
            det.conf = outputData[pos + 4];
            det.classId = (int)outputData[pos + 5];
            vDetections.push_back(det);
        }
    }

    for (size_t j = 0; j < vDetections.size(); j++){
        scale_bbox(img, vDetections[j].bbox);
    }

    return vDetections;
}

void YoloDetector::draw_image(cv::Mat& img, std::vector<Detection>& inferResult){
    // draw inference result on image
    for (size_t i = 0; i < inferResult.size(); i++){
        cv::Scalar bboxColor(get_random_int(), get_random_int(), get_random_int());
        cv::Rect r(
            round(inferResult[i].bbox[0]),
            round(inferResult[i].bbox[1]),
            round(inferResult[i].bbox[2] - inferResult[i].bbox[0]),
            round(inferResult[i].bbox[3] - inferResult[i].bbox[1])
            );
        cv::rectangle(img, r, bboxColor, 2);

        std::string className = DET_CLASS_NAMES[(int)inferResult[i].classId];
        std::string labelStr = className + " " + std::to_string(inferResult[i].conf).substr(0, 4);

        cv::Size textSize = cv::getTextSize(labelStr, cv::FONT_HERSHEY_PLAIN, 1.2, 2, NULL);
        cv::Point topLeft(r.x, r.y - textSize.height - 3);
        cv::Point bottomRight(r.x + textSize.width, r.y);
        cv::rectangle(img, topLeft, bottomRight, bboxColor, -1);
        cv::putText(img, labelStr, cv::Point(r.x, r.y - 2), cv::FONT_HERSHEY_PLAIN, 1.2, cv::Scalar(255, 255, 255), 2, cv::LINE_AA);
    }
}


std::vector<DetectionRect> YoloDetector::inference_with_sahi(cv::Mat& img){
    SAHI sahi(640, 640, 0.3, 0.3);
    std::vector<DetectionRect> all_res;
    std::vector<cv::Rect> all_regions;
    if (img.cols > 639 && img.rows> 639)
    {
        // 小图切割
        all_regions = sahi.sliceImage(img);
        // 小图检测 + 位置还原
        for (auto& region : all_regions) {
            cv::Mat img_slice = img(region).clone();

            std::vector<DetectionRect> res = inference_rect(img_slice);

            // std::vector<DL_RESULT> res;
            // p->RunSession(img_slice, res);
            sahi.mapToOriginalTRT(res, region);
            all_res.insert(all_res.end(), res.begin(), res.end());
        }
        all_res = sahi.NMSResultsTRT(all_res);
        return all_res;
    }
    all_res = inference_rect(img);
    return all_res;
}
