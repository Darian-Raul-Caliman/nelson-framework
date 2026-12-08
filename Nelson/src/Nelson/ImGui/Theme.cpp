#include "nspch.h"
#include "Theme.h"

#include <GLFW/glfw3.h>
#include "misc/fonts/PixelifySans.h"

#ifdef NS_PLATFORM_WINDOWS
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "advapi32.lib")
#endif

namespace Nelson {

	Theme   ThemeManager::s_Theme = Theme::System;
	void* ThemeManager::s_Window = nullptr;
	float   ThemeManager::s_Scale = 1.0f;
	ImFont* ThemeManager::s_UIFont = nullptr;
	ImFont* ThemeManager::s_PixelFont = nullptr;

	static ImVec4 Hex(unsigned int rgb, float alpha = 1.0f)
	{
		return ImVec4(((rgb >> 16) & 0xFF) / 255.0f, ((rgb >> 8) & 0xFF) / 255.0f, (rgb & 0xFF) / 255.0f, alpha);
	}

	static ImVec4 WithAlpha(ImVec4 c, float alpha) { c.w = alpha; return c; }

	static ImVec4 Mix(const ImVec4& a, const ImVec4& b, float t)
	{
		return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, 1.0f);
	}

	static constexpr float c_UIFontSize = 15.0f;

	static const ImWchar s_GlyphRanges[] = { 0x0020, 0x00FF, 0x0100, 0x017F, 0x0218, 0x021B, 0x2010, 0x2027, 0 };

#ifdef NS_PLATFORM_WINDOWS
	static bool ReadRegistryDword(const wchar_t* key, const wchar_t* name, DWORD& value)
	{
		DWORD size = sizeof(value);
		return RegGetValueW(HKEY_CURRENT_USER, key, name, RRF_RT_REG_DWORD, nullptr, &value, &size) == ERROR_SUCCESS;
	}
