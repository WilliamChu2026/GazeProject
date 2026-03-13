// Copyright (C) 2018-2024 Intel Corporation
// SPDX-License-Identifier: Apache-2.0
//

/**
* \brief The entry point for the gaze_estimation_demo application
* \file gaze_estimation_demo/main.cpp
* \example gaze_estimation_demo/main.cpp
*/
#include <functional>
#include <iostream>
#include <fstream>
#include <random>
#include <memory>
#include <vector>
#include <string>
#include <utility>
#include <algorithm>
#include <iterator>
#include <map>
#include <sstream>

#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/core.hpp>

#include "openvino/openvino.hpp"

#include <gflags/gflags.h>
#include <monitors/presenter.h>
#include <utils/args_helper.hpp>
#include <utils/images_capture.h>
#include <utils/ocv_common.hpp>
#include <utils/performance_metrics.hpp>
#include <utils/slog.hpp>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glad/gl.h>

#include <librealsense2/rs.hpp>

#include "face_inference_results.hpp"
#include "face_detector.hpp"
#include "base_estimator.hpp"
#include "head_pose_estimator.hpp"
#include "landmarks_estimator.hpp"
#include "eye_state_estimator.hpp"
#include "gaze_estimator.hpp"
#include "results_marker.hpp"
#include "utils.hpp"

#include "gaze_estimation_demo.hpp"
#include "PointCloudRenderer.hpp"

using namespace gaze_estimation;

bool ParseAndCheckCommandLine(int argc, char* argv[]) {
    // Parsing and validating input arguments
    gflags::ParseCommandLineNonHelpFlags(&argc, &argv, true);
    if (FLAGS_h) {
        showUsage();
        showAvailableDevices();
        return false;
    }

    if (FLAGS_i.empty())
        throw std::logic_error("Parameter -i is not set");
    if (FLAGS_m.empty())
        throw std::logic_error("Parameter -m is not set");
    if (FLAGS_m_fd.empty())
        throw std::logic_error("Parameter -m_fd is not set");
    if (FLAGS_m_hp.empty())
        throw std::logic_error("Parameter -m_hp is not set");
    if (FLAGS_m_lm.empty())
        throw std::logic_error("Parameter -m_lm is not set");
    if (FLAGS_m_es.empty())
        throw std::logic_error("Parameter -m_es is not set");
    if (FLAGS_m_od.empty())
        throw std::logic_error("Parameter -m_od is not set");

    return true;
}

// This example assumes camera with depth and color
// streams, and direction lets you define the target stream
enum class Direction
{
    to_depth,
    to_color
};

struct MouseData {
    rs2::depth_frame depth_f;
    int x, y;
    MouseData() : depth_f(rs2::frame(nullptr)), x(0), y(0) {}
};

void onMouse(int event, int x, int y, int flags, void* userdata)
{
    if (event == cv::EVENT_LBUTTONDOWN)
    {
        MouseData* data = reinterpret_cast<MouseData*>(userdata);
        if (data->depth_f)
        {

            float distance = data->depth_f.get_distance(x, y);
            slog::info << "Click ( " << x << " , " << y << " ) : " << distance << " meters" << slog::endl;
        }
    }
}

// Helper functions
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) 
{
    // Retrieve the pointer we stored in main()
    glfw_state* pState = static_cast<glfw_state*>(glfwGetWindowUserPointer(window));
    if (!pState) return;
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        pState->ml = (action == GLFW_PRESS);
    }
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) 
{
    glfw_state* pState = static_cast<glfw_state*>(glfwGetWindowUserPointer(window));
    if (!pState) return;

    pState->offset_x -= static_cast<float>(xoffset);
    pState->offset_y -= static_cast<float>(yoffset);
}

void cursor_position_callback(GLFWwindow* window, double x, double y) {
    glfw_state* pState = static_cast<glfw_state*>(glfwGetWindowUserPointer(window));
    if (!pState) return;

    if (pState->ml) {
        pState->yaw -= (x - pState->last_x);
        pState->yaw = std::max(pState->yaw, -175.0);
        pState->yaw = std::min(pState->yaw, +175.0);

        pState->pitch += (y - pState->last_y);
        pState->pitch = std::max(pState->pitch, -80.0);
        pState->pitch = std::min(pState->pitch, +80.0);
    }
    pState->last_x = x;
    pState->last_y = y;
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    glfw_state* pState = static_cast<glfw_state*>(glfwGetWindowUserPointer(window));
    if (!pState) return;

    if (key == GLFW_KEY_SPACE && action == GLFW_RELEASE) { // 原本範例的 32 是 Space
        pState->yaw = pState->pitch = 0;
        pState->offset_x = pState->offset_y = 0.0;
    }
}

