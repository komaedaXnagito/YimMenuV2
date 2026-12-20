#pragma once

#include "types/blip/BlipSprite.hpp"
#include "types/rage/vector.hpp"

#include <string_view>
#include <vector>

namespace YimMenu
{
	struct SavedLocation;
}

namespace YimMenu::Features
{
	struct PresetLocation
	{
		std::string_view categoryEn;
		std::string_view categoryZh;
		std::string_view nameEn;
		std::string_view nameZh;
		rage::fvector3 coords;
	};

	struct OwnedPropertyBlip
	{
		std::string_view nameEn;
		std::string_view nameZh;
		BlipSprite sprite;
	};

	const std::vector<PresetLocation>& GetPresetLocations();
	const std::vector<OwnedPropertyBlip>& GetOwnedPropertyBlips();

	void TeleportToPreset(const rage::fvector3& coords);
	void TeleportToSavedLocation(const SavedLocation& location, bool onFootOnly = false);
	void TeleportToOwnedProperty(BlipSprite sprite, std::string_view nameEn, std::string_view nameZh);
}
