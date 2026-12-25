#include "AreaSearch.hpp"
#include "DeviceESP.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/IntCommand.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "game/backend/Self.hpp"
#include "game/frontend/items/Items.hpp"
#include "game/gta/Natives.hpp"
#include "types/script/HudColor.hpp"

#include <chrono>
#include <mutex>
#include <string_view>

namespace YimMenu::AreaSearch
{
	namespace
	{
		using Clock = std::chrono::steady_clock;
		using DeviceESP::Marker;
		BoolCommand _Items{"areaitems", "Search mission items", "Show item icons such as packages, files and keys.", true};
		BoolCommand _Vehicles{"areavehicles", "Search mission vehicles", "Show marked vehicles or signs such as an open trunk on an empty car.", true};
		BoolCommand _People{"areapeople", "Search mission NPCs", "Look for marked NPCs, restraints or two people facing each other. Excludes players.", true};
		BoolCommand _AutoClues{"areaautoclues", "Automatic clues (?)", "Show at most two persistent clues near a yellow circle. A question mark is an observation, not a confirmed identity.", true};
		IntCommand _Range{"arearange", "Search distance (m)", "Distance from you and, if detected, from the circle center. The actual mission radius can vary.", 30, 300, 150};
		ListCommand _Center{"areacenter", "Search area focus", "Auto prefers a yellow circle. Without one, only map markers are shown. Around my character always uses map markers only.", {{0, "Auto: circle or nearby"}, {1, "Yellow circle only"}, {2, "Around my character"}}};

		const char* Label(const Target& target)
		{
			if (!target.marked)
			{
				switch (target.hint)
				{
				case Hint::Pair: return "Standing face to face";
				case Hint::Cuffed: return "Handcuffed person";
				case Hint::OpenBoot: return "Open trunk";
				case Hint::RunningCar: return "Door open, engine running";
				case Hint::Alarm: return "Car alarm sounding";
				case Hint::None: break;
				}
				switch (target.kind)
				{
				case Kind::Case: return "Collectible briefcase";
				case Kind::Bag: return "Collectible bag";
				case Kind::File: return "Collectible documents";
				case Kind::Keys: return "Collectible keys";
				case Kind::Card: return "Collectible access card";
				case Kind::Crate: return "Collectible crate";
				case Kind::Package: return "Collectible package";
				default: return "Pickup clue";
				}
			}
			switch (target.kind)
			{
			case Kind::Item: return "Marked item";
			case Kind::Package: return "Search package";
			case Kind::Bag: return "Duffel bag";
			case Kind::Case: return "Briefcase";
			case Kind::Crate: return "Cargo crate";
			case Kind::File: return "Mission documents";
			case Kind::Keys: return "Mission keys";
			case Kind::Card: return "Access card";
			case Kind::Equipment: return "Mission equipment";
			case Kind::Vehicle: return "Marked vehicle";
			case Kind::Person: return "Marked NPC";
			}
			return "";
		}

		ImU32 Color(Kind kind)
		{
			if (kind == Kind::Vehicle)
				return IM_COL32(108, 200, 255, 255);
			if (kind == Kind::Person)
				return IM_COL32(210, 166, 255, 255);
			return IM_COL32(255, 213, 93, 255);
		}

		// Search markers can be short range. Being off the minimap does not
		// invalidate an existing map marker. Ignore hidden and retired symbols.
		bool ActiveMarker(Blip id)
		{
			const int mode = HUD::GET_BLIP_INFO_ID_DISPLAY(id);
			return mode >= 2 && mode <= 10 && mode != 7 && HUD::GET_BLIP_ALPHA(id) > 0
			    && HUD::GET_BLIP_FADE_DIRECTION(id) >= 0 && !HUD::IS_MISSION_CREATOR_BLIP(id);
		}

		void Visit(BlipSprite symbol, auto&& callback)
		{
			const int sprite = static_cast<int>(symbol);
			auto id = HUD::GET_FIRST_BLIP_INFO_ID(sprite);
			for (int i = 0; i < 32 && id && HUD::DOES_BLIP_EXIST(id); ++i)
			{
				if (HUD::GET_BLIP_SPRITE(id) == sprite && ActiveMarker(id))
					callback(id);
				const auto next = HUD::GET_NEXT_BLIP_INFO_ID(sprite);
				if (next == id)
					break;
				id = next;
			}
		}

