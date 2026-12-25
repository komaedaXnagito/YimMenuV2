#include "DrawHotkey.hpp"
#include "core/frontend/manager/Localization.hpp"

#include <algorithm>

namespace YimMenu
{
	void DrawHotkey(CommandLink* link, std::string_view label)
	{
		ImGui::PushID(link);
		const auto& style = ImGui::GetStyle();
		const float width = ImGui::GetContentRegionAvail().x;
		const float gap = style.ItemSpacing.x;
		const float statusWidth = std::max(ImGui::CalcTextSize(TR("No hotkey assigned")).x, ImGui::CalcTextSize(TR("Press any button...")).x);
		const float column = std::min(width * .57f, width - statusWidth - gap);
		const bool stack = column < ImGui::GetFontSize() * 7.f;
		const float buttonWidth = std::max(1.f, stack ? width : column);
		ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, {0.f, .5f});
		ImGui::Button(label.data(), {buttonWidth, 0.f});
		ImGui::PopStyleVar();
		const bool active = ImGui::IsItemActive();
		if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort) &&
		    ImGui::CalcTextSize(label.data(), nullptr, true).x + 2.f * style.FramePadding.x > buttonWidth)
			ImGui::SetTooltip("%s", label.data());

		if (active)
		{
			HotkeySystem::SetBeingModifed(true);
			g_HotkeySystem.CreateHotkey(link->m_Chain);
		}

		if (!stack)
			ImGui::SameLine();
		ImGui::BeginGroup();

		if (link->m_Chain.empty())
		{
			if (!stack)
				ImGui::AlignTextToFramePadding();
			ImGui::PushTextWrapPos(0.f);
			if (active)
				ImGui::TextUnformatted(TR("Press any button..."));
			else
				ImGui::TextDisabled("%s", TR("No hotkey assigned"));
			ImGui::PopTextWrapPos();
		}
		else
		{
			const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
			int i = 0;
			auto drawButton = [&](const char* text) {
				const auto w = ImGui::CalcTextSize(text).x + 2.f * style.FramePadding.x;
				if (i && ImGui::GetItemRectMax().x + gap + w <= right)
					ImGui::SameLine();
				return ImGui::Button(text);
			};
			std::optional<int> remove;
			for (auto key : link->m_Chain)
			{
				ImGui::PushID(i);
				if (drawButton(g_HotkeySystem.GetHotkeyLabel(key).c_str()))
					remove = key;
				ImGui::PopID();
				i++;
			}

			if (remove)
			{
				std::erase(link->m_Chain, *remove);
				g_HotkeySystem.MarkStateDirty();
			}
			if (drawButton(TR("Clear")))
			{
				link->m_Chain.clear();
				g_HotkeySystem.MarkStateDirty();
			}
		}

		ImGui::EndGroup();

		ImGui::PopID();
	}
}
