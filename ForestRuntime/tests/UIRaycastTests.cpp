#include "Engine/UI/UIRaycaster.h"
#include "Engine/UI/UILayout.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Entity.h"
#include "Engine/Core/Log.h"
#include <limits>
#include <stdexcept>

using namespace Engine;
namespace
{
    void Check(bool value, const char *message) { if (!value) throw std::runtime_error(message); }
    const glm::vec2 Viewport{800, 600};
    Entity Canvas(Scene &scene)
    {
        auto entity = scene.CreateCanvas();
        entity.GetComponent<CanvasComponent>().ScaleMode = CanvasScaleMode::ConstantPixelSize;
        return entity;
    }
    Entity Image(Scene &scene, Entity parent)
    {
        auto e = scene.CreateUIEntity(parent);
        auto &r = e.GetComponent<RectTransformComponent>();
        r.AnchorMin = r.AnchorMax = r.Pivot = {0, 0};
        r.AnchoredPosition = {10, 20};
        r.SizeDelta = {100, 80};
        e.AddComponent<UIImageComponent>();
        return e;
    }
    void Expect(Scene &scene, const UI::Layout &layout, glm::vec2 point, std::initializer_list<UUID> expected, glm::vec2 viewport = Viewport)
    {
        auto all = UI::RaycastAll(scene, layout, viewport, point);
        Check(all.size() == expected.size(), "hit count");
        size_t i = 0;
        for (auto id : expected) Check(all[i++].EntityID == id, "hit order");
        auto first = UI::Raycast(scene, layout, viewport, point);
        Check(first.has_value() == !all.empty(), "first presence");
        if (first) Check(first->EntityID == all.front().EntityID && first->CanvasID == all.front().CanvasID, "first consistency");
    }
    void GeometryAndFilters()
    {
        Scene scene;
        auto canvas = Canvas(scene);
        auto image = Image(scene, canvas);
        auto layout = UI::CalculateLayout(scene.GetRegistry(), Viewport);
        Expect(scene, layout, {10,20}, {image.GetUUID()});
        Expect(scene, layout, {109,99}, {image.GetUUID()});
        Expect(scene, layout, {110,50}, {});
        Expect(scene, layout, {50,100}, {});
        Expect(scene, layout, {9,50}, {});
        Expect(scene, layout, {50,19}, {});
        auto &g = image.GetComponent<UIImageComponent>();
        g.Color.a = 0;
        Expect(scene, layout, {20,30}, {image.GetUUID()});
        g.RaycastTarget = false;
        auto &t = image.AddComponent<UITextComponent>();
        Expect(scene, layout, {20,30}, {});
        t.Text.clear(); t.RaycastTarget = true;
        Expect(scene, layout, {20,30}, {image.GetUUID()});
        g.RaycastTarget = true;
        Expect(scene, layout, {20,30}, {image.GetUUID()});
        g.SetRemove(true);
        Expect(scene, layout, {20,30}, {image.GetUUID()});
        t.SetEnabled(false);
        Expect(scene, layout, {20,30}, {});
        g.SetRemove(false); g.SetEnabled(false);
        Expect(scene, layout, {20,30}, {});
        g.SetEnabled(true);
        const auto original = layout.Rects.back().Min;
        image.GetComponent<RectTransformComponent>().AnchoredPosition = {200,200};
        Expect(scene, layout, {20,30}, {image.GetUUID()}); // No hidden recalculation.
        Check(layout.Rects.back().Min == original, "snapshot unchanged");
        layout = UI::CalculateLayout(scene.GetRegistry(), Viewport);
        Expect(scene, layout, {20,30}, {});
        Expect(scene, layout, {210,210}, {image.GetUUID()});
        image.GetComponent<RectTransformComponent>().SizeDelta = {0,80};
        Expect(scene, UI::CalculateLayout(scene.GetRegistry(), Viewport), {210,210}, {});
    }
    void OrderAndLifetime()
    {
        Scene scene;
        auto canvas = Canvas(scene);
        auto a = Image(scene, canvas);
        auto b = Image(scene, canvas);
        scene.SetSiblingOrder(a, 0); scene.SetSiblingOrder(b, 1);
        auto layout = UI::CalculateLayout(scene.GetRegistry(), Viewport);
        Expect(scene, layout, {20,30}, {b.GetUUID(), a.GetUUID()});
        b.GetComponent<UIImageComponent>().RaycastTarget = false;
        Expect(scene, layout, {20,30}, {a.GetUUID()});
        b.GetComponent<UIImageComponent>().RaycastTarget = true;
        scene.SetSiblingOrder(b, 0);
        layout = UI::CalculateLayout(scene.GetRegistry(), Viewport);
        if (uint64_t(a.GetUUID()) > uint64_t(b.GetUUID())) Expect(scene, layout, {20,30}, {a.GetUUID(), b.GetUUID()});
        else Expect(scene, layout, {20,30}, {b.GetUUID(), a.GetUUID()});
        auto child = Image(scene, a);
        child.GetComponent<RectTransformComponent>().AnchoredPosition = {0,0};
        scene.SetSiblingOrder(a, 2);
        layout = UI::CalculateLayout(scene.GetRegistry(), Viewport);
        Expect(scene, layout, {20,30}, {child.GetUUID(), a.GetUUID(), b.GetUUID()});
        a.GetComponent<RectTransformComponent>().SizeDelta = {5,5};
        layout = UI::CalculateLayout(scene.GetRegistry(), Viewport);
        Expect(scene, layout, {20,30}, {child.GetUUID(), b.GetUUID()});
        a.GetComponent<RectTransformComponent>().SetEnabled(false);
        layout = UI::CalculateLayout(scene.GetRegistry(), Viewport);
        Expect(scene, layout, {20,30}, {b.GetUUID()});
        a.GetComponent<RectTransformComponent>().SetEnabled(true);
        layout = UI::CalculateLayout(scene.GetRegistry(), Viewport);
        a.GetComponent<TagComponent>().SetRemove(true);
        Check(scene.IsPendingDestruction(child.GetUUID()) == scene.IsPendingDestruction(child), "legacy ancestor removal");
        Expect(scene, layout, {20,30}, {b.GetUUID()});
        a.GetComponent<TagComponent>().SetRemove(false);
        scene.DestroyEntity(a);
        Expect(scene, layout, {20,30}, {b.GetUUID()});
        scene.FlushPendingEntityDestruction();
        Expect(scene, layout, {20,30}, {b.GetUUID()});
    }
    void ScalingAndInvalidInputs()
    {
        Scene scene;
        auto c1 = Canvas(scene);
        auto a = Image(scene, c1);
        auto c2 = Canvas(scene);
        auto &canvas = c2.GetComponent<CanvasComponent>();
        canvas.SortOrder = 1;
        canvas.ScaleMode = CanvasScaleMode::ScaleWithScreenSize;
        canvas.ReferenceResolution = {400,300};
        auto b = Image(scene, c2);
        auto layout = UI::CalculateLayout(scene.GetRegistry(), Viewport);
        Expect(scene, layout, {30,50}, {b.GetUUID(), a.GetUUID()});
        Expect(scene, layout, {15,25}, {a.GetUUID()});
        auto hit = UI::Raycast(scene, layout, Viewport, {30,50});
        Check(hit->CanvasID == c2.GetUUID(), "canvas id");
        auto resized = UI::CalculateLayout(scene.GetRegistry(), {1600,1200});
        Expect(scene, resized, {50,90}, {b.GetUUID(), a.GetUUID()}, {1600,1200});
        const float nan = std::numeric_limits<float>::quiet_NaN();
        const float inf = std::numeric_limits<float>::infinity();
        for (auto p : {glm::vec2{-1,30}, {800,30}, {30,600}, {nan,30}, {30,inf}}) Expect(scene, layout, p, {});
        for (auto v : {glm::vec2{0,600}, {-1,600}, {nan,600}, {800,inf}}) Expect(scene, layout, {30,50}, {}, v);
        auto bad = layout;
        for (auto &r : bad.Rects) r.CanvasScale = 0;
        Expect(scene, bad, {30,50}, {});
        bad = layout;
        for (auto &r : bad.Rects) r.Min.x = nan;
        Expect(scene, bad, {30,50}, {});
    }
}
int main()
{
    Core::Log::Init();
    try
    {
        GeometryAndFilters(); OrderAndLifetime(); ScalingAndInvalidInputs();
        ENGINE_INFO("PASS: UI raycast geometry, ordering, filters, scaling, lifetime and snapshots");
        return 0;
    }
    catch (const std::exception &e) { ENGINE_ERROR("UI raycast test failed: {}", e.what()); return 1; }
}

