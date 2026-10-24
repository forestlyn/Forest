#pragma once
#include "BaseComponent.h"
#include "Engine/Resource/ResourceRef.h"
#include "Engine/Resource/Font.h"

namespace Engine
{
    enum class TextHorizontalAlignment { Left, Center, Right };
    enum class TextVerticalAlignment { Top, Middle, Bottom };

    struct UITextComponent : BaseComponent
    {
        std::string Text = "Text";
        ResourceRef<Font> FontRef;
        float FontSize = 32.0f;
        glm::vec4 Color{1.0f};
        TextHorizontalAlignment HorizontalAlignment = TextHorizontalAlignment::Left;
        TextVerticalAlignment VerticalAlignment = TextVerticalAlignment::Top;
        bool RaycastTarget = false;
    };

    REFLECT_ENUM_BEGIN(TextHorizontalAlignment)
    REFLECT_ENUM_VALUE(Left)
    REFLECT_ENUM_VALUE(Center)
    REFLECT_ENUM_VALUE(Right)
    REFLECT_ENUM_END(TextHorizontalAlignment)
    REFLECT_ENUM_BEGIN(TextVerticalAlignment)
    REFLECT_ENUM_VALUE(Top)
    REFLECT_ENUM_VALUE(Middle)
    REFLECT_ENUM_VALUE(Bottom)
    REFLECT_ENUM_END(TextVerticalAlignment)

    REFLECT_COMPONENT_BEGIN(UITextComponent)
    REFLECT_FIELD(Text).UIKIND(UIKind::UITYPE_MultilineText);
    REFLECT_FIELD(FontRef).Category(FieldCategory::AssetReference).UIKIND(UIKind::UITYPE_Font);
    REFLECT_FIELD(FontSize).UIRANGE(1.0f, 256.0f, 1.0f);
    REFLECT_FIELD(Color).UIKIND(UIKind::UITYPE_Color);
    REFLECT_FIELD(HorizontalAlignment);
    REFLECT_FIELD(VerticalAlignment);
    REFLECT_FIELD(RaycastTarget);
    REFLECT_COMPONENT_END(UITextComponent)
}
