#pragma once

#include "core/frontend/manager/Localization.hpp"
#include "game/features/recovery/BusinessMonitor.hpp"
#include "game/frontend/items/Items.hpp"

#include <algorithm>
#include <cstdint>
#include <format>
#include <string>

namespace YimMenu::Submenus
{
	namespace BusinessOverview
	{
		using namespace BusinessMonitor;

		// Measure both strings in the active font. Long names and values can use
		// separate lines even when the menu is narrower than a single column.
		inline bool Row(const char* label, const std::string& value, const char* disclosureId = nullptr)
		{
			const auto& style = ImGui::GetStyle();
			const float start = ImGui::GetCursorPosX();
			const float end = start + std::max(1.f, ImGui::GetContentRegionAvail().x - style.ItemSpacing.x);
			const auto* text = value.empty() ? TR("Unavailable") : value.c_str();
			const float valueWidth = ImGui::CalcTextSize(text).x;
			const float labelWidth = ImGui::CalcTextSize(label).x + (disclosureId ? ImGui::GetTreeNodeToLabelSpacing() : 0.f);

			bool open = false;
			ImGui::PushTextWrapPos(end);
			if (disclosureId)
			{
				constexpr auto flags = ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_NoTreePushOnOpen;
				open = ImGui::TreeNodeEx(disclosureId, flags, "%s", label);
			}
			else
				ImGui::TextUnformatted(label);

			if (start + labelWidth + style.ItemSpacing.x + valueWidth <= end)
				ImGui::SameLine();
			ImGui::SetCursorPosX(std::max(start, end - valueWidth));
			ImGui::PushStyleColor(ImGuiCol_Text, style.Colors[value.empty() ? ImGuiCol_TextDisabled : ImGuiCol_SliderGrab]);
			ImGui::TextUnformatted(text);
			ImGui::PopStyleColor();
			ImGui::PopTextWrapPos();
			return open;
		}

		inline void Meter(int stock, int capacity)
		{
			const auto& style = ImGui::GetStyle();
			const float width = std::max(1.f, ImGui::GetContentRegionAvail().x - style.ItemSpacing.x);
			const float height = std::max(2.f, ImGui::GetFontSize() * 0.15f);
			const auto pos = ImGui::GetCursorScreenPos();
			auto* draw = ImGui::GetWindowDrawList();
			draw->AddRectFilled(pos, {pos.x + width, pos.y + height}, ImGui::GetColorU32(ImGuiCol_FrameBg), height / 2);
			if (stock > 0)
				draw->AddRectFilled(pos, {pos.x + width * stock / capacity, pos.y + height}, ImGui::GetColorU32(ImGuiCol_SliderGrab), height / 2);
			ImGui::Dummy({width, height});
		}

		inline std::string WithChange(std::string text, int change)
		{
			return change ? std::format("{}  ({:+})", text, change) : text;
		}

		inline void DrawWarehouses(const Snapshot& data)
		{
			int stock = 0, capacity = 0, change = 0;
			bool complete = true;
			for (std::size_t i = 0; i < Bunker; ++i)
			{
				const auto& slot = data.Items[i];
				if (slot.Property == 0)
					continue;
				if (!slot.Valid())
				{
					complete = false;
					continue;
				}
				stock += slot.Stock;
				capacity += slot.Capacity;
				change += slot.Change;
			}
			std::string total;
			if (complete)
				total = capacity ? WithChange(Localization::Format("{} / {} crates", stock, capacity), change) : TR("Not owned");
			const bool open = Row(TR("CEO cargo"), total, "##warehouses");
			if (complete && capacity)
				Meter(stock, capacity);
			if (!open)
				return;

			for (std::size_t i = 0; i < Bunker; ++i)
			{
				const auto& slot = data.Items[i];
				if (slot.Property == 0)
				{
					ImGui::TextDisabled("%d. %s", static_cast<int>(i + 1), TR("Empty slot"));
					continue;
				}
				const auto label = std::format("{}. {}", i + 1, Name(i, slot));
				Row(label.c_str(), slot.Valid() ? WithChange(std::format("{} / {}", slot.Stock, slot.Capacity), slot.Change) : std::string{});
			}
		}

		inline void DrawInventory(const Snapshot& data, std::size_t i)
		{
			const auto& r = data.Items[i];
			const auto label = Name(i, r);
			if (!r.Valid())
			{
				Row(label.c_str(), r.Property == 0 ? TR("Not owned") : "");
				return;
			}
			auto amount = i == Hangar ? Localization::Format("{} / {} crates", r.Stock, r.Capacity)
			                          : Localization::Format("{} / {} units", r.Stock, r.Capacity);
			Row(label.c_str(), WithChange(amount, r.Change));
			Meter(r.Stock, r.Capacity);
		}

		inline void DrawFactory(const Reading& r, const std::string& label)
		{
			if (!r.Valid())
			{
				Row(label.c_str(), {});
				return;
			}
			if (r.Capacity == 0)
				Row(label.c_str(), WithChange(Localization::Format("{} units", r.Stock), r.Change));
			const auto title = r.Capacity == 0 ? TR("Supply reading") : TR("Bunker supplies");
			Row(title, r.Supplies >= 0 ? std::to_string(r.Supplies) : std::string{});
			if (!r.Running)
				ImGui::TextDisabled("%s", TR("Not producing"));
		}

