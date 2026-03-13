#include "PointCloudRenderer.hpp"

#include <librealsense2/rsutil.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <vector>

PointCloudRenderer::~PointCloudRenderer()
{
    if (vbo) glDeleteBuffers(1, &vbo);
    if (vao) glDeleteVertexArrays(1, &vao);
    if (gaze_vbo) glDeleteBuffers(1, &gaze_vbo);
    if (gaze_vao) glDeleteVertexArrays(1, &gaze_vao);
}

void PointCloudRenderer::init()
{
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    // 設定頂點屬性指針 (Position: 3 floats)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);

    // 設定貼圖屬性指針 (UV: 2 floats)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(3 * sizeof(float)));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    ////////////////////////////////////////////////////////
    glGenVertexArrays(1, &gaze_vao);
    glGenBuffers(1, &gaze_vbo);

    glBindVertexArray(gaze_vao);
    glBindBuffer(GL_ARRAY_BUFFER, gaze_vbo);

    // 設定頂點屬性指針 (Position: 3 floats)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(ColorVertex), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(ColorVertex), (void*)(3 * sizeof(float)));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    ///////////////////////////////////////////////////////////
    float vertices[] = {
        0.5f,  0.5f, 0.0f, 0.0, 0.0,
        0.5f, -0.5f, 0.0f, 0.0, 1.0,
       -0.5f, -0.5f, 0.0f, 1.0, 1.0,   
       -0.5f,  0.5f, 0.0f, 1.0, 0.0   
    };

    unsigned int indices[] = {
        0, 1, 3,   
        1, 2, 3    
    };

    glGenVertexArrays(1, &mesh_vao);
    glGenBuffers(1, &mesh_vbo);
    glGenBuffers(1, &mesh_ebo); 

    glBindVertexArray(mesh_vao);

    // 1. 綁定並填充 VBO (頂點座標)
    glBindBuffer(GL_ARRAY_BUFFER, mesh_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // 2. 綁定並填充 EBO (索引)
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    // 3. 設定頂點屬性指標
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));

    glBindVertexArray(0);

    // Load the image
    goodsTexture = ImageTexture::LoadTextureFromFile("images/Goods.png");
    whiteTexture = ImageTexture::Create(1, 1);
    uint32_t whiteTextureData = 0xffffffff;
    whiteTexture.SetData(&whiteTextureData, sizeof(uint32_t));
}

void PointCloudRenderer::draw_point_cloud(glfw_state& app_state, rs2::points& points)
{
    if (!points) return;

    // 1. 準備數據 (將 RS2 格式轉為連續記憶體)
    auto vertices_rs = points.get_vertices();
    auto tex_coords_rs = points.get_texture_coordinates();
    std::vector<Vertex> buffer_data;
    buffer_data.reserve(points.size());

    for (size_t i = 0; i < points.size(); i++) {
        if (vertices_rs[i].z > 0) { // 過濾無效深度
            buffer_data.push_back({ 
                vertices_rs[i].x, vertices_rs[i].y, vertices_rs[i].z, 
                tex_coords_rs[i].u, tex_coords_rs[i].v 
            });
        }
    }

    // 2. 更新 GPU 緩衝區 (使用 GL_DYNAMIC_DRAW 因為點雲每幀都在變)
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, buffer_data.size() * sizeof(Vertex), buffer_data.data(), GL_DYNAMIC_DRAW);

    glm::mat4 proj = GetProjection(app_state);

    glm::mat4 view = GetView(app_state);

    myShader.use();
    myShader.setMat4("projection", proj);
    myShader.setMat4("view", view);

    myShader.setFloat("pointSize", width / 640.0f);
    glEnable(GL_PROGRAM_POINT_SIZE);

    glEnable(GL_DEPTH_TEST);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, app_state.tex.get_gl_handle());
    myShader.setInt("textureSampler", 0);
    
    glBindVertexArray(vao);
    glDrawArrays(GL_POINTS, 0, (GLsizei)buffer_data.size());
    glBindVertexArray(0);

    glUseProgram(0);
}

