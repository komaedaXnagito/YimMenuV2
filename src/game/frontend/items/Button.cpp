#include "core/frontend/manager/Localization.hpp"
#include "Items.hpp"
#include "core/backend/FiberPool.hpp"

namespace YimMenu
{
	Button::Button(const std::string_view& name, std::function<void()> onClick, const ImVec2 size, const std::string_view& information) :
	    m_Name(name),
	    m_Information(information),
	    m_OnClick(onClick),
	    m_Size(size)
	{
	}

	void Button::Draw()
	{
		const auto label = Localization::TrWithId(m_Name, m_Name);
		auto size = m_Size;
		if (size.y > 0)
			size.y = std::max(size.y, ImGui::GetFrameHeight());
		if (size.x > 0)
			size.x = std::max(size.x, ImGui::CalcTextSize(label.c_str(), nullptr, true).x + 2.0f * ImGui::GetStyle().FramePadding.x);
		if (ImGui::Button(label.c_str(), size))
		{
			if (m_OnClick != nullptr)
			{
				FiberPool::Push([&] {
					m_OnClick();
				});
			}
		}
	}
}
