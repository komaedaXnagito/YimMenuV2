#include "Items.hpp"

namespace YimMenu
{
	TabBarItem::TabBarItem(const std::string& id, ImGuiTabBarFlags flags) :
	    m_Id(id),
	    m_Flags(flags)
	{
	}

	void TabBarItem::Draw()
	{
		if (ImGui::BeginTabBar(m_Id.c_str(), m_Flags))
		{
			for (const auto& tab : m_Tabs)
			{
				if (tab->CanDraw())
					tab->Draw();
			}
			ImGui::EndTabBar();
		}
	}
}
