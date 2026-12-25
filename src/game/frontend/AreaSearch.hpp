#pragma once

#include "DeviceCatalog.hpp"

#include <algorithm>
#include <array>
#include <optional>
#include <tuple>

namespace YimMenu::AreaSearch
{
	using DeviceESP::Point;
	enum class Kind
	{
		Item,
		Package,
		Bag,
		Case,
		Crate,
		File,
		Keys,
		Card,
		Equipment,
		Vehicle,
		Person
	};
	enum class Center
	{
		Auto,
		YellowOnly,
		Local
	};

	struct Options
	{
		bool items, vehicles, people;
		bool candidates = false;
		Center mode;
		int range;
		bool operator==(const Options&) const = default;

		bool Accept(Kind k) const
		{
			return k == Kind::Person ? people : k == Kind::Vehicle ? vehicles :
			                                                         items;
		}
	};

	struct Area
	{
		Point player;
		std::optional<Point> center;
		float radius;

		float DistanceToCenter(Point p) const
		{
			if (!center)
				return player.DistanceSquared(p);
			// A radius blip's altitude need not be the floor the object is on.
			p.z = center->z;
			return center->DistanceSquared(p);
		}

		bool Contains(Point p) const
		{
			return p.Valid() && player.DistanceSquared(p) <= radius * radius && DistanceToCenter(p) <= radius * radius;
		}

		bool AllowsClues(const Options& options) const
		{
			return options.candidates && options.mode != Center::Local && center.has_value();
		}

		bool AllowsPickupClues(const Options& options) const
		{
			return options.items && AllowsClues(options);
		}

		void Consider(Point pin)
		{
			if (!pin.Valid())
				return;
			auto flat = player;
			flat.z = pin.z;
			const float distance = flat.DistanceSquared(pin);
			if (distance <= radius * radius && (!center || distance < DistanceToCenter(player)))
				center = pin;
		}
	};

	// These are observable cues, never assertions about a person's identity.
	enum class Hint { None, Pair, Cuffed, OpenBoot, RunningCar, Alarm };

	struct Target
	{
		Point pos;
		Kind kind;
		int entity;
		bool marked;
		joaat_t pickupModel{};
		int blip{};
		Hint hint = Hint::None;
		int partner{};
	};

	inline unsigned CategoryOf(Kind kind)
	{
		if (kind == Kind::Vehicle)
			return 1;
		if (kind == Kind::Person)
			return 2;
		return 0;
	}

	inline bool HasMapTarget(const std::vector<Target>& targets, Kind kind)
	{
		return std::ranges::any_of(targets, [kind](const Target& t) {
			return t.marked && CategoryOf(t.kind) == CategoryOf(kind);
		});
	}

	// Blip types 1 and 2 are vehicle and ped respectively. Entity types use
	// the reverse order. A coordinate by itself never identifies a person.
	inline std::optional<Kind> Classify(BlipSprite sprite, int type)
	{
		using enum BlipSprite;
		const bool objective = sprite == RADAR_OBJECTIVE_YELLOW || (sprite >= RADAR_TARGET_A && sprite <= RADAR_TARGET_H);
		if (type == 1 && (objective || sprite == RADAR_EXPORT_VEHICLE || sprite == RADAR_GETAWAY_CAR))
			return Kind::Vehicle;
		if (type == 2 && (objective || sprite == RADAR_BOUNTY_TARGET || sprite == RADAR_PED_GANG_LEADER))
			return Kind::Person;
		if (type != 3 && type != 4 && type != 6)
			return {};
		switch (sprite)
		{
		case RADAR_PACKAGE:
		case RADAR_DRUGS_PACKAGE:
		case RADAR_DEAD_DROP_PACKAGE: return Kind::Package;
		case RADAR_NHP_BAG:
		case RADAR_DUFFEL_BAG: return Kind::Bag;
		case RADAR_NHP_CHEST:
		case RADAR_WEAPON_CRATE:
		case RADAR_BAT_CARGO:
		case RADAR_SM_CARGO: return Kind::Crate;
		case RADAR_FILMING_SCHEDULE:
		case RADAR_REG_PAPERS: return Kind::File;
		case RADAR_KEYCARD: return Kind::Card;
		case RADAR_VAN_KEYS: return Kind::Keys;
		case RADAR_ROBBERY_PREP_EQUIPMENT: return Kind::Equipment;
		default: break;
		}
		if (objective && type != 4)
			return Kind::Item;
		return {};
	}

