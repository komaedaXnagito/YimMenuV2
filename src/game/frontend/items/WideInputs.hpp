#pragma once

#include "Items.hpp"
#include "core/commands/Command.hpp"
#include "core/frontend/manager/Favorites.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/manager/styles/Compact/Compact.hpp"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <type_traits>

namespace YimMenu::WideInputs
{
	// One focusable item per row. The ID also scopes its editor.
	struct Row
	{
		const float u = ImGui::GetFontSize() / 20.f;
		const ImVec2 pos = ImGui::GetCursorScreenPos();
		const float width = std::max(1.f, ImGui::GetContentRegionAvail().x);
		const float pad = std::min(20.f * u, width * .07f);
		const float right = pos.x + width - pad;
		float left, center;
		bool clicked, hovered, active, focused, visible;

		Row(Command& command, const char* label, float fieldWidth, float fieldHeight)
		{
			ImGui::PushID(&command);
			ImGui::PushID(label);
			const auto end = std::strstr(label, "##");
			const float available = width - 2 * pad;
			const bool stack = available - fieldWidth < 95.f * u;
			const float wrap = stack ? available : available - fieldWidth - 14.f * u;
			const auto text = ImGui::CalcTextSize(label, end, false, wrap);
			const float height = std::max(Compact::RowHeight(),
			    stack ? text.y + fieldHeight + 18 * u : std::max(text.y + 10 * u, fieldHeight + 6 * u));
			left = right - std::min(fieldWidth, available);
			center = pos.y + (stack ? height - fieldHeight * .5f - 6 * u : height * .5f);

			clicked = ImGui::InvisibleButton("##input", {width, height}, ImGuiButtonFlags_EnableNav);
			visible = ImGui::IsItemVisible();
			hovered = ImGui::IsItemHovered();
			active = ImGui::IsItemActive();
			focused = ImGui::IsItemFocused() && ImGui::GetIO().NavVisible;
			if (visible)
			{
				auto* draw = ImGui::GetWindowDrawList();
				if (hovered || focused || active)
					draw->AddRectFilled({pos.x + 6 * u, pos.y + u}, {pos.x + width - 6 * u, pos.y + height - u},
					    ImGui::GetColorU32(active ? ImGuiCol_HeaderActive : ImGuiCol_HeaderHovered), 7 * u);
				const float y = stack ? pos.y + 6 * u : center - text.y * .5f;
				draw->AddText(ImGui::GetFont(), ImGui::GetFontSize(), {pos.x + pad, y}, ImGui::GetColorU32(ImGuiCol_Text), label, end, wrap);
				if (text.x + 26 * u <= wrap && Favorites::IsFavorite(command.GetHash()))
					Compact::FavoriteStar({pos.x + pad + text.x + 16 * u, y + text.y * .5f});
			}

			if (hovered)
			{
				ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
				if (ImGui::IsMouseReleased(ImGuiMouseButton_Right))
					Favorites::Toggle(command.GetName());
				if (!active && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort) && !command.GetDescription().empty())
					DrawCommandTooltip(command);
			}
		}

		~Row()
		{
			ImGui::PopID();
			ImGui::PopID();
		}

