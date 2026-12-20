#include "MissionGuide.hpp"

#include "core/backend/FiberPool.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/Commands.hpp"
#include "core/frontend/Notifications.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/settings/IStateSerializer.hpp"
#include "game/frontend/items/Items.hpp"
#include "game/gta/Natives.hpp"
#include "types/blip/BlipSprite.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cfloat>
#include <cmath>
#include <mutex>
#include <span>
#include <unordered_map>

namespace YimMenu::Submenus
{
	namespace
	{
		struct Mission
		{
			const char* title;
			const char* section = nullptr;
			std::array<const char*, 3> requiredAwards{};
			const char* alternateAward = nullptr;

			constexpr bool IsConfirmed(auto&& earned) const
			{
				if (alternateAward && earned(alternateAward))
					return true;
				return requiredAwards.front() && std::all_of(requiredAwards.begin(), requiredAwards.end(),
				    [&](const char* name) { return !name || earned(name); });
			}
		};

		// Historical award coverage in menu order: 8/8, 6/6, 5/5, 11/11,
		// 0/9, 0/6, 6/6, 0/6, 6/13. An absent award never proves failure.
		// Award conditions (Stats > Awards) and series-specific requirements:
		// https://thegta.wiki/wiki/awards/
		// https://thegta.wiki/wiki/contracts-mission-series/
		// https://thegta.wiki/wiki/the-cluckin-bell-farm-raid/
		// https://thegta.wiki/wiki/salvage-yard-robberies/
		// https://thegta.wiki/wiki/first-dose/ and https://thegta.wiki/wiki/last-dose/
		// https://thegta.wiki/wiki/the-contract-dr-dre/

		// The three middle Last Dose awards appear in different orders in
		// reference lists. Only credit this block when all three are present.
		constexpr std::array LastDoseChecks = {"AWD_ATTACKINVEST", "AWD_RESCUECOOK", "AWD_DRUGTRIPREHAB"};

		constexpr Mission Shop[] = {
		    {"The Bank Contract", nullptr, {"AWD_FLEECA_BANK"}},
		    {"The Data Contract", nullptr, {"AWD_BUNKER_RAID"}},
		    {"The Superdollar Deal", nullptr, {"AWD_MILITARY_CONVOY"}},
		    {"The Prison Contract", nullptr, {"AWD_BOLINGBROKE_ASS"}},
		    {"The Agency Deal", nullptr, {"AWD_IAA_RAID"}},
		    {"The E.C.U. Job", nullptr, {"AWD_FREIGHT_TRAIN"}},
		    {"The Lost Contract", nullptr, {"AWD_METH_JOB"}},
		    {"The Union Depository Contract", nullptr, {"AWD_UNION_DEPOSITORY"}},
		};

		// Best Laid Plans requires every setup as leader. The finale award
		// alone is not used to infer that any preparation has been played.
		constexpr Mission Farm[] = {
		    {"Slush Fund", nullptr, {"AWD_BOLINGBROKE"}, "AWD_GETTING_SET_UP"},
		    {"Breaking and Entering", nullptr, {"AWD_GETTING_SET_UP"}},
		    {"Concealed Weapons", nullptr, {"AWD_GETTING_SET_UP"}},
		    {"Hit and Run", nullptr, {"AWD_GETTING_SET_UP"}},
		    {"Disorganized Crime", nullptr, {"AWD_GETTING_SET_UP"}},
		    {"Scene of the Crime", nullptr, {"AWD_CHICKEN_FACTORY_RAID"}, "AWD_HELPING_HAND2"},
		};

		constexpr Mission Salvage[] = {
		    {"The Gangbanger Robbery", nullptr, {"AWD_MISSION_ROW_ROBBERY"}},
		    {"The Cargo Ship Robbery", nullptr, {"AWD_CARGO_SHIP_ROBBERY"}},
		    {"The Duggan Robbery", nullptr, {"AWD_MAZE_BANK_ROBBERY"}},
		    {"The Podium Robbery", nullptr, {"AWD_DIAMOND_CASINO_ROBBERY"}},
		    {"The McTony Robbery", nullptr, {"AWD_SUBMARINE_ROBBERY"}},
		};

