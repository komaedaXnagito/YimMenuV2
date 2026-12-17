#include "core/frontend/manager/Localization.hpp"
#include <algorithm>
#include "game/frontend/Menu.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "game/frontend/submenus/Settings/GUISettings.hpp"

namespace YimMenu
{
	void RenderModularTheme()
	{
		YimMenu::SyncColorCommandsToStyle();

		ImGuiIO& io = ImGui::GetIO();
		ImDrawList* drawList = ImGui::GetBackgroundDrawList();
		const auto& submenus = UIManager::GetSubmenus();
		auto activeSubmenu = UIManager::GetActiveSubmenu();
		if (submenus.empty() || io.DisplaySize.x <= 50.0f || io.DisplaySize.y <= 50.0f)
			return;

		const float scale = std::max(1.0f, ImGui::GetFontSize() / Menu::Font::g_DefaultFontSize);
		const float bubblePadding = 10.0f;
		const float leftOffset = 25.0f;
		const float topOffset = 25.0f;
		const float rowHeight = (io.DisplaySize.y - 2 * topOffset) / submenus.size();
		const float defaultHeight = std::clamp(rowHeight - bubblePadding, 60.0f, 80.0f * scale);
		float defaultWidth = 80.0f;
		for (const auto& submenu : submenus)
			defaultWidth = std::max(defaultWidth, ImGui::CalcTextSize(TR(submenu->m_Name)).x + 16.0f);

		for (size_t i = 0; i < submenus.size(); ++i)
		{
			auto& submenu = submenus[i];
			std::string windowId = "NavItem_" + submenu->m_Name;

			ImVec2 startPos(leftOffset, topOffset + i * (defaultHeight + bubblePadding));
			ImVec2 defaultSize(defaultWidth, defaultHeight);

			ImGui::SetNextWindowPos(startPos, ImGuiCond_FirstUseEver);
			ImGui::SetNextWindowSize(defaultSize, ImGuiCond_FirstUseEver);
			ImGui::SetNextWindowSizeConstraints(ImVec2(60, 60), ImVec2(std::max(defaultWidth, 200.0f), std::max(defaultHeight, 200.0f)));
			ImGui::SetNextWindowBgAlpha(0.0f); // Transparent background

			if (ImGui::Begin(windowId.c_str(), nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar))
			{
				ImVec2 winPos = ImGui::GetWindowPos();
				if (winPos.y + ImGui::GetWindowHeight() > io.DisplaySize.y)
					winPos = KeepMenuWindowVisible(startPos);
				ImVec2 winSize = ImGui::GetWindowSize();
				const float centerX = winPos.x + winSize.x * 0.5f;
				// Saved and manually resized tiles may be smaller than the new defaults.
				const char* label = TR(submenu->m_Name);
				const float labelWidth = ImGui::CalcTextSize(label).x;
				const float fit = std::min(1.0f, (winSize.x - 12.0f) / std::max(labelWidth, 1.0f));
				const float labelHeight = std::min(winSize.y - 40.0f, ImGui::GetFontSize() * fit);
				const ImVec2 labelSize = ImGui::GetFont()->CalcTextSizeA(labelHeight, FLT_MAX, 0.0f, label);

				ImU32 borderColor = ImGui::GetColorU32(ImGuiCol_Border);
				ImU32 textColor = ImGui::GetColorU32(ImGuiCol_Text);
				ImU32 buttonColor = ImGui::GetColorU32(ImGuiCol_Button);
				ImU32 hoverColor = ImGui::GetColorU32(ImGuiCol_ButtonHovered);
				ImU32 activeColor = ImGui::GetColorU32(ImGuiCol_ButtonActive);

				ImVec2 bubbleSize = winSize - ImVec2(20, labelSize.y + 20.0f);
				ImVec2 bubblePos(winPos.x + (winSize.x - bubbleSize.x) / 2, winPos.y + 10);

				ImGui::SetCursorScreenPos(bubblePos);
				ImGui::InvisibleButton(("##bubble_" + submenu->m_Name).c_str(), bubbleSize);
				bool hovered = ImGui::IsItemHovered();
				bool clicked = ImGui::IsItemClicked();

				if (clicked)
				{
					if (activeSubmenu == submenu)
						UIManager::SetShowContentWindow(!UIManager::ShowingContentWindow());
					else
					{
						UIManager::SetActiveSubmenu(submenu);
						UIManager::SetShowContentWindow(true);
					}
				}

				ImU32 bubbleBgColor = (submenu == activeSubmenu) ? activeColor : (hovered ? hoverColor : buttonColor);
				// Button
				drawList->AddRectFilled(bubblePos, bubblePos + bubbleSize, bubbleBgColor, 10.0f);
				drawList->AddRect(bubblePos, bubblePos + bubbleSize, borderColor, 10.0f, 0, 1.5f);

				// Icon
				const float iconScale = std::min(bubbleSize.x, bubbleSize.y) * 0.6f;
				ImGui::PushFont(Menu::Font::g_AwesomeFont, iconScale);
				ImVec2 iconSize = ImGui::CalcTextSize(submenu->m_Icon.c_str());
				ImVec2 iconPos(centerX - iconSize.x / 2, bubblePos.y + bubbleSize.y / 2 - iconSize.y / 2);
				drawList->AddText(Menu::Font::g_AwesomeFont, iconScale, iconPos, textColor, submenu->m_Icon.c_str());
				ImGui::PopFont();

				// Label below button
				ImVec2 labelPos(centerX - labelSize.x / 2, bubblePos.y + bubbleSize.y + 6);
				drawList->AddText(ImGui::GetFont(), labelHeight, labelPos, textColor, label);
			}
			ImGui::End();
		}

		const float contentX = leftOffset + defaultWidth + bubblePadding;
		const float contentWidth = std::max(100.0f, io.DisplaySize.x - contentX - leftOffset);
		const float categoryHeight = std::min(io.DisplaySize.y * 0.3f, 2 * ImGui::GetFrameHeight() + 48.0f);
		if (activeSubmenu)
		{
			ImGui::SetNextWindowPos(ImVec2(contentX, topOffset), ImGuiCond_FirstUseEver);
			ImGui::SetNextWindowSizeConstraints(ImVec2(std::min(contentWidth, 500.0f * scale), 0), ImVec2(contentWidth, categoryHeight));
			if (ImGui::Begin("##CategorySelectorWindow", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize))
			{
				KeepMenuWindowVisible();
				activeSubmenu->DrawCategorySelectors();
			}
			ImGui::End();
		}

		if (UIManager::ShowingContentWindow() && activeSubmenu)
		{
			const float contentY = topOffset + categoryHeight + bubblePadding;
			const ImVec2 defaultSize(std::min(contentWidth, std::max(io.DisplaySize.x / 2.8f, 600.0f * scale)),
			    std::min(std::max(io.DisplaySize.y * 0.4f, 350.0f * scale), std::max(1.0f, io.DisplaySize.y - contentY - topOffset)));
			const ImVec2 maxSize(contentWidth, std::max(1.0f, io.DisplaySize.y - contentY - topOffset));
			ImGui::SetNextWindowSizeConstraints(ImVec2(std::min(500.0f * scale, maxSize.x), std::min(280.0f * scale, maxSize.y)), maxSize);
			ImGui::SetNextWindowPos(ImVec2(contentX, contentY), ImGuiCond_FirstUseEver);
			ImGui::SetNextWindowSize(defaultSize, ImGuiCond_FirstUseEver);

			if (ImGui::Begin("##OptionsContentWindow", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_HorizontalScrollbar))
			{
				KeepMenuWindowVisible();
				ImFont* optionsFont = UIManager::GetOptionsFont();
				if (optionsFont)
					ImGui::PushFont(optionsFont);
				activeSubmenu->Draw();
				if (optionsFont)
					ImGui::PopFont();
			}
			ImGui::End();
		}
	}
}
