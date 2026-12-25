#pragma once

#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/manager/Submenu.hpp"

#include <imgui.h>
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <vector>

namespace YimMenu
{
	// A single measured layout supplies both the header height and the hit
	// rectangles. Only the first row needs to leave room for the toolbar.
	class CategoryTabs
	{
		struct Tab
		{
			std::shared_ptr<Category> page;
			const char* label;
			float textWidth;
			float x, width;
			int row;
		};

		std::vector<Tab> m_Tabs;
		ImFont* m_Font = nullptr;
		float m_Size{}, m_RowHeight{}, m_Height{}, m_Padding{}, m_ScrollWidth{};
		bool m_Compact{};

		float Measure(float size)
		{
			m_Size = size;
			float total = 0.f;
			for (auto& tab : m_Tabs)
			{
				tab.textWidth = std::ceil(m_Font->CalcTextSizeA(size, FLT_MAX, 0, tab.label).x);
				total += tab.textWidth;
			}
			return total;
		}

		int Wrap(float first, float full, float gap)
		{
			float x = 0.f, limit = first;
			int row = 0;
			for (auto& tab : m_Tabs)
			{
				const float natural = tab.textWidth + m_Padding;
				if (x > 0.f && x + natural > limit)
				{
					++row;
					x = 0.f;
					limit = full;
				}
				tab.row = row;
				tab.x = x;
				tab.width = std::min(natural, limit);
				x += tab.width + gap;
			}
			return row + 1;
		}

	public:
		float RowHeight() const { return m_RowHeight; }
		float Height() const { return m_Height; }

		void Layout(const Submenu& menu, float firstWidth, float fullWidth, float lineHeight, float maxHeight, ImFont* font, bool compact)
		{
			m_Tabs.clear();
			m_Tabs.reserve(menu.m_Categories.size());
			m_Compact = compact;
			m_Font = font;
			m_RowHeight = m_Height = std::round(lineHeight);
			m_ScrollWidth = 0.f;
			for (const auto& page : menu.m_Categories)
				if (page)
					m_Tabs.push_back({page, TR(page->m_Name)});
			if (m_Tabs.empty())
				return;

			const float em = ImGui::GetFontSize();
			const float gap = compact ? std::round(.14f * em) : 0.f;
			const float first = std::max(1.f, std::floor(firstWidth));
			const float full = std::max(first, std::floor(fullWidth));
			const float count = static_cast<float>(m_Tabs.size());
			const float total = Measure(std::round(em * (compact ? .95f : 1.f))) + (count - 1) * gap;
			m_Padding = std::floor(std::clamp((first - total) / count, .8f * em, (compact ? 1.25f : 1.8f) * em));
			if (total + count * m_Padding > first)
				Measure(std::round(em * .88f));

			int rows = Wrap(first, full, gap);
			if (rows == 1)
				return;

			// Preserve a usable content area even with many script-defined
			// pages. Excess rows scroll vertically, never behind a dropdown.
			const float limit = std::max(m_RowHeight, std::floor(maxHeight));
			// Keep the first row tall enough for the search and density buttons.
			const float minimum = std::round((compact ? 1.65f : 2.f) * em);
			const float preferred = std::round((compact ? 1.82f : 2.35f) * em);
			if (minimum * rows > limit)
			{
				m_ScrollWidth = first;
				const float usable = std::max(1.f, first - ImGui::GetStyle().ScrollbarSize - 2.f);
				rows = Wrap(usable, usable, gap);
			}
			m_RowHeight = std::clamp(std::floor(limit / rows), minimum, preferred);
			m_Height = std::min(limit, m_RowHeight * rows);
		}

