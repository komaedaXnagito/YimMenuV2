#include "core/backend/FiberPool.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/ColorCommand.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/FloatCommand.hpp"
#include "core/commands/HotkeySystem.hpp"
#include "core/commands/IntCommand.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/commands/StringCommand.hpp"
#include "core/frontend/manager/Favorites.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "core/frontend/widgets/toggle/imgui_toggle.hpp"
#include "core/frontend/widgets/toggle/imgui_toggle_palette.hpp"
#include "game/backend/Players.hpp"
#include "game/commands/PlayerCommand.hpp"
#include "game/frontend/Menu.hpp"
#include "game/frontend/submenus/Settings/GUISettings.hpp"

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cstdio>
#include <cstring>
#include <format>
#include <string>
#include <vector>

namespace YimMenu
{
	namespace
	{
		constexpr const char* kIconSearch = "\xef\x80\x82";
		constexpr const char* kIconStar = "\xef\x80\x85";
		constexpr const char* kIconTimes = "\xef\x80\x8d";
		constexpr const char* kIconChevronLeft = "\xef\x81\x93";
		constexpr const char* kIconChevronRight = "\xef\x81\x94";
		constexpr const char* kIconBolt = "\xef\x83\xa7";
		constexpr const char* kIconPuzzle = "\xef\x84\xae";

		enum class SleekViewMode
		{
			Submenu,
			ActiveFeatures,
			Favorites
		};

		struct SleekPalette
		{
			ImVec4 windowBg;
			ImVec4 sidebarBg;
			ImVec4 headerBg;
			ImVec4 cardBg;
			ImVec4 cardHoverBg;
			ImVec4 accent;
			ImVec4 accentSoft;
			ImVec4 accentHover;
			ImVec4 border;
			ImVec4 text;
			ImVec4 textMuted;
			ImVec4 starActive;
		};

		ImVec4 ScaleRgb(const ImVec4& c, float factor, float alphaOverride = -1.0f)
		{
			return ImVec4(
			    std::clamp(c.x * factor, 0.0f, 1.0f),
			    std::clamp(c.y * factor, 0.0f, 1.0f),
			    std::clamp(c.z * factor, 0.0f, 1.0f),
			    alphaOverride >= 0.0f ? alphaOverride : c.w);
		}

		ImVec4 WithAlpha(const ImVec4& c, float alpha)
		{
			return ImVec4(c.x, c.y, c.z, alpha);
		}

		SleekPalette BuildSleekPalette()
		{
			const auto& style = ImGui::GetStyle();
			const ImVec4 windowBg = style.Colors[ImGuiCol_WindowBg];
			const ImVec4 childBg = style.Colors[ImGuiCol_ChildBg];
			const ImVec4 accent = style.Colors[ImGuiCol_SliderGrab];
			const ImVec4 border = style.Colors[ImGuiCol_Border];
			const ImVec4 text = style.Colors[ImGuiCol_Text];
			const ImVec4 textMuted = style.Colors[ImGuiCol_TextDisabled];

			SleekPalette p{};
			p.windowBg = windowBg;
			p.sidebarBg = ScaleRgb(windowBg, 0.82f, std::max(windowBg.w, 0.96f));
			p.headerBg = ScaleRgb(childBg, 0.92f, 1.0f);
			p.cardBg = childBg;
			p.cardHoverBg = ScaleRgb(childBg, 1.20f, 1.0f);
			p.accent = accent;
			p.accentSoft = WithAlpha(accent, 0.20f);
			p.accentHover = WithAlpha(accent, 0.30f);
			p.border = WithAlpha(border, std::clamp(border.w, 0.28f, 0.70f));
			p.text = text;
			p.textMuted = textMuted;
			p.starActive = ImVec4(0.98f, 0.76f, 0.22f, 1.0f);
			return p;
		}

		std::string ToLowerCopy(std::string_view input)
		{
			std::string out;
			out.reserve(input.size());
			for (unsigned char ch : input)
				out.push_back(static_cast<char>(std::tolower(ch)));
			return out;
		}

		bool IsSearchableCommand(Command* cmd)
		{
			if (!cmd)
				return false;
			const auto& name = cmd->GetName();
			const auto& label = cmd->GetLabel();
			if (name.empty() || label.empty())
				return false;
			if (name[0] == '$')
				return false;
			if (name.starts_with("ColorCommand."))
				return false;
			// Filter internal ImGui style tweak FloatCommands registered dynamically by GUISettings
			if (cmd->GetDescription().starts_with("Adjust ") && name == label)
				return false;
			return true;
		}

		std::string FormatHotkeyShort(joaat_t hash)
		{
			auto it = g_HotkeySystem.m_CommandHotkeys.find(hash);
			if (it == g_HotkeySystem.m_CommandHotkeys.end() || it->second.m_Chain.empty())
				return {};

			std::string result;
			for (size_t i = 0; i < it->second.m_Chain.size(); ++i)
			{
				if (i > 0)
					result += "+";
				result += g_HotkeySystem.GetHotkeyLabel(it->second.m_Chain[i]);
			}
			return result;
		}

		bool DrawSleekToggle(const char* label, bool* value, const SleekPalette& palette)
		{
			static ImGuiTogglePalette onPalette{};
			static ImGuiTogglePalette offPalette{};

			onPalette.Knob = ImVec4(0.97f, 0.98f, 1.00f, 1.0f);
			onPalette.KnobHover = ImVec4(1.00f, 1.00f, 1.00f, 1.0f);
			onPalette.Frame = palette.accent;
			onPalette.FrameHover = ScaleRgb(palette.accent, 1.12f, 1.0f);

			offPalette.Knob = ImVec4(0.75f, 0.78f, 0.84f, 1.0f);
			offPalette.KnobHover = ImVec4(0.92f, 0.94f, 0.98f, 1.0f);
			offPalette.Frame = ImGui::GetStyle().Colors[ImGuiCol_FrameBg];
			offPalette.FrameHover = ImGui::GetStyle().Colors[ImGuiCol_FrameBgHovered];

			ImGuiToggleConfig cfg{};
			cfg.Flags = ImGuiToggleFlags_Animated;
			cfg.AnimationDuration = 0.12f;
			cfg.FrameRounding = 1.0f;
			cfg.KnobRounding = 1.0f;
			const float toggleHeight = std::max(18.0f, ImGui::GetTextLineHeight());
			cfg.Size = ImVec2(toggleHeight * 1.9f, toggleHeight);
			cfg.On.KnobInset = 2.0f;
			cfg.Off.KnobInset = 2.0f;
			cfg.On.Palette = &onPalette;
			cfg.Off.Palette = &offPalette;

			return ImGui::Toggle(label, value, cfg);
		}

		void DrawFontAwesomeIcon(ImDrawList* drawList, const char* icon, const ImVec2& center, float size, ImU32 color)
		{
			ImFont* iconFont = Menu::Font::g_AwesomeFont;
			if (!iconFont || !icon || icon[0] == '\0')
				return;

			ImVec2 textSize = iconFont->CalcTextSizeA(size, FLT_MAX, 0.0f, icon);
			ImVec2 pos(center.x - textSize.x * 0.5f, center.y - textSize.y * 0.5f);
			drawList->AddText(iconFont, size, pos, color, icon);
		}

