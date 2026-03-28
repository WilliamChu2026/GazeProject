#pragma once

#include "ie_wrapper.hpp"

#include <librealsense2/rs.hpp>
#include <librealsense2/rsutil.h>

#include <vector>
#include <memory>
#include <string>

namespace gaze_estimation
{
class ObjectInferenceResults;

class ObjectDetector
{
public:
    ObjectDetector(ov::Core& core,
        const std::string& modelPath,
        const std::string& deviceName);
    ~ObjectDetector();

    const std::string modelType = "Object Detection";

    ObjectInferenceResults detect(const cv::Mat& image, const rs2::video_frame& video_frame);
private:
    void loadModelMetadata(const std::string& path);
private:
    IEWrapper ieWrapper;
    std::string inputTensorName;
    std::string outputTensorName;

    std::vector<std::string> labelMap;
};
}
