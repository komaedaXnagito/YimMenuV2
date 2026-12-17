#include "MobileMechanicMenu.hpp"

#include "core/backend/FiberPool.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/Commands.hpp"
#include "core/frontend/Notifications.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "game/backend/PersonalVehicles.hpp"
#include "game/frontend/items/Items.hpp"
#include "game/pointers/Pointers.hpp"

#include <algorithm>
#include <cctype>
#include <string>

namespace YimMenu::Submenus
{
	static std::string ToLowerCopyMech(std::string_view input)
	{
		std::string out;
		out.reserve(input.size());
		for (unsigned char ch : input)
			out.push_back(static_cast<char>(std::tolower(ch)));
		return out;
	}

	static void RenderMobileGarageDelivery()
	{
		const bool zh = Localization::IsChinese();

		if (!*Pointers.IsSessionStarted)
		{
			ImGui::TextDisabled("%s", zh ? "请先进入 GTA 在线模式以读取你的个人车库列表。" : "Join GTA Online to view and deliver vehicles from your personal garages.");
			return;
		}

		PersonalVehicles::Update();

		static char search[64]{};
		static std::string selectedGarage{};

		ImGui::SetNextItemWidth(220.0f);
		ImGui::InputTextWithHint("##mech_search", zh ? "搜索个人载具名称/车牌..." : "Search vehicle or plate...", search, sizeof(search));

		ImGui::SameLine();
		ImGui::SetNextItemWidth(200.0f);
		const char* garagePreview = selectedGarage.empty() ? (zh ? "全部车库" : "All Garages") : selectedGarage.c_str();
		if (ImGui::BeginCombo("##mech_garage", garagePreview))
		{
			if (ImGui::Selectable(zh ? "全部车库" : "All Garages", selectedGarage.empty()))
				selectedGarage.clear();

			for (const auto& garage : PersonalVehicles::GetGarages())
			{
				if (ImGui::Selectable(garage.c_str(), garage == selectedGarage))
					selectedGarage = garage;
			}
			ImGui::EndCombo();
		}

		ImGui::Spacing();
		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
		ImGui::TextUnformatted(zh ? "单击任意个人载具：自动修复损毁/扣押状态、清除冷却并立即送至身边。" : "Click any vehicle to auto-repair, bypass cooldown, and deliver immediately.");
		ImGui::PopStyleColor();
		ImGui::Spacing();

		const auto& vehicles = PersonalVehicles::GetPersonalVehicles();
		const int visibleRows = std::clamp(static_cast<int>(vehicles.size()), 6, 16);
		const float listHeight = visibleRows * ImGui::GetTextLineHeightWithSpacing() + 8.0f;
		const float listWidth = std::max(300.0f, ImGui::GetContentRegionAvail().x - 14.0f);

		if (ImGui::BeginListBox("##mech_pv_list", ImVec2(listWidth, listHeight)))
		{
			if (vehicles.empty())
			{
				ImGui::TextDisabled("%s", zh ? "个人载具数据加载中..." : "Personal vehicle stats not loaded yet.");
			}
			else
			{
				const std::string lowerQuery = ToLowerCopyMech(search);
				int shown = 0;

				for (const auto& [label, personalVeh] : vehicles)
				{
					if (!personalVeh)
						continue;

					const bool matchesGarage = selectedGarage.empty() || personalVeh->GetGarage() == selectedGarage;
					const bool matchesSearch = lowerQuery.empty()
					    || ToLowerCopyMech(label).find(lowerQuery) != std::string::npos
					    || ToLowerCopyMech(personalVeh->GetGarage()).find(lowerQuery) != std::string::npos;

					if (!matchesGarage || !matchesSearch)
						continue;

					const int vehId = personalVeh->GetId();
					std::string display = label;
					if (auto pos = display.find("##"); pos != std::string::npos)
						display = display.substr(0, pos);
					if (!personalVeh->GetGarage().empty())
						display += "  [" + personalVeh->GetGarage() + "]";

					ImGui::PushID(vehId);
					if (ImGui::Selectable(display.c_str()))
					{
						const bool deliverInside = [] {
							if (auto* cmd = Commands::GetCommand<BoolCommand>("mechanicdeliverinside"_J))
								return cmd->GetState();
							return true;
						}();
						const bool zhCopy = zh;
						std::string vehDisplayCopy = display;

						FiberPool::Push([vehId, deliverInside, zhCopy, vehDisplayCopy = std::move(vehDisplayCopy)] {
							for (const auto& [k, pv] : PersonalVehicles::GetPersonalVehicles())
							{
								if (pv && pv->GetId() == vehId)
								{
									if (pv->Request(deliverInside))
									{
										Notifications::Show(
										    zhCopy ? "随身技工" : "Mobile Mechanic",
										    zhCopy ? ("已无冷却送达：" + vehDisplayCopy) : ("Delivered: " + vehDisplayCopy),
										    NotificationType::Success,
										    3000);
									}
									else
									{
										Notifications::Show(
										    zhCopy ? "随身技工" : "Mobile Mechanic",
										    zhCopy ? "送达失败，请稍后重试。" : "Failed to deliver personal vehicle.",
										    NotificationType::Error);
									}
									break;
								}
							}
						});
					}
					ImGui::PopID();
					++shown;
				}

				if (shown == 0)
					ImGui::TextDisabled("%s", zh ? "没有匹配的个人载具。" : "No matching personal vehicles.");
			}

			ImGui::EndListBox();
		}
	}

	std::shared_ptr<Category> BuildMobileMechanicMenu()
	{
		auto menu = std::make_shared<Category>("Mechanic");

		auto quickGroup = std::make_shared<Group>("Quick Delivery", 2);
		quickGroup->AddItem(std::make_shared<CommandItem>("instantdeliverpv"_J));
		quickGroup->AddItem(std::make_shared<CommandItem>("callmechanic"_J));
		quickGroup->AddItem(std::make_shared<CommandItem>("fixallvehicles"_J));
		quickGroup->AddItem(std::make_shared<CommandItem>("despawnpv"_J));
		quickGroup->AddItem(std::make_shared<BoolCommandItem>("mechanicdeliverinside"_J));

		auto garageGroup = std::make_shared<Group>("Personal Garages");
		garageGroup->AddItem(std::make_shared<ImGuiItem>([] {
			RenderMobileGarageDelivery();
		}));

		menu->AddItem(std::move(quickGroup));
		menu->AddItem(std::move(garageGroup));

		return menu;
	}
}
