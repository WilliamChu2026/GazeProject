#pragma once

#include <librealsense2/rs.hpp>

#include <glad/gl.h>

#include <memory>

////////////////////////
// Image display code //
////////////////////////
/// \brief The texture class
class texture
{
public:
    void upload(const rs2::video_frame& frame);
    GLuint get_gl_handle() { return _gl_handle; }
private:
    GLuint          _gl_handle = 0;
    rs2_stream      _stream_type = RS2_STREAM_ANY;
    int             _stream_index{};
};

class Texture2D
{
public:
    unsigned int ID;         
    int width, height;       
    int nrChannels;          
    std::string path;
    GLenum format;
public:
    void SetData(void* data, uint32_t size);
    static std::shared_ptr<Texture2D> Create(int width, int height);
    static std::shared_ptr<Texture2D> LoadTextureFromFile(const char* path);
};
