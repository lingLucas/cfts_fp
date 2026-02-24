#include "yoloclassify.h"
#include "public.h"

YoloClassify::YoloClassify(const std::string engine_file_path, int gpuId)
{
    gLogger = Logger(ILogger::Severity::kERROR);
    cudaSetDevice(gpuId);
    std::ifstream file(engine_file_path, std::ios::binary);
    assert(file.good());
    file.seekg(0, std::ios::end);
    auto size = file.tellg();
    file.seekg(0, std::ios::beg);
    char* trtModelStream = new char[size];
    assert(trtModelStream);
    file.read(trtModelStream, size);
    file.close();
    initLibNvInferPlugins(&this->gLogger, "");
    this->runtime = nvinfer1::createInferRuntime(this->gLogger);
    assert(this->runtime != nullptr);

    this->engine = this->runtime->deserializeCudaEngine(trtModelStream, size);
    assert(this->engine != nullptr);
    delete[] trtModelStream;
    this->context = this->engine->createExecutionContext();

    assert(this->context != nullptr);
    cudaStreamCreate(&this->stream);

    this->num_inputs  = 0;
    this->num_outputs = 0;

    int nbIOTensors = this->engine->getNbIOTensors();
    for (int i = 0; i < nbIOTensors; ++i) {
        Binding binding;

        const char* tensorName = this->engine->getIOTensorName(i);
        binding.name = tensorName;

        nvinfer1::TensorIOMode ioMode =
            this->engine->getTensorIOMode(tensorName);

        nvinfer1::DataType dtype =
            this->engine->getTensorDataType(tensorName);

        binding.dsize = dataTypeToSize(dtype);

        nvinfer1::Dims dims =
            this->engine->getTensorShape(tensorName);

        binding.size = get_size_by_dims(dims);
        binding.dims = dims;

        if (ioMode == nvinfer1::TensorIOMode::kINPUT) {
            this->num_inputs++;
            this->input_bindings.push_back(binding);

            // ⚠️ 动态 shape 时需要 set
            this->context->setInputShape(tensorName, dims);
        }
        else {
            this->num_outputs++;
            this->output_bindings.push_back(binding);
        }
    }
}

YoloClassify::~YoloClassify()
{
    // this->context->destroy();
    // this->engine->destroy();
    // this->runtime->destroy();

    delete this->context;
    delete this->engine;
    delete this->runtime;
    cudaStreamDestroy(this->stream);
    for (auto& ptr : this->device_ptrs) {
        cudaFree(ptr);
    }

    for (auto& ptr : this->host_ptrs) {
        cudaFreeHost(ptr);
    }
}

void YoloClassify::make_pipe(bool warmup)
{

    for (auto& bindings : this->input_bindings) {
        void* d_ptr;
        CHECK(cudaMallocAsync(&d_ptr, bindings.size * bindings.dsize, this->stream));
        this->device_ptrs.push_back(d_ptr);
    }

    for (auto& bindings : this->output_bindings) {
        void * d_ptr, *h_ptr;
        size_t size = bindings.size * bindings.dsize;
        cudaMallocAsync(&d_ptr, size, this->stream);
        cudaHostAlloc(&h_ptr, size, 0);
        this->device_ptrs.push_back(d_ptr);
        this->host_ptrs.push_back(h_ptr);
    }

    if (warmup) {
        for (int i = 0; i < 10; i++) {
            for (auto& bindings : this->input_bindings) {
                size_t size  = bindings.size * bindings.dsize;
                void*  h_ptr = malloc(size);
                memset(h_ptr, 0, size);
                cudaMemcpyAsync(this->device_ptrs[0], h_ptr, size, cudaMemcpyHostToDevice, this->stream);
                free(h_ptr);
            }
            this->infer();
        }
        printf("model warmup 10 times\n");
    }
}