		bool DrawSidebarNavItem(
		    const char* id,
		    const char* icon,
		    const char* label,
		    bool active,
		    bool collapsed,
		    int badgeCount,
		    bool highlightBadge,
		    const SleekPalette& palette)
		{
			ImDrawList* dl = ImGui::GetWindowDrawList();
			const float availW = ImGui::GetContentRegionAvail().x;
			const float height = std::max(36.0f, ImGui::GetTextLineHeight() + 14.0f);
			const ImVec2 pos = ImGui::GetCursorScreenPos();
			const ImVec2 size(availW, height);

			ImGui::PushID(id);
			bool clicked = ImGui::InvisibleButton("##nav_btn", size);
			bool hovered = ImGui::IsItemHovered();
			ImGui::PopID();

			const ImVec2 maxPos(pos.x + size.x, pos.y + size.y);
			const float rounding = 7.0f;

			if (active)
			{
				dl->AddRectFilled(pos, maxPos, ImGui::GetColorU32(palette.accentSoft), rounding);
				dl->AddRect(pos, maxPos, ImGui::GetColorU32(WithAlpha(palette.accent, 0.45f)), rounding, 0, 1.0f);
				// Left vertical accent indicator bar
				dl->AddRectFilled(
				    ImVec2(pos.x + 2.0f, pos.y + 7.0f),
				    ImVec2(pos.x + 5.5f, maxPos.y - 7.0f),
				    ImGui::GetColorU32(palette.accent),
				    2.0f);
			}
			else if (hovered)
			{
				dl->AddRectFilled(pos, maxPos, ImGui::GetColorU32(WithAlpha(palette.cardHoverBg, 0.75f)), rounding);
			}

			const ImU32 iconCol = ImGui::GetColorU32(active ? palette.accent : (hovered ? palette.text : palette.textMuted));
			const ImU32 textCol = ImGui::GetColorU32(active ? palette.text : (hovered ? palette.text : WithAlpha(palette.text, 0.80f)));

			const char* resolvedIcon = (icon && icon[0] != '\0') ? icon : kIconPuzzle;
			if (collapsed)
			{
				DrawFontAwesomeIcon(dl, resolvedIcon, ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f), std::min(30.0f, height * 0.45f), iconCol);
				if (badgeCount > 0)
				{
					const ImVec2 dotCenter(maxPos.x - 9.0f, pos.y + 9.0f);
					dl->AddCircleFilled(dotCenter, 4.0f, ImGui::GetColorU32(highlightBadge ? palette.accent : palette.starActive));
				}
				if (hovered)
				{
					if (badgeCount > 0)
						ImGui::SetTooltip("%s (%d)", label, badgeCount);
					else
						ImGui::SetTooltip("%s", label);
				}
			}
			else
			{
				DrawFontAwesomeIcon(dl, resolvedIcon, ImVec2(pos.x + 22.0f, pos.y + size.y * 0.5f), std::min(26.0f, height * 0.42f), iconCol);

				ImVec2 labelSize = ImGui::CalcTextSize(label);
				ImVec2 labelPos(pos.x + 40.0f, pos.y + (size.y - labelSize.y) * 0.5f);
				float labelEnd = maxPos.x - 6.0f;

				if (badgeCount > 0)
				{
					char badgeBuf[16];
					std::snprintf(badgeBuf, sizeof(badgeBuf), "%d", badgeCount);
					ImVec2 badgeTextSize = ImGui::CalcTextSize(badgeBuf);
					float pillW = std::max(badgeTextSize.x + 12.0f, 22.0f);
					float pillH = badgeTextSize.y + 4.0f;
					ImVec2 pillMin(maxPos.x - pillW - 8.0f, pos.y + (size.y - pillH) * 0.5f);
					labelEnd = pillMin.x - 6.0f;
					ImVec2 pillMax(pillMin.x + pillW, pillMin.y + pillH);
					ImU32 pillBg = ImGui::GetColorU32(highlightBadge ? WithAlpha(palette.accent, 0.28f) : WithAlpha(palette.border, 0.45f));
					ImU32 pillText = ImGui::GetColorU32(highlightBadge ? palette.text : palette.textMuted);
					dl->AddRectFilled(pillMin, pillMax, pillBg, pillH * 0.5f);
					dl->AddText(
					    ImVec2(pillMin.x + (pillW - badgeTextSize.x) * 0.5f, pillMin.y + (pillH - badgeTextSize.y) * 0.5f),
					    pillText,
					    badgeBuf);
				}
				dl->PushClipRect(pos, ImVec2(labelEnd, maxPos.y), true);
				dl->AddText(labelPos, textCol, label);
				dl->PopClipRect();
				if (hovered && labelPos.x + labelSize.x > labelEnd)
					ImGui::SetTooltip("%s", label);
			}

			return clicked;
		}

