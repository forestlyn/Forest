#pragma once
#include "Input.h"
#include "KeyCode.h"
#include "Engine/Events/KeyEvent.h"
#include "Engine/Events/MouseEvent.h"
namespace Engine::Input
{
    Input *Input::s_Instance = new Input();
    Input::Input()
    {
        for (int i = -1; i <= FOREST_KEY_LAST; i++)
        {
            m_KeyMouseButtonStates[i] = ButtonState();
        }
        hasInitMouse = false;
        m_MouseX = 0.0f;
        m_MouseY = 0.0f;
        m_MouseDeltaX = 0.0f;
        m_MouseDeltaY = 0.0f;
        m_MouseScrolledX = 0.0f;
        m_MouseScrolledY = 0.0f;
    }

    void Input::OnEventImpl(Event::Event &e)
    {
        if (!e.IsInCategory(Event::EventCategory::EventCategoryInput))
            return;

        switch (e.GetEventType())
        {
        case Event::EventType::KeyPressed:
            if (!static_cast<Event::KeyPressedEvent &>(e).IsRepeat())
            {
                m_KeyMouseButtonStates[static_cast<Event::KeyEvent &>(e).GetKeyCode()].JustPressed = true;
            }
            m_KeyMouseButtonStates[static_cast<Event::KeyEvent &>(e).GetKeyCode()].Down = true;
            break;
        case Event::EventType::KeyReleased:
            m_KeyMouseButtonStates[static_cast<Event::KeyEvent &>(e).GetKeyCode()].Down = false;
            m_KeyMouseButtonStates[static_cast<Event::KeyEvent &>(e).GetKeyCode()].JustReleased = true;
            break;
        case Event::EventType::MouseButtonPressed:
            m_KeyMouseButtonStates[static_cast<Event::MouseButtonPressedEvent &>(e).GetMouseButton()].Down = true;
            m_KeyMouseButtonStates[static_cast<Event::MouseButtonPressedEvent &>(e).GetMouseButton()].JustPressed = true;
            break;
        case Event::EventType::MouseButtonReleased:
            m_KeyMouseButtonStates[static_cast<Event::MouseButtonReleasedEvent &>(e).GetMouseButton()].Down = false;
            m_KeyMouseButtonStates[static_cast<Event::MouseButtonReleasedEvent &>(e).GetMouseButton()].JustReleased = true;
            break;
        case Event::EventType::MouseMoved:
            if (hasInitMouse)
            {
                m_MouseDeltaX += static_cast<Event::MouseMovedEvent &>(e).GetX() - m_MouseX;
                m_MouseDeltaY += static_cast<Event::MouseMovedEvent &>(e).GetY() - m_MouseY;
            }
            m_MouseX = static_cast<Event::MouseMovedEvent &>(e).GetX();
            m_MouseY = static_cast<Event::MouseMovedEvent &>(e).GetY();
            hasInitMouse = true;
            break;
        case Event::EventType::MouseScrolled:
            m_MouseScrolledX += static_cast<Event::MouseScrolledEvent &>(e).GetXOffset();
            m_MouseScrolledY += static_cast<Event::MouseScrolledEvent &>(e).GetYOffset();
            break;

        default:
            break;
        }
    }

    void Input::OnEndFrameImpl()
    {
        for (int i = -1; i <= FOREST_KEY_LAST; i++)
        {
            m_KeyMouseButtonStates[i].JustPressed = false;
            m_KeyMouseButtonStates[i].JustReleased = false;
        }
        m_MouseDeltaX = 0.0f;
        m_MouseDeltaY = 0.0f;
        m_MouseScrolledX = 0.0f;
        m_MouseScrolledY = 0.0f;
    }

    bool Input::IsKeyPressedImpl(int keycode)
    {
        return m_KeyMouseButtonStates[keycode].Down;
    }

    bool Input::IsKeyJustPressedImpl(int keycode)
    {
        return m_KeyMouseButtonStates[keycode].JustPressed;
    }

    bool Input::IsKeyJustReleasedImpl(int keycode)
    {
        return m_KeyMouseButtonStates[keycode].JustReleased;
    }

    bool Input::IsMouseButtonPressedImpl(int button)
    {
        return m_KeyMouseButtonStates[button].Down;
    }

    bool Input::IsMouseButtonJustPressedImpl(int button)
    {
        return m_KeyMouseButtonStates[button].JustPressed;
    }

    bool Input::IsMouseButtonJustReleasedImpl(int button)
    {
        return m_KeyMouseButtonStates[button].JustReleased;
    }

    std::pair<float, float> Input::GetMouseScrolledOffsetImpl()
    {
        return {m_MouseScrolledX, m_MouseScrolledY};
    }

    float Input::GetMouseScrolledOffsetXImpl()
    {
        return m_MouseScrolledX;
    }

    float Input::GetMouseScrolledOffsetYImpl()
    {
        return m_MouseScrolledY;
    }

    std::pair<float, float> Input::GetMousePositionImpl()
    {
        return {m_MouseX, m_MouseY};
    }

    float Input::GetMouseXImpl()
    {
        return m_MouseX;
    }

    float Input::GetMouseYImpl()
    {
        return m_MouseY;
    }

    std::pair<float, float> Input::GetMouseDeltaImpl()
    {
        return {m_MouseDeltaX, m_MouseDeltaY};
    }

    float Input::GetMouseDeltaXImpl()
    {
        return m_MouseDeltaX;
    }

    float Input::GetMouseDeltaYImpl()
    {
        return m_MouseDeltaY;
    }

}