void YoloClassify::copy_from_Mat(const cv::Mat& image)
{
    cv::Mat nchw;
    auto&   in_binding = this->input_bindings[0];
    auto    width      = in_binding.dims.d[3];
    auto    height     = in_binding.dims.d[2];

    cv::dnn::blobFromImage(image, nchw, 1 / 255.f, cv::Size(width, height), cv::Scalar(0, 0, 0), true, false, CV_32F);

    // this->context->setBindingDimensions(0, nvinfer1::Dims{4, {1, 3, height, width}});
    this->context->setInputShape("images", nvinfer1::Dims{4, {1, 3, height, width}});
    cudaMemcpyAsync(
        this->device_ptrs[0], nchw.ptr<float>(), nchw.total() * nchw.elemSize(), cudaMemcpyHostToDevice, this->stream);
}

void YoloClassify::copy_from_Mat(const cv::Mat& image, const cv::Size& size)
{
    cv::Mat nchw;
    cv::dnn::blobFromImage(image, nchw, 1 / 255.f, size, cv::Scalar(0, 0, 0), true, false, CV_32F);
    // this->context->setBindingDimensions(0, nvinfer1::Dims{4, {1, 3, size.height, size.width}});
    this->context->setInputShape("images", nvinfer1::Dims{4, {1, 3, size.height, size.width}});
    cudaMemcpyAsync(
        this->device_ptrs[0], nchw.ptr<float>(), nchw.total() * nchw.elemSize(), cudaMemcpyHostToDevice, this->stream);
}

void YoloClassify::infer()
{
    const char* inputName  = this->engine->getIOTensorName(0);
    const char* outputName = this->engine->getIOTensorName(1);

    // bind tensor address (必需!)
    this->context->setTensorAddress(inputName,  this->device_ptrs[0]);
    this->context->setTensorAddress(outputName, this->device_ptrs[1]);

    this->context->enqueueV3(this->stream);

    // this->context->enqueueV2(this->device_ptrs.data(), this->stream, nullptr);
    for (int i = 0; i < this->num_outputs; i++) {
        size_t osize = this->output_bindings[i].size * this->output_bindings[i].dsize;
        cudaMemcpyAsync(
            this->host_ptrs[i], this->device_ptrs[i + this->num_inputs], osize, cudaMemcpyDeviceToHost, this->stream);
    }
    cudaStreamSynchronize(this->stream);
}

void YoloClassify::postprocess(std::vector<ClassifyObject>& objs)
{
    objs.clear();
    auto num_cls = this->output_bindings[0].dims.d[1];

    float* max_ptr =
        std::max_element(static_cast<float*>(this->host_ptrs[0]), static_cast<float*>(this->host_ptrs[0]) + num_cls);
    ClassifyObject obj;
    obj.label = std::distance(static_cast<float*>(this->host_ptrs[0]), max_ptr);
    obj.prob  = *max_ptr;
    objs.push_back(obj);
}

void YoloClassify::draw_objects(const cv::Mat&                  image,
                              cv::Mat&                        res,
                              const std::vector<ClassifyObject>&      objs,
                              const std::vector<std::string>& CLASS_NAMES)
{
    res = image.clone();
    char   text[256];
    ClassifyObject obj = objs[0];
    sprintf(text, "%s %.1f%%", CLASS_NAMES[obj.label].c_str(), obj.prob * 100);

    int      baseLine   = 0;
    cv::Size label_size = cv::getTextSize(text, cv::FONT_HERSHEY_SIMPLEX, 0.4, 1, &baseLine);
    int      x          = 10;
    int      y          = 10;

    if (y > res.rows)
        y = res.rows;

    cv::rectangle(res, cv::Rect(x, y, label_size.width, label_size.height + baseLine), {0, 0, 255}, -1);
    cv::putText(res, text, cv::Point(x, y + label_size.height), cv::FONT_HERSHEY_SIMPLEX, 0.4, {255, 255, 255}, 1);
}
