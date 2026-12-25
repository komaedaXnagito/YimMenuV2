#include "Panel.hpp"
#include "Canvas.hpp"
#include "../CategoryTabs.hpp"
#include "../Compact/Compact.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/commands/HotkeySystem.hpp"
#include "core/frontend/manager/Favorites.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "game/frontend/submenus/Settings/GUISettings.hpp"
#include "game/frontend/submenus/Recovery/BusinessOverview.hpp"
#include <optional>

#include <array>
#include <cstring>
#include <format>
#include <memory>
#include <vector>

namespace YimMenu::Panel
{
	namespace
	{
		BoolCommand _Dense{"paneldense", "Dense spacing", "Use shorter rows and controls in the dual panel."};
		ListCommand _Accent{"panelaccent", "Panel accent", "Choose the highlight color in the dual panel.", {{0, "Mint green"}, {1, "Glacier blue"}, {2, "Violet"}, {3, "Theme colors"}}};
		BoolCommand _Motion{"panelmotion", "Switch animation", "Animate switches in the dual panel.", true};
		BoolCommand _Texture{"paneltexture", "Sidebar texture", "Show contour lines in the space below the navigation.", true};
		thread_local float rowHeight = 0;
		thread_local bool actionTile = false;
		thread_local bool insideCard = false;

		Symbol ActionIcon(std::string_view id)
		{
			if (id == "heal")
				return Symbol::Cross;
			if (id == "cleardamage")
				return Symbol::Brush;
			if (id == "fillinventory")
				return Symbol::Box;
			if (id == "skipcutscene" || id == "skipconversation")
				return Symbol::Fast;
			if (id == "clearwanted")
				return Symbol::Star;
			if (id == "openwardrobe")
				return Symbol::Shirt;
			if (id == "repairvehicle")
				return Symbol::Reload;
			return Symbol::Flash;
		}

		struct Palette
		{
			int colors = 0, vars = 0;
			void color(ImGuiCol idx, C col)
			{
				ImGui::PushStyleColor(idx, col);
				++colors;
			}
			template<typename T>
			void var(ImGuiStyleVar idx, T v)
			{
				ImGui::PushStyleVar(idx, v);
				++vars;
			}
			Palette(float u)
			{
				const int pick = _Accent.GetState();
				const auto accent = pick == 1 ? rgb(0x80bfff) : pick == 2 ? rgb(0xb79bff) :
				    pick == 3                                             ? ImGui::ColorConvertFloat4ToU32(ImGui::GetStyleColorVec4(ImGuiCol_SliderGrab)) :
				                                                            mint;
				color(ImGuiCol_WindowBg, bg);
				color(ImGuiCol_ChildBg, card);
				color(ImGuiCol_Text, white);
				color(ImGuiCol_TextDisabled, sub);
				color(ImGuiCol_PopupBg, well);
				color(ImGuiCol_FrameBg, well);
				color(ImGuiCol_FrameBgHovered, rgb(0x303b47));
				color(ImGuiCol_FrameBgActive, rgb(0x3b4955));
				color(ImGuiCol_Border, rgb(0x37414e));
				color(ImGuiCol_SliderGrab, accent);
				color(ImGuiCol_SliderGrabActive, accent);
				color(ImGuiCol_CheckMark, accent);
				color(ImGuiCol_Header, rgb(0x2a4544));
				color(ImGuiCol_HeaderHovered, rgb(0x34414d));
				color(ImGuiCol_HeaderActive, rgb(0x325052));
				color(ImGuiCol_NavCursor, accent);
				color(ImGuiCol_Separator, edge);
				color(ImGuiCol_Button, rgb(0x28303b));
				color(ImGuiCol_ButtonHovered, rgb(0x36444f));
				color(ImGuiCol_ButtonActive, rgb(0x28544b));
				color(ImGuiCol_Tab, well);
				color(ImGuiCol_TabSelected, rgb(0x304144));
				color(ImGuiCol_TabHovered, rgb(0x36444f));
				color(ImGuiCol_TabSelectedOverline, accent);
				color(ImGuiCol_ScrollbarBg, 0);
				color(ImGuiCol_ScrollbarGrab, rgb(0x475362));
				color(ImGuiCol_ScrollbarGrabHovered, sub);
				color(ImGuiCol_ScrollbarGrabActive, accent);
				color(ImGuiCol_ResizeGrip, rgb(0x667787, 120));
				color(ImGuiCol_ResizeGripHovered, accent);
				color(ImGuiCol_ResizeGripActive, accent);
				color(ImGuiCol_PlotHistogram, rgb(0x246859));
				color(ImGuiCol_TextSelectedBg, (accent & 0xffffff) | 0x55000000);
				var(ImGuiStyleVar_WindowRounding, 14 * u);
				var(ImGuiStyleVar_ChildRounding, 9 * u);
				var(ImGuiStyleVar_WindowBorderSize, 0.f);
				var(ImGuiStyleVar_PopupRounding, 10 * u);
				var(ImGuiStyleVar_FrameRounding, 7 * u);
				var(ImGuiStyleVar_WindowPadding, V(std::round(9 * u), std::round(9 * u)));
				var(ImGuiStyleVar_ItemSpacing, V(std::round(7 * u), std::round(5 * u)));
				var(ImGuiStyleVar_FramePadding, V(8 * u, 6 * u));
				var(ImGuiStyleVar_GrabMinSize, 13 * u);
				var(ImGuiStyleVar_ScrollbarSize, std::max(9.f, std::round(u * 10)));
				var(ImGuiStyleVar_ScrollbarRounding, 6 * u);
			}
			~Palette()
			{
				ImGui::PopStyleVar(vars);
				ImGui::PopStyleColor(colors);
			}
		};
	}

