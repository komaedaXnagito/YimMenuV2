#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <memory>
#include <string>

namespace YimMenu::BusinessMonitor
{
	struct Warehouse
	{
		const char* Name;
		int Capacity;
	};

	// Property IDs are one-based and independent of the five owned slots.
	inline constexpr Warehouse Warehouses[] = {
	    {"Empty slot", 0},
	    {"Pacific Bait Storage", 16},
	    {"White Widow Garage", 16},
	    {"Celltowa Unit", 16},
	    {"Convenience Store Lockup", 16},
	    {"Foreclosed Garage", 16},
	    {"Xero Gas Factory", 111},
	    {"Derriere Lingerie Backlot", 42},
	    {"Bilgeco Warehouse", 111},
	    {"Pier 400 Utility Building", 16},
	    {"GEE Warehouse", 42},
	    {"LS Marine Building 3", 42},
	    {"Railyard Warehouse", 42},
	    {"Fridgit Annexe", 42},
	    {"Disused Factory Outlet", 42},
	    {"Discount Retail Unit", 42},
	    {"Logistics Depot", 111},
	    {"Darnell Bros Warehouse", 111},
	    {"Wholesale Furniture", 111},
	    {"Cypress Warehouses", 111},
	    {"West Vinewood Backlot", 111},
	    {"Old Power Station", 42},
	    {"Walker & Sons Warehouse", 111},
	};

	// The first five factories have no reliable category labels in this build.
	// Keep their original slot numbers even if some properties are missing.
	constexpr std::size_t Bunker = 5, Hangar = 6, FirstFactory = 7, Nightclub = 12;
	using Clock = std::chrono::steady_clock;

	struct Reading
	{
		int Property = -1; // -1 unavailable, 0 unowned
		int Stock = -1;
		int Capacity = 0; // 0 means unknown
		int Supplies = -1;
		bool Running = false;
		int Change = 0;

		bool Valid() const
		{
			return Property > 0 && Stock >= 0 && (!Capacity || Stock <= Capacity);
		}
	};

	struct Limits
	{
		int Supply;
		int CargoPercent;
		int HighPercent;
		int NightclubUnits = 0;
	};

	enum class Alert { None, Supply, Source, High };

	constexpr bool Factory(std::size_t i)
	{
		return i == Bunker || (i >= FirstFactory && i < Nightclub);
	}

	inline Alert Evaluate(std::size_t i, const Reading& r, Limits limits)
	{
		if (!r.Valid())
			return Alert::None;
		if (i == Nightclub)
			return limits.NightclubUnits > 0 && r.Stock >= limits.NightclubUnits ? Alert::High : Alert::None;
		// A supply reading is a raw value, not a percentage. Never classify
		// an unreadable supply field as empty or a full bunker as needing stock.
		if (Factory(i) && r.Running && r.Supplies >= 0 && r.Supplies <= limits.Supply
		    && (!r.Capacity || r.Stock < r.Capacity))
			return Alert::Supply;
		if (r.Capacity && r.Stock * 100 >= limits.HighPercent * r.Capacity)
			return Alert::High;
		if (r.Capacity && (i < Bunker || i == Hangar) && r.Stock * 100 <= limits.CargoPercent * r.Capacity)
			return Alert::Source;
		return Alert::None;
	}

	// A low reading, as well as recovery from it, must last two polls. Missing
	// data breaks a pending transition without re-arming an existing warning.
	struct History
	{
		int Property = -1;
		int Initial = 0;
		Alert Confirmed = Alert::None;
		Alert Pending = Alert::None;

		Alert Observe(Reading& r, Alert current, bool supplyUnknown)
		{
			if (!r.Valid())
			{
				if (r.Property == 0)
					*this = {};
				Pending = Confirmed;
				return Alert::None;
			}
			if (Property != r.Property)
				*this = {r.Property, r.Stock};
			r.Change = r.Stock - Initial;
			if (supplyUnknown && Confirmed == Alert::Supply && current == Alert::None)
			{
				Pending = Confirmed;
				return Alert::None;
			}
			if (Pending != current)
			{
				Pending = current;
				return Alert::None;
			}
			if (Confirmed == current)
				return Alert::None;
			Confirmed = current;
			return current;
		}
	};

	struct Snapshot
	{
		Clock::time_point Time;
		int Character = -1;
		int Player = -1;
		std::array<Reading, Nightclub + 1> Items{};
		std::array<int, 7> NightclubStock{};
		std::array<int, 7> Safes{};
		Limits Thresholds{};

		int AlertCount() const
		{
			int count = 0;
			for (std::size_t i = 0; i < Items.size(); ++i)
				count += Evaluate(i, Items[i], Thresholds) != Alert::None;
			return count;
		}
	};

	// Update is only called by the game script. The renderer never holds a
	// pointer into game data. Reading the panel requests the next sample.
	void Update();
	std::shared_ptr<const Snapshot> Read();
	std::string Name(std::size_t i, const Reading& reading);
}
