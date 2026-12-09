#include "Scene.h"
namespace Engine
{
    void Scene::HandleUIEvent(const Engine::UI::Layout &layout, glm::vec2 viewportPixels, const UI::PointerFrameInput *input)
    {
        m_EventSystem.Update(*this, layout, viewportPixels, input);
    }

    void Scene::CancelUIInput()
    {
        m_EventSystem.Cancel(*this);
    }
}
