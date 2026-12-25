#include "Items.hpp"
#include "core/frontend/manager/styles/Compact/Compact.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/commands/Commands.hpp"
#include "core/frontend/manager/Favorites.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "game/backend/Players.hpp"
#include "game/commands/PlayerCommand.hpp"

namespace YimMenu
{
	PlayerCommandItem::PlayerCommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<PlayerCommand>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void PlayerCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::TextUnformatted(TR("Unknown!"));
			return;
		}

		const std::string rawLabel = m_LabelOverride.has_value() ? m_LabelOverride.value() : m_Command->GetLabel();
		const std::string displayLabel = Localization::TrWithId(rawLabel, m_Command->GetName());

		if (Compact::active ? Compact::Row(displayLabel.c_str()) : ImGui::Button(displayLabel.c_str()))
		{
			auto command = m_Command;
			FiberPool::Push([command] {
				if (Players::GetSelected().IsValid())
					command->Call(Players::GetSelected());
			});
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