		inline void DrawFactories(const Snapshot& data)
		{
			int owned = 0;
			bool complete = true;
			for (std::size_t i = FirstFactory; i < Nightclub; ++i)
			{
				const auto& r = data.Items[i];
				owned += r.Valid();
				complete &= r.Valid() || r.Property == 0;
			}
			if (!Row(TR("MC factories"), complete ? std::format("{} / 5", owned) : std::string{}, "##mc"))
				return;
			for (std::size_t i = FirstFactory; i < Nightclub; ++i)
			{
				const auto& r = data.Items[i];
				if (r.Property != 0)
					DrawFactory(r, Name(i, r));
			}
			ImGui::TextWrapped("%s", TR("Factory numbers are ownership slots. Supply readings are raw units."));
		}

		inline void DrawNightclub(const Snapshot& data)
		{
			constexpr const char* names[] = {"Cargo and Shipments", "Sporting Goods", "South American Imports",
			    "Pharmaceutical Research", "Organic Produce", "Printing and Copying", "Cash Creation"};
			const auto& r = data.Items[Nightclub];
			if (!r.Valid())
			{
				Row(TR("Nightclub stock"), r.Property == 0 ? TR("Not owned") : "");
				return;
			}
			if (Row(TR("Nightclub stock"), WithChange(Localization::Format("{} units", r.Stock), r.Change), "##nightclub"))
				for (std::size_t i = 0; i < std::size(names); ++i)
					Row(TR(names[i]), std::to_string(data.NightclubStock[i]));
		}

		inline std::string Cash(std::int64_t amount)
		{
			if (amount < 0)
				return {};
			auto digits = std::to_string(amount);
			for (auto i = std::ssize(digits) - 3; i > 0; i -= 3)
				digits.insert(i, 1, ',');
			return "$" + digits;
		}

		inline void DrawSafes(const Snapshot& data)
		{
			constexpr const char* names[] = {"Nightclub", "Arcade", "Agency", "Salvage Yard", "Bail Office", "Garment Factory", "Hands on Car Wash"};
			std::int64_t total = 0;
			int available = 0;
			for (int amount : data.Safes)
			{
				if (amount >= 0)
				{
					total += amount;
					++available;
				}
			}
			const auto label = available == std::ssize(data.Safes) ? TR("Safes") : TR("Safes (partial)");
			if (Row(label, available ? Cash(total) : std::string{}, "##safes"))
				for (std::size_t i = 0; i < std::size(names); ++i)
					Row(TR(names[i]), Cash(data.Safes[i]));
		}

		inline void DrawAlerts(const Snapshot& data)
		{
			const int count = data.AlertCount();
			if (!count || !Row(TR("Stock watchlist"), Localization::Format("{} flagged", count), "##watchlist"))
				return;
			for (std::size_t i = 0; i < data.Items.size(); ++i)
			{
				const auto& r = data.Items[i];
				const auto alert = Evaluate(i, r, data.Thresholds);
				if (alert == Alert::None)
					continue;
				const auto value = i == Nightclub ? Localization::Format("{} units", r.Stock)
				    : alert == Alert::Supply ? Localization::Format("Supplies left {}", r.Supplies)
				    : std::format("{}  {}/{}", TR(alert == Alert::Source ? "Low cargo" : "High inventory"), r.Stock, r.Capacity);
				Row(Name(i, r).c_str(), value);
			}
		}

		inline void Draw()
		{
			const auto data = Read();
			if (!data)
			{
				ImGui::TextWrapped("%s", TR("Waiting for business data in Freemode..."));
				return;
			}
			ImGui::PushID("BusinessOverview");
			const auto age = std::chrono::duration_cast<std::chrono::seconds>(Clock::now() - data->Time).count();
			const auto status = Localization::Format("Character {} · updated {}s ago", data->Character + 1, age);
			ImGui::TextDisabled("%s", status.c_str());
			DrawAlerts(*data);
			DrawWarehouses(*data);
			DrawInventory(*data, Bunker);
			if (data->Items[Bunker].Valid())
				DrawFactory(data->Items[Bunker], {});
			DrawInventory(*data, Hangar);
			DrawFactories(*data);
			DrawNightclub(*data);
			DrawSafes(*data);
			ImGui::PopID();
		}
	}

	inline std::shared_ptr<Group> BuildBusinessOverview()
	{
		auto overview = std::make_shared<Group>("Business overview", -1);
		overview->AddItem(std::make_shared<ImGuiItem>(BusinessOverview::Draw));
		overview->AddItem(std::make_shared<BoolCommandItem>("businessalerts"_J));
		overview->AddItem(std::make_shared<ImGuiItem>([] {
			if (ImGui::TreeNode("##stocklimits", "%s", TR("Alert thresholds")))
			{
				ImGui::TextWrapped("%s", TR("Changes are relative to the start of monitoring. Alerts need two readings and reset after recovery."));
				IntCommandItem("businesssupplylimit"_J).Draw();
				IntCommandItem("businesscargolimit"_J).Draw();
				IntCommandItem("businesshighlimit"_J).Draw();
				IntCommandItem("businessclubunits"_J).Draw();
				ImGui::TreePop();
			}
		}));
		return overview;
	}
}
