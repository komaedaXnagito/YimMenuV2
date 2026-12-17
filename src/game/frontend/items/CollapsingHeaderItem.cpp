#include "Items.hpp"
#include "core/frontend/manager/Localization.hpp"

namespace YimMenu
{
	CollapsingHeaderItem::CollapsingHeaderItem(const std::string& name) :
	    m_Name(name)
	{
	}

	void CollapsingHeaderItem::Draw()
	{
		auto headerLabel = Localization::TrWithId(m_Name, m_Name);
		if (ImGui::CollapsingHeader(headerLabel.c_str()))
		{
			for (auto& item : m_Items)
			{
				if (item->CanDraw())
					item->Draw();
			}
		}
	}
}