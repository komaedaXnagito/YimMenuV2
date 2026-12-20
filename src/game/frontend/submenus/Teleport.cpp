#include "Teleport.hpp"

#include "core/backend/FiberPool.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/Commands.hpp"
#include "core/frontend/Notifications.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/settings/IStateSerializer.hpp"
#include "game/backend/SavedLocations.hpp"
#include "game/backend/Self.hpp"
#include "game/features/teleport/DestinationCatalog.hpp"
#include "game/features/teleport/PresetLocations.hpp"
#include "game/frontend/items/Items.hpp"
#include "game/gta/Natives.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <charconv>
#include <cmath>
#include <format>
#include <mutex>
#include <optional>

namespace YimMenu::Submenus
{
	static float GetDistanceFromLocation(const SavedLocation& t)
	{
		return rage::fvector3(t.x, t.y, t.z).GetDistance(Self::GetPed().GetPosition());
	}

	void RenderCustomTeleport()
	{
		ImGui::BeginGroup();
		static std::string newLocationName{};
		static std::string category = "Default";
		static SavedLocation locationToDelete;

		if (!std::string(locationToDelete.name).empty())
			ImGui::OpenPopup("##deletelocation");

		if (ImGui::BeginPopupModal("##deletelocation", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove))
		{
			ImGui::Text(TR("Are you sure you want to delete %s?"), locationToDelete.name.data());

			ImGui::Spacing();

			if (ImGui::Button(TR("Yes")))
			{
				SavedLocations::DeleteSavedLocation(category, locationToDelete.name);
				locationToDelete.name = "";
				ImGui::CloseCurrentPopup();
			}
			ImGui::SameLine();
			if (ImGui::Button(TR("No")))
			{
				locationToDelete.name = "";
				ImGui::CloseCurrentPopup();
			}

			ImGui::EndPopup();
		}

		const float labelWidth = std::max(ImGui::CalcTextSize(TR("Category")).x, ImGui::CalcTextSize(TR("Location Name")).x);
		const float inputWidth = -labelWidth - ImGui::GetStyle().ItemInnerSpacing.x;
		ImGui::SetNextItemWidth(inputWidth);
		InputTextWithHint("Category", "Category", &category).Draw();

		ImGui::SetNextItemWidth(inputWidth);
		InputTextWithHint("Location Name", "New location", &newLocationName).Draw();

		if (ImGui::Button(TR("Save Current Location"), {-FLT_MIN, 0}))
		{
			FiberPool::Push([name = newLocationName, group = category] {
				if (name.empty())
				{
					Notifications::Show("Custom Teleport", "Please enter a valid name", NotificationType::Warning);
				}
				else if (SavedLocations::GetSavedLocationByName(name))
				{
					Notifications::Show("Custom Teleport", Localization::Format("Location with name {} already exists", name));
				}
				else
				{
					auto ped = Self::GetPed();
					if (!ped)
						return;
					SavedLocation teleportLocation;
					Entity teleportEntity = ped;
					bool indoor = ped.HasInterior();
					if (auto vehicle = ped.GetVehicle())
					{
						teleportEntity = vehicle;
						indoor = indoor || vehicle.HasInterior();
					}

					auto coords = teleportEntity.GetPosition();
					teleportLocation.name = name;
					teleportLocation.x = coords.x;
					teleportLocation.y = coords.y;
					teleportLocation.z = coords.z;
					teleportLocation.yaw = teleportEntity.GetHeading();
					teleportLocation.space = indoor ? LocationSpace::Indoor : LocationSpace::Outdoor;
					if (!SavedLocations::SaveNewLocation(group, teleportLocation))
						Notifications::Show("Custom Teleport", "Could not save the location to disk.", NotificationType::Error);
				}
			});
		};


		ImGui::Separator();

		ImGui::TextWrapped("%s", TR("Double click to teleport\nShift click to delete"));

		ImGui::Spacing();

		static std::string filter{};
		ImGui::SetNextItemWidth(-FLT_MIN);
		InputTextWithHint("##filter", "Search", &filter).Draw();

		const float categoryWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.38f;
		ImGui::BeginGroup();
		ImGui::TextUnformatted(TR("Categories"));
		if (ImGui::BeginListBox("##categories", {categoryWidth, -1}))
		{
			for (auto& l : SavedLocations::GetAllSavedLocations() | std::ranges::views::keys)
			{
				if (ImGui::Selectable(l.data(), l == category))
				{
					category = l;
				}

				if (category.empty())
				{
					category = l;
				}
			}
			ImGui::EndListBox();
		}
		ImGui::EndGroup();
		ImGui::SameLine();
		ImGui::BeginGroup();
		ImGui::TextUnformatted(TR("Locations"));
		if (ImGui::BeginListBox("##saved_locs", {-FLT_MIN, -1}))
		{
			if (SavedLocations::GetAllSavedLocations().find(category) != SavedLocations::GetAllSavedLocations().end())
			{
				std::vector<SavedLocation> current_list{};

				if (!filter.empty())
					current_list = SavedLocations::SavedLocationsFilteredList(filter);
				else
					current_list = SavedLocations::GetAllSavedLocations().at(category);

				for (const auto& l : current_list)
				{
					if (ImGui::Selectable(l.name.data(), false, ImGuiSelectableFlags_AllowDoubleClick))
					{
						if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
						{
							locationToDelete = l;
						}
						else if (ImGui::IsMouseDoubleClicked(0))
						{
							Features::TeleportToSavedLocation(l);
						}
					}

					if (ImGui::IsItemHovered())
					{
						ImGui::BeginTooltip();
						ImGui::TextUnformatted(l.name.c_str());
						if (l.space == LocationSpace::Indoor)
							ImGui::TextUnformatted(TR("Indoor location"));
						ImGui::Text(TR("Distance: %f"), GetDistanceFromLocation(l));
						ImGui::EndTooltip();
					}
				}
			}

			ImGui::EndListBox();
		}

		ImGui::EndGroup();

		ImGui::EndGroup();
	}

