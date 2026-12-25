#include "Settings.hpp"

#include "core/commands/Commands.hpp"
#include "core/commands/HotkeySystem.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "core/frontend/manager/styles/Compact/Compact.hpp"
#include "game/backend/Self.hpp"
#include "game/frontend/DeviceESP.hpp"
#include "game/frontend/items/Items.hpp"
#include "game/frontend/items/DrawHotkey.hpp"
#include "game/frontend/submenus/Settings/LuaScripts.hpp"
#include "game/frontend/submenus/Settings/GUISettings.hpp"

#include <algorithm>
#include <cctype>
#include <format>
#include <tuple>

namespace YimMenu::Submenus
{
	namespace
	{
		std::string Lowercase(std::string text)
		{
			for (char& c : text)
				c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
			return text;
		}

		// Cache labels and IDs only. A command can disappear between visits.
		struct HotkeyIndex
		{
			struct Entry
			{
				joaat_t hash;
				std::string label, search;
			};
			struct Match
			{
				size_t index;
				bool bound;
			};
			std::vector<Entry> entries;
			std::vector<Match> matches;
			std::uint64_t revision{};
			size_t linkCount{};
			bool chinese{}, dirty = true;
			int lastFrame = -1;

			void Refresh(const char* filter, bool boundOnly)
			{
				const auto& links = g_HotkeySystem.m_CommandHotkeys;
				const auto currentRevision = Commands::Revision();
				const int frame = ImGui::GetFrameCount();
				// Bindings can also be edited in a command's context menu.
				if (lastFrame + 1 != frame)
					dirty = true;
				lastFrame = frame;
				if (currentRevision != revision || chinese != Localization::IsChinese() || linkCount != links.size())
				{
					revision = currentRevision;
					chinese = Localization::IsChinese();
					linkCount = links.size();
					entries.clear();
					entries.reserve(linkCount);
					for (const auto& [hash, link] : links)
					{
						auto* cmd = Commands::GetCommand(hash);
						if (!cmd || cmd->GetLabel().empty())
							continue;
						const auto& name = cmd->GetLabel();
						const auto& id = cmd->GetName();
						const char* group = Compact::CommandSection(id);
						const auto display = *group ? std::format("{} / {}", TR(group), TR(name)) : std::string(TR(name));
						entries.push_back({hash, display, Lowercase(name + ' ' + id + ' ' + group + ' ' + display)});
					}
					std::ranges::sort(entries, [](const Entry& a, const Entry& b) {
						return std::tie(a.label, a.hash) < std::tie(b.label, b.hash);
					});
					dirty = true;
				}
				if (!dirty)
					return;
				dirty = false;
				matches.clear();
				const auto query = Lowercase(filter);
				for (size_t i = 0; i < entries.size(); ++i)
				{
					if (!entries[i].search.contains(query))
						continue;
					const auto link = links.find(entries[i].hash);
					if (link == links.end())
						continue;
					const bool bound = !link->second.m_Chain.empty();
					if (bound || !boundOnly)
						matches.push_back({i, bound});
				}
			}

			void DrawRow(size_t i)
			{
				const auto& entry = entries[matches[i].index];
				auto& links = g_HotkeySystem.m_CommandHotkeys;
				if (auto link = links.find(entry.hash); link != links.end())
				{
					DrawHotkey(&link->second, entry.label);
					if (matches[i].bound != !link->second.m_Chain.empty())
						dirty = true;
				}
			}

			void Draw()
			{
				// Bound combinations can wrap. Clip only the uniform rows in between.
				for (size_t i = 0; i < matches.size();)
				{
					if (matches[i].bound)
					{
						DrawRow(i++);
						continue;
					}
					const size_t start = i;
					while (i < matches.size() && !matches[i].bound)
						++i;
					ImGuiListClipper clipper;
					clipper.Begin(static_cast<int>(i - start));
					while (clipper.Step())
						for (int j = clipper.DisplayStart; j < clipper.DisplayEnd; ++j)
							DrawRow(start + j);
				}
			}
		};
	}

	static void Hotkeys()
	{
		ImGui::PushTextWrapPos(0.0f);
		ImGui::BulletText("%s", TR("Hold the button with the command name and enter a keystroke to change its hotkey"));
		ImGui::BulletText("%s", TR("If a command has an existing hotkey, clicking a bound key or Clear will remove it"));
		ImGui::PopTextWrapPos();

		ImGui::Spacing();

		static char hotkeyFilter[64]{};
		static bool boundOnly = false;
		static HotkeyIndex index;
		const float available = ImGui::GetContentRegionAvail().x;
		const auto& style = ImGui::GetStyle();
		const float controls = ImGui::CalcTextSize(TR("Bound only")).x + ImGui::GetFrameHeight() + style.ItemInnerSpacing.x
		    + ImGui::CalcTextSize(TR("Clear")).x + 2.f * (style.FramePadding.x + style.ItemSpacing.x);
		const bool wrap = available - controls < ImGui::GetFontSize() * 9.f;
		ImGui::SetNextItemWidth(wrap ? -1.f : available - controls);
		bool changed = ImGui::InputTextWithHint("##hotkey_filter", TR("Filter commands..."), hotkeyFilter, sizeof(hotkeyFilter));
		if (!wrap)
			ImGui::SameLine();
		changed |= ImGui::Checkbox(TR("Bound only"), &boundOnly);
		if (hotkeyFilter[0] != '\0')
		{
			if (controls <= available)
				ImGui::SameLine();
			auto clearBtn = Localization::TrWithId("Clear", "hkfilter");
			if (ImGui::Button(clearBtn.c_str()))
			{
				hotkeyFilter[0] = '\0';
				changed = true;
			}
		}

		ImGui::Spacing();
		ImGui::Separator();
		ImGui::Spacing();

		HotkeySystem::SetBeingModifed(false);
		index.dirty |= changed;
		index.Refresh(hotkeyFilter, boundOnly);
		if (changed)
			ImGui::SetNextWindowScroll({-1.f, 0.f});
		const float height = std::max(ImGui::GetContentRegionAvail().y, 4.f * ImGui::GetFrameHeightWithSpacing());
		if (ImGui::BeginChild("##bindings", {0.f, height}, ImGuiChildFlags_NavFlattened))
		{
			if (index.matches.empty())
				ImGui::TextWrapped("%s", boundOnly ? TR("No bound hotkeys match the current filter.") : TR("No commands match the current filter."));
			else
				index.Draw();
		}
		ImGui::EndChild();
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
		const auto panel = [] { return UIManager::GetActiveTheme() == UITheme::Panel; };
		uiStyle->AddItem(std::make_shared<ConditionalItem>(panel, std::make_shared<BoolCommandItem>("paneldense"_J)));
		uiStyle->AddItem(std::make_shared<ConditionalItem>(panel, std::make_shared<ListCommandItem>("panelaccent"_J)));
		uiStyle->AddItem(std::make_shared<ConditionalItem>(panel, std::make_shared<BoolCommandItem>("panelmotion"_J)));
		uiStyle->AddItem(std::make_shared<ConditionalItem>(panel, std::make_shared<BoolCommandItem>("paneltexture"_J)));
		uiStyle->AddItem(std::make_shared<ConditionalItem>(panel, std::make_shared<BoolCommandItem>("compactdusk"_J), true));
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
		game->AddItem(DeviceESP::BuildSearchGroup());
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
