#include "SavedVehicles.hpp"
#include "VehicleProfiles.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "core/frontend/Notifications.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/util/Strings.hpp"
#include "game/backend/Self.hpp"
#include "game/backend/SavedVehicles.hpp"
#include "game/gta/Vehicle.hpp"
#include "misc/cpp/imgui_stdlib.h"

namespace YimMenu::Submenus
{
	static BoolCommand spawnInsideSavedVehicle{"spawninsidesavedveh", "Spawn Inside", "Spawn inside the vehicle."};

	std::shared_ptr<Category> BuildSavedVehiclesMenu()
	{
		static std::string folder{}, file{};
		static std::vector<std::string> folders{}, files{};
		static char vehicle_file_name_input[64]{};
		static char newFolder[50]{};
		static std::atomic_bool refresh{false};

		auto persistCar = std::make_shared<Category>("Saved Vehicles");

		persistCar->AddItem(std::make_shared<BoolCommandItem>("spawninsidesavedveh"_J));

		persistCar->AddItem(std::make_unique<ImGuiItem>([] {
			if (VehicleProfiles::Draw())
			{
				folder.clear();
				refresh = true;
			}

			static auto drawSaveVehicleButton = [](bool saveToNewFolder) {
				if (!Self::GetVehicle() || !Self::GetVehicle().IsValid())
					return;

				if (ImGui::Button(TR("Save")))
				{
					const auto fileName = TrimString(vehicle_file_name_input);
					if (fileName.empty())
						Notifications::Show("Saved Vehicles", "Filename empty!", NotificationType::Warning);
					else
					{
						if (saveToNewFolder)
						{
							folder = newFolder;
							newFolder[0] = '\0';
						}
						vehicle_file_name_input[0] = '\0';
						FiberPool::Push([target = folder, fileName] {
							SavedVehicles::Save(target, fileName);
							refresh = true;
						});
					}
				}
				ImGui::SameLine();
				if (ImGui::Button(TR("Populate Name")))
					FiberPool::Push([] {
						std::string name = Self::GetVehicle().GetFullName();
						strncpy_s(vehicle_file_name_input, name.c_str(), _TRUNCATE);
					});
			};

			// The renderer owns the visible vectors. A conversion or save only
			// requests a refresh, so neither can invalidate an active list.
			if (ImGui::Button(TR("Refresh List")) || refresh.exchange(false))
			{
				try
				{
					SavedVehicles::RefreshList(folder, folders, files);
				}
				catch (const std::exception&)
				{
					files.clear();
					folders.clear();
					Notifications::Show("Saved Vehicles", "Unable to list saved vehicles.", NotificationType::Warning);
				}
			}

			const float available = ImGui::GetContentRegionAvail().x;
			const bool stack = available < ImGui::GetFontSize() * 30.f;
			ImGui::TextUnformatted(TR("Folder"));
			ImGui::SetNextItemWidth(stack ? -1.f : available * .50f);
			auto folder_display = folder.empty() ? TR("Root") : folder.c_str();
			if (ImGui::BeginCombo("##saved_folder", folder_display))
			{
				if (ImGui::Selectable(TR("Root"), folder == ""))
				{
					folder.clear();
					refresh = true;
				}

				for (std::string folder_name : folders)
					if (ImGui::Selectable(folder_name.c_str(), folder == folder_name))
					{
						folder = folder_name;
						refresh = true;
					}

				ImGui::EndCombo();
			}

			static bool open_modal = false;
			static std::string search;

			ImGui::SetNextItemWidth(stack ? -1.f : available * .50f);
			if (ImGui::InputTextWithHint("###veh_name", TR("Search"), &search))
				std::transform(search.begin(), search.end(), search.begin(), tolower);

			ImGui::TextUnformatted(TR("Saved Vehicles"));

			const auto rows = std::clamp<std::size_t>(files.size(), 1, stack ? 7 : 16);
			const float box_height = rows * ImGui::GetTextLineHeightWithSpacing() + 2.f * ImGui::GetStyle().FramePadding.y;
			if (ImGui::BeginListBox("##saved_vehs", ImVec2(stack ? -1.f : available * .50f, box_height)))
			{
				for (const auto& pair : files)
				{
					std::string pair_lower = pair;
					std::transform(pair_lower.begin(), pair_lower.end(), pair_lower.begin(), tolower);
					if (pair_lower.contains(search))
					{
						auto file_name = pair.c_str();
						if (ImGui::Selectable(file_name, file == pair, ImGuiSelectableFlags_AllowItemOverlap))
						{
							file = pair;
							open_modal = true;
						}
					}
				}
				ImGui::EndListBox();
			}
			if (!stack)
				ImGui::SameLine();
			ImGui::BeginGroup();
			{
				ImGui::TextUnformatted(TR("File Name"));
				ImGui::SetNextItemWidth(-1.f);
				ImGui::InputText("##vehiclefilename", vehicle_file_name_input, IM_ARRAYSIZE(vehicle_file_name_input));

				if (folder.empty())
				{
					ImGui::TextUnformatted(TR("Folder Name"));
					ImGui::SetNextItemWidth(-1.f);
					ImGui::InputText("##foldername", newFolder, IM_ARRAYSIZE(newFolder));
					drawSaveVehicleButton(true);
				}
				else
					drawSaveVehicleButton(false);
			}
			ImGui::EndGroup();

			if (open_modal)
				ImGui::OpenPopup("##spawncarmodel2");
			if (ImGui::BeginPopupModal("##spawncarmodel2", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove))
			{
				ImGui::Text(TR("Are you sure you want to spawn %s"), file.c_str());
				ImGui::Spacing();
				if (ImGui::Button(TR("Yes")))
				{
					FiberPool::Push([] {
						SavedVehicles::Load(folder, file, spawnInsideSavedVehicle.GetState());
					});
					open_modal = false;
					ImGui::CloseCurrentPopup();
				}
				ImGui::SameLine();
				if (ImGui::Button(TR("No")))
				{
					open_modal = false;
					ImGui::CloseCurrentPopup();
				}
				ImGui::EndPopup();
			}
		}));

		return persistCar;
	}
}