	void RenderDirectionalTp()
	{
		FloatCommandItem("directionaltpdistance"_J, "Step size").Draw();
		constexpr std::pair<joaat_t, const char*> directions[] = {
		    {"directionaltpforward"_J, "Forward"}, {"directionaltpbackward"_J, "Backward"},
		    {"directionaltpleft"_J, "Left"}, {"directionaltpright"_J, "Right"},
		    {"directionaltpup"_J, "Up"}, {"directionaltpdown"_J, "Down"},
		};
		const auto& style = ImGui::GetStyle();
		const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
		for (size_t i = 0; i < std::size(directions); ++i)
		{
			const auto [command, label] = directions[i];
			const float width = ImGui::CalcTextSize(TR(label)).x + 2 * style.FramePadding.x;
			if (i && ImGui::GetItemRectMax().x + style.ItemSpacing.x + width <= right)
				ImGui::SameLine();
			CommandItem(command, label).Draw();
		}
	}

	static std::string ToLowerStr(std::string_view input)
	{
		std::string out;
		out.reserve(input.size());
		for (unsigned char ch : input)
			out.push_back(static_cast<char>(std::tolower(ch)));
		return out;
	}

	namespace
	{
		namespace Map = Features::Destinations;

		// These are the user's own checkmarks in menu settings, independent of game progress.
		class VisitMarks final : public IStateSerializer
		{
			std::mutex m_Mutex;
			std::array<std::vector<bool>, std::size(Map::Catalog)> m_Marks;

		public:
			VisitMarks() :
			    IStateSerializer("destination_visits")
			{
				for (size_t i = 0; i < m_Marks.size(); ++i)
					m_Marks[i].resize(Map::Catalog[i].points.size());
			}

			std::vector<bool> Get(size_t group)
			{
				std::lock_guard lock(m_Mutex);
				return m_Marks[group];
			}

