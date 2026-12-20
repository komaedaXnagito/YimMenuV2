#pragma once

#include <imgui.h>
#include <string>
#include <string_view>

namespace YimMenu::Compact
{
	// Only restyle items in this menu, not widgets drawn in other overlays.
	inline thread_local bool active = false;
	bool Row(const char* label, bool* value = nullptr);
	void Section(const char* title);
	std::string Field(const std::string& label, float width);
	const char* CommandSection(std::string_view id);
}
