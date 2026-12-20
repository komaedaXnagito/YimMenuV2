#include "BusinessMonitor.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/IntCommand.hpp"
#include "core/frontend/Notifications.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "game/gta/Natives.hpp"
#include "game/pointers/Pointers.hpp"
#include "types/script/globals/GPBD_FM.hpp"
#include "types/script/globals/GPBD_FM_2.hpp"

#include <algorithm>
#include <atomic>
#include <format>

namespace YimMenu::BusinessMonitor
{
	namespace
	{
		BoolCommand alerts{"businessalerts", "Stock alerts", "Monitor in the background and notify once when a limit is reached twice in a row."};
		IntCommand lowSupply{"businesssupplylimit", "Supply reading at or below", "Bunker and running MC factories. This uses raw supply units, not a percentage.", 0, 50, 20};
		IntCommand lowStock{"businesscargolimit", "Restock cargo at (%)", "Notify at or below this percentage for each CEO warehouse and the hangar.", 0, 45, 20};
		IntCommand highStock{"businesshighlimit", "High stock at (%)", "Notify at or above this percentage for CEO warehouses, the hangar and the bunker.", 50, 100, 90};
		IntCommand clubUnits{"businessclubunits", "Nightclub units", "Alert on total goods across seven products. Set to zero to disable.", 0, 360, 0};

		std::atomic<std::shared_ptr<const Snapshot>> latest;
		std::atomic<bool> requested = false;

		void ReadWarehouses(Snapshot& snapshot, const SCR_ARRAY<EXEC_WAREHOUSE_INFO, 5>& slots)
		{
			if (slots.Size != std::ssize(slots.Data))
				return;
			for (std::size_t i = 0; i < std::size(slots.Data); ++i)
			{
				const auto& slot = slots.Data[i];
				const int id = slot.Index;
				if (id < 0 || id >= std::ssize(Warehouses) || slot.Stock < 0 || slot.Stock > Warehouses[id].Capacity)
					continue;
				if (id && std::ranges::count(slots.Data, id, &EXEC_WAREHOUSE_INFO::Index) != 1)
					continue;
				snapshot.Items[i] = {id, slot.Stock, Warehouses[id].Capacity};
			}
		}

		void ReadFactories(Snapshot& snapshot, const SCR_ARRAY<FACTORY_INFO, 7>& factories)
		{
			if (factories.Size != std::ssize(factories.Data))
				return;
			for (std::size_t i = 0; i <= Bunker; ++i)
			{
				const auto& f = factories.Data[i];
				if (f.Index < 0 || f.TotalProduct < 0 || f.TotalProduct > 100 || (!f.Index && f.TotalProduct))
					continue;
				auto& r = snapshot.Items[i == Bunker ? Bunker : FirstFactory + i];
				r = {f.Index, f.TotalProduct, i == Bunker ? 100 : 0};
				if (!r.Valid())
					continue;
				r.Running = f.Running == 1 && f.SetupDone == 1;
				// The two supply fields can disagree. In that case use the
				// character's total only if it corroborates one of the readings.
				int value = f.TotalSupplies;
				if (value != f.TotalSupplies2)
				{
					const auto key = std::format("MP{}_MATTOTALFORFACTORY{}", snapshot.Character, i);
					if (!STATS::STAT_GET_INT(Joaat(key), &value, -1) || (value != f.TotalSupplies && value != f.TotalSupplies2))
						continue;
				}
				if (value >= 0 && value <= 100)
					r.Supplies = value;
			}
		}

		void ReadNightclub(Snapshot& snapshot, const BUSINESS_HUB_DATA& hub)
		{
			auto& total = snapshot.Items[Nightclub];
			if (hub.Index == 0)
			{
				total.Property = 0;
				return;
			}
			const auto& goods = hub.ProductStocks;
			if (hub.Index < 0 || goods.Size != std::ssize(goods.Data))
				return;
			// Only the first seven slots are defined. Floor count is unknown,
			// so the maximums validate the values but never trigger alerts.
			constexpr unsigned limits[] = {50, 100, 10, 20, 80, 60, 40};
			static_assert(static_cast<int>(eBusinessHubProductIndex::COUNTERFEIT_CASH) + 1 == std::size(limits));
			int quantity = 0;
			for (std::size_t i = 0; i < std::size(limits); ++i)
			{
				if (goods.Data[i] > limits[i])
					return;
				snapshot.NightclubStock[i] = static_cast<int>(goods.Data[i]);
				quantity += snapshot.NightclubStock[i];
			}
			total = {hub.Index, quantity};
		}