			void Set(size_t group, size_t index, bool checked)
			{
				std::lock_guard lock(m_Mutex);
				m_Marks[group][index] = checked;
				MarkStateDirty();
			}

			void SaveStateImpl(nlohmann::json& state) override
			{
				std::lock_guard lock(m_Mutex);
				for (size_t i = 0; i < m_Marks.size(); ++i)
					state[Map::Catalog[i].name] = m_Marks[i];
			}

			void LoadStateImpl(nlohmann::json& state) override
			{
				std::lock_guard lock(m_Mutex);
				for (size_t i = 0; i < m_Marks.size(); ++i)
				{
					const auto it = state.find(Map::Catalog[i].name);
					if (it == state.end() || !it->is_array())
						continue;

					for (size_t j = 0; j < std::min(it->size(), m_Marks[i].size()); ++j)
						m_Marks[i][j] = (*it)[j].is_boolean() && (*it)[j].get<bool>();
				}
			}
		};

		VisitMarks g_Visits;

		// Look up area labels in the game's language once per collection, on the script thread.
		std::span<const std::string> GetAreas(size_t group)
		{
			struct AreaCache
			{
				bool requested = false;
				std::atomic_bool ready = false;
				std::vector<std::string> labels;
			};
			static std::array<AreaCache, std::size(Map::Catalog)> cache{};
			auto& areas = cache[group];
			if (!areas.requested && !Map::Catalog[group].island && Self::GetPed())
			{
				areas.requested = true;
				FiberPool::Push([group] {
					auto& entry = cache[group];
					entry.labels.reserve(Map::Catalog[group].points.size());
					for (const auto& point : Map::Catalog[group].points)
					{
						auto zone = ZONE::GET_NAME_OF_ZONE(point.x, point.y, 0.0f);
						auto label = zone && *zone ? HUD::GET_FILENAME_FOR_AUDIO_CONVERSATION(zone) : nullptr;
						entry.labels.emplace_back(label && *label && std::string_view(label) != "NULL" ? label : "");
					}
					entry.ready = true;
				});
			}
			if (!areas.ready)
				return {};
			return areas.labels;
		}

		bool AutoWaypointEnabled()
		{
			const auto command = Commands::GetCommand<BoolCommand>("autotptowaypoint"_J);
			return command && command->GetState();
		}

		constexpr auto kAutoWaypointWarning = "To set a waypoint, turn off Auto Teleport to Waypoint in Teleport > Main.";

		void SetDestination(Map::Point point, bool island = false)
		{
			FiberPool::Push([point, island] {
				auto ped = Self::GetPed();
				if (!ped || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS())
				{
					Notifications::Show("Destinations", "Wait until your character is ready.", NotificationType::Warning);
					return;
				}

				// AutoTpToWaypoint consumes any new HUD waypoint, including one from this list.
				if (AutoWaypointEnabled())
				{
					Notifications::Show("Destinations", kAutoWaypointWarning, NotificationType::Warning);
					return;
				}
				if (island)
				{
					const auto pos = ped.GetPosition();
					if (pos.x < 3600.0f || pos.x > 6000.0f || pos.y > -4000.0f || pos.y < -6400.0f)
					{
						Notifications::Show("Destinations", "Visit Cayo Perico before marking island locations.", NotificationType::Warning);
						return;
					}
				}
				HUD::SET_NEW_WAYPOINT(point.x, point.y);
			});
		}

