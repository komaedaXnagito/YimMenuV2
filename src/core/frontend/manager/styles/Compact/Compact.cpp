#include "Compact.hpp"
#include "Banner.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/ColorCommand.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/FloatCommand.hpp"
#include "core/commands/IntCommand.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/commands/StringCommand.hpp"
#include "core/commands/Vector3Command.hpp"
#include "core/frontend/manager/Favorites.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "game/commands/PlayerCommand.hpp"
#include "game/frontend/Menu.hpp"
#include "game/frontend/submenus/Settings/GUISettings.hpp"

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <cstring>
#include <format>

namespace YimMenu::Compact
{
	static BoolCommand _Dusk{"compactdusk", "Dusk palette", "Use the dusk colors in the compact list. Turn this off to use your own theme colors.", true};

	static ImU32 Color(ImGuiCol index, float alpha = 1.f)
	{
		return ImGui::GetColorU32(index, alpha);
	}

	static void Chevron(ImDrawList* dl, ImVec2 center, float radius, float direction, ImU32 color)
	{
		const float dx = radius * direction * .55f;
		const ImVec2 points[] = {{center.x - dx, center.y - radius}, {center.x + dx, center.y}, {center.x - dx, center.y + radius}};
		dl->AddPolyline(points, 3, color, 0, std::max(1.5f, radius * .32f));
	}

	static void Icon(ImDrawList* dl, const char* icon, ImVec2 center, float size, ImU32 color)
	{
		if (auto font = Menu::Font::g_AwesomeFont)
		{
			const auto bounds = font->CalcTextSizeA(size, FLT_MAX, 0, icon);
			dl->AddText(font, size, center - bounds * .5f, color, icon);
		}
	}

	bool Row(const char* label, bool* value)
	{
		const auto p = ImGui::GetCursorScreenPos();
		const float width = std::max(1.f, ImGui::GetContentRegionAvail().x);
		const float em = ImGui::GetFontSize();
		const float wrap = std::max(em, width - (value ? 2.95f : 2.f) * em);
		const char* end = std::strstr(label, "##");
		const auto bounds = ImGui::CalcTextSize(label, end, true, wrap);
		const float h = std::max(1.64f * em, bounds.y + .48f * em);
		const bool clicked = ImGui::InvisibleButton(label, {width, h}, ImGuiButtonFlags_EnableNav);
		if (clicked && value)
			*value = !*value;
		if (!ImGui::IsItemVisible())
			return clicked;

		const bool hover = ImGui::IsItemHovered() || (ImGui::GetIO().NavVisible && ImGui::IsItemFocused());
		auto* dl = ImGui::GetWindowDrawList();
		const float right = p.x + width - .52f * em;
		const float mid = p.y + h * .5f;
		if (hover)
			dl->AddRectFilled(p, p + ImVec2(width, h), Color(ImGuiCol_HeaderHovered), .22f * em);
		dl->AddText(ImGui::GetFont(), em, {p.x + .47f * em, mid - bounds.y * .5f}, Color(ImGuiCol_Text), label, end, wrap);
		if (value)
		{
			const float r = em * .39f;
			const float left = right - em * 1.48f;
			dl->AddRectFilled({left, mid - r}, {right, mid + r}, *value ? Color(ImGuiCol_SliderGrab) : Color(ImGuiCol_TextDisabled, .37f), r);
			dl->AddCircleFilled({*value ? right - r : left + r, mid}, r * .71f, *value ? Color(ImGuiCol_WindowBg) : Color(ImGuiCol_Text, .88f));
		}
		else
			Chevron(dl, {right - em * .13f, mid}, em * .21f, 1.f, Color(hover ? ImGuiCol_SliderGrab : ImGuiCol_TextDisabled));
		return clicked;
	}

