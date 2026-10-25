#pragma once

//------core system------
#include "Engine/Core/Log.h"
#include "Engine/Core/Application.h"
#include "Engine/Core/Layer.h"
#include "Engine/Core/LayerStack.h"
#include "Engine/Core/Timestep.h"
//-----------------------

//-------input system-----
#include "Engine/Input/Input.h"
#include "Engine/Input/KeyCode.h"
#include "Engine/Input/MouseCode.h"
//-----------------------

//------event system------
#include "Engine/Events/Event.h"
#include "Engine/Events/ApplicationEvent.h"
#include "Engine/Events/KeyEvent.h"
#include "Engine/Events/MouseEvent.h"
#include "Engine/Events/WindowEvent.h"
//-----------------------

#include "Engine/ImGui/ImGuiLayer.h"

//--------math system------
#include "Engine/Math/Math.h"
//------------------------

//------renderer system------
#include "Engine/Renderer/Renderer.h"
#include "Engine/Renderer/Renderer2D.h"
#include "Engine/Renderer/RenderCommand.h"

#include "Engine/Renderer/Shader/Buffer.h"
#include "Engine/Renderer/Shader/Shader.h"
#include "Engine/Renderer/Shader/VertexArray.h"
#include "Engine/Renderer/Shader/Texture.h"
#include "Engine/Renderer/Shader/ShaderLibrary.h"

//-------------------------

//-------scene system------
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/NativeScriptComponent.h"
#include "Engine/Scene/Component.h"
#include "Engine/Scene/Entity.h"
//-------------------------

//-------profile system------
#include "Engine/Profile/Timer.h"
#include "Engine/Profile/ProfileLayer.h"
//--------------------------
