#include "Recovery.hpp"
#include "Recovery/BusinessOverview.hpp"
#include "Recovery/DeliveryRoute.hpp"
#include "Recovery/HeistModifier.hpp"
#include "Recovery/MissionGuide.hpp"
#include "Recovery/StatEditor.hpp"
#include "Recovery/Transactions.hpp"
#include "Recovery/DailyActivities.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "game/frontend/items/Items.hpp"

namespace YimMenu::Submenus
{
	Recovery::Recovery() :
		#define ICON_FA_SACK_DOLLAR "\xef\x93\x80"
	    Submenu::Submenu("Recovery", ICON_FA_SACK_DOLLAR)
	{
		auto main = std::make_shared<Category>("Main");
		auto businesses = std::make_shared<Category>("Businesses");
		auto delivery = std::make_shared<Category>("Delivery navigation");
		delivery->AddItem(BuildDeliveryRoute());
		auto casino = std::make_shared<Category>("Casino");

		auto generalGroup = std::make_shared<Group>("General");
		auto businessGroup = std::make_shared<Group>("General");
		auto cargoGroup = std::make_shared<Group>("CEO Special Cargo", -1);
		auto casinoSlots = std::make_shared<Group>("Slot Machines");
		//auto casinoWheel = std::make_shared<Group>("Lucky Wheel");
		//auto casinoBlackJack = std::make_shared<Group>("Blackjack");
		//auto casinoRoulette = std::make_shared<Group>("Roulette");

		generalGroup->AddItem(std::make_shared<BoolCommandItem>("freeshopping"_J));
		generalGroup->AddItem(std::make_shared<BoolCommandItem>("playallmissionssolo"_J));
		generalGroup->AddItem(std::make_shared<BoolCommandItem>("unlockgtaplus"_J));
		generalGroup->AddItem(std::make_shared<BoolCommandItem>("overriderpmultiplier"_J));
		generalGroup->AddItem(std::make_shared<ConditionalItem>("overriderpmultiplier"_J, std::make_shared<FloatCommandItem>("rpmultiplierinput"_J)));
		generalGroup->AddItem(std::make_shared<BoolCommandItem>("freechangeappearance"_J));
		generalGroup->AddItem(std::make_shared<BoolCommandItem>("nochangeappearancecooldown"_J));
		generalGroup->AddItem(std::make_shared<BoolCommandItem>("allowgenderchange"_J));

		businessGroup->AddItem(std::make_shared<ListCommandItem>("businesssafe"_J));
		businessGroup->AddItem(std::make_shared<CommandItem>("claimsafeearnings"_J));
		businessGroup->AddItem(std::make_shared<CommandItem>("claimallsafeearnings"_J));

		cargoGroup->AddItem(std::make_shared<ListCommandItem>("ceocargowarehouse"_J));
		cargoGroup->AddItem(std::make_shared<ListCommandItem>("ceocargocrates"_J));
		cargoGroup->AddItem(std::make_shared<ImGuiItem>([] {
			ImGui::TextWrapped("%s", TR("One click confirms a purchase at the in-game price. Leave the controls alone while SecuroServ opens. Press Backspace to cancel before confirmation."));
		}));
		cargoGroup->AddItem(std::make_shared<CommandItem>("ceosourcecargo"_J));

		casinoSlots->AddItem(std::make_shared<BoolCommandItem>("casinomanipulaterigslotmachines"_J));
		

		main->AddItem(generalGroup);
		businesses->AddItem(BuildBusinessOverview());
		businesses->AddItem(businessGroup);
		businesses->AddItem(cargoGroup);
		casino->AddItem(casinoSlots);

		AddCategory(std::move(main));
		AddCategory(std::move(businesses));
		AddCategory(std::move(casino));
		AddCategory(BuildStatEditorMenu());
		AddCategory(BuildTransactionsMenu());
		AddCategory(BuildHeistModifierMenu());
		AddCategory(BuildMissionGuideMenu());
		AddCategory(BuildDailyActivitiesMenu());
		AddCategory(std::move(delivery));
	}
}