		std::optional<rage::fvector3> ParseCoordinates(std::string_view text)
		{
			auto skipSpaces = [&] {
				const size_t before = text.size();
				while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())))
					text.remove_prefix(1);
				return text.size() != before;
			};
			skipSpaces();
			const bool parenthesized = text.starts_with('(');
			if (parenthesized)
			{
				text.remove_prefix(1);
				skipSpaces();
			}

			rage::fvector3 coords{};
			for (auto* component : {&coords.x, &coords.y, &coords.z})
			{
				if (component != &coords.x)
				{
					const bool spaced = skipSpaces();
					if (text.starts_with(','))
						text.remove_prefix(1);
					else if (text.starts_with("，"))
						text.remove_prefix(std::string_view("，").size());
					else if (!spaced)
						return std::nullopt;
					skipSpaces();
				}
				if (text.starts_with('+'))
				{
					text.remove_prefix(1);
					if (text.starts_with('-'))
						return std::nullopt;
				}
				if (text.empty())
					return std::nullopt;
				const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), *component);
				if (ec != std::errc{} || !std::isfinite(*component))
					return std::nullopt;
				text.remove_prefix(end - text.data());
			}
			skipSpaces();
			if (parenthesized && text.starts_with(')'))
			{
				text.remove_prefix(1);
				skipSpaces();
			}
			else if (parenthesized)
				return std::nullopt;
			if (!text.empty())
				return std::nullopt;
			return coords;
		}

		void RenderCoordinates()
		{
			static std::string input;
			const auto& style = ImGui::GetStyle();
			const float available = ImGui::GetContentRegionAvail().x;
			const float half = (available - style.ItemSpacing.x) * .5f;
			const auto pairWidth = [&](const char* first, const char* second) {
				const float text = std::max(ImGui::CalcTextSize(TR(first)).x, ImGui::CalcTextSize(TR(second)).x);
				return text + 2 * style.FramePadding.x <= half ? half : available;
			};
			const float clipboardWidth = pairWidth("Copy current XYZ", "Paste XYZ");
			if (ImGui::Button(TR("Copy current XYZ"), {clipboardWidth, 0}))
			{
				if (auto ped = Self::GetPed())
				{
					const auto pos = ped.GetPosition();
					if (std::isfinite(pos.x) && std::isfinite(pos.y) && std::isfinite(pos.z))
					{
						const auto value = std::format("{}, {}, {}", pos.x, pos.y, pos.z);
						ImGui::SetClipboardText(value.c_str());
						if (const char* copied = ImGui::GetClipboardText(); copied && value == copied)
							Notifications::Show("Coordinates", "Current coordinates copied.", NotificationType::Success, 1800);
						else
							Notifications::Show("Coordinates", "Could not copy coordinates to the clipboard.", NotificationType::Warning);
					}
					else
						Notifications::Show("Coordinates", "Current coordinates are unavailable.", NotificationType::Warning);
				}
				else
					Notifications::Show("Coordinates", "Wait until your character is ready.", NotificationType::Warning);
			}
			if (clipboardWidth == half)
				ImGui::SameLine();
			if (ImGui::Button(TR("Paste XYZ"), {clipboardWidth, 0}))
			{
				const char* clip = ImGui::GetClipboardText();
				if (auto pos = clip ? ParseCoordinates(clip) : std::nullopt)
					input = std::format("{}, {}, {}", pos->x, pos->y, pos->z);
				else
					Notifications::Show("Coordinates", "Clipboard must contain three numbers: X, Y, Z.", NotificationType::Warning);
			}
			ImGui::SetNextItemWidth(-FLT_MIN);
			InputTextWithHint("##xyz", "X, Y, Z", &input, ImGuiInputTextFlags_AutoSelectAll).Draw();
			const auto coords = ParseCoordinates(input);
			if (!coords && !input.empty())
				ImGui::TextWrapped("%s", TR("Enter three finite numbers separated by commas or spaces."));

			const float actionWidth = pairWidth("Waypoint", "Teleport to XYZ");
			const bool autoTeleport = AutoWaypointEnabled();
			ImGui::BeginDisabled(!coords || autoTeleport);
			if (ImGui::Button(TR("Waypoint"), {actionWidth, 0}) && coords)
				SetDestination({coords->x, coords->y});
			ImGui::EndDisabled();
			if (actionWidth == half)
				ImGui::SameLine();
			ImGui::BeginDisabled(!coords);
			if (ImGui::Button(TR("Teleport to XYZ"), {actionWidth, 0}) && coords)
			{
				SavedLocation destination{};
				destination.x = coords->x;
				destination.y = coords->y;
				destination.z = coords->z;
				// Unknown space uses the saved-location stream and floor check without snapping Z.
				Features::TeleportToSavedLocation(destination, true);
			}
			ImGui::EndDisabled();
			if (autoTeleport)
				ImGui::TextWrapped("%s", TR(kAutoWaypointWarning));
		}

		void RenderDestinationCatalog()
		{
			static size_t group = 0;
			static std::array<size_t, std::size(Map::Catalog)> selections{};
			static char search[96]{};
			static bool hideVisited = false;
			bool reveal = ImGui::IsWindowAppearing();

			ImGui::SetNextItemWidth(-FLT_MIN);
			if (ImGui::BeginCombo("##collection", TR(Map::Catalog[group].name)))
			{
				for (size_t i = 0; i < std::size(Map::Catalog); ++i)
				{
					const auto& entry = Map::Catalog[i];
					auto label = std::format("{}  ({})", TR(entry.name), entry.points.size());
					if (ImGui::Selectable(label.c_str(), group == i))
					{
						group = i;
						search[0] = '\0';
						reveal = true;
					}
					if (group == i)
						ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}

			const auto& collection = Map::Catalog[group];
			const auto areas = GetAreas(group);
			const auto marks = g_Visits.Get(group);
			auto& selected = selections[group];
			const auto& style = ImGui::GetStyle();
			const float gap = style.ItemSpacing.x;
			const float clearWidth = ImGui::CalcTextSize(TR("Clear")).x + style.FramePadding.x * 2;
			ImGui::SetNextItemWidth(-clearWidth - gap);
			if (ImGui::InputTextWithHint("##destinationSearch", TR("Number or area"), search, sizeof(search)))
				reveal = true;
			ImGui::SameLine();
			if (ImGui::Button(TR("Clear")))
			{
				search[0] = '\0';
				reveal = true;
			}

			const auto summary = Localization::Format("Visited {}/{}", std::count(marks.begin(), marks.end(), true), marks.size());
			if (ImGui::Checkbox(TR("Unvisited only"), &hideVisited))
				reveal = true;
			if (ImGui::GetContentRegionAvail().x >= ImGui::GetItemRectSize().x + gap + ImGui::CalcTextSize(summary.c_str()).x)
				ImGui::SameLine();
			ImGui::TextDisabled("%s", summary.c_str());
			if (ImGui::IsItemHovered())
				ImGui::SetTooltip("%s", TR("Check off places manually. Marks are saved in menu settings."));

			auto areaName = [&](size_t index) -> std::string_view {
				const auto name = collection.points[index].label;
				if (name)
					return TR(name);
				return areas.empty() ? "" : std::string_view(areas[index]);
			};
			const auto query = ToLowerStr(search);
			std::string_view number = query;
			if (number.starts_with('#'))
				number.remove_prefix(1);
			while (number.size() > 1 && number.starts_with('0'))
				number.remove_prefix(1);
			std::vector<size_t> matches;
			matches.reserve(collection.points.size());
			for (size_t i = 0; i < collection.points.size(); ++i)
			{
				if (hideVisited && marks[i])
					continue;
				const auto name = collection.points[i].label;
				if (query.empty() || number == std::to_string(i + 1) || ToLowerStr(areaName(i)).contains(query)
				    || (name && ToLowerStr(name).contains(query)))
					matches.push_back(i);
			}
			if (matches.empty())
			{
				ImGui::TextWrapped("%s", TR("No destinations match these filters."));
				return;
			}

			auto current = std::lower_bound(matches.begin(), matches.end(), selected);
			if (current == matches.end())
				current = matches.begin();
			if (*current != selected)
				reveal = true;
			const float available = ImGui::GetContentRegionAvail().x;
			const float padding = 2 * style.FramePadding.x;
			const float waypointWidth = ImGui::CalcTextSize(TR("Waypoint")).x + padding;
			const float previousWidth = ImGui::CalcTextSize(TR("Previous")).x + padding;
			const float nextWidth = ImGui::CalcTextSize(TR("Next")).x + padding;
			const bool singleRow = previousWidth + nextWidth + waypointWidth + 2 * gap <= available;
			const float extra = (available - gap - previousWidth - nextWidth - (singleRow ? waypointWidth + gap : 0.0f)) * 0.5f;
			ImGui::BeginDisabled(matches.size() < 2);
			if (ImGui::Button(TR("Previous"), {previousWidth + extra, 0}))
			{
				current = current == matches.begin() ? matches.end() - 1 : current - 1;
				reveal = true;
			}
			ImGui::SameLine();
			if (ImGui::Button(TR("Next"), {nextWidth + extra, 0}))
			{
				current = current == matches.end() - 1 ? matches.begin() : current + 1;
				reveal = true;
			}
			ImGui::EndDisabled();
			selected = *current;
			if (singleRow)
				ImGui::SameLine();
			const bool autoTeleport = AutoWaypointEnabled();
			ImGui::BeginDisabled(autoTeleport);
			if (ImGui::Button(TR("Waypoint"), {-FLT_MIN, 0}))
				SetDestination(collection.points[selected], collection.island);
			ImGui::EndDisabled();
			if (autoTeleport)
				ImGui::TextWrapped("%s", TR(kAutoWaypointWarning));

			const auto& destination = collection.points[selected];
			if (auto ped = Self::GetPed())
			{
				const auto pos = ped.GetPosition();
				const float distance = std::hypot(pos.x - destination.x, pos.y - destination.y);
				ImGui::TextDisabled("#%03zu    %.0f m", selected + 1, distance);
			}
			const float rowHeight = ImGui::GetFrameHeightWithSpacing();
			const float height = std::clamp(ImGui::GetContentRegionAvail().y, 3 * rowHeight, 12 * rowHeight);
			if (ImGui::BeginListBox("##destinations", {-FLT_MIN, height}))
			{
				ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, {0.0f, 0.5f});
				for (const auto i : matches)
				{
					ImGui::PushID(static_cast<int>(i));
					bool visited = marks[i];
					if (ImGui::Checkbox("##visited", &visited))
						g_Visits.Set(group, i, visited);
					if (ImGui::IsItemHovered())
						ImGui::SetTooltip("%s", TR("Check off places manually. Marks are saved in menu settings."));
					ImGui::SameLine();
					auto label = areaName(i);
					auto row = std::format("{:03}   {}", i + 1, label.empty() ? TR(collection.name) : label);
					if (ImGui::Selectable(row.c_str(), i == selected, ImGuiSelectableFlags_AllowDoubleClick, {0, ImGui::GetFrameHeight()}))
					{
						selected = i;
						if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
							SetDestination(collection.points[i], collection.island);
					}
					if (i == selected && reveal)
						ImGui::SetScrollHereY();
					if (ImGui::IsItemHovered())
						ImGui::SetTooltip("%s\nX %.1f   Y %.1f\n%s", row.c_str(), collection.points[i].x, collection.points[i].y, TR("Double-click to set a waypoint."));
					ImGui::PopID();
				}
				ImGui::PopStyleVar();
				ImGui::EndListBox();
			}
		}
	}

	static void RenderOwnedPropertiesGrid()
	{
		const bool zh = Localization::IsChinese();
		const auto& props = Features::GetOwnedPropertyBlips();
		const float maxRight = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
		const float spacingX = ImGui::GetStyle().ItemSpacing.x;
		const float padX = ImGui::GetStyle().FramePadding.x * 2.0f;

		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
		ImGui::TextWrapped("%s", zh ? "自动读取你当前在地图上拥有的产业图标并一键传送（需在线上自由模式中）。" : "Automatically locates your owned property blips on the map and teleports directly there.");
		ImGui::PopStyleColor();
		ImGui::Spacing();

		for (size_t i = 0; i < props.size(); ++i)
		{
			const auto& prop = props[i];
			const std::string_view label = zh ? prop.nameZh : prop.nameEn;
			const float btnW = ImGui::CalcTextSize(label.data(), label.data() + label.size()).x + padX;

			if (i > 0 && ImGui::GetItemRectMax().x + spacingX + btnW < maxRight)
				ImGui::SameLine();

			ImGui::PushID(static_cast<int>(i));
			std::string btnText(label);
			if (ImGui::Button(btnText.c_str(), ImVec2(btnW, 0.0f)))
			{
				Features::TeleportToOwnedProperty(prop.sprite, prop.nameEn, prop.nameZh);
			}
			ImGui::PopID();
		}
	}

	static void RenderPresetLandmarks()
	{
		const bool zh = Localization::IsChinese();
		const auto& presets = Features::GetPresetLocations();

		static char searchBuf[64]{};
		static std::string selectedCatEn = "All";

		ImGui::SetNextItemWidth(-ImGui::CalcTextSize(TR("Clear")).x - 2 * ImGui::GetStyle().FramePadding.x - ImGui::GetStyle().ItemSpacing.x);
		ImGui::InputTextWithHint("##preset_tp_search", zh ? "搜索地标名称（中/英）..." : "Search landmarks...", searchBuf, sizeof(searchBuf));
		ImGui::SameLine();
		if (ImGui::Button(TR("Clear")))
			searchBuf[0] = '\0';

		ImGui::Spacing();

		// Category filter chips
		static const std::vector<std::pair<std::string_view, std::string_view>> kCats = {
			{"All", "全部"},
			{"Popular", "热门地标"},
			{"Airports & Military", "机场与军事"},
			{"Mod Shops", "改车王"},
			{"CEO Offices", "办公室"},
			{"Nightclubs", "夜总会"},
			{"Bunkers", "地堡"},
		};

		const float available = ImGui::GetContentRegionAvail().x;
		const float maxRight = ImGui::GetCursorScreenPos().x + available;
		const float spacingX = ImGui::GetStyle().ItemSpacing.x;
		const float padX = ImGui::GetStyle().FramePadding.x * 2.0f;
		const auto& style = ImGui::GetStyle();

		for (size_t i = 0; i < kCats.size(); ++i)
		{
			const auto& [catEn, catZh] = kCats[i];
			const std::string_view label = zh ? catZh : catEn;
			const bool active = (selectedCatEn == catEn);
			const float chipW = ImGui::CalcTextSize(label.data(), label.data() + label.size()).x + padX + 4.0f;

			if (i > 0 && ImGui::GetItemRectMax().x + spacingX + chipW < maxRight)
				ImGui::SameLine();

			ImGui::PushID(static_cast<int>(i));
			if (active)
			{
				ImGui::PushStyleColor(ImGuiCol_Button, style.Colors[ImGuiCol_SliderGrab]);
				ImGui::PushStyleColor(ImGuiCol_ButtonHovered, style.Colors[ImGuiCol_SliderGrabActive]);
			}
			else
			{
				ImGui::PushStyleColor(ImGuiCol_Button, style.Colors[ImGuiCol_FrameBg]);
				ImGui::PushStyleColor(ImGuiCol_ButtonHovered, style.Colors[ImGuiCol_FrameBgHovered]);
			}

			std::string chipText(label);
			if (ImGui::Button(chipText.c_str()))
				selectedCatEn = std::string(catEn);

			ImGui::PopStyleColor(2);
			ImGui::PopID();
		}

		ImGui::Spacing();
		ImGui::Separator();
		ImGui::Spacing();

		const std::string lowerQuery = ToLowerStr(searchBuf);

		int shown = 0;
		for (size_t i = 0; i < presets.size(); ++i)
		{
			const auto& loc = presets[i];
			if (lowerQuery.empty() && selectedCatEn != "All" && loc.categoryEn != selectedCatEn)
				continue;

			if (!lowerQuery.empty())
			{
				const bool matchEn = ToLowerStr(loc.nameEn).find(lowerQuery) != std::string::npos
				    || ToLowerStr(loc.categoryEn).find(lowerQuery) != std::string::npos;
				const bool matchZh = ToLowerStr(loc.nameZh).find(lowerQuery) != std::string::npos
				    || ToLowerStr(loc.categoryZh).find(lowerQuery) != std::string::npos;
				if (!matchEn && !matchZh)
					continue;
			}

			const std::string_view displayName = zh ? loc.nameZh : loc.nameEn;
			const float btnW = std::min(ImGui::CalcTextSize(displayName.data(), displayName.data() + displayName.size()).x + padX, available);

			if (shown > 0 && ImGui::GetItemRectMax().x + spacingX + btnW < maxRight)
				ImGui::SameLine();

			ImGui::PushID(static_cast<int>(i) + 1000);
			std::string btnText(displayName);
			if (ImGui::Button(btnText.c_str(), ImVec2(btnW, 0.0f)))
			{
				Features::TeleportToPreset(loc.coords);
			}
			if (ImGui::IsItemHovered())
			{
				ImGui::BeginTooltip();
				ImGui::Text("%s (%s)", std::string(loc.nameZh).c_str(), std::string(loc.nameEn).c_str());
				if (auto ped = Self::GetPed())
				{
					const float dist = loc.coords.GetDistance(ped.GetPosition());
					if (dist >= 1000.0f)
						ImGui::TextDisabled(zh ? "距离: %.2f km" : "Distance: %.2f km", dist / 1000.0f);
					else
						ImGui::TextDisabled(zh ? "距离: %.0f m" : "Distance: %.0f m", dist);
				}
				ImGui::EndTooltip();
			}
			ImGui::PopID();
			++shown;
		}

		if (shown == 0)
		{
			ImGui::TextDisabled("%s", zh ? "没有匹配的预设地标。" : "No matching preset landmarks.");
		}
	}

	Teleport::Teleport() :
		#define ICON_FA_TELEPORT "\xef\x8f\x85"
	    Submenu::Submenu("Teleport", ICON_FA_TELEPORT)
	{
		auto main = std::make_shared<Category>("Main");
		auto miscGroup = std::make_shared<Group>("Misc");
		auto coordinates = std::make_shared<Group>("Coordinates");
		coordinates->AddItem(std::make_shared<ImGuiItem>(RenderCoordinates));
		main->AddItem(std::move(coordinates));

		miscGroup->AddItem(std::make_shared<ConditionalItem>("autotptowaypoint"_J, std::make_shared<CommandItem>("tptowaypoint"_J), true));
		miscGroup->AddItem(std::make_shared<BoolCommandItem>("autotptowaypoint"_J));
		miscGroup->AddItem(std::make_shared<CommandItem>("tptoobjective"_J));
		miscGroup->AddItem(std::make_shared<ImGuiItem>([] {
			RenderDirectionalTp();
		}));

		main->AddItem(miscGroup);

		auto presetsCat = std::make_shared<Category>("Presets");
		auto myPropertiesGroup = std::make_shared<Group>("My Properties");
		myPropertiesGroup->AddItem(std::make_shared<ImGuiItem>([] {
			RenderOwnedPropertiesGrid();
		}));
		auto presetLandmarksGroup = std::make_shared<Group>("Preset Landmarks");
		presetLandmarksGroup->AddItem(std::make_shared<ImGuiItem>([] {
			RenderPresetLandmarks();
		}));
		presetsCat->AddItem(std::move(myPropertiesGroup));
		presetsCat->AddItem(std::move(presetLandmarksGroup));

		auto destinations = std::make_shared<Category>("Destinations");
		destinations->AddItem(std::make_shared<ImGuiItem>(RenderDestinationCatalog));

		auto customteleport = std::make_shared<Category>("Saved");
		customteleport->AddItem(std::make_shared<ImGuiItem>([] {
			RenderCustomTeleport();
		}));

		AddCategory(std::move(main));
		AddCategory(std::move(presetsCat));
		AddCategory(std::move(destinations));
		AddCategory(std::move(customteleport));
	}
}