	void Section(const char* title)
	{
		const float em = ImGui::GetFontSize();
		const float width = std::max(1.f, ImGui::GetContentRegionAvail().x);
		const auto p = ImGui::GetCursorScreenPos();
		auto* dl = ImGui::GetWindowDrawList();
		ImGui::PushFont(ImGui::GetFont(), std::round(em * .84f));
		const auto bounds = ImGui::CalcTextSize(title, nullptr, false, width);
		const float h = bounds.y + em * .94f;
		const float margin = (width - bounds.x) * .5f;
		const float y = p.y + h * .5f;
		if (margin > em)
		{
			dl->AddLine({p.x + em * .4f, y}, {p.x + margin - em * .6f, y}, Color(ImGuiCol_Border));
			dl->AddLine({p.x + width - margin + em * .6f, y}, {p.x + width - em * .4f, y}, Color(ImGuiCol_Border));
		}
		dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), {p.x + margin, y - bounds.y * .5f}, Color(ImGuiCol_TextDisabled), title, nullptr, width);
		ImGui::PopFont();
		ImGui::Dummy({0, h});
	}

	std::string Field(const std::string& label, float width)
	{
		if (!active)
		{
			ImGui::SetNextItemWidth(width);
			return label;
		}
		const float em = ImGui::GetFontSize();
		const float avail = std::max(1.f, ImGui::GetContentRegionAvail().x);
		const float labelWidth = ImGui::CalcTextSize(label.c_str(), nullptr, true).x;
		const auto x = ImGui::GetCursorPosX();
		width = std::min(width, avail);
		if (labelWidth > 0)
		{
			const bool stack = labelWidth + width + em > avail;
			if (!stack)
				ImGui::AlignTextToFramePadding();
			ImGui::SetCursorPosX(x + em * .45f);
			ImGui::PushTextWrapPos(x + avail);
			ImGui::TextUnformatted(label.c_str(), std::strstr(label.c_str(), "##"));
			ImGui::PopTextWrapPos();
			if (!stack)
				ImGui::SameLine(x + avail - width);
			else
				width = avail;
		}
		else
			width = avail;
		ImGui::SetNextItemWidth(width);
		return "##" + label;
	}

	struct Palette
	{
		int count = 0;

		void Push(ImGuiCol index, ImU32 rgba)
		{
			ImGui::PushStyleColor(index, rgba);
			++count;
		}

		Palette()
		{
			if (!_Dusk.GetState())
				return;
			Push(ImGuiCol_WindowBg, IM_COL32(17, 22, 37, 249));
			Push(ImGuiCol_ChildBg, IM_COL32(22, 28, 46, 248));
			Push(ImGuiCol_PopupBg, IM_COL32(26, 33, 54, 255));
			Push(ImGuiCol_Text, IM_COL32(237, 241, 255, 255));
			Push(ImGuiCol_TextDisabled, IM_COL32(162, 177, 206, 255));
			Push(ImGuiCol_Border, IM_COL32(68, 79, 108, 155));
			Push(ImGuiCol_Separator, IM_COL32(58, 70, 101, 200));
			Push(ImGuiCol_SliderGrab, IM_COL32(126, 232, 221, 255));
			Push(ImGuiCol_SliderGrabActive, IM_COL32(175, 254, 246, 255));
			Push(ImGuiCol_CheckMark, IM_COL32(126, 232, 221, 255));
			Push(ImGuiCol_PlotHistogram, IM_COL32(30, 110, 113, 255));
			Push(ImGuiCol_PlotHistogramHovered, IM_COL32(39, 123, 127, 255));
			Push(ImGuiCol_TextSelectedBg, IM_COL32(94, 180, 184, 95));
			Push(ImGuiCol_FrameBg, IM_COL32(42, 51, 77, 255));
			Push(ImGuiCol_FrameBgHovered, IM_COL32(57, 67, 97, 255));
			Push(ImGuiCol_FrameBgActive, IM_COL32(70, 83, 120, 255));
			Push(ImGuiCol_Header, IM_COL32(52, 68, 102, 255));
			Push(ImGuiCol_HeaderHovered, IM_COL32(58, 72, 110, 245));
			Push(ImGuiCol_HeaderActive, IM_COL32(75, 86, 132, 255));
			Push(ImGuiCol_Button, IM_COL32(47, 61, 93, 255));
			Push(ImGuiCol_ButtonHovered, IM_COL32(68, 82, 129, 255));
			Push(ImGuiCol_ButtonActive, IM_COL32(71, 97, 142, 255));
			Push(ImGuiCol_Tab, IM_COL32(32, 41, 63, 255));
			Push(ImGuiCol_TabSelected, IM_COL32(52, 68, 102, 255));
			Push(ImGuiCol_TabHovered, IM_COL32(72, 88, 129, 255));
			Push(ImGuiCol_TabSelectedOverline, IM_COL32(126, 232, 221, 255));
			Push(ImGuiCol_ScrollbarBg, IM_COL32(0, 0, 0, 0));
			Push(ImGuiCol_ScrollbarGrab, IM_COL32(88, 102, 139, 211));
			Push(ImGuiCol_NavCursor, IM_COL32(126, 232, 221, 230));
		}

		~Palette()
		{
			ImGui::PopStyleColor(count);
		}
	};

	enum class View { Menu, Search, Favorites };
	struct Navigation
	{
		View view = View::Menu;
		char query[96]{};
		bool focus = false;
	};

	static bool Tool(const char* id, const char* icon, const char* hint, float side, bool selected = false)
	{
		const auto p = ImGui::GetCursorScreenPos();
		const bool pressed = ImGui::InvisibleButton(id, {side, side}, ImGuiButtonFlags_EnableNav);
		const bool hover = ImGui::IsItemHovered() || (ImGui::GetIO().NavVisible && ImGui::IsItemFocused());
		auto* dl = ImGui::GetWindowDrawList();
		if (hover || selected)
			dl->AddRectFilled(p, p + ImVec2(side, side), Color(ImGuiCol_Header), side * .14f);
		Icon(dl, icon, p + ImVec2(side, side) * .5f, side * .47f, Color(selected ? ImGuiCol_SliderGrab : ImGuiCol_Text));
		if (hover)
			ImGui::SetTooltip("%s", hint);
		return pressed;
	}

	struct Shortcut
	{
		std::string_view section;
		std::string_view page;
		const char* icon;
	};

	// Reuse the original pages, including their settings and current selections.
	static constexpr Shortcut shortcuts[] = {
	    {"Self", "Weapons", "\xef\x81\x9b"},
	    {"Recovery", "Heists", "\xef\x8e\xa5"},
	    {"Recovery", "Mission Guide", "\xef\x82\xae"},
	    {"Recovery", "Businesses", "\xef\x86\xad"},
	    {"Recovery", "Delivery navigation", "\xef\x93\x97"},
	    {"Settings", "Lua Scripts", "\xef\x84\xa1"},
	};

	static void NavigationRow(const std::shared_ptr<Submenu>& sub, Navigation& nav, bool iconsOnly, const Shortcut* shortcut = nullptr)
	{
		const float em = ImGui::GetFontSize();
		const auto p = ImGui::GetCursorScreenPos();
		const ImVec2 size(std::max(1.f, ImGui::GetContentRegionAvail().x), 1.72f * em);
		auto* dl = ImGui::GetWindowDrawList();
		const char* name = shortcut ? TR(shortcut->page) : TR(sub->m_Name);
		const auto current = sub->GetActiveCategory();
		const Shortcut* selectedShortcut = nullptr;
		for (const auto& entry : shortcuts)
			if (entry.section == sub->m_Name && current && entry.page == current->m_Name)
				selectedShortcut = &entry;
		ImGui::PushID(shortcut ? static_cast<const void*>(shortcut) : static_cast<const void*>(sub.get()));
		if (ImGui::InvisibleButton("##nav", size, ImGuiButtonFlags_EnableNav))
		{
			UIManager::SetActiveSubmenu(sub);
			if (shortcut)
			{
				for (const auto& page : sub->m_Categories)
					if (page && page->m_Name == shortcut->page)
						sub->SetActiveCategory(page);
			}
			else if (selectedShortcut && !sub->m_Categories.empty())
				sub->SetActiveCategory(sub->m_Categories.front());
			nav.view = View::Menu;
		}
		const bool selected = nav.view == View::Menu && UIManager::GetActiveSubmenu() == sub && shortcut == selectedShortcut;
		const bool hover = ImGui::IsItemHovered() || (ImGui::GetIO().NavVisible && ImGui::IsItemFocused());
		if (selected || hover)
			dl->AddRectFilled(p, p + size, Color(selected ? ImGuiCol_SliderGrab : ImGuiCol_HeaderHovered), em * .25f);
		const auto fg = Color(selected ? ImGuiCol_WindowBg : ImGuiCol_Text, selected || hover ? 1.f : .86f);
		const float mid = p.y + size.y * .5f;
		Icon(dl, shortcut ? shortcut->icon : sub->m_Icon.empty() ? "\xef\x84\xae" : sub->m_Icon.c_str(),
		    {p.x + (iconsOnly ? size.x * .5f : em * .98f), mid}, em * .88f, selected ? fg : Color(hover ? ImGuiCol_Text : ImGuiCol_TextDisabled));
		if (!iconsOnly)
		{
			dl->PushClipRect(p, p + size, true);
			dl->AddText({p.x + em * 1.9f, mid - em * .5f}, fg, name);
			dl->PopClipRect();
		}
		if (hover && (iconsOnly || ImGui::CalcTextSize(name).x > size.x - em * 1.9f))
			ImGui::SetTooltip("%s", name);
		ImGui::PopID();
	}

	static void DrawPages(const std::shared_ptr<Submenu>& sub, float width, float h)
	{
		const auto& categories = sub->m_Categories;
		if (categories.empty())
			return;
		const auto found = std::ranges::find(categories, sub->GetActiveCategory());
		const int index = found == categories.end() ? 0 : static_cast<int>(found - categories.begin());
		const int count = static_cast<int>(categories.size());
		const auto counter = std::format("{} / {}", index + 1, count);
		const float counterWidth = ImGui::CalcTextSize(counter.c_str()).x;
		const float selectorW = std::max(h, width - (2 * h + counterWidth + 12.f));
		const auto p = ImGui::GetCursorScreenPos();
		const auto page = categories[index];
		ImGui::SetNextItemWidth(selectorW);
		if (ImGui::BeginCombo("##pages", TR(page->m_Name)))
		{
			for (const auto& cat : categories)
			{
				auto label = Localization::TrWithId(cat->m_Name, cat->m_Name);
				if (ImGui::Selectable(label.c_str(), cat == page))
					sub->SetActiveCategory(cat);
				if (cat == page)
					ImGui::SetItemDefaultFocus();
			}
			ImGui::EndCombo();
		}
		const bool keys = !ImGui::GetIO().WantTextInput && !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup);
		ImGui::SetCursorScreenPos({p.x + selectorW + 6.f, p.y});
		if (Tool("##prev", "\xef\x81\x93", "Page Up", h) || (keys && ImGui::IsKeyPressed(ImGuiKey_PageUp, false)))
			sub->SetActiveCategory(categories[(index + count - 1) % count]);
		const float x = p.x + selectorW + 6.f + h;
		ImGui::GetWindowDrawList()->AddText({x, p.y + (h - ImGui::GetFontSize()) * .5f}, Color(ImGuiCol_TextDisabled), counter.c_str());
		ImGui::SetCursorScreenPos({x + counterWidth, p.y});
		if (Tool("##next", "\xef\x81\x94", "Page Down", h) || (keys && ImGui::IsKeyPressed(ImGuiKey_PageDown, false)))
			sub->SetActiveCategory(categories[(index + 1) % count]);
	}

	const char* CommandSection(std::string_view id)
	{
		if (id.starts_with("cayopericoheist")) return "Cayo Perico Heist";
		if (id.starts_with("apartmentheist")) return "Apartment Heist";
		if (id.starts_with("diamondcasinoheist")) return "Diamond Casino Heist";
		if (id.starts_with("doomsdayheist")) return "Doomsday Heist";
		if (id.starts_with("kortzcenterheist")) return "Kortz Center Heist";
		if (id.starts_with("agencydre")) return "Agency";
		return "";
	}

	static void DrawResults(Navigation& nav)
	{
		const bool favorites = nav.view == View::Favorites;
		const auto lower = [](std::string s) {
			for (char& c : s)
				c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
			return s;
		};
		const auto query = lower(nav.query);
		auto matches = [&](const std::string& title) {
			return lower(title).contains(query) || lower(TR(title)).contains(query);
		};
		bool any = false;
		if (!favorites)
		{
			for (const auto& sub : UIManager::GetSubmenus())
			{
				for (const auto& page : sub->m_Categories)
				{
					if (!matches(sub->m_Name) && !matches(page->m_Name))
						continue;
					if (!any)
						Section(TR("Jump to Page"));
					any = true;
					const auto label = std::format("{}  /  {}", TR(sub->m_Name), TR(page->m_Name));
					if (Row(label.c_str()))
					{
						UIManager::SetActiveSubmenu(sub);
						sub->SetActiveCategory(page);
						nav.view = View::Menu;
						return;
					}
				}
			}
			if (query.empty())
				return;
		}

		std::vector<Command*> results;
		for (auto [hash, cmd] : Commands::GetCommands())
		{
			if (!cmd || cmd->GetLabel().empty() || cmd->GetName().starts_with("$") || cmd->GetName().starts_with("ColorCommand.")
			    || cmd->GetDescription().starts_with("Adjust "))
				continue;
			if (favorites ? Favorites::IsFavorite(hash) : (matches(cmd->GetLabel()) || matches(CommandSection(cmd->GetName())) || lower(cmd->GetName()).contains(query)))
				results.push_back(cmd);
		}
		std::ranges::sort(results, {}, &Command::GetName);
		if (results.empty() && !any)
			ImGui::TextWrapped("%s", favorites ? TR("Right-click any command to add a favorite.") : TR("No matches"));
		std::string_view currentGroup;
		for (auto* cmd : results)
		{
			const char* group = CommandSection(cmd->GetName());
			if (!*group)
				group = favorites ? "Favorites" : "Commands";
			if (group != currentGroup)
			{
				Section(TR(group));
				currentGroup = group;
			}
			auto hash = cmd->GetHash();
			ImGui::PushID(cmd);
			if (dynamic_cast<BoolCommand*>(cmd))
				BoolCommandItem(hash).Draw();
			else if (dynamic_cast<IntCommand*>(cmd))
				IntCommandItem(hash).Draw();
			else if (dynamic_cast<FloatCommand*>(cmd))
				FloatCommandItem(hash).Draw();
			else if (dynamic_cast<ListCommand*>(cmd))
				ListCommandItem(hash).Draw();
			else if (dynamic_cast<StringCommand*>(cmd))
				StringCommandItem(hash).Draw();
			else if (dynamic_cast<PlayerCommand*>(cmd))
				PlayerCommandItem(hash).Draw();
			else if (dynamic_cast<ColorCommand*>(cmd))
				ColorCommandItem(hash).Draw();
			else if (dynamic_cast<Vector3Command*>(cmd))
			{
				// Keep the location picker state while browsing search results.
				static std::unordered_map<joaat_t, Vector3CommandItem> pickers;
				pickers.try_emplace(hash, hash).first->second.Draw();
			}
			else
				CommandItem(hash).Draw();
			ImGui::PopID();
		}
	}
}

