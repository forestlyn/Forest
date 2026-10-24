#include "Renderer2D.h"
#include <glm/gtc/matrix_transform.hpp>
#include "RenderCommand.h"
#include "Engine/Profile/Instrumentor.h"
#include "Engine/Resource/ResourceManager.h"

namespace Engine::Renderer
{
    Renderer2D::Scene2DData Renderer2D::m_SceneData = Renderer2D::Scene2DData();
    Renderer2D::Statistics Renderer2D::m_Stats;

    const glm::vec4 Renderer2D::QuadVertexPositions[4] =
        {
            {-0.5f, -0.5f, 0.0f, 1.0f},
            {0.5f, -0.5f, 0.0f, 1.0f},
            {0.5f, 0.5f, 0.0f, 1.0f},
            {-0.5f, 0.5f, 0.0f, 1.0f}};
    const glm::vec2 Renderer2D::QuadTexCoords[4] = {
        {0.0f, 0.0f},
        {1.0f, 0.0f},
        {1.0f, 1.0f},
        {0.0f, 1.0f}};

    void Renderer2D::Init()
    {
        ENGINE_PROFILING_FUNC();

        // ==========================================
        // 1. 逻辑线程 (CPU 端)：分配内存池和固定内存
        // ==========================================
#ifdef ENGINE_ENABLE_RENDERTHREAD
        ENGINE_WARN("ENGINE_ENABLE_RENDERTHREAD");
        m_SceneData.QuadVertexBufferBase = (QuadVertex *)Allocate(sizeof(QuadVertex) * m_SceneData.MaxVertices);
        m_SceneData.CircleVertexBufferBase = (CircleVertex *)Allocate(sizeof(CircleVertex) * m_SceneData.MaxVertices);
        m_SceneData.LineVertexBufferBase = (LineVertex *)Allocate(sizeof(LineVertex) * m_SceneData.MaxVertices);
#else
        m_SceneData.QuadVertexBufferBase = new QuadVertex[m_SceneData.MaxVertices];
        m_SceneData.CircleVertexBufferBase = new CircleVertex[m_SceneData.MaxVertices];
        m_SceneData.LineVertexBufferBase = new LineVertex[m_SceneData.MaxVertices];
#endif

        ENGINE_ASSERT(m_SceneData.QuadVertexBufferBase);
        ENGINE_ASSERT(m_SceneData.CircleVertexBufferBase);
        ENGINE_ASSERT(m_SceneData.LineVertexBufferBase);

        // 重置操作指针
        m_SceneData.QuadVertexBufferPtr = m_SceneData.QuadVertexBufferBase;
        m_SceneData.CircleVertexBufferPtr = m_SceneData.CircleVertexBufferBase;
        m_SceneData.LineVertexBufferPtr = m_SceneData.LineVertexBufferBase;

        // 预先在主线程计算好索引数据 (纯数学计算，无 GPU 调用)
        uint32_t *quadIndices = new uint32_t[m_SceneData.MaxIndices];
        uint32_t offset = 0;
        for (size_t i = 0; i < m_SceneData.MaxIndices; i += 6)
        {
            quadIndices[i + 0] = offset + 0;
            quadIndices[i + 1] = offset + 1;
            quadIndices[i + 2] = offset + 2;
            quadIndices[i + 3] = offset + 2;
            quadIndices[i + 4] = offset + 3;
            quadIndices[i + 5] = offset + 0;
            offset += 4;
        }

        uint32_t *circleIndices = new uint32_t[m_SceneData.MaxIndices];
        offset = 0;
        for (size_t i = 0; i < m_SceneData.MaxIndices; i += 6)
        {
            // 圆形索引和四边形逻辑相同
            circleIndices[i + 0] = offset + 0;
            circleIndices[i + 1] = offset + 1;
            circleIndices[i + 2] = offset + 2;
            circleIndices[i + 3] = offset + 2;
            circleIndices[i + 4] = offset + 3;
            circleIndices[i + 5] = offset + 0;
            offset += 4;
        }

        // ==========================================
        // 2. 提交到渲染线程 (GPU 端)：创建资源
        // 捕获刚刚生成的数组指针，用完后在渲染线程里 delete
        // ==========================================
#ifdef ENGINE_ENABLE_RENDERTHREAD
        ENQUEUE_RENDER_COMMAND(quadIndices, circleIndices)
        // ------------- Shaders -------------
        m_SceneData.QuadTextureShader = Shader::Create("resources/assets/shaders/Renderer2D_QuadShader.glsl");
        m_SceneData.CircleShader = Shader::Create("resources/assets/shaders/Renderer2D_CircleShader.glsl");
        m_SceneData.LineShader = Shader::Create("resources/assets/shaders/Renderer2D_LineShader.glsl");

        // ------------- Quad 初始化 -------------
        m_SceneData.QuadVertexArray = VertexArray::Create();
        m_SceneData.QuadVertexBuffer = VertexBuffer::Create(sizeof(QuadVertex) * m_SceneData.MaxVertices);
        m_SceneData.QuadVertexBuffer->SetLayout({{ShaderDataType::Float3, "a_Position"},
                                                 {ShaderDataType::Float4, "a_Color"},
                                                 {ShaderDataType::Float2, "a_TexCoord"},
                                                 {ShaderDataType::Float, "a_TexIndex"},
                                                 {ShaderDataType::Float, "a_TilingFactor"},
                                                 {ShaderDataType::Int, "a_EntityID"}});
        m_SceneData.QuadVertexArray->AddVertexBuffer(m_SceneData.QuadVertexBuffer);

        // 创建 GPU 索引缓冲区
        Ref<IndexBuffer> quadIB = IndexBuffer::Create(quadIndices, m_SceneData.MaxIndices);
        m_SceneData.QuadVertexArray->SetIndexBuffer(quadIB);
        delete[] quadIndices; // 取消分配 CPU 端临时内存 (必须在 Render 线程用完后释放)

        // 创建默认白色贴图
        auto WhiteTexture = ResourceManager::Get()->GetOrLoad<Engine::Renderer::Texture2D>("resources/assets/textures/DefaultTexture.png");
        m_SceneData.TextureSlots[0] = WhiteTexture;

        int32_t textureSlots[m_SceneData.MaxTextureSlots];
        for (int32_t i = 0; i < m_SceneData.MaxTextureSlots; i++)
            textureSlots[i] = i;

        m_SceneData.QuadTextureShader->Bind();
        m_SceneData.QuadTextureShader->SetIntArray("u_Textures", textureSlots, m_SceneData.MaxTextureSlots);

        // ------------- Circle 初始化 -------------
        m_SceneData.CircleVertexArray = VertexArray::Create();
        m_SceneData.CircleVertexBuffer = VertexBuffer::Create(sizeof(CircleVertex) * m_SceneData.MaxVertices);
        m_SceneData.CircleVertexBuffer->SetLayout({{ShaderDataType::Float3, "a_WorldPosition"},
                                                   {ShaderDataType::Float2, "a_LocalPosition"},
                                                   {ShaderDataType::Float4, "a_Color"},
                                                   {ShaderDataType::Float, "a_Thickness"},
                                                   {ShaderDataType::Float, "a_Fade"},
                                                   {ShaderDataType::Int, "a_EntityID"}});
        m_SceneData.CircleVertexArray->AddVertexBuffer(m_SceneData.CircleVertexBuffer);

        Ref<IndexBuffer> circleIB = IndexBuffer::Create(circleIndices, m_SceneData.MaxIndices);
        m_SceneData.CircleVertexArray->SetIndexBuffer(circleIB);
        delete[] circleIndices; // 取消分配

        // ------------- Line 初始化 -------------
        m_SceneData.LineVertexArray = VertexArray::Create();
        m_SceneData.LineVertexBuffer = VertexBuffer::Create(sizeof(LineVertex) * m_SceneData.MaxVertices);
        m_SceneData.LineVertexBuffer->SetLayout({{ShaderDataType::Float3, "a_Position"},
                                                 {ShaderDataType::Float4, "a_Color"},
                                                 {ShaderDataType::Int, "a_EntityID"}});
        m_SceneData.LineVertexArray->AddVertexBuffer(m_SceneData.LineVertexBuffer);

        RenderCommand::SetLineWidth(m_SceneData.LineWidth);

        // ------------- Camera -------------
        m_SceneData.CameraUniformBuffer = UniformBuffer::Create(sizeof(CameraData), 0);
        ENQUEUE_RENDER_COMMAND_END()
#else
        {
            // ------------- Shaders -------------
            m_SceneData.QuadTextureShader = Shader::Create("resources/assets/shaders/Renderer2D_QuadShader.glsl");
            m_SceneData.CircleShader = Shader::Create("resources/assets/shaders/Renderer2D_CircleShader.glsl");
            m_SceneData.LineShader = Shader::Create("resources/assets/shaders/Renderer2D_LineShader.glsl");

            // ------------- Quad 初始化 -------------
            m_SceneData.QuadVertexArray = VertexArray::Create();
            m_SceneData.QuadVertexBuffer = VertexBuffer::Create(sizeof(QuadVertex) * m_SceneData.MaxVertices);
            m_SceneData.QuadVertexBuffer->SetLayout({{ShaderDataType::Float3, "a_Position"},
                                                     {ShaderDataType::Float4, "a_Color"},
                                                     {ShaderDataType::Float2, "a_TexCoord"},
                                                     {ShaderDataType::Float, "a_TexIndex"},
                                                     {ShaderDataType::Float, "a_TilingFactor"},
                                                     {ShaderDataType::Int, "a_EntityID"}});
            m_SceneData.QuadVertexArray->AddVertexBuffer(m_SceneData.QuadVertexBuffer);

            // 创建 GPU 索引缓冲区
            Ref<IndexBuffer> quadIB = IndexBuffer::Create(quadIndices, m_SceneData.MaxIndices);
            m_SceneData.QuadVertexArray->SetIndexBuffer(quadIB);
            delete[] quadIndices; // 取消分配 CPU 端临时内存 (必须在 Render 线程用完后释放)

            // 创建默认白色贴图
            auto WhiteTexture = Texture2D::Create(1, 1);
            uint32_t whitePixel = 0xffffffff;
            WhiteTexture->SetData(&whitePixel, sizeof(uint32_t));
            m_SceneData.TextureSlots[0] = WhiteTexture;

            int32_t textureSlots[m_SceneData.MaxTextureSlots];
            for (int32_t i = 0; i < m_SceneData.MaxTextureSlots; i++)
                textureSlots[i] = i;

            m_SceneData.QuadTextureShader->Bind();
            m_SceneData.QuadTextureShader->SetIntArray("u_Textures", textureSlots, m_SceneData.MaxTextureSlots);

            // ------------- Circle 初始化 -------------
            m_SceneData.CircleVertexArray = VertexArray::Create();
            m_SceneData.CircleVertexBuffer = VertexBuffer::Create(sizeof(CircleVertex) * m_SceneData.MaxVertices);
            m_SceneData.CircleVertexBuffer->SetLayout({{ShaderDataType::Float3, "a_WorldPosition"},
                                                       {ShaderDataType::Float2, "a_LocalPosition"},
                                                       {ShaderDataType::Float4, "a_Color"},
                                                       {ShaderDataType::Float, "a_Thickness"},
                                                       {ShaderDataType::Float, "a_Fade"},
                                                       {ShaderDataType::Int, "a_EntityID"}});
            m_SceneData.CircleVertexArray->AddVertexBuffer(m_SceneData.CircleVertexBuffer);

            Ref<IndexBuffer> circleIB = IndexBuffer::Create(circleIndices, m_SceneData.MaxIndices);
            m_SceneData.CircleVertexArray->SetIndexBuffer(circleIB);
            delete[] circleIndices; // 取消分配

            // ------------- Line 初始化 -------------
            m_SceneData.LineVertexArray = VertexArray::Create();
            m_SceneData.LineVertexBuffer = VertexBuffer::Create(sizeof(LineVertex) * m_SceneData.MaxVertices);
            m_SceneData.LineVertexBuffer->SetLayout({{ShaderDataType::Float3, "a_Position"},
                                                     {ShaderDataType::Float4, "a_Color"},
                                                     {ShaderDataType::Int, "a_EntityID"}});
            m_SceneData.LineVertexArray->AddVertexBuffer(m_SceneData.LineVertexBuffer);

            RenderCommand::SetLineWidth(m_SceneData.LineWidth);

            // ------------- Camera -------------
            m_SceneData.CameraUniformBuffer = UniformBuffer::Create(sizeof(CameraData), 0);
        }
#endif
    }

