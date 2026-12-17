#include "core/frontend/manager/Localization.hpp"
#include <algorithm>
#include "game/frontend/Menu.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "game/frontend/submenus/Settings/GUISettings.hpp"

namespace YimMenu
{
	void RenderModernTheme()
	{
		YimMenu::SyncColorCommandsToStyle();

		ImGuiIO& io = ImGui::GetIO();
		ImDrawList* drawList = ImGui::GetBackgroundDrawList();

		const auto& submenus = UIManager::GetSubmenus();
		if (submenus.empty() || io.DisplaySize.x <= 24.0f || io.DisplaySize.y <= 24.0f)
			return;

		// Give longer translations more space. Shrink the row only if it exceeds the viewport.
		const float scale = std::max(1.0f, ImGui::GetFontSize() / Menu::Font::g_DefaultFontSize);
		const float iconBox = std::min(55.0f * scale, io.DisplaySize.y * 0.1f);
		const auto cellWidth = [iconBox](const char* label) {
			return std::max(iconBox, ImGui::CalcTextSize(label).x) + 20.0f;
		};
		float rowWidth = 0.0f;
		for (const auto& submenu : submenus)
			rowWidth += cellWidth(TR(submenu->m_Name));
		const float fit = std::min(1.0f, (io.DisplaySize.x - 24.0f) / rowWidth);
		rowWidth *= fit;
		const float bubbleSize = iconBox * fit;
		const float labelHeight = ImGui::GetFontSize() * fit;
		if (bubbleSize < 2.0f || labelHeight < 1.0f)
			return;
		const float rounding = 8.0f;

		static ImVec2 basePosOffset = ImVec2(0, 0);
		static bool dragging = false;
		static ImVec2 dragStart = ImVec2(0, 0);

		ImVec2 defaultBasePos((io.DisplaySize.x - rowWidth) * 0.5f, std::min(80.0f, io.DisplaySize.y * 0.06f));
		ImVec2 basePos = defaultBasePos + basePosOffset;

		ImGui::SetNextWindowPos(ImVec2(0, 0));
		ImGui::SetNextWindowSize(io.DisplaySize);
		ImGui::Begin("##BubbleInputWindow", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoBringToFrontOnFocus);

		auto activeSubmenu = YimMenu::UIManager::GetActiveSubmenu();

		float nextX = basePos.x;
		for (size_t i = 0; i < submenus.size(); ++i)
		{
			auto& submenu = submenus[i];
			const char* label = TR(submenu->m_Name);
			const float width = cellWidth(label) * fit;
			ImVec2 bubblePos(nextX + (width - bubbleSize) * 0.5f, basePos.y + 2);
			nextX += width;
			ImVec2 center(bubblePos.x + bubbleSize / 2.0f, bubblePos.y + bubbleSize / 2.0f);

			ImGui::SetCursorScreenPos(bubblePos);
			ImGui::PushID(static_cast<int>(i));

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

			// Colors
			ImU32 buttonColor = ImGui::GetColorU32(ImGuiCol_Button);
			ImU32 hoverColor = ImGui::GetColorU32(ImGuiCol_ButtonHovered);
			ImU32 activeColor = ImGui::GetColorU32(ImGuiCol_ButtonActive);
			ImU32 borderColor = ImGui::GetColorU32(ImGuiCol_Border);
			ImU32 iconColor = ImGui::GetColorU32(ImGuiCol_Text);

			ImU32 fillColor = (submenu == activeSubmenu) ? activeColor : (hovered ? hoverColor : buttonColor);

			// Bubble background and border
			drawList->AddRectFilled(bubblePos, bubblePos + ImVec2(bubbleSize, bubbleSize), fillColor, rounding);
			drawList->AddRect(bubblePos, bubblePos + ImVec2(bubbleSize, bubbleSize), borderColor, rounding);

			// Icon (text color only)
			ImGui::PushFont(Menu::Font::g_AwesomeFont, bubbleSize * 0.55f);
			ImVec2 iconSize = ImGui::CalcTextSize(submenu->m_Icon.c_str());
			ImVec2 iconPos(center.x - iconSize.x / 2, center.y - iconSize.y / 2);
			drawList->AddText(YimMenu::Menu::Font::g_AwesomeFont, 0.0f, iconPos, iconColor, submenu->m_Icon.c_str());
			ImGui::PopFont();

			// Label
			ImVec2 labelSize = ImGui::GetFont()->CalcTextSizeA(labelHeight, FLT_MAX, 0.0f, label);
			ImVec2 labelPos(center.x - labelSize.x / 2, bubblePos.y + bubbleSize + 15.0f);
			ImVec2 bgMin = labelPos - ImVec2(6 * fit, 2);
			ImVec2 bgMax = labelPos + labelSize + ImVec2(6 * fit, 2);
			drawList->AddRectFilled(bgMin, bgMax, ImGui::GetColorU32(ImGuiCol_ChildBg));
			drawList->AddRect(bgMin, bgMax, borderColor, 4.0f);
			drawList->AddText(ImGui::GetFont(), labelHeight, labelPos, iconColor, label);

			ImGui::PopID();
		}

		// Drag zone
		ImVec2 dragZoneMin = ImVec2(basePos.x, basePos.y - 20);
		ImVec2 dragZoneMax = ImVec2(basePos.x + rowWidth, basePos.y + bubbleSize);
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

		ImGui::End(); // ##BubbleInputWindow

		// Content window
		if (YimMenu::UIManager::ShowingContentWindow() && activeSubmenu)
		{
			const float windowWidth = std::min(io.DisplaySize.x * 0.9f, std::max(io.DisplaySize.x * 0.4f, 600.0f * scale));
			const float centerX = (io.DisplaySize.x - windowWidth) * 0.5f;
			const float centerY = std::max(io.DisplaySize.y * 0.2f, defaultBasePos.y + bubbleSize + labelHeight + 32.0f);
			const ImVec2 windowSize(windowWidth, std::max(1.0f, std::min(std::max(io.DisplaySize.y * 0.4f, 350.0f * scale), io.DisplaySize.y * 0.96f - centerY)));

			const ImVec2 maxSize(io.DisplaySize.x * 0.94f, io.DisplaySize.y * 0.94f);
			ImGui::SetNextWindowSizeConstraints(ImVec2(std::min(500.0f * scale, maxSize.x), std::min(280.0f * scale, maxSize.y)), maxSize);
			ImGui::SetNextWindowSize(windowSize, ImGuiCond_FirstUseEver);
			ImGui::SetNextWindowPos(ImVec2(centerX, centerY), ImGuiCond_FirstUseEver);

			ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse;

			if (ImGui::Begin("##Categories&Content", nullptr, flags))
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
