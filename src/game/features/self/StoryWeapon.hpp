#pragma once

#include "core/util/Joaat.hpp"
#include "game/backend/Self.hpp"
#include "game/frontend/GUI.hpp"
#include "game/gta/Natives.hpp"
#include "types/pad/ControllerInputs.hpp"

#include <optional>

namespace YimMenu::Features
{
	struct StoryWeapon
	{
		int ped;
		Hash weapon;

		bool operator==(const StoryWeapon&) const = default;

		static int ActiveStoryPed()
		{
			if (STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS() || CUTSCENE::IS_CUTSCENE_ACTIVE()
			    || HUD::IS_PAUSE_MENU_ACTIVE() || GUI::IsOpen() || GUI::IsMouseOverridden()
			    || !PLAYER::IS_PLAYER_CONTROL_ON(PLAYER::PLAYER_ID()))
				return 0;

			auto self = Self::GetPed();
			if (!self || self.IsDead())
				return 0;

			const int handle = self.GetHandle();
			if (!handle || handle != PLAYER::PLAYER_PED_ID())
				return 0;

			return handle;
		}

		static bool OnFoot(int handle)
		{
			// During entry and exit the on-foot flag may change before the camera does.
			return PED::IS_PED_ON_FOOT(handle) && !PED::IS_PED_IN_ANY_VEHICLE(handle, TRUE)
			    && !PED::IS_PED_SITTING_IN_ANY_VEHICLE(handle)
			    && !PED::IS_PED_GETTING_INTO_A_VEHICLE(handle) && !PED::IS_PED_DOING_DRIVEBY(handle)
			    && !CAMERA::IS_FOLLOW_VEHICLE_CAM_ACTIVE();
		}

		static std::optional<StoryWeapon> Current()
		{
			const int handle = ActiveStoryPed();
			if (!handle || !OnFoot(handle))
				return std::nullopt;

			Hash hash{};
			if (PED::IS_PED_SWITCHING_WEAPON(handle) || PED::IS_PED_RELOADING(handle)
			    || PED::IS_PED_RAGDOLL(handle) || PED::IS_PED_IN_MELEE_COMBAT(handle)
			    || !WEAPON::IS_PED_ARMED(handle, 4) || !WEAPON::GET_CURRENT_PED_WEAPON(handle, &hash, TRUE)
			    || !hash || WEAPON::GET_WEAPON_DAMAGE_TYPE(hash) != 3) // Bullet damage only
				return std::nullopt;

			return StoryWeapon{handle, hash};
		}
	};
}
