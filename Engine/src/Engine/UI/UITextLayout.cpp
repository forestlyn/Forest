#include "UITextLayout.h"
#include <algorithm>
#include <cmath>

namespace Engine::UI
{
    std::vector<uint32_t> DecodeUTF8(std::string_view text)
    {
        std::vector<uint32_t> result;
        for (size_t i = 0; i < text.size();)
        {
            const auto byte = static_cast<uint8_t>(text[i]);
            if (byte < 0x80) { result.push_back(byte); ++i; continue; }
            int count = byte >= 0xc2 && byte <= 0xdf ? 2 : byte >= 0xe0 && byte <= 0xef ? 3 : byte >= 0xf0 && byte <= 0xf4 ? 4 : 0;
            uint32_t code = count ? byte & ((1u << (7 - count)) - 1) : 0;
            bool valid = count && i + count <= text.size();
            if (valid)
                for (int n = 1; n < count; ++n)
                {
                    const auto next = static_cast<uint8_t>(text[i + n]);
                    if ((next & 0xc0) != 0x80) { valid = false; break; }
                    code = (code << 6) | (next & 0x3f);
                }
            valid = valid && (count == 2 ? code >= 0x80 : count == 3 ? code >= 0x800 : code >= 0x10000) &&
                    code <= 0x10ffff && !(code >= 0xd800 && code <= 0xdfff);
            result.push_back(valid ? code : 0xfffd);
            i += valid ? count : 1;
        }
        return result;
    }

    int RasterHeight(float fontSize, float canvasScale)
    {
        const float height = fontSize * canvasScale;
        if (!std::isfinite(height) || height <= 0) return 0;
        return static_cast<int>(std::clamp(std::ceil(height / 4.0f) * 4.0f, 4.0f, 512.0f));
    }

    TextLayout LayoutText(const Font &font, const UITextComponent &text, glm::vec2 rectSize)
    {
        TextLayout result;
        if (!std::isfinite(text.FontSize) || text.FontSize < 1 || text.FontSize > 256 ||
            !std::isfinite(rectSize.x) || !std::isfinite(rectSize.y))
        { result.Valid = false; return result; }
        if (text.Text.empty()) return result;
        const auto codepoints = DecodeUTF8(text.Text);
        std::vector<std::vector<int>> lines(1);
        for (size_t i = 0; i < codepoints.size(); ++i)
        {
            const auto c = codepoints[i];
            if (c == '\r' || c == '\n')
            {
                if (c == '\r' && i + 1 < codepoints.size() && codepoints[i + 1] == '\n') ++i;
                lines.emplace_back();
            }
            else if (c == '\t') for (int n = 0; n < 4; ++n) lines.back().push_back(font.ResolveGlyph(' '));
            else if (c >= 32 && !(c >= 0x7f && c <= 0x9f)) lines.back().push_back(font.ResolveGlyph(c));
        }
        const auto metrics = font.GetMetrics();
        const float scale = font.ScaleForHeight(text.FontSize);
        const float lineAdvance = text.FontSize + std::max(metrics.LineGap, 0) * scale;
        result.Size.y = text.FontSize + (lines.size() - 1) * lineAdvance;
        for (const auto &line : lines)
        {
            float width = 0;
            int previous = -1;
            for (int glyph : line)
            {
                width += (font.GetKerning(previous, glyph) + font.GetAdvance(glyph)) * scale;
                previous = glyph;
            }
            result.LineWidths.push_back(width);
            result.Size.x = std::max(result.Size.x, width);
        }
        const float vertical = text.VerticalAlignment == TextVerticalAlignment::Middle ? 0.5f : text.VerticalAlignment == TextVerticalAlignment::Bottom ? 1.0f : 0.0f;
        const float horizontal = text.HorizontalAlignment == TextHorizontalAlignment::Center ? 0.5f : text.HorizontalAlignment == TextHorizontalAlignment::Right ? 1.0f : 0.0f;
        const float top = (rectSize.y - result.Size.y) * vertical;
        for (size_t row = 0; row < lines.size(); ++row)
        {
            float x = (rectSize.x - result.LineWidths[row]) * horizontal;
            const float baseline = top + metrics.Ascent * scale + row * lineAdvance;
            int previous = -1;
            for (int glyph : lines[row])
            {
                x += font.GetKerning(previous, glyph) * scale;
                result.Glyphs.push_back({glyph, {x, baseline}});
                x += font.GetAdvance(glyph) * scale;
                previous = glyph;
            }
        }
        return result;
    }
}
