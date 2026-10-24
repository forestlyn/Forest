#pragma once
#include "Engine/Resource/Font.h"
#include "Engine/Renderer/Shader/Texture.h"
#include <glm/glm.hpp>
#include <map>
#include <optional>
#include <unordered_map>
#include <unordered_set>

namespace Engine::UI
{
    class UIGlyphCache
    {
    public:
        using Key = std::pair<uint64_t, int>;
        struct Glyph
        {
            Ref<Renderer::Texture2D> Texture;
            glm::vec2 UVMin{0}, UVMax{0}, Offset{0}, Size{0};
        };
        struct Statistics
        {
            uint64_t Rasterizations = 0, Uploads = 0, Evictions = 0, CapacityMisses = 0;
            size_t Pages = 0, RetiredPages = 0;
        };
        explicit UIGlyphCache(uint32_t pageSize = 1024, size_t maxPages = 16);
        // All operations run on the logic thread; commands own immutable GPU upload data.
        void BeginFrame(const std::vector<Key> &required);
        std::optional<Glyph> Get(const Ref<Font> &font, int height, int glyph);
        void Upload();
        void Clear();
        Statistics GetStatistics() const;

    private:
        struct Page
        {
            Ref<Renderer::Texture2D> Texture;
            std::vector<uint8_t> Pixels;
            int X = 1, Y = 1, RowHeight = 0;
            bool Dirty = true;
        };
        struct Group
        {
            std::vector<Page> Pages;
            std::unordered_map<int, Glyph> Glyphs;
            std::unordered_set<int> FailedThisFrame;
            uint64_t LastFrame = 0;
            bool Pinned = false;
        };
        bool MakeRoom();
        uint32_t m_PageSize;
        size_t m_MaxPages;
        uint64_t m_Frame = 0;
        bool m_FlushedForBudget = false;
        std::map<Key, Group> m_Groups;
        std::vector<std::weak_ptr<Renderer::Texture2D>> m_Retired;
        Statistics m_Stats;
    };
}
