#include "object_detector.hpp"

#include "resource_manager.hpp"
#include "object_inference_results.hpp"

#include <yaml-cpp/yaml.h>

#include <filesystem>
#include <iostream>


namespace gaze_estimation
{
    ObjectDetector::ObjectDetector(ov::Core& core, const std::string& modelPath, const std::string& deviceName)
        : ieWrapper(core, modelPath, modelType, deviceName)
    {
        std::filesystem::path p(modelPath);
        std::filesystem::path yaml = p.parent_path() / "metadata.yaml";
        loadModelMetadata(yaml.string());

        inputTensorName = ieWrapper.expectSingleInput();
        ieWrapper.expectImageInput(inputTensorName);

        const auto& outputInfo = ieWrapper.getOutputTensorDimsInfo();

        outputTensorName = ieWrapper.expectSingleOutput();
        const auto& outputTensorDims = outputInfo.at(outputTensorName);
    }

    ObjectInferenceResults ObjectDetector::detect(const cv::Mat& image, const rs2::video_frame& video_frame)
    {
        ObjectInferenceResults inferResults;
        inferResults.setLabelMap(&labelMap);
        inferResults.objects.reserve(300);

        ResourceManager& rm = ResourceManager::GetInstance();
        std::shared_ptr<Texture2D> goodsTexture = rm.LoadTexture2D("SquareGoods");


        cv::Mat input_img;
        cv::resize(image, input_img, cv::Size(640, 640));
        cv::cvtColor(input_img, input_img, cv::COLOR_BGR2RGB);
        
        ////////////////////////////////////////////////
        input_img.convertTo(input_img, CV_32F, 1.0 / 255.0);

        ieWrapper.setInputTensor(inputTensorName, input_img);
        ieWrapper.infer();
        
        std::vector<float> rawResults;
        ieWrapper.getOutputTensor(outputTensorName, rawResults);

        float scale_x = (float)image.cols / 640.f;
        float scale_y = (float)image.rows / 640.f;


        for (int i = 0; i < 300; ++i)
        {
            const float* row = rawResults.data() + (i * 6);
            float x_min = row[0];
            float y_min = row[1];
            float x_max = row[2];
            float y_max = row[3];
            float score = row[4];
            int class_id = (int)row[5];

            if (score > 0.5f)
            {
                int left = (int)(x_min * scale_x);
                int top = (int)(y_min * scale_y);
                int right = (int)(x_max * scale_x);
                int bottom = (int)(y_max * scale_y);

                cv::rectangle(image, cv::Point(left, top), cv::Point(right, bottom), cv::Scalar(0, 255, 0), 2);
                std::string label = labelMap[class_id] + ": " + std::to_string(score).substr(0, 4);
                cv::putText(image, label, cv::Point(left, top - 10), cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 255, 0), 2);

                //std::cout << "Detected Class " << class_id << " at [" << left << ", " << top << "] Score: " << score << std::endl;
                // Save objects into inferResults
                inferResults.objects.push_back(
                    { class_id, score, { left, top }, { right, bottom } });
            }
        }

        // After pushing all the objects 
        // First get the intrinsics of the camera
        auto intrin = video_frame.get_profile().as<rs2::video_stream_profile>().get_intrinsics();

        glm::vec2 camera_offset = glm::vec2(intrin.ppx, intrin.ppy) - glm::vec2((float)goodsTexture->width / 2.f, (float)goodsTexture->height / 2.f);

        for (auto& object : inferResults.objects)
        {
            // Transform into camera-space
            {
                glm::vec2 point_prime = object.top_left + camera_offset;
                float pixel[2] = { point_prime.x, point_prime.y };
                float dist = 1.0f;
                float point[3];
                rs2_deproject_pixel_to_point(point, &intrin, pixel, dist);
                // the x_coordinate is flipped
                object.sc_top_left = glm::vec2(-point[0], point[1]);
            }
            {
                glm::vec2 point_prime = object.bot_right + camera_offset;
                float pixel[2] = { point_prime.x, point_prime.y };
                float dist = 1.0f;
                float point[3];
                rs2_deproject_pixel_to_point(point, &intrin, pixel, dist);
                // the x_coordinate is flipped
                object.sc_bot_right = glm::vec2(-point[0], point[1]);
            }
            // Swap the x_coordinate of object.cs_top_left and object.cs_bot_right
            std::swap(object.sc_top_left.x, object.sc_bot_right.x);
        }
        // After obtain the screen space coordinate of every objects, we can build BVH
        inferResults.buildBVH();

        //inferResults.buildBVH();
        cv::imshow("YOLO26n OpenVINO Detection", image);
        cv::waitKey(0);

