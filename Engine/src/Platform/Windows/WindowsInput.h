// #pragma once
// #include "Engine/Core/Input.h"

// namespace Engine::Platform::Windows
// {
//     class WindowsInput : public Engine::Core::Input
//     {
//     protected:
//         void OnEndFrame() override;

//         bool IsKeyPressedImpl(int keycode) override;
//         bool IsKeyJustPressedImpl(int keycode) override;
//         bool IsKeyJustReleasedImpl(int keycode) override;
//         bool IsMouseButtonPressedImpl(int button) override;
//         bool IsMouseButtonJustPressedImpl(int button) override;
//         bool IsMouseButtonJustReleasedImpl(int button) override;
//         std::pair<float, float> GetMousePositionImpl() override;
//         float GetMouseXImpl() override;
//         float GetMouseYImpl() override;

//     private:
//     };
// }