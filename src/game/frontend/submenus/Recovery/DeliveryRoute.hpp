#pragma once

#include "core/backend/FiberPool.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/Commands.hpp"
#include "core/frontend/Notifications.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "game/backend/Self.hpp"
#include "game/frontend/items/Items.hpp"
#include "game/gta/Natives.hpp"
#include "types/blip/BlipSprite.hpp"
#include "types/script/HudColor.hpp"

#include <algorithm>
#include <atomic>
#include <cfloat>
#include <chrono>
#include <cmath>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

namespace YimMenu::Submenus
{
	namespace DeliveryRoute
	{
		using Clock = std::chrono::steady_clock;

		struct Point
		{
			float x, y;

			bool Valid() const
			{
				return std::isfinite(x) && std::isfinite(y) && std::abs(x) < 100000.f && std::abs(y) < 100000.f && (x != 0 || y != 0);
			}

			float Distance(Point other) const
			{
				return std::hypot(x - other.x, y - other.y);
			}
		};

		struct Marker
		{
			Blip id;
			BlipSprite sprite;
			Point pos;
			std::string area;

			// A handle can be reused or the mission can move it between stages.
			bool SameStop(const Marker& other) const
			{
				return id == other.id && sprite == other.sprite && pos.Distance(other.pos) < 0.5f;
			}
		};

		struct Snapshot
		{
			Clock::time_point time = Clock::now();
			int ped = 0;
			Point origin{};
			std::vector<Marker> candidates;
		};

		inline bool CanReadMap()
		{
			return NETWORK::NETWORK_IS_SESSION_STARTED() && !NETWORK::NETWORK_IS_IN_TRANSITION()
			    && !STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS() && !CUTSCENE::IS_CUTSCENE_ACTIVE();
		}

		// Values documented in natives_gen9.json under GET_BLIP_INFO_ID_TYPE and SET_BLIP_DISPLAY.
		// Only static coordinates qualify. Short-range markers must actually be on the minimap.
		inline std::optional<Marker> ReadMarker(Blip id, BlipSprite sprite)
		{
			if (!id || !HUD::DOES_BLIP_EXIST(id) || HUD::GET_BLIP_SPRITE(id) != static_cast<int>(sprite)
			    || HUD::GET_BLIP_INFO_ID_TYPE(id) != 4 || HUD::GET_BLIP_ALPHA(id) <= 0
			    || HUD::GET_BLIP_FADE_DIRECTION(id) < 0 || HUD::IS_MISSION_CREATOR_BLIP(id))
				return std::nullopt;

			const int display = HUD::GET_BLIP_INFO_ID_DISPLAY(id);
			const bool onMap = display == 2 || display == 3 || display == 4 || display == 6 || display == 8 || display == 10;
			if (!onMap && !((display == 5 || display == 9) && HUD::IS_BLIP_ON_MINIMAP(id)))
				return std::nullopt;
			if (HUD::IS_BLIP_SHORT_RANGE(id) && !HUD::IS_BLIP_ON_MINIMAP(id))
				return std::nullopt;

			if (sprite == BlipSprite::RADAR_LEVEL)
			{
				// Ordinary dots need both a mission-colored marker and the game's own GPS route.
				const auto color = static_cast<HudColor>(HUD::GET_BLIP_HUD_COLOUR(id));
				if (!HUD::DOES_BLIP_HAVE_GPS_ROUTE(id)
				    || (color != HudColor::HUD_COLOUR_OBJECTIVE_ROUTE && color != HudColor::HUD_COLOUR_YELLOW
				        && color != HudColor::HUD_COLOUR_MENU_YELLOW))
					return std::nullopt;
			}
			else if (sprite != BlipSprite::RADAR_OBJECTIVE_YELLOW
			    && (sprite < BlipSprite::RADAR_TARGET_A || sprite > BlipSprite::RADAR_TARGET_H))
				return std::nullopt;

			const auto coords = HUD::GET_BLIP_COORDS(id);
			Marker marker{id, sprite, {coords.x, coords.y}, {}};
			if (!marker.pos.Valid() || !std::isfinite(coords.z))
				return std::nullopt;

			const auto zone = ZONE::GET_NAME_OF_ZONE(coords.x, coords.y, coords.z);
			const auto area = zone && *zone ? HUD::GET_FILENAME_FOR_AUDIO_CONVERSATION(zone) : nullptr;
			if (area && *area && std::string_view(area) != "NULL")
				marker.area = area;
			return marker;
		}