    void Renderer2D::Shutdown()
    {
        ENGINE_PROFILING_FUNC();
        // Cached UI pages must not survive until static destruction after the GL context.
        auto textures = std::move(m_SceneData.TextureSlots);
        m_SceneData.TextureSlots = {};
        ENQUEUE_RENDER_COMMAND(textures)
        // The command's owned references are released on the render thread.
        ENQUEUE_RENDER_COMMAND_END()
    }

    void Renderer2D::BeginScene(glm::mat4 viewProjectionMatrix)
    {
        ENGINE_PROFILING_FUNC();

        m_SceneData.CameraBuffer.ViewProjection = viewProjectionMatrix;

        CameraData cameraData = m_SceneData.CameraBuffer;
#ifdef ENGINE_ENABLE_RENDERTHREAD
        ENQUEUE_RENDER_COMMAND(cameraData)
        m_SceneData.CameraUniformBuffer->SetData(&cameraData, sizeof(CameraData));
        ENQUEUE_RENDER_COMMAND_END()
#else
        {
            m_SceneData.CameraUniformBuffer->SetData(&cameraData, sizeof(CameraData));
        }
#endif

        ResetQuad();
        ResetCircle();
        ResetLine();
    }

    void Renderer2D::EndScene()
    {
        ENGINE_PROFILING_FUNC();

        // Quad
        uint32_t quadDataSize = (uint32_t)((uint8_t *)m_SceneData.QuadVertexBufferPtr - (uint8_t *)m_SceneData.QuadVertexBufferBase);
        if (quadDataSize > 0)
        {
            void *vertexData = m_SceneData.QuadVertexBufferBase;
#ifdef ENGINE_ENABLE_RENDERTHREAD
            ENQUEUE_RENDER_COMMAND(vertexData, quadDataSize)
            m_SceneData.QuadVertexBuffer->SetData(vertexData, quadDataSize);
            ENQUEUE_RENDER_COMMAND_END()
#else
            {
                m_SceneData.QuadVertexBuffer->SetData(vertexData, quadDataSize);
            }
#endif
            FlushQuad();
        }

        // Circle
        uint32_t circleDataSize = (uint32_t)((uint8_t *)m_SceneData.CircleVertexBufferPtr - (uint8_t *)m_SceneData.CircleVertexBufferBase);
        if (circleDataSize > 0)
        {
            void *vertexData = m_SceneData.CircleVertexBufferBase;
#ifdef ENGINE_ENABLE_RENDERTHREAD
            ENQUEUE_RENDER_COMMAND(vertexData, circleDataSize)
            m_SceneData.CircleVertexBuffer->SetData(vertexData, circleDataSize);
            ENQUEUE_RENDER_COMMAND_END()
#else
            {
                m_SceneData.CircleVertexBuffer->SetData(vertexData, circleDataSize);
            }
#endif
            FlushCircle();
        }

        // Line
        uint32_t lineDataSize = (uint32_t)((uint8_t *)m_SceneData.LineVertexBufferPtr - (uint8_t *)m_SceneData.LineVertexBufferBase);
        if (lineDataSize > 0)
        {
            void *vertexData = m_SceneData.LineVertexBufferBase;
#ifdef ENGINE_ENABLE_RENDERTHREAD
            ENQUEUE_RENDER_COMMAND(vertexData, lineDataSize)
            m_SceneData.LineVertexBuffer->SetData(vertexData, lineDataSize);
            ENQUEUE_RENDER_COMMAND_END()
#else
            {
                m_SceneData.LineVertexBuffer->SetData(vertexData, lineDataSize);
            }
#endif
            FlushLine();
        }
        // FlushQuad owns the textures needed by queued draws. Do not pin old glyph pages
        // in unused batching slots across frames, otherwise LRU eviction cannot reclaim them.
        for (size_t i = 1; i < m_SceneData.TextureSlots.size(); ++i)
            m_SceneData.TextureSlots[i].reset();
    }

