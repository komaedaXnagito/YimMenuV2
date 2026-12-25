#include "Items.hpp"
#include "core/frontend/manager/styles/Compact/Compact.hpp"
#include "DrawHotkey.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/HotkeySystem.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "core/frontend/manager/Favorites.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "core/frontend/widgets/toggle/imgui_toggle.hpp"
#include "core/frontend/widgets/toggle/imgui_toggle_palette.hpp"

#include <algorithm>
#include <format>

namespace YimMenu
{
	BoolCommandItem::BoolCommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<BoolCommand>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void BoolCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::TextUnformatted(TR("Unknown!"));
			return;
		}

		const std::string rawLabel = m_LabelOverride.has_value() ? m_LabelOverride.value() : m_Command->GetLabel();
		const std::string displayLabel = Localization::TrWithId(rawLabel, m_Command->GetName());
		const char* label = displayLabel.c_str();
		bool enabled = m_Command->GetState();
		bool changed = false;

		if (Compact::active)
			changed = Compact::Row(label, &enabled);
		else if (UIManager::IsSleekTheme())
		{
			const auto& style = ImGui::GetStyle();
			const ImVec4 accent = style.Colors[ImGuiCol_SliderGrab];
			static ImGuiTogglePalette onPalette{};
			static ImGuiTogglePalette offPalette{};

			onPalette.Knob = ImVec4(0.97f, 0.98f, 1.00f, 1.0f);
			onPalette.KnobHover = ImVec4(1.00f, 1.00f, 1.00f, 1.0f);
			onPalette.Frame = accent;
			onPalette.FrameHover = ImVec4(
			    std::clamp(accent.x * 1.12f, 0.0f, 1.0f),
			    std::clamp(accent.y * 1.12f, 0.0f, 1.0f),
			    std::clamp(accent.z * 1.12f, 0.0f, 1.0f),
			    1.0f);

			offPalette.Knob = ImVec4(0.75f, 0.78f, 0.84f, 1.0f);
			offPalette.KnobHover = ImVec4(0.92f, 0.94f, 0.98f, 1.0f);
			offPalette.Frame = style.Colors[ImGuiCol_FrameBg];
			offPalette.FrameHover = style.Colors[ImGuiCol_FrameBgHovered];

			ImGuiToggleConfig cfg{};
			cfg.Flags = ImGuiToggleFlags_Animated;
			cfg.AnimationDuration = 0.12f;
			cfg.FrameRounding = 1.0f;
			cfg.KnobRounding = 1.0f;
			const float height = std::max(18.0f, ImGui::GetTextLineHeight());
			cfg.Size = ImVec2(height * 1.9f, height);
			cfg.On.KnobInset = 2.0f;
			cfg.Off.KnobInset = 2.0f;
			cfg.On.Palette = &onPalette;
			cfg.Off.Palette = &offPalette;

			changed = ImGui::Toggle(label, &enabled, cfg);
		}
		else
		{
			changed = ImGui::Toggle(label, &enabled, ImGuiToggleFlags_Animated);
		}

		if (changed)
			m_Command->SetState(enabled);

		auto windowLabel = std::format("{} {}##hk_{}", TR(m_Command->GetLabel()), TR("Hotkeys"), m_Command->GetName());
		bool openHotkeyPopup = false;

		if (ImGui::IsItemHovered())
		{
			DrawCommandTooltip(*m_Command, true);

			if (GetAsyncKeyState(VK_OEM_3) & 0x8000)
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