		inline Snapshot ReadMap()
		{
			Snapshot map;
			auto ped = Self::GetPed();
			if (!CanReadMap() || !ped || ped.IsDead() || ped.GetHandle() != PLAYER::PLAYER_PED_ID())
				return map;
			const auto origin = ped.GetPosition();
			map.origin = {origin.x, origin.y};
			if (!map.origin.Valid())
				return map;
			map.ped = ped.GetHandle();

			using enum BlipSprite;
			constexpr BlipSprite sprites[] = {RADAR_OBJECTIVE_YELLOW, RADAR_TARGET_A, RADAR_TARGET_B, RADAR_TARGET_C,
			    RADAR_TARGET_D, RADAR_TARGET_E, RADAR_TARGET_F, RADAR_TARGET_G, RADAR_TARGET_H, RADAR_LEVEL};
			std::unordered_set<Blip> seen;
			for (const auto sprite : sprites)
			{
				const auto type = static_cast<int>(sprite);
				for (Blip id = HUD::GET_FIRST_BLIP_INFO_ID(type); id && seen.size() < 512 && seen.insert(id).second;
				     id = HUD::GET_NEXT_BLIP_INFO_ID(type))
				{
					if (!HUD::DOES_BLIP_EXIST(id))
						break;
					if (auto marker = ReadMarker(id, sprite))
						map.candidates.push_back(std::move(*marker));
				}
			}
			std::ranges::sort(map.candidates, {}, [&](const Marker& marker) {
				return std::pair(map.origin.Distance(marker.pos), marker.id);
			});
			return map;
		}

		inline const char* WaypointBlocker()
		{
			auto enabled = [](joaat_t hash) {
				auto* command = Commands::GetCommand<BoolCommand>(hash);
				return command && command->GetState();
			};
			if (enabled("autotptowaypoint"_J))
				return "Turn off Auto Teleport to Waypoint first.";
			if (enabled("autodrive"_J))
				return "Turn off Auto-Drive before setting a delivery waypoint.";
			return nullptr;
		}

		inline void Mark(const Marker& target, int ped)
		{
			FiberPool::Push([target, ped] {
				auto current = Self::GetPed();
				if (!CanReadMap() || !current || current.IsDead() || current.GetHandle() != ped || PLAYER::PLAYER_PED_ID() != ped)
				{
					Notifications::Show("Delivery route", "Map unavailable. Wait for your character and refresh.", NotificationType::Warning);
					return;
				}
				const auto live = ReadMarker(target.id, target.sprite);
				if (!live || !live->SameStop(target))
				{
					Notifications::Show("Delivery route", "This marker changed or disappeared. Select a visible target.", NotificationType::Warning);
					return;
				}
				if (auto problem = WaypointBlocker())
				{
					Notifications::Show("Delivery route", problem, NotificationType::Warning);
					return;
				}
				HUD::SET_NEW_WAYPOINT(live->pos.x, live->pos.y);
			});
		}

		// A straight-line nearest-neighbor order. Rebuild only on edits or explicit request
		// so moving the vehicle cannot reshuffle the selected route.
		inline void Reorder(std::vector<Marker>& stops, Point from)
		{
			for (auto it = stops.begin(); it != stops.end(); ++it)
			{
				auto next = std::min_element(it, stops.end(), [from](const Marker& a, const Marker& b) {
					return std::pair(from.Distance(a.pos), a.id) < std::pair(from.Distance(b.pos), b.id);
				});
				std::iter_swap(it, next);
				from = it->pos;
			}
		}

