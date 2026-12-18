#include "Players.hpp"

#include "Player/Info.hpp"
#include "Player/Toxic.hpp"
#include "Player/Troll.hpp"
#include "Player/Kick.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/widgets/imgui_colors.h"
#include "game/backend/PlayerData.hpp"
#include "game/backend/Players.hpp"
#include "game/frontend/items/Items.hpp"

#include <algorithm>
#include <cfloat>
#include <format>

namespace YimMenu::Submenus
{
	struct Tag
	{
		std::string Label;
		ImVec4 Color;
		float Width;

		Tag(const char* name, ImVec4 color) :
		    Label(std::format("[{}]", TR(name))),
		    Color(color),
		    Width(ImGui::CalcTextSize(Label.c_str()).x)
		{
		}
	};

	static std::vector<Tag> GetPlayerTags(YimMenu::Player player)
	{
		std::vector<Tag> tags;

		if (player.IsHost())
			tags.push_back({"HOST", ImGui::Colors::DeepSkyBlue});

		if (player.IsModder())
			tags.push_back({"MOD", ImGui::Colors::DeepPink});

		if (player.GetPed() && player.GetPed().IsInvincible())
			tags.push_back({"GOD", ImGui::Colors::Crimson});

		if (player.GetPed() && !player.GetPed().IsVisible() && false) // doesn't really seem to work on GTA
			tags.push_back({"INVIS", ImGui::Colors::MediumPurple});

		return tags;
	}

	struct PlayerRow
	{
		uint8_t Id;
		Player Handle;
		std::string Name;
		std::vector<Tag> Tags;
		float NameWidth = ImGui::CalcTextSize(Name.c_str()).x;
	};

	static void DrawPlayerRows(const std::vector<PlayerRow>& rows)
	{
		BoolCommandItem("spectate"_J).Draw();
		const float available = ImGui::GetContentRegionAvail().x;
		for (const auto& row : rows)
		{
			ImGui::PushID(row.Id);
			if (ImGui::Selectable(row.Name.c_str(), YimMenu::Players::GetSelected() == row.Handle))
				YimMenu::Players::SetSelected(row.Id);
			ImGui::PopID();

			float used = row.NameWidth;
			float gap = ImGui::GetStyle().ItemSpacing.x;
			for (const auto& tag : row.Tags)
			{
				if (used + gap + tag.Width <= available)
				{
					ImGui::SameLine(0.0f, gap);
					used += gap;
				}
				else
				{
					used = 0.0f;
				}
				ImGui::TextColored(tag.Color, "%s", tag.Label.c_str());
				used += tag.Width;
				gap = 1.0f;
			}
		}
	}

	static void DrawPlayerList()
	{
		const auto& style = ImGui::GetStyle();
		// Reserve the switch and its translated label at the current font size.
		const float switchWidth = std::max(36.0f, 2.0f * ImGui::GetFrameHeight());
		float required = switchWidth + style.ItemInnerSpacing.x + ImGui::CalcTextSize(TR("Spectate")).x;
		float preferred = required;
		const auto& players = YimMenu::Players::GetPlayers();
		std::vector<PlayerRow> rows;
		rows.reserve(players.size());
		for (auto [id, player] : players)
		{
			const auto& row = rows.emplace_back(id, player, player.GetName(), GetPlayerTags(player));
			required = std::max(required, row.NameWidth);
			float width = row.NameWidth;
			float gap = style.ItemSpacing.x;
			for (const auto& tag : row.Tags)
			{
				width += gap + tag.Width;
				gap = 1.0f;
			}
			preferred = std::max(preferred, width);
		}
		std::ranges::sort(rows, {}, &PlayerRow::Name);

		const auto pos = ImGui::GetWindowPos();
		const auto size = ImGui::GetWindowSize();
		const auto* viewport = ImGui::GetMainViewport();
		const float x = pos.x + size.x + std::max(15.0f, style.WindowPadding.x + style.WindowBorderSize);
		const float room = viewport->WorkPos.x + viewport->WorkSize.x - x;
		const float padding = 2.0f * (style.WindowPadding.x + style.WindowBorderSize) + style.ScrollbarSize;
		if (room >= required + padding)
		{
			const float width = std::min(room, std::max(215.0f, preferred + padding));
			ImGui::SetNextWindowPos(ImVec2(x, pos.y));
			ImGui::SetNextWindowSize(ImVec2(width, size.y));
			constexpr auto flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove
			    | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar;
			if (ImGui::Begin("Player List", nullptr, flags))
				DrawPlayerRows(rows);
			ImGui::End();
		}
		else
		{
			// Keep the list in the options area when the main window is near the right edge.
			const float maxHeight = std::max(2.0f * ImGui::GetFrameHeightWithSpacing(), size.y * 0.4f);
			ImGui::SetNextWindowSizeConstraints(ImVec2(0, 0), ImVec2(FLT_MAX, maxHeight));
			if (ImGui::BeginChild("##PlayerList", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_HorizontalScrollbar))
				DrawPlayerRows(rows);
			ImGui::EndChild();
		}
	}

	Players::Players() :
		#define ICON_FA_USERS "\xef\x83\x80"
	    Submenu::Submenu("Players", ICON_FA_USERS)
	{
		AddCategory(std::move(BuildInfoMenu()));
		AddCategory(std::move(BuildTrollMenu()));
		AddCategory(std::move(BuildToxicMenu()));
		AddCategory(std::move(BuildKickMenu()));

		for (auto& category : m_Categories)
			category->PrependItem(std::make_shared<ImGuiItem>([] {
				DrawPlayerList();
			}));
	}
}
