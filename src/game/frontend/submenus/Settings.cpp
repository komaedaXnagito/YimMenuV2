#include "Settings.hpp"

#include "core/commands/Commands.hpp"
#include "core/commands/HotkeySystem.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/manager/styles/Compact/Compact.hpp"
#include "game/backend/Self.hpp"
#include "game/frontend/DeviceESP.hpp"
#include "game/frontend/items/Items.hpp"
#include "game/frontend/items/DrawHotkey.hpp"
#include "game/frontend/submenus/Settings/LuaScripts.hpp"
#include "game/frontend/submenus/Settings/GUISettings.hpp"

#include <algorithm>
#include <cctype>

namespace YimMenu::Submenus
{
	// TODO: refactor this
	static void Hotkeys()
	{
		ImGui::PushTextWrapPos(0.0f);
		ImGui::BulletText("%s", TR("Hold the button with the command name and enter a keystroke to change its hotkey"));
		ImGui::BulletText("%s", TR("If a command has an existing hotkey, clicking a bound key or Clear will remove it"));
		ImGui::PopTextWrapPos();

		ImGui::Spacing();

		static char hotkeyFilter[64]{};
		static bool boundOnly = false;
		const float available = ImGui::GetContentRegionAvail().x;
		const bool wrap = available < ImGui::GetFontSize() * 21.f;
		ImGui::SetNextItemWidth(wrap ? -1.f : std::min(available * .5f, ImGui::GetFontSize() * 15.f));
		ImGui::InputTextWithHint("##hotkey_filter", TR("Filter commands..."), hotkeyFilter, sizeof(hotkeyFilter));
		if (!wrap)
			ImGui::SameLine();
		ImGui::Checkbox(TR("Bound only"), &boundOnly);
		if (hotkeyFilter[0] != '\0')
		{
			ImGui::SameLine();
			auto clearBtn = Localization::TrWithId("Clear", "hkfilter");
			if (ImGui::Button(clearBtn.c_str()))
				hotkeyFilter[0] = '\0';
		}

		ImGui::Spacing();
		ImGui::Separator();
		ImGui::Spacing();

		// Several heists share labels such as Setup and Player 1.
		static std::map<std::pair<std::string, std::string>, CommandLink*> sortedCommands;
		static bool commandsSorted = []() {
			for (auto& [hash, command] : Commands::GetCommands())
			{
				if (auto it = g_HotkeySystem.m_CommandHotkeys.find(hash); it != g_HotkeySystem.m_CommandHotkeys.end())
					sortedCommands.emplace(std::make_pair(command->GetLabel(), command->GetName()), &it->second);
			}
			return true;
		}();

		std::string lowerFilter = hotkeyFilter;
		std::transform(lowerFilter.begin(), lowerFilter.end(), lowerFilter.begin(), [](unsigned char c) {
			return static_cast<char>(std::tolower(c));
		});

		HotkeySystem::SetBeingModifed(false);

		int shown = 0;
		for (auto& [key, link] : sortedCommands)
		{
			const auto& [name, id] = key;
			if (name.empty())
				continue;
			if (boundOnly && link->m_Chain.empty())
				continue;
			const char* group = Compact::CommandSection(id);
			const auto displayName = *group ? std::format("{} / {}", TR(group), TR(name)) : std::string(TR(name));
			if (!lowerFilter.empty())
			{
				std::string lowerEn = name + ' ' + id + ' ' + group;
				std::transform(lowerEn.begin(), lowerEn.end(), lowerEn.begin(), [](unsigned char c) {
					return static_cast<char>(std::tolower(c));
				});
				std::string lowerTr = displayName;
				std::transform(lowerTr.begin(), lowerTr.end(), lowerTr.begin(), [](unsigned char c) {
					return static_cast<char>(std::tolower(c));
				});
				if (lowerEn.find(lowerFilter) == std::string::npos && lowerTr.find(lowerFilter) == std::string::npos)
					continue;
			}
			DrawHotkey(link, displayName);
			++shown;
		}

		if (shown == 0)
		{
			ImGui::TextDisabled("%s", boundOnly ? TR("No bound hotkeys match the current filter.") : TR("No commands match the current filter."));
		}
	};

