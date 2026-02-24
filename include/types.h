#ifndef TYPES_H
#define TYPES_H

#include <string>
#include <opencv2/opencv.hpp>
#include "NvInfer.h"

namespace detect {
    struct Detection
    {
        // x1, y1, x2, y2
        float bbox[4];
        float conf;
        int classId;
    };


    struct DetectionRect
    {
        cv::Rect bbox;   // x, y, width, height
        float conf;
        int classId;
    };
}


namespace cls {
    struct Binding {
        size_t         size  = 1;
        size_t         dsize = 1;
        nvinfer1::Dims dims;
        std::string    name;
    };


    struct ClassifyObject {
        int   label = 0;
        float prob  = 0.0;
    };
}

#endif  // TYPES_H
