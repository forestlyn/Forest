#include "Engine/Input/Input.h"
namespace Engine
{
    static bool IsKeyPressed(int keycode)
    {
        return Input::Input::IsKeyPressed(keycode);
    }
}