namespace YimMenu
{
	void RenderCompactTheme()
	{
		using namespace Compact;
		const auto* vp = ImGui::GetMainViewport();
		if (vp->WorkSize.x <= 0 || vp->WorkSize.y <= 0)
			return;
		SyncColorCommandsToStyle();
		UIManager::SetShowContentWindow(true);
		static Navigation nav;
		const auto& io = ImGui::GetIO();
		const bool noPopup = !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup);
		if (noPopup && io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_K, false))
		{
			nav.view = View::Search;
			nav.focus = true;
		}
		if (noPopup && ImGui::IsKeyPressed(ImGuiKey_Escape, false))
			nav = {};

		const float em = ImGui::GetFontSize();
		const auto limit = vp->WorkSize * .96f;
		const ImVec2 initial(std::min(limit.x, em * 26.5f), std::min(limit.y, em * 32.5f));
		const ImVec2 minimum(std::min(limit.x, em * 19.f), std::min(limit.y, em * 15.f));
		ImGui::SetNextWindowSizeConstraints(minimum, limit);
		ImGui::SetNextWindowSize(initial, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowPos(vp->WorkPos + (vp->WorkSize - initial) * .12f, ImGuiCond_FirstUseEver);
		Palette colors;
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {em * .42f, em * .26f});
		ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, em * .22f);
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {em * .32f, em * .11f});
		// Align full-width rows and their gutters to whole pixels. Fractional
		// padding can make ImGui reserve a horizontal scrollbar at large scales.
		ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, std::max(6.f, std::round(em * .31f)));
		ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize, em * .64f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, em * .42f);
		ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
		const bool shown = ImGui::Begin("##YimCompact", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
		ImGui::PopStyleVar();
		if (shown)
		{
			const auto size = ImGui::GetWindowSize();
			const auto pos = KeepMenuWindowVisible();
			auto* dl = ImGui::GetWindowDrawList();
			const float banner = std::round(std::min({size.y * .2f, size.x * .205f, em * 6.f}));
			const float header = std::round(2.09f * em);
			const float footer = std::round(1.48f * em);
			const float y = banner + header;
			const float body = std::max(1.f, size.y - y - footer);
			ImGui::SetCursorPos({0, 0});
			ImGui::InvisibleButton("##move", {size.x, banner});
			Banner(dl, pos, size.x, banner);
			const bool drag = ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left);
			dl->AddLine(pos + ImVec2(0, y), pos + ImVec2(size.x, y), Color(ImGuiCol_Border));
			const auto& subs = UIManager::GetSubmenus();
			const bool iconsOnly = size.x < em * 23.f;
			const float rail = std::round(em * (iconsOnly ? 2.85f : 7.4f));
			constexpr auto childFlags = ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_NavFlattened;
			ImGui::SetCursorPos({0, y + 1});
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {std::round(em * .32f), std::round(em * .45f)});
			ImGui::PushStyleColor(ImGuiCol_ChildBg, Color(ImGuiCol_WindowBg));
			if (ImGui::BeginChild("##sections", {rail, body - 1}, childFlags))
			{
				ImGui::PushFont(ImGui::GetFont(), std::round(em * .88f));
				ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0, .06f * em});
				for (const auto& sub : subs)
				{
					if (sub)
					{
						NavigationRow(sub, nav, iconsOnly);
						for (const auto& shortcut : shortcuts)
							if (shortcut.section == sub->m_Name && std::ranges::any_of(sub->m_Categories, [&](const auto& page) {
								return page && page->m_Name == shortcut.page;
							}))
								NavigationRow(sub, nav, iconsOnly, &shortcut);
					}
				}
				ImGui::PopStyleVar();
				ImGui::PopFont();
			}
			ImGui::EndChild();
			ImGui::PopStyleColor();
			ImGui::PopStyleVar();

			auto current = UIManager::GetActiveSubmenu();
			const float side = ImGui::GetFrameHeight();
			const float inset = (header - side) * .5f;
			const float searchX = size.x - inset - 2 * side - .2f * em;
			ImGui::SetCursorPos({searchX, banner + inset});
			if (Tool("##search", "\xef\x80\x82", TR("Search features... (Ctrl+K)"), side, nav.view == View::Search))
			{
				nav.view = nav.view == View::Search ? View::Menu : View::Search;
				nav.focus = nav.view == View::Search;
			}
			ImGui::SetCursorPos({size.x - side - inset, banner + inset});
			if (Tool("##star", "\xef\x80\x85", TR("Favorites"), side, nav.view == View::Favorites))
				nav.view = nav.view == View::Favorites ? View::Menu : View::Favorites;
			const float start = em * .6f;
			ImGui::SetCursorPos({start, banner + inset});
			if (nav.view == View::Search)
			{
				if (nav.focus)
				{
					ImGui::SetKeyboardFocusHere();
					nav.focus = false;
				}
				ImGui::SetNextItemWidth(searchX - 2 * start);
				ImGui::InputTextWithHint("##query", TR("Search"), nav.query, sizeof(nav.query));
			}
			else if (nav.view == View::Favorites)
			{
				ImGui::AlignTextToFramePadding();
				ImGui::Text("%s  %zu", TR("Favorites"), Favorites::Count());
			}
			else if (current)
			{
				const float titleEnd = iconsOnly ? start : rail + .35f * em;
				if (!iconsOnly)
				{
					dl->PushClipRect(pos, pos + ImVec2(rail, y), true);
					dl->AddText(pos + ImVec2(start, banner + (header - em) * .5f), Color(ImGuiCol_Text), TR(current->m_Name));
					dl->PopClipRect();
				}
				ImGui::SetCursorPos({titleEnd, banner + inset});
				ImGui::PushID(current.get());
				DrawPages(current, searchX - titleEnd, side);
				ImGui::PopID();
			}

			ImGui::SetCursorPos({rail + 1, y + 1});
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {std::round(em * .45f), std::round(em * .4f)});
			ImGui::PushID(static_cast<int>(nav.view));
			ImGui::PushID(current ? current->GetActiveCategory().get() : nullptr);
			// Let wrapped rows settle after a resize or a vertical scrollbar change.
			// A permanent horizontal scrollbar flag makes ImGui keep the previous
			// content width, so even paragraphs can stay wider than the window.
			auto* layout = ImGui::GetStateStorage();
			const auto overflow = ImGui::GetID("##overflow");
			const auto previousWidth = ImGui::GetID("##width");
			const float width = size.x - rail - 1;
			const int frames = layout->GetFloat(previousWidth) == width ? layout->GetInt(overflow) : 0;
			const auto flags = frames >= 2 ? ImGuiWindowFlags_HorizontalScrollbar : ImGuiWindowFlags_None;
			if (ImGui::BeginChild("##options", {width, body - 1}, childFlags, flags))
			{
				layout->SetFloat(previousWidth, width);
				layout->SetInt(overflow, ImGui::GetScrollMaxX() > 1.f ? std::min(2, frames + 1) : 0);
				Compact::active = true;
				if (nav.view != View::Menu)
					DrawResults(nav);
				else if (current)
					current->Draw();
				Compact::active = false;
			}
			ImGui::EndChild();
			ImGui::PopID();
			ImGui::PopID();
			ImGui::PopStyleVar();
			dl->AddLine(pos + ImVec2(rail, y), pos + ImVec2(rail, y + body), Color(ImGuiCol_Border));
			dl->AddLine(pos + ImVec2(0, y + body), pos + ImVec2(size.x, y + body), Color(ImGuiCol_Border));
			ImGui::PushFont(ImGui::GetFont(), std::round(em * .73f));
			const auto hint = TR("INSERT  |  Ctrl+K Search");
			const auto tip = TR("Right-click for more");
			const float footerY = pos.y + size.y - (footer + ImGui::GetFontSize()) * .5f;
			dl->AddText({pos.x + start, footerY}, Color(ImGuiCol_TextDisabled), hint);
			const float w = ImGui::CalcTextSize(tip).x;
			if (w + ImGui::CalcTextSize(hint).x + em * 3 < size.x)
				dl->AddText({pos.x + size.x - em - w, footerY}, Color(ImGuiCol_TextDisabled), tip);
			ImGui::PopFont();
			if (drag)
				KeepMenuWindowVisible(pos + io.MouseDelta);
		}
		ImGui::End();
		ImGui::PopStyleVar(7);
	}
}
