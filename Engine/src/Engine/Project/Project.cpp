#include "Project.h"
#include <fstream>
#include "Engine/Serialization/ProjectSerialize.h"
#include "ProjectUtils.h"
#include "Engine/UI/UIRenderer.h"
namespace Engine
{
    Ref<Project> Project::s_ActiveProject = nullptr;
    Ref<Project> Project::Create(std::string projectname, const std::filesystem::path &filepath)
    {
        Ref<Project> project = CreateRef<Project>();
        project->m_Settings.Name = projectname;
        project->m_Settings.ScriptAssembly = "Scripts/bin/{config}/Game.dll";
        UI::ShutdownRenderer();
        s_ActiveProject = project;

        if (!ProjectUtils::CreateProject(s_ActiveProject->m_Settings.Name, filepath))
        {
            ENGINE_ERROR("CreateProject Failed!");
        }

        // Save project
        std::string projectNameWithExt = projectname + ".forestproj";
        std::filesystem::path projectSavePath = filepath / projectNameWithExt;
        ENGINE_INFO("project path:{}", projectSavePath.string());
        SaveActiveProject(projectSavePath);

        s_ActiveProject->m_ProjectDirectory = filepath;

        return project;
    }

    Ref<Project> Project::Load(const std::filesystem::path &filepath)
    {
        Ref<Project> project = CreateRef<Project>();
        Serialization::ProjectSerialize serializer(project);
        if (!serializer.Deserialize(filepath))
        {
            LOG_ERROR("Failed to load project file: {0}", filepath.string());
            return nullptr;
        }
        UI::ShutdownRenderer();
        s_ActiveProject = project;
        s_ActiveProject->m_ProjectDirectory = std::filesystem::absolute(filepath).parent_path();
        ENGINE_INFO("Loaded project: {0} {1}", project->GetActiveProjectName(), filepath.string());
        return project;
    }
    bool Project::SaveActiveProject(const std::filesystem::path &filepath)
    {
        Serialization::ProjectSerialize serializer(s_ActiveProject);
        if (!serializer.Serialize(filepath))
        {
            LOG_ERROR("Failed to save project file: {0}", filepath.string());
            return false;
        }
        return true;
    }
}
