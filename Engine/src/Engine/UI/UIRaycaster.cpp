#include "UIRaycaster.h"
#include "UILayout.h"
#include "Engine/Scene/Scene.h"
#include <cmath>

namespace Engine::UI
{
    namespace
    {
        bool Finite(glm::vec2 v) { return std::isfinite(v.x) && std::isfinite(v.y); }
        template <typename T> bool Target(const T *g)
        { return g && g->IsEnabled() && !g->IsRemove() && g->RaycastTarget; }

        template <typename Visitor>
        void VisitHits(const Scene &scene, const Layout &layout, glm::vec2 viewport, glm::vec2 position, Visitor visitor)
        {
            if (!Finite(viewport) || !Finite(position) || viewport.x <= 0 || viewport.y <= 0 ||
                position.x < 0 || position.y < 0 || position.x >= viewport.x || position.y >= viewport.y) return;
            const auto &registry = scene.GetRegistry();
            for (auto it = layout.Rects.rbegin(); it != layout.Rects.rend(); ++it)
            {
                const auto &rect = *it;
                if (!rect.Enabled || !Finite(rect.Min) || !Finite(rect.Size) ||
                    rect.Size.x <= 0 || rect.Size.y <= 0 || !std::isfinite(rect.CanvasScale) || rect.CanvasScale <= 0) continue;
                const glm::vec2 point = position / rect.CanvasScale;
                const glm::vec2 end = rect.Min + rect.Size;
                if (!Finite(point) || !Finite(end) || point.x < rect.Min.x || point.y < rect.Min.y ||
                    point.x >= end.x || point.y >= end.y) continue;
                const auto entity = scene.FindEntityHandle(rect.EntityID);
                if (entity == entt::null || scene.IsPendingDestruction(rect.EntityID)) continue;
                if (!Target(registry.try_get<UIImageComponent>(entity)) &&
                    !Target(registry.try_get<UITextComponent>(entity))) continue;
                if (!visitor(RaycastResult{rect.EntityID, rect.CanvasID})) return;
            }
        }
    }
    std::optional<RaycastResult> Raycast(const Scene &scene, const Layout &layout, glm::vec2 viewportPixels, glm::vec2 screenPosition)
    {
        std::optional<RaycastResult> result;
        VisitHits(scene, layout, viewportPixels, screenPosition, [&](RaycastResult hit) { result = hit; return false; });
        return result;
    }
    std::vector<RaycastResult> RaycastAll(const Scene &scene, const Layout &layout, glm::vec2 viewportPixels, glm::vec2 screenPosition)
    {
        std::vector<RaycastResult> result;
        VisitHits(scene, layout, viewportPixels, screenPosition, [&](RaycastResult hit) { result.push_back(hit); return true; });
        return result;
    }
}
