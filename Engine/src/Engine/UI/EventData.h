#pragma once
#include "Engine/Core/UUID.h"
#include <glm/vec2.hpp>

namespace Engine::UI
{
    enum class PointerEventType { Enter, Exit, Down, Up, Click, Cancel };

    struct BaseEventData
    {
        UUID target{0};
    };

    struct PointerEventData : BaseEventData
    {
        PointerEventType Type = PointerEventType::Enter;
        glm::vec2 Position{0.0f};
    };
}