	Settings::Settings() :
	#define ICON_FA_GEARS "\xef\x80\x93"
	    Submenu::Submenu("Settings", ICON_FA_GEARS)
	{
		auto hotkeys = std::make_shared<Category>("Hotkeys");
		auto gui = std::make_shared<Category>("GUI");
		auto game = std::make_shared<Category>("Game");

		auto uiStyle = std::make_shared<Group>("UI");
		auto playerEsp = std::make_shared<Group>("Player ESP", 10);
		auto pedEsp = std::make_shared<Group>("Ped ESP", 10);
		auto objectEsp = std::make_shared<Group>("Object ESP");
		auto overlay = std::make_shared<Group>("Overlay");
		auto chat = std::make_shared<Group>("Chat");

		hotkeys->AddItem(std::make_shared<ImGuiItem>(Hotkeys));

		// UI Style & Language
		uiStyle->AddItem(std::make_shared<ListCommandItem>("styleselector"_J));
		uiStyle->AddItem(std::make_shared<ListCommandItem>("language"_J));
		uiStyle->AddItem(std::make_shared<BoolCommandItem>("compactdusk"_J));
		uiStyle->AddItem(std::make_shared<BoolCommandItem>("compactkeypad"_J));

		playerEsp->AddItem(std::make_shared<BoolCommandItem>("espdrawplayers"_J));
		playerEsp->AddItem(std::make_shared<ConditionalItem>("espdrawplayers"_J, std::make_shared<BoolCommandItem>("espdrawdeadplayers"_J)));

		playerEsp->AddItem(std::make_shared<ConditionalItem>("espdrawplayers"_J, std::make_shared<BoolCommandItem>("espnameplayers"_J, "Player Name")));
		playerEsp->AddItem(std::make_shared<ConditionalItem>("espdrawplayers"_J, std::make_shared<ColorCommandItem>("namecolorplayers"_J)));

		playerEsp->AddItem(std::make_shared<ConditionalItem>("espdrawplayers"_J, std::make_shared<BoolCommandItem>("espdistanceplayers"_J, "Player Distance")));

		playerEsp->AddItem(std::make_shared<ConditionalItem>("espdrawplayers"_J, std::make_shared<BoolCommandItem>("espskeletonplayers"_J, "Player Skeleton")));
		playerEsp->AddItem(std::make_shared<ConditionalItem>("espdrawplayers"_J, std::make_shared<ColorCommandItem>("skeletoncolorplayers"_J)));

		// Peds
		pedEsp->AddItem(std::make_shared<BoolCommandItem>("espdrawpeds"_J));
		pedEsp->AddItem(std::make_shared<ConditionalItem>("espdrawpeds"_J, std::make_shared<BoolCommandItem>("espdrawdeadpeds"_J)));

		pedEsp->AddItem(std::make_shared<ConditionalItem>("espdrawpeds"_J, std::make_shared<BoolCommandItem>("espmodelspeds"_J, "Ped Hashes")));
		pedEsp->AddItem(std::make_shared<ConditionalItem>("espdrawpeds"_J, std::make_shared<ColorCommandItem>("hashcolorpeds"_J)));

		pedEsp->AddItem(std::make_shared<ConditionalItem>("espdrawpeds"_J, std::make_shared<BoolCommandItem>("espnetinfopeds"_J, "Ped Net Info")));
		pedEsp->AddItem(std::make_shared<ConditionalItem>("espdrawpeds"_J, std::make_shared<BoolCommandItem>("espscriptinfopeds"_J, "Ped Script Info")));

		pedEsp->AddItem(std::make_shared<ConditionalItem>("espdrawpeds"_J, std::make_shared<BoolCommandItem>("espdistancepeds"_J, "Ped Distance")));

		pedEsp->AddItem(std::make_shared<ConditionalItem>("espdrawpeds"_J, std::make_shared<BoolCommandItem>("espskeletonpeds"_J, "Ped Skeleton")));
		pedEsp->AddItem(std::make_shared<ConditionalItem>("espdrawpeds"_J, std::make_shared<ColorCommandItem>("skeletoncolorpeds"_J)));

		objectEsp->AddItem(std::make_shared<BoolCommandItem>("espdrawobjects"_J));
		objectEsp->AddItem(std::make_shared<ConditionalItem>("espdrawobjects"_J, std::make_shared<ColorCommandItem>("hashcolorobjects"_J)));
		objectEsp->AddItem(std::make_shared<ConditionalItem>("espdrawobjects"_J, std::make_shared<BoolCommandItem>("espnetinfoobjects"_J, "Object Net Info")));
		objectEsp->AddItem(std::make_shared<ConditionalItem>("espdrawobjects"_J, std::make_shared<BoolCommandItem>("espscriptinfoobjects"_J, "Object Script Info")));

		objectEsp->AddItem(std::make_shared<ConditionalItem>("espdrawobjects"_J, std::make_shared<BoolCommandItem>("espdistanceobjects"_J, "Object Distance")));


		overlay->AddItem(std::make_shared<BoolCommandItem>("overlay"_J));
		overlay->AddItem(std::make_shared<ConditionalItem>("overlay"_J, std::make_shared<ListCommandItem>("overlayposition"_J)));
		for (const auto id : {"overlayversion"_J, "overlayfps"_J, "overlayspeed"_J, "overlaytime"_J,
		                      "overlayplayers"_J, "overlayhost"_J, "overlayscripthost"_J, "overlayarea"_J, "overlaystock"_J})
			overlay->AddItem(std::make_shared<ConditionalItem>("overlay"_J, std::make_shared<BoolCommandItem>(id)));

		chat->AddItem(std::make_shared<CommandItem>("clearchat"_J));

		game->AddItem(playerEsp);
		game->AddItem(pedEsp);
		game->AddItem(objectEsp);
		game->AddItem(DeviceESP::BuildGroup());

		gui->AddItem(uiStyle);
		gui->AddItem(overlay);
		gui->AddItem(chat);

		AddCategory(std::move(hotkeys));
		AddCategory(std::move(gui));
		AddCategory(std::move(game));
		AddCategory(DrawGUISettingsMenu());
		AddCategory(BuildLuaScriptsMenu());
	}
}