		void DrawCommandCard(Command* cmd, const SleekPalette& palette, bool showTypeBadge = true)
		{
			if (!cmd)
				return;

			ImDrawList* dl = ImGui::GetWindowDrawList();
			const float availW = ImGui::GetContentRegionAvail().x;
			const float scale = std::max(1.0f, ImGui::GetFontSize() / Menu::Font::g_DefaultFontSize);
			const ImVec2 cardMin = ImGui::GetCursorScreenPos();
			const float padX = 12.0f;
			const float padY = 9.0f;

			ImGui::PushID(cmd);
			dl->ChannelsSplit(2);
			dl->ChannelsSetCurrent(1);

			ImGui::SetCursorScreenPos(ImVec2(cardMin.x + padX, cardMin.y + padY));

			const auto& rawLabel = cmd->GetLabel();
			const std::string label = Localization::TrWithId(rawLabel, cmd->GetName());
			const auto& rawDesc = cmd->GetDescription();
			const char* desc = rawDesc.empty() ? "" : TR(rawDesc);
			const bool isFav = Favorites::IsFavorite(cmd->GetHash());
			const std::string hotkeyStr = FormatHotkeyShort(cmd->GetHash());

			const float starBtnSize = std::max(24.0f, ImGui::GetFrameHeight());
			const float rightControlsW = starBtnSize + 10.0f + (hotkeyStr.empty() ? 0.0f : (ImGui::CalcTextSize(hotkeyStr.c_str()).x + 20.0f));
			const float leftAreaW = std::max(140.0f, availW - padX * 2.0f - rightControlsW);

			// Top interactive row
			ImGui::BeginGroup();
			if (auto* boolCmd = dynamic_cast<BoolCommand*>(cmd))
			{
				bool state = boolCmd->GetState();
				if (DrawSleekToggle(label.c_str(), &state, palette))
					boolCmd->SetState(state);
			}
			else if (auto* playerCmd = dynamic_cast<PlayerCommand*>(cmd))
			{
				bool hasTarget = Players::GetSelected().IsValid();
				ImGui::BeginDisabled(!hasTarget);
				if (ImGui::Button(label.c_str()))
				{
					FiberPool::Push([playerCmd] {
						if (Players::GetSelected().IsValid())
							playerCmd->Call(Players::GetSelected());
					});
				}
				ImGui::EndDisabled();
				if (showTypeBadge)
				{
					ImGui::SameLine();
					ImGui::PushStyleColor(ImGuiCol_Text, palette.textMuted);
					if (hasTarget)
						ImGui::Text("[%s: %s]", TR("Players"), Players::GetSelected().GetName());
					else
						ImGui::Text("%s", TR("[Select a player]"));
					ImGui::PopStyleColor();
				}
			}
			else if (auto* intCmd = dynamic_cast<IntCommand*>(cmd))
			{
				int value = intCmd->GetState();
				ImGui::SetNextItemWidth(std::min(190.0f * scale, leftAreaW * 0.55f));
				if (intCmd->GetMinimum().has_value() && intCmd->GetMaximum().has_value())
				{
					if (ImGui::SliderInt(label.c_str(), &value, intCmd->GetMinimum().value(), intCmd->GetMaximum().value()))
						intCmd->SetState(value);
				}
				else
				{
					if (ImGui::InputInt(label.c_str(), &value))
						intCmd->SetState(value);
				}
			}
			else if (auto* floatCmd = dynamic_cast<FloatCommand*>(cmd))
			{
				float value = floatCmd->GetState();
				ImGui::SetNextItemWidth(std::min(190.0f * scale, leftAreaW * 0.55f));
				if (floatCmd->GetMinimum().has_value() && floatCmd->GetMaximum().has_value())
				{
					if (ImGui::SliderFloat(label.c_str(), &value, floatCmd->GetMinimum().value(), floatCmd->GetMaximum().value(), "%.2f"))
						floatCmd->SetState(value);
				}
				else
				{
					if (ImGui::InputFloat(label.c_str(), &value))
						floatCmd->SetState(value);
				}
			}
			else if (auto* listCmd = dynamic_cast<ListCommand*>(cmd))
			{
				int currentVal = listCmd->GetState();
				const char* preview = "";
				for (const auto& entry : listCmd->GetList())
				{
					if (entry.first == currentVal)
					{
						preview = Localization::ListOption(listCmd->GetName(), entry.second);
						break;
					}
				}
				ImGui::SetNextItemWidth(std::min(210.0f * scale, leftAreaW * 0.6f));
				if (ImGui::BeginCombo(label.c_str(), preview))
				{
					for (const auto& entry : listCmd->GetList())
					{
						bool selected = (entry.first == currentVal);
						ImGui::PushID(entry.first);
						if (ImGui::Selectable(Localization::ListOption(listCmd->GetName(), entry.second), selected))
							listCmd->SetState(entry.first);
						if (selected)
							ImGui::SetItemDefaultFocus();
						ImGui::PopID();
					}
					ImGui::EndCombo();
				}
			}
			else if (auto* strCmd = dynamic_cast<StringCommand*>(cmd))
			{
				std::string current = strCmd->GetString();
				char buf[256]{};
				std::strncpy(buf, current.c_str(), sizeof(buf) - 1);
				ImGui::SetNextItemWidth(std::min(220.0f * scale, leftAreaW * 0.6f));
				if (ImGui::InputText(label.c_str(), buf, sizeof(buf)))
					strCmd->SetStringValue(buf);
			}
			else if (auto* colCmd = dynamic_cast<ColorCommand*>(cmd))
			{
				ImVec4 col = colCmd->GetState();
				if (ImGui::ColorEdit4(label.c_str(), &col.x, ImGuiColorEditFlags_NoInputs))
					colCmd->SetState(col);
			}
			else
			{
				if (ImGui::Button(label.c_str()))
				{
					FiberPool::Push([cmd] {
						cmd->Call();
					});
				}
				if (showTypeBadge && dynamic_cast<PlayerAllCommand*>(cmd) != nullptr)
				{
					ImGui::SameLine();
					ImGui::PushStyleColor(ImGuiCol_Text, palette.textMuted);
					ImGui::Text("%s", TR("[All Players]"));
					ImGui::PopStyleColor();
				}
			}

			if (desc[0] != '\0')
			{
				ImGui::PushStyleColor(ImGuiCol_Text, palette.textMuted);
				ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + leftAreaW);
				ImGui::TextUnformatted(desc);
				ImGui::PopTextWrapPos();
				ImGui::PopStyleColor();
			}
			ImGui::EndGroup();

			const ImVec2 contentMax = ImGui::GetItemRectMax();
			const float cardHeight = std::max(contentMax.y - cardMin.y + padY, 44.0f);
			// Reserve space for the hotkey and star even when the control needs horizontal scrolling.
			const ImVec2 cardMax(std::max(cardMin.x + availW, contentMax.x + rightControlsW + padX), cardMin.y + cardHeight);

			// Right-side hotkey badge + favorite star button
			float rightCursorX = cardMax.x - padX;
			const float centerY = (cardMin.y + cardMax.y) * 0.5f;

			// Favorite star button
			rightCursorX -= starBtnSize;
			ImGui::SetCursorScreenPos(ImVec2(rightCursorX, centerY - starBtnSize * 0.5f));
			if (ImGui::InvisibleButton("##fav_star", ImVec2(starBtnSize, starBtnSize)))
				Favorites::Toggle(cmd->GetName());
			bool starHovered = ImGui::IsItemHovered();
			if (starHovered)
				ImGui::SetTooltip("%s", isFav ? TR("Remove from Favorites") : TR("Add to Favorites"));

			if (starHovered)
			{
				dl->AddRectFilled(
				    ImVec2(rightCursorX, centerY - starBtnSize * 0.5f),
				    ImVec2(rightCursorX + starBtnSize, centerY + starBtnSize * 0.5f),
				    ImGui::GetColorU32(WithAlpha(palette.border, 0.35f)),
				    5.0f);
			}
			DrawFontAwesomeIcon(
			    dl,
			    kIconStar,
			    ImVec2(rightCursorX + starBtnSize * 0.5f, centerY),
			    starBtnSize * 0.54f,
			    ImGui::GetColorU32(isFav ? palette.starActive : (starHovered ? palette.text : WithAlpha(palette.textMuted, 0.60f))));

			if (!hotkeyStr.empty())
			{
				ImVec2 hkSize = ImGui::CalcTextSize(hotkeyStr.c_str());
				float pillW = hkSize.x + 12.0f;
				float pillH = hkSize.y + 4.0f;
				rightCursorX -= (pillW + 8.0f);
				ImVec2 pillMin(rightCursorX, centerY - pillH * 0.5f);
				ImVec2 pillMax(rightCursorX + pillW, centerY + pillH * 0.5f);
				dl->AddRectFilled(pillMin, pillMax, ImGui::GetColorU32(WithAlpha(palette.accent, 0.16f)), 4.0f);
				dl->AddRect(pillMin, pillMax, ImGui::GetColorU32(WithAlpha(palette.accent, 0.45f)), 4.0f);
				dl->AddText(
				    ImVec2(pillMin.x + 6.0f, pillMin.y + (pillH - hkSize.y) * 0.5f),
				    ImGui::GetColorU32(palette.text),
				    hotkeyStr.c_str());
			}

			// Draw card background on channel 0
			dl->ChannelsSetCurrent(0);
			const bool cardHovered = ImGui::IsMouseHoveringRect(cardMin, cardMax, true);
			dl->AddRectFilled(cardMin, cardMax, ImGui::GetColorU32(cardHovered ? palette.cardHoverBg : palette.cardBg), 8.0f);
			dl->AddRect(cardMin, cardMax, ImGui::GetColorU32(cardHovered ? WithAlpha(palette.accent, 0.45f) : palette.border), 8.0f, 0, 1.0f);
			dl->ChannelsMerge();

