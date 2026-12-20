#include "OutfitEditor.hpp"
#include "game/frontend/items/Items.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "game/backend/Outfit.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"
#include "core/util/Strings.hpp"
#include "misc/cpp/imgui_stdlib.h"

#include <algorithm>
#include <cfloat>

namespace YimMenu
{
	class OutfitEditorMenu
	{
		Outfit::OutfitComponents components{};
		Outfit::OutfitProps props{};
		std::vector<std::string> folders{}, files{};
		std::string folder{}, file{};
		char outfitName[64]{}, newFolder[50]{};

		static bool DrawVariation(const std::string& label, int* value)
		{
			const auto& style = ImGui::GetStyle();
			const float width = ImGui::CalcTextSize("0000").x + 2.0f * (ImGui::GetFrameHeight() + style.ItemInnerSpacing.x + style.FramePadding.x);
			const auto visibleEnd = label.c_str() + std::min(label.size(), label.find("##"));
			if (width + style.ItemInnerSpacing.x + ImGui::CalcTextSize(label.c_str(), visibleEnd).x <= ImGui::GetContentRegionAvail().x)
			{
				ImGui::SetNextItemWidth(width);
				return ImGui::InputInt(label.c_str(), value);
			}

			ImGui::PushTextWrapPos(0.0f);
			ImGui::TextUnformatted(label.c_str(), visibleEnd);
			ImGui::PopTextWrapPos();
			ImGui::PushID(label.c_str());
			ImGui::SetNextItemWidth(-FLT_MIN);
			const bool changed = ImGui::InputInt("##value", value);
			ImGui::PopID();
			return changed;
		}

	public:
		// refreshes the outfit editor data to current ped outfit
		void RefreshStats()
		{
			auto ped = Self::GetPed().GetHandle();
			for (auto& t : components.items)
			{
				auto& item = t.second;
				item.drawable_id = PED::GET_PED_DRAWABLE_VARIATION(ped, t.first);
				item.drawable_id_max = PED::GET_NUMBER_OF_PED_DRAWABLE_VARIATIONS(ped, t.first) - 1;
				item.texture_id = PED::GET_PED_TEXTURE_VARIATION(ped, t.first);
				item.texture_id_max = PED::GET_NUMBER_OF_PED_TEXTURE_VARIATIONS(ped, t.first, item.drawable_id) - 1;
			}

			for (auto& t : props.items)
			{
				auto& item = t.second;
				item.drawable_id = PED::GET_PED_PROP_INDEX(ped, t.first, 0);
				item.drawable_id_max = PED::GET_NUMBER_OF_PED_PROP_DRAWABLE_VARIATIONS(ped, t.first) - 1;
				item.texture_id = PED::GET_PED_PROP_TEXTURE_INDEX(ped, t.first);
				item.texture_id_max = PED::GET_NUMBER_OF_PED_PROP_TEXTURE_VARIATIONS(ped, t.first, item.drawable_id) - 1;
			}
		}

		void RenderComponents()
		{
			ImGui::BeginGroup();
			for (auto& t : components.items)
			{
				auto& item = t.second;
				if (DrawVariation(std::format("{} [0,{}]##1", TR(item.label), item.drawable_id_max), &item.drawable_id))
				{
					Outfit::OutfitEditor::CheckBoundsDrawable(item, 0);
					FiberPool::Push([id = t.first, item, this] {
						PED::SET_PED_COMPONENT_VARIATION(Self::GetPed().GetHandle(), id, item.drawable_id, 0, PED::GET_PED_PALETTE_VARIATION(Self::GetPed().GetHandle(), id));
						RefreshStats();
					});
				}
			}
			ImGui::EndGroup();
		}

