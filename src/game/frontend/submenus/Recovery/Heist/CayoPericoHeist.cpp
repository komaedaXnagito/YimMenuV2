#include "CayoPericoHeist.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "game/features/recovery/Heist/CayoPericoLoot.hpp"

#include <cfloat>
#include <span>

namespace YimMenu::Submenus
{
	namespace
	{
		using namespace Features::CayoPericoHeist;

		struct LootArea
		{
			const char* name;
			std::span<Loot> slots;
			std::array<const char*, 7> labels;
		};

		static void DrawLootSelector(const char* label, std::span<Loot> slots, std::span<const char* const> names)
		{
			const auto first = slots.front();
			const bool uniform = std::ranges::all_of(slots, [first](Loot type) { return type == first; });
			const char* preview = uniform ? names[static_cast<int>(first)] : TR("Mixed loot");
			ImGui::TableNextColumn();
			ImGui::TextWrapped("%s", label);
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(-FLT_MIN);
			if (ImGui::BeginCombo("##contents", preview))
			{
				for (std::size_t i = 0; i < names.size(); ++i)
				{
					const auto type = static_cast<Loot>(i);
					const bool selected = uniform && first == type;
					if (ImGui::Selectable(names[i], selected))
						std::ranges::fill(slots, type);
					if (selected)
						ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}
		}

		static void DrawLootAreas(std::span<const LootArea> areas, int& index)
		{
			ImGui::SetNextItemWidth(-FLT_MIN);
			if (ImGui::BeginCombo("##area", areas[index].name))
			{
				for (int i = 0; i < static_cast<int>(areas.size()); ++i)
				{
					if (ImGui::Selectable(areas[i].name, index == i))
						index = i;
					if (index == i)
						ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}

			const auto& area = areas[index];
			const std::array names{TR("Empty slot"), TR("Cash"), TR("Cocaine"), TR("Weed"), TR("Gold bars")};
			const auto& style = ImGui::GetStyle();
			float width = ImGui::CalcTextSize(TR("Mixed loot")).x;
			for (const auto* name : names)
				width = std::max(width, ImGui::CalcTextSize(name).x);
			width += ImGui::GetFrameHeight() + 2.0f * (style.FramePadding.x + style.CellPadding.x);
			const bool compact = ImGui::GetContentRegionAvail().x < 2.0f * width;
			ImGui::PushID(index);
			if (ImGui::BeginTable(compact ? "##compact" : "##tables", compact ? 1 : 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchSame))
			{
				DrawLootSelector(TR("Fill this area"), area.slots, names);
				for (std::size_t i = 0; i < area.slots.size(); ++i)
				{
					ImGui::PushID(static_cast<int>(i));
					DrawLootSelector(area.labels[i], area.slots.subspan(i, 1), names);
					ImGui::PopID();
				}
				ImGui::EndTable();
			}
			ImGui::PopID();
		}

		static void DrawSecondaryLoot()
		{
			auto loot = GetSecondaryLoot();
			const auto original = loot;
			ImGui::PushID("cayoSecondaryLoot");
			ImGui::TextWrapped("%s", TR("Edits are saved in the menu. Apply secondary loot only or run Setup to use them."));

			const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
			const auto preset = [right](const char* label) {
				const auto& style = ImGui::GetStyle();
				if (ImGui::GetItemRectMax().x + style.ItemSpacing.x + ImGui::CalcTextSize(label).x + 2 * style.FramePadding.x <= right)
					ImGui::SameLine();
				return ImGui::Button(label);
			};
			if (ImGui::Button(TR("Fill island with cocaine")))
				loot.island.fill(Loot::Cocaine);
			if (preset(TR("Fill compound with gold")))
				loot.compound.fill(Loot::Gold);
			if (preset(TR("All paintings")))
				loot.paintings.fill(true);
			if (preset(TR("Reset loot defaults")))
				loot = SecondaryLoot{};

			if (ImGui::BeginTabBar("##loot", ImGuiTabBarFlags_FittingPolicyScroll))
			{
				if (ImGui::BeginTabItem(Localization::TrWithId("Island loot", "cayoIsland").c_str()))
				{
					static int area = 0;
					const auto slots = std::span(loot.island);
					const LootArea areas[] = {
					    {TR("Airstrip"), slots.subspan<0, 6>(), {TR("Upper hangar A"), TR("Upper hangar B"), TR("Lower hangar A"), TR("Lower hangar B"), TR("Airstrip shed A"), TR("Airstrip shed B")}},
					    {TR("North Dock"), slots.subspan<6, 7>(), {TR("Long shed A"), TR("Long shed B"), TR("Locked shed A"), TR("Locked shed B"), TR("Locked shed C"), TR("Small shed A"), TR("Small shed B")}},
					    {TR("Weed farm"), slots.subspan<13, 2>(), {"A", "B"}},
					    {TR("Central shed"), slots.subspan<15, 2>(), {"A", "B"}},
					    {TR("Main Dock"), slots.subspan<17, 7>(), {TR("East shed A"), TR("East shed B"), TR("Large shed A"), TR("Large shed B"), TR("Large shed C"), TR("West shed A"), TR("West shed B")}},
					};
					DrawLootAreas(areas, area);
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(Localization::TrWithId("Compound loot", "cayoCompound").c_str()))
				{
					static int area = 0;
					const auto slots = std::span(loot.compound);
					const LootArea areas[] = {
					    {TR("North storage"), slots.subspan<0, 2>(), {"A", "B"}},
					    {TR("West storage"), slots.subspan<2, 2>(), {"A", "B"}},
					    {TR("South storage"), slots.subspan<4, 2>(), {"A", "B"}},
					    {TR("Basement storage"), slots.subspan<6, 2>(), {"A", "B"}},
					};
					DrawLootAreas(areas, area);
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(Localization::TrWithId("Paintings", "cayoPaintings").c_str()))
				{
					if (ImGui::Button(TR("Clear paintings")))
						loot.paintings.fill(false);
					const std::array rooms{TR("North storage"), TR("West storage"), TR("South storage"), TR("Office A"), TR("Office B"), TR("Basement A"), TR("Basement B")};
					for (std::size_t i = 0; i < rooms.size(); ++i)
						ImGui::Checkbox(rooms[i], &loot.paintings[i]);
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(Localization::TrWithId("Unit values", "cayoValues").c_str()))
				{
					ImGui::TextWrapped("%s", TR("Set the value of one stack or painting. The finale take is adjusted separately."));
					const std::array labels{TR("Cash"), TR("Cocaine"), TR("Weed"), TR("Gold bars"), TR("Painting")};
					for (std::size_t i = 0; i < labels.size(); ++i)
					{
						ImGui::SetNextItemWidth(std::min(ImGui::GetFontSize() * 9.0f, ImGui::GetContentRegionAvail().x * 0.6f));
						if (ImGui::InputInt(labels[i], &loot.values[i], 0, 0))
							loot.values[i] = std::max(0, loot.values[i]);
					}
					ImGui::EndTabItem();
				}
				ImGui::EndTabBar();
			}
			ImGui::PopID();
			if (loot != original)
				SetSecondaryLoot(loot);
		}
	}

	std::shared_ptr<TabItem> RenderCayoPericoHeistMenu()
	{
		auto tab = std::make_shared<TabItem>("Cayo Perico Heist");

		auto cuts = std::make_shared<Group>("Heist Cuts", 2);
		auto setups = std::make_shared<Group>("Heist Setups", -1);
		auto loots = std::make_shared<Group>("Loots", 2);
		auto misc = std::make_shared<Group>("Misc", 2);

		cuts->AddItem(std::make_shared<IntCommandItem>("cayopericoheistcut1"_J));
		cuts->AddItem(std::make_shared<IntCommandItem>("cayopericoheistcut3"_J));
		cuts->AddItem(std::make_shared<IntCommandItem>("cayopericoheistcut2"_J));
		cuts->AddItem(std::make_shared<IntCommandItem>("cayopericoheistcut4"_J));
		cuts->AddItem(std::make_shared<CommandItem>("cayopericoheistforceready"_J));
		cuts->AddItem(std::make_shared<CommandItem>("cayopericoheistsetcuts"_J));

		setups->AddItem(std::make_shared<ListCommandItem>("cayopericoheistdifficulty"_J));
		setups->AddItem(std::make_shared<ListCommandItem>("cayopericoheistprimarytarget"_J));
		setups->AddItem(std::make_shared<ListCommandItem>("cayopericoheistweapon"_J));
		auto secondary = std::make_shared<CollapsingHeaderItem>("Customize Secondary Loot");
		secondary->AddItem(std::make_shared<ImGuiItem>(DrawSecondaryLoot));
		secondary->AddItem(std::make_shared<CommandItem>("cayopericoheistapplyloot"_J));
		setups->AddItem(secondary);
		setups->AddItem(std::make_shared<CommandItem>("cayopericoheistsetup"_J));

		loots->AddItem(std::make_shared<IntCommandItem>("cayopericoheistprimarytargetvalue"_J));
		loots->AddItem(std::make_shared<IntCommandItem>("cayopericoheistsecondarytakevalue"_J));
		loots->AddItem(std::make_shared<CommandItem>("cayopericoheistsetprimarytargetvalue"_J, "Set##primarytargetvalue"));
		loots->AddItem(std::make_shared<CommandItem>("cayopericoheistsetsecondarytakevalue"_J, "Set##secondarytakevalue"));

		misc->AddItem(std::make_shared<CommandItem>("cayopericoheistskiphacking"_J));
		misc->AddItem(std::make_shared<CommandItem>("cayopericoheistsolomantrap"_J));
		misc->AddItem(std::make_shared<CommandItem>("cayopericoheistcutsewer"_J));
		misc->AddItem(std::make_shared<CommandItem>("cayopericoheistcutglass"_J));
		misc->AddItem(std::make_shared<CommandItem>("cayopericoheisttakeprimarytarget"_J));
		misc->AddItem(std::make_shared<CommandItem>("cayopericoheisttakesecondarytarget"_J));
		misc->AddItem(std::make_shared<CommandItem>("cayopericoheistinstantfinish"_J));

		tab->AddItem(cuts);
		tab->AddItem(setups);
		tab->AddItem(loots);
		tab->AddItem(misc);

		return tab;
	}
}