	bool Row(const char* label, bool* value)
	{
		Canvas c;
		const float w = std::max(1.f, (actionTile ? ImGui::CalcItemWidth() : ImGui::GetContentRegionAvail().x) / c.u);
		const char* suffix = std::strstr(label, "###");
		const std::string_view id = suffix ? suffix + 3 : "";
		std::string_view name(label);
		name = name.substr(0, name.find("##"));
		const bool tile = actionTile && !value;
		if (tile)
		{
			// Short display captions only. The source item handles execution,
			// help, favorites and hotkey assignment using its original command ID.
			if (id == "fillinventory")
				name = TR("Refill items");
			if (id == "cleardamage")
				name = TR("Clean up");
			if (id == "skipcutscene")
				name = TR("Skip scene");
			if (id == "openwardrobe")
				name = TR("Wardrobe");
		}
		const float pad = tile ? 10.f : insideCard ? 21.f :
		                                             12.f;
		const float size = tile ? std::clamp(19.f * (w - 57.f) / std::max(1.f, c.measure(name, 19)), 14.f, 19.f) : 20.f;
		const float reserve = value ? 55.f : tile ? 32.f :
		                                            28.f;
		const float wrap = std::max(18.f, w - 2 * pad - reserve);
		const auto bounds = c.body->CalcTextSizeA(c.fs(size), FLT_MAX, wrap * c.u, name.data(), name.data() + name.size());
		const float h = tile ? (_Dense.GetState() ? 48.f : 58.f) : std::max(rowHeight / c.u, bounds.y / c.u + 10.f);
		const auto key = ImGui::GetID(label);
		bool clicked = ImGui::InvisibleButton(label, {std::floor(w * c.u), std::round(h * c.u)}, ImGuiButtonFlags_EnableNav);
		if (clicked && value)
			*value = !*value;
		if (!ImGui::IsItemVisible())
			return clicked;
		bool hover = ImGui::IsItemHovered() || (ImGui::GetIO().NavVisible && ImGui::IsItemFocused());
		if (ImGui::IsItemHovered())
			ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
		const float cy = h * .5f;
		float start = pad;
		if (tile)
		{
			c.fill(0, 0, w, h, ImGui::IsItemActive() ? onbg : hover ? rgb(0x303c45) :
			                                                          well,
			    9);
			c.outline(0, 0, w, h, hover ? c.accent : rgb(0x343d49), 9);
			start = (w - 32.f - bounds.x / c.u) * .5f + 32;
			c.icon(ActionIcon(id), start - 22, cy, hover ? c.accent : rgb(0xb1c0d1), 21, 1.85f);
		}
		else if (hover)
			c.fill(5, 1, w - 10, h - 2, ImGui::IsItemActive() ? rgb(0x313944) : over, 7);
		const auto ink = ImGui::GetColorU32(ImGuiCol_Text, hover ? 1.f : .94f);
		c.d->AddText(c.body, c.fs(size), c.p(start, cy - bounds.y / c.u * .5f), ink, name.data(), name.data() + name.size(), wrap * c.u);
		if (!id.empty() && Favorites::IsFavorite(Joaat(id)) && (tile ? w - 8 : w - pad - reserve) > start + bounds.x / c.u + 22)
			c.icon(Symbol::Star, start + bounds.x / c.u + 16, cy, rgb(0xe3bb78), 14, 2);
		if (value)
		{
			const float ht = _Dense.GetState() ? 20 : 22, wd = _Dense.GetState() ? 36 : 40;
			float t = *value ? 1.f : 0.f;
			if (_Motion.GetState())
			{
				auto* storage = ImGui::GetStateStorage();
				const float old = storage->GetFloat(key, t);
				if (std::abs(old - t) > .001f)
					t = std::lerp(old, t, 1 - std::exp(-32.f * ImGui::GetIO().DeltaTime));
				storage->SetFloat(key, t);
			}
			c.fill(w - pad - wd, cy - ht / 2, wd, ht, *value ? c.accent : hover ? rgb(0x536174) :
			                                                                      rgb(0x414b59),
			    ht / 2);
			c.d->AddCircleFilled(c.p(w - pad - wd + ht / 2 + t * (wd - ht), cy), (ht / 2 - 3) * c.u, *value ? rgb(0x102923) : rgb(0xe6ebf4), 28);
		}
		else if (!tile)
		{
			const float x = w - pad - 7;
			c.line(x - 3, cy - 5, x + 2, cy, hover ? c.accent : sub, 1.7f);
			c.line(x + 2, cy, x - 3, cy + 5, hover ? c.accent : sub, 1.7f);
		}
		return clicked;
	}

