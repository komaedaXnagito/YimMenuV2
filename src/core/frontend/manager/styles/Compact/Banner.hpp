#pragma once
#include <imgui.h>
#include <algorithm>
#include <cfloat>
#include <cmath>

namespace YimMenu::Compact
{
	// Draw the skyline in normalized coordinates so resizing never stretches a texture.
	inline void Banner(ImDrawList* dl, ImVec2 pos, float width, float height)
	{
		const auto point = [=](float x, float y) { return ImVec2(pos.x + x * width, pos.y + y * height); };
		const auto ink = IM_COL32(14, 19, 37, 255);
		dl->PushClipRect(pos, point(1, 1), true);
		dl->AddRectFilledMultiColor(pos, point(1, 1), IM_COL32(26, 25, 70, 255), IM_COL32(66, 61, 139, 255),
		    IM_COL32(253, 132, 125, 255), IM_COL32(107, 62, 149, 255));
		for (int i = 0; i < 26; ++i)
			dl->AddCircleFilled(point((i * 37 % 99) / 100.f, (i * 17 % 46 + 4) / 100.f), height * (i % 3 == 0 ? .008f : .004f), IM_COL32(243, 234, 255, 164), 6);

		const auto sun = point(.782f, .62f);
		const float radius = height * .395f;
		for (int i = 4; i > 0; --i)
			dl->AddCircleFilled(sun, radius * (1 + .12f * i), IM_COL32(255, 152, 113, 16), 48);
		dl->AddCircleFilled(sun, radius, IM_COL32(255, 197, 144, 255), 48);
		for (int i = 0; i < 6; ++i)
		{
			const float y = radius * (i * .155f - .12f);
			const float dx = std::sqrt(radius * radius - y * y);
			dl->AddLine({sun.x - dx, sun.y + y}, {sun.x + dx, sun.y + y}, IM_COL32(227, 120, 144, 245), height * (.009f + i * .006f));
		}
		for (int i = 0; i < 13; ++i)
		{
			const float x = i * .085f;
			dl->AddTriangleFilled(point(x - .19f, 1), point(x, .5f + (i * 7 % 11) * .024f), point(x + .22f, 1), IM_COL32(99, 71, 128, 255));
		}
		const auto tower = [&](float x, float y, float w, ImU32 color, int floors) {
			dl->AddRectFilled(point(x, y), point(x + w, 1), color);
			for (int i = 0; i < floors; ++i)
			{
				const float fy = y + .04f * (i + 1);
				if (i % 3 != 1)
					dl->AddRectFilled(point(x + w * .17f, fy), point(x + w * .45f, fy + .012f), IM_COL32(255, 193, 154, 200));
				if (i % 2)
					dl->AddRectFilled(point(x + w * .62f, fy), point(x + w * .82f, fy + .012f), IM_COL32(169, 197, 255, 150));
			}
		};
		for (int i = 0; i < 23; ++i)
			tower(.34f + .03f * i, .6f + (i * 5 % 13) * .021f, .036f, IM_COL32(57, 47, 94, 255), 0);
		tower(.493f, .53f, .052f, ink, 8);
		tower(.554f, .38f, .043f, ink, 12);
		tower(.566f, .34f, .02f, ink, 0);
		tower(.602f, .57f, .029f, ink, 7);
		tower(.641f, .25f, .042f, ink, 14);
		tower(.648f, .205f, .028f, ink, 0);
		dl->AddLine(point(.662f, .21f), point(.662f, .105f), ink, height * .012f);
		dl->AddCircleFilled(point(.662f, .1f), height * .013f, IM_COL32(255, 135, 138, 255));
		tower(.69f, .475f, .039f, ink, 8);
		tower(.74f, .69f, .052f, ink, 4);
		tower(.833f, .59f, .036f, ink, 7);
		dl->AddRectFilled(point(0, .88f), point(1, 1), ink);
		const auto palm = [&](float x, float y, float scale) {
			const auto c = point(x, y);
			const float r = height * scale;
			dl->AddBezierQuadratic(point(x + .028f, 1.1f), {c.x - .06f * r, c.y + r * .27f}, c, ink, .044f * r);
			for (int i = 0; i < 9; ++i)
			{
				const float side = i % 2 ? 1.f : -1.f;
				const float reach = i < 2 ? .25f : i < 6 ? .48f : .36f;
				const float lift = .33f - .054f * i;
				const auto leaf = [&](float t) {
					return ImVec2(c.x + side * reach * t * r, c.y + r * (t * (.09f - lift) - .51f * t * (1 - t)));
				};
				for (int n = 0; n < 12; ++n)
				{
					const float t = n / 12.f;
					const auto a = leaf(t);
					const auto b = leaf(t + 1.f / 12.f);
					dl->AddLine(a, b, ink, std::max(1.f, r * .017f * (1.f - .75f * t)));
					const float len = r * (.033f + .064f * std::sin(t * 3.14f)) * (n % 2 ? .81f : 1.f);
					const ImVec2 tip(b.x + side * len * .48f, b.y + len);
					dl->AddTriangleFilled(side > 0 ? a : b, side > 0 ? b : a, tip, ink);
				}
			}
		};
		palm(.914f, .315f, .86f);
		palm(.979f, .55f, .56f);
		dl->AddRectFilledMultiColor(pos, point(.6f, 1), ink, IM_COL32(14, 19, 37, 0), IM_COL32(14, 19, 37, 0), ink);

		const float em = std::min(height, width / 5.3f);
		const ImVec2 origin(pos.x + .26f * em, pos.y + height * .5f);
		auto* font = ImGui::GetFont();
		const float titleSize = em * .435f;
		const float titleWidth = font->CalcTextSizeA(titleSize, FLT_MAX, 0, "YimMenu").x;
		dl->AddText(font, titleSize, {origin.x, origin.y - .305f * em}, IM_COL32_WHITE, "YimMenu");
		const float tagX = origin.x + titleWidth + .105f * em;
		dl->AddText(font, em * .21f, {tagX, origin.y - .247f * em}, IM_COL32(143, 240, 236, 255), "V2");
		dl->AddLine({origin.x + .02f * em, origin.y + .222f * em}, {origin.x + .32f * em, origin.y + .222f * em}, IM_COL32(143, 240, 236, 255), .018f * em);
		dl->AddText(font, em * .123f, {origin.x + .4f * em, origin.y + .16f * em}, IM_COL32(226, 225, 255, 244), "E N H A N C E D");
		dl->PopClipRect();
	}
}
