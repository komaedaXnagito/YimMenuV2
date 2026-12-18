#include "core/commands/ListCommand.hpp"
#include "core/frontend/Notifications.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/ScriptGlobal.hpp"
#include "game/pointers/Pointers.hpp"
#include "types/script/globals/GPBD_FM.hpp"
#include "types/script/globals/GPBD_FM_2.hpp"

namespace YimMenu::Features
{
	enum class eAppVinewoodMenuSafe
	{
		NIGHTCLUB,
		ARCADE,
		AGENCY,
		SALVAGE_YARD,
		BAIL_OFFICE,
		GARMENT_FACTORY,
		HANDS_ON_CAR_WASH
	};

	static std::vector<std::pair<int, const char*>> businessNames = {
	    {static_cast<int>(eAppVinewoodMenuSafe::NIGHTCLUB), "Nightclub"},
	    {static_cast<int>(eAppVinewoodMenuSafe::ARCADE), "Arcade"},
	    {static_cast<int>(eAppVinewoodMenuSafe::AGENCY), "Agency"},
	    {static_cast<int>(eAppVinewoodMenuSafe::SALVAGE_YARD), "Salvage Yard"},
	    {static_cast<int>(eAppVinewoodMenuSafe::BAIL_OFFICE), "Bail Office"},
	    {static_cast<int>(eAppVinewoodMenuSafe::GARMENT_FACTORY), "Garment Factory"},
	    {static_cast<int>(eAppVinewoodMenuSafe::HANDS_ON_CAR_WASH), "Hands on Car Wash"}};

	static ListCommand _SelectedBusiness{"businesssafe", "Business", "Business to claim earning from.", businessNames, 0};

	class ClaimSafeEarnings : public Command
	{
		bool m_All;

		void OnCall() override
		{
			if (!Pointers.IsSessionStarted || !*Pointers.IsSessionStarted)
			{
				Notifications::Show("Businesses", "Please join GTA Online.", NotificationType::Warning);
				return;
			}

			const int player = Self::GetPlayer().GetId();
			if (player < 0 || player >= 32)
			{
				Notifications::Show("Businesses", "Business data is not ready. Try again shortly.", NotificationType::Warning);
				return;
			}

			const auto selected = static_cast<eAppVinewoodMenuSafe>(_SelectedBusiness.GetState());
			auto* fm = GPBD_FM::Get();
			auto* fm2 = GPBD_FM_2::Get();
			const auto* properties = fm ? &fm->Entries[player].PropertyData : nullptr;
			int requested = 0;
			int unavailable = 0;
			auto request = [&](eAppVinewoodMenuSafe business, const int* balance, ScriptGlobal flag) {
				if (!m_All && business != selected)
					return;
				if (!balance || !flag.CanAccess())
				{
					++unavailable;
					return;
				}
				auto& pending = flag.As<BOOL&>();
				if (*balance > 0 && !pending)
				{
					pending = TRUE;
					++requested;
				}
			};

			using enum eAppVinewoodMenuSafe;
			request(NIGHTCLUB, properties ? &properties->NightclubData.SafeCashValue : nullptr, 2708943);
			request(ARCADE, properties ? &properties->ArcadeData.SafeCashValue : nullptr, 2708952);
			request(AGENCY, properties ? &properties->FixerHQData.SafeCashValue : nullptr, 2708961);
			request(SALVAGE_YARD, properties ? &properties->SalvageYardData.TotalEarnings : nullptr, 2708970);
			request(BAIL_OFFICE, properties ? &properties->BailShopData.SafeCashValue : nullptr, 2708979);
			request(GARMENT_FACTORY, properties ? &properties->HackerDenData.SafeCashValue : nullptr, 2708994);
			request(HANDS_ON_CAR_WASH, fm2 ? &fm2->Entries[player].SYVehSaleData.HOWCData.SafeCashValue : nullptr, 2709001);

			if (unavailable)
				Notifications::Show("Businesses", Localization::Format("Safe claims requested: {}. Unavailable: {}.", requested, unavailable), NotificationType::Warning);
			else if (m_All && requested)
				Notifications::Show("Businesses", Localization::Format("Safe claims requested: {}.", requested));
			else if (m_All)
				Notifications::Show("Businesses", "No new safe earnings to claim.");
		}

	public:
		ClaimSafeEarnings(const char* name, const char* label, const char* description, bool all) :
		    Command(name, label, description),
		    m_All(all)
		{
		}
	};

	static ClaimSafeEarnings _ClaimSafeEarnings{"claimsafeearnings", "Claim Safe Earnings", "Claims your safe earnings from the selected business.", false};
	static ClaimSafeEarnings _ClaimAllSafeEarnings{"claimallsafeearnings", "Claim All Safe Earnings", "Requests earnings from every non-empty business safe. Skips pending claims.", true};
}
