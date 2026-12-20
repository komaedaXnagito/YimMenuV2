#pragma once

#include "core/backend/FiberPool.hpp"
#include "core/frontend/Notifications.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/manager/styles/Compact/Compact.hpp"
#include "core/settings/IStateSerializer.hpp"
#include "game/gta/Natives.hpp"
#include "game/gta/data/Weapons.hpp"

#include <algorithm>
#include <format>
#include <limits>
#include <mutex>
#include <span>
#include <string>
#include <vector>

namespace YimMenu::Submenus
{
	struct WeaponDisplay
	{
		std::string name;
		std::string desc;
		joaat_t hash;
	};

	class WeaponPresets final : public IStateSerializer
	{
		struct Preset
		{
			std::string Name;
			std::vector<joaat_t> Weapons;
		};

		enum class Edit
		{
			None,
			Create,
			Rename,
			Delete
		};

		std::mutex m_Mutex;
		std::vector<Preset> m_Lists;
		std::size_t m_Active = 0;
		Edit m_Edit = Edit::None;
		char m_Name[96]{};
		bool m_Pending = false;

		static bool KnownWeapon(joaat_t hash)
		{
			return hash != "WEAPON_UNARMED"_J && std::ranges::find(g_WeaponHashes, hash) != g_WeaponHashes.end();
		}

		bool ValidName(const std::string& name) const
		{
			return !name.empty() && name.size() < sizeof(m_Name) && name.find("##") == std::string::npos
			    && std::ranges::none_of(name, [](unsigned char c) { return c < ' '; })
			    && std::ranges::find(m_Lists, name, &Preset::Name) == m_Lists.end();
		}

		static std::string Trim(std::string name)
		{
			name.erase(0, name.find_first_not_of(" \t"));
			if (!name.empty())
				name.erase(name.find_last_not_of(" \t") + 1);
			return name;
		}

		static bool NextButton(const char* label)
		{
			const auto& style = ImGui::GetStyle();
			const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
			const float width = ImGui::CalcTextSize(label).x + 2.f * style.FramePadding.x;
			if (ImGui::GetItemRectMax().x + style.ItemSpacing.x + width <= right)
				ImGui::SameLine();
			return ImGui::Button(label);
		}

		// Resolve the local ped and check live inventory on the script fiber.
		// A saved identifier never confers ownership or grants an attachment.
		static const char* CheckWeapon(joaat_t& hash)
		{
			const auto ped = PLAYER::PLAYER_PED_ID();
			if (!ped || !ENTITY::DOES_ENTITY_EXIST(ped) || PED::IS_PED_DEAD_OR_DYING(ped, true)
			    || !PLAYER::IS_PLAYER_CONTROL_ON(PLAYER::PLAYER_ID()))
				return "Weapon selection is unavailable right now.";

			const bool equip = hash != 0;
			if (!equip && (!WEAPON::GET_CURRENT_PED_WEAPON(ped, &hash, true) || hash == "WEAPON_UNARMED"_J))
				return "Equip a weapon before adding it.";
			if (!KnownWeapon(hash) || !WEAPON::IS_WEAPON_VALID(hash) || !WEAPON::HAS_PED_GOT_WEAPON(ped, hash, false))
				return "This weapon is unavailable to your character.";
			if (equip)
				WEAPON::SET_CURRENT_PED_WEAPON(ped, hash, false);
			return nullptr;
		}

		void QueueWeapon(joaat_t selection = 0)
		{
			m_Pending = true;
			FiberPool::Push([this, selection, list = m_Lists[m_Active].Name] {
				auto hash = selection;
				const char* error = CheckWeapon(hash);
				{
					std::lock_guard lock(m_Mutex);
					m_Pending = false;
					if (!error && !selection && m_Active < m_Lists.size() && m_Lists[m_Active].Name == list)
					{
						auto& weapons = m_Lists[m_Active].Weapons;
						if (std::ranges::find(weapons, hash) != weapons.end())
							error = "This weapon is already on the list.";
						else
						{
							weapons.push_back(hash);
							MarkStateDirty();
						}
					}
				}
				if (error)
					Notifications::Show("Weapon shortcuts", error, NotificationType::Warning);
			});
		}

		void DrawEditor()
		{
			if (m_Edit == Edit::Delete)
			{
				ImGui::TextWrapped("%s", TR("Delete this local list? Your weapons will stay in inventory."));
				if (ImGui::Button(TR("Delete")))
				{
					m_Lists.erase(m_Lists.begin() + m_Active);
					if (m_Active && m_Active == m_Lists.size())
						--m_Active;
					m_Edit = Edit::None;
					MarkStateDirty();
					return;
				}
			}
			else
			{
				ImGui::SetNextItemWidth(-1.f);
				ImGui::InputTextWithHint("##name", TR("Shortcut list name"), m_Name, sizeof(m_Name));
				const auto name = Trim(m_Name);
				const bool valid = ValidName(name);
				if (!valid && !name.empty() && !(m_Edit == Edit::Rename && name == m_Lists[m_Active].Name))
					ImGui::TextWrapped("%s", TR("Choose a unique name without consecutive hash signs."));
				ImGui::BeginDisabled(!valid);
				if (ImGui::Button(TR("Save")))
				{
					if (m_Edit == Edit::Rename)
						m_Lists[m_Active].Name = name;
					else
					{
						m_Lists.push_back({name, {}});
						m_Active = m_Lists.size() - 1;
					}
					m_Name[0] = '\0';
					m_Edit = Edit::None;
					MarkStateDirty();
				}
				ImGui::EndDisabled();
			}

			if (!m_Lists.empty() && m_Edit != Edit::None)
			{
				if (NextButton(TR("Close")))
				{
					m_Edit = Edit::None;
					m_Name[0] = '\0';
				}
			}
		}

