#include "UIGlyphCache.h"
#include "Engine/Core/Application.h"
#include "Engine/Core/Log.h"
#include <algorithm>
#include <stdexcept>

namespace Engine::UI
{
    UIGlyphCache::UIGlyphCache(uint32_t pageSize, size_t maxPages) : m_PageSize(pageSize), m_MaxPages(maxPages)
    {
        if (pageSize < 8 || pageSize > 4096 || !maxPages) throw std::invalid_argument("Invalid glyph cache budget");
    }

    void UIGlyphCache::BeginFrame(const std::vector<Key> &required)
    {
        ++m_Frame;
        m_FlushedForBudget = false;
        std::erase_if(m_Retired, [](const auto &page) { return page.expired(); });
        for (auto &[key, group] : m_Groups) { group.Pinned = false; group.FailedThisFrame.clear(); }
        for (const auto &key : required)
        {
            auto &group = m_Groups[key];
            group.Pinned = true;
            group.LastFrame = m_Frame;
        }
        // Retain visible whitespace-only entries, but discard abandoned empty groups.
        std::erase_if(m_Groups, [](const auto &entry) { return !entry.second.Pinned && entry.second.Pages.empty(); });
    }

    UIGlyphCache::Statistics UIGlyphCache::GetStatistics() const
    {
        auto result = m_Stats;
        result.Pages = 0;
        for (const auto &[key, group] : m_Groups) result.Pages += group.Pages.size();
        result.RetiredPages = std::count_if(m_Retired.begin(), m_Retired.end(), [](const auto &page) { return !page.expired(); });
        return result;
    }

    bool UIGlyphCache::MakeRoom()
    {
        while (GetStatistics().Pages + GetStatistics().RetiredPages >= m_MaxPages)
        {
            auto oldest = m_Groups.end();
            for (auto it = m_Groups.begin(); it != m_Groups.end(); ++it)
                if (!it->second.Pinned && !it->second.Pages.empty() &&
                    (oldest == m_Groups.end() || it->second.LastFrame < oldest->second.LastFrame)) oldest = it;
            if (oldest == m_Groups.end())
            {
                // At most one wait per frame under budget pressure. This lets a resized
                // working set replace pages held only by previous queued draws.
                if (!m_FlushedForBudget && GetStatistics().RetiredPages)
                {
                    m_FlushedForBudget = true;
                    Core::Application::Get().FlushRendererCommands();
                    continue;
                }
                return false;
            }
            for (auto &page : oldest->second.Pages) m_Retired.emplace_back(page.Texture);
            m_Groups.erase(oldest);
            ++m_Stats.Evictions;
        }
        return true;
    }

    std::optional<UIGlyphCache::Glyph> UIGlyphCache::Get(const Ref<Font> &font, int height, int glyph)
    {
        if (!font || height < 1 || height > 512) return {};
        auto &group = m_Groups[{font->GetIdentity(), height}];
        group.Pinned = true;
        group.LastFrame = m_Frame;
        if (auto found = group.Glyphs.find(glyph); found != group.Glyphs.end()) return found->second;
        if (group.FailedThisFrame.contains(glyph)) return {};
        // Also bound metadata for unusual fonts containing many zero-area glyphs.
        if (group.Glyphs.size() >= 65536) { ++m_Stats.CapacityMisses; return {}; }
        auto bitmap = font->Rasterize(glyph, height);
        ++m_Stats.Rasterizations;
        Glyph result;
        result.Offset = {bitmap.OffsetX, bitmap.OffsetY};
        result.Size = {bitmap.Width, bitmap.Height};
        if (bitmap.Coverage.empty())
        {
            group.Glyphs.emplace(glyph, result);
            return result;
        }
        if (bitmap.Width + 2 > static_cast<int>(m_PageSize) || bitmap.Height + 2 > static_cast<int>(m_PageSize))
        { ++m_Stats.CapacityMisses; group.FailedThisFrame.insert(glyph); return {}; }
        Page *destination = nullptr;
        for (auto &page : group.Pages)
        {
            int x = page.X, y = page.Y, rowHeight = page.RowHeight;
            if (x + bitmap.Width + 1 > static_cast<int>(m_PageSize)) { x = 1; y += rowHeight; rowHeight = 0; }
            if (y + bitmap.Height + 1 > static_cast<int>(m_PageSize)) continue;
            page.X = x; page.Y = y; page.RowHeight = rowHeight;
            destination = &page;
            break;
        }
        if (!destination)
        {
            if (!MakeRoom())
            {
                if (++m_Stats.CapacityMisses == 1) ENGINE_WARN("UI glyph cache budget exhausted; drawing replacement boxes");
                group.FailedThisFrame.insert(glyph);
                return {};
            }
            Page page;
            page.Texture = Renderer::Texture2D::CreateGlyphPage(m_PageSize, m_PageSize);
            page.Pixels.resize(static_cast<size_t>(m_PageSize) * m_PageSize * 4, 255);
            for (size_t i = 3; i < page.Pixels.size(); i += 4) page.Pixels[i] = 0;
            group.Pages.push_back(std::move(page));
            destination = &group.Pages.back();
        }
        auto &page = *destination;
        for (int y = 0; y < bitmap.Height; ++y)
            for (int x = 0; x < bitmap.Width; ++x)
                page.Pixels[((page.Y + y) * m_PageSize + page.X + x) * 4 + 3] = bitmap.Coverage[y * bitmap.Width + x];
        result.Texture = page.Texture;
        result.UVMin = glm::vec2(page.X, page.Y) / float(m_PageSize);
        result.UVMax = glm::vec2(page.X + bitmap.Width, page.Y + bitmap.Height) / float(m_PageSize);
        page.X += bitmap.Width + 2;
        page.RowHeight = std::max(page.RowHeight, bitmap.Height + 2);
        page.Dirty = true;
        group.Glyphs.emplace(glyph, result);
        return result;
    }

    void UIGlyphCache::Upload()
    {
        for (auto &[key, group] : m_Groups)
            for (auto &page : group.Pages)
                if (page.Dirty)
                {
                    auto texture = page.Texture;
                    auto pixels = CreateRef<std::vector<uint8_t>>(page.Pixels);
                    ENQUEUE_RENDER_COMMAND(texture, pixels)
                    texture->SetData(pixels->data(), static_cast<uint32_t>(pixels->size()));
                    ENQUEUE_RENDER_COMMAND_END()
                    page.Dirty = false;
                    ++m_Stats.Uploads;
                }
    }

    void UIGlyphCache::Clear()
    {
        for (auto &[key, group] : m_Groups)
            for (auto &page : group.Pages) m_Retired.emplace_back(page.Texture);
        m_Groups.clear();
        std::erase_if(m_Retired, [](const auto &page) { return page.expired(); });
    }
}
