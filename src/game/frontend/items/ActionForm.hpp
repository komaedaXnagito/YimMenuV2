#pragma once

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace YimMenu
{
	// Layout for a short form with one explicitly invoked action per field.
	// Measure the localized captions once so all rows share the same columns.
	class ActionForm
	{
		float m_Label = 0.f;
		float m_Gap;
		float m_Field;
		float m_Action;
		float m_Offset = 0.f;
		bool m_StackLabels;
		bool m_StackButtons;

	public:
		ActionForm(std::initializer_list<const char*> labels, const char* longestAction, bool centered)
		{
			const float em = ImGui::GetFontSize();
			const float available = std::max(1.f, std::floor(ImGui::GetContentRegionAvail().x));
			const auto& style = ImGui::GetStyle();
			for (auto label : labels)
				m_Label = std::max(m_Label, ImGui::CalcTextSize(label).x);

			m_Gap = std::round(.55f * em);
			m_Action = std::min(available, std::ceil(ImGui::CalcTextSize(longestAction).x + 2.f * style.FramePadding.x + em));
			const float minField = std::max(7.f * em, ImGui::GetFrameHeight() * 3.f);
			m_StackButtons = available < minField + m_Gap + m_Action;
			m_StackLabels = available < m_Label + 2.f * m_Gap + minField + m_Action;
			const float remaining = available - (m_StackLabels ? 0.f : m_Label + m_Gap);
			m_Field = m_StackButtons ? available : std::min(std::floor(15.f * em), remaining - m_Gap - m_Action);
			if (m_StackButtons)
				m_Action = available;
			if (centered && !m_StackLabels)
				m_Offset = std::floor((remaining - m_Field - m_Gap - m_Action) * .5f);
		}

		void Caption(const char* label) const
		{
			if (m_StackLabels)
			{
				ImGui::TextWrapped("%s", label);
				return;
			}
			if (m_Offset > 0.f)
				ImGui::SetCursorPosX(ImGui::GetCursorPosX() + m_Offset);
			ImGui::AlignTextToFramePadding();
			ImGui::TextUnformatted(label);
			ImGui::SameLine(0.f, m_Gap + m_Label - ImGui::CalcTextSize(label).x);
		}

		float FieldWidth() const { return m_Field; }
		float ButtonWidth() const { return m_Action; }

		void NextButton() const
		{
			if (!m_StackButtons)
				ImGui::SameLine(0.f, m_Gap);
		}
	};
}