	void Section(const char* title)
	{
		Canvas c;
		auto available = ImGui::GetContentRegionAvail().x;
		ImGui::PushFont(c.bold, c.fs(20));
		ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + available);
		ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_SliderGrab), "%s", title);
		ImGui::PopTextWrapPos();
		ImGui::PopFont();
		ImGui::Separator();
	}


	namespace
	{
		struct Card
		{
			const char* title;
			Symbol icon;
			std::vector<UIItem*> items{};
			void (*custom)() = nullptr;
		};

		UIItem* Unwrap(UIItem* item)
		{
			while (auto* condition = dynamic_cast<ConditionalItem*>(item))
			{
				if (!condition->CanDraw())
					return nullptr;
				item = condition->GetChild();
			}
			return item && item->CanDraw() ? item : nullptr;
		}

		void Heading(Canvas& c, float w, const Card& card, bool actions)
		{
			int count = 0, active = 0;
			for (auto* field : card.items)
			{
				if (auto* toggle = dynamic_cast<BoolCommandItem*>(field); toggle && toggle->GetCommand())
				{
					++count;
					active += toggle->GetCommand()->GetState();
				}
			}
			const float size = std::clamp(21.f * (w - 145.f) / std::max(1.f, c.measure(card.title, 21, c.bold)), 14.f, 21.f);
			c.icon(card.icon, 32, 30, c.accent, 23, 1.9f);
			c.d->PushClipRect(c.p(51, 0), c.p(w - (count ? 78.f : 12.f), 59), true);
			c.txt(55, 30, card.title, white, size, c.bold);
			c.d->PopClipRect();
			if (count)
				c.txt(w - 21, 30, std::format("{} / {}", active, count), sub, 17, nullptr, 1);
			if (!actions)
				c.line(20, 58, w - 20, 58, edge);
			ImGui::Dummy({1, c.fs(61)});
		}

		// Draw backgrounds after measuring the live items. The splitter surrounds
		// the whole table, so ImGui can use its own channels inside each cell.
		void Cards(const Card& left, const Card* right = nullptr, bool tiles = false)
		{
			Canvas c;
			float width = std::floor(ImGui::GetContentRegionAvail().x);
			int cols = right ? 2 : 1;
			if (right && width < 528.f * c.u)
			{
				Cards(left);
				Cards(*right);
				return;
			}
			width = std::max(width, 1.f);
			ImDrawListSplitter split;
			split.Split(c.d, 2);
			split.SetCurrentChannel(c.d, 1);
			ImGui::PushID(left.title);
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, V(0, 0));
			ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, V(std::round(10 * c.u), 0));
			constexpr auto tableFlags = ImGuiTableFlags_NoSavedSettings | ImGuiTableFlags_NoPadOuterX | ImGuiTableFlags_SizingStretchSame;
			if (ImGui::BeginTable("##panels", cols, tableFlags, {width, 0}))
			{
				ImGui::TableNextRow();
				for (int col = 0; col < cols; ++col)
				{
					ImGui::TableSetColumnIndex(col);
					const auto& current = col ? *right : left;
					ImGui::PushID(col);
					Canvas block;
					float w = ImGui::GetContentRegionAvail().x / c.u;
					Heading(block, w, current, tiles);
					insideCard = true;
					if (tiles)
					{
						const int n = static_cast<int>(current.items.size());
						int columns = std::clamp(static_cast<int>((w - 26) / 154), 1, n);
						if (columns < n && columns > 3)
							columns = (n + 1) / 2;
						const float gap = 12, cell = (w - 40 + gap) / columns - gap;
						const float h = _Dense.GetState() ? 48 : 58;
						actionTile = true;
						for (int i = 0; i < n; ++i)
						{
							ImGui::SetCursorScreenPos(block.p(20 + (cell + gap) * (i % columns), 61 + (h + gap) * (i / columns)));
							ImGui::PushID(current.items[i]);
							ImGui::PushItemWidth(cell * c.u);
							current.items[i]->Draw();
							ImGui::PopItemWidth();
							ImGui::PopID();
						}
						actionTile = false;
						ImGui::SetCursorScreenPos(block.p(0, 61 + ((n + columns - 1) / columns) * (h + gap) + 8));
						ImGui::Dummy({0, 1});
					}
					else if (current.custom)
					{
						current.custom();
						ImGui::Dummy({0, c.fs(9)});
					}
					else
					{
						bool first = true;
						for (auto* item : current.items)
						{
							if (!first)
							{
								const auto start = ImGui::GetCursorScreenPos();
								c.d->AddLine({start.x + 20 * c.u, start.y}, {start.x + (w - 20) * c.u, start.y}, rgb(0x292f38), std::max(1.f, c.u));
							}
							first = false;
							ImGui::PushID(item);
							item->Draw();
							ImGui::PopID();
						}
						ImGui::Dummy({0, c.fs(7)});
					}
					insideCard = false;
					ImGui::PopID();
				}
				ImGui::EndTable();
			}
			ImGui::PopStyleVar(2);
			ImGui::PopID();
			const float height = (ImGui::GetCursorScreenPos().y - c.oy) / c.u;
			split.SetCurrentChannel(c.d, 0);
			const float w = (width / c.u - 20 * (cols - 1)) / cols;
			for (int i = 0; i < cols; i++)
			{
				const float start = i * (w + 20);
				c.fill(start, 3, w, height, rgb(0, 32), 14);
				c.fill(start, 0, w, height, card, 14);
				c.outline(start, 0, w, height, edge, 14);
			}
			split.Merge(c.d);
			ImGui::Dummy({0, 10 * c.u});
		}

		Symbol GroupIcon(const std::string& title)
		{
			if (title == "Globals" || title == "General")
				return Symbol::Shield;
			if (title == "Movement" || title == "Auto-Drive")
				return Symbol::Run;
			if (title == "Turn Signals")
				return Symbol::Sun;
			if (title == "Tools")
				return Symbol::Flash;
			if (title == "Overlay" || title.find("ESP") != std::string::npos || title == "Interaction devices")
				return Symbol::Eye;
			if (title == "Wanted")
				return Symbol::Star;
			if (title == "Chat")
				return Symbol::People;
			return Symbol::Tune;
		}

		// Only pair groups containing standard, width-aware controls. Keep editors,
		// tables, script-defined panels and nested groups in the full-width flow.
		bool Collect(Group& group, Card& out)
		{
			if (group.GetName().empty())
				return false;
			for (const auto& entry : group.GetItems())
			{
				auto* item = Unwrap(entry.get());
				if (!item)
					continue;
				if (!dynamic_cast<BoolCommandItem*>(item) && !dynamic_cast<CommandItem*>(item)
				    && !dynamic_cast<ListCommandItem*>(item) && !dynamic_cast<IntCommandItem*>(item)
				    && !dynamic_cast<FloatCommandItem*>(item))
					return false;
				out.items.push_back(item);
			}
			return true;
		}

		CommandItem* FindAction(UIItem* entry, std::string_view name)
		{
			auto* item = Unwrap(entry);
			if (auto* button = dynamic_cast<CommandItem*>(item); button && button->GetCommand() && button->GetCommand()->GetName() == name)
				return button;
			if (auto* group = dynamic_cast<Group*>(item))
				for (auto& nested : group->GetItems())
					if (auto* button = FindAction(nested.get(), name))
						return button;
			return nullptr;
		}

		void DrawPage(const std::shared_ptr<Submenu>& subMenu)
		{
			auto page = subMenu->GetActiveCategory();
			if (!page)
				return;
			const auto& items = page->GetItems();
			auto groupByName = [&](std::string_view name) -> Group* {
				for (auto& item : items)
					if (auto* g = dynamic_cast<Group*>(item.get()); g && g->GetName() == name)
						return g;
				return nullptr;
			};
			Group *primary = nullptr, *motion = nullptr, *tools = nullptr, *business = nullptr;
			if (subMenu->m_Name == "Self" && page->m_Name == "Main")
			{
				auto* basics = groupByName("Globals");
				auto* movement = groupByName("Movement");
				auto* utility = groupByName("Tools");
				Card left{TR("Core abilities"), Symbol::Shield}, right{TR("Motion and camera"), Symbol::Run};
				Card actions{TR("Quick actions"), Symbol::Flash}, extra{TR("More settings"), Symbol::Options};
				if (basics && movement && utility && Collect(*basics, left) && Collect(*movement, right))
				{
					primary = basics;
					motion = movement;
					tools = utility;
					std::erase_if(left.items, [&](UIItem* item) {
						auto* toggle = dynamic_cast<BoolCommandItem*>(item);
						if (!toggle || !toggle->GetCommand())
							return false;
						const auto& name = toggle->GetCommand()->GetName();
						if (name != "formatmoney" && name != "mobileradio")
							return false;
						extra.items.push_back(item);
						return true;
					});
					// Reuse the original controls, including their bindings and visibility
					// conditions. Never promote destructive actions into this shortcut strip.
					for (auto id : {"heal", "cleardamage", "fillinventory", "skipcutscene", "clearwanted", "openwardrobe"})
					{
						auto* group = std::string_view(id) == "clearwanted" ? groupByName("Wanted") : utility;
						if (auto* action = FindAction(group, id))
							actions.items.push_back(action);
					}
					for (auto& entry : utility->GetItems())
					{
						if (auto* item = Unwrap(entry.get()); item && std::ranges::find(actions.items, item) == actions.items.end())
							extra.items.push_back(item);
					}
					Cards(left, &right);
					if (!actions.items.empty())
						Cards(actions, nullptr, true);
					if (!extra.items.empty())
						Cards(extra);
				}
			}
			if (subMenu->m_Name == "Recovery" && page->m_Name == "Businesses")
			{
				business = groupByName("Business overview");
				if (business)
				{
					const Card stock{TR("Inventory overview"), Symbol::Chart, {}, Submenus::BusinessOverview::Draw};
					const Card alerts{TR("Inventory alerts"), Symbol::Tune, {}, Submenus::BusinessOverview::DrawPanelAlerts};
					Cards(stock, &alerts);
				}
			}
			std::optional<Card> pending;
			auto flush = [&] {
				if (pending)
				{
					Cards(*pending);
					pending.reset();
				}
			};
			for (const auto& entry : items)
			{
				if (!entry)
					continue;
				auto* group = dynamic_cast<Group*>(entry.get());
				if (group)
				{
					if (group == primary || group == motion || group == tools || group == business)
						continue;
					Card card{TR(group->GetName()), GroupIcon(group->GetName())};
					if (Collect(*group, card))
					{
						if (card.items.empty())
							continue;
						if (pending)
						{
							Cards(*pending, &card);
							pending.reset();
						}
						else
							pending = std::move(card);
						continue;
					}
				}
				flush();
				ImGui::PushID(entry.get());
				entry->Draw();
				ImGui::PopID();
				ImGui::Spacing();
			}
			flush();
		}


		struct Navigation
		{
			char search[128]{};
			bool favorites = false;
			bool reset = false;
			bool expanded = false;
			bool visitedSettings = false;
		};
		struct Destination
		{
			const char* id;
			Symbol symbol;
		};
		constexpr Destination defaults[] = {
		    {"Self", Symbol::Person},
		    {"Vehicle", Symbol::Car},
		    {"Teleport", Symbol::Pin},
		    {"Network", Symbol::Net},
		    {"Players", Symbol::People},
		    {"World", Symbol::Globe},
		    {"Recovery", Symbol::Case},
		    {"Settings", Symbol::Options},
		    {"Debug", Symbol::Debug}};
		Symbol NavSymbol(const std::string& name)
		{
			for (auto& entry : defaults)
				if (entry.id == name)
					return entry.symbol;
			return Symbol::Box;
		}

		void Sidebar(Navigation& nav, float w, float h, bool small)
		{
			Canvas c;
			const auto& all = UIManager::GetSubmenus();
			int count = 0, below = 0;
			auto pinned = [](const auto& sub) {
				return sub->m_Name == "Settings" || sub->m_Name == "Debug";
			};
			for (const auto& sub : all)
				if (sub)
				{
					++count;
					below += pinned(sub);
				}
			const float step = std::clamp(std::floor((h - 108) / (1 + count)), 39.f, 54.f);
			const float itemHeight = step - 6;
			const float margin = small ? 5 : 14;
			const float usable = w - 2 * margin;
			auto navButton = [&](float y, Symbol symbol, const char* title, bool selected, bool fav = false) {
				auto z = c.hit("##nav", margin, y, usable, itemHeight);
				if (z.over)
					ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
				if (selected || z.over)
					c.fill(margin, y, usable, itemHeight, selected ? ((c.accent & 0xffffff) | 0x20000000) : over, 9);
				auto color = selected ? c.accent : z.over ? white :
				                                            rgb(0xb1bbc8);
				if (selected)
					c.fill(margin, y + itemHeight / 2 - 10, 3, 20, c.accent, 1.5f);
				const float mid = y + itemHeight / 2;
				c.icon(symbol, small ? w * .5f : 37, mid, color, 22, 1.8f);
				int badge = fav ? static_cast<int>(Favorites::Count()) : 0;
				const float maxWidth = w - 84 - (badge ? 38.f : 0.f);
				bool clipped = small;
				if (!small)
				{
					auto font = selected ? c.bold : c.body;
					float titleWidth = c.measure(title, 20, font);
					float size = std::clamp(20 * maxWidth / std::max(1.f, titleWidth), 15.f, 20.f);
					clipped = c.measure(title, size, font) > maxWidth;
					c.d->PushClipRect(c.p(60, y), c.p(60 + maxWidth, y + itemHeight), true);
					c.txt(60, mid, title, color, size, font);
					c.d->PopClipRect();
					if (badge)
					{
						c.fill(w - 58, mid - 11, 28, 22, well, 6);
						c.txt(w - 44, mid, badge > 99 ? "99+" : std::to_string(badge), color, 16, c.bold, .5f);
					}
				}
				if (clipped && z.over)
					ImGui::SetTooltip("%s", title);
				return z.click;
			};
			if (navButton(15, Symbol::Star, TR("My favorites"), nav.favorites && !nav.search[0], true))
			{
				nav.expanded = false;
				nav.search[0] = 0;
				nav.favorites = !nav.favorites;
			}
			const float rule = step + 23;
			c.line(margin + 7, rule, w - margin - 7, rule, edge);
			float y = rule + 14;
			const auto buttons = [&](bool atBottom) {
				for (const auto& sub : all)
				{
					if (!sub || pinned(sub) != atBottom)
						continue;
					ImGui::PushID(sub.get());
					auto selected = !nav.search[0] && !nav.favorites && UIManager::GetActiveSubmenu() == sub;
					if (navButton(y, NavSymbol(sub->m_Name), TR(sub->m_Name), selected))
					{
						if (sub->m_Name == "Settings" && !nav.visitedSettings)
						{
							nav.visitedSettings = true;
							if (auto current = sub->GetActiveCategory(); current && current->m_Name == "Hotkeys")
								for (const auto& page : sub->m_Categories)
									if (page && page->m_Name == "GUI")
										sub->SetActiveCategory(page);
						}
						UIManager::SetActiveSubmenu(sub);
						nav.expanded = false;
						nav.search[0] = 0;
						nav.favorites = false;
					}
					ImGui::PopID();
					y += step;
				}
			};
			buttons(false);
			float last = std::max(y + 18, h - below * step - 12);
			if (_Texture.GetState() && !small)
				c.topo(w - 1, y, last - 14);
			c.line(margin + 7, last - 15, w - margin - 7, last - 15, edge);
			y = last;
			buttons(true);
		}

		struct Head
		{
			float height, searchWidth, searchX;
			float tabHeight;
			bool iconOnly = false;
			CategoryTabs tabs;

			Head(Canvas& c, float w, float left, float h, const std::shared_ptr<Submenu>& menu, const Navigation& nav)
			{
				tabHeight = h >= 705 ? 76 : 64;
				searchWidth = std::clamp(w * .217f, 161.f, 282.f);
				float right = w - (w >= 1100 ? 26 : 18) - 50;
				iconOnly = w < 800 && !nav.search[0] && !nav.favorites && !nav.expanded;
				if (iconOnly)
					searchWidth = 38;
				if (w < 540 && (nav.search[0] || nav.expanded))
					searchWidth = std::max(90.f, w - left - 86);
				searchX = right - searchWidth;
				if (menu && !nav.search[0] && !nav.favorites && !nav.expanded)
					tabs.Layout(*menu, (searchX - left - 10) * c.u, (w - left - 16) * c.u,
					    tabHeight * c.u, std::min(.42f * h, h - 125.f) * c.u, c.bold, false);
				if (tabs.Height() > 0)
				{
					height = tabs.Height() / c.u;
					tabHeight = tabs.RowHeight() / c.u;
				}
				else
					height = tabHeight;
			}
		};
		void Header(Canvas& c, Navigation& nav, const Head& head, float left, const std::shared_ptr<Submenu>& current)
		{
			auto& io = ImGui::GetIO();
			bool free = !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup) && !g_HotkeySystem.IsRecording();
			const bool shortcut = free && io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_K, false);
			const bool cancel = free && ImGui::IsKeyPressed(ImGuiKey_Escape, false);
			float top = (head.tabHeight - 38) / 2, x = head.searchX, w = head.searchWidth;
			static bool focus = false;
			if (head.iconOnly)
			{
				auto icon = c.hit("##expand", x, top, 38, 38);
				if (icon.over)
					c.fill(x, top, 38, 38, well, 9);
				c.icon(Symbol::Search, x + 19, top + 19, sub, 20);
				if (icon.click || shortcut)
				{
					focus = true;
					nav.expanded = true;
				}
			}
			else
			{
				if (focus || shortcut)
				{
					ImGui::SetKeyboardFocusHere();
					if (focus)
						nav.search[0] = 0;
					focus = false;
				}
				ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, V(38 * c.u, 9 * c.u));
				ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 10 * c.u);
				ImGui::PushStyleColor(ImGuiCol_FrameBg, rgb(0x20252d));
				ImGui::PushFont(c.body, c.fs(19));
				ImGui::SetCursorScreenPos(c.p(x, top));
				// Reserve a separate hit target for the clear button.
				c.fill(x, top, w, 37, rgb(0x20252d), 10);
				ImGui::SetNextItemWidth((w - ((nav.search[0] || nav.expanded) ? 33.f : 0.f)) * c.u);
				ImGui::InputTextWithHint("##query", TR("Find a feature"), nav.search, sizeof(nav.search), ImGuiInputTextFlags_AutoSelectAll);
				const bool editing = ImGui::IsItemActive();
				ImGui::PopFont();
				ImGui::PopStyleColor();
				ImGui::PopStyleVar(2);
				c.outline(x, top, w, 37, editing ? c.accent : edge, 10);
				c.icon(Symbol::Search, x + 19, top + 18.5f, editing ? c.accent : muted, 19, 1.9f);
				if (nav.search[0] || nav.expanded)
				{
					auto close = c.hit("##clear", x + w - 33, top, 33, 37);
					if (close.click)
					{
						nav.search[0] = 0;
						nav.expanded = false;
					}
					c.icon(Symbol::Close, x + w - 17, top + 18.5f, close.over ? white : muted, 18);
				}
				else if (!editing && w >= 214)
				{
					c.fill(x + w - 60, top + 7.5f, 51, 22, rgb(0x2c323c), 5);
					c.txt(x + w - 34.5f, top + 18.5f, "Ctrl K", sub, 15, nullptr, .5f);
				}
			}
			// InputText restores its edit buffer when it handles Escape.
			// Clear the search after it has finished processing the key.
			if (cancel)
			{
				nav.expanded = false;
				nav.search[0] = 0;
				nav.favorites = false;
				focus = false;
			}
			const float tools = x + w + 12;
			auto btn = c.hit("##density", tools, top, 38, 38);
			if (btn.click)
				_Dense.SetState(!_Dense.GetState());
			if (btn.over)
			{
				ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
				if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
					ImGui::SetTooltip("%s", _Dense.GetState() ? TR("Use standard spacing") : TR("Use dense spacing"));
			}
			c.fill(tools, top, 38, 38, btn.over ? over : _Dense.GetState() ? onbg :
			                                                                 well,
			    9);
			c.icon(Symbol::Tune, tools + 19, top + 19, _Dense.GetState() ? c.accent : sub, 21);

			if (nav.expanded || nav.search[0] || nav.favorites)
			{
				if (x - left > 105)
					c.txt(left, head.tabHeight / 2, (nav.search[0] || nav.expanded) ? TR("Search matches") : TR("My favorites"), white, 21, c.bold);
				return;
			}
			if (current)
				head.tabs.Draw(*current, c.p(left, 0), free);
		}


		void Render()
		{
			static Navigation nav;
			const V viewport = ImGui::GetMainViewport()->WorkSize;
			if (viewport.x <= 0 || viewport.y <= 0)
				return;
			UIManager::SetShowContentWindow(true);
			// On exceptionally small viewports, fit the navigation and at least one row.
			// Never modify the saved font preference.
			const float size = std::min({ImGui::GetFontSize(), viewport.x / 21.5f, viewport.y / 12.f}), u = size / 20;
			const V limit = viewport * .96f;
			const V minimum{std::min(limit.x, 715 * u), std::min(limit.y, 500 * u)};
			const V initial{std::min(limit.x, 1280 * u), std::min(limit.y, 820 * u)};
			const auto condition = nav.reset ? ImGuiCond_Always : ImGuiCond_FirstUseEver;
			nav.reset = false;
			ImGui::SetNextWindowSizeConstraints(minimum, limit);
			ImGui::SetNextWindowSize(initial, condition);
			ImGui::SetNextWindowPos(ImGui::GetMainViewport()->WorkPos + viewport * .5f, condition, V(.5f, .5f));
			if (_Accent.GetState() == 3)
				SyncColorCommandsToStyle();
			Palette theme(u);
			ImGui::PushFont(Menu::Font::g_PanelFont ? Menu::Font::g_PanelFont : ImGui::GetFont(), size);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, V(0, 0));
			const bool shown = ImGui::Begin("##PanelWindow", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoCollapse);
			ImGui::PopStyleVar();
			if (shown)
			{
				Canvas c(KeepMenuWindowVisible());
				const float W = ImGui::GetWindowWidth() / u, H = ImGui::GetWindowHeight() / u;
				const bool small = W < 720;
				const float side = small ? 62 : W >= 1100 ? 211 :
				                                            184;
				const float gutter = W > 1100 ? 26 : 16, left = side + gutter;
				const float footer = H >= 680 ? 48 : H >= 465 ? 36 :
				                                                0;
				const float margin = H > 700 ? 22 : 12;
				const auto current = UIManager::GetActiveSubmenu();
				Head head(c, W, left, H, current, nav);
				float header = head.height;
				c.fill(0, 0, side, H, rail, 12);
				c.fill(side, 0, W - side, header, rail);
				c.line(side, 0, side, H, edge);
				c.line(0, header, W, header, edge);
				const auto move = c.hit("##drag", 0, 0, side, header);
				const bool drag = move.pressed && ImGui::IsMouseDragging(ImGuiMouseButton_Left);
				if (move.over && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
					nav.reset = true;
				if (move.over && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
					ImGui::SetTooltip("%s", TR("Drag the logo to move. Double-click to restore the window."));
				c.logo(small ? 14 : 23, header / 2 - 15);
				if (!small)
				{
					c.txt(66, header / 2 - 1, "YimMenu", white, side >= 200 ? 30 : 27, c.display);
					c.txt(side - 19, header / 2 + 1, "V2", c.accent, 16, c.display, 1);
				}
				constexpr auto childFlags = ImGuiChildFlags_NavFlattened;
				ImGui::SetCursorScreenPos(c.p(0, header + 1));
				if (ImGui::BeginChild("##rail", {std::round((side - 1) * u), std::max(1.f, std::round((H - header - 1) * u))}, childFlags, ImGuiWindowFlags_NoBackground))
				{
					Sidebar(nav, ImGui::GetContentRegionAvail().x / u, H - header - 1, small);
				}
				ImGui::EndChild();
				Header(c, nav, head, left, current);
				const auto y = header + margin;
				const float available = std::max(1.f, (H - y - footer - 8) * u);
				rowHeight = std::round((_Dense.GetState() ? 39.f : std::clamp(std::floor((H - 388) / 8), 40.f, 56.f)) * u);
				const bool searching = nav.search[0] || nav.expanded;
				ImGui::SetCursorScreenPos(c.p(left, y));
				ImGui::PushID(searching ? 1 : nav.favorites ? 2 :
				                                              0);
				ImGui::PushID(!searching && !nav.favorites && current ? current->GetActiveCategory().get() : nullptr);
				// Keep horizontal scrolling for legacy editors only when their controls
				// still exceed the available width after layout has settled.
				auto* layout = ImGui::GetStateStorage();
				const auto overflow = ImGui::GetID("##overflow"), previousWidth = ImGui::GetID("##width");
				const float width = std::floor((W - left - gutter) * u);
				const int frames = layout->GetFloat(previousWidth) == width ? layout->GetInt(overflow) : 0;
				int flags = ImGuiWindowFlags_NoBackground;
				if (frames >= 2)
					flags |= ImGuiWindowFlags_HorizontalScrollbar;
				if (ImGui::BeginChild("##body", {std::max(1.f, width), available}, childFlags, flags))
				{
					layout->SetFloat(previousWidth, width);
					layout->SetInt(overflow, ImGui::GetScrollMaxX() > 1.f ? std::min(2, frames + 1) : 0);
					Compact::active = Compact::wide = true;
					if (searching || nav.favorites)
					{
						if (Compact::DrawResults(!searching && nav.favorites, nav.search))
						{
							nav.search[0] = 0;
							nav.expanded = nav.favorites = false;
						}
					}
					else if (current)
						DrawPage(current);
					Compact::wide = Compact::active = false;
				}
				ImGui::EndChild();
				ImGui::PopID();
				ImGui::PopID();
				if (footer > 0)
				{
					c.line(left, H - footer, W - gutter, H - footer, edge);
					const float mid = H - footer * .5f;
					c.d->AddCircleFilled(c.p(left + 5, mid), 4 * u, c.accent);
					c.txt(left + 18, mid, TR("Dual panel"), muted, 17);
					auto hint = TR("Right-click to favorite    ·    PgUp / PgDn to switch tabs");
					if (c.measure(hint, 17) + 145 < W - left - gutter)
						c.txt(W - gutter, mid, hint, muted, 17, c.body, 1);
				}
				if (drag)
					KeepMenuWindowVisible(ImGui::GetWindowPos() + ImGui::GetIO().MouseDelta);
			}
			ImGui::End();
			ImGui::PopFont();
		}
	}
}
namespace YimMenu
{
	void RenderPanelTheme()
	{
		Panel::Render();
	}
	float Compact::RowHeight()
	{
		return Panel::rowHeight;
	}
	void Compact::FavoriteStar(ImVec2 center)
	{
		Panel::Canvas canvas(center);
		canvas.icon(Panel::Symbol::Star, 0, 0, Panel::rgb(0xe3bb78), 14, 2);
	}
}