		void FindArea(Area& area)
		{
			for (auto symbol : {BlipSprite::RADAR_RADIUS_BLIP, BlipSprite::RADAR_RADIUS_OUTLINE_BLIP})
			{
				Visit(symbol, [&](Blip id) {
					if (HUD::GET_BLIP_INFO_ID_TYPE(id) != 7)
						return;
					using enum HudColor;
					const auto color = static_cast<HudColor>(HUD::GET_BLIP_HUD_COLOUR(id));
					if (color == HUD_COLOUR_YELLOW || color == HUD_COLOUR_MENU_YELLOW || color == HUD_COLOUR_YELLOWLIGHT
					    || color == HUD_COLOUR_YELLOWDARK || color == HUD_COLOUR_OBJECTIVE_ROUTE)
					{
						auto pos = HUD::GET_BLIP_COORDS(id);
						area.Consider({pos.x, pos.y, pos.z});
					}
				});
			}
		}

		bool EligibleVehicle(int id)
		{
			if (id == PED::GET_VEHICLE_PED_IS_IN(PLAYER::PLAYER_PED_ID(), false) || ENTITY::IS_ENTITY_DEAD(id, false))
				return false;
			if (!VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(id, true, true) && VEHICLE::IS_VEHICLE_SEAT_FREE(id, -1, false))
				return true;
			const int seats = VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(id);
			if (seats < 0 || seats > 32)
				return false;
			for (int i = -1; i < seats; ++i)
			{
				// Query occupied seats only. Reading an empty seat can spawn a ped.
				if (VEHICLE::IS_VEHICLE_SEAT_FREE(id, i, false))
					continue;
				const int occupant = VEHICLE::GET_PED_IN_VEHICLE_SEAT(id, i, false);
				if (!occupant || PED::IS_PED_A_PLAYER(occupant))
					return false;
			}
			return true;
		}

		bool Eligible(int id, Kind kind, joaat_t pickupModel = 0)
		{
			if (!id || !ENTITY::DOES_ENTITY_EXIST(id) || !ENTITY::IS_ENTITY_VISIBLE(id) || ENTITY::GET_ENTITY_ALPHA(id) <= 0)
				return false;
			const int type = ENTITY::GET_ENTITY_TYPE(id);
			if (kind == Kind::Person)
				return !pickupModel && type == 1 && id != PLAYER::PLAYER_PED_ID() && !PED::IS_PED_A_PLAYER(id) && PED::IS_PED_HUMAN(id)
				    && !PED::IS_PED_DEAD_OR_DYING(id, true) && !PED::IS_PED_IN_ANY_VEHICLE(id, false);
			if (kind == Kind::Vehicle)
				return !pickupModel && type == 2 && EligibleVehicle(id);
			if (type != 3 || ENTITY::IS_ENTITY_ATTACHED_TO_ANY_PED(id) || ENTITY::IS_ENTITY_ATTACHED_TO_ANY_VEHICLE(id))
				return false;
			return !pickupModel || (ENTITY::GET_ENTITY_MODEL(id) == pickupModel
			    && EligiblePickup(kind, pickupModel, OBJECT::IS_OBJECT_A_PICKUP(id), OBJECT::IS_OBJECT_A_PORTABLE_PICKUP(id)));
		}

		Point Position(int id)
		{
			const auto p = ENTITY::GET_ENTITY_COORDS(id, false);
			return {p.x, p.y, p.z};
		}

