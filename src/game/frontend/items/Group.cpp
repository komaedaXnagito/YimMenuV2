#include "Items.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "core/frontend/manager/styles/Compact/Compact.hpp"
#include "game/frontend/Menu.hpp"

#include <algorithm>

namespace YimMenu
{
	namespace
	{
		thread_local int g_CardNestingDepth = 0;

		struct CardDepthGuard
		{
			CardDepthGuard() { ++g_CardNestingDepth; }
			~CardDepthGuard() { --g_CardNestingDepth; }
		};
	}

	Group::Group(const std::string& name, int items_per_column) :
	    m_Name(name),
	    m_ItemsPerColumn(items_per_column)
	{
	}

	void Group::Draw()
	{
		if (Compact::active)
		{
			ImGui::PushID(this);
			bool first = true;
			for (const auto& item : m_Items)
			{
				if (!item || !item->CanDraw())
					continue;
				if (first && !m_Name.empty())
					Compact::Section(TR(m_Name));
				first = false;
				item->Draw();
			}
			ImGui::PopID();
			return;
		}

		const bool drawAsCard = !m_Name.empty() && UIManager::IsSleekTheme() && g_CardNestingDepth == 0;

		if (drawAsCard && !m_Items.empty())
		{
			bool anyVisible = false;
			for (const auto& item : m_Items)
			{
				if (item && item->CanDraw())
				{
					anyVisible = true;
					break;
				}
			}
			if (!anyVisible)
				return;
		}

		if (drawAsCard)
		{
			CardDepthGuard depthGuard;

			ImDrawList* dl = ImGui::GetWindowDrawList();
			const auto& style = ImGui::GetStyle();
			const float availW = ImGui::GetContentRegionAvail().x;
			const ImVec2 cardMin = ImGui::GetCursorScreenPos();
			const float padX = 14.0f;
			const float padY = 12.0f;

			dl->ChannelsSplit(2);
			dl->ChannelsSetCurrent(1);

			ImGui::SetCursorScreenPos(ImVec2(cardMin.x + padX, cardMin.y + padY));
			ImGui::BeginGroup();

			// Header with subtle accent pill
			const ImVec2 headerPos = ImGui::GetCursorScreenPos();
			const ImVec4 accent = style.Colors[ImGuiCol_SliderGrab];
			dl->AddRectFilled(
			    ImVec2(headerPos.x, headerPos.y + 2.0f),
			    ImVec2(headerPos.x + 3.5f, headerPos.y + 16.0f),
			    ImGui::GetColorU32(accent),
			    2.0f);

			ImGui::SetCursorScreenPos(ImVec2(headerPos.x + 10.0f, headerPos.y));
			if (Menu::Font::g_ChildTitleFont)
				ImGui::PushFont(Menu::Font::g_ChildTitleFont);
			ImGui::TextUnformatted(TR(m_Name));
			if (Menu::Font::g_ChildTitleFont)
				ImGui::PopFont();

			const ImVec2 afterTitle = ImGui::GetCursorScreenPos();
			const ImVec4 borderCol = style.Colors[ImGuiCol_Border];
			const ImU32 sepCol = ImGui::GetColorU32(ImVec4(borderCol.x, borderCol.y, borderCol.z, borderCol.w * 0.65f));
			dl->AddLine(
			    ImVec2(cardMin.x + padX, afterTitle.y + 2.0f),
			    ImVec2(cardMin.x + availW - padX, afterTitle.y + 2.0f),
			    sepCol,
			    1.0f);
			ImGui::Dummy(ImVec2(0.0f, 6.0f));

			int item_count = 0;
			ImGui::BeginGroup();
			for (auto& item : m_Items)
			{
				if (!item || !item->CanDraw())
					continue;

				item->Draw();
				item_count++;

				if (m_ItemsPerColumn != -1 && item_count % m_ItemsPerColumn == 0)
				{
					ImGui::EndGroup();
					ImGui::SameLine(0.0f, 22.0f);
					ImGui::BeginGroup();
				}
			}
			ImGui::EndGroup();

			ImGui::EndGroup();

			const ImVec2 contentMax = ImGui::GetItemRectMax();
			const ImVec2 cardMax(
			    std::max(cardMin.x + availW, contentMax.x + padX),
			    contentMax.y + padY);

			dl->ChannelsSetCurrent(0);
			const float cardRounding = std::max(style.ChildRounding, 8.0f);
			dl->AddRectFilled(cardMin, cardMax, ImGui::GetColorU32(ImGuiCol_ChildBg), cardRounding);
			dl->AddRect(cardMin, cardMax, ImGui::GetColorU32(ImGuiCol_Border), cardRounding, 0, 1.0f);
			dl->ChannelsMerge();

			ImGui::SetCursorScreenPos(ImVec2(cardMin.x, cardMax.y + 10.0f));
			ImGui::Dummy(ImVec2(0.0f, 0.0f));
			return;
		}

		if (!m_Name.empty())
		{
			if (Menu::Font::g_ChildTitleFont)
				ImGui::PushFont(Menu::Font::g_ChildTitleFont);
			ImGui::Text("%s", TR(m_Name));
			if (Menu::Font::g_ChildTitleFont)
				ImGui::PopFont();
			ImGui::Separator();
			ImGui::Spacing();
		}

		int item_count = 0;

		ImGui::BeginGroup();
		for (auto& item : m_Items)
		{
			if (!item || !item->CanDraw())
				continue;

			item->Draw();
			item_count++;

			if (m_ItemsPerColumn != -1 && item_count % m_ItemsPerColumn == 0)
			{
				ImGui::EndGroup();
				ImGui::SameLine();
				ImGui::BeginGroup();
			}
		}
		ImGui::EndGroup();
	}
}
