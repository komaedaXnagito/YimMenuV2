#pragma once
#include "game/frontend/Menu.hpp"

#include <imgui.h>
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <string_view>

namespace YimMenu::Panel
{
	using V = ImVec2;
	using C = ImU32;
	constexpr C rgb(int n, int a = 255)
	{
		return IM_COL32(n >> 16, (n >> 8) & 255, n & 255, a);
	}
	constexpr C bg = rgb(0x101318), rail = rgb(0x15191f), card = rgb(0x1b2027), edge = rgb(0x2b313a),
	            white = rgb(0xf0f4f8), text = rgb(0xd8dfe8), sub = rgb(0xa1acbb), muted = rgb(0x8995a7),
	            mint = rgb(0x58e3bc), onbg = rgb(0x1b3634), over = rgb(0x272e37), well = rgb(0x242a33);

	enum class Symbol
	{
		Person,
		Car,
		Pin,
		Net,
		People,
		Globe,
		Case,
		Options,
		Debug,
		Star,
		Search,
		Close,
		Tune,
		Shield,
		Run,
		Flash,
		Cross,
		Box,
		Fast,
		Shirt,
		Drop,
		Brush,
		Sun,
		Music,
		Down,
		Check,
		Up,
		Eye,
		Clock,
		Reload,
		Back,
		Arrows,
		Chart,
		Plus,
		Minus,
		Map
	};

	// Logical units follow the selected menu font, not the desktop DPI.
	struct Canvas
	{
		ImDrawList* d = ImGui::GetWindowDrawList();
		ImFont* body = ImGui::GetFont();
		ImFont* bold = Menu::Font::g_PanelBold ? Menu::Font::g_PanelBold : body;
		ImFont* display = Menu::Font::g_PanelBrand ? Menu::Font::g_PanelBrand : bold;
		float u = ImGui::GetFontSize() / 20.f;
		float ox, oy;
		C accent = ImGui::GetColorU32(ImGuiCol_SliderGrab);
		explicit Canvas(V origin = ImGui::GetCursorScreenPos()) :
		    ox(origin.x),
		    oy(origin.y)
		{
		}
		V p(float x, float y)
		{
			return {ox + std::round(x * u), oy + std::round(y * u)};
		}
		void fill(float x, float y, float w, float h, C col, float r = 0)
		{
			d->AddRectFilled(p(x, y), p(x + w, y + h), col, r * u);
		}
		void outline(float x, float y, float w, float h, C col, float r)
		{
			d->AddRect(p(x, y), p(x + w, y + h), col, r * u, 0, std::max(1.f, .9f * u));
		}
		void line(float x, float y, float xx, float yy, C c, float k = 1)
		{
			d->AddLine(p(x, y), p(xx, yy), c, std::max(1.f, u * k));
		}
		float fs(float px)
		{
			return std::round(u * px);
		}
		float measure(std::string_view s, float px = 20, ImFont* f = nullptr)
		{
			return (f ? f : body)->CalcTextSizeA(fs(px), FLT_MAX, 0, s.data(), s.data() + s.size()).x / u;
		}
		void txt(float x, float cy, std::string_view s, C c = text, float px = 20, ImFont* f = nullptr, float align = 0)
		{
			if (!f)
				f = body;
			float size = fs(px);
			d->AddText(f, size, p(x - (align ? measure(s, px, f) * align : 0), cy - size / u * .515f), c, s.data(), s.data() + s.size());
		}
		struct Hit
		{
			bool over, pressed, click, right;
		};
		Hit hit(const char* id, float x, float y, float w, float h)
		{
			ImGui::SetCursorScreenPos(p(x, y));
			bool click = ImGui::InvisibleButton(id, V(w * u, h * u), ImGuiButtonFlags_EnableNav);
			return {ImGui::IsItemHovered() || (ImGui::IsItemFocused() && ImGui::GetIO().NavVisible), ImGui::IsItemActive(), click, ImGui::IsItemClicked(ImGuiMouseButton_Right)};
		}

