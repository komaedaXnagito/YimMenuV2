#include "Agency.hpp"
#include "core/frontend/manager/Localization.hpp"

namespace YimMenu::Submenus
{
	std::shared_ptr<TabItem> RenderAgencyMenu()
	{
		auto tab = std::make_shared<TabItem>("Agency");
		auto contract = std::make_shared<Group>("Dr. Dre VIP Contract", -1);
		contract->AddItem(std::make_shared<CommandItem>("agencydrefinale"_J));
		contract->AddItem(std::make_shared<CommandItem>("agencydrerestore"_J));
		contract->AddItem(std::make_shared<ImGuiItem>([] {
			ImGui::TextWrapped("%s", TR("Close the Agency computer first. After skipping, start the finale at the yellow marker outside Franklin's office."));
		}));
		tab->AddItem(contract);
		return tab;
	}
}
