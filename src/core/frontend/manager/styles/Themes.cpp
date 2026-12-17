#include "Themes.hpp"
#include "core/commands/ColorCommand.hpp"
#include "game/frontend/submenus/Settings/GUISettings.hpp"

namespace YimMenu
{
	namespace
	{
		struct PaletteSpec
		{
			ImVec4 windowBg;
			ImVec4 childBg;
			ImVec4 popupBg;
			ImVec4 frameBg;
			ImVec4 frameHover;
			ImVec4 frameActive;
			ImVec4 accent;
			ImVec4 accentHover;
			ImVec4 accentActive;
			ImVec4 accentSoft;
			ImVec4 border;
			ImVec4 text;
			ImVec4 textMuted;
		};

		void ApplyModernPalette(ImGuiStyle& style, const PaletteSpec& p)
		{
			// Text
			style.Colors[ImGuiCol_Text] = p.text;
			style.Colors[ImGuiCol_TextDisabled] = p.textMuted;

			// Surfaces
			style.Colors[ImGuiCol_WindowBg] = p.windowBg;
			style.Colors[ImGuiCol_ChildBg] = p.childBg;
			style.Colors[ImGuiCol_PopupBg] = p.popupBg;

			// Borders
			style.Colors[ImGuiCol_Border] = p.border;
			style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);

			// Input frames
			style.Colors[ImGuiCol_FrameBg] = p.frameBg;
			style.Colors[ImGuiCol_FrameBgHovered] = p.frameHover;
			style.Colors[ImGuiCol_FrameBgActive] = p.frameActive;

			// Title bars
			style.Colors[ImGuiCol_TitleBg] = ImVec4(p.windowBg.x * 0.85f, p.windowBg.y * 0.85f, p.windowBg.z * 0.85f, 1.00f);
			style.Colors[ImGuiCol_TitleBgActive] = p.childBg;
			style.Colors[ImGuiCol_TitleBgCollapsed] = style.Colors[ImGuiCol_TitleBg];

			// Menus & tabs
			style.Colors[ImGuiCol_MenuBarBg] = p.childBg;
			style.Colors[ImGuiCol_Tab] = p.frameBg;
			style.Colors[ImGuiCol_TabHovered] = p.accentSoft;
			style.Colors[ImGuiCol_TabActive] = p.accent;
			style.Colors[ImGuiCol_TabUnfocused] = p.childBg;
			style.Colors[ImGuiCol_TabUnfocusedActive] = p.accentSoft;

			// Scrollbar
			style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
			style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(p.border.x * 1.45f, p.border.y * 1.45f, p.border.z * 1.45f, 0.70f);
			style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(p.accent.x, p.accent.y, p.accent.z, 0.65f);
			style.Colors[ImGuiCol_ScrollbarGrabActive] = p.accent;

			// Checkmarks & sliders
			style.Colors[ImGuiCol_CheckMark] = p.accentHover;
			style.Colors[ImGuiCol_SliderGrab] = p.accent;
			style.Colors[ImGuiCol_SliderGrabActive] = p.accentActive;

			// Buttons
			style.Colors[ImGuiCol_Button] = p.accentSoft;
			style.Colors[ImGuiCol_ButtonHovered] = p.accent;
			style.Colors[ImGuiCol_ButtonActive] = p.accentActive;

			// Selectables / headers
			style.Colors[ImGuiCol_Header] = p.accentSoft;
			style.Colors[ImGuiCol_HeaderHovered] = p.accent;
			style.Colors[ImGuiCol_HeaderActive] = p.accentActive;

			// Separators
			style.Colors[ImGuiCol_Separator] = p.border;
			style.Colors[ImGuiCol_SeparatorHovered] = p.accent;
			style.Colors[ImGuiCol_SeparatorActive] = p.accentActive;

			// Resize grips
			style.Colors[ImGuiCol_ResizeGrip] = ImVec4(p.border.x, p.border.y, p.border.z, 0.35f);
			style.Colors[ImGuiCol_ResizeGripHovered] = p.accent;
			style.Colors[ImGuiCol_ResizeGripActive] = p.accentActive;

