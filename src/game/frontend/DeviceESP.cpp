#include "DeviceESP.hpp"
#include "DeviceCatalog.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/IntCommand.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/manager/styles/Compact/Compact.hpp"
#include "game/backend/Self.hpp"
#include "game/frontend/items/Items.hpp"
#include "game/gta/Natives.hpp"

#include <array>
#include <chrono>
#include <format>
#include <mutex>
#include <optional>
#include <string>

namespace YimMenu::DeviceESP
{
	namespace
	{
		using Clock = std::chrono::steady_clock;
		BoolCommand _Access{"espdeviceaccess", "Access panels and keycards", "Mark access keypads, fingerprint readers, control panels and keycard markers.", true};
		BoolCommand _Computers{"espdevicecomputers", "Laptops and terminals", "Mark laptops, computers and CCTV workstations.", true};
		BoolCommand _Safes{"espdevicesafes", "Mission safes", "Mark safe locations and known safe models.", true};
		BoolCommand _Nearby{"espdevicenearby", "Include unmarked devices", "A question mark means the model matches but it could be scenery."};
		IntCommand _Range{"espdevicerange", "Device range (m)", "Maximum distance to a device in metres.", 10, 150, 60};

		const char* LabelKey(Kind kind)
		{
			switch (kind)
			{
			case Kind::Keypad: return "Access keypad";
			case Kind::Fingerprint: return "Fingerprint reader";
			case Kind::Keycard: return "Access card";
			case Kind::Panel: return "Control panel";
			case Kind::Laptop: return "Laptop";
			case Kind::Terminal: return "Workstation";
			case Kind::Safe: return "Safe";
			}
			return "";
		}

		ImU32 Tint(Kind kind)
		{
			switch (kind)
			{
			case Kind::Safe: return IM_COL32(255, 201, 95, 255);
			case Kind::Laptop:
			case Kind::Terminal: return IM_COL32(144, 195, 255, 255);
			default: return IM_COL32(113, 242, 213, 255);
			}
		}

		bool Displayed(Blip id)
		{
			if (HUD::GET_BLIP_ALPHA(id) <= 0 || HUD::GET_BLIP_FADE_DIRECTION(id) < 0 || HUD::IS_MISSION_CREATOR_BLIP(id))
				return false;
			const int mode = HUD::GET_BLIP_INFO_ID_DISPLAY(id);
			if (mode == 5 || mode == 9)
				return HUD::IS_BLIP_ON_MINIMAP(id);
			return (mode == 2 || mode == 3 || mode == 4 || mode == 6 || mode == 8 || mode == 10)
			    && (!HUD::IS_BLIP_SHORT_RANGE(id) || HUD::IS_BLIP_ON_MINIMAP(id));
		}

		void FindMapDevices(std::vector<Target>& result, Point origin, Filter filter)
		{
			for (const auto& symbol : Symbols)
			{
				if (!filter.Accept(symbol.kind))
					continue;
				const int sprite = static_cast<int>(symbol.sprite);
				Blip id = HUD::GET_FIRST_BLIP_INFO_ID(sprite);
				for (int i = 0; i < 64 && id && HUD::DOES_BLIP_EXIST(id); ++i)
				{
					const int type = HUD::GET_BLIP_INFO_ID_TYPE(id);
					// Objects, coordinates or pickup markers only. Never follow players or vehicles.
					if ((type == 3 || type == 4 || type == 6) && HUD::GET_BLIP_SPRITE(id) == sprite && Displayed(id))
					{
						const auto pos = HUD::GET_BLIP_COORDS(id);
						Include(result, {{pos.x, pos.y, pos.z}, symbol.kind, Source::Map}, origin, filter);
					}
					const auto next = HUD::GET_NEXT_BLIP_INFO_ID(sprite);
					if (next == id)
						break;
					id = next;
				}
			}
		}