		bool Capture(Snapshot& snapshot)
		{
			if (!NativeInvoker::AreHandlersCached() || !Pointers.IsSessionStarted || !*Pointers.IsSessionStarted
			    || !NETWORK::NETWORK_IS_SESSION_STARTED() || NETWORK::NETWORK_IS_IN_TRANSITION()
			    || NETWORK::NETWORK_IS_ACTIVITY_SESSION() || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS()
			    || !SCRIPT::GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH("freemode"_J))
				return false;
			const auto player = PLAYER::PLAYER_ID();
			const auto* fm = GPBD_FM::Get();
			if (!fm || fm->Entries.Size != std::ssize(fm->Entries.Data) || player < 0 || player >= fm->Entries.Size
			    || !PLAYER::IS_PLAYER_PLAYING(player) || !STATS::STAT_GET_INT("MPPLY_LAST_MP_CHAR"_J, &snapshot.Character, -1)
			    || snapshot.Character < 0 || snapshot.Character > 1)
				return false;
			snapshot.Player = player;
			const auto& data = fm->Entries.Data[player].PropertyData;
			ReadWarehouses(snapshot, data.ExecutiveWarehouseInfos);
			ReadFactories(snapshot, data.FactoryInfos);
			const auto& hangar = data.HangarData;
			if (hangar.Index > 0 || (hangar.Index == 0 && hangar.TotalContraband == 0))
				snapshot.Items[Hangar] = {hangar.Index, hangar.TotalContraband, 50};
			ReadNightclub(snapshot, data.BusinessHubData);

			const auto* fm2 = GPBD_FM_2::Get();
			const int wash = fm2 && fm2->Entries.Size == std::ssize(fm2->Entries.Data)
			    ? fm2->Entries.Data[player].SYVehSaleData.HOWCData.SafeCashValue : -1;
			snapshot.Safes = {data.NightclubData.SafeCashValue, data.ArcadeData.SafeCashValue, data.FixerHQData.SafeCashValue,
			    data.SalvageYardData.TotalEarnings, data.BailShopData.SafeCashValue, data.HackerDenData.SafeCashValue, wash};
			return true;
		}
	}

	std::string Name(std::size_t i, const Reading& r)
	{
		if (i < Bunker)
			return TR(r.Property > 0 && r.Property < std::ssize(Warehouses) ? Warehouses[r.Property].Name : "Warehouse");
		if (i == Bunker)
			return TR("Bunker");
		if (i == Hangar)
			return TR("Hangar");
		if (i == Nightclub)
			return TR("Nightclub stock");
		return Localization::Format("MC factory {}", i - FirstFactory + 1);
	}

	void Update()
	{
		static Clock::time_point next{};
		static std::array<History, Nightclub + 1> history{};
		static bool monitoring = false;
		const auto now = Clock::now();
		if (now < next)
			return;
		const bool visible = requested.exchange(false);
		const bool enabled = alerts.GetState();
		if (!enabled && !visible)
		{
			if (latest.load())
				latest.store(nullptr);
			monitoring = false;
			next = now + 250ms;
			return;
		}
		next = now + 2s;
		auto snapshot = std::make_shared<Snapshot>();
		if (!Capture(*snapshot))
		{
			latest.store(nullptr);
			return;
		}
		const auto last = latest.load();
		if (!last || last->Character != snapshot->Character || last->Player != snapshot->Player || now - last->Time > 6s || monitoring != enabled)
			history = {};
		monitoring = enabled;
		snapshot->Time = now;
		snapshot->Thresholds = {std::clamp(lowSupply.GetState(), 0, 50), std::clamp(lowStock.GetState(), 0, 45),
		    std::clamp(highStock.GetState(), 50, 100), std::clamp(clubUnits.GetState(), 0, 360)};
		int total = 0;
		std::string message;
		for (std::size_t i = 0; i < snapshot->Items.size(); ++i)
		{
			auto& r = snapshot->Items[i];
			const auto event = history[i].Observe(r, Evaluate(i, r, snapshot->Thresholds), Factory(i) && r.Supplies < 0);
			if (!enabled || event == Alert::None)
				continue;
			if (++total > 2)
				continue;
			if (!message.empty())
				message += "\n";
			const auto name = Name(i, r);
			if (event == Alert::Supply)
				message += Localization::Format("{} · supplies {}", name, r.Supplies);
			else if (i == Nightclub)
				message += std::format("{} · {}", name, Localization::Format("{} units", r.Stock));
			else
				message += Localization::Format("{} · {} {}/{}", name, TR(event == Alert::Source ? "Low cargo" : "High inventory"), r.Stock, r.Capacity);
		}
		latest.store(std::move(snapshot));
		if (total > 2)
			message = Localization::Format("{} new alerts. Check the business overview.", total);
		if (total)
			Notifications::ShowRaw(TR("Stock alerts"), message, NotificationType::Warning, 7000);
	}

	std::shared_ptr<const Snapshot> Read()
	{
		requested.store(true);
		auto data = latest.load();
		if (data && Clock::now() - data->Time < 6s && Pointers.IsSessionStarted && *Pointers.IsSessionStarted)
			return data;
		return {};
	}
}