		constexpr Mission DrugWars[] = {
		    {"Welcome to the Troupe", "First Dose", {"AWD_ACELIQUOR"}, "AWD_BACKUPB"},
		    {"Designated Driver", nullptr, {"AWD_TRUCKAMBUSH"}, "AWD_BACKUPB"},
		    {"Fatal Incursion", nullptr, {"AWD_LOSTCAMPREV"}, "AWD_BACKUPB"},
		    {"Uncontrolled Substance", nullptr, {"AWD_ACIDTRIP"}, "AWD_BACKUPB"},
		    {"Make War Not Love", nullptr, {"AWD_HIPPYRIVALS"}, "AWD_BACKUPB"},
		    {"Off the Rails", nullptr, {"AWD_TRAINCRASH"}, "AWD_BACKUPB"},
		    {"This Is an Intervention", "Last Dose", {"AWD_WAREHODEFEND"}, "AWD_BACKUPB2"},
		    {"Unusual Suspects", nullptr, LastDoseChecks, "AWD_BACKUPB2"},
		    {"FriedMind", nullptr, LastDoseChecks, "AWD_BACKUPB2"},
		    {"Checking In", nullptr, LastDoseChecks, "AWD_BACKUPB2"},
		    {"BDKD", nullptr, {"AWD_CARGOPLANE"}, "AWD_BACKUPB2"},
		};

		constexpr Mission Mercenaries[] = {
		    {"Reporting for Duty", "Project Overthrow"},
		    {"Falling In"},
		    {"On Parade"},
		    {"Breaking Ranks"},
		    {"Unconventional Warfare"},
		    {"Shock & Awe"},
		    {"Direct Action", "LSA Operations"},
		    {"Surgical Strike"},
		    {"Whistleblower"},
		};

		constexpr Mission ULP[] = {
		    {"ULP - Intelligence"},
		    {"ULP - Counterintelligence"},
		    {"ULP - Extraction"},
		    {"ULP - Asset Seizure"},
		    {"ULP - Operation Paper Trail"},
		    {"ULP - Cleanup"},
		};

		constexpr Mission Casino[] = {
		    {"Loose Cheng", nullptr, {"AWD_FIRST_TIME1"}},
		    {"House Keeping", nullptr, {"AWD_FIRST_TIME2"}},
		    {"Strong Arm Tactics", nullptr, {"AWD_FIRST_TIME3"}},
		    {"Play to Win", nullptr, {"AWD_FIRST_TIME4"}},
		    {"Bad Beat", nullptr, {"AWD_FIRST_TIME5"}},
		    {"Cashing Out", nullptr, {"AWD_FIRST_TIME6"}},
		};

		constexpr Mission Yacht[] = {
		    {"Overboard"},
		    {"Salvage"},
		    {"All Hands"},
		    {"Icebreaker"},
		    {"Bon Voyage"},
		    {"D-Day"},
		};

		constexpr Mission Dre[] = {
		    {"On Course", nullptr, {"AWD_TEEING_OFF"}},
		    {"Data Recovery"},
		    {"The Nightclub", "Nightlife Leak"},
		    {"The Marina"},
		    {"Nightlife Leak - Finale", nullptr, {"AWD_PARTY_NIGHT"}},
		    {"The Country Club", "High Society Leak"},
		    {"Guest List"},
		    {"High Society Leak - Finale", nullptr, {"AWD_BILLIONAIRE_GAMES"}},
		    {"Davis", "South Central Leak"},
		    {"The Ballas"},
		    {"South Central Leak - Finale", nullptr, {"AWD_HOOD_PASS"}},
		    {"Studio Time", "Contract Finale", {"AWD_STUDIO_TOUR"}},
		    {"Don't Fuck With Dre", nullptr, {"AWD_DONT_MESS_DRE"}},
		};

		struct Series
		{
			const char* title;
			std::span<const Mission> missions;
			const char* entry;
			std::array<BlipSprite, 4> markers;
		};