		std::optional<Target> FindModel(const Model& model, Point origin, Filter filter)
		{
			if (!filter.Accept(model.kind))
				return {};
			// In this native, the first true flag would exclude mission objects.
			const int id = OBJECT::GET_CLOSEST_OBJECT_OF_TYPE(origin.x, origin.y, origin.z,
			    static_cast<float>(filter.range), model.hash, false, false, false);
			if (!id || !ENTITY::DOES_ENTITY_EXIST(id) || !ENTITY::IS_ENTITY_AN_OBJECT(id)
			    || ENTITY::GET_ENTITY_MODEL(id) != model.hash || !ENTITY::IS_ENTITY_VISIBLE(id) || ENTITY::GET_ENTITY_ALPHA(id) <= 0
			    || ENTITY::IS_ENTITY_ATTACHED_TO_ANY_PED(id) || ENTITY::IS_ENTITY_ATTACHED_TO_ANY_VEHICLE(id))
				return {};
			const bool mission = ENTITY::IS_ENTITY_A_MISSION_ENTITY(id);
			if (!mission && !filter.nearby)
				return {};
			const auto pos = ENTITY::GET_ENTITY_COORDS(id, false);
			return Target{{pos.x, pos.y, pos.z}, model.kind, mission ? Source::Mission : Source::Nearby};
		}

		class Devices final : public LoopedCommand
		{
			std::array<std::optional<Target>, std::size(Models)> m_Models{};
			std::vector<Target> m_Targets;
			std::size_t m_Index = 0;
			Filter m_Filter{};
			Point m_Origin{};
			int m_Ped = 0;
			Clock::time_point m_NextMap{}, m_NextModel{}, m_LastTick{};

			// Only normalized screen positions and label metadata reach ImGui.
			std::mutex m_Mutex;
			std::vector<Marker> m_Next, m_Visible;
			Clock::time_point m_Published{};

			void Reset()
			{
				m_Models = {};
				m_Targets.clear();
				m_Index = 0;
				m_Ped = 0;
				m_NextMap = m_NextModel = {};
				std::lock_guard lock(m_Mutex);
				m_Visible.clear();
			}

			void OnDisable() override
			{
				Reset();
			}

			void OnTick() override
			{
				const auto now = Clock::now();
				const Filter filter{_Access.GetState(), _Computers.GetState(), _Safes.GetState(), _Nearby.GetState(),
				    std::clamp(_Range.GetState(), 10, 150)};
				auto self = Self::GetPed();
				if (!(filter.access || filter.computers || filter.safes) || !NativeInvoker::AreHandlersCached()
				    || !self || self.IsDead() || self.GetHandle() != PLAYER::PLAYER_PED_ID()
				    || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS() || CUTSCENE::IS_CUTSCENE_ACTIVE()
				    || HUD::IS_PAUSE_MENU_ACTIVE() || CAMERA::IS_SCREEN_FADED_OUT() || NETWORK::NETWORK_IS_IN_TRANSITION())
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
				if (m_Filter != filter || m_Ped != self.GetHandle() || now - m_LastTick > 1s || origin.DistanceSquared(m_Origin) > 400.f)
					Reset();
				m_Ped = self.GetHandle();
				m_Filter = filter;
				m_LastTick = now;
				m_Origin = origin;

				// Stagger the fallback queries. Camera projection stays live between scans.
				if (now >= m_NextModel)
				{
					for (int i = 0; i < 4; ++i)
					{
						m_Models[m_Index] = FindModel(Models[m_Index], origin, filter);
						m_Index = (m_Index + 1) % m_Models.size();
					}
					m_NextModel = now + 30ms;
				}
				if (now >= m_NextMap)
				{
					m_Targets.clear();
					FindMapDevices(m_Targets, origin, filter);
					for (const auto& item : m_Models)
						if (item)
							Include(m_Targets, *item, origin, filter);
					std::ranges::sort(m_Targets, {}, [&](const Target& item) {
						return std::pair(item.source == Source::Nearby, origin.DistanceSquared(item.pos));
					});
					m_NextMap = now + 250ms;
				}

				m_Next.clear();
				for (const auto& device : m_Targets)
				{
					const float distance = std::sqrt(device.pos.DistanceSquared(origin));
					if (distance > filter.range)
						continue;
					float x = 0, y = 0;
					if (!GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(device.pos.x, device.pos.y, device.pos.z, &x, &y)
					    || !std::isfinite(x) || !std::isfinite(y) || x < 0 || x > 1 || y < 0 || y > 1)
						continue;
					m_Next.push_back({x, y, distance, device.pos.z - origin.z, LabelKey(device.kind), Tint(device.kind), device.source == Source::Nearby});
					if (m_Next.size() >= 16)
						break;
				}
				std::lock_guard lock(m_Mutex);
				m_Visible.swap(m_Next);
				m_Published = now;
			}

		public:
			using LoopedCommand::LoopedCommand;