	// Only classify props the game has already loaded. A matching appearance
	// alone does not establish that an object belongs to an active mission.
	// https://gtahash.com/objects/tags/document
	// https://gtahash.com/objects/tags/crate
	struct Prop
	{
		joaat_t model;
		Kind kind;
	};
	inline constexpr Prop Props[] = {
	    {"prop_ld_case_01"_J, Kind::Case},
	    {"prop_ld_case_01_s"_J, Kind::Case},
	    {"prop_ld_case_02"_J, Kind::Case},
	    {"prop_security_case_01"_J, Kind::Case},
	    {"xm_prop_x17_ld_case_01"_J, Kind::Case},
	    {"hei_p_attache_case_shut_s"_J, Kind::Case},
	    {"prop_cs_heist_bag_01"_J, Kind::Bag},
	    {"hei_prop_heist_cash_bag_01"_J, Kind::Bag},
	    {"bkr_prop_duffel_bag_01a"_J, Kind::Bag},
	    {"m23_2_prop_m32_bag_panic_01a"_J, Kind::Bag},
	    {"m23_2_prop_m32_bag_marabunta_01a"_J, Kind::Bag},
	    {"prop_cash_envelope_01"_J, Kind::File},
	    {"p_cash_envelope_01_s"_J, Kind::File},
	    {"hei_heist_copfile02"_J, Kind::File},
	    {"h4_prop_h4_files_paper_01a"_J, Kind::File},
	    {"h4_prop_h4_files_paper_01b"_J, Kind::File},
	    {"tr_prop_tr_files_paper_01b"_J, Kind::File},
	    {"m23_1_prop_m31_casefile_01a"_J, Kind::File},
	    {"m23_2_prop_m32_folder_01a"_J, Kind::File},
	    {"reh_prop_reh_folder_01a"_J, Kind::File},
	    {"prop_cs_keys_01"_J, Kind::Keys},
	    {"p_car_keys_01"_J, Kind::Keys},
	    {"prop_cs_swipe_card"_J, Kind::Card},
	    {"m23_2_prop_m32_cbkeycard_01a"_J, Kind::Card},
	    {"prop_cs_package_01"_J, Kind::Package},
	    {"prop_drug_package_02"_J, Kind::Package},
	    {"prop_mp_drug_package"_J, Kind::Package},
	    {"prop_mp_drug_pack_blue"_J, Kind::Package},
	    {"prop_cs_lester_crate"_J, Kind::Crate},
	    {"ex_prop_crate_art_sc"_J, Kind::Crate},
	    {"ex_prop_crate_med_sc"_J, Kind::Crate},
	    {"ex_prop_crate_ammo_bc"_J, Kind::Crate},
	    {"m23_1_prop_m31_crate_04a"_J, Kind::Crate},
	    {"m23_2_prop_m32_prof_crate_01a"_J, Kind::Crate},
	};

	inline bool MatchesProp(Kind kind, joaat_t model)
	{
		return model && std::ranges::any_of(Props, [=](const Prop& prop) {
			return prop.model == model && prop.kind == kind;
		});
	}

	inline bool EligiblePickup(Kind kind, joaat_t model, bool pickup, bool portable)
	{
		return (pickup || portable) && MatchesProp(kind, model);
	}

	// Uniforms from game/gta/data/PedModels.hpp. Two idle guards facing one
	// another are too common to treat as a meeting. Never hide a map icon.
	inline bool SecurityUniform(joaat_t model)
	{
		constexpr joaat_t uniforms[] = {
		    "s_m_m_security_01"_J, "ig_security_a"_J, "mp_m_securoguard_01"_J, "s_m_m_prisguard_01"_J,
		    "s_m_m_highsec_01"_J, "s_m_m_highsec_02"_J, "s_m_m_highsec_03"_J, "s_m_m_highsec_04"_J,
		    "s_m_m_highsec_05"_J, "s_m_m_highsec_06"_J, "s_m_y_westsec_01"_J, "s_m_y_westsec_02"_J,
		    "s_m_m_fibsec_01"_J, "s_m_m_ciasec_01"_J, "s_m_m_kortzsecurity_01"_J, "s_m_m_chemsec_01"_J,
		    "s_f_y_cop_01"_J, "s_m_y_cop_01"_J, "s_m_m_cop_01"_J, "s_m_y_hwaycop_01"_J,
		    "s_f_y_sheriff_01"_J, "s_m_y_sheriff_01"_J, "g_m_m_cartelguards_01"_J, "g_m_m_cartelguards_02"_J};
		return std::ranges::find(uniforms, model) != std::end(uniforms);
	}

