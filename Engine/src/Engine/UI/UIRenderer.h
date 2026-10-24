#pragma once
#include "UILayout.h"
#include "UIGlyphCache.h"

namespace Engine::UI
{
    // Called on the logic thread. All GPU work is submitted through Renderer2D/RenderCommand.
    void Render(entt::registry &registry, const Layout &layout, glm::vec2 viewportPixels);
    void ShutdownRenderer();
    UIGlyphCache::Statistics GetGlyphStatistics();
}
