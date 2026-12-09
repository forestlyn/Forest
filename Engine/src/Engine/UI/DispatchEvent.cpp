#include "DispatchEvent.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Core/Log.h"

namespace Engine::UI
{
    void Log(const PointerEventData &event)
    {
        const char *name = "Unknown";
        switch (event.Type)
        {
        case PointerEventType::Enter:
            name = "Enter";
            break;
        case PointerEventType::Exit:
            name = "Exit";
            break;
        case PointerEventType::Down:
            name = "Down";
            break;
        case PointerEventType::Up:
            name = "Up";
            break;
        case PointerEventType::Click:
            name = "Click";
            break;
        case PointerEventType::Cancel:
            name = "Cancel";
            break;
        }
        ENGINE_INFO("UI {} -> {}", name, uint64_t(event.target));
    }

    void DispatchEvent(Scene &scene, const PointerEventData &event)
    {
        if (scene.FindEntityHandle(event.target) == entt::null || scene.IsPendingDestruction(event.target))
            return;

        Log(event);
    }

}