	inline bool HasEvidence(const Target& t)
	{
		if (!t.entity)
			return false;
		if (t.kind == Kind::Person)
			return t.hint == Hint::Cuffed || (t.hint == Hint::Pair && t.partner && t.entity != t.partner);
		if (t.kind == Kind::Vehicle)
			return t.hint == Hint::OpenBoot || t.hint == Hint::RunningCar || t.hint == Hint::Alarm;
		return t.hint == Hint::None && MatchesProp(t.kind, t.pickupModel);
	}

	inline void Include(std::vector<Target>& list, Target item, const Area& area, const Options& options)
	{
		if (!options.Accept(item.kind) || !area.Contains(item.pos) || (options.mode == Center::YellowOnly && !area.center))
			return;
		// Script ownership and distance alone never identify a person or vehicle.
		const bool actor = item.kind == Kind::Person || item.kind == Kind::Vehicle;
		if (actor && !item.entity)
			return;
		if (!item.marked && (!area.AllowsClues(options) || !HasEvidence(item)))
			return;
		if (!item.marked && item.hint == Hint::Pair && item.entity > item.partner)
			std::swap(item.entity, item.partner);
		for (auto& seen : list)
		{
			if (item.entity && seen.entity && item.entity != seen.entity)
				continue;
			if ((!item.entity || !seen.entity) && (item.pos.DistanceSquared(seen.pos) > 1.f || actor || seen.kind == Kind::Vehicle || seen.kind == Kind::Person))
				continue;
			// Keep source, label and position together. A nearby prop must not
			// acquire an unrelated map marker's confidence or move its label.
			if (item.marked && (!seen.marked || (seen.kind == Kind::Item && item.kind != Kind::Item)
			                       || (seen.kind == item.kind && !seen.entity && item.entity)))
				seen = item;
			return;
		}
		list.push_back(item);
	}

	// Confirm a clue only while the same observation repeats in the same
	// search area. Missing observations are removed on the very next scan.
	class ClueHistory
	{
		std::vector<Target> m_Previous;
		std::optional<Point> m_Center;

	public:
		void Clear()
		{
			m_Previous.clear();
			m_Center.reset();
		}

		void Forget(const Target& removed)
		{
			std::erase_if(m_Previous, [&](const Target& t) {
				return t.entity == removed.entity && t.kind == removed.kind && t.partner == removed.partner;
			});
		}

		void Filter(std::vector<Target>& list, const Area& area)
		{
			if (!area.center || !m_Center || area.center->DistanceSquared(*m_Center) > 1.f)
				Clear();
			m_Center = area.center;
			std::vector<Target> observed;
			std::erase_if(list, [&](const Target& t) {
				if (t.marked)
					return false;
				if (!m_Center || !HasEvidence(t) || !area.Contains(t.pos))
					return true;
				observed.push_back(t);
				return !std::ranges::any_of(m_Previous, [&](const Target& last) {
					return t.kind == last.kind && t.entity == last.entity && t.partner == last.partner
					    && t.hint == last.hint && t.pickupModel == last.pickupModel && t.pos.DistanceSquared(last.pos) <= 1.f;
				});
			});
			m_Previous.swap(observed);
		}
	};

	inline void Prioritize(std::vector<Target>& list, const Area& area)
	{
		std::ranges::sort(list, {}, [&](const Target& t) {
			// Distance breaks ties only after filtering for specific evidence.
			const bool weaker = !t.marked && (t.hint == Hint::Alarm || t.hint == Hint::RunningCar);
			return std::tuple(!t.marked, weaker, area.DistanceToCenter(t.pos), t.entity);
		});
		std::array<bool, 3> occupied{};
		int clues = 0;
		std::erase_if(list, [&](const Target& t) {
			auto& taken = occupied[CategoryOf(t.kind)];
			if (!t.marked && (taken || clues == 2))
				return true;
			taken = true;
			if (!t.marked)
				++clues;
			return false;
		});
		if (list.size() > 24)
			list.resize(24);
	}
}
