#include "Compact.hpp"
#include "../CategoryTabs.hpp"
#include "core/commands/HotkeySystem.hpp"
#include "../Panel/Panel.hpp"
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
#include <optional>
#include <tuple>
#include <unordered_set>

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
		if (wide)
			return Panel::Row(label, value);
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
		if (wide)
			return Panel::Section(title);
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
			{
				ImGui::SameLine(0, 0);
				ImGui::SetCursorPosX(x + avail - width);
			}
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

	bool DrawResults(bool favorites, const char* search)
	{
		const auto lower = [](std::string text) {
			for (char& c : text)
				if (c >= 'A' && c <= 'Z')
					c = static_cast<char>(c - 'A' + 'a');
			return text;
		};
		const std::string_view input = search && !favorites ? search : "";
		const auto first = input.find_first_not_of(' ');
		const auto query = first == std::string_view::npos ? std::string{} : lower(std::string(input.substr(first)));
		const bool chinese = Localization::IsChinese();
		// Allow the section and feature names to be typed together, in any order.
		const auto matches = [&](std::string_view keywords) {
			std::string_view rest = query;
			while (!rest.empty())
			{
				const auto end = rest.find(' ');
				if (!keywords.contains(rest.substr(0, end)))
					return false;
				if (end == std::string_view::npos)
					break;
				rest.remove_prefix(end + 1);
			}
			return true;
		};

		struct Entry
		{
			joaat_t hash;
			std::string name, title, keywords;
			std::string_view section;
			std::optional<std::string> label;
		};
		struct SearchCache
		{
			std::optional<std::uint64_t> revision;
			bool chinese = false, favorites = false;
			std::string query;
			std::vector<std::string> saved;
			std::vector<Entry> entries;
			std::vector<std::size_t> matches;
			std::unordered_map<joaat_t, Vector3CommandItem> pickers;
		};
		static SearchCache cache;
		const bool changed = cache.favorites != favorites || cache.query != query;
		if (changed || (!query.empty() && cache.chinese != chinese))
		{
			ImGui::SetScrollX(0.f);
			ImGui::SetScrollY(0.f);
		}

		// Script pages can be attached at runtime. Always use their current
		// shared pointers, and scope translated labels to their unique page.
		bool any = false;
		if (!favorites)
		{
			for (const auto& sub : UIManager::GetSubmenus())
			{
				if (!sub)
					continue;
				const auto prefix = std::format("{}  /  ", TR(sub->m_Name));
				const auto sectionKey = query.empty() ? std::string{} : lower(sub->m_Name + "\n" + prefix);
				const bool wholeSection = matches(sectionKey);
				for (const auto& page : sub->m_Categories)
				{
					if (!page || (!wholeSection && !matches(lower(sectionKey + page->m_Name + "\n" + TR(page->m_Name)))))
						continue;
					if (!any)
						Section(TR("Jump to Page"));
					any = true;
					const auto label = prefix + TR(page->m_Name);
					ImGui::PushID(page.get());
					const bool jump = Row(label.c_str());
					ImGui::PopID();
					if (jump)
					{
						UIManager::SetActiveSubmenu(sub);
						sub->SetActiveCategory(page);
						return true;
					}
				}
			}
			if (query.empty())
			{
				cache.query.clear();
				cache.favorites = false;
				return false;
			}
		}

		// Translate and sort once per language/registry change. Keep IDs and
		// owned strings rather than command pointers in the search index.
		const auto revision = Commands::Revision();
		const bool rebuild = cache.revision != revision || cache.chinese != chinese;
		if (rebuild)
		{
			cache.revision = revision;
			cache.chinese = chinese;
			cache.entries.clear();
			cache.pickers.clear();
			for (const auto& [hash, cmd] : Commands::GetCommands())
			{
				if (!cmd || cmd->GetLabel().empty() || cmd->GetName().starts_with("$") || cmd->GetName().starts_with("ColorCommand.")
				    || cmd->GetDescription().starts_with("Adjust "))
					continue;
				const auto& name = cmd->GetName();
				const auto& label = cmd->GetLabel();
				const auto section = CommandSection(name);
				auto title = Localization::TrWithId(label);
				if (auto suffix = title.find("##"); suffix != std::string::npos)
					title.resize(suffix);
				if (title.empty())
					continue;
				auto keywords = lower(std::format("{}\n{}\n{}\n{}\n{}", name, label, title, section, TR(section)));
				cache.entries.push_back({hash, name, std::move(title), std::move(keywords), section, std::nullopt});
			}
			std::ranges::sort(cache.entries, [](const Entry& a, const Entry& b) {
				return std::tie(a.section, a.title, a.name) < std::tie(b.section, b.title, b.name);
			});
			// Identical translated titles within the same group need a visible
			// distinction as well as independent ImGui IDs.
			for (std::size_t i = 1; i < cache.entries.size(); ++i)
			{
				auto& previous = cache.entries[i - 1];
				auto& entry = cache.entries[i];
				if (previous.section == entry.section && previous.title == entry.title)
				{
					previous.label = std::format("{} · {}", previous.title, previous.name);
					entry.label = std::format("{} · {}", entry.title, entry.name);
				}
			}
		}

		// One snapshot replaces a lock per registered command on every frame.
		auto saved = favorites ? Favorites::GetAll() : std::vector<std::string>{};
		if (changed || rebuild || saved != cache.saved)
		{
			cache.favorites = favorites;
			cache.query = query;
			cache.saved = std::move(saved);
			cache.matches.clear();
			const std::unordered_set<std::string_view> names(cache.saved.begin(), cache.saved.end());
			for (std::size_t i = 0; i < cache.entries.size(); ++i)
			{
				const auto& entry = cache.entries[i];
				if (favorites ? names.contains(entry.name) : matches(entry.keywords))
					cache.matches.push_back(i);
			}
		}
		if (cache.matches.empty() && !any)
			ImGui::TextWrapped("%s", favorites ? TR("Right-click any command to add a favorite.") : TR("No matches"));

		std::string_view currentGroup;
		for (auto index : cache.matches)
		{
			if (Commands::Revision() != revision)
				break;
			const auto& entry = cache.entries[index];
			const auto hash = entry.hash;
			auto* cmd = Commands::GetCommand(hash);
			if (!cmd || cmd->GetName() != entry.name)
				continue;
			const auto group = entry.section.empty() ? std::string_view(favorites ? "Favorites" : "Commands") : entry.section;
			if (group != currentGroup)
			{
				Section(TR(group));
				currentGroup = group;
			}

			ImGui::PushID(static_cast<int>(hash));
			if (dynamic_cast<BoolCommand*>(cmd))
				BoolCommandItem(hash, entry.label).Draw();
			else if (dynamic_cast<IntCommand*>(cmd))
				IntCommandItem(hash, entry.label).Draw();
			else if (dynamic_cast<FloatCommand*>(cmd))
				FloatCommandItem(hash, entry.label).Draw();
			else if (dynamic_cast<ListCommand*>(cmd))
				ListCommandItem(hash, entry.label).Draw();
			else if (dynamic_cast<StringCommand*>(cmd))
				StringCommandItem(hash, entry.label).Draw();
			else if (dynamic_cast<PlayerCommand*>(cmd))
				PlayerCommandItem(hash, entry.label).Draw();
			else if (dynamic_cast<ColorCommand*>(cmd))
				ColorCommandItem(hash, entry.label).Draw();
			else if (dynamic_cast<Vector3Command*>(cmd))
				cache.pickers.try_emplace(hash, hash, entry.label).first->second.Draw();
			else
				CommandItem(hash, entry.label).Draw();
			ImGui::PopID();
		}
		return false;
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
		const bool noPopup = !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup) && !g_HotkeySystem.IsRecording();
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
			const auto current = UIManager::GetActiveSubmenu();
			const bool iconsOnly = size.x < em * 23.f;
			const float rail = std::round(em * (iconsOnly ? 2.85f : 7.4f));
			const float footer = std::round(1.48f * em);
			const float start = em * .6f;
			const float side = ImGui::GetFrameHeight();
			const float single = std::round(2.09f * em);
			const float inset = (single - side) * .5f;
			const float searchX = size.x - inset - 2 * side - .2f * em;
			// Give the page names priority over a redundant section caption.
			const bool title = !iconsOnly && current && (current->m_Categories.size() <= 4 || size.x >= 36 * em);
			const float tabsX = title ? rail + .35f * em : start;
			CategoryTabs tabs;
			if (current && nav.view == View::Menu)
				tabs.Layout(*current, searchX - tabsX - .25f * em, size.x - tabsX - start, single,
				    std::min(size.y * .38f, size.y - banner - footer - 3 * em), ImGui::GetFont(), true);
			const float header = std::max(single, tabs.Height());
			const float firstRow = tabs.RowHeight() > 0 ? tabs.RowHeight() : single;
			const float y = banner + header;
			const float body = std::max(1.f, size.y - y - footer);
			ImGui::SetCursorPos({0, 0});
			ImGui::InvisibleButton("##move", {size.x, banner});
			Banner(dl, pos, size.x, banner);
			const bool drag = ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left);
			dl->AddLine(pos + ImVec2(0, y), pos + ImVec2(size.x, y), Color(ImGuiCol_Border));
			const auto& subs = UIManager::GetSubmenus();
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

			const float toolY = banner + (firstRow - side) * .5f;
			ImGui::SetCursorPos({searchX, toolY});
			if (Tool("##search", "\xef\x80\x82", TR("Search features... (Ctrl+K)"), side, nav.view == View::Search))
			{
				nav.view = nav.view == View::Search ? View::Menu : View::Search;
				nav.focus = nav.view == View::Search;
			}
			ImGui::SetCursorPos({size.x - side - inset, toolY});
			if (Tool("##star", "\xef\x80\x85", TR("Favorites"), side, nav.view == View::Favorites))
				nav.view = nav.view == View::Favorites ? View::Menu : View::Favorites;
			ImGui::SetCursorPos({start, toolY});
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
				if (title)
				{
					dl->PushClipRect(pos, pos + ImVec2(rail, y), true);
					dl->AddText(pos + ImVec2(start, banner + (header - em) * .5f), Color(ImGuiCol_TextDisabled), TR(current->m_Name));
					dl->PopClipRect();
					const float margin = std::round(.42f * em);
					dl->AddLine(pos + ImVec2(rail, banner + margin), pos + ImVec2(rail, y - margin), Color(ImGuiCol_Border));
				}
				tabs.Draw(*current, pos + ImVec2(tabsX, banner), noPopup);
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
				{
					if (DrawResults(nav.view == View::Favorites, nav.query))
						nav.view = View::Menu;
				}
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