		void FromMap(std::vector<Target>& targets, const Area& area, Options options)
		{
			using enum BlipSprite;
			auto find = [&](BlipSprite symbol) {
				Visit(symbol, [&](Blip id) {
					int type = HUD::GET_BLIP_INFO_ID_TYPE(id);
					auto kind = Classify(symbol, type);
					if (!kind || !options.Accept(*kind))
						return;
					if (type == 4 || type == 6)
					{
						const auto p = HUD::GET_BLIP_COORDS(id);
						Include(targets, {{p.x, p.y, p.z}, *kind, 0, true, 0, id}, area, options);
						return;
					}
					int entity = HUD::GET_BLIP_INFO_ID_ENTITY_INDEX(id);
					if (Eligible(entity, *kind))
						Include(targets, {Position(entity), *kind, entity, true, 0, id}, area, options);
				});
			};
			if (options.items)
				for (auto sprite : {RADAR_PACKAGE, RADAR_DRUGS_PACKAGE, RADAR_DEAD_DROP_PACKAGE, RADAR_NHP_BAG, RADAR_DUFFEL_BAG, RADAR_NHP_CHEST, RADAR_WEAPON_CRATE, RADAR_SM_CARGO, RADAR_BAT_CARGO, RADAR_FILMING_SCHEDULE, RADAR_REG_PAPERS, RADAR_KEYCARD, RADAR_VAN_KEYS, RADAR_ROBBERY_PREP_EQUIPMENT})
					find(sprite);
			if (options.vehicles)
			{
				find(RADAR_EXPORT_VEHICLE);
				find(RADAR_GETAWAY_CAR);
			}
			if (options.people)
			{
				find(RADAR_BOUNTY_TARGET);
				find(RADAR_PED_GANG_LEADER);
			}
			for (auto sprite : {RADAR_OBJECTIVE_YELLOW, RADAR_TARGET_A, RADAR_TARGET_B, RADAR_TARGET_C, RADAR_TARGET_D, RADAR_TARGET_E, RADAR_TARGET_F, RADAR_TARGET_G, RADAR_TARGET_H})
				find(sprite);
		}

		// Only examine the current local scene. The native arrays use 8-byte
		// slots, with the entry capacity preceding the returned handles.
		void Nearby(int ped, Kind kind, auto&& inspect)
		{
			constexpr int limit = 48;
			alignas(8) std::array<int, 2 * (limit + 1)> buffer{limit};
			const int count = kind == Kind::Person ? PED::GET_PED_NEARBY_PEDS(ped, buffer.data(), -1)
			                                    : PED::GET_PED_NEARBY_VEHICLES(ped, buffer.data());
			for (int i = 0; i < std::min(count, limit); ++i)
			{
				const int id = buffer[2 * (i + 1)];
				if (id && ENTITY::DOES_ENTITY_EXIST(id) && ENTITY::IS_ENTITY_A_MISSION_ENTITY(id))
					inspect(id);
			}
		}

		bool Noncombatant(int id)
		{
			if (!Eligible(id, Kind::Person) || !ENTITY::IS_ENTITY_A_MISSION_ENTITY(id))
				return false;
			const int self = PLAYER::PLAYER_PED_ID();
			return !WEAPON::IS_PED_ARMED(id, 7) && !PED::IS_PED_SHOOTING(id) && !PED::IS_PED_IN_MELEE_COMBAT(id)
			    && !PED::IS_PED_IN_COMBAT(id, self) && !PED::IS_PED_IN_COMBAT(self, id)
			    && PED::GET_RELATIONSHIP_BETWEEN_PEDS(id, self) < 4 && !PED::IS_PED_FLEEING(id);
		}

		bool FacingPair(int a, Point pa, int b, Point pb)
		{
			const float distance = pa.DistanceSquared(pb);
			return a != b && distance >= .09f && distance <= 9.f && std::abs(pa.z - pb.z) < 1.f
			    && PED::IS_PED_FACING_PED(a, b, 55.f) && PED::IS_PED_FACING_PED(b, a, 55.f)
			    && ENTITY::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(a, b, 17);
		}

		void PeopleClues(std::vector<Target>& targets, int ped, const Area& area, const Options& options)
		{
			struct Person { int id; Point pos; };
			std::vector<Person> still;
			Nearby(ped, Kind::Person, [&](int id) {
				if (!Noncombatant(id))
					return;
				const auto pos = Position(id);
				if (!area.Contains(pos))
					return;
				if (TASK::IS_PED_CUFFED(id))
					Include(targets, {pos, Kind::Person, id, false, 0, 0, Hint::Cuffed}, area, options);
				else if (PED::IS_PED_STOPPED(id) && !SecurityUniform(ENTITY::GET_ENTITY_MODEL(id)))
					still.push_back({id, pos});
			});

			// Report a pair once at its midpoint. Do not guess which of the two
			// is the person the user wants. Bound pair work even in crowds.
			std::ranges::sort(still, {}, [&](const Person& p) { return std::pair(area.DistanceToCenter(p.pos), p.id); });
			if (still.size() > 10)
				still.resize(10);
			for (std::size_t i = 0; i < still.size(); ++i)
			{
				const auto& a = still[i];
				for (std::size_t j = i + 1; j < still.size(); ++j)
				{
					const auto& b = still[j];
					if (!FacingPair(a.id, a.pos, b.id, b.pos))
						continue;
					const Point middle{(a.pos.x + b.pos.x) * .5f, (a.pos.y + b.pos.y) * .5f, (a.pos.z + b.pos.z) * .5f};
					Include(targets, {middle, Kind::Person, a.id, false, 0, 0, Hint::Pair, b.id}, area, options);
					break;
				}
			}
		}

