#include "Items.hpp"
#include "DrawHotkey.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/HotkeySystem.hpp"
#include "core/frontend/manager/Favorites.hpp"
#include "core/frontend/manager/Localization.hpp"

#include <format>

namespace YimMenu
{
	CommandItem::CommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<Command>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void CommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::TextUnformatted(TR("Unknown!"));
			return;
		}

		const std::string rawLabel = m_LabelOverride.has_value() ? m_LabelOverride.value() : m_Command->GetLabel();
		const std::string displayLabel = Localization::TrWithId(rawLabel, m_Command->GetName());
		if (ImGui::Button(displayLabel.c_str()))
		{
			// Capture the command by value, not 'this'. This item may be drawn from a
			// Lua command handle's :draw() and gets destroyed before the FiberPool task runs.
			auto command = m_Command;
			FiberPool::Push([command] {
				command->Call();
			});
		}

		auto windowLabel = std::format("{} {}##hk_{}", TR(m_Command->GetLabel()), TR("Hotkeys"), m_Command->GetName());
		bool openHotkeyPopup = false;

		if (ImGui::IsItemHovered())
		{
			const auto& desc = m_Command->GetDescription();
			ImGui::BeginTooltip();
			if (!desc.empty())
				ImGui::TextUnformatted(TR(desc));
			ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
			ImGui::TextUnformatted(TR("Right-click for Favorites / Hotkey"));
			ImGui::PopStyleColor();
			ImGui::EndTooltip();

			if (GetAsyncKeyState(VK_CAPITAL) & 0x8000)
				openHotkeyPopup = true;
		}

		if (ImGui::BeginPopupContextItem())
		{
			const bool isFav = Favorites::IsFavorite(m_Command->GetHash());
			if (ImGui::MenuItem(isFav ? TR("Remove from Favorites") : TR("Add to Favorites")))
				Favorites::Toggle(m_Command->GetName());

			if (ImGui::MenuItem(TR("Bind Hotkey...")))
				openHotkeyPopup = true;

			ImGui::EndPopup();
		}

		if (openHotkeyPopup)
			ImGui::OpenPopup(windowLabel.c_str());

		ImGui::SetNextWindowSize(ImVec2(500, 145), ImGuiCond_Appearing);
		if (ImGui::BeginPopupModal(windowLabel.c_str(), nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar))
		{
			ImGui::BulletText("%s", TR("Hold the button below and press your desired key combination"));
			ImGui::BulletText("%s", TR("Click any bound key to remove it, or press Clear"));
			ImGui::Separator();
			ImGui::Spacing();

			HotkeySystem::SetBeingModifed(true);

			if (auto it = g_HotkeySystem.m_CommandHotkeys.find(m_Command->GetHash()); it != g_HotkeySystem.m_CommandHotkeys.end())
				DrawHotkey(&it->second, TR(m_Command->GetLabel()));

			ImGui::Spacing();
			if (ImGui::Button(TR("Close")) || ((!ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) && ImGui::IsMouseClicked(ImGuiMouseButton_Left)))
			{
				HotkeySystem::SetBeingModifed(false);
				ImGui::CloseCurrentPopup();
			}

			ImGui::EndPopup();
		}
	}
}
