#include "Teleport.hpp"

#include "core/backend/FiberPool.hpp"
#include "core/frontend/Notifications.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "game/backend/SavedLocations.hpp"
#include "game/backend/Self.hpp"
#include "game/features/teleport/PresetLocations.hpp"
#include "game/frontend/items/Items.hpp"

#include <algorithm>
#include <cctype>
#include <format>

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

		ImGui::PushItemWidth(300);
		InputTextWithHint("Category", "Category", &category).Draw();

		ImGui::PushItemWidth(200);
		InputTextWithHint("Location Name", "New location", &newLocationName).Draw();
		ImGui::PopItemWidth();

		if (ImGui::Button(TR("Save Current Location"))) // Button widget still crashes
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

		ImGui::TextUnformatted(TR("Double click to teleport\nShift click to delete"));

		ImGui::Spacing();

		static std::string filter{};
		InputTextWithHint("##filter", "Search", &filter).Draw();

		ImGui::BeginGroup();
		ImGui::TextUnformatted(TR("Categories"));
		if (ImGui::BeginListBox("##categories", {200, -1}))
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
		if (ImGui::BeginListBox("##saved_locs", {200, -1})) // Need automatic dimensions instead of hard coded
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
						if (l.name.length() > 27)
							ImGui::Text("%s", l.name.data());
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
		FloatCommandItem("directionaltpdistance"_J).Draw();

		ImGui::BeginGroup();
		CommandItem("directionaltpforward"_J).Draw();
		CommandItem("directionaltpbackward"_J).Draw();
		ImGui::EndGroup();

		ImGui::SameLine();

		ImGui::BeginGroup();
		CommandItem("directionaltpright"_J).Draw();
		CommandItem("directionaltpleft"_J).Draw();
		ImGui::EndGroup();

		ImGui::SameLine();

		ImGui::BeginGroup();
		CommandItem("directionaltpup"_J).Draw();
		CommandItem("directionaltpdown"_J).Draw();
		ImGui::EndGroup();
	}

	static std::string ToLowerStr(std::string_view input)
	{
		std::string out;
		out.reserve(input.size());
		for (unsigned char ch : input)
			out.push_back(static_cast<char>(std::tolower(ch)));
		return out;
	}

	static void RenderOwnedPropertiesGrid()
	{
		const bool zh = Localization::IsChinese();
		const auto& props = Features::GetOwnedPropertyBlips();
		const float maxRight = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x - 14.0f;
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
			const float btnW = std::max(ImGui::CalcTextSize(label.data(), label.data() + label.size()).x + padX + 8.0f, 96.0f);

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

		ImGui::SetNextItemWidth(240.0f);
		ImGui::InputTextWithHint("##preset_tp_search", zh ? "搜索地标名称（中/英）..." : "Search landmarks...", searchBuf, sizeof(searchBuf));
		if (searchBuf[0] != '\0')
		{
			ImGui::SameLine();
			if (ImGui::Button(zh ? "清空##clrpreset" : "Clear##clrpreset"))
				searchBuf[0] = '\0';
		}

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

		const float maxRight = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x - 14.0f;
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
			const float btnW = std::max(ImGui::CalcTextSize(displayName.data(), displayName.data() + displayName.size()).x + padX + 10.0f, 118.0f);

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

		auto customteleport = std::make_shared<Category>("Saved");
		customteleport->AddItem(std::make_shared<ImGuiItem>([] {
			RenderCustomTeleport();
		}));

		AddCategory(std::move(main));
		AddCategory(std::move(presetsCat));
		AddCategory(std::move(customteleport));
	}
}
