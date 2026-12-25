#pragma once

#include <algorithm>

struct ImFont;

namespace YimMenu::Menu
{
	extern void Init();
	extern void SetupFonts();

	namespace Font
	{
		inline constexpr int MinPercent = 50;
		inline constexpr int MaxPercent = 300;

		// Scale with the game viewport, not the desktop. An ultrawide display
		// shouldn't make a short window's font disproportionately large.
		constexpr int AutomaticPercent(float width, float height)
		{
			const float ratio = std::min(width / 1920.0f, height / 1080.0f);
			// Use 5% steps to avoid caching a new font size at every pixel during resize.
			return 5 * static_cast<int>(std::clamp(ratio, 1.0f, 2.5f) * 20.0f + 0.5f);
		}

		int GetPercent();
		bool IsAutomatic();
		void SetPercent(int percent); // Zero restores automatic scaling.

		inline ImFont* g_DefaultFont = nullptr;
		inline float g_DefaultFontSize = 19.0f;

		inline ImFont* g_OptionsFont = nullptr;
		inline float g_OptionsFontSize = 17.0f;

		inline ImFont* g_ChildTitleFont = nullptr;
		inline float g_ChildTitleFontSize = 14.5f;

		inline ImFont* g_ChatFont = nullptr;
		inline float g_ChatFontSize = 24.0f;

		inline ImFont* g_OverlayFont = nullptr;
		inline float g_OverlayFontSize = 30.0f;

		inline ImFont* g_PanelFont = nullptr;
		inline ImFont* g_PanelBold = nullptr;
		inline ImFont* g_PanelBrand = nullptr;
		inline ImFont* g_AwesomeFont = nullptr;
		inline float g_AwesomeFontSize = 30.0f;
	}
}
