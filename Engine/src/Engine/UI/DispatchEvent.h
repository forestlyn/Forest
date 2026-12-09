#pragma once
#include "EventData.h"
namespace Engine { class Scene; }
namespace Engine::UI
{
    void DispatchEvent(Scene &scene, const PointerEventData &event);
}