		// Each list uses its common entry point. Dax replaces Ron after the
		// opening mission. The Avenger is RADAR_NHP_VEH1 in BlipSprite.
		constexpr Series Guide[] = {
		    {"Auto Shop Contracts", Shop,
		        "Use the job board upstairs in your Auto Shop. Three contracts are offered at a time.",
		        {BlipSprite::RADAR_AUTO_SHOP_PROPERTY}},
		    {"Cluckin' Bell Farm Raid", Farm,
		        "After Vincent calls, meet him at the V outside Vespucci Police Station.",
		        {BlipSprite::RADAR_VINCENT}},
		    {"Salvage Yard Robberies", Salvage,
		        "Use the computer in your Salvage Yard. Available targets rotate weekly.",
		        {BlipSprite::RADAR_SALVAGE_YARD}},
		    {"Los Santos Drug Wars", DrugWars,
		        "Meet Ron at Ace Liquor in Sandy Shores. For later missions, visit Dax at the Freakshop.",
		        {BlipSprite::RADAR_WAREHOUSE_JUGGALO_DAX, BlipSprite::RADAR_DAX_OVERLAY, BlipSprite::RADAR_RON, BlipSprite::RADAR_WAREHOUSE_JUGGALO}},
		    {"San Andreas Mercenaries", Mercenaries,
		        "Request your Avenger, then use its Operations Terminal. You can also call Charlie for LSA Operations.",
		        {BlipSprite::RADAR_NHP_VEH1}},
		    {"ULP Missions", ULP,
		        "After Agent ULP calls, meet him at the U marker by IAA Headquarters in Pillbox Hill.",
		        {BlipSprite::RADAR_AGENT_ULP}},
		    {"Casino Story Missions", Casino,
		        "To host, own a Casino Penthouse and meet Ms. Baker at the casino's management office.",
		        {BlipSprite::RADAR_CASINO}},
		    {"A Superyacht Life", Yacht,
		        "For the Los Santos Summer Special missions, talk to the captain on your yacht's bridge or call him.",
		        {BlipSprite::RADAR_YACHT}},
		    {"The Dr. Dre Contract", Dre,
		        "Complete a Security Contract, then meet Franklin at the golf club. Continue from the Agency computer.",
		        {BlipSprite::RADAR_AGENCY}},
		};

		static_assert(!Farm[1].IsConfirmed([](std::string_view award) { return award == "AWD_CHICKEN_FACTORY_RAID"; }));
		static_assert(Farm[5].IsConfirmed([](std::string_view award) { return award == "AWD_HELPING_HAND2"; }));
		static_assert(!DrugWars[7].IsConfirmed([](std::string_view award) { return award == "AWD_RESCUECOOK"; }));
		static_assert(!Dre[1].IsConfirmed([](const char*) { return true; }));

		// Only permanent, character-specific completion awards count. Current
		// missions, cooldowns, timestamps and the weekly selection are not evidence.
		using ProgressClock = std::chrono::steady_clock;
		constexpr int SharedProfile = 2;
		struct Progress
		{
			size_t group;
			int slot = -1;
			std::vector<bool> confirmed;
			ProgressClock::time_point sampled = ProgressClock::now();
		};

		int ActiveCharacter()
		{
			int slot = -1;
			if (!NETWORK::NETWORK_IS_SESSION_STARTED() || NETWORK::NETWORK_IS_IN_TRANSITION()
			    || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS()
			    || !STATS::STAT_GET_INT("MPPLY_LAST_MP_CHAR"_J, &slot, -1) || slot < 0 || slot > 1)
				return -1;
			return slot;
		}

		Progress ReadProgress(size_t group)
		{
			Progress result{group, ActiveCharacter()};
			if (result.slot < 0)
				return result;

			std::unordered_map<std::string_view, bool> awards;
			auto earned = [&](const char* name) {
				auto [entry, inserted] = awards.try_emplace(name, false);
				if (inserted)
				{
					const auto stat = Joaat(std::format("MP{}_{}", result.slot, name));
					BOOL value = FALSE;
					entry->second = STATS::STAT_GET_BOOL(stat, &value, -1) && value == TRUE;
				}
				return entry->second;
			};

			for (const auto& mission : Guide[group].missions)
				result.confirmed.push_back(mission.IsConfirmed(earned));
			if (result.slot != ActiveCharacter())
				return Progress{group};
			return result;
		}

		std::shared_ptr<const Progress> GetProgress(size_t group)
		{
			// Poll only while this page is visible. Discard stale replies when
			// switching categories, closing the menu or pausing script processing.
			static std::atomic<std::shared_ptr<const Progress>> snapshot;
			static std::atomic_bool pending = false;
			static int lastFrame = -1;
			const int frame = ImGui::GetFrameCount();
			const auto now = ProgressClock::now();
			auto current = snapshot.load();
			if (current && (frame > lastFrame + 1 || current->group != group || now - current->sampled > 1s))
			{
				snapshot.store(nullptr);
				current.reset();
			}
			lastFrame = frame;
			if ((!current || now - current->sampled >= 500ms) && !pending.exchange(true))
			{
				FiberPool::Push([group] {
					snapshot.store(std::make_shared<Progress>(ReadProgress(group)));
					pending = false;
				});
			}
			return current;
		}

		// Keep old, unattributed checkmarks at their original keys. New character
		// lists use separate slots. Automatic results are never written to disk.
		class MissionChecklist final : public IStateSerializer
		{
			using Profile = std::array<std::vector<bool>, std::size(Guide)>;
			std::mutex m_Mutex;
			std::array<Profile, SharedProfile + 1> m_Profiles;

