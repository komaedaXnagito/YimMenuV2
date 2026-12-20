#include "CayoPericoLoot.hpp"
#include "core/commands/Command.hpp"
#include "core/frontend/Notifications.hpp"
#include "core/commands/IntCommand.hpp"
#include "core/commands/ListCommand.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"
#include "game/gta/Stats.hpp"
#include "game/gta/ScriptGlobal.hpp"
#include "game/gta/ScriptLocal.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "game/backend/Tunables.hpp"
#include "core/backend/FiberPool.hpp"

#include <mutex>

namespace YimMenu::Features
{
	namespace CayoPericoHeist
	{
		static IntCommand _CayoPericoHeistCut1{"cayopericoheistcut1", "Player 1", "Player 1 cut", std::nullopt, std::nullopt, 0};
		static IntCommand _CayoPericoHeistCut2{"cayopericoheistcut2", "Player 2", "Player 2 cut", std::nullopt, std::nullopt, 0};
		static IntCommand _CayoPericoHeistCut3{"cayopericoheistcut3", "Player 3", "Player 3 cut", std::nullopt, std::nullopt, 0};
		static IntCommand _CayoPericoHeistCut4{"cayopericoheistcut4", "Player 4", "Player 4 cut", std::nullopt, std::nullopt, 0};

		class SetCuts : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				auto base = ScriptGlobal(1980570).At(831).At(56);

