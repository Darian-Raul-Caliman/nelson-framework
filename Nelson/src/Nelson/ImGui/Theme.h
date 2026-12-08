#pragma once
#include "imgui.h"

namespace Nelson {

	enum class Theme
	{
		System,  
		Light, 
		Dark,    
		Retro   
	};

	class ThemeManager
	{
	public:

		static void Init(void* nativeWindow, Theme theme);

		static void Set(Theme theme);        
		static Theme Get() { return s_Theme; } 
		static Theme GetResolved();         

		static ImVec4 GetAccent();            
		static bool IsSystemDarkMode();       

	private:
		static void ApplyWindows(bool dark);
		static void ApplyRetro();
		static void SetNativeTitleBarDark(bool dark);

		static Theme s_Theme;
		static void* s_Window;
		static float s_Scale;
		static ImFont* s_UIFont;
		static ImFont* s_PixelFont;
	};
}