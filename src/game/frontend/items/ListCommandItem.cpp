#include "Items.hpp"
#include "WideInputs.hpp"
#include "core/frontend/manager/styles/Compact/Compact.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/frontend/manager/Favorites.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/widgets/toggle/imgui_toggle.hpp"

namespace YimMenu
{
	static void DrawWideList(ListCommand& command, const char* label)
	{
		const auto& list = command.GetList();
		const auto& name = command.GetName();
		const int current = command.GetState();
		const auto selected = std::ranges::find_if(list, [=](const auto& pair) { return pair.first == current; });
		const char* preview = selected != list.end() ? Localization::ListOption(name, selected->second) : "—";
		const float u = ImGui::GetFontSize() / 20.f;
		const float width = std::min(ImGui::GetContentRegionAvail().x * .55f, std::max(174 * u, ImGui::CalcTextSize(preview).x * .9f + 45 * u));
		const float wrap = std::max(1.f, width - 40 * u);
		const float previewHeight = ImGui::GetFont()->CalcTextSizeA(18 * u, FLT_MAX, wrap, preview).y;
		const float h = std::max((Compact::RowHeight() < 45 * u ? 30 : 34) * u, previewHeight + 10 * u);
		WideInputs::Row row(command, label, width, h);
		if (row.clicked && !list.empty())
			ImGui::OpenPopup("##choices");
		const auto accent = ImGui::GetColorU32(ImGuiCol_SliderGrab);
		const auto text = ImGui::GetColorU32(ImGuiCol_Text);
		const bool open = ImGui::IsPopupOpen("##choices");
		if (row.visible)
		{
			auto* draw = ImGui::GetWindowDrawList();
			const float cy = row.center, x = row.right - 17 * u, dy = (open ? -2 : 2) * u;
			const ImVec2 min{row.left, cy - h * .5f}, max{row.right, cy + h * .5f};
			draw->AddRectFilled(min, max, ImGui::GetColorU32(ImGuiCol_FrameBg), 7 * u);
			draw->AddRect(min, max, open || row.hovered || row.focused ? accent : ImGui::GetColorU32(ImGuiCol_Border), 7 * u);
			draw->AddText(ImGui::GetFont(), 18 * u, {row.left + 12 * u, cy - previewHeight * .5f}, text, preview, nullptr, wrap);
			const ImVec2 arrow[] = {{x - 5 * u, cy - dy}, {x, cy + dy}, {x + 5 * u, cy - dy}};
			draw->AddPolyline(arrow, 3, ImGui::GetColorU32(ImGuiCol_TextDisabled), 0, 1.6f * u);
		}
		if (!open)
			return;

		// Only measure every option while the list is open. Expand the popup
		// for longer entries, then wrap them within the viewport.
		float popupWidth = width;
		for (const auto& [value, raw] : list)
			popupWidth = std::max(popupWidth, ImGui::CalcTextSize(Localization::ListOption(name, raw)).x * .9f + 50 * u);
		const float popupHeight = (12 + 36 * std::min<int>(static_cast<int>(list.size()), 8)) * u;
		if (!row.BeginPopup("##choices", popupWidth, popupHeight, h * .5f + 5 * u))
			return;
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0, 0});
		ImGui::PushFont(ImGui::GetFont(), 18 * u);
		auto* draw = ImGui::GetWindowDrawList();
		for (std::size_t i = 0; i < list.size(); ++i)
		{
			const auto& [value, raw] = list[i];
			const char* title = Localization::ListOption(name, raw);
			const bool chosen = value == current;
			const auto p = ImGui::GetCursorScreenPos();
			const float w = std::max(1.f, ImGui::GetContentRegionAvail().x);
			const float space = std::max(1.f, w - 35 * u);
			const float lines = ImGui::CalcTextSize(title, nullptr, false, space).y;
			const float height = std::max(36 * u, lines + 10 * u);
			ImGui::PushID(static_cast<int>(i));
			if (ImGui::InvisibleButton("##option", {w, height}, ImGuiButtonFlags_EnableNav))
			{
				if (!chosen)
					command.SetState(value);
				ImGui::CloseCurrentPopup();
			}
			if (chosen)
				ImGui::SetItemDefaultFocus();
			if (ImGui::IsItemHovered())
				ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
			if (chosen || ImGui::IsItemHovered() || (ImGui::GetIO().NavVisible && ImGui::IsItemFocused()))
				draw->AddRectFilled(p, {p.x + w, p.y + height - u},
				    ImGui::GetColorU32(chosen ? ImGuiCol_Header : ImGuiCol_HeaderHovered), 6 * u);
			const float cy = p.y + height * .5f;
			draw->AddText(ImGui::GetFont(), ImGui::GetFontSize(), {p.x + 8 * u, cy - lines * .5f},
			    chosen ? accent : text, title, nullptr, space);
			if (chosen)
			{
				const float x = p.x + w - 14 * u;
				const ImVec2 check[] = {{x - 5 * u, cy}, {x - u, cy + 4 * u}, {x + 6 * u, cy - 4 * u}};
				draw->AddPolyline(check, 3, accent, 0, 2 * u);
			}
			ImGui::PopID();
		}
		ImGui::PopFont();
		ImGui::PopStyleVar();
		ImGui::EndPopup();
	}

	ListCommandItem::ListCommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<ListCommand>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void ListCommandItem::Draw()
	{
		DrawField(0.f);
	}

	void ListCommandItem::DrawField(float fieldWidth)
	{
		if (!m_Command)
		{
			ImGui::TextUnformatted(TR("Unknown list!"));
			return;
		}

		const auto displayLabel = Localization::TrWithId(m_LabelOverride.value_or(m_Command->GetLabel()), m_Command->GetName());
		const bool inlineField = fieldWidth > 0.f;
		if (!inlineField && Compact::active && Compact::wide)
			return DrawWideList(*m_Command, displayLabel.c_str());

		const int current = m_Command->GetState();
		const auto& list = m_Command->GetList();
		const auto& name = m_Command->GetName();
		const char* preview = "";
		float width = 0.0f;
		for (const auto& [value, text] : list)
		{
			const char* option = Localization::ListOption(name, text);
			if (value == current)
				preview = option;
			if (!inlineField)
				width = std::max(width, ImGui::CalcTextSize(option).x);
		}

		// An external form supplies the caption and owns the available width.
		const auto field = inlineField ? "###" + name
		                              : Compact::Field(displayLabel, width + ImGui::GetFrameHeight() + 2.0f * ImGui::GetStyle().FramePadding.x);
		if (inlineField)
			ImGui::SetNextItemWidth(fieldWidth);
		if (ImGui::BeginCombo(field.c_str(), preview))
		{
			for (const auto& [value, text] : list)
			{
				ImGui::PushID(value);
				if (ImGui::Selectable(Localization::ListOption(name, text), value == current))
					m_Command->SetState(value);
				if (value == current)
					ImGui::SetItemDefaultFocus();
				ImGui::PopID();
			}
			ImGui::EndCombo();
		}

		if (ImGui::IsItemHovered() && !m_Command->GetDescription().empty())
		{
			DrawCommandTooltip(*m_Command);
		}

		if (inlineField && Compact::wide && ImGui::IsItemHovered() && ImGui::IsMouseReleased(ImGuiMouseButton_Right))
			Favorites::Toggle(name);
		else if (ImGui::BeginPopupContextItem())
		{
			const bool isFav = Favorites::IsFavorite(m_Command->GetHash());
			if (ImGui::MenuItem(isFav ? TR("Remove from Favorites") : TR("Add to Favorites")))
				Favorites::Toggle(m_Command->GetName());
			ImGui::EndPopup();
		}
	}
}
