#include "Aimbot.hpp"
#include "StoryWeapon.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "game/pointers/Pointers.hpp"

#include <atomic>

namespace YimMenu::Features
{
	static BoolCommand _AimbotAimForHead{"aimbotaimforhead", "Aim For Head", "Aim at the head while aim assist is active."};
	static BoolCommand _AimbotTargetDrivers{"aimbottargetdrivers", "Target Drivers", "This setting concerns the target's vehicle. Driving always uses the game's own aiming controls."};
	static std::atomic_bool s_AimAssistActive{false};

	bool IsAimAssistActive()
	{
		return s_AimAssistActive.load();
	}

	class Aimbot : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		static bool CanAssist()
		{
			const int ped = StoryWeapon::ActiveStoryPed();
			if (!ped)
				return false;
			if (StoryWeapon::OnFoot(ped))
				return true;

			// Leave the camera to the game in the driver's seat and while changing seats.
			if (PED::IS_PED_GETTING_INTO_A_VEHICLE(ped) || !PED::IS_PED_SITTING_IN_ANY_VEHICLE(ped))
				return false;
			const int vehicle = PED::GET_VEHICLE_PED_IS_IN(ped, FALSE);
			if (!vehicle || !ENTITY::DOES_ENTITY_EXIST(vehicle))
				return false;
			const int driver = VEHICLE::GET_PED_IN_VEHICLE_SEAT(vehicle, -1, FALSE);
			return driver != 0 && driver != ped;
		}

		void OnTick() override
		{
			if (!Pointers.ShouldNotTargetEntityPatch || !Pointers.GetAssistedAimTypePatch || !CanAssist())
			{
				OnDisable();
				return;
			}

			if (!IsAimAssistActive())
			{
				Pointers.ShouldNotTargetEntityPatch->Apply();
				Pointers.GetAssistedAimTypePatch->Apply();
				s_AimAssistActive = true;
			}

			// Sub-options retain their settings, but cannot remain active independently.
			if (Pointers.GetLockOnPosPatch)
			{
				if (_AimbotAimForHead.GetState())
					Pointers.GetLockOnPosPatch->Apply();
				else
					Pointers.GetLockOnPosPatch->Restore();
			}
			if (Pointers.ShouldAllowDriverLockOnPatch)
			{
				if (_AimbotTargetDrivers.GetState())
					Pointers.ShouldAllowDriverLockOnPatch->Apply();
				else
					Pointers.ShouldAllowDriverLockOnPatch->Restore();
			}
		}

		void OnDisable() override
		{
			if (!s_AimAssistActive.exchange(false))
				return;
			if (Pointers.GetLockOnPosPatch)
				Pointers.GetLockOnPosPatch->Restore();
			if (Pointers.ShouldAllowDriverLockOnPatch)
				Pointers.ShouldAllowDriverLockOnPatch->Restore();
			if (Pointers.ShouldNotTargetEntityPatch)
				Pointers.ShouldNotTargetEntityPatch->Restore();
			if (Pointers.GetAssistedAimTypePatch)
				Pointers.GetAssistedAimTypePatch->Restore();
		}
	};

	static Aimbot _Aimbot{"aimbot", "Aimbot", "Story Mode aim assist pauses while driving so you can move the camera freely."};
}
