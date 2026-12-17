#include "core/commands/LoopedCommand.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"
#include "types/pad/ControllerInputs.hpp"

#include <cmath>

namespace YimMenu::Features
{
	class NoRecoil : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		float m_AnchorPitch = 0.0f;
		bool m_HasAnchor = false;

		void OnTick() override
		{
			auto ped = Self::GetPed();
			if (!ped || ped.IsDead())
			{
				m_HasAnchor = false;
				return;
			}

			const int handle = ped.GetHandle();

			// Eliminate weapon camera shake and body recoil IK kick
			CAMERA::STOP_GAMEPLAY_CAM_SHAKING(TRUE);
			CAMERA::SET_GAMEPLAY_CAM_SHAKE_AMPLITUDE(0.0f);
			PED::SET_PED_CAN_BODY_RECOIL_IK(handle, FALSE);

			// Counteract upward camera pitch climb while spraying without blocking deliberate vertical aim
			const float lookUD = PAD::GET_DISABLED_CONTROL_NORMAL(0, static_cast<int>(ControllerInputs::INPUT_LOOK_UD));
			const bool isShooting = PED::IS_PED_SHOOTING(handle) != FALSE;

			if (!isShooting)
			{
				m_AnchorPitch = CAMERA::GET_GAMEPLAY_CAM_RELATIVE_PITCH();
				m_HasAnchor = true;
			}
			else if (m_HasAnchor)
			{
				if (std::fabs(lookUD) <= 0.002f)
				{
					CAMERA::SET_GAMEPLAY_CAM_RELATIVE_PITCH(m_AnchorPitch, 1.0f);
				}
				else
				{
					m_AnchorPitch = CAMERA::GET_GAMEPLAY_CAM_RELATIVE_PITCH();
				}
			}
		}

		void OnDisable() override
		{
			m_HasAnchor = false;
			if (auto ped = Self::GetPed())
				PED::SET_PED_CAN_BODY_RECOIL_IK(ped.GetHandle(), TRUE);
			CAMERA::SET_GAMEPLAY_CAM_SHAKE_AMPLITUDE(1.0f);
		}
	};

	static NoRecoil _NoRecoil{"norecoil", "No Recoil", "Eliminates weapon camera shake, body recoil, and upward muzzle climb"};
}
