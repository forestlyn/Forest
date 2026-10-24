#include "OpenGLTexture.h"
#include <glad/glad.h>
#include "stb_image.h"
#include "Engine/Profile/Instrumentor.h"
namespace Platform::OpenGL
{
    OpenGLTexture2D::OpenGLTexture2D(uint32_t width, uint32_t height, bool glyphPage)
        : m_Width(width), m_Height(height), m_GlyphPage(glyphPage)
    {
        ENGINE_PROFILING_FUNC();
        internalFormat = GL_RGBA8;
    }

    OpenGLTexture2D::OpenGLTexture2D(uint32_t width, uint32_t height, int channels, void *data, const std::string &path)
        : m_Path(path), m_Width(width), m_Height(height), m_Data(data)
    {
        if (channels == 4)
        {
            internalFormat = GL_RGBA8;
            dataFormat = GL_RGBA;
        }
        else if (channels == 3)
        {
            internalFormat = GL_RGB8;
            dataFormat = GL_RGB;
        }
        else
        {
            ENGINE_ERROR("Unsupported texture channel count: {0} in texture: {1}", channels, path);
            ENGINE_ASSERT(false, "Unsupported texture channel count!");
        }
    }

    void OpenGLTexture2D::Init()
    {
        glCreateTextures(GL_TEXTURE_2D, 1, &m_RendererID);
        glTextureStorage2D(m_RendererID, 1, internalFormat, m_Width, m_Height);

        glTextureParameteri(m_RendererID, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTextureParameteri(m_RendererID, GL_TEXTURE_MAG_FILTER, m_GlyphPage ? GL_LINEAR : GL_NEAREST);
        glTextureParameteri(m_RendererID, GL_TEXTURE_WRAP_S, m_GlyphPage ? GL_CLAMP_TO_EDGE : GL_REPEAT);
        glTextureParameteri(m_RendererID, GL_TEXTURE_WRAP_T, m_GlyphPage ? GL_CLAMP_TO_EDGE : GL_REPEAT);

        if (m_Data)
            glTextureSubImage2D(m_RendererID, 0, 0, 0, m_Width, m_Height, dataFormat, GL_UNSIGNED_BYTE, m_Data);
        else
        {
            ENGINE_INFO("m_Data is null");
        }
    }

    OpenGLTexture2D::~OpenGLTexture2D()
    {
        ENGINE_PROFILING_FUNC();

        glDeleteTextures(1, &m_RendererID);
    }

    void OpenGLTexture2D::Bind(uint32_t slot) const
    {
        ENGINE_PROFILING_FUNC();

        glBindTextureUnit(slot, m_RendererID);
    }

    void OpenGLTexture2D::SetData(void *data, uint32_t size)
    {
        ENGINE_PROFILING_FUNC();

        uint32_t bpp = (m_Width * m_Height * 4); // Assuming 4 bytes per pixel (RGBA)
        ENGINE_ASSERT(size == bpp, "Data must be entire texture!");
        glTextureSubImage2D(m_RendererID, 0, 0, 0, m_Width, m_Height, GL_RGBA, GL_UNSIGNED_BYTE, data);
    }
} // namespace Platform::OpenGL
