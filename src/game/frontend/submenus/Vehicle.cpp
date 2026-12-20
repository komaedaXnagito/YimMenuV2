#include "Vehicle.hpp"
#include "game/frontend/items/Items.hpp"
#include "game/frontend/submenus/Vehicle/MobileMechanicMenu.hpp"
#include "game/frontend/submenus/Vehicle/SpawnVehicle.hpp"
#include "Vehicle/VehicleEditor.hpp"
#include "Vehicle/SavedVehicles.hpp"

namespace YimMenu::Submenus
{
	Vehicle::Vehicle() :
		#define ICON_FA_CAR "\xef\x86\xb9"
	    Submenu::Submenu("Vehicle", ICON_FA_CAR)
	{
		auto main = std::make_shared<Category>("Main");

		auto globals = std::make_shared<Group>("Globals");
		auto tools = std::make_shared<Group>("Tools", 2);
		auto signals = std::make_shared<Group>("Turn Signals");
		auto autoDrive = std::make_shared<Group>("Auto-Drive");
		auto handlingFun = std::make_shared<Group>("Handling & Fun");
		auto misc = std::make_shared<Group>("Misc");

		globals->AddItem(std::make_shared<BoolCommandItem>("vehiclegodmode"_J, "Godmode"));
		globals->AddItem(std::make_shared<BoolCommandItem>("keepfixed"_J, "Keep Fixed"));
		globals->AddItem(std::make_shared<BoolCommandItem>("hornboost"_J));
		globals->AddItem(std::make_shared<BoolCommandItem>("modifyboostbehavior"_J));
		globals->AddItem(std::make_shared<ConditionalItem>("modifyboostbehavior"_J, std::make_shared<ListCommandItem>("boostbehavior"_J)));

		tools->AddItem(std::make_shared<CommandItem>("enterlastvehicle"_J));
		tools->AddItem(std::make_shared<CommandItem>("repairvehicle"_J));
		tools->AddItem(std::make_shared<CommandItem>("fixallvehicles"_J));
		tools->AddItem(std::make_shared<CommandItem>("instantdeliverpv"_J));
		tools->AddItem(std::make_shared<CommandItem>("callmechanic"_J));
		tools->AddItem(std::make_shared<CommandItem>("requestpv"_J));
		tools->AddItem(std::make_shared<CommandItem>("despawnpv"_J));
		tools->AddItem(std::make_shared<CommandItem>("savepersonalvehicle"_J));

		signals->AddItem(std::make_shared<BoolCommandItem>("vehicleleftsignal"_J));
		signals->AddItem(std::make_shared<BoolCommandItem>("vehiclerightsignal"_J));
		signals->AddItem(std::make_shared<BoolCommandItem>("vehiclehazards"_J));
		signals->AddItem(std::make_shared<CommandItem>("vehiclesignalsoff"_J));

		autoDrive->AddItem(std::make_shared<BoolCommandItem>("autodrive"_J));
		autoDrive->AddItem(std::make_shared<ConditionalItem>("autodrive"_J, std::make_shared<CommandItem>("stopautodrive"_J)));
		autoDrive->AddItem(std::make_shared<ListCommandItem>("autodrivemode"_J));
		autoDrive->AddItem(std::make_shared<FloatCommandItem>("autodrivespeed"_J));

		handlingFun->AddItem(std::make_shared<BoolCommandItem>("autoflip"_J));
		handlingFun->AddItem(std::make_shared<BoolCommandItem>("vehiclejump"_J));
		handlingFun->AddItem(std::make_shared<ConditionalItem>("vehiclejump"_J, std::make_shared<FloatCommandItem>("vehiclejumpforce"_J)));
		handlingFun->AddItem(std::make_shared<BoolCommandItem>("vehpowermod"_J));
		handlingFun->AddItem(std::make_shared<ConditionalItem>("vehpowermod"_J, std::make_shared<FloatCommandItem>("vehpowermult"_J)));
		handlingFun->AddItem(std::make_shared<BoolCommandItem>("rainbowpaint"_J));
		handlingFun->AddItem(std::make_shared<ConditionalItem>("rainbowpaint"_J, std::make_shared<IntCommandItem>("rainbowpaintspeed"_J)));
		handlingFun->AddItem(std::make_shared<CommandItem>("clearroad"_J));
		handlingFun->AddItem(std::make_shared<BoolCommandItem>("autoclearroad"_J));

		misc->AddItem(std::make_shared<BoolCommandItem>("speedometer"_J));
		misc->AddItem(std::make_shared<BoolCommandItem>("seatbelt"_J));
		misc->AddItem(std::make_shared<BoolCommandItem>("lowervehiclestance"_J, "Lower Stance"));
		misc->AddItem(std::make_shared<BoolCommandItem>("allowhatsinvehicles"_J));
		misc->AddItem(std::make_shared<BoolCommandItem>("lsccustomsbypass"_J));
		misc->AddItem(std::make_shared<BoolCommandItem>("dlcvehicles"_J));

		main->AddItem(globals);
		main->AddItem(tools);
		main->AddItem(signals);
		main->AddItem(autoDrive);
		main->AddItem(handlingFun);
		main->AddItem(misc);

		AddCategory(std::move(main));
		AddCategory(BuildMobileMechanicMenu());
		AddCategory(BuildSpawnVehicleMenu());
		AddCategory(BuildVehicleEditorMenu());
		AddCategory(BuildSavedVehiclesMenu());
	}
}