int main(int argc, char* argv[]) {
    try {
        GLFWwindow* window;
        const int w = 1280;
        const int h = 720;

        /* Initialize the library */
        if (!glfwInit())
            return -1;

        /* Create a windowed mode window and its OpenGL context */
        window = glfwCreateWindow(w, h, "Hello World", NULL, NULL);
        if (!window)
        {
            glfwTerminate();
            return -1;
        }

        /* Make the window's context current */
        glfwMakeContextCurrent(window);

        int version = gladLoadGL(glfwGetProcAddress);

        // Successfully loaded OpenGL
        printf("Loaded OpenGL %d.%d\n", GLAD_VERSION_MAJOR(version), GLAD_VERSION_MINOR(version));

        // Construct an object to manage view state
        glfw_state app_state;

        // Store the ADDRESS of your local variable in the window's "pocket"
        glfwSetWindowUserPointer(window, &app_state);

        glfwSetCursorPosCallback(window, cursor_position_callback);
        glfwSetMouseButtonCallback(window, mouse_button_callback);
        glfwSetScrollCallback(window, scroll_callback);

        PointCloudRenderer pc_renderer((float)w, (float)h);
        pc_renderer.init();


        ///////////////////////////////////////////////////////////////////////////////


        PerformanceMetrics metrics;

        // Parsing and validating of input arguments
        if (!ParseAndCheckCommandLine(argc, argv)) {
            return 0;
        }

        // Load OpenVINO runtime
        slog::info << ov::get_openvino_version() << slog::endl;
        ov::Core core;

        // Set up face detector and estimators
        FaceDetector faceDetector(core, FLAGS_m_fd, FLAGS_d_fd, FLAGS_t, FLAGS_fd_reshape);
        HeadPoseEstimator headPoseEstimator(core, FLAGS_m_hp, FLAGS_d_hp);
        LandmarksEstimator landmarksEstimator(core, FLAGS_m_lm, FLAGS_d_lm);
        EyeStateEstimator eyeStateEstimator(core, FLAGS_m_es, FLAGS_d_es);
        GazeEstimator gazeEstimator(core, FLAGS_m, FLAGS_d);



        auto model = core.read_model(FLAGS_m_od);

        ov::CompiledModel compiled_model = core.compile_model(model, "AUTO");
        ov::InferRequest infer_request = compiled_model.create_infer_request();
        ///////////////////////////////////////////
        // 取得輸入節點資訊
        //ov::Output<const ov::Node> input = compiled_model.input();
        //
        //// 1. 取得維度 (Shape)
        //ov::Shape shape = input.get_shape();
        //// 對於 YOLO 可能是 {1, 3, 640, 640}
        //
        //// 2. 取得資料型別 (Element Type)
        //ov::element::Type type = input.get_element_type();
        //// 會回傳 f32, f16 或 u8
        //
        //// 3. 取得名稱 (Name)
        //std::string name = input.get_any_name();
        //
        //std::cout << "Model Input Name: " << name << std::endl;
        //std::cout << "Model Input Shape: " << shape.to_string() << std::endl;
        //std::cout << "Model Input Type: " << type.get_type_name() << std::endl;
        ///////////////////////////////////////////

        cv::Mat frame = cv::imread("images/SquareGoods.png");
        if (frame.empty()) {
            std::cerr << "Could not open shelf.png" << std::endl;
            return -1;
        }

        // 記住原始比例，稍後要把座標畫回去
        float scale_x = (float)frame.cols / 640.0f;
        float scale_y = (float)frame.rows / 640.0f;

        // YOLO 需要 640x640, BGR 轉 RGB
        cv::Mat input_img;
        cv::resize(frame, input_img, cv::Size(640, 640));
        cv::cvtColor(input_img, input_img, cv::COLOR_BGR2RGB);

        // 正規化並轉為 Float32 (因為你的 API Input 是 f32)
        input_img.convertTo(input_img, CV_32F, 1.0 / 255.0);

        // ---- 3. 設定輸入 Tensor ----
        // Shape: [1, 640, 640, 3] -> 由於是 NHWC 還是 NCHW 取決於模型轉換設定
        // 通常 Ultralytics 轉換出來的 OpenVINO 模型期望是 [1, 3, 640, 640]
        // 這裡我們手動調整記憶體排布為 NCHW
        float* input_data = (float*)input_img.data;
        //ov::Tensor input_tensor(ov::element::f32, { 1, 3, 640, 640 });
        ov::Tensor input_tensor = infer_request.get_input_tensor();

        float* tensor_data = input_tensor.data<float>();

        // 簡單的 HWC 轉 CHW 邏輯
        for (int c = 0; c < 3; ++c) {
            for (int h = 0; h < 640; ++h) {
                for (int w = 0; w < 640; ++w) {
                    tensor_data[c * 640 * 640 + h * 640 + w] = input_data[h * 640 * 3 + w * 3 + c];
                }
            }
        }
        infer_request.set_input_tensor(input_tensor);

        // ---- 4. 執行推論 ----
        infer_request.infer();

        // ---- 5. 解析輸出 (Shape: 1, 300, 6) ----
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

            // 只顯示信心值高於 0.5 的物體
            if (score > 0.2f) {
                // 將 640x640 的座標還原回原始圖片尺寸
                int left = (int)(x_min * scale_x);
                int top = (int)(y_min * scale_y);
                int right = (int)(x_max * scale_x);
                int bottom = (int)(y_max * scale_y);

                // 畫框與標籤
                cv::rectangle(frame, cv::Point(left, top), cv::Point(right, bottom), cv::Scalar(0, 255, 0), 2);
                std::string label = "ID " + std::to_string(class_id) + ": " + std::to_string(score).substr(0, 4);
                cv::putText(frame, label, cv::Point(left, top - 10), cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 255, 0), 2);

                std::cout << "Detected Class " << class_id << " at [" << left << ", " << top << "] Score: " << score << std::endl;
            }
        }

        // ---- 6. 顯示結果 ----
        cv::imshow("YOLO26n OpenVINO Detection", frame);
        cv::waitKey(0);




        // Put pointers to all estimators in an array so that they could be processed uniformly in a loop
        BaseEstimator* estimators[] = {&headPoseEstimator, &landmarksEstimator, &eyeStateEstimator, &gazeEstimator};
        // Each element of the vector contains inference results on one face
        std::vector<FaceInferenceResults> inferenceResults;
        bool flipImage = false;
        ResultsMarker resultsMarker(false, false, false, true, true);
        int delay = 1;
        std::string windowName = "Gaze estimation demo";
        std::string depthWindowName = "Detph colorized";

        cv::namedWindow(windowName, cv::WINDOW_AUTOSIZE);
        cv::namedWindow(depthWindowName, cv::WINDOW_AUTOSIZE);

        auto startTime = std::chrono::steady_clock::now();
        // Declare depth colorizer for pretty visualization of depth data
        rs2::colorizer color_map;

        // Create a pipeline to easily configure and start the camera
        rs2::pipeline pipe;
        rs2::config cfg;
        // Declare pointcloud object, for calculating pointclouds and texture mappings
        rs2::pointcloud pc;
        // We want the points object to be persistent so we can display the last cloud when a frame drops
        rs2::points points;

        cfg.enable_stream(RS2_STREAM_COLOR, w, h, RS2_FORMAT_RGB8, 30); // BGR888格式彩色影像 30fps
        cfg.enable_stream(RS2_STREAM_DEPTH, w, h, RS2_FORMAT_Z16, 30); // 16 bit格式灰階深度影像 30fps
        //cfg.enable_stream(RS2_STREAM_INFRARED, 1, w, h, RS2_FORMAT_Y8, 30); // 8 bit格式左紅外線影像 30fps
        //cfg.enable_stream(RS2_STREAM_INFRARED, 2, w, h, RS2_FORMAT_Y8, 30); // 8 bit格式右紅外線影像
        // Start streaming with default recommended configuration
        pipe.start(cfg);

        // Define two align objects. One will be used to align
        // to depth viewport and the other to color.
        // Creating align object is an expensive operation
        // that should not be performed in the main loop
        rs2::align align_to_depth(RS2_STREAM_DEPTH);
        rs2::align align_to_color(RS2_STREAM_COLOR);

        //cv::Mat frame = cap->read();
        // Obtain the first frame to initialize related objects.
        rs2::frameset frameset = pipe.wait_for_frames();
        cv::Mat first_frame(cv::Size(w, h), CV_8UC3, (void*)frameset.get_color_frame().get_data(), cv::Mat::AUTO_STEP);

        LazyVideoWriter videoWriter{FLAGS_o, 30.0, FLAGS_limit};
        cv::Size graphSize{first_frame.cols / 4, 60};
        Presenter presenter(FLAGS_u, first_frame.rows - graphSize.height - 10, graphSize);

        MouseData mouseData;
        Direction dir = Direction::to_color; 

        cv::setMouseCallback(depthWindowName, onMouse, &mouseData);


        while (true && !glfwWindowShouldClose(window)) {
            // Using the align object, we block the application until a frameset is available
            frameset = pipe.wait_for_frames(); 
            
            /* Render here */
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            if (dir == Direction::to_depth)
            {
                // Align all frames to depth viewport
                frameset = align_to_depth.process(frameset);
            }
            else
            {
                // Align all frames to color viewport
                frameset = align_to_color.process(frameset);
            }

            // With the aligned frameset we proceed as usual
            auto depth = frameset.get_depth_frame();
            auto colorized_depth = color_map.colorize(depth);

            auto color = frameset.get_color_frame();

            /////////////////////////////////////////////////////////////////////////////
            // Tell pointcloud object to map to this color frame
            pc.map_to(color);

            // Generate the pointcloud and texture mappings
            points = pc.calculate(depth);

            // Upload the color frame to OpenGL
            app_state.tex.upload(color);
            /////////////////////////////////////////////////////////////////////////////

            // Create OpenCV matrix of size (w,h) from the colorized depth data
            cv::Mat color_image(cv::Size(w, h), CV_8UC3, (void*)color.get_data(), cv::Mat::AUTO_STEP); // RGB8
            cv::cvtColor(color_image, color_image, cv::COLOR_RGB2BGR);

            cv::Mat depth_image(cv::Size(w, h), CV_8UC3, (void*)colorized_depth.get_data(), cv::Mat::AUTO_STEP);

            mouseData.depth_f = depth;

            cv::imshow(depthWindowName, depth_image);

            if (flipImage) {
                cv::flip(color_image, color_image, 1);
                cv::flip(depth_image, depth_image, 1);
            }

            // Infer results
            auto inferenceResults = faceDetector.detect(color_image);
            for (auto& inferenceResult : inferenceResults) {
                for (auto estimator : estimators) {
                    estimator->estimate(color_image, inferenceResult);
                }
            }

            // Display the results
            for (auto const& inferenceResult : inferenceResults) {
                resultsMarker.mark(color_image, inferenceResult);
            }

            presenter.drawGraphs(color_image);
            metrics.update(startTime, color_image, { 10, 22 }, cv::FONT_HERSHEY_COMPLEX, 0.65);

            /////////////////////////////////////////////////////////////////////////////
            // Draw the pointcloud
            pc_renderer.draw_point_cloud(app_state, points);
            pc_renderer.draw_gaze(app_state, inferenceResults, depth);
            pc_renderer.draw_rack(app_state);

            pc_renderer.get_stats().showHeatMap("Gaze Heatmap Statistics");

            /* Swap front and back buffers */
            glfwSwapBuffers(window);

            /* Poll for and process events */
            glfwPollEvents();
            /////////////////////////////////////////////////////////////////////////////


            if (FLAGS_r) {
                for (auto& inferenceResult : inferenceResults) {
                    slog::debug << inferenceResult << slog::endl;
                }
            }

            videoWriter.write(color_image);
            if (!FLAGS_no_show) {
                cv::imshow(windowName, color_image);

                // Controls the information being displayed while demo runs
                int key = cv::waitKey(delay);
                resultsMarker.toggle(key);

                // Press 'Esc' to quit, 'f' to flip the video horizontally
                if (key == 27)
                    break;
                if (key == 'f')
                    flipImage = !flipImage;
                else
                    presenter.handleKey(key);
            }
            startTime = std::chrono::steady_clock::now();
        } 

        glfwTerminate();

        slog::info << "Metrics report:" << slog::endl;
        metrics.logTotal();
        slog::info << presenter.reportMeans() << slog::endl;
    }
    catch (const std::exception& error) {
        slog::err << error.what() << slog::endl;
        return 1;
    }
    catch (...) {
        slog::err << "Unknown/internal exception happened." << slog::endl;
        return 1;
    }
    return 0;
}
