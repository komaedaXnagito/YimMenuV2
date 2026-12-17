#include "core/frontend/manager/Localization.hpp"
#include <algorithm>
#include "game/frontend/Menu.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "game/frontend/submenus/Settings/GUISettings.hpp"

namespace YimMenu
{
	void RenderModernVTheme()
	{
		YimMenu::SyncColorCommandsToStyle();

		ImGuiIO& io = ImGui::GetIO();
		ImDrawList* drawList = ImGui::GetBackgroundDrawList();

		const auto& submenus = UIManager::GetSubmenus();
		if (submenus.empty() || io.DisplaySize.x <= 48.0f || io.DisplaySize.y <= 48.0f)
			return;

		// Reserve a label and a gap within each row, even at large font sizes.
		const float scale = std::max(1.0f, ImGui::GetFontSize() / Menu::Font::g_DefaultFontSize);
		const float bubbleSpacing = std::min(80.0f * scale, (io.DisplaySize.y - 48.0f) / submenus.size());
		const float labelHeight = std::min(ImGui::GetFontSize(), bubbleSpacing * 0.52f);
		const float bubbleSize = std::min(35.0f * scale, bubbleSpacing * 0.78f - labelHeight);
		if (bubbleSize < 2.0f || labelHeight < 1.0f)
			return;
		const float rounding = 8.0f;
		float navWidth = bubbleSize;
		for (const auto& submenu : submenus)
			navWidth = std::max(navWidth, ImGui::GetFont()->CalcTextSizeA(labelHeight, FLT_MAX, 0.0f, TR(submenu->m_Name)).x);

		static ImVec2 basePosOffset = ImVec2(0, 0);
		static bool dragging = false;
		static ImVec2 dragStart = ImVec2(0, 0);

		ImVec2 defaultBasePos(std::max(40.0f, (navWidth - bubbleSize) * 0.5f + 16.0f), 40.0f);
		ImVec2 basePos = defaultBasePos + basePosOffset;

		ImGui::SetNextWindowPos(ImVec2(0, 0));
		ImGui::SetNextWindowSize(io.DisplaySize);
		ImGui::Begin("##BubbleInputWindow", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoBringToFrontOnFocus);

		auto activeSubmenu = YimMenu::UIManager::GetActiveSubmenu();

		for (size_t i = 0; i < submenus.size(); ++i)
		{
			auto& submenu = submenus[i];

			ImVec2 bubblePos(basePos.x, basePos.y + i * bubbleSpacing + 2);
			ImVec2 center(bubblePos.x + bubbleSize / 2.0f, bubblePos.y + bubbleSize / 2.0f);

			ImGui::SetCursorScreenPos(bubblePos);
			ImGui::PushID(static_cast<int>(i));

			// Invisible button logic
			ImGui::InvisibleButton("##Bubble", ImVec2(bubbleSize, bubbleSize));
			bool hovered = ImGui::IsItemHovered();
			bool clicked = ImGui::IsItemClicked();

			if (clicked)
			{
				if (submenu == activeSubmenu)
					YimMenu::UIManager::SetShowContentWindow(!YimMenu::UIManager::ShowingContentWindow());
				else
				{
					YimMenu::UIManager::SetActiveSubmenu(submenu);
					YimMenu::UIManager::SetShowContentWindow(true);
				}
			}

			// Colors from ImGui style
			ImU32 buttonColor = ImGui::GetColorU32(ImGuiCol_Button);
			ImU32 hoverColor = ImGui::GetColorU32(ImGuiCol_ButtonHovered);
			ImU32 activeColor = ImGui::GetColorU32(ImGuiCol_ButtonActive);
			ImU32 borderColor = ImGui::GetColorU32(ImGuiCol_Border);
			ImU32 iconColor = ImGui::GetColorU32(ImGuiCol_Text);

			// Final fill color
			ImU32 fillColor = (submenu == activeSubmenu) ? activeColor : (hovered ? hoverColor : buttonColor);

			// Draw filled button bubble
			drawList->AddRectFilled(bubblePos, bubblePos + ImVec2(bubbleSize, bubbleSize), fillColor, rounding);
			drawList->AddRect(bubblePos, bubblePos + ImVec2(bubbleSize, bubbleSize), borderColor, rounding, ImDrawFlags_None, 1.0f);

			// Draw icon centered (text color always)
			ImGui::PushFont(Menu::Font::g_AwesomeFont, bubbleSize * 0.75f);
			ImVec2 iconSize = ImGui::CalcTextSize(submenu->m_Icon.c_str());
			ImVec2 iconPos(center.x - iconSize.x / 2, center.y - iconSize.y / 2);
			drawList->AddText(YimMenu::Menu::Font::g_AwesomeFont, 0.0f, iconPos, iconColor, submenu->m_Icon.c_str());
			ImGui::PopFont();

			// Draw label below bubble
			const char* label = TR(submenu->m_Name);
			ImVec2 labelSize = ImGui::GetFont()->CalcTextSizeA(labelHeight, FLT_MAX, 0.0f, label);
			ImVec2 labelPos(center.x - labelSize.x / 2, bubblePos.y + bubbleSize + bubbleSpacing * 0.12f);
			ImVec2 bgMin = labelPos - ImVec2(6, 2);
			ImVec2 bgMax = labelPos + labelSize + ImVec2(6, 2);
			drawList->AddRectFilled(bgMin, bgMax, ImGui::GetColorU32(ImGuiCol_ChildBg));
			drawList->AddRect(bgMin, bgMax, borderColor, 4.0f);
			drawList->AddText(ImGui::GetFont(), labelHeight, labelPos, iconColor, label);

			ImGui::PopID();
		}

		// Drag zone (optional repositioning)
		ImVec2 dragZoneMin = ImVec2(basePos.x + bubbleSize + 10, basePos.y);
		ImVec2 dragZoneMax = ImVec2(basePos.x + bubbleSize + 10 + bubbleSpacing, basePos.y + bubbleSpacing * submenus.size());
		ImGui::SetCursorScreenPos(dragZoneMin);
		ImGui::InvisibleButton("##BubbleDragZone", dragZoneMax - dragZoneMin);

		if (ImGui::IsItemActive())
		{
			if (!dragging)
			{
				dragging = true;
				dragStart = io.MousePos;
			}
			else
			{
				ImVec2 delta = io.MousePos - dragStart;
				basePosOffset += delta;
				dragStart = io.MousePos;
			}
		}
		else
		{
			dragging = false;
		}

		ImGui::End();

		// Content window
		if (YimMenu::UIManager::ShowingContentWindow() && activeSubmenu)
		{
			const float left = defaultBasePos.x + (navWidth + bubbleSize) * 0.5f + 24.0f;
			const float availableWidth = std::max(1.0f, io.DisplaySize.x - left - 16.0f);
			const float windowWidth = std::min(availableWidth, std::max(io.DisplaySize.x * 0.4f, 600.0f * scale));
			const float centerX = std::max(left, (io.DisplaySize.x - windowWidth) * 0.5f);
			const float centerY = io.DisplaySize.y * 0.2f;
			const ImVec2 windowSize(windowWidth, std::min(io.DisplaySize.y * 0.76f, std::max(io.DisplaySize.y * 0.4f, 350.0f * scale)));

			const ImVec2 maxSize(io.DisplaySize.x * 0.94f, io.DisplaySize.y * 0.94f);
			ImGui::SetNextWindowSizeConstraints(ImVec2(std::min(500.0f * scale, maxSize.x), std::min(280.0f * scale, maxSize.y)), maxSize);
			ImGui::SetNextWindowSize(windowSize, ImGuiCond_FirstUseEver);
			ImGui::SetNextWindowPos(ImVec2(centerX, centerY), ImGuiCond_FirstUseEver);

			if (ImGui::Begin("##Categories&Content", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse))
			{
				KeepMenuWindowVisible();
				ImGui::SetNextWindowSizeConstraints(ImVec2(0, 0), ImVec2(FLT_MAX, ImGui::GetContentRegionAvail().y * 0.4f));
				if (ImGui::BeginChild("##categorySelectors", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY))
					activeSubmenu->DrawCategorySelectors();
				ImGui::EndChild();

				if (ImGui::BeginChild("##options", ImVec2(0, 0), ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar))
				{
					ImFont* optionsFont = YimMenu::UIManager::GetOptionsFont();
					if (optionsFont)
						ImGui::PushFont(optionsFont);

					activeSubmenu->Draw();

					if (optionsFont)
						ImGui::PopFont();
				}
				ImGui::EndChild();
			}
			ImGui::End();
		}
	}
}