		void icon(Symbol sym, float x, float y, C c, float size = 22, float weight = 1.7f)
		{
			using enum Symbol;
			auto q = [&](float a, float b) {
				return V{ox + u * (x + (a - 12) * size / 24), oy + u * (y + (b - 12) * size / 24)};
			};
			const float k = std::max(1.f, u * weight * size / 24);
			auto seg = [&](float a, float b, float v, float w) {
				d->AddLine(q(a, b), q(v, w), c, k);
			};
			auto circ = [&](float a, float b, float r) {
				d->AddCircle(q(a, b), r * size * u / 24, c, 32, k);
			};
			auto disk = [&](float a, float b, float r) {
				d->AddCircleFilled(q(a, b), r * size * u / 24, c, 24);
			};
			auto rect = [&](float a, float b, float v, float w, float r) {
				d->AddRect(q(a, b), q(v, w), c, r * size * u / 24, 0, k);
			};
			auto path = [&](std::initializer_list<float> coords, bool close = false) {
				auto i = coords.begin();
				while (i != coords.end())
				{
					float a = *i++;
					float b = *i++;
					d->PathLineTo(q(a, b));
				}
				d->PathStroke(c, close ? ImDrawFlags_Closed : 0, k);
			};
			auto arc = [&](int a, int b, float r, float v, float w) {
				d->PathArcTo(q(a, b), r * u * size / 24, v, w, 26);
				d->PathStroke(c, 0, k);
			};
			auto person = [&](float a) {
				circ(a, 7.3f, 4);
				path({a - 7, 21, a - 7, 19, a - 6.4f, 17, a - 5, 15.6f, a - 3, 15, a + 3, 15, a + 5, 15.6f, a + 6.4f, 17, a + 7, 19, a + 7, 21});
			};
			switch (sym)
			{
			case Person: person(12); break;
			case People:
				person(9.6f);
				arc(16, 7, 3.8f, -1.45f, 1.35f);
				path({17, 15.2f, 20, 16.5f, 21.5f, 19, 21.5f, 21});
				break;
			case Car:
				rect(2, 10, 22, 18, 2);
				path({4, 10, 6, 5, 7.5f, 4, 16.5f, 4, 18, 5, 20, 10});
				seg(4, 18, 4, 21);
				seg(20, 18, 20, 21);
				seg(5, 13.6f, 8, 13.6f);
				seg(16, 13.6f, 19, 13.6f);
				break;
			case Pin:
				arc(12, 10, 7.6f, 2.52f, 6.9f);
				path({5.8f, 14.2f, 9, 18.7f, 12, 21.5f, 15, 18.7f, 18.2f, 14.2f});
				circ(12, 10, 2.7f);
				break;
			case Net:
				arc(12, 20, 16, 4.03f, 5.39f);
				arc(12, 20, 11, 4, 5.42f);
				arc(12, 20, 6, 3.98f, 5.44f);
				disk(12, 19.8f, 1.45f);
				break;
			case Globe:
				circ(12, 12, 9.5f);
				seg(2.7f, 12, 21.3f, 12);
				d->PathEllipticalArcTo(q(12, 12), {size * u * .173f, size * u * .384f}, 0, 0, 6.2831853f, 38);
				d->PathStroke(c, 0, k);
				break;
			case Case:
				rect(2, 6.5f, 22, 20.5f, 2);
				path({8, 6.5f, 8, 4, 9, 3, 15, 3, 16, 4, 16, 6.5f});
				path({2, 11, 7, 13, 17, 13, 22, 11});
				seg(12, 11.5f, 12, 15);
				break;
			case Options:
				circ(12, 12, 3.1f);
				for (int i = 0; i < 48; ++i)
				{
					float t = i * 6.2831853f / 48, r = i % 6 < 3 ? 10.05f : 8.15f;
					d->PathLineTo(q(12 + r * cosf(t), 12 + r * sinf(t)));
				}
				d->PathStroke(c, ImDrawFlags_Closed, k);
				break;
			case Debug:
				path({8, 6, 2.5f, 12, 8, 18});
				path({16, 6, 21.5f, 12, 16, 18});
				seg(14, 3, 10, 21);
				break;
			case Star:
				for (int i = 0; i < 10; ++i)
				{
					float r = i % 2 ? 5.3f : 10.3f, t = i * .62831853f - 1.5708f;
					d->PathLineTo(q(12 + r * cosf(t), 12 + r * sinf(t)));
				}
				d->PathStroke(c, ImDrawFlags_Closed, k);
				break;
			case Search:
				circ(10.6f, 10.6f, 7);
				seg(15.7f, 15.7f, 21, 21);
				break;
			case Close:
				seg(6, 6, 18, 18);
				seg(6, 18, 18, 6);
				break;
			case Tune:
				for (float j : {6.f, 12.f, 18.f})
				{
					float a = j == 12 ? 15 : 8;
					seg(3, j, a - 2, j);
					seg(a + 2, j, 21, j);
					circ(a, j, 2.05f);
				}
				break;
			case Shield:
				path({12, 2, 20, 5, 20, 11, 19, 15, 16, 19, 12, 21.5f, 8, 19, 5, 15, 4, 11, 4, 5}, true);
				path({8.8f, 11.5f, 11, 14, 15.8f, 9});
				break;
			case Run:
				disk(16, 3.8f, 2.15f);
				path({4, 10, 7.8f, 7, 13, 7.3f, 16.9f, 11, 21, 11});
				path({13, 8, 10.1f, 13.1f, 15, 16.3f, 14.2f, 22});
				path({9, 15, 6.7f, 18.6f, 1.5f, 18.6f});
				break;
			case Flash: path({13.7f, 2, 4, 14, 11, 14, 10.3f, 22, 20, 9.7f, 13, 9.7f}, true); break;
			case Cross: path({9, 3, 15, 3, 15, 9, 21, 9, 21, 15, 15, 15, 15, 21, 9, 21, 9, 15, 3, 15, 3, 9, 9, 9}, true); break;
			case Box:
				path({12, 2, 21, 7, 21, 17, 12, 22, 3, 17, 3, 7}, true);
				path({3, 7, 12, 12, 21, 7});
				seg(12, 12, 12, 22);
				seg(7.5f, 4.5f, 16.5f, 9.5f);
				break;
			case Fast:
				path({3, 5, 11, 12, 3, 19}, true);
				path({12, 5, 20, 12, 12, 19}, true);
				break;
			case Shirt: path({8, 3, 10, 5, 14, 5, 16, 3, 22, 6, 20, 11, 17, 10, 17, 21, 7, 21, 7, 10, 4, 11, 2, 6}, true); break;
			case Drop:
				path({12, 2, 6, 10, 5, 13, 5, 16, 7, 19, 10, 21, 14, 21, 17, 19, 19, 16, 19, 13, 18, 10}, true);
				path({8.5f, 14, 9, 16, 11, 17.2f});
				break;
			case Brush:
				path({10, 5, 12, 11, 18, 13, 12, 15, 10, 21, 8, 15, 2, 13, 8, 11}, true);
				seg(18, 2, 18, 9);
				seg(14.5f, 5.5f, 21.5f, 5.5f);
				break;
			case Sun:
				circ(12, 12, 4.5f);
				for (int i = 0; i < 8; i++)
				{
					float t = i * .7854f;
					seg(12 + 7 * cosf(t), 12 + 7 * sinf(t), 12 + 10 * cosf(t), 12 + 10 * sinf(t));
				}
				break;
			case Music:
				path({8, 17, 8, 6, 20, 3, 20, 15});
				circ(5.5f, 17, 2.6f);
				circ(17.5f, 15, 2.6f);
				break;
			case Down: path({5.5f, 9, 12, 15, 18.5f, 9}); break;
			case Up: path({5.5f, 15, 12, 9, 18.5f, 15}); break;
			case Check: path({4, 12, 9.5f, 17.5f, 20, 6.5f}); break;
			case Eye:
				path({2, 12, 6, 7, 9, 5.4f, 15, 5.4f, 18, 7, 22, 12, 18, 17, 15, 18.6f, 9, 18.6f, 6, 17}, true);
				circ(12, 12, 3);
				break;
			case Clock:
				circ(12, 12, 9);
				path({12, 6.5f, 12, 12, 16.5f, 14});
				break;
			case Reload:
				arc(12, 12, 8.8f, -2.62f, 2.9f);
				path({3, 3, 3.8f, 8, 9, 7});
				break;
			case Back: path({14, 5, 7, 12, 14, 19}); break;
			case Arrows:
				path({3, 7, 21, 7, 17, 3});
				path({21, 17, 3, 17, 7, 21});
				break;
			case Chart:
				seg(5, 20, 5, 12);
				seg(12, 20, 12, 4);
				seg(19, 20, 19, 8);
				break;
			case Plus: seg(12, 5, 12, 19); [[fallthrough]];
			case Minus: seg(5, 12, 19, 12); break;
			case Map:
				path({3, 6, 9, 3, 15, 6, 21, 3, 21, 18, 15, 21, 9, 18, 3, 21}, true);
				seg(9, 3, 9, 18);
				seg(15, 6, 15, 21);
				break;
			}
		}

		void logo(float x, float y)
		{
			auto tip = [&](std::initializer_list<V> v, C col) {
				for (auto e : v)
					d->PathLineTo(p(x + e.x, y + e.y));
				d->PathFillConvex(col);
			};
			tip({{0, 0}, {9, 0}, {17, 12}, {12, 19}}, white);
			tip({{24, 0}, {34, 0}, {13, 32}, {3, 32}}, accent);
		}
		void topo(float targetWidth, float y, float bottom)
		{
			if (bottom - y < 65)
				return;
			d->PushClipRect(p(0, y), p(targetWidth, bottom), true);
			for (int i = 0; i < 17; i++)
			{
				for (float x = -4; x < targetWidth + 5; x += 3)
				{
					float f = x / targetWidth;
					float yy = y + (bottom - y) * (.39f + .024f * i + .14f * sinf(f * 6.4f + i * .125f) - .16f * f + .046f * sinf(f * 10 - i * .07f));
					d->PathLineTo(p(x, yy));
				}
				d->PathStroke((accent & 0xffffff) | ((10 + int(32 * sinf(i * .195f))) << 24), 0, std::max(1.f, .8f * u));
			}
			d->PopClipRect();
		}
	};
}
