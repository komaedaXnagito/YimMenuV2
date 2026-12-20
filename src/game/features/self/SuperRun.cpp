#include "core/commands/LoopedCommand.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/FloatCommand.hpp"
#include "core/commands/ListCommand.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"

#include <algorithm>
#include <cmath>

namespace YimMenu::Features
{
	namespace
	{
		bool Offline()
		{
			return !NETWORK::NETWORK_IS_SESSION_STARTED() && !NETWORK::NETWORK_IS_SESSION_ACTIVE()
			    && !NETWORK::NETWORK_IS_GAME_IN_PROGRESS();
		}

		bool Enabled(joaat_t id)
		{
			auto command = Commands::GetCommand<BoolCommand>(id);
			return command && command->GetState();
		}

		int StoryPed()
		{
			if (!Offline() || NETWORK::NETWORK_IS_IN_TRANSITION() || MISC::GET_MISSION_FLAG()
			    || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS() || CUTSCENE::IS_CUTSCENE_ACTIVE())
				return 0;
			const int player = PLAYER::PLAYER_ID();
			auto ped = Self::GetPed();
			if (player < 0 || !PLAYER::IS_PLAYER_PLAYING(player) || !PLAYER::IS_PLAYER_CONTROL_ON(player)
			    || !ped || ped.IsDead() || ped.GetHandle() != PLAYER::PLAYER_PED_ID())
				return 0;
			return ped.GetHandle();
		}

		int MovementPed()
		{
			if (Enabled("noclip"_J) || Enabled("freecam"_J))
				return 0;
			const int ped = StoryPed();
			return ped && !PED::IS_PED_IN_ANY_VEHICLE(ped, true) ? ped : 0;
		}

		FloatCommand swimRate{"storyswimrate", "Swim multiplier", "Swimming speed in Story Mode.", 1.0f, 1.49f, 1.25f};
		FloatCommand stealthRate{"storystealthrate", "Stealth multiplier", "Movement speed while walking in stealth in Story Mode.", 0.5f, 2.0f, 1.25f};
		ListCommand transparency{"storytransparency", "Transparency", "Higher values make your character more transparent.",
		    {{0, "0%"}, {20, "20%"}, {40, "40%"}, {60, "60%"}, {80, "80%"}, {100, "100%"}}, 40};

		// Registered before Super Run so it can yield its per-frame movement override.
		class StorySwim : public LoopedCommand
		{
			int m_Player = -1;
			int m_Ped = 0;
			float m_BaseRate = 1.0f;

			void OnDisable() override
			{
				if (m_Player >= 0 && Offline() && PLAYER::PLAYER_ID() == m_Player && PLAYER::IS_PLAYER_PLAYING(m_Player))
					PLAYER::SET_SWIM_MULTIPLIER_FOR_PLAYER(m_Player, m_BaseRate);
				m_Player = -1;
				m_Ped = 0;
			}

			void OnTick() override
			{
				const int ped = MovementPed();
				const float rate = swimRate.GetState();
				if (!ped || !std::isfinite(rate) || !(PED::IS_PED_SWIMMING(ped) || PED::IS_PED_SWIMMING_UNDER_WATER(ped)))
					return OnDisable();
				if (ped != m_Ped)
					OnDisable();
				m_Ped = ped;
				m_Player = PLAYER::PLAYER_ID();
				PLAYER::SET_SWIM_MULTIPLIER_FOR_PLAYER(m_Player, std::clamp(rate, 1.0f, 1.49f));
			}

		public:
			using LoopedCommand::LoopedCommand;

			bool Controls(int ped) const
			{
				return m_Ped == ped && m_Ped != 0;
			}

			void SetSuperRunRate(int player, float rate)
			{
				m_BaseRate = std::isfinite(rate) ? std::clamp(rate, 1.0f, 1.49f) : 1.0f;
				if (player != m_Player)
					PLAYER::SET_SWIM_MULTIPLIER_FOR_PLAYER(player, rate);
			}
		};

		class StoryStealth : public LoopedCommand
		{
			int m_Ped = 0;

			void OnDisable() override
			{
				// SET_PED_MOVE_RATE_OVERRIDE lasts one frame, like Super Run below.
				m_Ped = 0;
			}