    /// @brief flush the draw calls
    void Renderer2D::FlushQuad()
    {
        ENGINE_PROFILING_FUNC();

        if (m_SceneData.QuadIndexCount == 0)
            return;

        m_Stats.DrawCalls++;

        uint32_t indexCount = m_SceneData.QuadIndexCount;

#ifdef ENGINE_ENABLE_RENDERTHREAD
        uint32_t textureSlotIndex = m_SceneData.TextureSlotIndex;
        std::array<Ref<Texture2D>, Renderer2D::Scene2DData::MaxTextureSlots> textureSlots = m_SceneData.TextureSlots;

        ENQUEUE_RENDER_COMMAND(indexCount, textureSlotIndex, textureSlots)
        for (uint32_t i = 0; i < textureSlotIndex; i++)
        {
            textureSlots[i]->Bind(i);
        }
        m_SceneData.QuadTextureShader->Bind();
        RenderCommand::DrawIndexed(m_SceneData.QuadVertexArray, indexCount);
        ENQUEUE_RENDER_COMMAND_END()
#else
        {
            for (uint32_t i = 0; i < m_SceneData.TextureSlotIndex; i++)
            {
                m_SceneData.TextureSlots[i]->Bind(i);
            }

            m_SceneData.QuadTextureShader->Bind();
            RenderCommand::DrawIndexed(m_SceneData.QuadVertexArray, indexCount);
        }
#endif
    }

