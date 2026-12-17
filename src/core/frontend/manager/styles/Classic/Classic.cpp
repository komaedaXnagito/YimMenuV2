#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "game/frontend/Menu.hpp"
#include "game/frontend/submenus/Settings/GUISettings.hpp"

namespace YimMenu
{
	void RenderClassicTheme()
	{
		SyncColorCommandsToStyle();

		const auto screen = ImGui::GetIO().DisplaySize;
		if (screen.x <= 0.0f || screen.y <= 0.0f)
			return;

		const auto& style = ImGui::GetStyle();
		const float scale = std::max(1.0f, ImGui::GetFontSize() / Menu::Font::g_DefaultFontSize);
		const ImVec2 maxSize(screen.x * 0.96f, screen.y * 0.96f);
		const ImVec2 minSize(std::min(640.0f * scale, maxSize.x), std::min(400.0f * scale, maxSize.y));
		const ImVec2 initial(std::max(screen.x * 0.4f, minSize.x), std::max(screen.y * 0.4f, minSize.y));
		ImGui::SetNextWindowSizeConstraints(minSize, maxSize);
		ImGui::SetNextWindowSize(initial, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowPos(ImVec2(screen.x * 0.5f, screen.y * 0.5f), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));

		constexpr auto flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoCollapse;
		if (ImGui::Begin("##ClassicInputWindow", nullptr, flags))
		{
			KeepMenuWindowVisible();
			const auto& submenus = UIManager::GetSubmenus();
			const auto available = ImGui::GetContentRegionAvail();
			float labelWidth = ImGui::CalcTextSize("YimMenuV2").x;
			for (const auto& submenu : submenus)
				labelWidth = std::max(labelWidth, ImGui::CalcTextSize(TR(submenu->m_Name)).x);

			const float sidebar = std::min(available.x * 0.35f,
			    std::max(120.0f, labelWidth + 2.0f * style.WindowPadding.x + style.ScrollbarSize + 8.0f));
			ImGui::BeginGroup();
			if (ImGui::BeginChild("##submenus", ImVec2(sidebar, -ImGui::GetTextLineHeightWithSpacing()), ImGuiChildFlags_Borders))
			{
				for (const auto& submenu : submenus)
				{
					auto subLabel = Localization::TrWithId(submenu->m_Name, submenu->m_Name);
					if (ImGui::Selectable(subLabel.c_str(), submenu == UIManager::GetActiveSubmenu()))
					{
						UIManager::SetActiveSubmenu(submenu);
						UIManager::SetShowContentWindow(true);
					}
				}
			}
			ImGui::EndChild();
			ImGui::TextUnformatted("YimMenuV2");
			ImGui::EndGroup();

			ImGui::SameLine();
			ImGui::BeginGroup();
			const auto active = UIManager::GetActiveSubmenu();
			const float rowHeight = std::max(35.0f, ImGui::GetFrameHeight()) + 2.0f * style.WindowPadding.y + 2.0f;
			ImGui::SetNextWindowSizeConstraints(ImVec2(0, rowHeight), ImVec2(available.x, std::max(rowHeight, available.y * 0.4f)));
			if (ImGui::BeginChild("##minisubmenus", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY))
			{
				if (active)
					active->DrawCategorySelectors();
			}
			ImGui::EndChild();

			if (ImGui::BeginChild("##options", ImVec2(0, 0), ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar))
			{
				auto optionsFont = UIManager::GetOptionsFont();
				if (optionsFont)
					ImGui::PushFont(optionsFont);
				if (active)
					active->Draw();
				if (optionsFont)
					ImGui::PopFont();
			}
			ImGui::EndChild();
			ImGui::EndGroup();
		}
		ImGui::End();
	}
}
