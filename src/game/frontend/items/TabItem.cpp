#include "Items.hpp"
#include "core/frontend/manager/Localization.hpp"

namespace YimMenu
{
	TabItem::TabItem(const std::string& name) :
	    m_Name(name)
	{
	}

	void TabItem::Draw()
	{
		auto tabLabel = Localization::TrWithId(m_Name, m_Name);
		if (ImGui::BeginTabItem(tabLabel.c_str()))
		{
			for (auto& item : m_Items)
			{
				if (item->CanDraw())
					item->Draw();
			}
			ImGui::EndTabItem();
		}
	}
}