    void Renderer2D::FlushCircle()
    {
        ENGINE_PROFILING_FUNC();

        if (m_SceneData.CircleIndexCount == 0)
            return;

        m_Stats.DrawCalls++;

        uint32_t indexCount = m_SceneData.CircleIndexCount;
#ifdef ENGINE_ENABLE_RENDERTHREAD
        ENQUEUE_RENDER_COMMAND(indexCount)
        m_SceneData.CircleShader->Bind();
        RenderCommand::DrawIndexed(m_SceneData.CircleVertexArray, indexCount);
        ENQUEUE_RENDER_COMMAND_END()
#else
        {
            m_SceneData.CircleShader->Bind();
            RenderCommand::DrawIndexed(m_SceneData.CircleVertexArray, indexCount);
        }
#endif
    }

    void Renderer2D::FlushLine()
    {
        ENGINE_PROFILING_FUNC();
        uint32_t vertexCount = m_SceneData.LineVertexCount;
#ifdef ENGINE_ENABLE_RENDERTHREAD
        ENQUEUE_RENDER_COMMAND(vertexCount)
        m_SceneData.LineShader->Bind();
        RenderCommand::DrawLine(m_SceneData.LineVertexArray, vertexCount);
        ENQUEUE_RENDER_COMMAND_END()
#else
        {
            m_SceneData.LineShader->Bind();
            RenderCommand::DrawLine(m_SceneData.LineVertexArray, vertexCount);
        }
#endif
        m_Stats.DrawCalls++;
    }

#pragma region DrawQuadImplementations
    void Renderer2D::DrawQuad(const glm::vec2 &position, const glm::vec2 &size, const glm::vec4 &color, int entityID)
    {
        DrawQuad(glm::vec3(position, 0.0f), size, color, entityID);
    }

    void Renderer2D::DrawQuad(const glm::vec3 &position, const glm::vec2 &size, const glm::vec4 &color, int entityID)
    {
        ENGINE_PROFILING_FUNC();

        const float TextureIndex = 0.0f; // White Texture
        const float TilingFactor = 1.0f;

        glm::mat4 transform = glm::translate(glm::mat4(1.0f), position) *
                              glm::scale(glm::mat4(1.0f), {size.x, size.y, 1.0f});

        DrawQuadInternal(transform, color, TextureIndex, TilingFactor, entityID);
    }