		Hint CarClue(int id)
		{
			if (!id || !ENTITY::DOES_ENTITY_EXIST(id) || ENTITY::GET_ENTITY_TYPE(id) != 2
			    || id == PLAYER::GET_PLAYERS_LAST_VEHICLE() || !ENTITY::IS_ENTITY_A_MISSION_ENTITY(id)
			    || !VEHICLE::IS_THIS_MODEL_A_CAR(ENTITY::GET_ENTITY_MODEL(id)) || !VEHICLE::IS_VEHICLE_STOPPED(id)
			    || VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(id, true, true) != 0 || !VEHICLE::IS_VEHICLE_SEAT_FREE(id, -1, false)
			    || !Eligible(id, Kind::Vehicle))
				return Hint::None;
			auto open = [id](int door) {
				return VEHICLE::GET_IS_DOOR_VALID(id, door) && !VEHICLE::IS_VEHICLE_DOOR_DAMAGED(id, door)
				    && VEHICLE::IS_VEHICLE_DOOR_FULLY_OPEN(id, door);
			};
			if (open(5)) // boot
				return Hint::OpenBoot;
			if (open(0) && VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING(id))
				return Hint::RunningCar;
			return VEHICLE::IS_VEHICLE_ALARM_ACTIVATED(id) ? Hint::Alarm : Hint::None;
		}

		// A marker can disappear or be reassigned while the original entity
		// remains in the world. Do not keep following it based on proximity.
		bool StillValid(const Target& t)
		{
			if (!t.marked)
			{
				if (t.kind == Kind::Vehicle)
					return t.hint != Hint::None && CarClue(t.entity) == t.hint;
				if (t.kind == Kind::Person)
				{
					if (!Noncombatant(t.entity))
						return false;
					if (t.hint == Hint::Cuffed)
						return TASK::IS_PED_CUFFED(t.entity);
					return t.hint == Hint::Pair && Noncombatant(t.partner)
					    && PED::IS_PED_STOPPED(t.entity) && PED::IS_PED_STOPPED(t.partner)
					    && FacingPair(t.entity, Position(t.entity), t.partner, Position(t.partner));
				}
				return t.pickupModel && Eligible(t.entity, t.kind, t.pickupModel);
			}
			if (!t.blip || !HUD::DOES_BLIP_EXIST(t.blip) || !ActiveMarker(t.blip))
				return false;
			const int type = HUD::GET_BLIP_INFO_ID_TYPE(t.blip);
			if (Classify(static_cast<BlipSprite>(HUD::GET_BLIP_SPRITE(t.blip)), type) != t.kind)
				return false;
			if (type == 4 || type == 6)
				return !t.entity;
			return t.entity && HUD::GET_BLIP_INFO_ID_ENTITY_INDEX(t.blip) == t.entity && Eligible(t.entity, t.kind);
		}

		class Search final : public LoopedCommand
		{
			int m_Ped = 0;
			Area m_Area{};
			Options m_Options{};
			ClueHistory m_History;
			Clock::time_point m_LastTick{}, m_NextScan{}, m_NextProps{}, m_Recheck{};
			std::array<int, std::size(Props)> m_Objects{};
			std::size_t m_Index = 0;
			std::vector<Target> m_Targets;
			std::vector<Marker> m_Next, m_Visible;
			Clock::time_point m_Published{};
			std::mutex m_Mutex;

			void Reset()
			{
				m_Ped = 0;
				m_NextScan = m_NextProps = m_Recheck = {};
				m_Area = {};
				m_History.Clear();
				m_Targets.clear();
				m_Objects.fill(0);
				m_Index = 0;
				std::lock_guard lock(m_Mutex);
				m_Visible.clear();
			}

			void OnDisable() override
			{
				Reset();
			}

