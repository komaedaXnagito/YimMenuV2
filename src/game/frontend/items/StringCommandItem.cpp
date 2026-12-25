#include "Items.hpp"
#include "core/frontend/manager/styles/Compact/Compact.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/StringCommand.hpp"
#include "core/frontend/manager/Favorites.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "imgui.h"

namespace YimMenu
{
	StringCommandItem::StringCommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<StringCommand>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void StringCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::TextUnformatted(TR("Unknown string command!"));
			return;
		}

		std::string current_value = m_Command->GetString();
		char buffer[256];
		memset(buffer, 0, sizeof(buffer));
		memcpy(buffer, current_value.c_str(), std::min(current_value.size(), sizeof(buffer) - 1));

		const std::string rawLabel = m_LabelOverride.value_or(m_Command->GetLabel());
		const std::string displayLabel = Localization::TrWithId(rawLabel, m_Command->GetName());
		const auto field = Compact::Field(displayLabel, std::max(260.0f, ImGui::GetFontSize() * 12.0f));
		if (ImGui::InputText(field.c_str(), buffer, sizeof(buffer)))
		{
			m_Command->SetStringValue(buffer);
		}

		if (ImGui::IsItemHovered() && !m_Command->GetDescription().empty())
		{
			DrawCommandTooltip(*m_Command);
		}

		if (Compact::wide && !ImGui::GetIO().KeyShift && ImGui::IsItemHovered() && ImGui::IsMouseReleased(ImGuiMouseButton_Right))
			Favorites::Toggle(m_Command->GetName());
		else if (ImGui::BeginPopupContextItem())
		{
			const bool isFav = Favorites::IsFavorite(m_Command->GetHash());
			if (ImGui::MenuItem(isFav ? TR("Remove from Favorites") : TR("Add to Favorites")))
				Favorites::Toggle(m_Command->GetName());
			ImGui::EndPopup();
		}
	}
}