			std::vector<Marker> Markers()
			{
				std::lock_guard lock(m_Mutex);
				if (Clock::now() - m_Published > 350ms)
					return {};
				return m_Visible;
			}
		};

		Devices _Devices{"espdevices", "Mission device ESP", "Show device markers through walls. A marker does not guarantee an interaction is available."};
	}

	std::shared_ptr<Group> BuildGroup()
	{
		auto group = std::make_shared<Group>("Interaction devices", -1);
		group->AddItem(std::make_shared<BoolCommandItem>("espdevices"_J));
		for (const auto id : {"espdeviceaccess"_J, "espdevicecomputers"_J, "espdevicesafes"_J, "espdevicenearby"_J})
			group->AddItem(std::make_shared<ConditionalItem>("espdevices"_J, std::make_shared<BoolCommandItem>(id)));
		group->AddItem(std::make_shared<ConditionalItem>("espdevices"_J, std::make_shared<IntCommandItem>("espdevicerange"_J)));
		// The panel already has the same caveat in the switch tooltips. A
		// full-width text row here would split the two marker cards on enable.
		group->AddItem(std::make_shared<ConditionalItem>([] { return !Compact::wide && _Devices.GetState(); }, std::make_shared<ImGuiItem>([] {
			ImGui::TextWrapped("%s", TR("Markers show device locations only. A ? means a possible prop."));
		})));
		return group;
	}

	void Draw()
	{
		auto markers = _Devices.GetState() ? _Devices.Markers() : std::vector<Marker>{};
		AppendSearchMarkers(markers);
		const auto* vp = ImGui::GetMainViewport();
		const auto size = vp->Size;
		if (markers.empty() || size.x < 180 || size.y < 100)
			return;

		const auto scale = std::clamp(size.y / 1080.f, 1.f, 2.5f);
		const float pad = 4.f * scale, radius = 5.f * scale;
		auto* draw = ImGui::GetBackgroundDrawList();
		ImGui::PushFont(ImGui::GetFont(), std::round(19.f * scale));
		struct Box { float x, y, w, h; };
		std::vector<Box> used;
		for (const auto& m : markers)
		{
			const auto tint = m.tint;
			const auto label = std::format("{}{}  {:.0f} m", TR(m.label), m.uncertain ? " ?" : "", m.distance);
			const auto text = ImGui::CalcTextSize(label.c_str());
			const bool differentHeight = std::abs(m.elevation) > 3.f;
			const float leading = (differentHeight ? 4.f : 2.f) * pad;
			const float w = text.x + leading + 2 * pad, h = text.y + 2 * pad;
			if (w + 2 * pad > size.x)
				continue;
			const ImVec2 point{vp->Pos.x + m.x * size.x, vp->Pos.y + m.y * size.y};
			const float left = std::clamp(point.x - w * .5f, vp->Pos.x + pad, vp->Pos.x + size.x - w - pad);
			for (const float offset : {-1.f, 1.f, -2.f, 2.f})
			{
				const float top = point.y + (offset < 0 ? offset * (h + pad) - radius : (offset - 1) * (h + pad) + radius + pad);
				if (top < vp->Pos.y + pad || top + h > vp->Pos.y + size.y - pad)
					continue;
				if (std::ranges::any_of(used, [&](const Box& other) {
					return left < other.x + other.w + pad && left + w + pad > other.x
					    && top < other.y + other.h + pad && top + h + pad > other.y;
				}))
					continue;
				used.push_back({left, top, w, h});
				draw->AddLine(point, {left + w * .5f, top + h * .5f}, tint, 1.4f * scale);
				draw->AddRectFilled({left, top}, {left + w, top + h}, IM_COL32(12, 19, 33, 231), pad * 1.5f);
				draw->AddText({left + leading, top + pad}, tint, label.c_str());
				if (differentHeight)
				{
					const float x = left + 2 * pad, y = top + h * .5f;
					const float dy = m.elevation > 0 ? -pad : pad;
					draw->AddTriangleFilled({x, y + dy}, {x - pad, y - dy}, {x + pad, y - dy}, tint);
				}
				break;
			}
			draw->AddCircleFilled(point, radius + 1.5f * scale, IM_COL32(12, 19, 33, 230));
			draw->AddCircle(point, radius, tint, 12, 1.8f * scale);
			if (!m.uncertain)
				draw->AddCircleFilled(point, radius * .4f, tint);
		}
		ImGui::PopFont();
	}
}
