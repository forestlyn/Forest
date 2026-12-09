#pragma once
#include "glm/vec2.hpp"
#include "Engine/Core/UUID.h"
namespace Engine::UI
{
    struct PointerModel
    {
        glm::vec2 Position{0.0f};
        UUID HoverTarget{0};
        UUID PressTarget{0};
        bool EligibleForClick = false;
    };
}