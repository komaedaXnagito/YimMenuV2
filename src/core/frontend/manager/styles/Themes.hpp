#pragma once

#include "core/frontend/manager/Category.hpp"
#include "game/frontend/items/Items.hpp"

#include <algorithm>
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

	// An old position in imgui.ini can put a resized window outside the viewport.
	inline ImVec2 KeepMenuWindowVisible(ImVec2 pos = ImGui::GetWindowPos())
	{
		const auto* viewport = ImGui::GetMainViewport();
		const auto size = ImGui::GetWindowSize();
		pos.x = std::clamp(pos.x, viewport->WorkPos.x, viewport->WorkPos.x + std::max(0.0f, viewport->WorkSize.x - size.x));
		pos.y = std::clamp(pos.y, viewport->WorkPos.y, viewport->WorkPos.y + std::max(0.0f, viewport->WorkSize.y - size.y));
		if (pos.x != ImGui::GetWindowPos().x || pos.y != ImGui::GetWindowPos().y)
			ImGui::SetWindowPos(pos);
		return pos;
	}

	// Forward declarations of each theme's render function, append when adding new themes
	extern void RenderCompactTheme();
	extern void RenderPanelTheme();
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
