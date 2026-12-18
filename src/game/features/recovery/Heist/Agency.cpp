#include "core/commands/Command.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/gta/Natives.hpp"
#include "types/script/globals/GPBD_FM.hpp"

#include <array>
#include <optional>

namespace YimMenu::Features::Agency
{
	// The VIP contract uses a separate progress bitset for each online character.
	static constexpr auto StoryStats = std::to_array({"MP0_FIXER_STORY_BS"_J, "MP1_FIXER_STORY_BS"_J});
	static constexpr int FinaleProgress = -1;
	static std::array<std::optional<int>, StoryStats.size()> previousProgress;

	class SetProgress : public Command
	{
		bool m_Restore;

		void OnCall() override
		{
			if (!NETWORK::NETWORK_IS_SESSION_STARTED() || NETWORK::NETWORK_IS_IN_TRANSITION()
			    || NETWORK::NETWORK_IS_ACTIVITY_SESSION() || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS()
			    || !SCRIPT::GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH("freemode"_J))
			{
				Notifications::Show("Agency", "Return to Freemode before changing the Dr. Dre contract.", NotificationType::Warning);
				return;
			}

			const int player = PLAYER::PLAYER_ID();
			auto freemode = GPBD_FM::Get();
			if (!freemode || player < 0 || player >= 32 || freemode->Entries[player].PropertyData.FixerHQData.Index <= 0)
			{
				Notifications::Show("Agency", "No Agency found for this character.", NotificationType::Warning);
				return;
			}

			int slot = -1;
			int current = 0;
			if (!STATS::STAT_GET_INT("MPPLY_LAST_MP_CHAR"_J, &slot, -1) || slot < 0 || slot >= static_cast<int>(StoryStats.size())
			    || !STATS::STAT_GET_INT(StoryStats[slot], &current, -1))
			{
				Notifications::Show("Agency", "Could not read the current character's Dr. Dre contract progress.", NotificationType::Error);
				return;
			}

			auto& backup = previousProgress[slot];
			// Never restore over progress that the game has since changed.
			if (current != FinaleProgress)
				backup.reset();
			if (m_Restore && !backup)
			{
				Notifications::Show("Agency", "No matching Dr. Dre progress to restore for this character.", NotificationType::Warning);
				return;
			}
			if (!m_Restore && current == FinaleProgress)
			{
				Notifications::Show("Agency", "Progress is already set. Check the yellow marker outside Franklin's office.");
				return;
			}

			const int target = m_Restore ? *backup : FinaleProgress;
			if (!STATS::STAT_SET_INT(StoryStats[slot], target, TRUE))
			{
				Notifications::Show("Agency", "Could not write Dr. Dre contract progress.", NotificationType::Error);
				return;
			}
			if (!m_Restore)
				backup = current;

			int result = 0;
			if (!STATS::STAT_GET_INT(StoryStats[slot], &result, -1) || result != target)
			{
				Notifications::Show("Agency", "Could not verify the change. Check the Agency before retrying.", NotificationType::Warning);
				return;
			}

			if (m_Restore)
			{
				backup.reset();
				Notifications::Show("Agency", "Restored the previous Dr. Dre contract progress.", NotificationType::Success);
			}
			else
			{
				Notifications::Show("Agency", "Progress updated. Start the finale at the yellow marker outside Franklin's office.", NotificationType::Success);
			}
		}

	public:
		SetProgress(const char* name, const char* label, const char* description, bool restore) :
		    Command(name, label, description),
		    m_Restore(restore)
		{
		}
	};

	static SetProgress _SkipPreps{"agencydrefinale", "Skip to Finale", "Sets the current character's Dr. Dre contract progress to the finale. Close the Agency computer first.", false};
	static SetProgress _Restore{"agencydrerestore", "Undo Skip", "Restores the previous progress while the menu is loaded, if the contract has not advanced.", true};
}
