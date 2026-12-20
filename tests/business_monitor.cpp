// Standalone regression test. No game, game headers or external libraries required.
// cl /std:c++20 /EHsc /Isrc tests/business_monitor.cpp
#include "game/features/recovery/BusinessMonitor.hpp"

#include <cassert>
#include <iostream>

using namespace YimMenu::BusinessMonitor;

int main()
{
	constexpr Limits limits{20, 20, 90, 120};
	assert(Evaluate(0, {}, limits) == Alert::None);
	assert(Evaluate(0, {0, 0, 111}, limits) == Alert::None);
	assert(Evaluate(0, {8, 112, 111}, limits) == Alert::None);
	assert(Evaluate(0, {8, 22, 111}, limits) == Alert::Source);
	assert(Evaluate(0, {8, 23, 111}, limits) == Alert::None);
	assert(Evaluate(0, {8, 99, 111}, limits) == Alert::None);
	assert(Evaluate(0, {8, 100, 111}, limits) == Alert::High);
	assert(Evaluate(Hangar, {2, 10, 50}, limits) == Alert::Source);
	assert(Evaluate(Hangar, {2, 45, 50}, limits) == Alert::High);
	assert(Evaluate(Bunker, {1, 0, 100, 21, true}, limits) == Alert::None);
	assert(Evaluate(Bunker, {1, 100, 100, 0, true}, limits) == Alert::High);
	assert(Evaluate(Bunker, {1, 0, 100, 20, true}, limits) == Alert::Supply);
	assert(Evaluate(FirstFactory, {3, 17, 0, 0, false}, limits) == Alert::None);
	assert(Evaluate(FirstFactory, {3, 17, 0, -1, true}, limits) == Alert::None);
	assert(Evaluate(FirstFactory, {3, 17, 0, 10, true}, limits) == Alert::Supply);
	assert(Evaluate(Nightclub, {3, 119}, limits) == Alert::None);
	assert(Evaluate(Nightclub, {3, 120}, limits) == Alert::High);
	assert(Evaluate(Nightclub, {3, 360}, {20, 20, 90, 0}) == Alert::None);

	// Two consistent samples to trigger or re-arm. Unknown is not zero.
	History supply;
	auto observe = [&](int value) {
		Reading r{7, 11, 100, value, true};
		return supply.Observe(r, Evaluate(Bunker, r, limits), value < 0);
	};
	assert(observe(10) == Alert::None);
	assert(observe(-1) == Alert::None);
	assert(observe(10) == Alert::None);
	assert(observe(9) == Alert::Supply);
	assert(observe(8) == Alert::None);
	assert(observe(-1) == Alert::None);
	assert(observe(-1) == Alert::None);
	assert(observe(7) == Alert::None);
	assert(observe(35) == Alert::None);
	assert(observe(5) == Alert::None);
	assert(observe(50) == Alert::None);
	assert(observe(49) == Alert::None);
	assert(observe(19) == Alert::None);
	assert(observe(18) == Alert::Supply);

	History cargo;
	Reading r{8, 40, 111};
	cargo.Observe(r, Alert::None, false);
	r.Stock = 45;
	cargo.Observe(r, Alert::None, false);
	assert(r.Change == 5);
	r.Stock = 38;
	cargo.Observe(r, Alert::None, false);
	assert(r.Change == -2);
	r.Property = 17;
	cargo.Observe(r, Alert::None, false);
	assert(r.Change == 0);

	Snapshot snapshot{};
	snapshot.Thresholds = limits;
	assert(snapshot.AlertCount() == 0);
	snapshot.Items[1] = {8, 1, 111};
	snapshot.Items[Bunker] = {1, 88, 100, 3, true};
	snapshot.Items[Nightclub] = {4, 121};
	assert(snapshot.AlertCount() == 3);
	std::cout << "Stock limits, missing samples, recovery, deltas and summary passed.\n";
}