				*base.At(0, 1).As<int*>() = _CayoPericoHeistCut1.GetState();
				*base.At(1, 1).As<int*>() = _CayoPericoHeistCut2.GetState();
				*base.At(2, 1).As<int*>() = _CayoPericoHeistCut3.GetState();
				*base.At(3, 1).As<int*>() = _CayoPericoHeistCut4.GetState();
			}
		};

		class ForceReady : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				auto base = ScriptGlobal(1973762);

				for (int i = 0; i <= 3; i++)
				{
					*base.At(i, 27).At(7).At(i, 1).As<int*>() = 1;
				}
			}
		};

		static std::vector<std::pair<int, const char*>> cayoPericoHeistDifficulty = {
			{126823, "Normal"},
			{131055, "Hard"}
		};
		static ListCommand _CayoPericoHeistDifficulty{"cayopericoheistdifficulty", "Difficulty", "Heist difficulty", cayoPericoHeistDifficulty, 126823};

		static std::vector<std::pair<int, const char*>> cayoPericoHeistPrimaryTarget = {
			{5, "Panther Statue"},
			{3, "Pink Diamond"},
			{4, "Madrazo Files"},
			{2, "Bearer Bonds"},
			{1, "Ruby Necklace"},
			{0, "Sinsimito Tequila"}
		};
		static ListCommand _CayoPericoHeistPrimaryTarget{"cayopericoheistprimarytarget", "Primary Target", "Primary target", cayoPericoHeistPrimaryTarget, 5};

		static std::vector<std::pair<int, const char*>> cayoPericoHeistWeapon = {
			{1, "Aggressor"},
			{2, "Conspirator"},
			{3, "Crack Shot"},
			{4, "Saboteur"},
			{5, "Marksman"}
		};
		static ListCommand _CayoPericoHeistWeapon{"cayopericoheistweapon", "Weapon", "Weapon category", cayoPericoHeistWeapon, 1};

		static void RefreshPlanningBoard()
		{
			ScriptMgr::Yield(500ms);
			if (auto thread = Scripts::FindScriptThread("heist_island_planning"_J))
				*ScriptLocal(thread, 1580).As<int*>() = 2;
		}

		class ApplySecondaryLoot : public Command
		{
			std::mutex m_Mutex;
			SecondaryLoot m_Loot;

			void SaveState(nlohmann::json& value) override
			{
				value = Get();
			}

			void LoadState(nlohmann::json& value) override
			{
				try
				{
					const auto saved = value.get<SecondaryLoot>();
					if (saved.Valid())
					{
						std::lock_guard lock(m_Mutex);
						m_Loot = saved;
					}
				}
				catch (const nlohmann::json::exception&)
				{
					LOG(WARNING) << "Invalid Cayo Perico secondary loot settings";
				}
			}

			void OnCall() override
			{
				if (Apply())
				{
					RefreshPlanningBoard();
					Notifications::Show("Cayo Perico Heist", "Secondary loot updated. Reopen the planning screen to check it.", NotificationType::Success);
				}
			}

		public:
			using Command::Command;

			SecondaryLoot Get()
			{
				std::lock_guard lock(m_Mutex);
				return m_Loot;
			}

			void Set(const SecondaryLoot& loot)
			{
				if (!loot.Valid())
					return;
				std::lock_guard lock(m_Mutex);
				m_Loot = loot;
				MarkDirty();
			}

			bool Apply()
			{
				int slot = -1;
				if (!NETWORK::NETWORK_IS_SESSION_STARTED() || NETWORK::NETWORK_IS_IN_TRANSITION()
				    || NETWORK::NETWORK_IS_ACTIVITY_SESSION() || !STATS::STAT_GET_INT("MPPLY_LAST_MP_CHAR"_J, &slot, -1)
				    || (slot != 0 && slot != 1))
				{
					Notifications::Show("Cayo Perico Heist", "Return to Freemode before applying Cayo Perico loot.", NotificationType::Warning);
					return false;
				}

				const auto loot = Get();
				const auto prefix = std::format("MP{}_H4LOOT_", slot);
				struct Change
				{
					joaat_t hash;
					int desired;
					int previous;
				};
				std::vector<Change> changes;
				changes.reserve(23);
				const auto write = [&](const std::string& field, int amount) {
					changes.push_back({Joaat(prefix + field), amount, 0});
				};
				const auto place = [&](const std::string& field, int mask) {
					write(field, mask);
					write(field + "_SCOPED", mask);
				};

				// Write zero masks too, so changing a table also clears its old contents.
				constexpr std::array types{"CASH", "COKE", "WEED", "GOLD"};
				for (std::size_t i = 0; i < types.size(); ++i)
				{
					const auto type = static_cast<Loot>(i + 1);
					const std::string name = types[i];
					place(name + "_I", SecondaryLoot::Mask(loot.island, type));
					place(name + "_C", SecondaryLoot::Mask(loot.compound, type));
					write(name + "_V", loot.values[i]);
				}
				place("PAINT", SecondaryLoot::Mask(loot.paintings, true));
				write("PAINT_V", loot.values.back());

				// Read the entire layout first so a failed write need not leave
				// different masks on the planning screen and in the heist.
				for (auto& change : changes)
				{
					if (!STATS::STAT_GET_INT(change.hash, &change.previous, -1))
					{
						Notifications::Show("Cayo Perico Heist", "Cannot read the current loot. No changes made.", NotificationType::Warning);
						return false;
					}
				}
				const auto setAndCheck = [](joaat_t hash, int amount) {
					int actual = 0;
					return STATS::STAT_SET_INT(hash, amount, TRUE) && STATS::STAT_GET_INT(hash, &actual, -1) && actual == amount;
				};
				for (auto it = changes.begin(); it != changes.end(); ++it)
				{
					if (it->previous == it->desired || setAndCheck(it->hash, it->desired))
						continue;

					bool restored = true;
					for (auto undo = changes.begin(); undo <= it; ++undo)
					{
						int current = 0;
						if (undo->previous == undo->desired || (STATS::STAT_GET_INT(undo->hash, &current, -1) && current == undo->previous))
							continue;
						if (!setAndCheck(undo->hash, undo->previous))
							restored = false;
					}
					if (restored)
						Notifications::Show("Cayo Perico Heist", "Could not apply loot. Previous loot restored.", NotificationType::Warning);
					else
						Notifications::Show("Cayo Perico Heist", "Some secondary loot changes could not be verified. Check the planning screen.", NotificationType::Warning);
					return false;
				}
				return true;
			}
		};

		static ApplySecondaryLoot _ApplySecondaryLoot{"cayopericoheistapplyloot", "Apply Secondary Loot Only", "Updates loot locations, intel and unit values without changing the primary target or prep progress."};

		SecondaryLoot GetSecondaryLoot()
		{
			return _ApplySecondaryLoot.Get();
		}

		void SetSecondaryLoot(const SecondaryLoot& loot)
		{
			_ApplySecondaryLoot.Set(loot);
		}

		class Setup : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (!_ApplySecondaryLoot.Apply())
					return;
				Stats::SetInt("MPX_H4CNF_TARGET", _CayoPericoHeistPrimaryTarget.GetState()); // Primary target
				Stats::SetInt("MPX_H4_PROGRESS", _CayoPericoHeistDifficulty.GetState()); // Difficulty
				Stats::SetInt("MPX_H4CNF_BS_GEN", 262143);
				Stats::SetInt("MPX_H4CNF_BS_ENTR", 63);
				Stats::SetInt("MPX_H4CNF_BS_ABIL", 63);
				Stats::SetInt("MPX_H4CNF_WEP_DISRP", 3);
				Stats::SetInt("MPX_H4CNF_ARM_DISRP", 3);
				Stats::SetInt("MPX_H4CNF_HEL_DISRP", 3);
				Stats::SetInt("MPX_H4CNF_APPROACH", -1);
				Stats::SetInt("MPX_H4CNF_BOLTCUT", 4424);
				Stats::SetInt("MPX_H4CNF_UNIFORM", 5256);
				Stats::SetInt("MPX_H4CNF_GRAPPEL", 5156);
				Stats::SetInt("MPX_H4_MISSIONS", -1);
				Stats::SetInt("MPX_H4CNF_WEAPONS", _CayoPericoHeistWeapon.GetState()); // Weapon
				Stats::SetInt("MPX_H4CNF_TROJAN", 5);
				Stats::SetInt("MPX_H4_PLAYTHROUGH_STATUS", 100);

				RefreshPlanningBoard();
			}
		};

		static IntCommand _CayoPericoHeistPrimaryTargetValue{"cayopericoheistprimarytargetvalue", "Primary Target Value", "Updates primary target value", std::nullopt, std::nullopt, 0};

		class SetPrimaryTargetValue : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				auto primary_target = Stats::GetInt("MPX_H4CNF_TARGET");

				switch (primary_target)
				{
				case 0:
				{
					static Tunable tunable{"IH_PRIMARY_TARGET_VALUE_TEQUILA"_J};
					if (tunable.IsReady())
						tunable.Set(_CayoPericoHeistPrimaryTargetValue.GetState());
					break;
				}
				case 1:
				{
					static Tunable tunable{"IH_PRIMARY_TARGET_VALUE_PEARL_NECKLACE"_J};
					if (tunable.IsReady())
						tunable.Set(_CayoPericoHeistPrimaryTargetValue.GetState());
					break;
				}
				case 2:
				{
					static Tunable tunable{"IH_PRIMARY_TARGET_VALUE_BEARER_BONDS"_J};
					if (tunable.IsReady())
						tunable.Set(_CayoPericoHeistPrimaryTargetValue.GetState());
					break;
				}
				case 3:
				{
					static Tunable tunable{"IH_PRIMARY_TARGET_VALUE_PINK_DIAMOND"_J};
					if (tunable.IsReady())
						tunable.Set(_CayoPericoHeistPrimaryTargetValue.GetState());
					break;
				}
				case 4:
				{
					static Tunable tunable{"IH_PRIMARY_TARGET_VALUE_MADRAZO_FILES"_J};
					if (tunable.IsReady())
						tunable.Set(_CayoPericoHeistPrimaryTargetValue.GetState());
					break;
				}
				case 5:
				{
					static Tunable tunable{"IH_PRIMARY_TARGET_VALUE_SAPPHIRE_PANTHER_STATUE"_J};
					if (tunable.IsReady())
						tunable.Set(_CayoPericoHeistPrimaryTargetValue.GetState());
					break;
				}
				default: break;
				}
			}
		};

		static IntCommand _CayoPericoHeistSecondaryTakeValue{"cayopericoheistsecondarytakevalue", "Secondary Take Value", "Updates secondary take value", std::nullopt, std::nullopt, 0};

		class SetSecondaryTakeValue : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (auto thread = Scripts::FindScriptThread("fm_mission_controller_2020"_J))
					*ScriptLocal(thread, 59986).At(1376).At(53).As<int*>() = _CayoPericoHeistSecondaryTakeValue.GetState();
			}
		};

		class SkipHacking : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (auto thread = Scripts::FindScriptThread("fm_mission_controller_2020"_J))
					*ScriptLocal(thread, 26619).As<int*>() = 5;
			}
		};

		class CutSewer : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (auto thread = Scripts::FindScriptThread("fm_mission_controller_2020"_J))
					*ScriptLocal(thread, 31511).As<int*>() = 6;
			}
		};

		class CutGlass : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (auto thread = Scripts::FindScriptThread("fm_mission_controller_2020"_J))
					*ScriptLocal(thread, 32751).At(3).As<float*>() = 100.0f;
			}
		};

		class TakePrimaryTarget : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (auto thread = Scripts::FindScriptThread("fm_mission_controller_2020"_J))
				{
					auto ped = Self::GetPed();

					if (!ped)
						return;

					auto pos = ped.GetPosition();
					auto heading = ped.GetHeading();
					auto primary_target = Stats::GetInt("MPX_H4CNF_TARGET");

					FiberPool::Push([&] {
						TASK::TASK_GO_STRAIGHT_TO_COORD(ped.GetHandle(), 5006.917, -5755.931, 15.484, 1.0, 3, 15, 5);

						switch (primary_target)
						{
						case 0:
						case 1:
						case 3:
						case 5:
							*ScriptLocal(thread, 32750).As<int*>() = 5;
							*ScriptLocal(thread, 32751).As<int*>() = 3;
							break;
						case 2:
						case 4:
							*ScriptLocal(thread, 32725).As<int*>() = 7;
							break;
						default: break;
						}

						ScriptMgr::Yield(4000ms);

						TASK::TASK_GO_STRAIGHT_TO_COORD(ped.GetHandle(), pos.x, pos.y, pos.z, 1.0, 3, heading, 5);
					});
				}
			}
		};

		class TakeSecondaryTarget : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (auto thread = Scripts::FindScriptThread("fm_mission_controller_2020"_J))
					*ScriptLocal(thread, 29373).At(11).As<int*>() = 3;
					PAD::SET_CONTROL_VALUE_NEXT_FRAME(0, 219, 1.0);
			}
		};

		class SoloMantrap : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (auto thread = Scripts::FindScriptThread("fm_mission_controller_2020"_J))
				{
					*ScriptLocal(thread, 69374).At(0, 293).At(236).As<int*>() = 7;
					ScriptMgr::Yield(200ms);
					*ScriptLocal(thread, 21215).As<int*>() = 1;
				}
			}
		};

		class InstantFinish : public Command
		{
			using Command::Command;

			virtual void OnCall() override
			{
				if (auto thread = Scripts::FindScriptThread("fm_mission_controller_2020"_J))
				{
					Scripts::ForceScriptHost(thread);
					ScriptMgr::Yield(500ms);

					*ScriptLocal(thread, 56504).As<int*>() = 9;
					*ScriptLocal(thread, 56504).At(1776).At(0, 1).As<int*>() = 50;
				}
			}
		};

		static SetCuts _CayoPericoHeistSetCuts{"cayopericoheistsetcuts", "Set Cuts", "Sets heist cut"};
		static ForceReady _CayoPericoHeistForceReady{"cayopericoheistforceready", "Force Ready", "Forces all players to be ready"};
		static Setup _CayoPericoHeistSetup{"cayopericoheistsetup", "Setup", "Sets up cayo perico heist"};
		static SetPrimaryTargetValue _CayoPericoHeistSetPrimaryTargetValue{"cayopericoheistsetprimarytargetvalue", "Set Primary Target Value", "Updates primary target value"};
		static SetSecondaryTakeValue _CayoPericoHeistSetSecondaryTakeValue{"cayopericoheistsetsecondarytakevalue", "Set Secondary Take Value", "Updates secondary take value"};
		static SkipHacking _CayoPericoHeistSkipHacking{"cayopericoheistskiphacking", "Skip Hacking", "Skips hacking process"};
		static CutSewer _CayoPericoHeistCutSewer{"cayopericoheistcutsewer", "Cut Sewer", "Cuts the sewer"};
		static CutGlass _CayoPericoHeistCutGlass{"cayopericoheistcutglass", "Cut Glass", "Cuts the glass"};
		static SoloMantrap _CayoPericoHeistSoloMantrap{"cayopericoheistsolomantrap", "Solo Mantrap", "Skips card swiping process"};
		static TakePrimaryTarget _CayoPericoHeistTakePrimaryTarget{"cayopericoheisttakeprimarytarget", "Take Primary Target", "Takes primary target"};
		static TakeSecondaryTarget _CayoPericoHeistTakeSecondaryTarget{"cayopericoheisttakesecondarytarget", "Take Secondary Target", "Takes secondary target"};
		static InstantFinish _CayoPericoHeistInstantFinish{"cayopericoheistinstantfinish", "Instant Finish", "Instantly passes the heist"};
	}
}
