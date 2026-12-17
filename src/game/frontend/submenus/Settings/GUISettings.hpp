#pragma once

#include "core/frontend/manager/Category.hpp"
#include "game/frontend/items/Items.hpp"

namespace YimMenu
{
	enum class ThemePreset;

	std::shared_ptr<Category> DrawGUISettingsMenu();
	void InitializeColorCommands();
	void SyncColorCommandsToStyle();
	void ApplyThemeToImGui();
	void ApplyAndSaveThemePreset(ThemePreset preset);
	void ResetThemeToDefault();
}
