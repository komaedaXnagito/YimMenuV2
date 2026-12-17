#include "Submenu.hpp"
#include "Localization.hpp"

namespace YimMenu
{
	void Submenu::SetActiveCategory(const std::shared_ptr<Category> category)
	{
		m_ActiveCategory = category;
	}

	void Submenu::AddCategory(std::shared_ptr<Category>&& category)
	{
		if (!m_ActiveCategory)
			m_ActiveCategory = category;

		m_Categories.push_back(std::move(category));
	}

	void Submenu::RemoveCategory(const std::shared_ptr<Category>& category)
	{
		std::erase(m_Categories, category);
		if (m_ActiveCategory == category)
			m_ActiveCategory = m_Categories.empty() ? nullptr : m_Categories.front();
	}

	void Submenu::DrawCategorySelectors()
	{
		const auto& style = ImGui::GetStyle();
		const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
		const float height = std::max(35.0f, ImGui::GetFrameHeight());
		bool first = true;
		for (auto& category : m_Categories)
		{
			if (category)
			{
				const float width = static_cast<float>(category->GetLength());
				if (!first && ImGui::GetItemRectMax().x + style.ItemSpacing.x + width <= right)
					ImGui::SameLine();
				first = false;

				auto color = style.Colors[ImGuiCol_Button];
				color.w -= 0.5;

				auto active = category == GetActiveCategory();

				if (!active)
					ImGui::PushStyleColor(ImGuiCol_Button, color);

				auto catLabel = Localization::TrWithId(category->m_Name, category->m_Name);
				if (ImGui::Button(catLabel.c_str(), ImVec2(width, height)))
				{
					SetActiveCategory(category);
				}

				if (!active)
					ImGui::PopStyleColor();
			}
		}
	}

	void Submenu::Draw()
	{
		if (m_ActiveCategory)
		{
			m_ActiveCategory->Draw();
		}
	}
}