		void RenderComponentsTextures()
		{
			ImGui::BeginGroup();
			for (auto& t : components.items)
			{
				auto& item = t.second;
				if (DrawVariation(std::format("{} {} [0,{}]##2", TR(item.label), TR("TEX"), item.texture_id_max), &item.texture_id))
				{
					Outfit::OutfitEditor::CheckBoundsTexture(item, 0);
					FiberPool::Push([id = t.first, item, this] {
						PED::SET_PED_COMPONENT_VARIATION(Self::GetPed().GetHandle(), id, item.drawable_id, item.texture_id, PED::GET_PED_PALETTE_VARIATION(Self::GetPed().GetHandle(), id));
						RefreshStats();
					});
				}
			}
			ImGui::EndGroup();
		}

		void RenderProps()
		{
			for (auto& t : props.items)
			{
				auto& item = t.second;
				if (DrawVariation(std::format("{} [0,{}]##3", TR(item.label), item.drawable_id_max), &item.drawable_id))
				{
					Outfit::OutfitEditor::CheckBoundsDrawable(item, -1);
					FiberPool::Push([id = t.first, item, this] {
						if (item.drawable_id == -1)
							PED::CLEAR_PED_PROP(Self::GetPed().GetHandle(), id, 1);
						else
							PED::SET_PED_PROP_INDEX(Self::GetPed().GetHandle(), id, item.drawable_id, 0, TRUE, 0);
						RefreshStats();
					});
				}
			}
		}

		void RenderPropsTextures()
		{
			for (auto& t : props.items)
			{
				auto& item = t.second;
				if (DrawVariation(std::format("{} {} [0,{}]##4", TR(item.label), TR("TEX"), item.texture_id_max), &item.texture_id))
				{
					Outfit::OutfitEditor::CheckBoundsTexture(item, -1);
					FiberPool::Push([id = t.first, item, this] {
						PED::SET_PED_PROP_INDEX(Self::GetPed().GetHandle(), id, item.drawable_id, item.texture_id, TRUE, 0);
						RefreshStats();
					});
				}
			}
		}

		void RenderOutfitList()
		{
			ImGui::BeginGroup();
			{
				// folders
				ImGui::SetNextItemWidth(-FLT_MIN);
				if (ImGui::BeginCombo("##outfitFolder", folder.empty() ? TR("Root") : folder.c_str()))
				{
					if (ImGui::Selectable(TR("Root"), folder == ""))
					{
						folder.clear();
						FiberPool::Push([this] {
							Outfit::OutfitEditor::RefreshList(folder, folders, files);
						});
					}

					for (std::string folderName : folders)
						if (ImGui::Selectable(folderName.c_str(), folder == folderName))
						{
							folder = folderName;
							FiberPool::Push([this] {
								Outfit::OutfitEditor::RefreshList(folder, folders, files);
							});
						}

					ImGui::EndCombo();
				}

				// files
				static std::string search;
				ImGui::SetNextItemWidth(-FLT_MIN);
				if (ImGui::InputTextWithHint("###outfitname", TR("Search"), &search))
					std::transform(search.begin(), search.end(), search.begin(), tolower);
				const float rows = ImGui::GetContentRegionAvail().x < 20.0f * ImGui::GetFontSize() ? 7.0f : 12.0f;
				if (ImGui::BeginListBox("##saved_outfits", ImVec2(-FLT_MIN, rows * ImGui::GetTextLineHeightWithSpacing())))
				{
					for (const auto& pair : files)
					{
						std::string pair_lower = pair;
						std::transform(pair_lower.begin(), pair_lower.end(), pair_lower.begin(), tolower);
						if (pair_lower.contains(search))
						{
							auto fileName = pair.c_str();
							if (ImGui::Selectable(fileName, file == pair, ImGuiSelectableFlags_AllowItemOverlap))
								file = pair;
						}
					}
					ImGui::EndListBox();
				}
			}
			ImGui::EndGroup();
		}

