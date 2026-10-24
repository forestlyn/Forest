#pragma once
#include "Engine/Scene/Components/UITextComponent.h"
#include <string_view>
#include <vector>

namespace Engine::UI
{
    struct TextGlyph
    {
        int Index;
        glm::vec2 Pen; // Logical coordinates relative to the rect, Y is the baseline.
    };
    struct TextLayout
    {
        glm::vec2 Size{0};
        std::vector<float> LineWidths;
        std::vector<TextGlyph> Glyphs;
        bool Valid = true;
    };
    std::vector<uint32_t> DecodeUTF8(std::string_view text);
    TextLayout LayoutText(const Font &font, const UITextComponent &text, glm::vec2 rectSize);
    int RasterHeight(float fontSize, float canvasScale);
}