#endif

	bool ThemeManager::IsSystemDarkMode()
	{
#ifdef NS_PLATFORM_WINDOWS
		DWORD light = 1;
		if (ReadRegistryDword(L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", light))
			return light == 0;
#endif
		return false;
	}

	static ImVec4 SystemAccent()
	{
#ifdef NS_PLATFORM_WINDOWS
		DWORD abgr = 0;
		if (ReadRegistryDword(L"Software\\Microsoft\\Windows\\DWM", L"AccentColor", abgr))
			return ImVec4((abgr & 0xFF) / 255.0f, ((abgr >> 8) & 0xFF) / 255.0f, ((abgr >> 16) & 0xFF) / 255.0f, 1.0f);
#endif
		return Hex(0x0067C0);
	}

	ImVec4 ThemeManager::GetAccent()
	{
		Theme resolved = GetResolved();
		if (resolved == Theme::Retro)
			return Hex(0xFF2E97);
		ImVec4 accent = SystemAccent();
		return resolved == Theme::Dark ? Mix(accent, Hex(0xFFFFFF), 0.35f) : accent;
	}

	Theme ThemeManager::GetResolved()
	{
		if (s_Theme == Theme::System)
			return IsSystemDarkMode() ? Theme::Dark : Theme::Light;
		return s_Theme;
	}

	void ThemeManager::SetNativeTitleBarDark(bool dark)
	{
#ifdef NS_PLATFORM_WINDOWS
		if (!s_Window)
			return;
		HWND hwnd = glfwGetWin32Window(static_cast<GLFWwindow*>(s_Window));
		BOOL value = dark ? TRUE : FALSE;

		if (FAILED(DwmSetWindowAttribute(hwnd, 20, &value, sizeof(value))))
			DwmSetWindowAttribute(hwnd, 19, &value, sizeof(value));
#else
		(void)dark;
#endif
	}


	static ImFont* LoadSystemUIFont(float size)
	{
		std::vector<std::filesystem::path> candidates;
#ifdef NS_PLATFORM_WINDOWS
		if (const char* windir = std::getenv("WINDIR"))
		{
			std::filesystem::path fonts = std::filesystem::path(windir) / "Fonts";
			candidates.push_back(fonts / "SegUIVar.ttf");   
			candidates.push_back(fonts / "segoeui.ttf");    
		}
#else
		candidates = {
			"/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
			"/usr/share/fonts/noto/NotoSans-Regular.ttf",
			"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
			"/usr/share/fonts/TTF/DejaVuSans.ttf",
		};
#endif
		for (const auto& path : candidates)
		{
			std::error_code ec;
			if (std::filesystem::exists(path, ec))
			{
				ImFontConfig config;
				config.OversampleH = 3;
				config.OversampleV = 2;

				if (ImFont* font = ImGui::GetIO().Fonts->AddFontFromFileTTF(path.u8string().c_str(), size, &config, s_GlyphRanges))
					return font;
			}
		}
		return nullptr; 
	}

	static ImFont* LoadPixelFont(float size)
	{
		ImFontConfig config;
		config.OversampleH = 1; 
		config.OversampleV = 1;
		config.PixelSnapH = true;
		return ImGui::GetIO().Fonts->AddFontFromMemoryCompressedTTF(
			PixelifySans_compressed_data, PixelifySans_compressed_size, size, &config, s_GlyphRanges);
	}

	void ThemeManager::Init(void* nativeWindow, Theme theme)
	{
		s_Window = nativeWindow;

		float xs = 1.0f, ys = 1.0f;
		glfwGetWindowContentScale(static_cast<GLFWwindow*>(nativeWindow), &xs, &ys);
		s_Scale = xs > 0.0f ? xs : 1.0f;

		s_UIFont = LoadSystemUIFont(c_UIFontSize * s_Scale);
		s_PixelFont = LoadPixelFont(16.0f * s_Scale);

		Set(theme);
	}

	void ThemeManager::Set(Theme theme)
	{
		s_Theme = theme;
		Theme resolved = GetResolved();

		if (resolved == Theme::Retro)
			ApplyRetro();
		else
			ApplyWindows(resolved == Theme::Dark);

		ImGuiStyle& style = ImGui::GetStyle();
		style.ScaleAllSizes(s_Scale);

		if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
		{
			style.WindowRounding = 0.0f;
			style.Colors[ImGuiCol_WindowBg].w = 1.0f;
		}

		ImFont* font = (resolved == Theme::Retro || !s_UIFont) ? s_PixelFont : s_UIFont;
		ImGui::GetIO().FontDefault = font;

		SetNativeTitleBarDark(resolved != Theme::Light);
	}

	void ThemeManager::ApplyWindows(bool dark)
	{
		ImGuiStyle& style = ImGui::GetStyle();
		style = ImGuiStyle(); 

		style.WindowPadding = ImVec2(16, 12);
		style.FramePadding = ImVec2(11, 8);
		style.ItemSpacing = ImVec2(8, 8);
		style.ItemInnerSpacing = ImVec2(8, 6);
		style.CellPadding = ImVec2(8, 6);
		style.ScrollbarSize = 12;
		style.GrabMinSize = 14;
		style.IndentSpacing = 22;
		style.ButtonTextAlign = ImVec2(0.5f, 0.5f);

		style.WindowRounding = 8;
		style.ChildRounding = 6;
		style.FrameRounding = 4;
		style.PopupRounding = 8;
		style.ScrollbarRounding = 6;
		style.GrabRounding = 4;
		style.TabRounding = 4;

		style.WindowBorderSize = 1;
		style.ChildBorderSize = 1;
		style.PopupBorderSize = 1;
		style.FrameBorderSize = 1;
		style.TabBorderSize = 0;

		style.WindowTitleAlign = ImVec2(0.0f, 0.5f); 
		style.WindowMenuButtonPosition = ImGuiDir_None;

		const ImVec4 base = dark ? Hex(0x202020) : Hex(0xF3F3F3);   
		const ImVec4 layer = dark ? Hex(0x2B2B2B) : Hex(0xFBFBFB);  
		const ImVec4 control = dark ? Hex(0x2D2D2D) : Hex(0xFFFFFF);  
		const ImVec4 hover = dark ? Hex(0x323232) : Hex(0xF6F6F6);
		const ImVec4 pressed = dark ? Hex(0x272727) : Hex(0xF0F0F0);
		const ImVec4 border = dark ? Hex(0x3D3D3D) : Hex(0xE0E0E0);
		const ImVec4 text = dark ? Hex(0xFFFFFF) : Hex(0x1B1B1B);
		const ImVec4 textDim = dark ? Hex(0x9D9D9D) : Hex(0x8A8A8A);
		const ImVec4 accent = GetAccent();

		ImVec4* c = style.Colors;

		c[ImGuiCol_Text] = text;
		c[ImGuiCol_TextDisabled] = textDim;
		c[ImGuiCol_TextSelectedBg] = WithAlpha(accent, 0.35f);

		c[ImGuiCol_WindowBg] = base;
		c[ImGuiCol_ChildBg] = WithAlpha(layer, 0.0f);
		c[ImGuiCol_PopupBg] = layer;
		c[ImGuiCol_MenuBarBg] = base;
		c[ImGuiCol_Border] = border;
		c[ImGuiCol_BorderShadow] = ImVec4(0, 0, 0, 0);
		c[ImGuiCol_ModalWindowDimBg] = ImVec4(0, 0, 0, dark ? 0.5f : 0.3f);

		c[ImGuiCol_TitleBg] = base;
		c[ImGuiCol_TitleBgActive] = layer;
		c[ImGuiCol_TitleBgCollapsed] = base;

		c[ImGuiCol_FrameBg] = control;
		c[ImGuiCol_FrameBgHovered] = hover;
		c[ImGuiCol_FrameBgActive] = pressed;

		c[ImGuiCol_Button] = control;
		c[ImGuiCol_ButtonHovered] = hover;
		c[ImGuiCol_ButtonActive] = pressed;

		c[ImGuiCol_Header] = WithAlpha(accent, 0.18f);
		c[ImGuiCol_HeaderHovered] = dark ? ImVec4(1, 1, 1, 0.06f) : ImVec4(0, 0, 0, 0.04f);
		c[ImGuiCol_HeaderActive] = dark ? ImVec4(1, 1, 1, 0.04f) : ImVec4(0, 0, 0, 0.07f);

		c[ImGuiCol_CheckMark] = accent;
		c[ImGuiCol_SliderGrab] = accent;
		c[ImGuiCol_SliderGrabActive] = Mix(accent, text, 0.2f);

		c[ImGuiCol_Tab] = base;
		c[ImGuiCol_TabHovered] = hover;
		c[ImGuiCol_TabActive] = layer;
		c[ImGuiCol_TabUnfocused] = base;
		c[ImGuiCol_TabUnfocusedActive] = layer;

		c[ImGuiCol_Separator] = border;
		c[ImGuiCol_SeparatorHovered] = accent;
		c[ImGuiCol_SeparatorActive] = accent;
		c[ImGuiCol_ResizeGrip] = ImVec4(0, 0, 0, 0);
		c[ImGuiCol_ResizeGripHovered] = WithAlpha(accent, 0.5f);
		c[ImGuiCol_ResizeGripActive] = accent;

		c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
		c[ImGuiCol_ScrollbarGrab] = dark ? Hex(0x5A5A5A) : Hex(0xC2C2C2);
		c[ImGuiCol_ScrollbarGrabHovered] = dark ? Hex(0x707070) : Hex(0xA6A6A6);
		c[ImGuiCol_ScrollbarGrabActive] = dark ? Hex(0x858585) : Hex(0x8A8A8A);

		c[ImGuiCol_DockingPreview] = WithAlpha(accent, 0.35f);
		c[ImGuiCol_DockingEmptyBg] = base;

		c[ImGuiCol_TableHeaderBg] = layer;
		c[ImGuiCol_TableBorderStrong] = border;
		c[ImGuiCol_TableBorderLight] = WithAlpha(border, 0.6f);
		c[ImGuiCol_TableRowBg] = ImVec4(0, 0, 0, 0);
		c[ImGuiCol_TableRowBgAlt] = dark ? ImVec4(1, 1, 1, 0.03f) : ImVec4(0, 0, 0, 0.02f);

		c[ImGuiCol_PlotLines] = accent;
		c[ImGuiCol_PlotLinesHovered] = Mix(accent, text, 0.3f);
		c[ImGuiCol_PlotHistogram] = accent;
		c[ImGuiCol_PlotHistogramHovered] = Mix(accent, text, 0.3f);

		c[ImGuiCol_DragDropTarget] = accent;
		c[ImGuiCol_NavHighlight] = accent;
		c[ImGuiCol_NavWindowingHighlight] = WithAlpha(text, 0.7f);
		c[ImGuiCol_NavWindowingDimBg] = ImVec4(0, 0, 0, 0.3f);
	}


	void ThemeManager::ApplyRetro()
	{
		ImGuiStyle& style = ImGui::GetStyle();
		style = ImGuiStyle();
		ImGui::StyleColorsDark(&style);

		style.WindowRounding = 0.0f;
		style.ChildRounding = 0.0f;
		style.FrameRounding = 0.0f;
		style.PopupRounding = 0.0f;
		style.ScrollbarRounding = 0.0f;
		style.GrabRounding = 0.0f;
		style.TabRounding = 0.0f;

		style.WindowBorderSize = 1.0f;
		style.ChildBorderSize = 1.0f;
		style.PopupBorderSize = 1.0f;
		style.FrameBorderSize = 1.0f;
		style.TabBorderSize = 1.0f;

		style.WindowPadding = ImVec2(10.0f, 10.0f);
		style.FramePadding = ImVec2(8.0f, 5.0f);
		style.ItemSpacing = ImVec2(10.0f, 7.0f);
		style.ItemInnerSpacing = ImVec2(7.0f, 5.0f);
		style.ScrollbarSize = 14.0f;
		style.GrabMinSize = 12.0f;
		style.WindowTitleAlign = ImVec2(0.5f, 0.5f);

		const ImVec4 night = Hex(0x140B2A);
		const ImVec4 purple = Hex(0x1E1240);
		const ImVec4 violet = Hex(0x2E1A5C);
		const ImVec4 lavender = Hex(0x45287F);
		const ImVec4 border = Hex(0x7B2FBE);
		const ImVec4 magenta = Hex(0xFF2E97);
		const ImVec4 darkPink = Hex(0xB0206A);
		const ImVec4 cyan = Hex(0x00F0FF);
		const ImVec4 teal = Hex(0x0B6E8A);
		const ImVec4 orange = Hex(0xFF9F1C);
		const ImVec4 yellow = Hex(0xFFE45E);
		const ImVec4 text = Hex(0xF2E9FF);
		const ImVec4 textDim = Hex(0x8A7AA8);

		ImVec4* c = style.Colors;

		c[ImGuiCol_Text] = text;
		c[ImGuiCol_TextDisabled] = textDim;
		c[ImGuiCol_TextSelectedBg] = Hex(0xFF2E97, 0.35f);

		c[ImGuiCol_WindowBg] = purple;
		c[ImGuiCol_ChildBg] = night;
		c[ImGuiCol_PopupBg] = night;
		c[ImGuiCol_Border] = border;
		c[ImGuiCol_BorderShadow] = Hex(0x000000, 0.0f);
		c[ImGuiCol_MenuBarBg] = night;
		c[ImGuiCol_ModalWindowDimBg] = Hex(0x000000, 0.6f);

		c[ImGuiCol_TitleBg] = night;
		c[ImGuiCol_TitleBgActive] = darkPink;
		c[ImGuiCol_TitleBgCollapsed] = night;

		c[ImGuiCol_FrameBg] = violet;
		c[ImGuiCol_FrameBgHovered] = lavender;
		c[ImGuiCol_FrameBgActive] = Hex(0x5A33A6);

		c[ImGuiCol_Button] = darkPink;
		c[ImGuiCol_ButtonHovered] = magenta;
		c[ImGuiCol_ButtonActive] = orange;

		c[ImGuiCol_Header] = teal;
		c[ImGuiCol_HeaderHovered] = Hex(0x00B8D4);
		c[ImGuiCol_HeaderActive] = cyan;

		c[ImGuiCol_CheckMark] = yellow;
		c[ImGuiCol_SliderGrab] = cyan;
		c[ImGuiCol_SliderGrabActive] = orange;

		c[ImGuiCol_Tab] = violet;
		c[ImGuiCol_TabHovered] = magenta;
		c[ImGuiCol_TabActive] = darkPink;
		c[ImGuiCol_TabUnfocused] = night;
		c[ImGuiCol_TabUnfocusedActive] = violet;

		c[ImGuiCol_Separator] = border;
		c[ImGuiCol_SeparatorHovered] = magenta;
		c[ImGuiCol_SeparatorActive] = cyan;
		c[ImGuiCol_ResizeGrip] = Hex(0x7B2FBE, 0.5f);
		c[ImGuiCol_ResizeGripHovered] = magenta;
		c[ImGuiCol_ResizeGripActive] = cyan;

		c[ImGuiCol_ScrollbarBg] = night;
		c[ImGuiCol_ScrollbarGrab] = violet;
		c[ImGuiCol_ScrollbarGrabHovered] = border;
		c[ImGuiCol_ScrollbarGrabActive] = magenta;

		c[ImGuiCol_DockingPreview] = Hex(0x00F0FF, 0.45f);
		c[ImGuiCol_DockingEmptyBg] = night;

		c[ImGuiCol_TableHeaderBg] = violet;
		c[ImGuiCol_TableBorderStrong] = border;
		c[ImGuiCol_TableBorderLight] = Hex(0x45287F);
		c[ImGuiCol_TableRowBg] = Hex(0x000000, 0.0f);
		c[ImGuiCol_TableRowBgAlt] = Hex(0xFFFFFF, 0.04f);

		c[ImGuiCol_PlotLines] = cyan;
		c[ImGuiCol_PlotLinesHovered] = magenta;
		c[ImGuiCol_PlotHistogram] = orange;
		c[ImGuiCol_PlotHistogramHovered] = yellow;

		c[ImGuiCol_DragDropTarget] = yellow;
		c[ImGuiCol_NavHighlight] = cyan;
		c[ImGuiCol_NavWindowingHighlight] = Hex(0xFFFFFF, 0.7f);
		c[ImGuiCol_NavWindowingDimBg] = Hex(0x000000, 0.5f);
	}
}