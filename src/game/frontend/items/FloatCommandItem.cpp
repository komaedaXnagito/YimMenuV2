#include "Items.hpp"
#include "WideInputs.hpp"
#include "core/frontend/manager/styles/Compact/Compact.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/FloatCommand.hpp"
#include "core/frontend/manager/Favorites.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/widgets/toggle/imgui_toggle.hpp"

namespace YimMenu
{
	FloatCommandItem::FloatCommandItem(joaat_t id, std::optional<std::string> label_override, bool use_slider) :
	    m_useSlider(use_slider),
	    m_Command(Commands::GetCommand<FloatCommand>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void FloatCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::TextUnformatted(TR("Unknown!"));
			return;
		}

		const std::string rawLabel = m_LabelOverride.has_value() ? m_LabelOverride.value() : m_Command->GetLabel();
		const std::string displayLabel = Localization::TrWithId(rawLabel, m_Command->GetName());
		if (Compact::active && Compact::wide)
			return WideInputs::Number(*m_Command, displayLabel.c_str(), m_useSlider);

		auto value = m_Command->GetState();
		const auto field = Compact::Field(displayLabel, std::max(160.0f, ImGui::GetFontSize() * 8.0f));
		const char* label = field.c_str();
		if (!m_Command->GetMinimum().has_value() || !m_Command->GetMaximum().has_value() || !m_useSlider)
		{
			if (ImGui::InputFloat(label, &value))
			{
				m_Command->SetState(value);
			}
		}
		else
		{
			if (ImGui::SliderFloat(label, &value, m_Command->GetMinimum().value(), m_Command->GetMaximum().value()))
			{
				m_Command->SetState(value);
			}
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