			// Plots
			style.Colors[ImGuiCol_PlotLines] = p.accent;
			style.Colors[ImGuiCol_PlotLinesHovered] = p.accentHover;
			style.Colors[ImGuiCol_PlotHistogram] = p.accent;
			style.Colors[ImGuiCol_PlotHistogramHovered] = p.accentHover;

			// Drag & drop / Nav / Modals
			style.Colors[ImGuiCol_DragDropTarget] = p.accentHover;
			style.Colors[ImGuiCol_NavHighlight] = p.accent;
			style.Colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
			style.Colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.05f, 0.06f, 0.08f, 0.35f);
			style.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.03f, 0.04f, 0.06f, 0.60f);
		}

		void ApplyClassicYimPalette(ImGuiStyle& style)
		{
			style.Colors[ImGuiCol_Text] = ImVec4(0.90f, 0.90f, 0.90f, 1.00f);
			style.Colors[ImGuiCol_TextDisabled] = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);
			style.Colors[ImGuiCol_WindowBg] = ImVec4(0.08f, 0.08f, 0.09f, 1.00f);
			style.Colors[ImGuiCol_ChildBg] = ImVec4(0.10f, 0.10f, 0.12f, 1.00f);
			style.Colors[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.07f, 0.09f, 0.95f);
			style.Colors[ImGuiCol_Border] = ImVec4(0.28f, 0.28f, 0.28f, 0.25f);
			style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
			style.Colors[ImGuiCol_FrameBg] = ImVec4(0.15f, 0.15f, 0.17f, 1.00f);
			style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.35f, 0.59f, 0.35f, 0.75f);
			style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.47f, 0.75f, 0.47f, 0.85f);
			style.Colors[ImGuiCol_TitleBg] = ImVec4(0.06f, 0.06f, 0.07f, 1.00f);
			style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.09f, 0.09f, 0.11f, 1.00f);
			style.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.04f, 0.04f, 0.05f, 1.00f);
			style.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.10f, 0.10f, 0.12f, 1.00f);
			style.Colors[ImGuiCol_Tab] = ImVec4(0.30f, 0.55f, 0.30f, 0.85f);
			style.Colors[ImGuiCol_TabHovered] = ImVec4(0.40f, 0.65f, 0.40f, 0.85f);
			style.Colors[ImGuiCol_TabActive] = ImVec4(0.47f, 0.75f, 0.47f, 1.00f);
			style.Colors[ImGuiCol_TabUnfocused] = ImVec4(0.25f, 0.40f, 0.25f, 0.70f);
			style.Colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.30f, 0.55f, 0.30f, 0.85f);
			style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.05f, 0.05f, 0.05f, 0.80f);
			style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.30f, 0.30f, 0.30f, 1.00f);
			style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.40f, 0.40f, 0.40f, 1.00f);
			style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);
			style.Colors[ImGuiCol_CheckMark] = ImVec4(0.36f, 0.85f, 0.56f, 1.00f);
			style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.35f, 0.59f, 0.35f, 1.00f);
			style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.47f, 0.75f, 0.47f, 1.00f);
			style.Colors[ImGuiCol_Button] = ImVec4(0.35f, 0.59f, 0.35f, 1.00f);
			style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.40f, 0.65f, 0.40f, 1.00f);
			style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.47f, 0.75f, 0.47f, 1.00f);
			style.Colors[ImGuiCol_Header] = ImVec4(0.30f, 0.50f, 0.30f, 1.00f);
			style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.40f, 0.65f, 0.40f, 1.00f);
			style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.47f, 0.75f, 0.47f, 1.00f);
			style.Colors[ImGuiCol_Separator] = ImVec4(0.28f, 0.28f, 0.28f, 0.50f);
			style.Colors[ImGuiCol_SeparatorHovered] = ImVec4(0.45f, 0.80f, 0.45f, 0.78f);
			style.Colors[ImGuiCol_SeparatorActive] = ImVec4(0.55f, 0.90f, 0.55f, 1.00f);
			style.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.50f, 0.50f, 0.50f, 0.30f);
			style.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.60f, 0.85f, 0.60f, 0.60f);
			style.Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.70f, 0.95f, 0.70f, 0.90f);
			style.Colors[ImGuiCol_PlotLines] = ImVec4(0.80f, 0.80f, 0.00f, 0.00f);
			style.Colors[ImGuiCol_PlotLinesHovered] = ImVec4(1.00f, 0.85f, 0.00f, 1.00f);
			style.Colors[ImGuiCol_PlotHistogram] = ImVec4(0.35f, 0.59f, 0.35f, 1.00f);
			style.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(0.47f, 0.75f, 0.47f, 1.00f);
			style.Colors[ImGuiCol_DragDropTarget] = ImVec4(1.00f, 1.00f, 0.00f, 0.90f);
			style.Colors[ImGuiCol_NavHighlight] = ImVec4(0.40f, 0.90f, 0.40f, 1.00f);
			style.Colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
			style.Colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.20f, 0.20f, 0.20f, 0.20f);
			style.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.10f, 0.10f, 0.10f, 0.35f);
		}
	}

	const char* GetThemePresetName(ThemePreset preset)
	{
		switch (preset)
		{
		case ThemePreset::ObsidianCyan:
			return "Obsidian Cyan";
		case ThemePreset::EmeraldMidnight:
			return "Emerald Midnight";
		case ThemePreset::AmethystDark:
			return "Amethyst Dark";
		case ThemePreset::CrimsonCarbon:
			return "Crimson Carbon";
		case ThemePreset::ClassicYim:
			return "Classic Yim";
		default:
			return "Obsidian Cyan";
		}
	}

	void ApplyColorPresetToStyle(ThemePreset preset)
	{
		ImGuiStyle& style = ImGui::GetStyle();

		switch (preset)
		{
		case ThemePreset::ObsidianCyan:
			ApplyModernPalette(style, {
			    .windowBg = ImVec4(0.067f, 0.075f, 0.094f, 0.98f),
			    .childBg = ImVec4(0.094f, 0.106f, 0.133f, 1.00f),
			    .popupBg = ImVec4(0.082f, 0.094f, 0.122f, 0.98f),
			    .frameBg = ImVec4(0.137f, 0.153f, 0.192f, 1.00f),
			    .frameHover = ImVec4(0.176f, 0.200f, 0.251f, 1.00f),
			    .frameActive = ImVec4(0.212f, 0.243f, 0.306f, 1.00f),
			    .accent = ImVec4(0.180f, 0.620f, 0.870f, 1.00f),
			    .accentHover = ImVec4(0.290f, 0.720f, 0.950f, 1.00f),
			    .accentActive = ImVec4(0.140f, 0.520f, 0.760f, 1.00f),
			    .accentSoft = ImVec4(0.160f, 0.440f, 0.640f, 0.55f),
			    .border = ImVec4(0.220f, 0.250f, 0.310f, 0.55f),
			    .text = ImVec4(0.930f, 0.945f, 0.970f, 1.00f),
			    .textMuted = ImVec4(0.550f, 0.590f, 0.660f, 1.00f),
			});
			break;

		case ThemePreset::EmeraldMidnight:
			ApplyModernPalette(style, {
			    .windowBg = ImVec4(0.063f, 0.078f, 0.075f, 0.98f),
			    .childBg = ImVec4(0.090f, 0.110f, 0.106f, 1.00f),
			    .popupBg = ImVec4(0.078f, 0.098f, 0.094f, 0.98f),
			    .frameBg = ImVec4(0.133f, 0.161f, 0.153f, 1.00f),
			    .frameHover = ImVec4(0.173f, 0.212f, 0.200f, 1.00f),
			    .frameActive = ImVec4(0.208f, 0.255f, 0.239f, 1.00f),
			    .accent = ImVec4(0.180f, 0.720f, 0.490f, 1.00f),
			    .accentHover = ImVec4(0.270f, 0.820f, 0.580f, 1.00f),
			    .accentActive = ImVec4(0.140f, 0.600f, 0.410f, 1.00f),
			    .accentSoft = ImVec4(0.150f, 0.520f, 0.360f, 0.55f),
			    .border = ImVec4(0.210f, 0.270f, 0.250f, 0.55f),
			    .text = ImVec4(0.925f, 0.955f, 0.940f, 1.00f),
			    .textMuted = ImVec4(0.540f, 0.620f, 0.590f, 1.00f),
			});
			break;

		case ThemePreset::AmethystDark:
			ApplyModernPalette(style, {
			    .windowBg = ImVec4(0.071f, 0.067f, 0.098f, 0.98f),
			    .childBg = ImVec4(0.102f, 0.098f, 0.141f, 1.00f),
			    .popupBg = ImVec4(0.090f, 0.086f, 0.129f, 0.98f),
			    .frameBg = ImVec4(0.149f, 0.141f, 0.204f, 1.00f),
			    .frameHover = ImVec4(0.192f, 0.184f, 0.263f, 1.00f),
			    .frameActive = ImVec4(0.235f, 0.224f, 0.318f, 1.00f),
			    .accent = ImVec4(0.540f, 0.410f, 0.930f, 1.00f),
			    .accentHover = ImVec4(0.650f, 0.530f, 0.980f, 1.00f),
			    .accentActive = ImVec4(0.450f, 0.330f, 0.820f, 1.00f),
			    .accentSoft = ImVec4(0.420f, 0.310f, 0.740f, 0.55f),
			    .border = ImVec4(0.255f, 0.240f, 0.345f, 0.55f),
			    .text = ImVec4(0.940f, 0.935f, 0.975f, 1.00f),
			    .textMuted = ImVec4(0.580f, 0.565f, 0.680f, 1.00f),
			});
			break;

		case ThemePreset::CrimsonCarbon:
			ApplyModernPalette(style, {
			    .windowBg = ImVec4(0.075f, 0.071f, 0.078f, 0.98f),
			    .childBg = ImVec4(0.106f, 0.102f, 0.110f, 1.00f),
			    .popupBg = ImVec4(0.094f, 0.090f, 0.098f, 0.98f),
			    .frameBg = ImVec4(0.157f, 0.149f, 0.161f, 1.00f),
			    .frameHover = ImVec4(0.204f, 0.192f, 0.208f, 1.00f),
			    .frameActive = ImVec4(0.247f, 0.227f, 0.247f, 1.00f),
			    .accent = ImVec4(0.860f, 0.280f, 0.340f, 1.00f),
			    .accentHover = ImVec4(0.940f, 0.390f, 0.440f, 1.00f),
			    .accentActive = ImVec4(0.740f, 0.220f, 0.280f, 1.00f),
			    .accentSoft = ImVec4(0.660f, 0.210f, 0.260f, 0.55f),
			    .border = ImVec4(0.270f, 0.245f, 0.260f, 0.55f),
			    .text = ImVec4(0.950f, 0.935f, 0.940f, 1.00f),
			    .textMuted = ImVec4(0.620f, 0.580f, 0.595f, 1.00f),
			});
			break;

		case ThemePreset::ClassicYim:
			ApplyClassicYimPalette(style);
			break;

		default:
			ApplyColorPresetToStyle(ThemePreset::ObsidianCyan);
			break;
		}
	}

	void DefaultStyle()
	{
		ImGuiStyle& style = ImGui::GetStyle();
		ApplyColorPresetToStyle(ThemePreset::ObsidianCyan);

		// Clean modern metrics & rounding
		style.WindowPadding = ImVec2(12.0f, 12.0f);
		style.FramePadding = ImVec2(10.0f, 6.0f);
		style.ItemSpacing = ImVec2(8.0f, 8.0f);
		style.ItemInnerSpacing = ImVec2(6.0f, 6.0f);
		style.ScrollbarSize = 8.0f;
		style.GrabMinSize = 12.0f;

		style.WindowBorderSize = 1.0f;
		style.ChildBorderSize = 1.0f;
		style.PopupBorderSize = 1.0f;
		style.FrameBorderSize = 0.0f;
		style.TabBorderSize = 0.0f;

		style.WindowRounding = 10.0f;
		style.ChildRounding = 8.0f;
		style.PopupRounding = 8.0f;
		style.FrameRounding = 6.0f;
		style.ScrollbarRounding = 6.0f;
		style.GrabRounding = 6.0f;
		style.TabRounding = 6.0f;
	}

	void SetupStyle()
	{
		// Apply default style first
		DefaultStyle();

		// Initialize the color/rounding commands and load saved settings
		InitializeColorCommands(); // This will call LoadSettings internally

		// Apply loaded colors/rounding to ImGui
		ApplyThemeToImGui();
	}
}
