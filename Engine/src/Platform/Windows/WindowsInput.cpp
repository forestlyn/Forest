// #include "WindowsInput.h"
// #include <glfw/glfw3.h>
// #include "Engine/Core/Application.h"

// #ifdef FOREST_PLATFORM_WINDOWS
// namespace Engine::Core
// {
//     Input *Input::s_Instance = new Platform::Windows::WindowsInput();
// }
// #endif

// namespace Engine::Platform::Windows
// {
//     void WindowsInput::OnEndFrame()
//     {
//     }

//     bool WindowsInput::IsKeyPressedImpl(int keycode)
//     {
//         GLFWwindow *window = static_cast<GLFWwindow *>(Engine::Core::Application::Get().GetWindow().GetNativeWindow());
//         int state = glfwGetKey(window, keycode);
//         return state == GLFW_PRESS;
//     }

//     bool WindowsInput::IsKeyJustPressedImpl(int keycode)
//     {
//         GLFWwindow *window = static_cast<GLFWwindow *>(Engine::Core::Application::Get().GetWindow().GetNativeWindow());
//         int state = glfwGetKey(window, keycode);
//         return state == GLFW_PRESS; // You might want to implement a proper "just pressed" check using your input system's state tracking.
//     }

//     bool WindowsInput::IsMouseButtonPressedImpl(int button)
//     {
//         GLFWwindow *window = static_cast<GLFWwindow *>(Engine::Core::Application::Get().GetWindow().GetNativeWindow());
//         int state = glfwGetMouseButton(window, button);
//         return state == GLFW_PRESS;
//     }

//     std::pair<float, float> WindowsInput::GetMousePositionImpl()
//     {
//         GLFWwindow *window = static_cast<GLFWwindow *>(Engine::Core::Application::Get().GetWindow().GetNativeWindow());
//         double xpos, ypos;
//         glfwGetCursorPos(window, &xpos, &ypos);
//         return {static_cast<float>(xpos), static_cast<float>(ypos)};
//     }

//     float WindowsInput::GetMouseXImpl()
//     {
//         return GetMousePositionImpl().first;
//     }

//     float WindowsInput::GetMouseYImpl()
//     {
//         return GetMousePositionImpl().second;
//     }
// }