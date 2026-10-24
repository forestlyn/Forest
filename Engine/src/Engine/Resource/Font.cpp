#include "Font.h"
#include "Engine/Core/Log.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>

#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

namespace Engine
{
    struct Font::Impl
    {
        std::vector<unsigned char> Bytes;
        stbtt_fontinfo Face{};
    };

    static std::atomic<uint64_t> s_NextFontIdentity{1};
    Font::Font() : m_Impl(CreateScope<Impl>()), m_Identity(s_NextFontIdentity.fetch_add(1)) {}
    Font::~Font() = default;

    Ref<Font> Font::Create(const std::string &path)
    {
        // stb_truetype is used only for verified project fonts, not hostile uploads.
        std::ifstream input(std::filesystem::u8path(path), std::ios::binary | std::ios::ate);
        if (!input) return nullptr;
        const auto length = input.tellg();
        if (length < 12 || length > 64 * 1024 * 1024) return nullptr;
        Ref<Font> result(new Font());
        auto &bytes = result->m_Impl->Bytes;
        bytes.resize(static_cast<size_t>(length));
        input.seekg(0);
        if (!input.read(reinterpret_cast<char *>(bytes.data()), static_cast<std::streamsize>(length))) return nullptr;

        // Accept a single sfnt face and validate its table directory before entering stb.
        // These checks reject common truncation; they do not sandbox the font parser.
        const auto u16 = [&](size_t at) { return (uint32_t(bytes[at]) << 8) | bytes[at + 1]; };
        const auto u32 = [&](size_t at) { return (uint32_t(bytes[at]) << 24) | (uint32_t(bytes[at + 1]) << 16) |
                                                (uint32_t(bytes[at + 2]) << 8) | bytes[at + 3]; };
        if (u32(0) != 0x00010000 && u32(0) != 0x4f54544f) return nullptr;
        const size_t tables = u16(4);
        if (!tables || 12 + tables * 16 > bytes.size()) return nullptr;
        for (size_t i = 0; i < tables; ++i)
        {
            const size_t offset = u32(12 + i * 16 + 8), size = u32(12 + i * 16 + 12);
            if (offset > bytes.size() || size > bytes.size() - offset) return nullptr;
        }
        if (!stbtt_InitFont(&result->m_Impl->Face, bytes.data(), 0)) return nullptr;
        auto metrics = result->GetMetrics();
        if (metrics.Ascent <= metrics.Descent) return nullptr;
        result->m_Path = path;
        return result;
    }

    Font::Metrics Font::GetMetrics() const
    {
        Metrics metrics{};
        stbtt_GetFontVMetrics(&m_Impl->Face, &metrics.Ascent, &metrics.Descent, &metrics.LineGap);
        return metrics;
    }

    int Font::FindGlyph(uint32_t codepoint) const
    {
        if (codepoint > 0x10ffff || (codepoint >= 0xd800 && codepoint <= 0xdfff)) return 0;
        return stbtt_FindGlyphIndex(&m_Impl->Face, static_cast<int>(codepoint));
    }

    int Font::ResolveGlyph(uint32_t codepoint) const
    {
        if (int glyph = FindGlyph(codepoint)) return glyph;
        if (int glyph = FindGlyph(0xfffd)) return glyph;
        if (int glyph = FindGlyph('?')) return glyph;
        return -1;
    }

    float Font::ScaleForHeight(float height) const
    {
        if (!std::isfinite(height) || height <= 0) return 0;
        auto metrics = GetMetrics();
        return height / static_cast<float>(metrics.Ascent - metrics.Descent);
    }

    int Font::GetAdvance(int glyph) const
    {
        if (glyph < 0) { auto m = GetMetrics(); return (m.Ascent - m.Descent) / 2; }
        int advance, bearing;
        stbtt_GetGlyphHMetrics(&m_Impl->Face, glyph, &advance, &bearing);
        return advance;
    }

    int Font::GetKerning(int left, int right) const
    {
        return left < 0 || right < 0 ? 0 : stbtt_GetGlyphKernAdvance(&m_Impl->Face, left, right);
    }

    Font::Bitmap Font::Rasterize(int glyph, int pixelHeight) const
    {
        Bitmap bitmap;
        if (pixelHeight < 1 || pixelHeight > 512) return bitmap;
        if (glyph < 0)
        {
            bitmap.Width = std::max(2, pixelHeight / 2);
            bitmap.Height = std::max(2, pixelHeight * 3 / 4);
            bitmap.OffsetY = -bitmap.Height;
            bitmap.Coverage.resize(bitmap.Width * bitmap.Height);
            for (int y = 0; y < bitmap.Height; ++y)
                for (int x = 0; x < bitmap.Width; ++x)
                    bitmap.Coverage[y * bitmap.Width + x] = (x == 0 || y == 0 || x == bitmap.Width - 1 || y == bitmap.Height - 1) ? 255 : 0;
            return bitmap;
        }
        const float scale = ScaleForHeight(static_cast<float>(pixelHeight));
        int x1, y1;
        stbtt_GetGlyphBitmapBox(&m_Impl->Face, glyph, scale, scale, &bitmap.OffsetX, &bitmap.OffsetY, &x1, &y1);
        bitmap.Width = x1 - bitmap.OffsetX;
        bitmap.Height = y1 - bitmap.OffsetY;
        if (bitmap.Width <= 0 || bitmap.Height <= 0) return bitmap;
        if (bitmap.Width > 1022 || bitmap.Height > 1022) return Rasterize(-1, pixelHeight);
        bitmap.Coverage.resize(static_cast<size_t>(bitmap.Width) * bitmap.Height);
        stbtt_MakeGlyphBitmap(&m_Impl->Face, bitmap.Coverage.data(), bitmap.Width, bitmap.Height, bitmap.Width, scale, scale, glyph);
        return bitmap;
    }
}
