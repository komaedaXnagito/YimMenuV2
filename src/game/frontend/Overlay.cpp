#include "Overlay.hpp"
#include "Menu.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "game/backend/Self.hpp"
#include "game/features/recovery/BusinessMonitor.hpp"
#include "game/gta/Natives.hpp"
#include "game/pointers/Pointers.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <format>
#include <memory>

namespace YimMenu::Features
{
	static BoolCommand _OverlayVersion{"overlayversion", "Show Game Version", "Show the current GTA V build"};
	static BoolCommand _OverlayShowFPS{"overlayfps", "Show FPS", "Show frame rate in the info overlay", true};
	static BoolCommand _OverlaySpeed{"overlayspeed", "Show Vehicle Speed", "Use the speed units selected in the game"};
	static BoolCommand _OverlayTime{"overlaytime", "Show In-Game Time", "Show the in-game clock in 24-hour format"};
	static BoolCommand _OverlayPlayers{"overlayplayers", "Show Player Count", "Show how many players are in the current session"};
	static BoolCommand _OverlayHost{"overlayhost", "Show Session Host", "Show the display name of the session host"};
	static BoolCommand _OverlayScriptHost{"overlayscripthost", "Show Freemode Host", "Show the display name of the freemode script host"};
	static BoolCommand _OverlayArea{"overlayarea", "Show Current Area", "Show the current area in the game's language"};
	static BoolCommand _OverlayStock{"overlaystock", "Show stock alerts", "Show how many properties meet a threshold even when popup reminders are off."};
	static ListCommand _OverlayPosition{"overlayposition", "HUD Position", "Choose where the info overlay appears",
	    {{0, "Top Right"}, {1, "Top Center"}, {2, "Bottom Right"}}};

	struct OverlayInfo
	{
		std::string version, speed, time, players, host, scriptHost, area;
	};

	static std::string GetHostName(int slot)
	{
		if (slot < 0 || slot >= 32 || !NETWORK::NETWORK_IS_PLAYER_ACTIVE(slot))
			return {};

		const char* name = PLAYER::GET_PLAYER_NAME(slot);
		if (!name)
			return {};
		const std::string_view text(name);
		return std::string(text.substr(0, text.find_first_of("\r\n")));
	}

	static std::string GetCurrentArea()
	{
		auto ped = Self::GetPed();
		if (!ped.IsValid())
			return {};

		const auto pos = ped.GetPosition();
		const char* zone = ZONE::GET_NAME_OF_ZONE(pos.x, pos.y, pos.z);
		if (!zone || !*zone || std::string_view(zone) == "NULL")
			return {};
		const char* label = HUD::GET_FILENAME_FOR_AUDIO_CONVERSATION(zone);
		return label && *label && std::string_view(label) != "NULL" ? label : zone;
	}

	static std::string GetVehicleSpeed()
	{
		auto vehicle = Self::GetVehicle();
		if (!Self::GetPed().IsValid() || !vehicle.IsValid())
			return {};

		const float speed = vehicle.GetSpeed();
		if (!std::isfinite(speed))
			return {};
		return MISC::SHOULD_USE_METRIC_MEASUREMENTS() ? std::format("{:.0f} km/h", speed * 3.6f)
		                                               : std::format("{:.0f} mph", speed * 2.23694f);
	}

	static void ReadDetails(OverlayInfo& info)
	{
		if (_OverlayVersion.GetState() && Pointers.GameVersion)
			info.version = Pointers.GameVersion;
		if (_OverlayTime.GetState())
			info.time = std::format("{:02}:{:02}", CLOCK::GET_CLOCK_HOURS(), CLOCK::GET_CLOCK_MINUTES());
		if (_OverlayArea.GetState())
			info.area = GetCurrentArea();

		if (!(_OverlayPlayers.GetState() || _OverlayHost.GetState() || _OverlayScriptHost.GetState())
		    || !NETWORK::NETWORK_IS_SESSION_STARTED())
			return;

		if (_OverlayPlayers.GetState())
			info.players = std::to_string(NETWORK::NETWORK_GET_NUM_CONNECTED_PLAYERS());
		if (_OverlayHost.GetState())
			info.host = GetHostName(NETWORK::NETWORK_GET_HOST_PLAYER_INDEX());
		if (_OverlayScriptHost.GetState())
			info.scriptHost = GetHostName(NETWORK::NETWORK_GET_HOST_OF_SCRIPT("freemode", -1, 0));
	}

	class OverlayCommand final : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;
		using Clock = std::chrono::steady_clock;
		Clock::time_point m_NextSpeed{}, m_NextDetails{};
		std::atomic<std::shared_ptr<const OverlayInfo>> m_Snapshot{std::make_shared<OverlayInfo>()};

		// Native calls stay on the script thread. Only owned display strings
		// cross to the renderer, and leaving a session clears the host names.
		void OnTick() override
		{
			const auto now = Clock::now();
			const bool speed = _OverlaySpeed.GetState();
			const bool details = now >= m_NextDetails;
			if ((!details && (!speed || now < m_NextSpeed)) || !NativeInvoker::AreHandlersCached())
				return;

			auto next = details ? std::make_shared<OverlayInfo>() : std::make_shared<OverlayInfo>(*GetSnapshot());
			if (details)
			{
				ReadDetails(*next);
				m_NextDetails = now + 500ms;
			}
			if (speed)
			{
				next->speed = GetVehicleSpeed();
				m_NextSpeed = now + 100ms;
			}
			m_Snapshot.store(std::move(next));
		}

