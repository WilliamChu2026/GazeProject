#pragma once

#include "shader.hpp"
#include "texture.hpp"
#include "face_inference_results.hpp"
#include "object_inference_results.hpp"
#include "rack.hpp"
#include "Statistics.hpp"

#include <librealsense2/rs.hpp>
#include <librealsense2/rsutil.h>

#include <glm/glm.hpp>
#include <glad/gl.h>


// Struct for managing rotation of pointcloud view
struct glfw_state {
    glfw_state(float yaw = 15.0, float pitch = 15.0) : yaw(yaw), pitch(pitch), last_x(0.0), last_y(0.0),
        ml(false), offset_x(2.f), offset_y(2.f), tex() {}
    double yaw;
    double pitch;
    double last_x;
    double last_y;
    bool ml;
    float offset_x;
    float offset_y;
    texture tex;
};

struct Vertex {
    float x, y, z;    // 3D 座標
    float u, v;       // 貼圖座標
};

struct ColorVertex {
    glm::vec3 pos;    
    glm::vec3 color;  
};

class PointCloudRenderer
{
public:
    PointCloudRenderer(float w, float h) : 
        vbo(0), vao(0),
        gaze_vbo(0), gaze_vao(0),
        mesh_vbo(0), mesh_ebo(0), mesh_vao(0),
        width(w), height(h), rack(), stats((uint32_t)rack.rows, (uint32_t)rack.cols) { }
    ~PointCloudRenderer();

    void init();
    void set_intrinsics(const rs2_intrinsics& intrinsics) { this->intrinsics = intrinsics; }
    void update_rack();
    
    void draw_point_cloud(glfw_state& app_state, rs2::points& points);
    void draw_gaze(glfw_state& app_state, const std::vector<gaze_estimation::FaceInferenceResults>& faceInferenceResults, const rs2::depth_frame& depth_frame);
    void draw_rack(glfw_state& app_state, const rs2::video_frame& video_frame, gaze_estimation::ObjectInferenceResults& objectInferenceResults);

    Statistics& get_stats() { return stats; }
private:
    glm::mat4 GetProjection(glfw_state& app_state); 
    glm::mat4 GetView(glfw_state& app_state); 
private:
    GLuint vbo, vao;
    GLuint gaze_vbo, gaze_vao;
    GLuint mesh_vbo, mesh_ebo, mesh_vao;

    float width, height;

    Rack rack;
    Statistics stats;
    float virtualTotalWidth;
    float virtualTotalHeight;

    rs2_intrinsics intrinsics{};

    struct Gaze
    {
        glm::vec3 start;
        glm::vec3 dir;
    };

    std::vector<Gaze> peopleGazes;
};
