#pragma once
#include "Engine/Core/UUID.h"
#include <glm/glm.hpp>
#include <optional>
#include <vector>

namespace Engine
{
    class Scene;
}
namespace Engine::UI
{
    struct Layout;
    struct RaycastResult
    {
        UUID EntityID{0};
        UUID CanvasID{0};
    };

    // Main-thread, read-only queries. Layout must belong to scene and viewportPixels,
    // with unique entity IDs as guaranteed by CalculateLayout.
    // Recalculate layout after geometry, hierarchy, enable-state or viewport changes.
    // screenPosition is viewport-relative pixels, origin top-left (no OpenGL Y flip).
    std::optional<RaycastResult> Raycast(const Scene &scene, const Layout &layout, glm::vec2 viewportPixels, glm::vec2 screenPosition);

    // Topmost first; candidates only, not event propagation. No input is consumed.
    std::vector<RaycastResult> RaycastAll(const Scene &scene, const Layout &layout, glm::vec2 viewportPixels, glm::vec2 screenPosition);

}