			void PollProps()
			{
				const auto p = m_Area.player;
				for (int step = 0; step < 4; ++step)
				{
					const auto model = Props[m_Index].model;
					m_Objects[m_Index] = OBJECT::GET_CLOSEST_OBJECT_OF_TYPE(p.x, p.y, p.z, m_Area.radius, model, false, false, false);
					m_Index = (m_Index + 1) % m_Objects.size();
				}
			}

			void Scan()
			{
				m_Targets.clear();
				const auto previousCenter = m_Area.center;
				m_Area.center.reset();
				if (m_Options.mode != Center::Local)
					FindArea(m_Area);
				if (!m_Area.AllowsClues(m_Options) || !previousCenter || previousCenter->DistanceSquared(*m_Area.center) > 1.f)
				{
					m_Objects.fill(0);
					m_History.Clear();
					m_Index = 0;
				}
				if (!m_Area.center && m_Options.mode == Center::YellowOnly)
					return;
				FromMap(m_Targets, m_Area, m_Options);
				if (m_Area.AllowsPickupClues(m_Options) && !HasMapTarget(m_Targets, Kind::Item))
				{
					for (std::size_t i = 0; i < m_Objects.size(); ++i)
					{
						const int id = m_Objects[i];
						const auto& prop = Props[i];
						if (Eligible(id, prop.kind, prop.model))
							Include(m_Targets, {Position(id), prop.kind, id, false, prop.model}, m_Area, m_Options);
					}
				}
				if (m_Area.AllowsClues(m_Options))
				{
					if (m_Options.people && !HasMapTarget(m_Targets, Kind::Person))
						PeopleClues(m_Targets, m_Ped, m_Area, m_Options);
					if (m_Options.vehicles && !HasMapTarget(m_Targets, Kind::Vehicle))
						Nearby(m_Ped, Kind::Vehicle, [&](int id) {
							const auto pos = Position(id);
							if (!m_Area.Contains(pos))
								return;
							if (const auto hint = CarClue(id); hint != Hint::None)
								Include(m_Targets, {pos, Kind::Vehicle, id, false, 0, 0, hint}, m_Area, m_Options);
						});
					m_History.Filter(m_Targets, m_Area);
				}
				Prioritize(m_Targets, m_Area);
			}

			void OnTick() override
			{
				const auto now = Clock::now();
				const Options options{_Items.GetState(), _Vehicles.GetState(), _People.GetState(), _AutoClues.GetState(),
				    static_cast<Center>(std::clamp(_Center.GetState(), 0, 2)), std::clamp(_Range.GetState(), 30, 300)};
				auto self = Self::GetPed();
				if (!(options.items || options.vehicles || options.people) || !NativeInvoker::AreHandlersCached()
				    || !self || self.IsDead() || self.GetHandle() != PLAYER::PLAYER_PED_ID()
				    || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS() || NETWORK::NETWORK_IS_IN_TRANSITION()
				    || CUTSCENE::IS_CUTSCENE_ACTIVE() || CAMERA::IS_SCREEN_FADED_OUT() || HUD::IS_PAUSE_MENU_ACTIVE())
				{
					if (m_Ped)
						Reset();
					return;
				}

				const auto pos = self.GetPosition();
				const Point origin{pos.x, pos.y, pos.z};
				if (!origin.Valid())
				{
					Reset();
					return;
				}
				if (m_Options != options || m_Ped != self.GetHandle() || now - m_LastTick > 1s || origin.DistanceSquared(m_Area.player) > 1600.f)
					Reset();
				m_Ped = self.GetHandle();
				m_LastTick = now;
				m_Options = options;
				m_Area.player = origin;
				m_Area.radius = static_cast<float>(options.range);
				if (now >= m_NextScan)
				{
					Scan();
					m_NextScan = now + 300ms;
					m_Recheck = now + 100ms;
				}
				else if (now >= m_Recheck)
				{
					std::erase_if(m_Targets, [&](const Target& t) {
						if (StillValid(t))
							return false;
						if (!t.marked)
							m_History.Forget(t);
						return true;
					});
					m_Recheck = now + 100ms;
				}
				if (m_Area.AllowsPickupClues(options) && now >= m_NextProps && !HasMapTarget(m_Targets, Kind::Item))
				{
					PollProps();
					m_NextProps = now + 45ms;
				}

				m_Next.clear();
				for (const auto& target : m_Targets)
				{
					Point p = target.pos;
					if (target.entity)
					{
						if (!ENTITY::DOES_ENTITY_EXIST(target.entity))
							continue;
						if (target.hint == Hint::Pair)
						{
							if (!ENTITY::DOES_ENTITY_EXIST(target.partner) || PED::IS_PED_A_PLAYER(target.entity) || PED::IS_PED_A_PLAYER(target.partner))
								continue;
						}
						else if (target.kind == Kind::Vehicle || target.kind == Kind::Person)
						{
							if (target.kind == Kind::Person && PED::IS_PED_A_PLAYER(target.entity))
								continue;
							if (!target.marked && target.kind == Kind::Vehicle
							    && VEHICLE::GET_VEHICLE_NUMBER_OF_PASSENGERS(target.entity, true, true) != 0)
								continue;
							p = Position(target.entity);
						}
					}
					if (!m_Area.Contains(p))
						continue;
					const float lift = target.kind == Kind::Person ? 1.1f : target.kind == Kind::Vehicle ? 0.9f :
					                                                                                       0.f;
					float x{}, y{};
					if (!GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(p.x, p.y, p.z + lift, &x, &y)
					    || !std::isfinite(x) || !std::isfinite(y) || x < 0 || x > 1 || y < 0 || y > 1)
						continue;
					m_Next.push_back({x, y, std::sqrt(origin.DistanceSquared(p)), p.z - origin.z, Label(target), Color(target.kind), !target.marked});
					if (m_Next.size() >= 12)
						break;
				}
				std::lock_guard lock(m_Mutex);
				m_Published = now;
				m_Visible.swap(m_Next);
			}

