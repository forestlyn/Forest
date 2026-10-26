#pragma once
#include "Engine/Core/Core.h"
#include "Engine/pcheader.h"
#include "Engine/Events/Event.h"
namespace Engine::Input
{
    struct ButtonState
    {
        bool Down = false;
        bool JustPressed = false;
        bool JustReleased = false;
    };
    class Input
    {
    private:
        static void ASSERTINPUTVALID(int keycode)
        {
            ENGINE_ASSERT(keycode != -1, "Invalid keycode!");
        }

    public:
        static void OnEvent(Event::Event &e)
        {
            ENGINE_ASSERT(s_Instance, "Input instance not set!");
            s_Instance->OnEventImpl(e);
        }

        static void OnFrameEnd()
        {
            ENGINE_ASSERT(s_Instance, "Input instance not set!");
            s_Instance->OnEndFrameImpl();
        }

        // Checks if the specified key is currently pressed.
        static bool IsKeyPressed(int keycode)
        {
            ENGINE_ASSERT(s_Instance, "Input instance not set!");
            ASSERTINPUTVALID(keycode);
            return s_Instance->IsKeyPressedImpl(keycode);
        }

        // Checks if the specified key was just pressed.
        static bool IsKeyJustPressed(int keycode)
        {
            ENGINE_ASSERT(s_Instance, "Input instance not set!");
            ASSERTINPUTVALID(keycode);

            return s_Instance->IsKeyJustPressedImpl(keycode);
        }

        // Checks if the specified key was just released.
        static bool IsKeyJustReleased(int keycode)
        {
            ENGINE_ASSERT(s_Instance, "Input instance not set!");
            ASSERTINPUTVALID(keycode);

            return s_Instance->IsKeyJustReleasedImpl(keycode);
        }

        // Checks if the specified mouse button is currently pressed.
        static bool IsMouseButtonPressed(int button)
        {
            ENGINE_ASSERT(s_Instance, "Input instance not set!");
            ASSERTINPUTVALID(button);

            return s_Instance->IsMouseButtonPressedImpl(button);
        }

        // Checks if the specified mouse button was just pressed.
        static bool IsMouseButtonJustPressed(int button)
        {
            ENGINE_ASSERT(s_Instance, "Input instance not set!");
            ASSERTINPUTVALID(button);
            return s_Instance->IsMouseButtonJustPressedImpl(button);
        }

        // Checks if the specified mouse button was just released.
        static bool IsMouseButtonJustReleased(int button)
        {
            ENGINE_ASSERT(s_Instance, "Input instance not set!");
            ASSERTINPUTVALID(button);
            return s_Instance->IsMouseButtonJustReleasedImpl(button);
        }

        // Returns the current mouse position as a pair (x, y).
        static std::pair<float, float> GetMousePosition()
        {
            ENGINE_ASSERT(s_Instance, "Input instance not set!");
            return s_Instance->GetMousePositionImpl();
        }
        // Returns the current mouse X position.
        static float GetMouseX()
        {
            ENGINE_ASSERT(s_Instance, "Input instance not set!");
            return s_Instance->GetMouseXImpl();
        }
        // Returns the current mouse Y position.
        static float GetMouseY()
        {
            ENGINE_ASSERT(s_Instance, "Input instance not set!");
            return s_Instance->GetMouseYImpl();
        }

        // Returns the current mouse X scroll offset.
        static float GetMouseScrolledOffsetX()
        {
            ENGINE_ASSERT(s_Instance, "Input instance not set!");
            return s_Instance->GetMouseScrolledOffsetXImpl();
        }

        // Returns the current mouse Y scroll offset.
        static float GetMouseScrolledOffsetY()
        {
            ENGINE_ASSERT(s_Instance, "Input instance not set!");
            return s_Instance->GetMouseScrolledOffsetYImpl();
        }

        // Returns the mouse scroll offset since the last frame.
        static std::pair<float, float> GetMouseScrolledOffset()
        {
            ENGINE_ASSERT(s_Instance, "Input instance not set!");
            return s_Instance->GetMouseScrolledOffsetImpl();
        }

        // Returns the mouse movement delta along the X axis since the last frame.
        static float GetMouseDeltaX()
        {
            ENGINE_ASSERT(s_Instance, "Input instance not set!");
            return s_Instance->GetMouseDeltaXImpl();
        }

        // Returns the mouse movement delta along the Y axis since the last frame.
        static float GetMouseDeltaY()
        {
            ENGINE_ASSERT(s_Instance, "Input instance not set!");
            return s_Instance->GetMouseDeltaYImpl();
        }

        // Returns the mouse movement delta since the last frame.
        static std::pair<float, float> GetMouseDelta()
        {
            ENGINE_ASSERT(s_Instance, "Input instance not set!");
            return s_Instance->GetMouseDeltaImpl();
        }

    private:
        Input();

        void OnEventImpl(Event::Event &e);
        void OnEndFrameImpl();

        bool IsKeyPressedImpl(int keycode);
        bool IsKeyJustPressedImpl(int keycode);
        bool IsKeyJustReleasedImpl(int keycode);
        bool IsMouseButtonPressedImpl(int button);
        bool IsMouseButtonJustPressedImpl(int button);
        bool IsMouseButtonJustReleasedImpl(int button);

        std::pair<float, float> GetMouseScrolledOffsetImpl();
        float GetMouseScrolledOffsetXImpl();
        float GetMouseScrolledOffsetYImpl();

        std::pair<float, float> GetMouseDeltaImpl();
        float GetMouseDeltaXImpl();
        float GetMouseDeltaYImpl();

        std::pair<float, float> GetMousePositionImpl();
        float GetMouseXImpl();
        float GetMouseYImpl();

    private:
        static Input *s_Instance;
        std::unordered_map<int, ButtonState> m_KeyMouseButtonStates;
        bool hasInitMouse = false;
        float m_MouseX, m_MouseY;
        // Mouse movement delta since the last frame.
        float m_MouseDeltaX, m_MouseDeltaY;
        // Mouse scroll offset since the last frame.
        float m_MouseScrolledX, m_MouseScrolledY;
    };
}