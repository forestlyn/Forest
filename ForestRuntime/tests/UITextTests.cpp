#include "Engine/Core/Log.h"
#include "Engine/UI/UITextLayout.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Entity.h"
#include "Engine/Serialization/SceneSerialize.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>
#include <stdexcept>

using namespace Engine;
namespace
{
    void Check(bool value, const char *message) { if (!value) throw std::runtime_error(message); }
    bool Near(float a, float b) { return std::abs(a - b) < 0.002f; }
}

int main(int argc, char **argv)
{
    Core::Log::Init();
    try
    {
        Check(argc == 3, "usage: UITextTests <font> <output-dir>");
        auto font = Font::Create(argv[1]);
        Check(bool(font), "load bundled Chinese font without a renderer");
        Check(font->FindGlyph(0x68ee) != 0 && font->FindGlyph(0x6797) != 0, "font contains Chinese title");
        Check(font->FindGlyph(0x110000) == 0 && font->FindGlyph(0xd800) == 0, "reject invalid scalar");
        auto bitmap = font->Rasterize(font->ResolveGlyph(0x68ee), 48);
        Check(bitmap.Width > 0 && bitmap.Height > 0 && bitmap.OffsetY < 0, "Chinese glyph bitmap and baseline bearing");
        Check(std::any_of(bitmap.Coverage.begin(), bitmap.Coverage.end(), [](auto v) { return v > 0; }), "Chinese coverage nonempty");
        Check(font->Rasterize(font->ResolveGlyph(' '), 48).Coverage.empty(), "space has no bitmap");
        Check(!font->Rasterize(-1, 48).Coverage.empty(), "engine replacement box");
        Check(font->ResolveGlyph(0x10ffff) != 0, "missing character resolves to replacement");
        Check(!Font::Create("missing-font-file.otf"), "missing font is recoverable");

        Check(UI::DecodeUTF8("A\xE6\xA3\xAE\xF0\x9F\x98\x80") == std::vector<uint32_t>({65, 0x68ee, 0x1f600}), "UTF8 scalar decoding");
        for (const std::string bad : {"\xC0\xAF", "\xE0\x80\x80", "\xED\xA0\x80", "\xF4\x90\x80\x80", "\xE6\xA3", "\x80", "\xF5\x80\x80\x80"})
        {
            const auto decoded = UI::DecodeUTF8(bad);
            Check(!decoded.empty() && decoded.size() <= bad.size(), "invalid UTF8 makes bounded progress");
            Check(std::all_of(decoded.begin(), decoded.end(), [](auto c) { return c == 0xfffd; }), "invalid UTF8 replaced");
        }
        UITextComponent text;
        text.Text = "森林 ABC 123";
        auto basic = UI::LayoutText(*font, text, {300, 150});
        Check(basic.Valid && basic.Glyphs.size() == 10 && Near(basic.Size.y, 32), "mixed logical layout");
        auto metrics = font->GetMetrics();
        Check(Near(basic.Glyphs.front().Pen.y, metrics.Ascent * font->ScaleForHeight(32)), "baseline uses ascent");
        for (int h = 0; h < 3; ++h) for (int v = 0; v < 3; ++v)
        {
            text.HorizontalAlignment = static_cast<TextHorizontalAlignment>(h);
            text.VerticalAlignment = static_cast<TextVerticalAlignment>(v);
            const auto aligned = UI::LayoutText(*font, text, {300, 150});
            Check(Near(aligned.Glyphs[0].Pen.x, (300 - basic.Size.x) * h * 0.5f), "horizontal alignment");
            Check(Near(aligned.Glyphs[0].Pen.y - basic.Glyphs[0].Pen.y, (150 - basic.Size.y) * v * 0.5f), "vertical alignment");
        }
        text.HorizontalAlignment = TextHorizontalAlignment::Left;
        text.VerticalAlignment = TextVerticalAlignment::Top;
        text.Text = "A\r\n\nB\r";
        auto lines = UI::LayoutText(*font, text, {100, 100});
        Check(lines.LineWidths.size() == 4 && lines.Glyphs.size() == 2, "CRLF, empty and trailing lines");
        text.Text = "A\tB";
        Check(UI::LayoutText(*font, text, {100, 100}).Glyphs.size() == 6, "tab expands to four spaces");
        text.Text = std::string("A\0B", 3);
        Check(UI::LayoutText(*font, text, {100, 100}).Glyphs.size() == 2, "embedded NUL does not truncate text");
        text.Text.clear();
        Check(UI::LayoutText(*font, text, {100, 100}).Size == glm::vec2(0), "empty text has no line");
        text.FontSize = std::numeric_limits<float>::quiet_NaN();
        Check(!UI::LayoutText(*font, text, {100, 100}).Valid, "nonfinite font size rejected");
        Check(UI::RasterHeight(32, 1) == 32 && UI::RasterHeight(32, 1.01f) == 36 && UI::RasterHeight(256, 10) == 512 && UI::RasterHeight(32, 0) == 0, "raster bucket and limit");

        auto scene = CreateRef<Scene>();
        auto canvas = scene->CreateCanvas();
        auto entity = scene->CreateUIEntity(canvas, "Chinese title");
        auto &component = entity.AddComponent<UITextComponent>();
        component.Text = "森林引擎\nForest Engine";
        for (int i = 0; i < 100; ++i) component.Text += "\n中文长文本";
        component.FontRef.SetPath("Fonts/NotoSansCJKsc-Regular.otf");
        component.HorizontalAlignment = TextHorizontalAlignment::Center;
        component.VerticalAlignment = TextVerticalAlignment::Middle;
        Check(!entity.CanRemoveComponent<RectTransformComponent>(), "text requires rect");
        Check(!scene->CreateEntity().CanAddComponent<UITextComponent>(), "world entity rejects text");
        auto clone = scene->DuplicateSubtree(entity);
        Check(clone.GetComponent<UITextComponent>().Text == component.Text && !clone.HasComponent<TransformComponent>(), "copy text without world transform");
        auto copied = Scene::Copy(scene);
        Check(copied->GetEntityByUUID(entity.GetUUID()).GetComponent<UITextComponent>().Text == component.Text, "scene copy text");
        std::filesystem::create_directories(argv[2]);
        const auto file = (std::filesystem::path(argv[2]) / "text.scene").string();
        Serialization::SceneSerialize(scene).Serialize(file);
        auto loaded = CreateRef<Scene>();
        Check(Serialization::SceneSerialize(loaded).Deserialize(file), "text scene roundtrip");
        auto &restored = loaded->GetEntityByUUID(entity.GetUUID()).GetComponent<UITextComponent>();
        Check(restored.Text == component.Text && restored.FontRef.path == component.FontRef.path && !restored.FontRef.instance &&
              restored.HorizontalAlignment == component.HorizontalAlignment && restored.VerticalAlignment == component.VerticalAlignment && !restored.RaycastTarget, "text fields and transient font roundtrip");
        ENGINE_INFO("PASS: font loading, Chinese rasterization, UTF8, layout, alignment, dependencies and persistence");
        return 0;
    }
    catch (const std::exception &error) { ENGINE_ERROR("FAIL: {}", error.what()); return 1; }
}
