#include "texture.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>


void texture::upload(const rs2::video_frame& frame)
{
    if (!frame) return;

    if (!_gl_handle)
        glGenTextures(1, &_gl_handle);
    GLenum err = glGetError();

    auto format = frame.get_profile().format();
    auto width = frame.get_width();
    auto height = frame.get_height();
    _stream_type = frame.get_profile().stream_type();
    _stream_index = frame.get_profile().stream_index();

    glBindTexture(GL_TEXTURE_2D, _gl_handle);

    switch (format)
    {
    case RS2_FORMAT_RGB8:
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, frame.get_data());
        break;
    case RS2_FORMAT_RGBA8:
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, frame.get_data());
        break;
    case RS2_FORMAT_Y8:
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, frame.get_data());
        break;
    case RS2_FORMAT_Y10BPACK:
        glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE, width, height, 0, GL_LUMINANCE, GL_UNSIGNED_SHORT, frame.get_data());
        break;
    default:
        throw std::runtime_error("The requested format is not supported by this demo!");
    }

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture2D::SetData(void* data, uint32_t size)
{
    glTextureSubImage2D(ID, 0, 0, 0, width, height, format, GL_UNSIGNED_BYTE, data);
}

std::shared_ptr<Texture2D> Texture2D::Create(int width, int height)
{
    std::shared_ptr<Texture2D> tex = std::make_shared<Texture2D>();
    tex->width = width;
    tex->height = height;
    tex->format = GL_RGBA;
    tex->nrChannels = 4; // RGBA

    glGenTextures(1, &tex->ID);
    glBindTexture(GL_TEXTURE_2D, tex->ID);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, tex->format, GL_UNSIGNED_BYTE, nullptr);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    return tex;
}


std::shared_ptr<Texture2D> Texture2D::LoadTextureFromFile(const char* path)
{
    std::shared_ptr<Texture2D> texture = std::make_shared<Texture2D>();
    texture->path = path;

    // 1. 生成纹理 ID
    glGenTextures(1, &texture->ID);

    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &texture->width, &texture->height, &texture->nrChannels, 0);

    if (data)
    {
        if (texture->nrChannels == 1)      texture->format = GL_RED;
        else if (texture->nrChannels == 3) texture->format = GL_RGB;
        else if (texture->nrChannels == 4) texture->format = GL_RGBA;

        // 3. 绑定并配置纹理
        glBindTexture(GL_TEXTURE_2D, texture->ID);

        // 将内存数据上传到 GPU (VRAM)
        glTexImage2D(GL_TEXTURE_2D, 0, texture->format, texture->width, texture->height, 0, texture->format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        // 4. 设置环绕和过滤方式（防止图片缩放时模糊或出现黑边）
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        // 5. 释放 CPU 端的图片内存
        stbi_image_free(data);
    }
    else
    {
        stbi_image_free(data);
    }
    return texture;
}