			ImGui::SetCursorScreenPos(ImVec2(cardMin.x, cardMax.y + 6.0f));
			ImGui::Dummy(ImVec2(cardMax.x - cardMin.x, 0.0f));
			ImGui::PopID();
		}

		std::vector<BoolCommand*> CollectActiveBoolCommands()
		{
			std::vector<BoolCommand*> active;
			for (auto& [hash, cmd] : Commands::GetCommands())
			{
				if (!IsSearchableCommand(cmd))
					continue;
				if (auto* boolCmd = dynamic_cast<BoolCommand*>(cmd))
				{
					if (boolCmd->GetState())
						active.push_back(boolCmd);
				}
			}
			std::sort(active.begin(), active.end(), [](BoolCommand* a, BoolCommand* b) {
				return a->GetLabel() < b->GetLabel();
			});
			return active;
		}

		float DrawCategoryBar(const std::shared_ptr<Submenu>& submenu, const SleekPalette& palette, float width)
		{
			if (!submenu || submenu->m_Categories.empty())
				return 0.0f;

			const float btnH = std::max(30.0f, ImGui::GetTextLineHeight() + 11.0f);
			float requiredW = 28.0f;
			for (const auto& cat : submenu->m_Categories)
				if (cat)
					requiredW += std::max(ImGui::CalcTextSize(TR(cat->m_Name)).x + 24.0f, 64.0f) + 6.0f;
			const float barH = btnH + 10.0f + (requiredW > width ? ImGui::GetStyle().ScrollbarSize : 0.0f);

			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 5.0f));
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6.0f, 0.0f));
			ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.headerBg);

			if (ImGui::BeginChild("##sleek_categories", ImVec2(width, barH), ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
			{
				// Allow mouse wheel to scroll horizontal category bar smoothly
				if (ImGui::IsWindowHovered() && ImGui::GetIO().MouseWheel != 0.0f)
				{
					float nextScroll = ImGui::GetScrollX() - ImGui::GetIO().MouseWheel * btnH * 1.5f;
					ImGui::SetScrollX(std::clamp(nextScroll, 0.0f, ImGui::GetScrollMaxX()));
				}

				ImDrawList* dl = ImGui::GetWindowDrawList();
				auto activeCat = submenu->GetActiveCategory();

				for (size_t i = 0; i < submenu->m_Categories.size(); ++i)
				{
					const auto& cat = submenu->m_Categories[i];
					if (!cat)
						continue;

					const bool isActive = (cat == activeCat);
					const char* catLabel = TR(cat->m_Name);
					const ImVec2 textSize = ImGui::CalcTextSize(catLabel);
					const float btnW = std::max(textSize.x + 24.0f, 64.0f);
					const ImVec2 pos = ImGui::GetCursorScreenPos();
					const ImVec2 maxPos(pos.x + btnW, pos.y + btnH);

					ImGui::PushID(static_cast<int>(i));
					if (ImGui::InvisibleButton("##cat_tab", ImVec2(btnW, btnH)))
						submenu->SetActiveCategory(cat);
					const bool hovered = ImGui::IsItemHovered();
					ImGui::PopID();

					if (isActive)
					{
						dl->AddRectFilled(pos, maxPos, ImGui::GetColorU32(palette.accentSoft), 6.0f);
						dl->AddRectFilled(
						    ImVec2(pos.x + 10.0f, maxPos.y - 2.5f),
						    ImVec2(maxPos.x - 10.0f, maxPos.y),
						    ImGui::GetColorU32(palette.accent),
						    1.5f);
					}
					else if (hovered)
					{
						dl->AddRectFilled(pos, maxPos, ImGui::GetColorU32(WithAlpha(palette.cardHoverBg, 0.70f)), 6.0f);
					}

					const ImU32 textCol = ImGui::GetColorU32(isActive ? palette.text : (hovered ? palette.text : palette.textMuted));
					dl->AddText(
					    ImVec2(pos.x + (btnW - textSize.x) * 0.5f, pos.y + (btnH - textSize.y) * 0.5f - 1.0f),
					    textCol,
					    catLabel);

					if (i + 1 < submenu->m_Categories.size())
						ImGui::SameLine();
				}
			}
			ImGui::EndChild();

			ImGui::PopStyleColor();
			ImGui::PopStyleVar(2);
			return barH;
		}

		void DrawSearchResults(
		    const std::string& queryRaw,
		    const SleekPalette& palette,
		    char* searchBuf,
		    SleekViewMode& viewMode)
		{
			const std::string query = ToLowerCopy(queryRaw);

			// 1. Matching navigation targets (Submenu / Category)
			struct NavMatch
			{
				std::shared_ptr<Submenu> submenu;
				std::shared_ptr<Category> category;
				std::string label;
			};
			std::vector<NavMatch> navMatches;
			for (const auto& sub : UIManager::GetSubmenus())
			{
				if (!sub)
					continue;
				const char* subTr = TR(sub->m_Name);
				const bool subMatches = ToLowerCopy(sub->m_Name).find(query) != std::string::npos
				    || ToLowerCopy(subTr).find(query) != std::string::npos;
				for (const auto& cat : sub->m_Categories)
				{
					if (!cat)
						continue;
					const char* catTr = TR(cat->m_Name);
					if (subMatches
					    || ToLowerCopy(cat->m_Name).find(query) != std::string::npos
					    || ToLowerCopy(catTr).find(query) != std::string::npos)
					{
						navMatches.push_back({sub, cat, std::string(subTr) + "  /  " + catTr});
					}
				}
			}

			// 2. Matching commands (matches both localized Chinese and original English)
			std::vector<Command*> cmdMatches;
			for (auto& [hash, cmd] : Commands::GetCommands())
			{
				if (!IsSearchableCommand(cmd))
					continue;
				const char* trLabel = TR(cmd->GetLabel());
				const char* trDesc = cmd->GetDescription().empty() ? "" : TR(cmd->GetDescription());
				if (ToLowerCopy(cmd->GetLabel()).find(query) != std::string::npos
				    || ToLowerCopy(trLabel).find(query) != std::string::npos
				    || ToLowerCopy(cmd->GetName()).find(query) != std::string::npos
				    || ToLowerCopy(cmd->GetDescription()).find(query) != std::string::npos
				    || ToLowerCopy(trDesc).find(query) != std::string::npos)
				{
					cmdMatches.push_back(cmd);
				}
			}
			std::sort(cmdMatches.begin(), cmdMatches.end(), [&](Command* a, Command* b) {
				const bool aPrefix = ToLowerCopy(TR(a->GetLabel())).starts_with(query) || ToLowerCopy(a->GetLabel()).starts_with(query);
				const bool bPrefix = ToLowerCopy(TR(b->GetLabel())).starts_with(query) || ToLowerCopy(b->GetLabel()).starts_with(query);
				if (aPrefix != bPrefix)
					return aPrefix > bPrefix;
				return std::string_view(TR(a->GetLabel())) < std::string_view(TR(b->GetLabel()));
			});

			if (navMatches.empty() && cmdMatches.empty())
			{
				ImGui::Spacing();
				ImGui::PushStyleColor(ImGuiCol_Text, palette.textMuted);
				if (Localization::IsChinese())
					ImGui::TextWrapped("未找到与 \"%s\" 匹配的功能或页面。", queryRaw.c_str());
				else
					ImGui::TextWrapped("No features or pages match \"%s\".", queryRaw.c_str());
				ImGui::PopStyleColor();
				return;
			}

			if (!navMatches.empty())
			{
				ImGui::PushStyleColor(ImGuiCol_Text, palette.textMuted);
				ImGui::Text("%s (%zu)", TR("Jump to Page"), navMatches.size());
				ImGui::PopStyleColor();
				ImGui::Spacing();

				const float maxRight = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
				for (size_t i = 0; i < navMatches.size() && i < 12; ++i)
				{
					const auto& m = navMatches[i];
					if (i > 0)
					{
						float nextW = ImGui::CalcTextSize(m.label.c_str()).x + 24.0f;
						if (ImGui::GetItemRectMax().x + nextW + 8.0f < maxRight)
							ImGui::SameLine();
					}

					ImGui::PushID(static_cast<int>(i));
					if (ImGui::Button(m.label.c_str()))
					{
						UIManager::SetActiveSubmenu(m.submenu);
						m.submenu->SetActiveCategory(m.category);
						searchBuf[0] = '\0';
						viewMode = SleekViewMode::Submenu;
					}
					ImGui::PopID();
				}

				ImGui::Spacing();
				ImGui::Separator();
				ImGui::Spacing();
			}

			if (!cmdMatches.empty())
			{
				ImGui::PushStyleColor(ImGuiCol_Text, palette.textMuted);
				ImGui::Text("%s (%zu)", TR("Commands"), cmdMatches.size());
				ImGui::PopStyleColor();
				ImGui::Spacing();

				constexpr size_t kMaxShown = 60;
				const size_t showCount = std::min(cmdMatches.size(), kMaxShown);
				for (size_t i = 0; i < showCount; ++i)
					DrawCommandCard(cmdMatches[i], palette);

				if (cmdMatches.size() > kMaxShown)
				{
					ImGui::PushStyleColor(ImGuiCol_Text, palette.textMuted);
					if (Localization::IsChinese())
						ImGui::TextWrapped("已显示前 %zu 条（共 %zu 条结果），输入更多关键词可精确筛选。", kMaxShown, cmdMatches.size());
					else
						ImGui::TextWrapped("Showing %zu of %zu results. Type more characters to narrow down.", kMaxShown, cmdMatches.size());
					ImGui::PopStyleColor();
				}
			}
		}

		void DrawActiveFeaturesView(const std::vector<BoolCommand*>& activeCommands, const SleekPalette& palette)
		{
			if (activeCommands.empty())
			{
				ImGui::Spacing();
				ImGui::PushStyleColor(ImGuiCol_Text, palette.textMuted);
				ImGui::TextWrapped("%s", TR("No toggle features are currently active. Enabled options will appear here for quick one-click control."));
				ImGui::PopStyleColor();
				return;
			}

			for (auto* cmd : activeCommands)
				DrawCommandCard(cmd, palette, false);
		}

		void DrawFavoritesView(const SleekPalette& palette)
		{
			auto favNames = Favorites::GetAll();
			std::vector<Command*> favCommands;
			favCommands.reserve(favNames.size());
			for (const auto& name : favNames)
			{
				if (auto* cmd = Commands::GetCommand<Command>(Joaat(name)))
					favCommands.push_back(cmd);
			}

			if (favCommands.empty())
			{
				ImGui::Spacing();
				ImGui::PushStyleColor(ImGuiCol_Text, palette.textMuted);
				ImGui::TextWrapped("%s", TR("No favorite features yet. Right-click any toggle or action button, or click the star icon in Search, to pin it here for instant access."));
				ImGui::PopStyleColor();
				return;
			}

			for (auto* cmd : favCommands)
				DrawCommandCard(cmd, palette);
		}
	}

	void RenderSleekTheme()
	{
		YimMenu::SyncColorCommandsToStyle();
		UIManager::SetShowContentWindow(true);

		const SleekPalette palette = BuildSleekPalette();

		static bool sidebarCollapsed = false;
		static SleekViewMode viewMode = SleekViewMode::Submenu;
		static char searchBuf[128]{};
		static bool focusSearchNextFrame = false;

		const ImGuiViewport* viewport = ImGui::GetMainViewport();
		const float screenW = viewport->WorkSize.x;
		const float screenH = viewport->WorkSize.y;
		if (screenW <= 0.0f || screenH <= 0.0f)
			return;

		const float scale = std::max(1.0f, ImGui::GetFontSize() / Menu::Font::g_DefaultFontSize);
		const float growth = 1.0f + (scale - 1.0f) * 0.42f;
		const ImVec2 maxSize(screenW * 0.92f, screenH * 0.92f);
		const ImVec2 minSize(std::min(680.0f * growth, maxSize.x), std::min(460.0f * growth, maxSize.y));
		const float defaultW = std::min(std::clamp(screenW * 0.52f, 820.0f, 1180.0f) * growth, maxSize.x);
		const float defaultH = std::min(std::clamp(screenH * 0.62f, 540.0f, 780.0f) * growth, maxSize.y);

		ImGui::SetNextWindowSize(ImVec2(defaultW, defaultH), ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowPos(viewport->WorkPos + ImVec2((screenW - defaultW) * 0.5f, (screenH - defaultH) * 0.5f), ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowSizeConstraints(minSize, maxSize);

		// Keyboard shortcuts (Ctrl+K focuses search, Escape clears search / returns to submenu)
		const ImGuiIO& io = ImGui::GetIO();
		if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_K, false))
			focusSearchNextFrame = true;
		if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
		{
			if (searchBuf[0] != '\0')
				searchBuf[0] = '\0';
			else if (viewMode != SleekViewMode::Submenu)
				viewMode = SleekViewMode::Submenu;
		}

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 8.0f));
		ImGui::PushStyleColor(ImGuiCol_WindowBg, palette.windowBg);
		ImGui::PushStyleColor(ImGuiCol_Border, palette.border);

		const ImGuiWindowFlags windowFlags =
		    ImGuiWindowFlags_NoTitleBar
		    | ImGuiWindowFlags_NoScrollbar
		    | ImGuiWindowFlags_NoScrollWithMouse
		    | ImGuiWindowFlags_NoCollapse;

		if (ImGui::Begin("##SleekMainWindow", nullptr, windowFlags))
		{
			const ImVec2 winSize = ImGui::GetWindowSize();
			const ImVec2 winPos = KeepMenuWindowVisible();
			ImDrawList* winDl = ImGui::GetWindowDrawList();

			const auto& submenus = UIManager::GetSubmenus();
			auto activeSubmenu = UIManager::GetActiveSubmenu();
			auto activeBoolCommands = CollectActiveBoolCommands();
			const bool isSearching = (searchBuf[0] != '\0');

			const float lineH = ImGui::GetTextLineHeight();
			const float navH = std::max(36.0f, lineH + 14.0f);
			float expandedW = std::max(206.0f, ImGui::CalcTextSize("YimMenu V2").x + 70.0f);
			for (const auto& submenu : submenus)
				if (submenu)
					expandedW = std::max(expandedW, ImGui::CalcTextSize(TR(submenu->m_Name)).x + 64.0f + ImGui::GetStyle().ScrollbarSize);
			const float utilityW = std::max(ImGui::CalcTextSize(TR("Active")).x, ImGui::CalcTextSize(TR("Favorites")).x);
			expandedW = std::max(expandedW, utilityW + ImGui::CalcTextSize("99").x + 84.0f);
			const float sidebarW = sidebarCollapsed ? 62.0f : std::min(expandedW, winSize.x * 0.4f);

			// ==================== LEFT SIDEBAR ====================
			ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.sidebarBg);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 10.0f));
			if (ImGui::BeginChild("##sleek_sidebar", ImVec2(sidebarW, winSize.y), ImGuiChildFlags_AlwaysUseWindowPadding))
			{
				ImDrawList* sbDl = ImGui::GetWindowDrawList();

				// Brand header row (also acts as clean visual anchor)
				const ImVec2 brandPos = ImGui::GetCursorScreenPos();
				const float brandH = std::max(38.0f, lineH + 10.0f);
				if (!sidebarCollapsed)
				{
					const char* title = "YimMenu";
					ImVec2 titleSize = ImGui::CalcTextSize(title);
					const float toggleSize = std::max(26.0f, lineH * 0.7f);
					const float brandW = ImGui::GetContentRegionAvail().x - toggleSize;
					if (titleSize.x + 12.0f <= brandW)
						sbDl->AddText(ImVec2(brandPos.x + 8.0f, brandPos.y + (brandH - titleSize.y) * 0.5f), ImGui::GetColorU32(palette.text), title);

					// Accent "V2" pill
					const char* ver = "V2";
					ImVec2 verSize = ImGui::CalcTextSize(ver);
					if (titleSize.x + verSize.x + 28.0f <= brandW)
					{
						const float pillH = verSize.y + 4.0f;
						ImVec2 pillMin(brandPos.x + 14.0f + titleSize.x, brandPos.y + (brandH - pillH) * 0.5f);
						ImVec2 pillMax(pillMin.x + verSize.x + 10.0f, pillMin.y + pillH);
						sbDl->AddRectFilled(pillMin, pillMax, ImGui::GetColorU32(palette.accentSoft), 5.0f);
						sbDl->AddText(ImVec2(pillMin.x + 5.0f, pillMin.y + 2.0f), ImGui::GetColorU32(palette.accent), ver);
					}

					// Collapse button
					ImVec2 btnPos(brandPos.x + ImGui::GetContentRegionAvail().x - toggleSize, brandPos.y + (brandH - toggleSize) * 0.5f);
					ImGui::SetCursorScreenPos(btnPos);
					if (ImGui::InvisibleButton("##collapse_sidebar", ImVec2(toggleSize, toggleSize)))
						sidebarCollapsed = true;
					bool hovered = ImGui::IsItemHovered();
					if (hovered)
					{
						sbDl->AddRectFilled(btnPos, btnPos + ImVec2(toggleSize, toggleSize), ImGui::GetColorU32(palette.cardHoverBg), 6.0f);
						ImGui::SetTooltip("%s", TR("Collapse Sidebar"));
					}
					DrawFontAwesomeIcon(sbDl, kIconChevronLeft, btnPos + ImVec2(toggleSize * 0.5f, toggleSize * 0.5f), 12.0f, ImGui::GetColorU32(hovered ? palette.text : palette.textMuted));
				}
				else
				{
					const float toggleSize = 32.0f;
					ImVec2 btnPos(brandPos.x + (ImGui::GetContentRegionAvail().x - toggleSize) * 0.5f, brandPos.y + (brandH - toggleSize) * 0.5f);
					ImGui::SetCursorScreenPos(btnPos);
					if (ImGui::InvisibleButton("##expand_sidebar", ImVec2(toggleSize, toggleSize)))
						sidebarCollapsed = false;
					bool hovered = ImGui::IsItemHovered();
					sbDl->AddRectFilled(btnPos, btnPos + ImVec2(toggleSize, toggleSize), ImGui::GetColorU32(hovered ? palette.accentHover : palette.accentSoft), 7.0f);
					if (hovered)
						ImGui::SetTooltip("%s", TR("Expand Sidebar"));
					DrawFontAwesomeIcon(sbDl, kIconChevronRight, btnPos + ImVec2(toggleSize * 0.5f, toggleSize * 0.5f), 13.0f, ImGui::GetColorU32(palette.accent));
				}

				ImGui::SetCursorScreenPos(ImVec2(brandPos.x, brandPos.y + brandH + 4.0f));
				ImGui::Dummy(ImVec2(0.0f, 0.0f));

				// Subtle divider
				ImVec2 sepPos = ImGui::GetCursorScreenPos();
				sbDl->AddLine(ImVec2(sepPos.x + 4.0f, sepPos.y), ImVec2(sepPos.x + ImGui::GetContentRegionAvail().x - 4.0f, sepPos.y), ImGui::GetColorU32(palette.border));
				ImGui::Dummy(ImVec2(0.0f, 6.0f));

				// Scrollable submenu navigation area
				const char* hint = TR("INSERT  |  Ctrl+K Search");
				const float hintWidth = std::max(1.0f, ImGui::GetContentRegionAvail().x - 6.0f);
				const float hintH = sidebarCollapsed ? 0.0f : ImGui::CalcTextSize(hint, nullptr, false, hintWidth).y + 12.0f;
				const float footerReserve = navH * 2.0f + 30.0f + hintH;
				const float navListH = std::max(80.0f, ImGui::GetContentRegionAvail().y - footerReserve);
				if (ImGui::BeginChild("##sleek_nav_list", ImVec2(0.0f, navListH), ImGuiChildFlags_None))
				{
					ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 4.0f));
					for (size_t i = 0; i < submenus.size(); ++i)
					{
						const auto& submenu = submenus[i];
						if (!submenu)
							continue;

						const bool isActive = (!isSearching && viewMode == SleekViewMode::Submenu && submenu == activeSubmenu);
						std::string navId = "sub_" + std::to_string(i);
						if (DrawSidebarNavItem(navId.c_str(), submenu->m_Icon.c_str(), TR(submenu->m_Name), isActive, sidebarCollapsed, 0, false, palette))
						{
							UIManager::SetActiveSubmenu(submenu);
							searchBuf[0] = '\0';
							viewMode = SleekViewMode::Submenu;
						}
					}
					ImGui::PopStyleVar();
				}
				ImGui::EndChild();

				// Bottom utilities divider
				ImVec2 footSep = ImGui::GetCursorScreenPos();
				sbDl->AddLine(ImVec2(footSep.x + 4.0f, footSep.y), ImVec2(footSep.x + ImGui::GetContentRegionAvail().x - 4.0f, footSep.y), ImGui::GetColorU32(palette.border));
				ImGui::Dummy(ImVec2(0.0f, 6.0f));

				ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 4.0f));
				if (DrawSidebarNavItem(
				        "util_active",
				        kIconBolt,
				        TR("Active"),
				        !isSearching && viewMode == SleekViewMode::ActiveFeatures,
				        sidebarCollapsed,
				        static_cast<int>(activeBoolCommands.size()),
				        true,
				        palette))
				{
					searchBuf[0] = '\0';
					viewMode = SleekViewMode::ActiveFeatures;
				}

				if (DrawSidebarNavItem(
				        "util_favorites",
				        kIconStar,
				        TR("Favorites"),
				        !isSearching && viewMode == SleekViewMode::Favorites,
				        sidebarCollapsed,
				        static_cast<int>(Favorites::Count()),
				        false,
				        palette))
				{
					searchBuf[0] = '\0';
					viewMode = SleekViewMode::Favorites;
				}
				ImGui::PopStyleVar();

				if (!sidebarCollapsed)
				{
					ImGui::Dummy(ImVec2(0.0f, 4.0f));
					ImGui::PushStyleColor(ImGuiCol_Text, palette.textMuted);
					ImGui::SetCursorPosX(14.0f);
					ImGui::TextWrapped("%s", hint);
					ImGui::PopStyleColor();
				}
			}
			ImGui::EndChild();
			ImGui::PopStyleVar();
			ImGui::PopStyleColor();

			// Vertical divider between sidebar and workspace
			winDl->AddLine(
			    ImVec2(winPos.x + sidebarW, winPos.y),
			    ImVec2(winPos.x + sidebarW, winPos.y + winSize.y),
			    ImGui::GetColorU32(palette.border),
			    1.0f);

			// ==================== RIGHT WORKSPACE ====================
			const float rightX = sidebarW + 1.0f;
			const float rightW = std::max(1.0f, winSize.x - rightX);
			const float rowH = std::max(32.0f, ImGui::GetFrameHeight());
			const char* langLabel = Localization::IsChinese() ? "中 / EN##lang" : "EN / 中##lang";
			const float langBtnW = ImGui::CalcTextSize(langLabel, nullptr, true).x + std::max(16.0f, ImGui::GetStyle().FramePadding.x * 2.0f);
			const bool showDisable = !isSearching && viewMode == SleekViewMode::ActiveFeatures && !activeBoolCommands.empty();
			const char* disableLabel = TR("Disable All");
			const float disableW = showDisable ? ImGui::CalcTextSize(disableLabel).x + ImGui::GetStyle().FramePadding.x * 2.0f + 8.0f : 0.0f;
			const float preferredSearchW = std::clamp(rightW * 0.34f, 180.0f, 280.0f * scale);
			// Move search and its adjacent action onto a second line when the title would be crowded.
			const bool splitHeader = rightW < preferredSearchW + langBtnW + disableW + 72.0f + lineH * 11.0f;
			const float minimumSearchW = std::max(100.0f, ImGui::CalcTextSize(TR("Search")).x + 20.0f);
			const float headerW = std::max(rightW, 32.0f + std::max(minimumSearchW + disableW, langBtnW + lineH * 2.0f + 40.0f));
			const float searchW = splitHeader ? headerW - 32.0f - disableW : preferredSearchW;
			const float headerH = rowH + 20.0f + (splitHeader ? rowH + 6.0f : 0.0f) + (headerW > rightW ? ImGui::GetStyle().ScrollbarSize : 0.0f);
			const float topRowY = 10.0f + (rowH - ImGui::GetFrameHeight()) * 0.5f;
			const float searchY = topRowY + (splitHeader ? rowH + 6.0f : 0.0f);

			// Top Header Bar
			ImGui::SetCursorPos(ImVec2(rightX, 0.0f));
			ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.headerBg);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f, 10.0f));
			if (ImGui::BeginChild("##sleek_header", ImVec2(rightW, headerH), ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_HorizontalScrollbar))
			{
				ImDrawList* hdrDl = ImGui::GetWindowDrawList();
				const ImVec2 hdrStart = ImGui::GetCursorScreenPos();
				const float contentH = rowH;

				// Left: Breadcrumb title
				const char* hdrIcon = kIconPuzzle;
				std::string primaryTitle = "YimMenu";
				std::string secondaryTitle;

				if (isSearching)
				{
					hdrIcon = kIconSearch;
					primaryTitle = TR("Search");
					secondaryTitle = std::format("\"{}\"", searchBuf);
				}
				else if (viewMode == SleekViewMode::ActiveFeatures)
				{
					hdrIcon = kIconBolt;
					primaryTitle = TR("Active Features");
					secondaryTitle = Localization::IsChinese()
					    ? std::format("已启用 {} 项", activeBoolCommands.size())
					    : std::format("{} enabled", activeBoolCommands.size());
				}
				else if (viewMode == SleekViewMode::Favorites)
				{
					hdrIcon = kIconStar;
					primaryTitle = TR("Favorites");
					secondaryTitle = Localization::IsChinese()
					    ? std::format("已固定 {} 项", Favorites::Count())
					    : std::format("{} pinned", Favorites::Count());
				}
				else if (activeSubmenu)
				{
					hdrIcon = activeSubmenu->m_Icon.empty() ? kIconPuzzle : activeSubmenu->m_Icon.c_str();
					primaryTitle = TR(activeSubmenu->m_Name);
					if (auto cat = activeSubmenu->GetActiveCategory())
						secondaryTitle = TR(cat->m_Name);
				}

				const float titleW = std::max(1.0f, headerW - 32.0f - langBtnW - 8.0f - (splitHeader ? 0.0f : searchW + disableW + 8.0f));
				const ImVec2 titleEnd = hdrStart + ImVec2(titleW, contentH);
				hdrDl->PushClipRect(hdrStart, titleEnd, true);
				DrawFontAwesomeIcon(hdrDl, hdrIcon, ImVec2(hdrStart.x + 10.0f, hdrStart.y + contentH * 0.5f), std::min(24.0f, 16.0f * scale), ImGui::GetColorU32(palette.accent));
				ImVec2 titleSize = ImGui::CalcTextSize(primaryTitle.c_str());
				ImVec2 titlePos(hdrStart.x + 28.0f, hdrStart.y + (contentH - titleSize.y) * 0.5f);
				hdrDl->AddText(titlePos, ImGui::GetColorU32(palette.text), primaryTitle.c_str());
				float titleRight = titlePos.x + titleSize.x;

				if (!secondaryTitle.empty())
				{
					ImVec2 slashSize = ImGui::CalcTextSize(" / ");
					ImVec2 slashPos(titlePos.x + titleSize.x, titlePos.y);
					hdrDl->AddText(slashPos, ImGui::GetColorU32(WithAlpha(palette.textMuted, 0.65f)), " / ");
					hdrDl->AddText(ImVec2(slashPos.x + slashSize.x, titlePos.y), ImGui::GetColorU32(palette.textMuted), secondaryTitle.c_str());
					titleRight += slashSize.x + ImGui::CalcTextSize(secondaryTitle.c_str()).x;
				}
				hdrDl->PopClipRect();
				if (titleRight > titleEnd.x && ImGui::IsMouseHoveringRect(hdrStart, titleEnd) && ImGui::BeginTooltip())
				{
					ImGui::PushTextWrapPos(std::min(screenW * 0.75f, 20.0f * lineH));
					ImGui::Text("%s%s%s", primaryTitle.c_str(), secondaryTitle.empty() ? "" : " / ", secondaryTitle.c_str());
					ImGui::PopTextWrapPos();
					ImGui::EndTooltip();
				}

				// Right: Quick Language Toggle + Global Search Bar (+ Disable All button when in Active view)
				float rightEdgeX = headerW - 16.0f;

				// Quick 中 / EN toggle pill
				{
					rightEdgeX -= langBtnW;
					ImGui::SetCursorPos(ImVec2(rightEdgeX, topRowY));
					ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyle().Colors[ImGuiCol_FrameBg]);
					ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyle().Colors[ImGuiCol_FrameBgHovered]);
					if (ImGui::Button(langLabel, ImVec2(langBtnW, 0.0f)))
						Localization::ToggleLanguage();
					ImGui::PopStyleColor(2);
					if (ImGui::IsItemHovered())
						ImGui::SetTooltip("%s", Localization::IsChinese() ? TR("Switch to English") : TR("Switch to Chinese"));
					rightEdgeX = splitHeader ? headerW - 16.0f : rightEdgeX - 8.0f;
				}

				if (showDisable)
				{
					rightEdgeX -= disableW - 8.0f;
					ImGui::SetCursorPos(ImVec2(rightEdgeX, searchY));
					if (ImGui::Button(disableLabel))
					{
						for (auto* cmd : activeBoolCommands)
							cmd->SetState(false);
					}
					rightEdgeX -= 8.0f;
				}

				const float searchX = rightEdgeX - searchW;
				ImGui::SetCursorPos(ImVec2(searchX, searchY));

				if (focusSearchNextFrame)
				{
					ImGui::SetKeyboardFocusHere();
					focusSearchNextFrame = false;
				}

				const float clearBtnW = isSearching ? std::max(26.0f, rowH * 0.75f) : 0.0f;
				ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 7.0f);
				ImGui::SetNextItemWidth(searchW - clearBtnW);
				const char* hint = TR("Search features... (Ctrl+K)");
				if (ImGui::CalcTextSize(hint).x + ImGui::GetStyle().FramePadding.x * 2.0f > searchW)
					hint = TR("Search");
				ImGui::InputTextWithHint("##sleek_search", hint, searchBuf, sizeof(searchBuf));
				ImGui::PopStyleVar();

				if (isSearching)
				{
					ImGui::SameLine(0.0f, 4.0f);
					ImVec2 clearPos = ImGui::GetCursorScreenPos();
					float fh = ImGui::GetFrameHeight();
					const float clearW = clearBtnW - 4.0f;
					if (ImGui::InvisibleButton("##clear_search", ImVec2(clearW, fh)))
						searchBuf[0] = '\0';
					bool clrHov = ImGui::IsItemHovered();
					if (clrHov)
					{
						hdrDl->AddRectFilled(clearPos, clearPos + ImVec2(clearW, fh), ImGui::GetColorU32(palette.cardHoverBg), 5.0f);
						ImGui::SetTooltip("%s", TR("Clear Search (Esc)"));
					}
					DrawFontAwesomeIcon(hdrDl, kIconTimes, clearPos + ImVec2(clearW * 0.5f, fh * 0.5f), clearW * 0.55f, ImGui::GetColorU32(clrHov ? palette.text : palette.textMuted));
				}
			}
			ImGui::EndChild();
			ImGui::PopStyleVar();
			ImGui::PopStyleColor();

			float contentTopY = headerH;
			winDl->AddLine(
			    ImVec2(winPos.x + rightX, winPos.y + contentTopY),
			    ImVec2(winPos.x + winSize.x, winPos.y + contentTopY),
			    ImGui::GetColorU32(palette.border),
			    1.0f);
			contentTopY += 1.0f;

			// Category Tab Bar (normal submenu view)
			const bool showCategories = (!isSearching && viewMode == SleekViewMode::Submenu && activeSubmenu && !activeSubmenu->m_Categories.empty());
			if (showCategories)
			{
				ImGui::SetCursorPos(ImVec2(rightX, contentTopY));
				contentTopY += DrawCategoryBar(activeSubmenu, palette, rightW);
				winDl->AddLine(
				    ImVec2(winPos.x + rightX, winPos.y + contentTopY),
				    ImVec2(winPos.x + winSize.x, winPos.y + contentTopY),
				    ImGui::GetColorU32(palette.border),
				    1.0f);
				contentTopY += 1.0f;
			}

			// Main Options Viewport (flush to right edge so Players' external Player List attaches seamlessly)
			ImGui::SetCursorPos(ImVec2(rightX, contentTopY));
			ImGui::PushStyleColor(ImGuiCol_ChildBg, palette.windowBg);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f, 14.0f));
			if (ImGui::BeginChild("##options", ImVec2(rightW, std::max(1.0f, winSize.y - contentTopY)), ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_HorizontalScrollbar))
			{
				ImFont* optionsFont = UIManager::GetOptionsFont();
				if (optionsFont)
					ImGui::PushFont(optionsFont);

				if (isSearching)
				{
					DrawSearchResults(searchBuf, palette, searchBuf, viewMode);
				}
				else if (viewMode == SleekViewMode::ActiveFeatures)
				{
					DrawActiveFeaturesView(activeBoolCommands, palette);
				}
				else if (viewMode == SleekViewMode::Favorites)
				{
					DrawFavoritesView(palette);
				}
				else if (activeSubmenu)
				{
					activeSubmenu->Draw();
				}

				if (optionsFont)
					ImGui::PopFont();
			}
			ImGui::EndChild();
			ImGui::PopStyleVar();
			ImGui::PopStyleColor();

			// Centered top accent gradient hairline across window top edge
			const float midX = winPos.x + winSize.x * 0.5f;
			const ImU32 accentClear = ImGui::GetColorU32(WithAlpha(palette.accent, 0.0f));
			const ImU32 accentGlow = ImGui::GetColorU32(WithAlpha(palette.accent, 0.85f));
			winDl->AddRectFilledMultiColor(
			    ImVec2(winPos.x + 12.0f, winPos.y),
			    ImVec2(midX, winPos.y + 2.0f),
			    accentClear,
			    accentGlow,
			    accentGlow,
			    accentClear);
			winDl->AddRectFilledMultiColor(
			    ImVec2(midX, winPos.y),
			    ImVec2(winPos.x + winSize.x - 12.0f, winPos.y + 2.0f),
			    accentGlow,
			    accentClear,
			    accentClear,
			    accentGlow);

			// Native titlebar-style dragging on empty space of the top header / brand strip
			static bool draggingWindow = false;
			const bool inTopBar = ImGui::IsMouseHoveringRect(
			    ImVec2(winPos.x, winPos.y),
			    ImVec2(winPos.x + winSize.x, winPos.y + headerH),
			    false);
			if (inTopBar
			    && ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)
			    && ImGui::IsMouseClicked(ImGuiMouseButton_Left)
			    && !ImGui::IsAnyItemHovered()
			    && !ImGui::IsAnyItemActive())
			{
				draggingWindow = true;
			}
			if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
				draggingWindow = false;
			if (draggingWindow && (io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f))
			{
				KeepMenuWindowVisible(winPos + io.MouseDelta);
			}
		}
		ImGui::End();

		ImGui::PopStyleColor(2);
		ImGui::PopStyleVar(2);
	}
}
