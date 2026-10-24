#include "Texture.h"
#include "Engine/Core/RuntimePaths.h"
#include "Engine/pcheader.h"
#include "../Renderer.h"
#include "Platform/OpenGL/OpenGLTexture.h"
#include "../Utils.h"
#include "Engine/Core/Application.h"
namespace Engine::Renderer
{
    Ref<Texture2D> Texture2D::CreateGlyphPage(uint32_t width, uint32_t height)
    {
        auto *page = new Platform::OpenGL::OpenGLTexture2D(width, height, true);
        Ref<Texture2D> texture(page, [](Texture2D *object)
        {
            // SubmitRendererCommand executes inline when already on the render thread.
            // UI shutdown and Renderer2D slot cleanup release all pages before context teardown.
            ENQUEUE_RENDER_COMMAND(object)
            delete object;
            ENQUEUE_RENDER_COMMAND_END()
        });
        ENQUEUE_RENDER_COMMAND(texture)
        texture->Init();
        ENQUEUE_RENDER_COMMAND_END()
        return texture;
    }

    Ref<Texture2D> Texture2D::Create(uint32_t width, uint32_t height)
    {
        switch (Renderer::Renderer::GetAPI())
        {
        case RendererAPI::API::None:
            ENGINE_ASSERT(false, "RendererAPI::None is currently not supported!");
            return nullptr;
        case RendererAPI::API::OpenGL:
        {
            Ref<Platform::OpenGL::OpenGLTexture2D> textureRef = Ref<Platform::OpenGL::OpenGLTexture2D>(new Platform::OpenGL::OpenGLTexture2D(width, height));
            ENQUEUE_RENDER_COMMAND(textureRef)
            textureRef->Init();
            ENQUEUE_RENDER_COMMAND_END()
            return textureRef;
        }

        default:
            break;
        }
        ENGINE_ASSERT(false, "Unknown RendererAPI!");
        return nullptr;
    }

    Ref<Texture2D> Texture2D::Create(const std::string &requestedPath)
    {
        const auto path = Core::RuntimePaths::ResolveAsset(requestedPath).string();
        switch (Renderer::Renderer::GetAPI())
        {
        case RendererAPI::API::None:
            ENGINE_ASSERT(false, "RendererAPI::None is currently not supported!");
            return nullptr;
        case RendererAPI::API::OpenGL:
        {
            ENGINE_INFO("Load Texture:{0}", path);
            int width, height, channels;
            void *textureData = LoadImg(path, width, height, channels);
            if (!textureData)
            {
                ENGINE_ERROR("Failed to load texture: {0}", path);
                return nullptr;
            }
            Ref<Platform::OpenGL::OpenGLTexture2D> textureRef = Ref<Platform::OpenGL::OpenGLTexture2D>(new Platform::OpenGL::OpenGLTexture2D(width, height, channels, textureData, path));
            ENQUEUE_RENDER_COMMAND(textureRef)
            textureRef->Init();
            ENQUEUE_RENDER_COMMAND_END()

#ifndef ENGINE_ENABLE_RENDERTHREAD
            // 单线程模式下，直接在外部释放
            delete[] (unsigned char *)textureData; // 请确保这里跟 LoadImg 分配内存的方式匹配
#endif
            return textureRef;
        }
        default:
            break;
        }
        ENGINE_ASSERT(false, "Unknown RendererAPI!");
        return nullptr;
    }
} // namespace Engine::Renderer