void PointCloudRenderer::draw_gaze(glfw_state& app_state, const std::vector<gaze_estimation::FaceInferenceResults>& faceInferenceResults, const rs2::depth_frame& depth_frame)
{
    // Clear peopleGazes
    peopleGazes.clear();

    // Draw gaze
    auto intrin = depth_frame.get_profile().as<rs2::video_stream_profile>().get_intrinsics();

    std::vector<ColorVertex> gazePoints;
    gazePoints.reserve(10 * 2);

    for (auto& inferenceResult : faceInferenceResults)
    {
        auto gazeVector = inferenceResult.gazeVector;
        glm::vec3 gVec = glm::normalize(glm::vec3(gazeVector.x, -gazeVector.y, gazeVector.z));
        
        
        // B. 將左眼從像素轉為 3D 點
        float l_pixel[2] = { inferenceResult.leftEyeMidpoint.x, inferenceResult.leftEyeMidpoint.y };
        float l_point[3];
        float l_dist = depth_frame.get_distance(static_cast<int>(l_pixel[0]), static_cast<int>(l_pixel[1]));
        rs2_deproject_pixel_to_point(l_point, &intrin, l_pixel, l_dist);

        // C. 將右眼從像素轉為 3D 點
        float r_pixel[2] = { inferenceResult.rightEyeMidpoint.x, inferenceResult.rightEyeMidpoint.y };
        float r_point[3];
        float r_dist = depth_frame.get_distance(static_cast<int>(r_pixel[0]), static_cast<int>(r_pixel[1]));
        rs2_deproject_pixel_to_point(r_point, &intrin, r_pixel, r_dist);

        // D. 計算雙眼中心點 (這是視線的起點)
        glm::vec3 midPos((l_point[0] + r_point[0]) * 0.5f, 
                        (l_point[1] + r_point[1]) * 0.5f, 
                        (l_point[2] + r_point[2]) * 0.5f);
        float t = 0.0f;
        if (abs(gVec.z) >= 0.000001)
        {
            t = (rack.zoffset - midPos.z) / gVec.z;
        }
        glm::vec3 target = midPos + t * gVec;
        
        gazePoints.push_back({ midPos, glm::vec3(0.0f, 1.0f, 0.0f) }); // Green
        gazePoints.push_back({ target, glm::vec3(1.0f, 1.0f, 0.0f) }); // Yellow

        peopleGazes.push_back({midPos, gVec});
    }

    if (!gazePoints.empty()) {
        glm::mat4 proj = GetProjection(app_state);
        glm::mat4 view = GetView(app_state);

        gazeShader.use();
        gazeShader.setMat4("projection", proj);
        gazeShader.setMat4("view", view);

        glBindBuffer(GL_ARRAY_BUFFER, gaze_vbo);
        glBufferData(GL_ARRAY_BUFFER, gazePoints.size() * sizeof(ColorVertex), gazePoints.data(), GL_DYNAMIC_DRAW);
        
        glBindVertexArray(gaze_vao);
        glLineWidth(4.0f);
        glDrawArrays(GL_LINES, 0, (GLsizei)gazePoints.size());
    }
}