		inline float RemainingDistance(const std::vector<Marker>& stops, std::size_t selected, Point from)
		{
			float distance = 0.f;
			for (std::size_t i = selected; i < stops.size(); ++i)
			{
				distance += from.Distance(stops[i].pos);
				from = stops[i].pos;
			}
			return distance;
		}

		inline std::string Label(const Marker& marker)
		{
			std::string symbol;
			if (marker.sprite == BlipSprite::RADAR_LEVEL)
				symbol = "GPS";
			else if (marker.sprite == BlipSprite::RADAR_OBJECTIVE_YELLOW)
				symbol = TR("Yellow objective");
			else
				symbol = static_cast<char>('A' + static_cast<int>(marker.sprite) - static_cast<int>(BlipSprite::RADAR_TARGET_A));
			return marker.area.empty() ? symbol : std::format("{} · {}", symbol, marker.area);
		}

		class Panel final : public UIItem
		{
			// The script owns all HUD reads. Only immutable snapshots cross over to ImGui.
			struct Feed
			{
				std::atomic<std::shared_ptr<const Snapshot>> latest;
				std::atomic_bool pending = false;
			};
			std::shared_ptr<Feed> m_Feed = std::make_shared<Feed>();
			std::shared_ptr<const Snapshot> m_Map;
			std::vector<Marker> m_Stops;
			size_t m_Selected = 0;

			void Refresh()
			{
				if (!m_Feed->pending.exchange(true))
					FiberPool::Push([feed = m_Feed] {
						feed->latest.store(std::make_shared<Snapshot>(ReadMap()));
						feed->pending = false;
					});
			}

			void Update(std::shared_ptr<const Snapshot> map)
			{
				const auto count = m_Stops.size();
				const Blip selected = count ? m_Stops[m_Selected].id : 0;
				if (!m_Map || map->ped != m_Map->ped)
					m_Stops.clear();
				else
					std::erase_if(m_Stops, [&](const Marker& stop) {
						return !std::ranges::any_of(map->candidates, [&](const Marker& pin) { return pin.SameStop(stop); });
					});

				if (count != m_Stops.size())
				{
					auto it = std::ranges::find(m_Stops, selected, &Marker::id);
					m_Selected = it == m_Stops.end() ? 0 : static_cast<size_t>(it - m_Stops.begin());
					Notifications::Show("Delivery route", "Removed stops that are no longer on your map.", NotificationType::Info);
				}
				m_Map = std::move(map);
			}

			void DrawCandidates()
			{
				ImGui::TextWrapped("%s", TR("Check only the markers your mission identifies as delivery stops."));
				const float rows = static_cast<float>(std::min<size_t>(m_Map->candidates.size(), 5));
				const float height = rows * ImGui::GetFrameHeightWithSpacing() + ImGui::GetStyle().FramePadding.y * 2;
				if (!ImGui::BeginListBox("##deliveryCandidates", {-FLT_MIN, height}))
					return;
				for (const auto& pin : m_Map->candidates)
				{
					ImGui::PushID(pin.id);
					auto it = std::ranges::find(m_Stops, pin.id, &Marker::id);
					bool checked = it != m_Stops.end();
					const bool changed = ImGui::Checkbox("##include", &checked);
					ImGui::SameLine();
					ImGui::AlignTextToFramePadding();
					const bool active = checked && it != m_Stops.end() && it->id == m_Stops[m_Selected].id;
					if (active)
						ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_SliderGrab]);
					ImGui::TextWrapped("%.0f m   %s", m_Map->origin.Distance(pin.pos), Label(pin).c_str());
					if (active)
						ImGui::PopStyleColor();
					const bool select = ImGui::IsItemClicked();
					if (ImGui::IsItemHovered())
						ImGui::SetTooltip("X %.1f   Y %.1f", pin.pos.x, pin.pos.y);
					if (select && it != m_Stops.end())
						m_Selected = static_cast<size_t>(it - m_Stops.begin());
					else if (changed || select)
					{
						if (checked || select)
							m_Stops.push_back(pin);
						else
							m_Stops.erase(it);
						Reorder(m_Stops, m_Map->origin);
						m_Selected = 0;
					}
					ImGui::PopID();
				}
				ImGui::EndListBox();
			}