		void RenderSaveButton(bool saveToNewFolder)
		{
			if (ImGui::Button(TR("Save Outfit")))
				FiberPool::Push([saveToNewFolder, this] {
					std::string fileName = TrimString(outfitName);
					strcpy(outfitName, "");

					if (!fileName.size())
					{
						Notifications::Show("Outfit", "Filename empty!", NotificationType::Warning);
						return;
					}

					Outfit::OutfitEditor::SaveOutfit(fileName, folder);

					if (saveToNewFolder)
					{
						folder = newFolder; // set current folder to newly created folder
						strcpy(newFolder, "");
					}

					Outfit::OutfitEditor::RefreshList(folder, folders, files);
				});
		};

		void RenderOutfitListControls()
		{
			ImGui::BeginGroup();
			{
				if (ImGui::Button(TR("Refresh list")))
					FiberPool::Push([this] {
						Outfit::OutfitEditor::RefreshList(folder, folders, files);
					});
				ImGui::Spacing();
				static bool applyHair = false;
				ImGui::Checkbox(TR("Apply hair"), &applyHair);
				ImGui::Spacing();
				if (ImGui::Button(TR("Apply Selected Outfit")))
					FiberPool::Push([this] {
						Outfit::OutfitEditor::ApplyOutfitFromJson(folder, file, applyHair);
						applyHair = false; // reset everytime
						RefreshStats();
					});

				ImGui::Spacing();

				// save outfit
				ImGui::TextUnformatted(TR("Outfit Name"));
				ImGui::SetNextItemWidth(-FLT_MIN);
				ImGui::InputText("##filename", outfitName, IM_ARRAYSIZE(outfitName));

				if (folder.empty())
				{
					ImGui::TextUnformatted(TR("Folder Name"));
					ImGui::SetNextItemWidth(-FLT_MIN);
					ImGui::InputText("##foldername", newFolder, IM_ARRAYSIZE(newFolder));
					RenderSaveButton(true);
				}
				else
					RenderSaveButton(false);
			}
			ImGui::EndGroup();
		}
	};

	std::shared_ptr<Category> CreateOutfitsMenu()
	{
		static OutfitEditorMenu editor{};
		auto category = std::make_shared<Category>("Outfit Editor");

		category->AddItem(std::make_shared<ImGuiItem>([] {
			if (ImGui::Button(TR("Refresh Stats")))
				FiberPool::Push([] {
					editor.RefreshStats();
				});
			const auto& style = ImGui::GetStyle();
			const float available = ImGui::GetContentRegionAvail().x;
			if (ImGui::GetItemRectSize().x + style.ItemSpacing.x + ImGui::CalcTextSize(TR("Randomize Outfit")).x + 2.0f * style.FramePadding.x <= available)
				ImGui::SameLine();
			if (ImGui::Button(TR("Randomize Outfit")))
				FiberPool::Push([] {
					Self::GetPed().RandomizeOutfit2();
				});

			const bool columns = available >= 54.0f * ImGui::GetFontSize()
			    && ImGui::BeginTable("##outfitVariations", 3, ImGuiTableFlags_SizingStretchSame);
			if (columns)
				ImGui::TableNextColumn();
			editor.RenderComponents();
			if (columns)
				ImGui::TableNextColumn();
			editor.RenderComponentsTextures();
			if (columns)
				ImGui::TableNextColumn();
			ImGui::BeginGroup();
			{
				editor.RenderProps();
				ImGui::Spacing();
				editor.RenderPropsTextures();
			}
			ImGui::EndGroup();
			if (columns)
				ImGui::EndTable();

			ImGui::Spacing();

			const bool split = available >= 32.0f * ImGui::GetFontSize()
			    && ImGui::BeginTable("##outfitFiles", 2, ImGuiTableFlags_SizingStretchSame);
			if (split)
				ImGui::TableNextColumn();
			editor.RenderOutfitList();
			if (split)
				ImGui::TableNextColumn();
			editor.RenderOutfitListControls();
			if (split)
				ImGui::EndTable();
		}));

		return category;
	}
}
