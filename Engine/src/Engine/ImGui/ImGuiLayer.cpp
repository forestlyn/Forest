#include "ImGuiLayer.h"
#include "Engine/Core/RuntimePaths.h"
#include "Engine/Project/Project.h"
#include "imgui_internal.h"
#include "KeyMap.h"
#include "Engine/Core/Application.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#include <ImGuizmo.h>
namespace Engine::MyImGui
{
    ImGuiLayer::~ImGuiLayer()
    {
    }

    void ImGuiLayer::OnAttach()
    {
        ENGINE_PROFILING_FUNC();
        ENGINE_INFO("ImGuiLayer attached");
        // Initialize ImGui context here if needed
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        ImGuiIO &io = ImGui::GetIO();
        // The editor chooses its initial project after this layer is attached.
        io.IniFilename = nullptr;
        io.BackendFlags |= ImGuiBackendFlags_HasMouseCursors;
        io.BackendFlags |= ImGuiBackendFlags_HasSetMousePos;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;     // Enable Docking
        // io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;  // Enable Multi-Viewport

        io.Fonts->AddFontFromFileTTF(Engine::Core::RuntimePaths::EngineResource("assets/fonts/googlesans/static/GoogleSans-Bold.ttf").string().c_str(), 22.0f);
        io.FontDefault = io.Fonts->AddFontFromFileTTF(Engine::Core::RuntimePaths::EngineResource("assets/fonts/NotoSansCJKsc-Regular/NotoSansCJKsc-Regular.otf").string().c_str(), 22.0f, nullptr, io.Fonts->GetGlyphRangesChineseFull());

        // Setup Dear ImGui style
        ImGui::StyleColorsDark();
        ImGuiStyle &style = ImGui::GetStyle();
        if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
        {
            style.WindowRounding = 0.0f;
            style.Colors[ImGuiCol_WindowBg].w = 1.0f;
        }

        ENGINE_TRACE("Getting GLFWwindow from Application");

        Engine::Core::Application &app = Engine::Core::Application::Get();
        ENGINE_ASSERT(&app, "Application instance is null in ImGuiLayer::OnAttach()");
        GLFWwindow *window = static_cast<GLFWwindow *>(app.GetNativeWindow());
        ENGINE_ASSERT(window, "GLFWwindow is null in ImGuiLayer::OnAttach()");

        ImGui_ImplGlfw_InitForOpenGL(window, true);

        ENQUEUE_RENDER_COMMAND()
        if (!ImGui_ImplOpenGL3_Init("#version 410 core"))
        {
            ENGINE_ERROR("Failed to initialize OpenGL3 backend for ImGui");
        }
        ENQUEUE_RENDER_COMMAND_END()
    }

    void ImGuiLayer::OnDetach()
    {
        ENGINE_PROFILING_FUNC();

        ENQUEUE_RENDER_COMMAND()
        ImGui_ImplOpenGL3_Shutdown();
        ENQUEUE_RENDER_COMMAND_END()

        Engine::Core::Application::Get().FlushRendererCommands();

        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }

    bool ImGuiLayer::OnEvent(Engine::Event::Event &event)
    {
        if (!m_BlockEvents)
            return false;
        ImGuiIO &io = ImGui::GetIO();
        event.Handled |= event.IsInCategory(Engine::Event::EventCategoryMouse) && io.WantCaptureMouse;
        event.Handled |= event.IsInCategory(Engine::Event::EventCategoryKeyboard) && io.WantCaptureKeyboard;
        return false;
    }

    void ImGuiLayer::UpdateIniPath()
    {
        namespace fs = std::filesystem;
        const auto directory = Engine::Project::GetActiveProject()
                                   ? Engine::Project::GetActiveProjectDirectory()
                                   : Engine::Core::RuntimePaths::ExecutableDirectory();
        const auto path = fs::absolute(directory / "imgui.ini").lexically_normal();
        if (path.string() == m_IniPath)
            return;

        if (!m_IniPath.empty())
            ImGui::SaveIniSettingsToDisk(m_IniPath.c_str());

        // Seed older projects and the no-project layout without overwriting saved layouts.
        std::error_code error;
        if (!fs::exists(path, error))
        {
            fs::copy_file(Engine::Core::RuntimePaths::EngineResource("template/project/imgui.ini"),
                          path, fs::copy_options::skip_existing, error);
            if (error)
                ENGINE_WARN("Cannot initialize ImGui layout '{}': {}", path.string(), error.message());
        }

        ImGui::ClearIniSettings();
        m_IniPath = path.string();
        ImGui::GetIO().IniFilename = m_IniPath.c_str();
        ImGui::LoadIniSettingsFromDisk(m_IniPath.c_str());
    }