			void OnTick() override
			{
				const int ped = MovementPed();
				const float rate = stealthRate.GetState();
				if (!ped || !std::isfinite(rate) || !PED::IS_PED_ON_FOOT(ped) || !PED::GET_PED_STEALTH_MOVEMENT(ped))
					return OnDisable();
				m_Ped = ped;
				PED::SET_PED_MOVE_RATE_OVERRIDE(ped, std::clamp(rate, 0.5f, 2.0f));
			}

		public:
			using LoopedCommand::LoopedCommand;

			bool Controls(int ped) const
			{
				return m_Ped == ped && m_Ped != 0;
			}
		};

		class StoryTransparency : public LoopedCommand
		{
			int m_Ped = 0;
			Hash m_Model{};
			int m_Original = 255;
			int m_Applied = 255;

			void OnDisable() override
			{
				// Only undo our last change on the original local character.
				if (m_Ped && Offline() && ENTITY::DOES_ENTITY_EXIST(m_Ped) && ENTITY::IS_ENTITY_A_PED(m_Ped)
				    && ENTITY::GET_ENTITY_MODEL(m_Ped) == m_Model && ENTITY::GET_ENTITY_ALPHA(m_Ped) == m_Applied)
					ENTITY::SET_ENTITY_ALPHA(m_Ped, m_Original, false);
				m_Ped = 0;
			}

			void OnTick() override
			{
				const int ped = Enabled("invis"_J) ? 0 : StoryPed();
				if (m_Ped && (m_Ped != ped || ENTITY::GET_ENTITY_MODEL(ped) != m_Model))
					OnDisable();
				if (!ped)
					return;

				const int alpha = ENTITY::GET_ENTITY_ALPHA(ped);
				if (!m_Ped)
				{
					m_Ped = ped;
					m_Model = ENTITY::GET_ENTITY_MODEL(ped);
					m_Original = alpha;
				}
				m_Applied = 255 - std::clamp(transparency.GetState(), 0, 100) / 20 * 51;
				if (alpha != m_Applied)
					ENTITY::SET_ENTITY_ALPHA(ped, m_Applied, false);
			}

		public:
			using LoopedCommand::LoopedCommand;
		};

		StorySwim storySwim{"storyswim", "Swim speed (Story Mode)", "Overrides Super Run only while swimming outside missions."};
		StoryStealth storyStealth{"storystealth", "Stealth speed (Story Mode)", "Overrides Super Run only during stealth movement outside missions."};
		StoryTransparency storyTransparency{"storyalpha", "Character transparency (Story Mode)", "Pauses during missions or while Invisibility is on."};
	}

	static FloatCommand _SuperRunMoveRateOverride{"moverateoverride", "Move Rate Override", "Multipler for base run/sprint speed", 0.0f, 10.0f, 2.0f};
	static FloatCommand _SuperRunRunSprintMultiplier{"runsprintswimmultiplier", "Run/Sprint/Swim Multiplier", "Multipler with which the run/sprint/swim speed is increased with until maximum speed is reached", 1.0f, 1.49f, 1.0f};

	class SuperRun : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		virtual void OnDisable() override
		{
			if (auto player = Self::GetPlayer())
			{
				auto playerId = player.GetId();
				storySwim.SetSuperRunRate(playerId, 1.0f);
				PLAYER::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(playerId, 1.0f);
			}
		}

		virtual void OnEnable() override
		{
			if (auto player = Self::GetPlayer())
			{
				auto playerId = player.GetId();
				storySwim.SetSuperRunRate(playerId, _SuperRunRunSprintMultiplier.GetState());
				PLAYER::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(playerId, _SuperRunRunSprintMultiplier.GetState());
			}
		}

		virtual void OnTick() override
		{
			if (auto ped = Self::GetPed())
			{
				const int handle = ped.GetHandle();
				if (!storySwim.Controls(handle) && !storyStealth.Controls(handle))
					PED::SET_PED_MOVE_RATE_OVERRIDE(handle, _SuperRunMoveRateOverride.GetState());
			}
		}
	};

	static SuperRun _Superrun{"superrun", "Super Run", "Run faster than normal"};
}
