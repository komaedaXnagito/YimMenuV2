#pragma once

#include "core/util/Joaat.hpp"
#include "types/blip/BlipSprite.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace YimMenu::DeviceESP
{
	enum class Kind { Keypad, Fingerprint, Keycard, Panel, Laptop, Terminal, Safe };
	enum class Source { Nearby, Mission, Map };

	struct Filter
	{
		bool access, computers, safes, nearby;
		int range;

		bool Accept(Kind kind) const
		{
			switch (kind)
			{
			case Kind::Safe: return safes;
			case Kind::Laptop:
			case Kind::Terminal: return computers;
			default: return access;
			}
		}
		bool operator==(const Filter&) const = default;
	};

	struct MapSymbol
	{
		BlipSprite sprite;
		Kind kind;
	};

	// Only specific device symbols. A generic mission objective or a building
	// icon is not evidence of a device.
	inline constexpr MapSymbol Symbols[] = {
	    {BlipSprite::RADAR_KEYPAD, Kind::Keypad},
	    {BlipSprite::RADAR_BAT_KEYPAD, Kind::Keypad},
	    {BlipSprite::RADAR_KEYCARD, Kind::Keycard},
	    {BlipSprite::RADAR_POWER_SWITCH, Kind::Panel},
	    {BlipSprite::RADAR_CPANEL_1, Kind::Panel},
	    {BlipSprite::RADAR_CPANEL_2, Kind::Panel},
	    {BlipSprite::RADAR_CPANEL_3, Kind::Panel},
	    {BlipSprite::RADAR_CPANEL_4, Kind::Panel},
	    {BlipSprite::RADAR_LAPTOP, Kind::Laptop},
	    {BlipSprite::RADAR_CCTV_WORKSTATION, Kind::Terminal},
	    {BlipSprite::RADAR_SAFE, Kind::Safe},
	};

	struct Model
	{
		joaat_t hash;
		Kind kind;
	};

	// Names only, resolved against the game's loaded objects.
	// https://gtahash.com/objects/tags/keypad
	// https://gtahash.com/objects/tags/vault-door?page=2
	// https://rivo.tools/app/assets/props?cat=electronics
	inline constexpr Model Models[] = {
	    {"prop_ld_keypad_01"_J, Kind::Keypad},
	    {"prop_ld_keypad_01b"_J, Kind::Keypad},
	    {"hei_prop_hei_keypad_01"_J, Kind::Keypad},
	    {"hei_prop_hei_keypad_02"_J, Kind::Keypad},
	    {"hei_prop_hei_keypad_03"_J, Kind::Keypad},
	    {"vw_prop_casino_keypad_01"_J, Kind::Keypad},
	    {"vw_prop_casino_keypad_02"_J, Kind::Keypad},
	    {"ch_prop_casino_keypad_01"_J, Kind::Keypad},
	    {"ch_prop_casino_keypad_02"_J, Kind::Keypad},
	    {"ch_prop_fingerprint_scanner_01b"_J, Kind::Fingerprint},
	    {"ch_prop_fingerprint_scanner_01d"_J, Kind::Fingerprint},
	    {"h4_prop_h4_fingerkeypad_01a"_J, Kind::Fingerprint},
	    {"h4_prop_h4_ld_keypad_01"_J, Kind::Keypad},
	    {"h4_prop_h4_ld_keypad_01b"_J, Kind::Keypad},
	    {"h4_prop_h4_ld_keypad_01c"_J, Kind::Keypad},
	    {"h4_prop_h4_ld_keypad_01d"_J, Kind::Keypad},
	    {"tr_prop_tr_fp_scanner_01a"_J, Kind::Fingerprint},
	    {"m23_1_prop_m31_keypad_01a"_J, Kind::Keypad},
	    {"prop_laptop_01a"_J, Kind::Laptop},
	    {"prop_ld_lap_top"_J, Kind::Laptop},
	    {"hei_bank_heist_laptop"_J, Kind::Laptop},
	    {"ch_prop_laptop_01a"_J, Kind::Laptop},
	    {"as_prop_as_laptop_01a"_J, Kind::Laptop},
	    {"hei_prop_heist_pc_01"_J, Kind::Terminal},
	    {"ba_prop_battle_club_computer_02"_J, Kind::Terminal},
	    {"p_v_43_safe_s"_J, Kind::Safe},
	    {"prop_ld_int_safe_01"_J, Kind::Safe},
	    {"h4_prop_door_safe"_J, Kind::Safe},
	    {"h4_prop_door_safe_01"_J, Kind::Safe},
	    {"h4_prop_door_safe_02"_J, Kind::Safe},
	    {"ba_prop_door_safe"_J, Kind::Safe},
	    {"ba_prop_door_safe_02"_J, Kind::Safe},
	    {"sf_prop_v_43_safe_s_bk_01a"_J, Kind::Safe},
	    {"sf_prop_v_43_safe_s_gd_01a"_J, Kind::Safe},
	    {"sf_prop_sf_door_safe_01a"_J, Kind::Safe},
	    {"m25_1_prop_m51_arcade_safe_door"_J, Kind::Safe},
	};

	struct Point
	{
		float x, y, z;

		bool Valid() const
		{
			return std::isfinite(x) && std::isfinite(y) && std::isfinite(z) && (x != 0 || y != 0 || z != 0);
		}

		float DistanceSquared(Point b) const
		{
			const float dx = x - b.x, dy = y - b.y, dz = z - b.z;
			return dx * dx + dy * dy + dz * dz;
		}
	};

	struct Target
	{
		Point pos;
		Kind kind;
		Source source;
	};

	inline bool SameDevice(Kind a, Kind b)
	{
		if (a == b)
			return true;
		auto reader = [](Kind k) { return k == Kind::Keypad || k == Kind::Fingerprint; };
		auto computer = [](Kind k) { return k == Kind::Laptop || k == Kind::Terminal; };
		return (reader(a) && reader(b)) || (computer(a) && computer(b));
	}

	inline void Include(std::vector<Target>& targets, Target candidate, Point origin, Filter filter)
	{
		if (!candidate.pos.Valid() || !filter.Accept(candidate.kind) || (candidate.source == Source::Nearby && !filter.nearby)
		    || candidate.pos.DistanceSquared(origin) > static_cast<float>(filter.range * filter.range))
			return;
		for (auto& known : targets)
		{
			// The map symbol and the model origin can differ slightly in height.
			if (SameDevice(known.kind, candidate.kind) && candidate.pos.DistanceSquared(known.pos) < 1.0f)
			{
				// A generic keypad symbol can sit on a more specific fingerprint
				// reader. Keep that detail when the mission model confirms it.
				const bool fingerprint = (candidate.kind == Kind::Fingerprint && candidate.source != Source::Nearby)
				    || (known.kind == Kind::Fingerprint && known.source != Source::Nearby);
				if (candidate.source > known.source)
					known = candidate;
				if (fingerprint)
					known.kind = Kind::Fingerprint;
				return;
			}
		}
		targets.push_back(candidate);
	}
}
