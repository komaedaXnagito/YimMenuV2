#pragma once

#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/manager/styles/Compact/Compact.hpp"
#include "game/features/recovery/BusinessMonitor.hpp"
#include "game/frontend/items/Items.hpp"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <format>
#include <string>

namespace YimMenu::Submenus
{
	namespace BusinessOverview
	{
		using namespace BusinessMonitor;

		inline void PanelNote(const char* text)
		{
			const float u = ImGui::GetFontSize() / 20.f;
			const float width = std::max(1.f, ImGui::GetContentRegionAvail().x);
			const float pad = std::min(20.f * u, width * .07f);
			const float wrap = width - 2.f * pad;
			const float size = std::round(17.f * u);
			const auto pos = ImGui::GetCursorScreenPos();
			auto* font = ImGui::GetFont();
			const float height = font->CalcTextSizeA(size, FLT_MAX, wrap, text).y;
			ImGui::Dummy({width, height + 22.f * u});
			if (ImGui::IsItemVisible())
				ImGui::GetWindowDrawList()->AddText(font, size, {pos.x + pad, pos.y + 11.f * u},
				    ImGui::GetColorU32(ImGuiCol_TextDisabled), text, nullptr, wrap);
		}

		// One item per table row. Use screen-space coordinates inside the item,
		// since a SameLine offset would be relative to the containing window.
		inline bool PanelRow(const char* label, const std::string& value, const char* disclosureId,
		    int stock, int capacity, bool low)
		{
			auto* font = ImGui::GetFont();
			const float em = ImGui::GetFontSize(), u = em / 20.f;
			const auto pos = ImGui::GetCursorScreenPos();
			const float width = std::max(1.f, ImGui::GetContentRegionAvail().x);
			const float pad = std::min(20.f * u, width * .07f);
			const float left = pos.x + pad, right = pos.x + width - pad;
			const float room = right - left;
			const float arrow = disclosureId ? 16.f * u : 0.f;
			const float labelWrap = std::max(1.f, room - arrow);
			const auto name = font->CalcTextSizeA(em, FLT_MAX, labelWrap, label);
			const char* text = value.empty() ? TR("Unavailable") : value.c_str();
			const float size = std::round(18.f * u);
			const auto amount = font->CalcTextSizeA(size, FLT_MAX, room, text);
			const bool meter = capacity > 0 && stock >= 0 && stock <= capacity && !value.empty();
			const float gap = 12.f * u;
			const float start = std::max(left + name.x + arrow + gap, left + room * .39f);
			const float end = right - std::max(82.f * u, amount.x) - gap;
			const bool stack = name.y > em || amount.y > size || (meter ? end - start < 48.f * u : name.x + arrow + amount.x + gap > room);
			const bool separateBar = meter && stack && amount.x + gap + 48.f * u > room;
			const float content = stack ? name.y + amount.y + 6.f * u + (separateBar ? 14.f * u : 0.f) : std::max(name.y, amount.y);
			const float height = std::max(Compact::RowHeight(), content + 16.f * u);
			bool open = false, hovered = false;
			if (disclosureId)
			{
				const auto id = ImGui::GetID(disclosureId);
				auto* state = ImGui::GetStateStorage();
				open = state->GetBool(id);
				if (ImGui::InvisibleButton(disclosureId, {width, height}, ImGuiButtonFlags_EnableNav))
				{
					open = !open;
					state->SetBool(id, open);
				}
				hovered = ImGui::IsItemHovered() || (ImGui::IsItemFocused() && ImGui::GetIO().NavVisible);
				if (ImGui::IsItemHovered())
					ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
			}
			else
				ImGui::Dummy({width, height});
			if (!ImGui::IsItemVisible())
				return open;

			auto* draw = ImGui::GetWindowDrawList();
			if (hovered)
				draw->AddRectFilled({pos.x + 6.f * u, pos.y + u}, {pos.x + width - 6.f * u, pos.y + height - u},
				    ImGui::GetColorU32(ImGuiCol_HeaderHovered), 7.f * u);
			const float middle = pos.y + height * .5f;
			const float nameY = middle - (stack ? content : name.y) * .5f;
			const float amountY = stack ? nameY + name.y + 6.f * u : middle - amount.y * .5f;
			const auto muted = ImGui::GetColorU32(ImGuiCol_TextDisabled);
			const auto normal = ImGui::GetColorU32(ImGuiCol_Text);
			draw->AddText(font, em, {left, nameY}, normal, label, nullptr, labelWrap);
			draw->AddText(font, size, {right - amount.x, amountY}, value.empty() ? muted : normal, text, nullptr, room);
			if (disclosureId)
			{
				const float x = left + name.x + 10.f * u, y = nameY + em * .5f;
				const float d = 4.f * u;
				if (open)
					draw->AddTriangleFilled({x - d, y - d * .6f}, {x + d, y - d * .6f}, {x, y + d}, muted);
				else
					draw->AddTriangleFilled({x - d * .6f, y - d}, {x - d * .6f, y + d}, {x + d, y}, muted);
			}
			if (meter)
			{
				const float x1 = stack ? left : start;
				const float x2 = separateBar ? right : (stack ? right - amount.x - gap : end);
				const float cy = separateBar ? amountY + amount.y + 10.f * u : amountY + amount.y * .5f;
				const float half = 3.5f * u;
				draw->AddRectFilled({x1, cy - half}, {x2, cy + half}, ImGui::GetColorU32(ImGuiCol_FrameBgActive), half);
				const auto accent = low ? IM_COL32(248, 182, 101, 255) : ImGui::GetColorU32(ImGuiCol_SliderGrab);
				if (stock > 0)
					draw->AddRectFilled({x1, cy - half}, {x1 + (x2 - x1) * stock / capacity, cy + half}, accent, half);
			}
			draw->AddLine({left, pos.y + height - 1.f}, {right, pos.y + height - 1.f}, ImGui::GetColorU32(ImGuiCol_Separator));
			return open;
		}

