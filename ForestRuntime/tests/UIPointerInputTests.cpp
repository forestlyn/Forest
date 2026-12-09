#include "Engine/UI/PointerInputModule.h"
#include "Engine/UI/DispatchEvent.h"
#include "Engine/UI/UILayout.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Entity.h"
#include "Engine/Core/Log.h"
#include <functional>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <iostream>

using namespace Engine;
using namespace Engine::UI;
namespace
{
    std::vector<PointerEventData> events;
    std::function<void(Scene &, const PointerEventData &)> callback;
    void Check(bool value, const char *message)
    { if (!value) throw std::runtime_error(message); }
    using T = PointerEventType;
    void Expect(std::initializer_list<std::pair<T, UUID>> expected)
    {
        Check(events.size() == expected.size(), "event count");
        size_t i = 0;
        for (const auto &[type, id] : expected)
        {
            Check(events[i].Type == type && events[i].target == id, "event order/target");
            Check(std::isfinite(events[i].Position.x), "finite event position");
            ++i;
        }
        events.clear();
    }
    struct Fixture
    {
        Scene scene;
        PointerInputModule module;
        Entity canvas, a, b;
        Layout layout;
        Fixture()
        {
            events.clear(); callback = {};
            canvas = scene.CreateCanvas();
            canvas.GetComponent<CanvasComponent>().ScaleMode = CanvasScaleMode::ConstantPixelSize;
            a = Make({10,10}); b = Make({200,10});
            Rebuild();
        }
        Entity Make(glm::vec2 position)
        {
            auto e = scene.CreateUIEntity(canvas);
            auto &r = e.GetComponent<RectTransformComponent>();
            r.AnchorMin = r.AnchorMax = r.Pivot = {0,0};
            r.AnchoredPosition = position; r.SizeDelta = {100,100};
            e.AddComponent<UIImageComponent>();
            return e;
        }
        void Rebuild() { layout = CalculateLayout(scene.GetRegistry(), {800,600}); }
        void Frame(glm::vec2 p = {20,20}, bool down = false, bool up = false, bool active = true,
                   glm::vec2 viewport = {800,600})
        {
            const PointerFrameInput input{p, down, up, active};
            module.Process(scene, layout, viewport, &input);
        }
        void ClearPress()
        {
            Check(uint64_t(module.GetPointer().PressTarget) == 0 && !module.GetPointer().EligibleForClick,
                  "press cleared");
        }
    };
    void HoverAndClick()
    {
        Fixture f; auto a = f.a.GetUUID(), b = f.b.GetUUID();
        f.Frame(); Expect({{T::Enter,a}});
        f.Frame(); Expect({});
        f.Frame({220,20}); Expect({{T::Exit,a},{T::Enter,b}});
        f.Frame({-1,20}); Expect({{T::Exit,b}});
        f.Frame({20,20},true); Expect({{T::Enter,a},{T::Down,a}});
        Check(f.module.GetPointer().EligibleForClick, "press eligible");
        f.Frame({220,20},false,true); Expect({{T::Exit,a},{T::Enter,b},{T::Up,a}}); f.ClearPress();
        f.Frame({500,400},true); Expect({{T::Exit,b}});
        f.Frame({20,20},false,true); Expect({{T::Enter,a}}); f.ClearPress();
        f.Frame({20,20},true,true); Expect({{T::Down,a},{T::Up,a},{T::Click,a}}); f.ClearPress();
        f.Frame({20,20},true); Expect({{T::Down,a}});
        f.Frame({-1,20}); Expect({{T::Exit,a}});
        f.Frame({20,20},false,true); Expect({{T::Enter,a},{T::Up,a},{T::Click,a}});
        f.Frame({20,20},true); Expect({{T::Down,a}});
        f.Frame({-1,20},false,true); Expect({{T::Exit,a},{T::Up,a}}); f.ClearPress();
        f.Frame({20,20},true); Expect({{T::Enter,a},{T::Down,a}});
        f.Frame({20,20},true); Expect({{T::Cancel,a},{T::Down,a}});
        f.module.Cancel(f.scene); Expect({{T::Cancel,a},{T::Exit,a}}); f.ClearPress();
        f.Frame(); Expect({{T::Enter,a}});
        f.module.Reset(); Expect({});
        Check(uint64_t(f.module.GetPointer().HoverTarget) == 0, "reset hover");
    }
    void LayoutAndLifetime()
    {
        {
            Fixture f; auto a = f.a.GetUUID(), b = f.b.GetUUID();
            f.Frame({20,20},true); Expect({{T::Enter,a},{T::Down,a}});
            f.b.GetComponent<RectTransformComponent>().AnchoredPosition = {10,10};
            f.scene.SetSiblingOrder(f.b, 10); f.Rebuild();
            f.Frame(); Expect({{T::Exit,a},{T::Enter,b}});
            Check(f.module.GetPointer().PressTarget == a, "occlusion preserves press");
            f.Frame({20,20},false,true); Expect({{T::Up,a}}); f.ClearPress();
        }
        Fixture f; auto a = f.a.GetUUID();
        f.Frame({20,20},true); Expect({{T::Enter,a},{T::Down,a}});
        f.a.GetComponent<RectTransformComponent>().AnchoredPosition = {400,300}; f.Rebuild();
        f.Frame(); Expect({{T::Exit,a}});
        f.Frame({410,310},false,true); Expect({{T::Enter,a},{T::Up,a},{T::Click,a}});
        f.Frame({410,310},true); Expect({{T::Down,a}});
        f.a.GetComponent<UIImageComponent>().SetEnabled(false);
        f.Frame({410,310},false,true); Expect({{T::Cancel,a},{T::Exit,a}}); f.ClearPress();
        f.a.GetComponent<UIImageComponent>().SetEnabled(true);
        f.Frame({410,310},true); Expect({{T::Enter,a},{T::Down,a}});
        f.scene.DestroyEntity(f.a);
        f.Frame({410,310},false,true); Expect({}); f.ClearPress();
        f.scene.FlushPendingEntityDestruction();
        f.Frame({410,310},false,true); Expect({});

        Fixture g; a = g.a.GetUUID();
        g.Frame({20,20},true); Expect({{T::Enter,a},{T::Down,a}});
        g.scene.DestroyEntity(g.a); g.scene.FlushPendingEntityDestruction();
        g.Frame(); Expect({}); g.ClearPress();

        Fixture h; a = h.a.GetUUID();
        h.Frame({20,20},true); Expect({{T::Enter,a},{T::Down,a}});
        h.canvas.GetComponent<CanvasComponent>().SetEnabled(false); h.Rebuild();
        h.Frame(); Expect({{T::Cancel,a},{T::Exit,a}}); h.ClearPress();
    }
    void InvalidAndCallbacks()
    {
        const float nan = std::numeric_limits<float>::quiet_NaN();
        const float inf = std::numeric_limits<float>::infinity();
        for (int mode = 0; mode < 5; ++mode)
        {
            Fixture f; auto a = f.a.GetUUID();
            f.Frame({20,20},true); Expect({{T::Enter,a},{T::Down,a}});
            if (mode == 0) f.Frame({20,20},false,false,false);
            if (mode == 1) f.Frame({nan,20});
            if (mode == 2) f.Frame({inf,20});
            if (mode == 3) f.Frame({20,20},false,false,true,{0,600});
            if (mode == 4) f.Frame({20,20},false,false,true,{800,inf});
            Expect({{T::Cancel,a},{T::Exit,a}}); f.ClearPress();
            f.Frame(); Expect({{T::Enter,a}});
            f.Frame({20,20},false,true); Expect({});
        }
        for (int mode = 0; mode < 3; ++mode)
        {
            Fixture f; auto a = f.a.GetUUID();
            f.Frame({20,20},true); Expect({{T::Enter,a},{T::Down,a}});
            callback = [&](Scene &scene, const PointerEventData &e)
            {
                if (e.Type != T::Up) return;
                f.ClearPress(); // State transitions precede callbacks.
                if (mode == 0) scene.DestroyEntity(f.a);
                if (mode == 1) f.a.GetComponent<UIImageComponent>().RaycastTarget = false;
                if (mode == 2) f.module.Reset();
            };
            f.Frame({20,20},false,true); Expect({{T::Up,a}}); f.ClearPress();
            callback = {};
        }
    }
}
namespace Engine::UI
{
    // Resolves in the executable before Engine's static-library dispatcher.
    void DispatchEvent(Scene &scene, const PointerEventData &event)
    {
        Check(scene.FindEntityHandle(event.target) != entt::null && !scene.IsPendingDestruction(event.target),
              "dispatch only live entities");
        events.push_back(event);
        if (callback) callback(scene,event);
    }
}
int main()
{
    Core::Log::Init();
    try
    {
        HoverAndClick(); LayoutAndLifetime(); InvalidAndCallbacks();
        std::cout << "UIPointerInputTests passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "UIPointerInputTests failed: " << e.what() << '\n';
        return 1;
    }
}