		bool BeginPopup(const char* id, float w, float h, float offset) const
		{
			const auto* vp = ImGui::GetMainViewport();
			const float x = vp->WorkPos.x, y = vp->WorkPos.y;
			const float above = std::max(0.f, center - offset - y);
			const float below = std::max(0.f, y + vp->WorkSize.y - center - offset);
			const bool up = h > below && above > below;
			w = std::min(w, vp->WorkSize.x);
			h = std::min(h, std::max(above, below));
			ImGui::SetNextWindowPos({std::clamp(right - w, x, x + vp->WorkSize.x - w), up ? center - offset - h : center + offset});
			ImGui::SetNextWindowSize({w, h});
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {5 * u, 5 * u});
			const bool open = ImGui::BeginPopup(id, ImGuiWindowFlags_NoMove);
			ImGui::PopStyleVar();
			return open;
		}
	};

	template<typename CommandType>
	void Number(CommandType& command, const char* label, bool useSlider)
	{
		auto value = command.GetState();
		using T = decltype(value);
		constexpr bool integer = std::is_integral_v<T>;
		const auto min = command.GetMinimum(), max = command.GetMaximum();
		const double lo = min.value_or(std::numeric_limits<T>::lowest());
		const double hi = max.value_or(std::numeric_limits<T>::max());
		const double step = integer ? 1. : (min && max ? std::min(.1, (hi - lo) / 100.) : .1);
		auto set = [&](double next) {
			if (!std::isfinite(next) || hi < lo)
				return;
			const auto bounded = static_cast<T>(std::clamp(integer ? std::round(next) : next, lo, hi));
			if (bounded != value)
			{
				value = bounded;
				command.SetState(value);
			}
		};

		const float u = ImGui::GetFontSize() / 20.f;
		const float span = std::min(248 * u, ImGui::GetContentRegionAvail().x * .57f);
		const float chipWidth = integer ? (std::max(std::abs(lo), std::abs(hi)) >= 10000. ? 116.f : 55.f) : 74.f;
		const bool slider = useSlider && min && max && hi > lo && span >= (chipWidth + 80) * u;
		Row row(command, label, slider ? span : 150 * u, 28 * u);
		const float chip = std::min(row.right - row.left, (slider ? chipWidth : 150.f) * u);
		const float end = row.right - chip - 15 * u;
		const auto& io = ImGui::GetIO();
		const auto down = io.MouseClickedPos[0];
		const bool track = slider && down.x >= row.left - 7 * u && down.x <= end + 7 * u && std::abs(down.y - row.center) < 18 * u;
		if (track && row.active && ImGui::IsMouseDown(ImGuiMouseButton_Left) && !io.KeyCtrl)
			set(lo + std::clamp((io.MousePos.x - row.left) / (end - row.left), 0.f, 1.f) * (hi - lo));
		if (row.focused && !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup))
		{
			if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow))
				set(value - step);
			if (ImGui::IsKeyPressed(ImGuiKey_RightArrow))
				set(value + step);
		}

		if (row.clicked && (!track || io.KeyCtrl || !ImGui::IsMouseReleased(ImGuiMouseButton_Left)))
			ImGui::OpenPopup("##edit");
		if (ImGui::IsPopupOpen("##edit") && row.BeginPopup("##edit", 224 * u, 52 * u, 19 * u))
		{
			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {5 * u, 8 * u});
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {5 * u, 0});
			const float button = ImGui::GetFrameHeight();
			if (ImGui::Button("-##minus", {button, button}))
				set(value - step);
			ImGui::SameLine();
			if (ImGui::IsWindowAppearing())
				ImGui::SetKeyboardFocusHere();
			ImGui::SetNextItemWidth(std::max(1.f, ImGui::GetContentRegionAvail().x - button - 5 * u));
			auto input = value;
			if (ImGui::InputScalar("##value", integer ? ImGuiDataType_S32 : ImGuiDataType_Float, &input,
			    nullptr, nullptr, integer ? "%d" : "%.7g", ImGuiInputTextFlags_AutoSelectAll))
				set(input);
			ImGui::SameLine();
			if (ImGui::Button("+##plus", {button, button}))
				set(value + step);
			ImGui::PopStyleVar(2);
			ImGui::EndPopup();
		}

		if (!row.visible)
			return;
		auto* draw = ImGui::GetWindowDrawList();
		const auto accent = ImGui::GetColorU32(ImGuiCol_SliderGrab);
		const float cy = row.center;
		if (slider)
		{
			const double t = std::isfinite(static_cast<double>(value)) ? std::clamp((value - lo) / (hi - lo), 0., 1.) : 0.;
			const float x = row.left + (end - row.left) * static_cast<float>(t);
			draw->AddLine({row.left, cy}, {end, cy}, ImGui::GetColorU32(ImGuiCol_FrameBgActive), 4 * u);
			draw->AddLine({row.left, cy}, {x, cy}, accent, 4 * u);
			draw->AddCircleFilled({x, cy}, (row.hovered || row.active ? 8.f : 6.7f) * u, accent);
			draw->AddCircleFilled({x, cy}, 3.6f * u, ImGui::GetColorU32(ImGuiCol_Text));
		}
		draw->AddRectFilled({row.right - chip, cy - 14 * u}, {row.right, cy + 14 * u},
		    ImGui::GetColorU32(ImGuiCol_FrameBg), 6 * u);
		char text[32];
		if constexpr (integer)
			std::snprintf(text, sizeof(text), "%d", value);
		else
			std::snprintf(text, sizeof(text), "%.5g", value);
		const float size = std::clamp(20 * u * (chip - 6 * u) / std::max(1.f, ImGui::CalcTextSize(text).x), 12 * u, 18 * u);
		const float x = row.right - .5f * (chip + ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.f, text).x);
		draw->AddText(ImGui::GetFont(), size, {x, cy - size * .5f}, ImGui::GetColorU32(ImGuiCol_Text), text);
	}
}
