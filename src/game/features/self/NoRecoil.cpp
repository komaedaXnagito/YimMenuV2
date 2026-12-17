#include "StoryWeapon.hpp"
#include "core/commands/LoopedCommand.hpp"

#include <cmath>
#include <cstdint>

namespace YimMenu::Features
{
	class NoRecoil : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		std::optional<StoryWeapon> m_Current;
		std::optional<std::uint32_t> m_LastShot;
		float m_AnchorPitch{};
		bool m_FirstPerson{};

		void OnTick() override
		{
			const auto current = StoryWeapon::Current();
			const bool firstPerson = current && CAMERA::IS_FIRST_PERSON_AIM_CAM_ACTIVE();
			if (!current || (!firstPerson && !CAMERA::IS_AIM_CAM_ACTIVE()))
			{
				Reset();
				return;
			}

			const float pitch = CAMERA::GET_GAMEPLAY_CAM_RELATIVE_PITCH();
			if (current != m_Current || firstPerson != m_FirstPerson)
			{
				m_Current = current;
				m_FirstPerson = firstPerson;
				m_AnchorPitch = pitch;
				m_LastShot.reset();
			}

			const auto now = static_cast<std::uint32_t>(MISC::GET_GAME_TIMER());
			if (PED::IS_PED_SHOOTING(current->ped))
			{
				m_LastShot = now;
				if (CAMERA::IS_GAMEPLAY_CAM_SHAKING())
					CAMERA::STOP_GAMEPLAY_CAM_SHAKING(TRUE);
			}

			// IS_PED_SHOOTING pulses on individual rounds, not throughout a burst.
			// Keep the pre-shot pitch between rounds and briefly after releasing fire.
			const bool held = PAD::IS_CONTROL_PRESSED(0, static_cast<int>(ControllerInputs::INPUT_ATTACK));
			const float look = PAD::GET_DISABLED_CONTROL_NORMAL(0, static_cast<int>(ControllerInputs::INPUT_LOOK_UD));
			if (!m_LastShot || now - *m_LastShot > (held ? 250u : 90u))
			{
				m_LastShot.reset();
				m_AnchorPitch = pitch;
			}
			else if (std::fabs(look) > 0.002f || std::fabs(pitch - m_AnchorPitch) > 12.0f)
			{
				// Follow intentional aim changes and camera cuts immediately.
				m_AnchorPitch = pitch;
			}
			else if (pitch > m_AnchorPitch + 0.001f)
			{
				CAMERA::SET_GAMEPLAY_CAM_RELATIVE_PITCH(m_AnchorPitch, 1.0f);
			}
		}

		void Reset()
		{
			m_Current.reset();
			m_LastShot.reset();
		}

		void OnDisable() override
		{
			Reset();
		}
	};

	static NoRecoil _NoRecoil{"norecoil", "No Recoil", "Stabilize aimed bursts on foot in Story Mode while keeping vertical aim control."};
}
