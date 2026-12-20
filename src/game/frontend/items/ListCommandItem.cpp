#include "Items.hpp"
#include "core/frontend/manager/styles/Compact/Compact.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/frontend/manager/Favorites.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/widgets/toggle/imgui_toggle.hpp"

namespace YimMenu
{
	ListCommandItem::ListCommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<ListCommand>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void ListCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::TextUnformatted(TR("Unknown list!"));
			return;
		}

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
			width = std::max(width, ImGui::CalcTextSize(option).x);
		}

		const auto displayLabel = Localization::TrWithId(m_LabelOverride.value_or(m_Command->GetLabel()), name);
		const auto field = Compact::Field(displayLabel, width + ImGui::GetFrameHeight() + 2.0f * ImGui::GetStyle().FramePadding.x);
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

		if (ImGui::BeginPopupContextItem())
		{
			const bool isFav = Favorites::IsFavorite(m_Command->GetHash());
			if (ImGui::MenuItem(isFav ? TR("Remove from Favorites") : TR("Add to Favorites")))
				Favorites::Toggle(m_Command->GetName());
			ImGui::EndPopup();
		}
	}
}
