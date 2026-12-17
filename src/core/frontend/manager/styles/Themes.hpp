#pragma once

#include "core/frontend/manager/Category.hpp"
#include "game/frontend/items/Items.hpp"

#include <array>

namespace YimMenu
{
	enum class ThemePreset
	{
		ObsidianCyan = 0,
		EmeraldMidnight,
		AmethystDark,
		CrimsonCarbon,
		ClassicYim,
		Count
	};

	// Forward declarations of each theme's render function, append when adding new themes
	extern void RenderClassicTheme();
	extern void RenderModernTheme();
	extern void RenderModernVTheme();
	extern void RenderModularTheme();
	extern void RenderSleekTheme();
	extern void SetupStyle();
	extern void DefaultStyle();
	extern void ApplyColorPresetToStyle(ThemePreset preset);
	extern const char* GetThemePresetName(ThemePreset preset);
}
