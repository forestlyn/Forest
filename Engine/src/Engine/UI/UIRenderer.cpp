#include "UIRenderer.h"
#include "UITextLayout.h"
#include "Engine/Scene/Components/IDComponent.h"
#include "Engine/Scene/Components/UIImageComponent.h"
#include "Engine/Renderer/Renderer2D.h"
#include "Engine/Renderer/RenderCommand.h"
#include "Engine/Resource/ResourceManager.h"
#include <glm/gtc/matrix_transform.hpp>
#include <array>
#include <unordered_map>
#include <cmath>

namespace Engine::UI
{
    static UIGlyphCache s_GlyphCache;
    static std::string s_ProjectPath;
    static bool s_ReportedInvalidText = false;

    void ShutdownRenderer()
    {
        s_GlyphCache.Clear();
        s_ProjectPath.clear();
        s_ReportedInvalidText = false;
    }

    UIGlyphCache::Statistics GetGlyphStatistics() { return s_GlyphCache.GetStatistics(); }

    void Render(entt::registry &registry, const Layout &layout, glm::vec2 viewportPixels)
    {
        if (layout.Rects.empty() || !std::isfinite(viewportPixels.x) || !std::isfinite(viewportPixels.y) ||
            viewportPixels.x <= 0 || viewportPixels.y <= 0) return;
        const std::string project = ResourceManager::ResolvePathForLoad(".");
        if (s_ProjectPath != project) { ShutdownRenderer(); s_ProjectPath = project; }

        std::unordered_map<uint64_t, entt::entity> entities;
        for (auto entity : registry.view<IDComponent>())
            if (registry.any_of<UIImageComponent, UITextComponent>(entity))
                entities.emplace(uint64_t(registry.get<IDComponent>(entity).ID), entity);

        struct Prepared { Ref<Font> Face; TextLayout Layout; int Height; };
        std::unordered_map<uint64_t, Prepared> prepared;
        std::vector<UIGlyphCache::Key> required;
        for (const auto &rect : layout.Rects)
        {
            auto found = entities.find(uint64_t(rect.EntityID));
            if (!rect.Enabled || found == entities.end() || rect.Size.x <= 0 || rect.Size.y <= 0) continue;
            auto *text = registry.try_get<UITextComponent>(found->second);
            if (!text || !text->IsEnabled() || text->Text.empty() || text->Color.a <= 0 || !text->FontRef.IsValid()) continue;
            if (!text->FontRef.IsLoaded() && ResourceManager::Get())
                text->FontRef.instance = ResourceManager::Get()->GetOrLoad<Font>(text->FontRef.path);
            if (!text->FontRef.instance) continue;
            auto textLayout = LayoutText(*text->FontRef.instance, *text, rect.Size);
            const int height = RasterHeight(text->FontSize, rect.CanvasScale);
            if (!textLayout.Valid || !height)
            {
                if (!s_ReportedInvalidText)
                {
                    ENGINE_ERROR("Invalid UIText size/layout on entity {} (FontSize must be finite and in [1,256])", uint64_t(rect.EntityID));
                    s_ReportedInvalidText = true;
                }
                continue;
            }
            required.emplace_back(text->FontRef.instance->GetIdentity(), height);
            prepared.emplace(uint64_t(rect.EntityID), Prepared{text->FontRef.instance, std::move(textLayout), height});
        }
        s_GlyphCache.BeginFrame(required);

        struct DrawItem
        {
            glm::mat4 Transform;
            glm::vec4 Color;
            Ref<Renderer::Texture2D> Texture;
            int EntityID;
            std::array<glm::vec2, 4> UV{{{0,0},{1,0},{1,1},{0,1}}};
        };
        std::vector<DrawItem> items;
        auto transform = [](glm::vec2 min, glm::vec2 size)
        {
            return glm::translate(glm::mat4(1), glm::vec3(min + size * 0.5f, 0)) *
                   glm::scale(glm::mat4(1), glm::vec3(size, 1));
        };
        for (const auto &rect : layout.Rects)
        {
            auto found = entities.find(uint64_t(rect.EntityID));
            if (!rect.Enabled || found == entities.end() || rect.Size.x <= 0 || rect.Size.y <= 0) continue;
            const int entityID = static_cast<int>(found->second);
            if (auto *image = registry.try_get<UIImageComponent>(found->second); image && image->IsEnabled() && image->Color.a > 0)
            {
                if (image->TextureRef.IsValid() && !image->TextureRef.IsLoaded() && ResourceManager::Get())
                    image->TextureRef.instance = ResourceManager::Get()->GetOrLoad<Renderer::Texture2D>(image->TextureRef.path);
                // File images use bottom-left UV; glyph pages use top-down rows.
                auto matrix = transform(rect.Min * rect.CanvasScale, rect.Size * rect.CanvasScale) * glm::scale(glm::mat4(1), glm::vec3(1,-1,1));
                items.push_back({matrix, image->Color, image->TextureRef.IsValid() ? image->TextureRef.instance : nullptr, entityID});
            }
            auto textFound = prepared.find(uint64_t(rect.EntityID));
            if (textFound == prepared.end()) continue;
            const auto &data = textFound->second;
            const auto &text = registry.get<UITextComponent>(found->second);
            const float bitmapScale = text.FontSize * rect.CanvasScale / data.Height;
            for (const auto &placement : data.Layout.Glyphs)
            {
                auto glyph = s_GlyphCache.Get(data.Face, data.Height, placement.Index);
                const glm::vec2 pen = (rect.Min + placement.Pen) * rect.CanvasScale;
                if (!glyph)
                {
                    // A budget miss retains the original advance, with a visible engine box.
                    const float width = std::max(2.0f, text.FontSize * rect.CanvasScale * 0.5f);
                    const float height = std::max(2.0f, text.FontSize * rect.CanvasScale * 0.75f);
                    const glm::vec2 top = pen - glm::vec2(0, height);
                    items.push_back({transform(top, {width, 1}), text.Color, nullptr, entityID});
                    items.push_back({transform(top + glm::vec2(0,height-1), {width,1}), text.Color, nullptr, entityID});
                    items.push_back({transform(top, {1,height}), text.Color, nullptr, entityID});
                    items.push_back({transform(top + glm::vec2(width-1,0), {1,height}), text.Color, nullptr, entityID});
                    continue;
                }
                if (!glyph->Texture || glyph->Size.x <= 0 || glyph->Size.y <= 0) continue;
                DrawItem item{transform(pen + glyph->Offset * bitmapScale, glyph->Size * bitmapScale), text.Color, glyph->Texture, entityID};
                item.UV = {{{glyph->UVMin.x,glyph->UVMin.y}, {glyph->UVMax.x,glyph->UVMin.y},
                            {glyph->UVMax.x,glyph->UVMax.y}, {glyph->UVMin.x,glyph->UVMax.y}}};
                items.push_back(std::move(item));
            }
        }
        // Resolve every page before submitting ordered draw calls; no references to mutable CPU pages escape.
        s_GlyphCache.Upload();
        if (items.empty()) return;
        Renderer::RenderCommand::BeginOverlay();
        Renderer::Renderer2D::BeginScene(glm::ortho(0.0f, viewportPixels.x, viewportPixels.y, 0.0f, -1.0f, 1.0f));
        for (const auto &item : items)
        {
            if (item.Texture)
                Renderer::Renderer2D::DrawQuadUV(item.Transform, item.Texture, item.UV.data(), item.Color, item.EntityID);
            else
                Renderer::Renderer2D::DrawQuad(item.Transform, item.Color, item.EntityID);
        }
        Renderer::Renderer2D::EndScene();
        Renderer::RenderCommand::EndOverlay();
    }
}
