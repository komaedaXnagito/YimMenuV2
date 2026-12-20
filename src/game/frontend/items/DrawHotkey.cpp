#include "DrawHotkey.hpp"
#include "core/frontend/manager/Localization.hpp"

namespace YimMenu
{
	void DrawHotkey(CommandLink* link, std::string_view label)
	{
		ImGui::PushID(link);

		ImGui::Button(label.data());

		bool active = ImGui::IsItemActive();

		if (active)
		{
			HotkeySystem::SetBeingModifed(true);
			g_HotkeySystem.CreateHotkey(link->m_Chain);
		}

		const auto& style = ImGui::GetStyle();
		const float column = std::max(250.0f, ImGui::GetFontSize() * 12.0f);
		if (ImGui::GetItemRectSize().x + style.ItemSpacing.x <= column && column < ImGui::GetContentRegionAvail().x)
			ImGui::SameLine(column);
		ImGui::BeginGroup();

		if (link->m_Chain.empty())
		{
			if (active)
				ImGui::Text("%s", TR("Press any button..."));
			else
				ImGui::Text("%s", TR("No hotkey assigned"));
		}
		else
		{
			int i = 0;
			std::optional<int> remove;
			for (auto key : link->m_Chain)
			{
				char key_label[32];
				strcpy(key_label, g_HotkeySystem.GetHotkeyLabel(key).data());

				ImGui::PushID(i);
				ImGui::SetNextItemWidth(std::max(35.0f, ImGui::CalcTextSize(key_label).x + 2.0f * style.FramePadding.x));
				ImGui::InputText("##keylabel", key_label, 32, ImGuiInputTextFlags_ReadOnly);
				if (ImGui::IsItemClicked())
					remove = key;
				ImGui::PopID();

				i++;
				ImGui::SameLine();
			}

			if (remove)
			{
				std::erase(link->m_Chain, *remove);
				g_HotkeySystem.MarkStateDirty();
			}
			if (ImGui::Button(TR("Clear")))
			{
				link->m_Chain.clear();
				g_HotkeySystem.MarkStateDirty();
			}
		}

		ImGui::EndGroup();

		ImGui::Spacing();

		ImGui::PopID();
	}
}
