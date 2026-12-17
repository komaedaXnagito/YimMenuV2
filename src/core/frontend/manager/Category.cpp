#include "Category.hpp"
#include "Localization.hpp"

namespace YimMenu
{
	void Category::Draw()
	{
		for (auto& item : m_Items)
			item->Draw();
	}

	int Category::GetLength()
	{
		return static_cast<int>(std::max(ImGui::CalcTextSize(TR(m_Name)).x + 25.0f, 75.0f));
	}
}