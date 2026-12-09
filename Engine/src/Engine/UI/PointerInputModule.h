#pragma once
#include "PointerModel.h"
namespace Engine
{
    class Scene;
}
namespace Engine::UI
{
    struct Layout;
    struct PointerFrameInput
    {
        glm::vec2 Position{0.0f};
        bool JustPressed = false;
        bool JustReleased = false;
        bool Active = true;
    };

    // One mouse in one Scene. Reset before reusing in another Scene.
    class PointerInputModule
    {
    public:
        void Process(Scene &scene, const Layout &layout, glm::vec2 viewportPixels, const PointerFrameInput *input);
        void Cancel(Scene &scene);
        void Reset();
        const PointerModel &GetPointer() const { return m_PointerModel; }

    private:
        PointerModel m_PointerModel;
    };
}
