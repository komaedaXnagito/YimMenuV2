#include "Items.hpp"
#include "core/frontend/manager/styles/Compact/Compact.hpp"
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
	void DrawCommandTooltip(Command& command, bool showShortcuts)
	{
		if (Compact::active && !ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort | ImGuiHoveredFlags_Stationary))
			return;
		const auto& description = command.GetDescription();
		if ((description.empty() && !showShortcuts) || !ImGui::BeginTooltip())
			return;

		const float width = std::min(ImGui::GetFontSize() * 26.0f, ImGui::GetIO().DisplaySize.x * 0.65f);
		ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
		if (!description.empty())
			ImGui::TextUnformatted(TR(description));
		if (showShortcuts)
			ImGui::TextDisabled("%s", Compact::wide ? TR("Right-click to favorite. Shift + right-click for hotkeys.") : TR("Right-click for Favorites / Hotkey"));
		ImGui::PopTextWrapPos();
		ImGui::EndTooltip();
	}

	CommandItem::CommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<Command>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void CommandItem::Draw()
	{
		DrawButton(0.f);
	}

	void CommandItem::DrawButton(float width)
	{
		if (!m_Command)
		{
			ImGui::TextUnformatted(TR("Unknown!"));
			return;
		}

		const std::string rawLabel = m_LabelOverride.has_value() ? m_LabelOverride.value() : m_Command->GetLabel();
		const std::string displayLabel = Localization::TrWithId(rawLabel, m_Command->GetName());
		const bool pressed = width <= 0.f && Compact::active ? Compact::Row(displayLabel.c_str())
		                                                  : ImGui::Button(displayLabel.c_str(), {width, 0.f});
		if (pressed)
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
			DrawCommandTooltip(*m_Command, true);

			if (GetAsyncKeyState(VK_CAPITAL) & 0x8000)
				openHotkeyPopup = true;
		}

		if (Compact::wide && !ImGui::GetIO().KeyShift && ImGui::IsItemHovered() && ImGui::IsMouseReleased(ImGuiMouseButton_Right))
			Favorites::Toggle(m_Command->GetName());
		else if (ImGui::BeginPopupContextItem())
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

		ImGui::SetNextWindowSize(ImVec2(std::min(ImGui::GetIO().DisplaySize.x * 0.92f, std::max(500.0f, 32.0f * ImGui::GetFontSize())), 0), ImGuiCond_Appearing);
		if (ImGui::BeginPopupModal(windowLabel.c_str(), nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar))
		{
			ImGui::PushTextWrapPos(0.0f);
			ImGui::BulletText("%s", TR("Hold the button below and press your desired key combination"));
			ImGui::BulletText("%s", TR("Click any bound key to remove it, or press Clear"));
			ImGui::PopTextWrapPos();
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