		void OnDisable() override
		{
			m_NextSpeed = m_NextDetails = {};
			m_Snapshot.store(std::make_shared<OverlayInfo>());
		}

	public:
		std::shared_ptr<const OverlayInfo> GetSnapshot() const
		{
			return m_Snapshot.load();
		}
	};

	static OverlayCommand _OverlayEnabled{"overlay", "Overlay Enabled", "Keep selected information visible while the menu is closed"};
}

namespace YimMenu
{
	void Overlay::Draw()
	{
		using namespace Features;
		if (!_OverlayEnabled.GetState())
			return;

		const auto* viewport = ImGui::GetMainViewport();
		const ImVec2 size = viewport->WorkSize;
		if (size.x < 200.0f || size.y < 120.0f)
			return;

		const auto info = _OverlayEnabled.GetSnapshot();
		const auto stock = _OverlayStock.GetState() ? BusinessMonitor::Read() : nullptr;
		const auto stockCount = stock ? Localization::Format("{} flagged", stock->AlertCount()) : std::string{};
		const auto fps = _OverlayShowFPS.GetState() ? std::format("{:.0f}", ImGui::GetIO().Framerate) : std::string{};
		struct Row
		{
			bool enabled;
			const char* label;
			const std::string& value;
		};
		const Row rows[] = {
		    {_OverlayVersion.GetState(), TR("Game Version"), info->version},
		    {_OverlayShowFPS.GetState(), TR("FPS"), fps},
		    {_OverlaySpeed.GetState(), TR("Speed"), info->speed},
		    {_OverlayTime.GetState(), TR("In-Game Time"), info->time},
		    {_OverlayPlayers.GetState(), TR("Session Players"), info->players},
		    {_OverlayHost.GetState(), TR("Session Host"), info->host},
		    {_OverlayScriptHost.GetState(), TR("Freemode Host"), info->scriptHost},
		    {_OverlayArea.GetState(), TR("Current Area"), info->area},
		    {_OverlayStock.GetState(), TR("Stock watchlist"), stockCount},
		};
		const auto count = std::count_if(std::begin(rows), std::end(rows), [](const Row& row) { return row.enabled; });
		if (!count)
			return;

		const float textSize = std::min({16.0f * Menu::Font::GetPercent() / 100.0f, size.x / 22.0f, size.y / 14.0f});
		ImGui::PushFont(Menu::Font::g_OverlayFont, textSize);
		const float line = ImGui::GetTextLineHeight();
		const float margin = line;
		const float padding = line * 0.75f;
		const float spacing = line * 0.25f;
		float labelWidth = 0.0f;
		float valueWidth = _OverlaySpeed.GetState() ? ImGui::CalcTextSize("888 km/h").x : 2.0f * line;
		for (const auto& row : rows)
		{
			if (!row.enabled)
				continue;
			labelWidth = std::max(labelWidth, ImGui::CalcTextSize(row.label).x);
			valueWidth = std::max(valueWidth, ImGui::CalcTextSize(row.value.c_str()).x);
		}

		const float width = std::min(labelWidth + valueWidth + 4.0f * padding, size.x - 2.0f * margin);
		const float height = count * (line + spacing) - spacing + line;
		const int position = _OverlayPosition.GetState();
		const float x = position == 1 ? (size.x - width) * 0.5f : size.x - width - margin;
		const float y = position == 2 ? size.y - height - margin : margin;
		const ImVec2 start = viewport->WorkPos + ImVec2(std::round(x), std::round(y));
		const ImVec2 end = start + ImVec2(width, height);

		// A draw-list overlay never captures input or obscures menu windows.
		auto* draw = ImGui::GetBackgroundDrawList();
		auto background = ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);
		background.w = 0.90f;
		draw->AddRectFilled(start, end, ImGui::GetColorU32(background), line * 0.55f);
		draw->AddRect(start, end, ImGui::GetColorU32(ImGuiCol_Border), line * 0.55f);
		draw->AddRectFilled(start + ImVec2(0.4f * line, 0.5f * line), ImVec2(start.x + 0.55f * line, end.y - 0.5f * line),
		    ImGui::GetColorU32(ImGuiCol_SliderGrab), 0.1f * line);

		const float left = start.x + 1.5f * padding;
		const float right = end.x - padding;
		const float valueStart = left + labelWidth + padding;
		float top = start.y + 0.5f * line;
		for (const auto& row : rows)
		{
			if (!row.enabled)
				continue;
			const char* value = row.value.empty() ? "--" : row.value.c_str();
			draw->AddText(ImVec2(left, top), ImGui::GetColorU32(ImGuiCol_TextDisabled), row.label);
			const float valueX = std::max(valueStart, right - ImGui::CalcTextSize(value).x);
			draw->PushClipRect(ImVec2(valueStart, start.y), ImVec2(right, end.y), true);
			draw->AddText(ImVec2(valueX, top), ImGui::GetColorU32(ImGuiCol_Text), value);
			draw->PopClipRect();
			top += line + spacing;
		}
		ImGui::PopFont();
	}
}
