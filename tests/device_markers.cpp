// cl /std:c++20 /EHsc /Isrc tests/device_markers.cpp
#include "game/frontend/DeviceCatalog.hpp"

#include <cassert>
#include <iostream>
#include <set>

using namespace YimMenu::DeviceESP;

int main()
{
	std::set<unsigned> models;
	for (auto model : Models)
		assert(model.hash && models.insert(model.hash).second);
	std::set<BlipSprite> symbols;
	for (auto symbol : Symbols)
		assert(symbols.insert(symbol.sprite).second);
	assert(!symbols.contains(BlipSprite::RADAR_OBJECTIVE_YELLOW));
	assert(symbols.contains(BlipSprite::RADAR_KEYPAD));
	assert(symbols.contains(BlipSprite::RADAR_LAPTOP));
	assert(symbols.contains(BlipSprite::RADAR_SAFE));

	constexpr Point origin{10, 100, 30};
	Filter filter{true, true, true, false, 60};
	std::vector<Target> list;
	auto add = [&](Point pos, Kind kind, Source source) { Include(list, {pos, kind, source}, origin, filter); };
	add({10, 100, 91}, Kind::Safe, Source::Mission);
	add({NAN, 2, 3}, Kind::Laptop, Source::Mission);
	add({1, INFINITY, 3}, Kind::Panel, Source::Map);
	add({10, 100, 29}, Kind::Keypad, Source::Nearby);
	assert(list.empty());
	add({10, 100, 90}, Kind::Safe, Source::Mission);
	assert(list.size() == 1);
	filter.nearby = true;
	add({10, 100, 29}, Kind::Keypad, Source::Nearby);
	add({10, 100, 29.2f}, Kind::Fingerprint, Source::Mission);
	assert(list.size() == 2 && list.back().kind == Kind::Fingerprint && list.back().source == Source::Mission);
	add({10, 100, 29.5f}, Kind::Keypad, Source::Map);
	add({10, 100, 29.4f}, Kind::Keypad, Source::Nearby);
	assert(list.size() == 2 && list.back().source == Source::Map && list.back().kind == Kind::Fingerprint);
	add({10, 100, 25}, Kind::Keypad, Source::Mission);
	add({10, 100, 25}, Kind::Laptop, Source::Map);
	add({10, 100, 25.1f}, Kind::Terminal, Source::Mission);
	assert(list.size() == 4);
	filter = {false, false, false, true, 60};
	for (auto entry : Symbols)
		assert(!filter.Accept(entry.kind));
	for (auto entry : Models)
		assert(!filter.Accept(entry.kind));
	filter.safes = true;
	assert(filter.Accept(Kind::Safe) && !filter.Accept(Kind::Fingerprint) && !filter.Accept(Kind::Terminal));
	std::cout << models.size() << " models / " << symbols.size() << " symbols. Filters, invalid data, range and merging passed.\n";
}