    void Renderer2D::DrawQuad(const glm::vec2 &position, const glm::vec2 &size, const Ref<Texture2D> &texture, const float tintFactor, const glm::vec4 &tintColor, int entityID)
    {
        DrawQuad(glm::vec3(position, 0.0f), size, texture, tintFactor, tintColor, entityID);
    }

    void Renderer2D::DrawQuad(const glm::vec3 &position, const glm::vec2 &size, const Ref<Texture2D> &texture, const float tintFactor, const glm::vec4 &tintColor, int entityID)
    {
        ENGINE_PROFILING_FUNC();

        const float TextureIndex = GetTextureIndex(texture);

        glm::mat4 transform = glm::translate(glm::mat4(1.0f), position) *
                              glm::scale(glm::mat4(1.0f), {size.x, size.y, 1.0f});

        DrawQuadInternal(transform, tintColor, TextureIndex, tintFactor, entityID);
    }

    void Renderer2D::DrawRotateQuad(const glm::vec2 &position, const glm::vec2 &size, const glm::vec4 &color, const float z_degrees, int entityID)
    {
        DrawRotateQuad(glm::vec3(position, 0.0f), size, color, z_degrees, entityID);
    }

    void Renderer2D::DrawRotateQuad(const glm::vec3 &position, const glm::vec2 &size, const glm::vec4 &color, const float z_degrees, int entityID)
    {
        ENGINE_PROFILING_FUNC();

        glm::mat4 transform = glm::translate(glm::mat4(1.0f), position) *
                              glm::rotate(glm::mat4(1.0f), glm::radians(z_degrees), glm::vec3(0.0f, 0.0f, 1.0f)) *
                              glm::scale(glm::mat4(1.0f), glm::vec3(size, 1.0f));

        const float TextureIndex = 0.0f; // White Texture
        const float TilingFactor = 1.0f;
        DrawQuadInternal(transform, color, TextureIndex, TilingFactor, entityID);
    }

    void Renderer2D::DrawRotateQuad(const glm::vec2 &position, const glm::vec2 &size, const float z_degrees, const Ref<Texture2D> &texture, const float tintFactor, const glm::vec4 &tintColor, int entityID)
    {
        DrawRotateQuad(glm::vec3(position, 0.0f), size, z_degrees, texture, tintFactor, tintColor, entityID);
    }

    void Renderer2D::DrawRotateQuad(const glm::vec3 &position, const glm::vec2 &size, const float z_degrees, const Ref<Texture2D> &texture, const float tintFactor, const glm::vec4 &tintColor, int entityID)
    {
        ENGINE_PROFILING_FUNC();

        glm::mat4 transform = glm::translate(glm::mat4(1.0f), position) *
                              glm::rotate(glm::mat4(1.0f), glm::radians(z_degrees), glm::vec3(0.0f, 0.0f, 1.0f)) *
                              glm::scale(glm::mat4(1.0f), glm::vec3(size, 1.0f));

        const float TextureIndex = GetTextureIndex(texture);
        const float TilingFactor = 1.0f;

        DrawQuadInternal(transform, tintColor, TextureIndex, TilingFactor, entityID);
    }

    void Renderer2D::DrawSubTextureQuad(const glm::vec2 &position, const glm::vec2 &size, const Ref<SubTexture2D> &texture, const float tintFactor, const glm::vec4 &tintColor, int entityID)
    {
        ENGINE_PROFILING_FUNC();
        DrawSubTextureQuad(glm::vec3(position, 0.0f), size, texture, tintFactor, tintColor, entityID);
    }

    void Renderer2D::DrawSubTextureQuad(const glm::vec3 &position, const glm::vec2 &size, const Ref<SubTexture2D> &subTexture, const float tintFactor, const glm::vec4 &tintColor, int entityID)
    {
        ENGINE_PROFILING_FUNC();

        const float TextureIndex = GetTextureIndex(subTexture->GetTexture());

        glm::vec2 spriteSize = subTexture->GetTexCoords()[2] - subTexture->GetTexCoords()[0];

        glm::mat4 transform = glm::translate(glm::mat4(1.0f), position) *
                              glm::scale(glm::mat4(1.0f), {size.x, size.y, 1.0f});

        const float TilingFactor = 1.0f;

        DrawQuadInternal(transform, tintColor, TextureIndex, tintFactor, entityID, subTexture->GetTexCoords());
    }

    void Renderer2D::DrawRotateSubTextureQuad(const glm::vec2 &position, const glm::vec2 &size, const float z_degrees, const Ref<SubTexture2D> &subTexture, const float tintFactor, const glm::vec4 &tintColor, int entityID)
    {
        DrawRotateSubTextureQuad(glm::vec3(position, 0.0f), size, z_degrees, subTexture, tintFactor, tintColor, entityID);
    }

    void Renderer2D::DrawRotateSubTextureQuad(const glm::vec3 &position, const glm::vec2 &size, const float z_degrees, const Ref<SubTexture2D> &subTexture, const float tintFactor, const glm::vec4 &tintColor, int entityID)
    {
        ENGINE_PROFILING_FUNC();

        const float TextureIndex = GetTextureIndex(subTexture->GetTexture());

        glm::mat4 transform = glm::translate(glm::mat4(1.0f), position) *
                              glm::rotate(glm::mat4(1.0f), glm::radians(z_degrees), glm::vec3(0.0f, 0.0f, 1.0f)) *
                              glm::scale(glm::mat4(1.0f), {size.x, size.y, 1.0f});

        const float TilingFactor = 1.0f;

        DrawQuadInternal(transform, tintColor, TextureIndex, tintFactor, entityID, subTexture->GetTexCoords());
    }