		void Draw(Submenu& menu, ImVec2 origin, bool allowKeys) const
		{
			if (m_Tabs.empty())
				return;
			const auto before = menu.GetActiveCategory();
			if (allowKeys && !ImGui::GetIO().WantTextInput && !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup))
			{
				const int delta = int(ImGui::IsKeyPressed(ImGuiKey_PageDown, false)) - int(ImGui::IsKeyPressed(ImGuiKey_PageUp, false));
				if (delta)
				{
					const auto it = std::ranges::find(m_Tabs, before, &Tab::page);
					const int n = static_cast<int>(m_Tabs.size());
					const int i = it == m_Tabs.end() ? 0 : static_cast<int>(it - m_Tabs.begin());
					menu.SetActiveCategory(m_Tabs[(i + n + delta) % n].page);
				}
			}

			const bool keyboardChange = before != menu.GetActiveCategory();
			ImGui::PushID(&menu);
			if (m_ScrollWidth > 0)
			{
				ImGui::SetCursorScreenPos(origin);
				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
				ImGui::BeginChild("##tabRows", {m_ScrollWidth, m_Height}, ImGuiChildFlags_NavFlattened,
				    ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_AlwaysVerticalScrollbar);
				ImGui::PopStyleVar();
				origin = ImGui::GetCursorScreenPos();
			}
			auto* draw = ImGui::GetWindowDrawList();
			const float em = ImGui::GetFontSize();
			const auto accent = ImGui::GetColorU32(ImGuiCol_SliderGrab);
			const auto selectedRow = ImGui::GetID("##selectedRow");
			for (const auto& tab : m_Tabs)
			{
				const ImVec2 a{origin.x + tab.x, origin.y + tab.row * m_RowHeight};
				const ImVec2 b{a.x + tab.width, a.y + m_RowHeight};
				ImGui::PushID(tab.page.get());
				ImGui::SetCursorScreenPos(a);
				if (ImGui::InvisibleButton("##tab", {tab.width, m_RowHeight}, ImGuiButtonFlags_EnableNav))
					menu.SetActiveCategory(tab.page);
				const bool selected = tab.page == menu.GetActiveCategory();
				if (selected && keyboardChange)
					ImGui::SetKeyboardFocusHere(-1);
				if (selected && m_ScrollWidth > 0)
				{
					// A sidebar shortcut may have changed the active page before
					// this draw call. Scroll once, leaving manual scrolling intact.
					auto* state = ImGui::GetStateStorage();
					if (state->GetInt(selectedRow, -1) != tab.row || before != tab.page || ImGui::IsWindowAppearing())
						ImGui::SetScrollHereY(.5f);
					state->SetInt(selectedRow, tab.row);
				}
				if (ImGui::IsItemVisible())
				{
					const bool hover = ImGui::IsItemHovered();
					const bool focus = ImGui::GetIO().NavVisible && ImGui::IsItemFocused();
					if (hover)
					{
						ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
						if (tab.textWidth > tab.width - 2.f)
							ImGui::SetTooltip("%s", tab.label);
					}
					draw->PushClipRect(a, b, true);
					if (m_Compact && (selected || hover || focus))
					{
						const float pad = .16f * em;
						draw->AddRectFilled({a.x, a.y + pad}, {b.x, b.y - pad},
						    ImGui::GetColorU32(selected ? ImGuiCol_Header : ImGuiCol_HeaderHovered), .25f * em);
					}
					const auto color = selected ? accent : ImGui::GetColorU32(hover || focus ? ImGuiCol_Text : ImGuiCol_TextDisabled);
					const float tx = a.x + std::max(1.f, (tab.width - tab.textWidth) * .5f);
					draw->AddText(m_Font, m_Size, {tx, a.y + (m_RowHeight - m_Size) * .5f}, color, tab.label);
					if (selected)
					{
						const float inset = std::min(tab.width * .2f, m_Padding * .33f);
						draw->AddRectFilled({a.x + inset, b.y - std::max(2.f, em * .14f)}, {b.x - inset, b.y}, accent, .08f * em);
					}
					draw->PopClipRect();
				}
				ImGui::PopID();
			}
			if (m_ScrollWidth > 0)
				ImGui::EndChild();
			ImGui::PopID();
		}
	};
}