    void ImGuiLayer::Begin()
    {
        ENGINE_PROFILING_FUNC();

        ENQUEUE_RENDER_COMMAND()
        ImGui_ImplOpenGL3_NewFrame();
        ENQUEUE_RENDER_COMMAND_END()

        Engine::Core::Application::Get().FlushRendererCommands();

        // Switch settings between frames, never while drawing the project menu.
        UpdateIniPath();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        ImGuizmo::BeginFrame();
    }

    void ImGuiLayer::End()
    {
        ENGINE_PROFILING_FUNC();
        ImGuiIO &io = ImGui::GetIO();

        io.DisplaySize = ImVec2((float)Engine::Core::Application::Get().GetWindowWidth(),
                                (float)Engine::Core::Application::Get().GetWindowHeight());

        ImGui::Render();
        ENQUEUE_RENDER_COMMAND()
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        ENQUEUE_RENDER_COMMAND_END()

        if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
        {
            GLFWwindow *backup_current_context = glfwGetCurrentContext();
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
            glfwMakeContextCurrent(backup_current_context);
        }
    }
    void ImGuiLayer::SetDarkThemeColors()
    {
        ImGui::StyleColorsDark();
        ImGuiStyle &style = ImGui::GetStyle();
        ImVec4 *colors = style.Colors;
        colors[ImGuiCol_WindowBg] = ImVec4{0.1f, 0.105f, 0.11f, 1.0f};
        // Headers
        colors[ImGuiCol_Header] = ImVec4{0.2f, 0.205f, 0.21f, 1.0f};
        colors[ImGuiCol_HeaderHovered] = ImVec4{0.3f, 0.305f, 0.31f, 1.0f};
        colors[ImGuiCol_HeaderActive] = ImVec4{0.15f, 0.1505f, 0.151f, 1.0f};
        // Buttons
        colors[ImGuiCol_Button] = ImVec4{0.2f, 0.205f, 0.21f, 1.0f};
        colors[ImGuiCol_ButtonHovered] = ImVec4{0.3f, 0.305f, 0.31f, 1.0f};
        colors[ImGuiCol_ButtonActive] = ImVec4{0.15f, 0.1505f, 0.151f, 1.0f};
        // Frame BG
        colors[ImGuiCol_FrameBg] = ImVec4{0.2f, 0.205f, 0.21f, 1.0f};
        colors[ImGuiCol_FrameBgHovered] = ImVec4{0.3f, 0.305f, 0.31f, 1.0f};
        colors[ImGuiCol_FrameBgActive] = ImVec4{0.15f, 0.1505f, 0.151f, 1.0f};
        // Tabs
        colors[ImGuiCol_Tab] = ImVec4{0.15f, 0.1505f, 0.151f, 1.0f};
        colors[ImGuiCol_TabHovered] = ImVec4{0.38f, 0.3805f, 0.381f, 1.0f};
        colors[ImGuiCol_TabActive] = ImVec4{0.28f, 0.2805f, 0.281f, 1.0f};
        colors[ImGuiCol_TabUnfocused] = ImVec4{0.15f, 0.1505f, 0.151f, 1.0f};
        colors[ImGuiCol_TabUnfocusedActive] = ImVec4{0.28f, 0.2805f, 0.281f, 1.0f};
        // Title
        colors[ImGuiCol_TitleBg] = ImVec4{0.1f, 0.105f, 0.11f, 1.0f};
        colors[ImGuiCol_TitleBgActive] = ImVec4{0.1f, 0.105f, 0.11f, 1.0f};
        colors[ImGuiCol_TitleBgCollapsed] = ImVec4{0.1f, 0.105f, 0.11f, 1.0f};
    }
}
