#pragma once

#include <librealsense2/rs.hpp>

#include <glad/gl.h>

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