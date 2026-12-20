#include "UIManager.hpp"
#include "game/pointers/Pointers.hpp"
#include "game/frontend/Menu.hpp"
#include "core/commands/ListCommand.hpp"

namespace YimMenu::Features
{
	static const std::vector<std::pair<int, const char*>> g_StyleOptions = {
		{0, "Compact list"},
		{1, "Modern"},
		{2, "Modern (Vertical)"},
		{3, "Modern (Modular)"},
		{4, "Modern (Sleek)"},
		{5, "Classic"},
	};

	// Expose as global reference so other code can use it
	static ListCommand _StyleSelector{
		"styleselector",
		"UI Style",
		"Choose the UI style",
		g_StyleOptions,
		0};
}

namespace YimMenu
{
	void UIManager::AddSubmenuImpl(const std::shared_ptr<Submenu>&& submenu)
	{
		if (!m_ActiveSubmenu)
			m_ActiveSubmenu = submenu;

		m_Submenus.push_back(std::move(submenu));
	}

	void UIManager::RemoveSubmenuImpl(const std::shared_ptr<Submenu>& submenu)
	{
		std::erase(m_Submenus, submenu);

		if (m_ActiveSubmenu == submenu)
			m_ActiveSubmenu = m_Submenus.empty() ? nullptr : m_Submenus.front();
	}

	void UIManager::SetActiveSubmenuImpl(const std::shared_ptr<Submenu> submenu)
	{
		m_ActiveSubmenu = submenu;
	}

	UITheme UIManager::GetActiveTheme()
	{
		int selectedIndex = Features::_StyleSelector.GetState();
		if (selectedIndex < 0 || selectedIndex > static_cast<int>(UITheme::Classic))
			return UITheme::Compact;
		return static_cast<UITheme>(selectedIndex);
	}

	void UIManager::DrawImpl()
	{
		// Render the selected theme based on the index, append when adding new themes
		switch (GetActiveTheme())
		{
		case UITheme::Compact:
			RenderCompactTheme();
			break;
		case UITheme::Classic:
			RenderClassicTheme();
			break;
		case UITheme::Modern:
			RenderModernTheme();
			break;
		case UITheme::ModernV:
			RenderModernVTheme();
			break;
		case UITheme::Modular:
			RenderModularTheme();
			break;
		case UITheme::Sleek:
			RenderSleekTheme();
			break;
		default:
			RenderCompactTheme();
			break;
		}
	}

	std::shared_ptr<Submenu> UIManager::GetActiveSubmenuImpl()
	{
		return m_ActiveSubmenu;
	}

	std::shared_ptr<Category> UIManager::GetActiveCategoryImpl()
	{
		if (m_ActiveSubmenu)
		{
			return m_ActiveSubmenu->GetActiveCategory();
		}

		return nullptr;
	}
}