		// Measure both strings in the active font. Long names and values can use
		// separate lines even when the menu is narrower than a single column.
		inline bool Row(const char* label, const std::string& value, const char* disclosureId = nullptr,
		    int stock = -1, int capacity = 0, bool low = false)
		{
			if (Compact::wide)
				return PanelRow(label, value, disclosureId, stock, capacity, low);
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
			{
				const auto amount = Compact::wide ? std::format("{} / {}", stock, capacity) : Localization::Format("{} / {} crates", stock, capacity);
				total = capacity ? WithChange(amount, change) : TR("Not owned");
			}
			const bool open = Row(TR("CEO cargo"), total, "##warehouses", stock, complete ? capacity : 0);
			if (complete && capacity && !Compact::wide)
				Meter(stock, capacity);
			if (!open)
				return;

			for (std::size_t i = 0; i < Bunker; ++i)
			{
				const auto& slot = data.Items[i];
				if (slot.Property == 0)
				{
					if (Compact::wide)
						PanelNote(std::format("{}. {}", i + 1, TR("Empty slot")).c_str());
					else
						ImGui::TextDisabled("%d. %s", static_cast<int>(i + 1), TR("Empty slot"));
					continue;
				}
				const auto label = std::format("{}. {}", i + 1, Name(i, slot));
				Row(label.c_str(), slot.Valid() ? WithChange(std::format("{} / {}", slot.Stock, slot.Capacity), slot.Change) : std::string{},
				    nullptr, slot.Stock, slot.Capacity, Evaluate(i, slot, data.Thresholds) == Alert::Source);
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
			const auto amount = Compact::wide ? std::format("{} / {}", r.Stock, r.Capacity)
			                          : i == Hangar ? Localization::Format("{} / {} crates", r.Stock, r.Capacity)
			                          : Localization::Format("{} / {} units", r.Stock, r.Capacity);
			Row(label.c_str(), WithChange(amount, r.Change), nullptr, r.Stock, r.Capacity, Evaluate(i, r, data.Thresholds) == Alert::Source);
			if (!Compact::wide)
				Meter(r.Stock, r.Capacity);
		}

		inline void DrawFactory(const Reading& r, const std::string& label, int supplyLimit)
		{
			if (!r.Valid())
			{
				Row(label.c_str(), {});
				return;
			}
			if (r.Capacity == 0)
				Row(label.c_str(), WithChange(Localization::Format("{} units", r.Stock), r.Change));
			const auto title = r.Capacity == 0 ? TR("Supply reading") : TR("Bunker supplies");
			// The reader validates supplies on a 0–100 scale, not as a percentage.
			Row(title, r.Supplies >= 0 ? std::to_string(r.Supplies) : std::string{}, nullptr, r.Supplies, 100, r.Supplies <= supplyLimit);
			if (!r.Running)
			{
				if (Compact::wide)
					PanelNote(TR("Not producing"));
				else
					ImGui::TextDisabled("%s", TR("Not producing"));
			}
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
					DrawFactory(r, Name(i, r), data.Thresholds.Supply);
			}
			const auto help = TR("Factory numbers are ownership slots. Supply readings are raw units.");
			if (Compact::wide)
				PanelNote(help);
			else
				ImGui::TextWrapped("%s", help);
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
				if (Compact::wide)
					PanelNote(TR("Waiting for business data in Freemode..."));
				else
					ImGui::TextWrapped("%s", TR("Waiting for business data in Freemode..."));
				return;
			}
			ImGui::PushID("BusinessOverview");
			const auto age = std::chrono::duration_cast<std::chrono::seconds>(Clock::now() - data->Time).count();
			const auto status = Localization::Format("Character {} · updated {}s ago", data->Character + 1, age);
			if (Compact::wide)
			{
				DrawWarehouses(*data);
				DrawInventory(*data, Bunker);
				DrawInventory(*data, Hangar);
				DrawNightclub(*data);
				if (data->Items[Bunker].Valid())
					DrawFactory(data->Items[Bunker], {}, data->Thresholds.Supply);
				DrawFactories(*data);
				DrawSafes(*data);
				DrawAlerts(*data);
				PanelNote(status.c_str());
				ImGui::PopID();
				return;
			}
			ImGui::TextDisabled("%s", status.c_str());
			DrawAlerts(*data);
			DrawWarehouses(*data);
			DrawInventory(*data, Bunker);
			if (data->Items[Bunker].Valid())
				DrawFactory(data->Items[Bunker], {}, data->Thresholds.Supply);
			DrawInventory(*data, Hangar);
			DrawFactories(*data);
			DrawNightclub(*data);
			DrawSafes(*data);
			ImGui::PopID();
		}

		inline void DrawPanelAlerts()
		{
			ImGui::PushID("PanelStockAlerts");
			BoolCommandItem("businessalerts"_J).Draw();
			IntCommandItem("businesssupplylimit"_J).Draw();
			IntCommandItem("businesscargolimit"_J).Draw();
			IntCommandItem("businesshighlimit"_J).Draw();
			IntCommandItem("businessclubunits"_J).Draw();
			PanelNote(TR("Changes are relative to the start of monitoring. Alerts need two readings and reset after recovery."));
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
