#include "PointerInputModule.h"
#include "UIRaycaster.h"
#include "UILayout.h"
#include "DispatchEvent.h"
#include "Engine/Scene/Scene.h"
#include <cmath>

namespace Engine::UI
{
    namespace
    {
        bool Finite(glm::vec2 value) { return std::isfinite(value.x) && std::isfinite(value.y); }
        template <typename T>
        bool Target(const T *graphic)
        {
            return graphic && graphic->IsEnabled() && !graphic->IsRemove() && graphic->RaycastTarget;
        }

        bool Eligible(const Scene &scene, const Layout &layout, UUID id)
        {
            if (uint64_t(id) == 0)
                return false;
            const auto entity = scene.FindEntityHandle(id);
            if (entity == entt::null || scene.IsPendingDestruction(id))
                return false;
            const auto &registry = scene.GetRegistry();
            if (!Target(registry.try_get<UIImageComponent>(entity)) &&
                !Target(registry.try_get<UITextComponent>(entity)))
                return false;
            for (const auto &rect : layout.Rects)
                if (rect.EntityID == id)
                    return rect.Enabled && Finite(rect.Min) && Finite(rect.Size) &&
                           Finite(rect.Min + rect.Size) && rect.Size.x > 0 && rect.Size.y > 0 &&
                           std::isfinite(rect.CanvasScale) && rect.CanvasScale > 0;
            return false;
        }

        void Send(Scene &scene, UUID target, PointerEventType type, glm::vec2 position)
        {
            if (uint64_t(target) == 0 || scene.FindEntityHandle(target) == entt::null ||
                scene.IsPendingDestruction(target))
                return;
            PointerEventData event;
            event.target = target;
            event.Type = type;
            event.Position = position;
            DispatchEvent(scene, event);
        }
    }

    void PointerInputModule::Reset()
    {
        m_PointerModel = PointerModel{};
    }

    void PointerInputModule::Cancel(Scene &scene)
    {
        const auto old = m_PointerModel;
        Reset();
        Send(scene, old.PressTarget, PointerEventType::Cancel, old.Position);
        Send(scene, old.HoverTarget, PointerEventType::Exit, old.Position);
    }

    void PointerInputModule::Process(Scene &scene, const Layout &layout, glm::vec2 viewportPixels,
                                     const PointerFrameInput *input)
    {
        auto &pointer = m_PointerModel;
        if (Finite(input->Position))
            pointer.Position = input->Position;
        if (!input->Active || !Finite(input->Position) || !Finite(viewportPixels) ||
            viewportPixels.x <= 0 || viewportPixels.y <= 0)
        {
            Cancel(scene);
            return;
        }
        auto cancelPress = [&]()
        {
            const UUID old = pointer.PressTarget;
            pointer.PressTarget = UUID{0};
            pointer.EligibleForClick = false;
            Send(scene, old, PointerEventType::Cancel, input->Position);
        };
        if (uint64_t(pointer.PressTarget) != 0 && !Eligible(scene, layout, pointer.PressTarget))
            cancelPress();

        const auto hit = Raycast(scene, layout, viewportPixels, input->Position);
        UUID current = hit ? hit->EntityID : UUID{0};
        if (pointer.HoverTarget != current)
        {
            const UUID old = pointer.HoverTarget;
            pointer.HoverTarget = UUID{0};
            Send(scene, old, PointerEventType::Exit, input->Position);
            if (Eligible(scene, layout, current))
            {
                pointer.HoverTarget = current;
                Send(scene, current, PointerEventType::Enter, input->Position);
            }
        }
        if (!Eligible(scene, layout, current))
            current = UUID{0};

        if (input->JustPressed)
        {
            if (uint64_t(pointer.PressTarget) != 0)
                cancelPress();
            // Cancellation/hover callbacks may have removed the new target.
            if (Eligible(scene, layout, current))
            {
                pointer.PressTarget = current;
                pointer.EligibleForClick = true;
                Send(scene, current, PointerEventType::Down, input->Position);
            }
        }
        if (uint64_t(pointer.PressTarget) != 0 && !Eligible(scene, layout, pointer.PressTarget))
            cancelPress();
        if (input->JustReleased)
        {
            const UUID pressed = pointer.PressTarget;
            const bool click = pointer.EligibleForClick && pressed == current;
            pointer.PressTarget = UUID{0};
            pointer.EligibleForClick = false;
            Send(scene, pressed, PointerEventType::Up, input->Position);
            if (click && pointer.HoverTarget == pressed && Eligible(scene, layout, pressed))
                Send(scene, pressed, PointerEventType::Click, input->Position);
        }
    }
}