		public:
			void Draw() override
			{
				auto latest = m_Feed->latest.load();
				if (latest && latest != m_Map)
					Update(std::move(latest));
				const auto age = m_Map ? Clock::now() - m_Map->time : Clock::duration::max();
				if (age > std::chrono::seconds(1))
					Refresh();
				if (age > std::chrono::seconds(3))
				{
					ImGui::TextWrapped("%s", TR("Reading visible map markers..."));
					return;
				}
				if (!m_Map->ped)
				{
					ImGui::TextWrapped("%s", TR("Map unavailable. Wait for your character and refresh."));
					return;
				}
				if (m_Map->candidates.empty())
					ImGui::TextWrapped("%s", TR("No visible mission targets. Start a delivery and check the map."));
				else
					DrawCandidates();

				if (ImGui::Button(TR("Refresh")))
					Refresh();
				if (m_Stops.empty())
					return;
				ImGui::SameLine();
				if (ImGui::Button(TR("Clear route")))
				{
					m_Stops.clear();
					m_Selected = 0;
					return;
				}

				ImGui::SeparatorText(TR("Nearest stops"));
				const auto& target = m_Stops[m_Selected];
				const auto preview = std::format("{} / {}   {:.0f} m", m_Selected + 1, m_Stops.size(), m_Map->origin.Distance(target.pos));
				ImGui::SetNextItemWidth(-FLT_MIN);
				if (ImGui::BeginCombo("##deliverySelection", preview.c_str()))
				{
					for (size_t i = 0; i < m_Stops.size(); ++i)
					{
						const auto& pin = m_Stops[i];
						const auto label = std::format("{}.  {:.0f} m   {}###stop{}", i + 1, m_Map->origin.Distance(pin.pos), Label(pin), pin.id);
						if (ImGui::Selectable(label.c_str(), m_Selected == i))
							m_Selected = i;
						if (m_Selected == i)
							ImGui::SetItemDefaultFocus();
					}
					ImGui::EndCombo();
				}
				ImGui::BeginDisabled(m_Stops.size() < 2);
				if (ImGui::Button(TR("Reorder")))
				{
					Reorder(m_Stops, m_Map->origin);
					m_Selected = 0;
				}
				ImGui::SameLine();
				if (ImGui::Button(TR("Next stop")))
					m_Selected = (m_Selected + 1) % m_Stops.size();
				ImGui::EndDisabled();

				const auto& current = m_Stops[m_Selected];
				ImGui::TextWrapped("%s   (%.0f, %.0f)", Label(current).c_str(), current.pos.x, current.pos.y);
				if (m_Selected + 1 < m_Stops.size())
				{
					const int meters = static_cast<int>(std::round(RemainingDistance(m_Stops, m_Selected, m_Map->origin)));
					auto summary = Localization::Format("{} stops from selection · approx. {} m", m_Stops.size() - m_Selected, meters);
					ImGui::TextWrapped("%s", summary.c_str());
				}
				const auto problem = WaypointBlocker();
				ImGui::BeginDisabled(problem != nullptr);
				if (ImGui::Button(TR("Set as waypoint"), {-FLT_MIN, 0}))
					Mark(current, m_Map->ped);
				ImGui::EndDisabled();
				ImGui::TextWrapped("%s", TR(problem ? problem : "Distances are straight-line estimates. Next stop changes the selection only."));
			}
		};
	}

	inline std::shared_ptr<Group> BuildDeliveryRoute()
	{
		auto route = std::make_shared<Group>("Delivery route", -1);
		route->AddItem(std::make_shared<DeliveryRoute::Panel>());
		return route;
	}
}
