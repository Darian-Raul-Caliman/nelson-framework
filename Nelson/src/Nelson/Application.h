#pragma once

#include "Core.h"
#include <chrono>
#include "Events/Event.h"
#include "Window.h"
#include "Nelson/Events/ApplicationEvent.h"
#include "LayerStack.h"
#include "Nelson/ImGui/imGuiLayer.h"
#include "Nelson/ImGui/Theme.h"
#include "Settings.h"


namespace Nelson {

	enum class UpdateMode
	{
		OnDemand,    
		Continuous   
	};

	//user configuration needed, this is default

	struct ApplicationSpecification
	{
		std::string Name = "Nelson App";
		uint32_t Width = 1280;
		uint32_t Height = 720;
		bool VSync = true;
		UpdateMode Mode = UpdateMode::OnDemand;
		bool EnableDockspace = true;
		Nelson::Theme Theme = Nelson::Theme::System;
	};



	class NS_API Application
	{
	public:
		Application(const ApplicationSpecification& spec = ApplicationSpecification());
		virtual ~Application();
		void onEvent(Event& e);
		void Run();
		void PushLayer(Layer* layer);
		void PushOverlay(Layer* layer);

		void PopLayer(Layer* layer); 

		template<typename T>
		T* ReplaceLayer(Layer* old)   
		{
			T* layer = new T();
			PopLayer(old);
			PushLayer(layer);
			return layer;
		}

		void RequestClose();

		template<typename T>
		T* PushLayer()
		{
			T* layer = new T();
			PushLayer(layer);
			return layer;
		}

		inline static Application& Get() { return *s_Instance; }
		inline Window& GetWindow() { return *m_Window; }
		void SetUpdateMode(UpdateMode mode);
		UpdateMode GetUpdateMode() const;
		const ApplicationSpecification& GetSpecification() const;
		void Close();
		void SetMenubarCallback(const std::function<void()>& callback) { m_MenubarCallback = callback; };
		Settings& GetSettings();
		void SetTheme(Theme theme);
		Theme GetTheme() const { return m_Specification.Theme; }
	private:
		bool OnWindowClose(WindowCloseEvent& e);
		std::unique_ptr<Window> m_Window;
		bool m_Running = true;
		LayerStack m_LayerStack;
		static Application* s_Instance;
		ImGuiLayer* m_ImGuiLayer;
		std::chrono::steady_clock::time_point m_timestamp;
		ApplicationSpecification m_Specification;
		std::function<void()> m_MenubarCallback;
		Settings m_Settings;

		void ProcessPendingLayerOps();
		std::vector<std::function<void()>> m_PendingLayerOps;
		bool m_InLoop = false;

	};
	Application* CreateApplication();

}