			static void SaveProfile(nlohmann::json& state, const Profile& profile)
			{
				for (size_t i = 0; i < profile.size(); ++i)
				{
					auto& saved = state[Guide[i].title];
					saved = nlohmann::json::object();
					for (size_t j = 0; j < profile[i].size(); ++j)
						if (profile[i][j])
							saved[Guide[i].missions[j].title] = true;
				}
			}

			static void LoadProfile(const nlohmann::json& state, Profile& profile)
			{
				for (size_t i = 0; i < profile.size(); ++i)
				{
					auto& marks = profile[i];
					marks.assign(Guide[i].missions.size(), false);
					const auto saved = state.find(Guide[i].title);
					if (saved == state.end() || !saved->is_object())
						continue;
					for (size_t j = 0; j < marks.size(); ++j)
					{
						const auto mark = saved->find(Guide[i].missions[j].title);
						marks[j] = mark != saved->end() && mark->is_boolean() && mark->get<bool>();
					}
				}
			}

		public:
			MissionChecklist() : IStateSerializer("mission_guide")
			{
				for (auto& profile : m_Profiles)
					LoadProfile({}, profile);
			}

			std::vector<bool> Get(int profile, size_t group)
			{
				std::lock_guard lock(m_Mutex);
				return m_Profiles[profile][group];
			}

			void Update(int profile, size_t group, const std::vector<bool>& marks)
			{
				std::lock_guard lock(m_Mutex);
				m_Profiles[profile][group] = marks;
				MarkStateDirty();
			}

			void SaveStateImpl(nlohmann::json& state) override
			{
				std::lock_guard lock(m_Mutex);
				SaveProfile(state, m_Profiles[SharedProfile]);
				for (int slot = 0; slot < SharedProfile; ++slot)
				{
					auto& saved = state[std::format("slot_{}", slot)];
					saved = nlohmann::json::object();
					SaveProfile(saved, m_Profiles[slot]);
				}
			}

			void LoadStateImpl(nlohmann::json& state) override
			{
				std::lock_guard lock(m_Mutex);
				LoadProfile(state, m_Profiles[SharedProfile]);
				for (int slot = 0; slot < SharedProfile; ++slot)
				{
					const auto saved = state.find(std::format("slot_{}", slot));
					LoadProfile(saved == state.end() ? nlohmann::json{} : *saved, m_Profiles[slot]);
				}
			}
		};

		MissionChecklist g_Checklist;

		void MarkEntry(const Series& series)
		{
			FiberPool::Push([markers = series.markers] {
				if (!NETWORK::NETWORK_IS_SESSION_STARTED() || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS())
				{
					Notifications::Show("Mission Guide", "Please join GTA Online.", NotificationType::Warning);
					return;
				}

				// That separate command consumes any waypoint, including one set by this guide.
				if (auto* autoTeleport = Commands::GetCommand<BoolCommand>("autotptowaypoint"_J); autoTeleport && autoTeleport->GetState())
				{
					Notifications::Show("Mission Guide", "Turn off Auto Teleport to Waypoint first.", NotificationType::Warning);
					return;
				}

				for (auto marker : markers)
				{
					const int sprite = static_cast<int>(marker);
					if (!sprite)
						break;
					const auto blip = HUD::GET_FIRST_BLIP_INFO_ID(sprite);
					if (!HUD::DOES_BLIP_EXIST(blip))
						continue;
					const auto next = HUD::GET_NEXT_BLIP_INFO_ID(sprite);
					if (blip != next && HUD::DOES_BLIP_EXIST(next))
					{
						Notifications::Show("Mission Guide", "Several markers match. Select your own on the map.", NotificationType::Warning);
						return;
					}
					const auto pos = HUD::GET_BLIP_COORDS(blip);
					if (!std::isfinite(pos.x) || !std::isfinite(pos.y) || (pos.x == 0.0f && pos.y == 0.0f))
						continue;

					HUD::SET_NEW_WAYPOINT(pos.x, pos.y);
					Notifications::Show("Mission Guide", "Entry marked on the map.", NotificationType::Success);
					return;
				}

				Notifications::Show("Mission Guide", "No entry marker found. Check the instructions and your map settings.", NotificationType::Warning);
			});
		}

