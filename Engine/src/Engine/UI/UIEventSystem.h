#pragma once
#include "PointerInputModule.h"
namespace Engine::UI
{
    class UIEventSystem
    {
    public:
        UIEventSystem() = default;
        void Cancel(Scene &scene) { m_InputModule.Cancel(scene); }

        void Update(Engine::Scene &scene, const Engine::UI::Layout &layout, glm::vec2 viewportPixels, const Engine::UI::PointerFrameInput *input);

    private:
        PointerInputModule m_InputModule;
    };
}