		public:
			using LoopedCommand::LoopedCommand;
			void Append(std::vector<Marker>& result)
			{
				std::lock_guard lock(m_Mutex);
				if (Clock::now() - m_Published <= 350ms)
					result.insert(result.end(), m_Visible.begin(), m_Visible.end());
			}
		};

		Search _Search{"areasearch", "Search area ESP", "Show map targets and optional clues. Turn off automatic clues to keep map targets only."};
	}
}

namespace YimMenu::DeviceESP
{
	std::shared_ptr<Group> BuildSearchGroup()
	{
		auto group = std::make_shared<Group>("Area search", -1);
		group->AddItem(std::make_shared<BoolCommandItem>("areasearch"_J));
		for (auto id : {"areaitems"_J, "areavehicles"_J, "areapeople"_J})
			group->AddItem(std::make_shared<ConditionalItem>("areasearch"_J, std::make_shared<BoolCommandItem>(id)));
		group->AddItem(std::make_shared<ConditionalItem>("areasearch"_J, std::make_shared<ListCommandItem>("areacenter"_J)));
		group->AddItem(std::make_shared<ConditionalItem>("areasearch"_J, std::make_shared<IntCommandItem>("arearange"_J)));
		group->AddItem(std::make_shared<ConditionalItem>([] {
			return AreaSearch::_Search.GetState() && AreaSearch::_Center.GetState() != static_cast<int>(AreaSearch::Center::Local);
		}, std::make_shared<BoolCommandItem>("areaautoclues"_J)));
		return group;
	}

	void AppendSearchMarkers(std::vector<Marker>& markers)
	{
		if (!AreaSearch::_Search.GetState())
			return;
		const auto old = markers.size();
		AreaSearch::_Search.Append(markers);
		if (!old || markers.size() == old)
			return;
		// The keycard symbol is shared by both panels. Prefer the existing
		// device label at the same point, then apply a single screen budget.
		std::stable_sort(markers.begin(), markers.end(), [](const Marker& a, const Marker& b) {
			return std::pair(a.uncertain, a.distance) < std::pair(b.uncertain, b.distance);
		});
		auto out = markers.begin();
		for (auto it = markers.begin(); it != markers.end(); ++it)
		{
			if (std::any_of(markers.begin(), out, [&](const Marker& m) {
				    return std::string_view(m.label) == it->label && std::abs(m.distance - it->distance) < 1.f
				        && std::abs(m.x - it->x) < .005f && std::abs(m.y - it->y) < .005f;
			    }))
				continue;
			*out++ = *it;
			if (out - markers.begin() == 16)
				break;
		}
		markers.erase(out, markers.end());
	}
}