void PointCloudRenderer::draw_rack(glfw_state& app_state)
{
    const float halfW = rack.GetTotalWidth() * 0.5f;
    const float halfH = rack.GetTotalHeight() * 0.5f;

    glBindVertexArray(mesh_vao);

    meshShader.use();    
    glm::mat4 proj = GetProjection(app_state);
    glm::mat4 view = GetView(app_state);
    glm::mat4 viewProj = proj * view; 

    glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(rack.zoffset));
    model = glm::scale(model, glm::vec3(rack.GetTotalWidth(), rack.GetTotalHeight(), 1.0f));
    //glm::vec3 color = glm::vec3(0.6f, 0.8f, 1.f);

    meshShader.use();
    meshShader.setMat4("viewProjection", viewProj);
    meshShader.setMat4("model", model);
    meshShader.setVec4("uColor", glm::vec4(1.0));

    // Binding the goodsTexture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, goodsTexture.ID);
    glUniform1i(glGetUniformLocation(meshShader.ID, "uTexture"), 0);

    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);


    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (const Gaze& gaze : peopleGazes)
    {
        float t = (rack.zoffset - gaze.start.z) / gaze.dir.z;
        float xhit = gaze.start.x + t * gaze.dir.x;
        float yhit = gaze.start.y + t * gaze.dir.y;
        if (-halfW <= xhit && xhit <= halfW && -halfH <= yhit && yhit <= halfH)
        {
            int col = static_cast<int>((xhit + halfW) / rack.slotWidth);
            int row = static_cast<int>((yhit + halfH) / rack.slotHeight);
            glm::vec2 quadCenter = glm::vec2(
                -halfW + (col + 0.5f) * rack.slotWidth,
                -halfH + (row + 0.5f) * rack.slotHeight
            );
            // Flip the column in order to align the gaze direction
            col = col >= rack.cols ? rack.cols - 1 : rack.cols - col - 1; 
            if (row >= rack.rows) row = rack.rows - 1;

            stats.increment(row, col);

            model = glm::translate(glm::mat4(1.0f), glm::vec3(quadCenter, rack.zoffset + 0.0001));
            model = glm::scale(model, glm::vec3(rack.slotWidth, rack.slotHeight, 1.0f));
            meshShader.setMat4("model", model);
            meshShader.setVec4("uColor", glm::vec4(1.0f, 0.f, 0.f, 0.5f));

            glBindTexture(GL_TEXTURE_2D, whiteTexture.ID);
            glUniform1i(glGetUniformLocation(meshShader.ID, "uTexture"), 0);

            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        }
    }

    glBindVertexArray(0);
    //////////////////////////
    glBindVertexArray(gaze_vao);

    std::vector<ColorVertex> linePoints;
    linePoints.reserve((rack.rows + rack.cols + 2) * 2);

    const glm::vec3 blue(0.0f, 0.0f, 1.0f);

    // Horizontal lines
    for (int r = 0; r <= rack.rows; r++)
    {
        float y = -halfH + r * rack.slotHeight;
        linePoints.push_back({ glm::vec3(-halfW, y, 0), blue }); 
        linePoints.push_back({ glm::vec3( halfW, y, 0), blue }); 
    }

    // Vertical lines
    for (int c = 0; c <= rack.cols; c++)
    {
        float x = -halfW + c * rack.slotWidth;
        linePoints.push_back({ glm::vec3(x, -halfH, 0), blue }); // Blue
        linePoints.push_back({ glm::vec3(x,  halfH, 0), blue }); // Blue
    }

    gazeShader.use();
    gazeShader.setMat4("projection", proj);
    gazeShader.setMat4("view", view);

    glBindBuffer(GL_ARRAY_BUFFER, gaze_vbo);
    glBufferData(GL_ARRAY_BUFFER, linePoints.size() * sizeof(ColorVertex), linePoints.data(), GL_DYNAMIC_DRAW);
        
    glLineWidth(4.0f);
    glDrawArrays(GL_LINES, 0, (GLsizei)linePoints.size());
    glBindVertexArray(0);
}

glm::mat4 PointCloudRenderer::GetProjection(glfw_state& app_state)
{
    glm::mat4 proj = glm::perspective(glm::radians(60.0f), width / height, 0.01f, 10.0f);

    return proj;
} 

glm::mat4 PointCloudRenderer::GetView(glfw_state& app_state)
{
    glm::mat4 view = glm::lookAt(
        glm::vec3(0.0f, 0.0f, 0.0f),  // Camera is at the origin
        glm::vec3(0.0f, 0.0f, 1.0f),  // look at +z
        glm::vec3(0.0f, -1.0f, 0.0f)  // Y is positive in the down direction
    );

    view = glm::translate(view, glm::vec3(0.0f, 0.0f, 0.5f + app_state.offset_y * 0.05f));
    view = glm::rotate(view, (float)glm::radians(app_state.pitch), glm::vec3(1.0f, 0.0f, 0.0f));
    view = glm::rotate(view, (float)glm::radians(app_state.yaw), glm::vec3(0.0f, 1.0f, 0.0f));
    view = glm::translate(view, glm::vec3(0.0f, 0.0f, -0.5f));

    return view;
}