    void Renderer2D::DrawQuad(const glm::mat4 &transform, const glm::vec4 &color, int entityID)
    {
        ENGINE_PROFILING_FUNC();

        const float TextureIndex = 0.0f; // White Texture
        const float TilingFactor = 1.0f;

        DrawQuadInternal(transform, color, TextureIndex, TilingFactor, entityID);
    }

    void Renderer2D::DrawQuad(const glm::mat4 &transform, const Ref<Texture2D> &texture, const float tintFactor, const glm::vec4 &tintColor, int entityID)
    {
        ENGINE_PROFILING_FUNC();

        const float TextureIndex = GetTextureIndex(texture);
        const float TilingFactor = 1.0f;

        DrawQuadInternal(transform, tintColor, TextureIndex, TilingFactor, entityID);
    }

    void Renderer2D::DrawQuadUV(const glm::mat4 &transform, const Ref<Texture2D> &texture, const glm::vec2 *uv, const glm::vec4 &color, int entityID)
    {
        const float index = GetTextureIndex(texture);
        DrawQuadInternal(transform, color, index, 1.0f, entityID, uv);
    }

    void Renderer2D::DrawCircle(const glm::vec3 &position, const float radius, const glm::vec4 &color, float thickness, float fade, int entityID)
    {
        ENGINE_PROFILING_FUNC();

        glm::mat4 transform = glm::translate(glm::mat4(1.0f), position) *
                              glm::scale(glm::mat4(1.0f), glm::vec3(radius * 2.0f, radius * 2.0f, 1.0f));

        DrawCircleInternal(transform, color, thickness, fade, entityID);
    }

    void Renderer2D::DrawLine(const glm::vec2 &p0, const glm::vec2 &p1, const glm::vec4 &color, int entityID)
    {
        DrawLine(glm::vec3(p0, 0.0f), glm::vec3(p1, 0.0f), color, entityID);
    }

    void Renderer2D::DrawLine(const glm::vec3 &p0, const glm::vec3 &p1, const glm::vec4 &color, int entityID)
    {
        ENGINE_PROFILING_FUNC();

        if (m_SceneData.LineVertexCount >= m_SceneData.MaxVertices)
        {
            UploadLineData();
            FlushLine();
            ResetLine();
        }

        m_SceneData.LineVertexBufferPtr->Position = p0;
        m_SceneData.LineVertexBufferPtr->Color = color;
        m_SceneData.LineVertexBufferPtr->EntityID = entityID;
        m_SceneData.LineVertexBufferPtr++;

        m_SceneData.LineVertexBufferPtr->Position = p1;
        m_SceneData.LineVertexBufferPtr->Color = color;
        m_SceneData.LineVertexBufferPtr->EntityID = entityID;
        m_SceneData.LineVertexBufferPtr++;

        m_SceneData.LineVertexCount += 2;
    }

    void Renderer2D::SetLineWidth(float width)
    {
        m_SceneData.LineWidth = width;
#ifdef ENGINE_ENABLE_RENDERTHREAD
        ENQUEUE_RENDER_COMMAND(width)
        RenderCommand::SetLineWidth(width);
        ENQUEUE_RENDER_COMMAND_END()
#else
        {
            RenderCommand::SetLineWidth(width);
        }
#endif
    }

    float Renderer2D::GetLineWidth()
    {
        return m_SceneData.LineWidth;
    }

    void Renderer2D::DrawRect(const glm::vec2 &position, const glm::vec2 &size, const glm::vec4 &color, int entityID)
    {
        DrawRect(glm::vec3(position, 0.0f), size, color, entityID);
    }

    void Renderer2D::DrawRect(const glm::vec3 &position, const glm::vec2 &size, const glm::vec4 &color, int entityID)
    {
        glm::vec3 p0 = position + glm::vec3(-size.x * 0.5f, -size.y * 0.5f, 0.0f);
        glm::vec3 p1 = position + glm::vec3(size.x * 0.5f, -size.y * 0.5f, 0.0f);
        glm::vec3 p2 = position + glm::vec3(size.x * 0.5f, size.y * 0.5f, 0.0f);
        glm::vec3 p3 = position + glm::vec3(-size.x * 0.5f, size.y * 0.5f, 0.0f);

        DrawLine(p0, p1, color, entityID);
        DrawLine(p1, p2, color, entityID);
        DrawLine(p2, p3, color, entityID);
        DrawLine(p3, p0, color, entityID);
    }