		void DrawList(std::span<const WeaponDisplay> labels)
		{
			ImGui::SetNextItemWidth(-1.f);
			if (ImGui::BeginCombo("##lists", m_Lists[m_Active].Name.c_str()))
			{
				for (std::size_t i = 0; i < m_Lists.size(); ++i)
				{
					if (ImGui::Selectable(m_Lists[i].Name.c_str(), i == m_Active))
					{
						m_Active = i;
						MarkStateDirty();
					}
					if (i == m_Active)
						ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}

			if (ImGui::Button(TR("New")))
				m_Edit = Edit::Create;
			if (NextButton(TR("Rename list")))
			{
				m_Edit = Edit::Rename;
				m_Lists[m_Active].Name.copy(m_Name, sizeof(m_Name) - 1);
				m_Name[m_Lists[m_Active].Name.size()] = '\0';
			}
			if (NextButton(TR("Delete")))
				m_Edit = Edit::Delete;

			if (ImGui::Button(TR("Add equipped weapon"), {-1.f, 0.f}))
				QueueWeapon();

			auto& weapons = m_Lists[m_Active].Weapons;
			for (const auto hash : weapons)
			{
				const auto it = std::ranges::find(labels, hash, &WeaponDisplay::hash);
				const auto label = it != labels.end() && !it->name.empty() ? it->name : std::format("0x{:08X}", hash);
				ImGui::PushID(static_cast<int>(hash));
				const bool remove = ImGui::SmallButton(TR("Remove"));
				ImGui::SameLine();
				if (Compact::active ? Compact::Row(label.c_str()) : ImGui::Selectable(label.c_str()))
					QueueWeapon(hash);
				ImGui::PopID();
				if (remove)
				{
					std::erase(weapons, hash);
					MarkStateDirty();
					break;
				}
			}
		}

	public:
		WeaponPresets() : IStateSerializer("weapon_shortcuts")
		{
		}

		void Draw(std::span<const WeaponDisplay> labels)
		{
			std::lock_guard lock(m_Mutex);
			ImGui::PushID("WeaponPresets");
			ImGui::TextWrapped("%s", TR("Local lists. Select a weapon you own to equip it. Attachments and tints stay unchanged."));
			ImGui::BeginDisabled(m_Pending);
			if (m_Lists.empty())
				m_Edit = Edit::Create;
			if (m_Edit != Edit::None)
			{
				if (m_Edit != Edit::Create)
					ImGui::TextWrapped("%s", m_Lists[m_Active].Name.c_str());
				DrawEditor();
			}
			else
				DrawList(labels);
			ImGui::EndDisabled();
			ImGui::PopID();
		}

		void SaveStateImpl(nlohmann::json& state) override
		{
			std::lock_guard lock(m_Mutex);
			state["active"] = m_Lists.empty() ? std::string{} : m_Lists[m_Active].Name;
			auto& lists = state["lists"] = nlohmann::json::array();
			for (const auto& list : m_Lists)
				lists.push_back({{"name", list.Name}, {"weapons", list.Weapons}});
		}

		void LoadStateImpl(nlohmann::json& state) override
		{
			std::lock_guard lock(m_Mutex);
			m_Lists.clear();
			m_Active = 0;
			m_Edit = Edit::None;
			m_Name[0] = '\0';
			const auto lists = state.find("lists");
			if (lists == state.end() || !lists->is_array())
				return;
			for (const auto& item : *lists)
			{
				const auto name = item.find("name");
				const auto weapons = item.find("weapons");
				if (name == item.end() || !name->is_string() || weapons == item.end() || !weapons->is_array())
					continue;
				Preset list{Trim(name->get<std::string>()), {}};
				if (!ValidName(list.Name))
					continue;
				for (const auto& id : *weapons)
				{
					if (!id.is_number_unsigned() || id > std::numeric_limits<joaat_t>::max())
						continue;
					const auto hash = id.get<joaat_t>();
					if (KnownWeapon(hash) && std::ranges::find(list.Weapons, hash) == list.Weapons.end())
						list.Weapons.push_back(hash);
				}
				m_Lists.push_back(std::move(list));
			}
			if (const auto active = state.find("active"); active != state.end() && active->is_string())
			{
				const auto it = std::ranges::find(m_Lists, active->get<std::string>(), &Preset::Name);
				if (it != m_Lists.end())
					m_Active = it - m_Lists.begin();
			}
		}
	};

	inline WeaponPresets g_WeaponPresets;
}
