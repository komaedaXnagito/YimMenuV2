#include "Items.hpp"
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
			ImGui::Text("Unknown list!");
			return;
		}

		int current_val = m_Command->GetState();
		auto& list = m_Command->GetList();
		const char* largest_string = "";
		std::size_t largest_string_len = 0;

		if (!m_SelectedItem.has_value() || !m_ItemWidth.has_value())
		{
			for (auto& item : list)
			{
				if (item.first == current_val)
				{
					m_SelectedItem = item.second;
				}

				int length = static_cast<int>(strlen(item.second));
				if (length > largest_string_len)
				{
					largest_string = item.second;
					largest_string_len = length;
				}
			}

			if (!m_SelectedItem.has_value())
				m_SelectedItem = "";

			auto size = ImGui::CalcTextSize(largest_string);
			m_ItemWidth = static_cast<int>(size.x + 44.0f);
		}
		else
		{
			// Keep preview synced if state changed elsewhere (e.g. from global search or settings load)
			for (auto& item : list)
			{
				if (item.first == current_val)
				{
					m_SelectedItem = item.second;
					break;
				}
			}
		}

		ImGui::SetNextItemWidth(static_cast<float>(m_ItemWidth.value()));
		const std::string rawLabel = m_LabelOverride.value_or(m_Command->GetLabel());
		const std::string displayLabel = Localization::TrWithId(rawLabel, m_Command->GetName());
		if (ImGui::BeginCombo(displayLabel.c_str(), m_SelectedItem.value().c_str()))
		{
			for (auto& el : list)
			{
				if (ImGui::Selectable(el.second, el.first == current_val))
				{
					current_val = el.first;
					m_Command->SetState(el.first);
					m_SelectedItem = el.second;
				}

				if (el.first == current_val)
				{
					m_SelectedItem = el.second;
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}

		if (ImGui::IsItemHovered() && !m_Command->GetDescription().empty())
		{
			ImGui::SetTooltip("%s", TR(m_Command->GetDescription()));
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