    void Renderer2D::DrawRect(const glm::mat4 &transform, const glm::vec4 &color, int entityID)
    {
        glm::vec3 p0 = transform * glm::vec4(-0.5f, -0.5f, 0.0f, 1.0f);
        glm::vec3 p1 = transform * glm::vec4(0.5f, -0.5f, 0.0f, 1.0f);
        glm::vec3 p2 = transform * glm::vec4(0.5f, 0.5f, 0.0f, 1.0f);
        glm::vec3 p3 = transform * glm::vec4(-0.5f, 0.5f, 0.0f, 1.0f);

        DrawLine(p0, p1, color, entityID);
        DrawLine(p1, p2, color, entityID);
        DrawLine(p2, p3, color, entityID);
        DrawLine(p3, p0, color, entityID);
    }

    void Renderer2D::DrawSprite(const glm::mat4 &transform, SpriteComponent &src, int entityID)
    {
        ENGINE_PROFILING_FUNC();
        auto color = src.Color;
        float TilingFactor = src.TilingFactor;
        if (src.TextureRef.IsValid() && !src.TextureRef.IsLoaded() && ResourceManager::Get())
        {
            src.TextureRef.instance = ResourceManager::Get()->GetOrLoad<Texture2D>(src.TextureRef.path);
        }

        const glm::vec2 texCoords[4] = {
            {src.UVMin.x, src.UVMin.y},
            {src.UVMax.x, src.UVMin.y},
            {src.UVMax.x, src.UVMax.y},
            {src.UVMin.x, src.UVMax.y}};

        if (src.TextureRef.IsValid() && src.TextureRef.IsLoaded())
        {
            float TextureIndex = GetTextureIndex(src.TextureRef.instance);
            // ENGINE_INFO("Texture Index for SpriteComponent: {}", TextureIndex);
            DrawQuadInternal(transform, color, TextureIndex, TilingFactor, entityID, texCoords);
            return;
        }
        else
        {
            float TextureIndex = 0.0f; // White Texture
            DrawQuadInternal(transform, color, TextureIndex, TilingFactor, entityID, texCoords);
        }
    }

#pragma endregion

#pragma region DrawCircleImplementations
    void Renderer2D::DrawCircle(const glm::mat4 &transform, CircleComponent &src, int entityID)
    {
        ENGINE_PROFILING_FUNC();
        DrawCircleInternal(transform, src.Color, src.Thickness, src.Fade, entityID);
    }

    void Renderer2D::DrawCircle(const glm::mat4 &transform, glm::vec4 color, float thickness, float fade, int entityID)
    {
        ENGINE_PROFILING_FUNC();
        DrawCircleInternal(transform, color, thickness, fade, entityID);
    }

#pragma endregion

    /// @brief get the texture index in slot
    /// if not exist, add it to slot
    /// if exceed max slots, flush and reset
    float Renderer2D::GetTextureIndex(const Ref<Texture2D> &texture)
    {
        // Flush BEFORE assigning an index: DrawQuadInternal must not reset the slots
        // after a textured quad has already obtained its index for this batch.
        if (m_SceneData.QuadIndexCount >= m_SceneData.MaxIndices)
        {
            UploadQuadData();
            FlushQuad();
            ResetQuad();
        }
        for (uint32_t i = 1; i < m_SceneData.TextureSlotIndex; i++)
        {
            // Compare shared resource identity without reading a GPU ID that may still
            // be initialized on the render thread. ResourceManager already deduplicates paths.
            if (m_SceneData.TextureSlots[i] == texture)
            {
                // ENGINE_INFO("Existing Texture Slot: {}", i);
                return (float)i;
            }
        }

        // New Texture
        if (m_SceneData.TextureSlotIndex >= Renderer2D::Scene2DData::MaxTextureSlots)
        {
            UploadQuadData();
            FlushQuad();
            ResetQuad();
        }

        // ENGINE_INFO("New Texture Slot: {}", m_SceneData.TextureSlotIndex);

        m_SceneData.TextureSlots[m_SceneData.TextureSlotIndex] = texture;
        return (float)(m_SceneData.TextureSlotIndex++);
    }
    /// @brief upload the quad vertex data to gpu
    void Renderer2D::UploadQuadData()
    {
        uint32_t dataSize = (uint32_t)((uint8_t *)m_SceneData.QuadVertexBufferPtr - (uint8_t *)m_SceneData.QuadVertexBufferBase);
        void *vertexData = m_SceneData.QuadVertexBufferBase;
        ENQUEUE_RENDER_COMMAND(vertexData, dataSize)
        m_SceneData.QuadVertexBuffer->SetData(vertexData, dataSize);
        ENQUEUE_RENDER_COMMAND_END()
    }
    /// @brief upload the circle vertex data to gpu
    void Renderer2D::UploadCircleData()
    {
        uint32_t dataSize = (uint32_t)((uint8_t *)m_SceneData.CircleVertexBufferPtr - (uint8_t *)m_SceneData.CircleVertexBufferBase);
        void *vertexData = m_SceneData.CircleVertexBufferBase;

        ENQUEUE_RENDER_COMMAND(vertexData, dataSize)
        m_SceneData.CircleVertexBuffer->SetData(vertexData, dataSize);
        ENQUEUE_RENDER_COMMAND_END()
    }
    /// @brief upload the line vertex data to gpu
    void Renderer2D::UploadLineData()
    {
        uint32_t dataSize = (uint32_t)((uint8_t *)m_SceneData.LineVertexBufferPtr - (uint8_t *)m_SceneData.LineVertexBufferBase);
        void *vertexData = m_SceneData.LineVertexBufferBase;
        ENQUEUE_RENDER_COMMAND(vertexData, dataSize)
        m_SceneData.LineVertexBuffer->SetData(vertexData, dataSize);
        ENQUEUE_RENDER_COMMAND_END()
    }

