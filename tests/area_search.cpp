// Standalone tests for search bounds, confidence, type mapping and ranking.
// cl /std:c++20 /EHsc /Isrc tests/area_search.cpp
#include "game/frontend/AreaSearch.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <set>

using namespace YimMenu::AreaSearch;

int main()
{
	using enum BlipSprite;
	assert(!Options{}.candidates);
	Options options{true, true, true, false, Center::Auto, 150};
	Area zone{{10, 20, 30}, {}, 150.f};
	assert(!zone.Contains({NAN, 20, 30}) && !zone.Contains({}));
	assert(zone.Contains({160, 20, 30}));
	assert(!zone.Contains({161, 20, 30}));
	zone.Consider({400, 20, 30});
	assert(!zone.center);
	zone.Consider({110, 20, 0});
	zone.Consider({80, 20, -500});
	zone.Consider({100, 20, 0});
	assert(zone.center && zone.center->x == 80);
	assert(zone.Contains({160, 20, 30}) && !zone.Contains({-80, 20, 30}));
	assert(!zone.Contains({80, 20, 300})); // Different interior
	assert(Classify(RADAR_PACKAGE, 4) == Kind::Package);
	assert(Classify(RADAR_NHP_BAG, 6) == Kind::Bag);
	assert(Classify(RADAR_REG_PAPERS, 3) == Kind::File);
	assert(Classify(RADAR_KEYCARD, 3) == Kind::Card);
	assert(Classify(RADAR_EXPORT_VEHICLE, 1) == Kind::Vehicle);
	assert(Classify(RADAR_GETAWAY_CAR, 1) == Kind::Vehicle);
	assert(Classify(RADAR_BOUNTY_TARGET, 2) == Kind::Person);
	assert(Classify(RADAR_PED_GANG_LEADER, 2) == Kind::Person);
	assert(Classify(RADAR_OBJECTIVE_YELLOW, 1) == Kind::Vehicle);
	assert(Classify(RADAR_TARGET_A, 2) == Kind::Person);
	assert(Classify(RADAR_TARGET_H, 3) == Kind::Item);
	assert(!Classify(RADAR_OBJECTIVE_YELLOW, 4));
	assert(!Classify(RADAR_EXPORT_VEHICLE, 2));
	assert(!Classify(RADAR_EXPORT_VEHICLE, 4));
	assert(!Classify(RADAR_BOUNTY_TARGET, 1));
	assert(!Classify(RADAR_BOUNTY_TARGET, 4));
	assert(!Classify(RADAR_RADIUS_BLIP, 7));
	assert(!Classify(RADAR_PACKAGE, 1));
	assert(!Classify(RADAR_MP_FRIENDLIES, 2));

	std::set<unsigned> models;
	for (auto prop : Props)
	{
		assert(prop.model && models.insert(prop.model).second);
		assert(EligiblePickup(prop.kind, prop.model, true, false));
		assert(EligiblePickup(prop.kind, prop.model, false, true));
		assert(!EligiblePickup(prop.kind, prop.model, false, false));
	}
	constexpr auto caseModel = "prop_ld_case_01"_J;
	assert(!EligiblePickup(Kind::File, caseModel, true, true));
	assert(!EligiblePickup(Kind::Case, 0, true, true));
	assert(!EligiblePickup(Kind::Case, "unlisted_prop"_J, true, false));
	assert(!EligiblePickup(Kind::Person, caseModel, true, true));
	assert(!EligiblePickup(Kind::Vehicle, caseModel, true, true));
	assert(SecurityUniform("s_m_m_security_01"_J));
	assert(SecurityUniform("s_m_m_highsec_04"_J));
	assert(!SecurityUniform("a_m_m_business_01"_J));

	std::vector<Target> list;
	auto add = [&](Kind kind, float x, int entity, bool marked = false, std::uint32_t model = 0) {
		Include(list, {{x, 20, 30}, kind, entity, marked, model}, zone, options);
	};
	add(Kind::Case, 30, 7, false, caseModel);
	add(Kind::Vehicle, 30, 8);
	add(Kind::Person, 30, 19);
	options.people = false;
	add(Kind::Person, 30, 19, true);
	options.items = false;
	add(Kind::File, 40, 22, true);
	options.candidates = true;
	add(Kind::Case, 30, 7, false, caseModel);
	options.vehicles = false;
	add(Kind::Vehicle, 50, 23, true);
	assert(list.empty());

	// Even an older profile with candidates enabled must not label a crowd
	// or parked cars. Only the two explicitly marked entities belong here.
	options = {true, true, true, true, Center::Auto, 150};
	for (int i = 0; i < 12; i++)
	{
		add(Kind::Vehicle, 40.f + i, 500 + i);
		add(Kind::Person, 55.f + i, 600 + i);
	}
	add(Kind::Vehicle, 30, 0, true);
	add(Kind::Person, 30, 0, true);
	assert(list.empty());
	add(Kind::Vehicle, 60, 60, true);
	add(Kind::Person, 50, 50, true);
	assert(list.size() == 2 && list[0].marked && list[1].marked);
	list.clear();

	// Outside a search circle, only explicit map targets may survive.
	const auto center = zone.center;
	zone.center.reset();
	for (auto mode : {Center::Auto, Center::Local, Center::YellowOnly})
	{
		options.mode = mode;
		add(Kind::Case, 30, 7, false, caseModel);
		add(Kind::Vehicle, 60, 60);
		add(Kind::Person, 50, 50);
		assert(list.empty());
		add(Kind::Package, 40, 0, true);
		add(Kind::Vehicle, 60, 60, true);
		add(Kind::Person, 50, 50, true);
		assert(list.size() == (mode == Center::YellowOnly ? 0 : 3));
		list.clear();
	}
	zone.center = center;
	options.mode = Center::Local;
	add(Kind::Case, 30, 7, false, caseModel);
	options.mode = Center::YellowOnly;
	add(Kind::Case, 30, 0, false, caseModel);
	add(Kind::File, 30, 7, false, caseModel);
	add(Kind::Case, 30, 7);
	add(Kind::Case, -90, 7, false, caseModel);
	add(Kind::File, -90, 20, true);
	assert(list.empty());
	add(Kind::Case, 30, 7, false, caseModel);
	assert(list.size() == 1 && !list.front().marked);
	list.clear();

	// A coincident pickup cannot change a map label, location or identity,
	// regardless of arrival order. A matching entity uses its map record.
	options.mode = Center::Auto;
	for (bool markedFirst : {false, true})
	{
		if (markedFirst)
			add(Kind::Item, 21, 24, true);
		add(Kind::Case, 21.1f, 24, false, caseModel);
		if (!markedFirst)
			add(Kind::Item, 21, 24, true);
		assert(list.size() == 1 && list.front().marked && list.front().kind == Kind::Item);
		assert(list.front().pos.x == 21.f);
		add(Kind::Case, 21, 24, true);
		add(Kind::Item, 21, 24, true);
		assert(list.size() == 1 && list.front().marked && list.front().kind == Kind::Case);
		list.clear();

		for (int mapEntity : {0, 24, 25})
		{
			auto map = [&] { add(Kind::Package, 21, mapEntity, true); };
			if (markedFirst)
				map();
			add(Kind::Case, mapEntity == 25 ? 21.f : 21.1f, 24, false, caseModel);
			if (!markedFirst)
				map();
			// Distinct IDs must survive deduplication, but an item with its
			// own marker suppresses other pickup clues when drawing.
			if (mapEntity == 25)
				assert(list.size() == 2);
			Prioritize(list, zone);
			assert(std::ranges::count(list, true, &Target::marked) == 1);
			const auto& pin = list.front();
			assert(pin.kind == Kind::Package && pin.entity == mapEntity && pin.pos.x == 21.f);
			assert(list.size() == 1);
			list.clear();
		}
	}

	auto clue = [&](Kind kind, int id, Hint hint, int partner = 0) {
		Include(list, {{60, 20, 30}, kind, id, false, 0, 0, hint, partner}, zone, options);
	};
	clue(Kind::Person, 1, Hint::Pair, 1);
	clue(Kind::Person, 1, Hint::Pair);
	clue(Kind::Person, 1, Hint::OpenBoot);
	clue(Kind::Vehicle, 2, Hint::Cuffed);
	clue(Kind::Case, 2, Hint::Alarm);
	for (auto mode : {Center::Local, Center::Auto, Center::YellowOnly})
	{
		options.mode = mode;
		if (mode != Center::Local)
			zone.center.reset();
		clue(Kind::Vehicle, 3, Hint::RunningCar);
		clue(Kind::Person, 4, Hint::Cuffed);
	}
	assert(list.empty());
	zone.center = center;
	options.mode = Center::Auto;
	options.candidates = false;
	clue(Kind::Person, 1, Hint::Pair, 2);
	clue(Kind::Vehicle, 3, Hint::Alarm);
	assert(list.empty());
	options.candidates = true;

	ClueHistory history;
	auto pair = [&] {
		list.clear();
		clue(Kind::Person, 1, Hint::Pair, 2);
		clue(Kind::Person, 2, Hint::Pair, 1);
		assert(list.size() == 1);
		history.Filter(list, zone);
	};
	pair();
	assert(list.empty());
	pair();
	assert(list.size() == 1 && list.front().hint == Hint::Pair);
	history.Forget(list.front());
	pair();
	assert(list.empty()); // A failed intermediate recheck breaks the streak.
	pair();
	assert(list.size() == 1);
	zone.center->x += 10;
	pair();
	assert(list.empty());
	history.Filter(list, zone); // one full scan with no observations
	pair();
	assert(list.empty());
	list.clear();
	clue(Kind::Person, 1, Hint::Pair, 3);
	history.Filter(list, zone);
	assert(list.empty()); // same first actor, different partner
	add(Kind::Person, 44, 70, true);
	history.Filter(list, zone);
	assert(list.size() == 1 && list.front().marked);
	list.clear();

	zone.center = center;
	for (int i = 0; i < 12; ++i)
		add(Kind::Case, 55.f + i, 600 + i, false, caseModel);
	Prioritize(list, zone);
	assert(list.size() == 1 && list.front().entity == 611);
	clue(Kind::Person, 1, Hint::Cuffed);
	clue(Kind::Vehicle, 3, Hint::Alarm);
	Prioritize(list, zone);
	assert(list.size() == 2 && !HasMapTarget(list, Kind::Person));
	assert(std::ranges::count(list, Kind::Vehicle, &Target::kind) == 0);
	add(Kind::Person, 40, 45, true);
	add(Kind::Person, 42, 46, true);
	clue(Kind::Vehicle, 3, Hint::OpenBoot);
	clue(Kind::Vehicle, 4, Hint::RunningCar);
	Prioritize(list, zone);
	assert(list.size() == 4 && HasMapTarget(list, Kind::Person));
	assert(list[0].marked && list[1].marked);
	assert(std::ranges::count(list, Kind::Person, &Target::kind) == 2);
	assert(std::ranges::count(list, Hint::OpenBoot, &Target::hint) == 1);
	std::cout << models.size() << " models. Evidence, suppression, two-scan confirmation, zone resets and limit passed.\n";
}
