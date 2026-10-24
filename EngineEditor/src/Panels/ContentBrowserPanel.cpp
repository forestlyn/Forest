#include "ContentBrowserPanel.h"
#include "imgui.h"
#include "Engine/Project/Project.h"
#include "Engine/pcheader.h"
#include "Engine/Resource/ResourceManager.h"
#include "Payload/DragDropPayload.h"
#include <algorithm>
#include <cctype>
namespace EngineEditor
{
    ContentBrowserPanel::ContentBrowserPanel() : m_CurrentDirectory(Engine::Project::GetActiveProjectAssetDirectory()),
                                                 m_BaseAssetsDirectory(Engine::Project::GetActiveProjectAssetDirectory())
    {
        ENGINE_INFO("ContentBrowserPanel initialized with current directory: {}", m_CurrentDirectory.string());
        m_DirectoryIcon = Engine::ResourceManager::Get()->GetOrLoad<Engine::Renderer::Texture2D>("resources/assets/textures/icon/folder_2377907.png");
        m_FileIcon = Engine::ResourceManager::Get()->GetOrLoad<Engine::Renderer::Texture2D>("resources/assets/textures/icon/document_3677274.png");
        m_BackIcon = Engine::ResourceManager::Get()->GetOrLoad<Engine::Renderer::Texture2D>("resources/assets/textures/icon/BackIcon.png");
    }
    void ContentBrowserPanel::OnImGuiRender()
    {
        ImGui::Begin("Content Browser");
        if (m_CurrentDirectory != m_BaseAssetsDirectory)
        {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
            if (ImGui::ImageButton("##back", ImTextureRef((void *)(uintptr_t)m_BackIcon->GetRendererID()), ImVec2(25, 25)))
            {
                m_CurrentDirectory = m_CurrentDirectory.parent_path();
            }
            ImGui::PopStyleColor();
        }
        ImGui::SameLine();
        ImGui::Text("Content Browser Panel: %s", m_CurrentDirectory.c_str());
        ImGui::Separator();

        if (!std::filesystem::exists(m_CurrentDirectory))
        {
            ImGui::Text("Directory does not exist! %s", m_CurrentDirectory.c_str());
            ImGui::End();
            return;
        }

        static float padding = 16.0f;
        static float thumbnailWidth = 64.0f;
        static float thumbnailHeight = 64.0f;
        float cellSize = thumbnailWidth + padding;
        ImVec2 panelSize = ImGui::GetContentRegionAvail();
        int columnCount = (int)(panelSize.x / cellSize);
        if (columnCount < 1)
            columnCount = 1;
        ImGui::Columns(columnCount, 0, false);
        for (const auto &entry : std::filesystem::directory_iterator(m_CurrentDirectory))
        {
            const auto &path = entry.path();
            // ImGui::Text("%s", path.string().c_str());
            std::string filenameString = path.filename().string();

            ImGui::PushID(filenameString.c_str());

            Engine::Ref<Engine::Renderer::Texture2D> icon = entry.is_directory() ? m_DirectoryIcon : m_FileIcon;
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
            ImGui::ImageButton("##icon", ImTextureRef((void *)(uintptr_t)icon->GetRendererID()), ImVec2(thumbnailWidth, thumbnailHeight));
            if (ImGui::BeginDragDropSource())
            {
                const wchar_t *itemPath = path.c_str();
                std::string extStr = path.extension().string();
                std::transform(extStr.begin(), extStr.end(), extStr.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                const char *ext = extStr.c_str();
                const char *payloadType = "CONTENT_BROWSER_ITEM";
                if (extStr == ".scene")
                {
                    payloadType = EngineEditor::ResourcePayloadTrait<Engine::Scene>::value;
                }
                else if (extStr == ".png" || extStr == ".jpg")
                {
                    payloadType = EngineEditor::ResourcePayloadTrait<Engine::Renderer::Texture2D>::value;
                }
                else if (extStr == ".ttf" || extStr == ".otf")
                {
                    payloadType = EngineEditor::ResourcePayloadTrait<Engine::Font>::value;
                }
                ImGui::SetDragDropPayload(payloadType, itemPath, (wcslen(itemPath) + 1) * sizeof(wchar_t));
                ImGui::EndDragDropSource();
            }
            ImGui::PopStyleColor();

            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
            {
                if (entry.is_directory())
                {
                    m_CurrentDirectory /= path.filename();
                }
            }

            ImGui::TextWrapped("%s", filenameString.c_str());
            ImGui::NextColumn();
            ImGui::PopID();
        }

        RightClickUI();

        ImGui::End();
    }
    void ContentBrowserPanel::RightClickUI()
    {

        if (ImGui::BeginPopupContextWindow("ContentContextMenu", ImGuiPopupFlags_MouseButtonRight))
        {
            if (ImGui::MenuItem("Create Scene"))
            {
                CreateScene();
            }
            ImGui::EndPopup();
        }
    }

    void ContentBrowserPanel::CreateScene()
    {
        ENGINE_INFO("CreateScene");
        std::filesystem::path newScenePath = m_CurrentDirectory;
        std::filesystem::copy(Engine::Core::RuntimePaths::EngineResource("assets/scenes/New Scene.scene"), newScenePath);
    }
}
