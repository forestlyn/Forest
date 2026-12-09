#include "UIEventSystem.h"
namespace Engine::UI
{

    void UIEventSystem::Update(Engine::Scene &scene, const Engine::UI::Layout &layout, glm::vec2 viewportPixels, const Engine::UI::PointerFrameInput *input)
    {
        if (input)
            m_InputModule.Process(scene, layout, viewportPixels, input);
    }
}