		void DrawGuide()
		{
			static size_t current = 0;
			ImGui::SetNextItemWidth(-FLT_MIN);
			if (ImGui::BeginCombo("##missionSeries", TR(Guide[current].title), ImGuiComboFlags_HeightLarge))
			{
				for (size_t i = 0; i < std::size(Guide); ++i)
				{
					if (ImGui::Selectable(TR(Guide[i].title), current == i))
						current = i;
					if (current == i)
						ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}

			const auto& series = Guide[current];
			ImGui::PushID(series.title);
			ImGui::TextWrapped("%s", TR(series.entry));
			if (ImGui::Button(TR("Set as waypoint"), ImVec2(-FLT_MIN, 0)))
				MarkEntry(series);

			const auto live = GetProgress(current);
			ImGui::Spacing();
			if (!live)
			{
				ImGui::TextDisabled("%s", TR("Checking character..."));
				ImGui::PopID();
				return;
			}

			static bool showShared = false;
			if (live->slot >= 0)
				ImGui::Checkbox(TR("Shared manual list"), &showShared);
			else
				ImGui::TextDisabled("%s", TR("Online character unavailable"));
			const bool shared = live->slot < 0 || showShared;
			const int profile = shared ? SharedProfile : live->slot;
			ImGui::PushID(profile);
			auto marks = g_Checklist.Get(profile, current);
			size_t confirmed = 0;
			size_t manual = 0;
			for (size_t i = 0; i < marks.size(); ++i)
			{
				if (!shared && live->confirmed[i])
					++confirmed;
				else if (marks[i])
					++manual;
			}
			const auto progress = Localization::Format("Completion history {} / {}", confirmed + manual, marks.size());
			ImGui::ProgressBar(static_cast<float>(confirmed + manual) / marks.size(), ImVec2(-FLT_MIN, 0), progress.c_str());
			if (shared)
				ImGui::TextWrapped("%s", TR("Shared manual list, including marks from older versions. No character awards are counted here."));
			else
			{
				const auto summary = Localization::Format("Character {} · {} confirmed · {} manual", live->slot + 1, confirmed, manual);
				ImGui::TextWrapped("%s", summary.c_str());
				const bool supported = std::any_of(series.missions.begin(), series.missions.end(),
				    [](const Mission& mission) { return mission.requiredAwards.front() != nullptr; });
				ImGui::PushTextWrapPos(0.0f);
				ImGui::TextDisabled("%s", supported
				    ? TR("Awards confirm past completions. Some require leading a mission or finishing a set.")
				    : TR("No reliable mission awards for this series. Record completions manually."));
				ImGui::PopTextWrapPos();
			}

			for (size_t i = 0; i < series.missions.size(); ++i)
			{
				const auto& mission = series.missions[i];
				if (mission.section)
					ImGui::SeparatorText(TR(mission.section));

				// Never overwrite a manual mark when the character earns an award.
				ImGui::PushID(mission.title);
				const bool verified = !shared && live->confirmed[i];
				bool checked = verified || marks[i];
				ImGui::BeginDisabled(verified);
				ImGui::Checkbox("##completed", &checked);
				ImGui::EndDisabled();
				ImGui::SameLine();
				ImGui::AlignTextToFramePadding();
				if (verified)
					ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_SliderGrab), "%s", TR("Confirmed"));
				else
					ImGui::TextDisabled("%s", marks[i] ? TR("Manual") : TR("Unconfirmed"));
				ImGui::SameLine();
				ImGui::TextWrapped("%s", TR(mission.title));
				if (ImGui::IsItemClicked())
					checked = !checked;
				if (!verified && checked != marks[i])
				{
					marks[i] = checked;
					g_Checklist.Update(profile, current, marks);
				}
				ImGui::PopID();
			}

			ImGui::Spacing();
			ImGui::BeginDisabled(std::none_of(marks.begin(), marks.end(), [](bool mark) { return mark; }));
			if (ImGui::Button(TR("Reset manual marks"), ImVec2(-FLT_MIN, 0)))
				ImGui::OpenPopup("##resetChecklist");
			ImGui::EndDisabled();
			if (ImGui::BeginPopup("##resetChecklist"))
			{
				ImGui::TextUnformatted(TR("Clear manual marks for this group?"));
				if (ImGui::Button(TR("Clear")))
				{
					std::fill(marks.begin(), marks.end(), false);
					g_Checklist.Update(profile, current, marks);
					ImGui::CloseCurrentPopup();
				}
				ImGui::SameLine();
				if (ImGui::Button(TR("Cancel")))
					ImGui::CloseCurrentPopup();
				ImGui::EndPopup();
			}
			ImGui::PopID();
			ImGui::PopID();
		}
	}

	std::shared_ptr<Category> BuildMissionGuideMenu()
	{
		auto guide = std::make_shared<Category>("Mission Guide");
		guide->AddItem(std::make_shared<ImGuiItem>(DrawGuide));
		return guide;
	}
}
