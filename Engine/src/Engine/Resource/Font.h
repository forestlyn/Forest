#pragma once
#include "Engine/Core/Core.h"
#include <cstdint>
#include <string>
#include <vector>

namespace Engine
{
    // CPU-only, immutable font face. GPU glyph pages belong to the UI cache.
    class Font
    {
    public:
        struct Metrics { int Ascent, Descent, LineGap; };
        struct Bitmap
        {
            int Width = 0, Height = 0, OffsetX = 0, OffsetY = 0;
            std::vector<uint8_t> Coverage;
        };
        static Ref<Font> Create(const std::string &path);
        ~Font();
        Font(const Font &) = delete;
        Font &operator=(const Font &) = delete;
        uint64_t GetIdentity() const { return m_Identity; }
        const std::string &GetPath() const { return m_Path; }
        Metrics GetMetrics() const;
        int FindGlyph(uint32_t codepoint) const;
        // -1 requests the engine's replacement box when the font has no replacement glyph.
        int ResolveGlyph(uint32_t codepoint) const;
        float ScaleForHeight(float height) const;
        int GetAdvance(int glyph) const;
        int GetKerning(int left, int right) const;
        Bitmap Rasterize(int glyph, int pixelHeight) const;

    private:
        Font();
        struct Impl;
        Scope<Impl> m_Impl;
        std::string m_Path;
        uint64_t m_Identity;
    };
}