        return inferResults;
    }

    void ObjectDetector::loadModelMetadata(const std::string& path)
    {
        try {
            YAML::Node config = YAML::LoadFile(path);

            // Accessing nested nodes
            if (config["names"]) {
                // Clear existing labels to prevent duplicates if re-loading
                labelMap.clear();
                const auto& namesNode = config["names"];

                if (namesNode.IsSequence())
                {
                    labelMap.reserve(namesNode.size());
                    for (const auto& node : namesNode) {
                        labelMap.push_back(node.as<std::string>());
                    }
                }
                else if (namesNode.IsMap())
                {
                    // Maps in yaml-cpp don't have a guaranteed order, 
                    // so we ensure they land in the right vector index.
                    labelMap.resize(namesNode.size());
                    for (YAML::const_iterator it = namesNode.begin(); it != namesNode.end(); ++it) {
                        int index = it->first.as<int>();
                        std::string name = it->second.as<std::string>();

                        // Safety check for vector bounds
                        if (index >= labelMap.size()) labelMap.resize(index + 1);
                        labelMap[index] = name;
                    }
                }
            }

            std::cout << "Successfully loaded metadata from: " << path << std::endl;

        }
        catch (const YAML::Exception& e) {
            std::cerr << "Error parsing YAML metadata: " << e.what() << std::endl;
        }
        catch (const std::exception& e) {
            std::cerr << "General error loading metadata: " << e.what() << std::endl;
        }
    }


    ObjectDetector::~ObjectDetector()
    {
    }
}

/*
auto model = core.read_model(FLAGS_m_od);

ov::CompiledModel compiled_model = core.compile_model(model, "AUTO");
ov::InferRequest infer_request = compiled_model.create_infer_request();
//���o��J�`�I��T
ov::Output<const ov::Node> input = compiled_model.input();

// 1. ���o���� (Shape)
ov::Shape shape = input.get_shape();
// ��� YOLO �i��O {1, 3, 640, 640}

// 2. ���o��ƫ��O (Element Type)
ov::element::Type type = input.get_element_type();
// �|�^�� f32, f16 �� u8

// 3. ���o�W�� (Name)
std::string name = input.get_any_name();

std::cout << "Model Input Name: " << name << std::endl;
std::cout << "Model Input Shape: " << shape.to_string() << std::endl;
std::cout << "Model Input Type: " << type.get_type_name() << std::endl;



// �O���l��ҡA�y��n��y�еe�^�h
float scale_x = (float)frame.cols / 640.0f;
float scale_y = (float)frame.rows / 640.0f;

// YOLO �ݭn 640x640, BGR �� RGB
cv::Mat input_img;
cv::resize(frame, input_img, cv::Size(640, 640));
cv::cvtColor(input_img, input_img, cv::COLOR_BGR2RGB);

// ���W�ƨ��ର Float32 (�]���A�� API Input �O f32)
input_img.convertTo(input_img, CV_32F, 1.0 / 255.0);

// ---- 3. �]�w��J Tensor ----
// Shape: [1, 640, 640, 3] -> �ѩ�O NHWC �٬O NCHW ���M��ҫ��ഫ�]�w
// �q�` Ultralytics �ഫ�X�Ӫ� OpenVINO �ҫ�����O [1, 3, 640, 640]
// �o�̧ڭ̤�ʽվ�O����ƥ��� NCHW
float* input_data = (float*)input_img.data;
//ov::Tensor input_tensor(ov::element::f32, { 1, 3, 640, 640 });
ov::Tensor input_tensor = infer_request.get_input_tensor();

float* tensor_data = input_tensor.data<float>();

// ²�檺 HWC �� CHW �޿�
for (int c = 0; c < 3; ++c) {
    for (int h = 0; h < 640; ++h) {
        for (int w = 0; w < 640; ++w) {
            tensor_data[c * 640 * 640 + h * 640 + w] = input_data[h * 640 * 3 + w * 3 + c];
        }
    }
}
infer_request.set_input_tensor(input_tensor);

// ---- 4. ������� ----
infer_request.infer();

// ---- 5. �ѪR��X (Shape: 1, 300, 6) ----
auto output = infer_request.get_output_tensor();
const float* detections = output.data<const float>();

for (int i = 0; i < 300; ++i) {
    const float* row = detections + (i * 6);
    float x_min = row[0];
    float y_min = row[1];
    float x_max = row[2];
    float y_max = row[3];
    float score = row[4];
    int class_id = (int)row[5];

    // �u��ܫH�߭Ȱ��� 0.5 ������
    if (score > 0.2f) {
        // �N 640x640 ���y���٭�^��l�Ϥ��ؤo
        int left = (int)(x_min * scale_x);
        int top = (int)(y_min * scale_y);
        int right = (int)(x_max * scale_x);
        int bottom = (int)(y_max * scale_y);

        // �e�ػP����
        cv::rectangle(frame, cv::Point(left, top), cv::Point(right, bottom), cv::Scalar(0, 255, 0), 2);
        std::string label = objectDict.at(class_id) + ": " + std::to_string(score).substr(0, 4);
        cv::putText(frame, label, cv::Point(left, top - 10), cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 255, 0), 2);

        std::cout << "Detected Class " << class_id << " at [" << left << ", " << top << "] Score: " << score << std::endl;
    }
}

// ---- 6. ��ܵ��G ----
cv::imshow("YOLO26n OpenVINO Detection", frame);
cv::waitKey(0);

///////////////////////////////////////////
*/