    void Renderer2D::ResetQuad()
    {
#ifdef ENGINE_ENABLE_RENDERTHREAD
        m_SceneData.QuadVertexBufferBase = (QuadVertex *)Allocate(sizeof(QuadVertex) * m_SceneData.MaxVertices);
        m_SceneData.QuadVertexBufferPtr = m_SceneData.QuadVertexBufferBase;
#else
        m_SceneData.QuadVertexBufferPtr = m_SceneData.QuadVertexBufferBase;
#endif
        ENGINE_ASSERT(m_SceneData.QuadVertexBufferPtr);

        m_SceneData.QuadIndexCount = 0;
        m_SceneData.TextureSlotIndex = 1;
    }
    void Renderer2D::ResetCircle()
    {
#ifdef ENGINE_ENABLE_RENDERTHREAD
        m_SceneData.CircleVertexBufferBase = (CircleVertex *)Allocate(sizeof(CircleVertex) * m_SceneData.MaxVertices);
        m_SceneData.CircleVertexBufferPtr = m_SceneData.CircleVertexBufferBase;
#else
        m_SceneData.CircleVertexBufferPtr = m_SceneData.CircleVertexBufferBase;
#endif
        ENGINE_ASSERT(m_SceneData.CircleVertexBufferPtr);
        m_SceneData.CircleIndexCount = 0;
    }

    void Renderer2D::ResetLine()
    {
#ifdef ENGINE_ENABLE_RENDERTHREAD
        m_SceneData.LineVertexBufferBase = (LineVertex *)Allocate(sizeof(LineVertex) * m_SceneData.MaxVertices);
        m_SceneData.LineVertexBufferPtr = m_SceneData.LineVertexBufferBase;
#else
        m_SceneData.LineVertexBufferPtr = m_SceneData.LineVertexBufferBase;
#endif
        ENGINE_ASSERT(m_SceneData.LineVertexBufferPtr);
        m_SceneData.LineVertexCount = 0;
    }

    /// @brief internal function to draw quad
    void Renderer2D::DrawQuadInternal(const glm::mat4 &transform, const glm::vec4 &color, const float textureIndex, const float tilingFactor, int entityID, const glm::vec2 *texCoords)
    {
        if (m_SceneData.QuadIndexCount >= m_SceneData.MaxIndices)
        {
            UploadQuadData();
            FlushQuad();
            ResetQuad();
        }

        for (int i = 0; i < 4; i++)
        {
            m_SceneData.QuadVertexBufferPtr->Position = transform * QuadVertexPositions[i];
            m_SceneData.QuadVertexBufferPtr->Color = color;
            m_SceneData.QuadVertexBufferPtr->TexCoord = texCoords[i];
            m_SceneData.QuadVertexBufferPtr->TexIndex = textureIndex;
            m_SceneData.QuadVertexBufferPtr->TilingFactor = tilingFactor;
            m_SceneData.QuadVertexBufferPtr->EntityID = entityID;
            m_SceneData.QuadVertexBufferPtr++;
        }

        m_SceneData.QuadIndexCount += 6;
        m_Stats.QuadCount++;

        ENGINE_ASSERT(m_SceneData.QuadIndexCount <= m_SceneData.MaxIndices, "Renderer2D::DrawQuad - Exceeded max quad index count!");
    }
    /// @brief internal function to draw circle
    void Renderer2D::DrawCircleInternal(const glm::mat4 &transform, const glm::vec4 &color, float thickness, float fade, int entityID)
    {
        if (m_SceneData.CircleIndexCount >= m_SceneData.MaxIndices)
        {
            UploadCircleData();
            FlushCircle();
            ResetCircle();
        }

        for (int i = 0; i < 4; i++)
        {
            m_SceneData.CircleVertexBufferPtr->WorldPosition = transform * QuadVertexPositions[i];
            m_SceneData.CircleVertexBufferPtr->LocalPosition = {QuadVertexPositions[i].x * 2.0f, QuadVertexPositions[i].y * 2.0f};
            m_SceneData.CircleVertexBufferPtr->Color = color;
            m_SceneData.CircleVertexBufferPtr->Thickness = thickness;
            m_SceneData.CircleVertexBufferPtr->Fade = fade;
            m_SceneData.CircleVertexBufferPtr->EntityID = entityID;
            m_SceneData.CircleVertexBufferPtr++;
        }

        m_SceneData.CircleIndexCount += 6;
        m_Stats.QuadCount++;

        ENGINE_ASSERT(m_SceneData.CircleIndexCount <= m_SceneData.MaxIndices, "Renderer2D::DrawCircle - Exceeded max circle index count!");
    }
    void *Renderer2D::Allocate(size_t size)
    {
        return Core::Application::Get().RendererAllocator(size);
    }
}
