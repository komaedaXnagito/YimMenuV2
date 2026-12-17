#include "core/commands/LoopedCommand.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"
#include "types/ped/PedCombatAttribute.hpp"

namespace YimMenu::Features
{
	class NoSpread : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		int m_SavedAccuracy = -1;

		void OnEnable() override
		{
			if (auto ped = Self::GetPed())
				m_SavedAccuracy = PED::GET_PED_ACCURACY(ped.GetHandle());
		}

		void OnTick() override
		{
			auto ped = Self::GetPed();
			if (!ped || ped.IsDead())
				return;

			const int handle = ped.GetHandle();
			PED::SET_PED_ACCURACY(handle, 100);
			PED::SET_PED_COMBAT_ATTRIBUTES(handle, static_cast<int>(PedCombatAttribute::PerfectAccuracy), TRUE);
			WEAPON::SET_PED_CHANCE_OF_FIRING_BLANKS(handle, 0.0f, 0.0f);
		}

		void OnDisable() override
		{
			if (auto ped = Self::GetPed())
			{
				const int handle = ped.GetHandle();
				PED::SET_PED_COMBAT_ATTRIBUTES(handle, static_cast<int>(PedCombatAttribute::PerfectAccuracy), FALSE);
				if (m_SavedAccuracy >= 0)
					PED::SET_PED_ACCURACY(handle, m_SavedAccuracy);
			}
			m_SavedAccuracy = -1;
		}
	};

	static NoSpread _NoSpread{"nospread", "No Spread", "Maximizes weapon accuracy and removes bullet spread variance"};
}
