#include "core/frontend/manager/Localization.hpp"
#include "Notifications.hpp"

#include "core/backend/FiberPool.hpp"
#include "core/logger/LogHelper.hpp"
#include "core/util/Joaat.hpp"
#include "game/frontend/Menu.hpp"

#include <algorithm>
#include <cfloat>
#include <mutex>

namespace YimMenu
{
	namespace
	{
		constexpr const char* kIconInfo = "\xef\x81\x9a";
		constexpr const char* kIconSuccess = "\xef\x81\x98";
		constexpr const char* kIconWarning = "\xef\x81\xb1";
		constexpr const char* kIconError = "\xef\x81\x97";

		struct ToastStyle
		{
			ImVec4 accent;
			const char* icon;
		};

		ToastStyle GetToastStyle(NotificationType type)
		{
			switch (type)
			{
			case NotificationType::Success:
				return {ImVec4(0.20f, 0.78f, 0.50f, 1.0f), kIconSuccess};
			case NotificationType::Warning:
				return {ImVec4(0.96f, 0.68f, 0.18f, 1.0f), kIconWarning};
			case NotificationType::Error:
				return {ImVec4(0.92f, 0.30f, 0.36f, 1.0f), kIconError};
			case NotificationType::Info:
			default:
				return {ImGui::GetStyle().Colors[ImGuiCol_SliderGrab], kIconInfo};
			}
		}
	}

	Notification Notifications::ShowImpl(std::string title, std::string message, NotificationType type, int duration, std::function<void()> context_function, std::string context_function_name, bool localize)
	{
		if (title.empty() || message.empty())
			return {};

		auto message_id = Joaat(title + message);

		std::lock_guard<std::mutex> lock(m_mutex);

		auto exists = std::find_if(m_Notifications.begin(), m_Notifications.end(), [&](auto& notification) {
			return notification.second.m_Identifier == message_id;
		});

		if (exists != m_Notifications.end())
		{
			exists->second.m_CreatedOn = std::chrono::system_clock::now();
			exists->second.m_Erasing = false;
			return {};
		}

		Notification notification{};
		notification.m_Localize = localize;
		notification.m_Title = title;
		notification.m_Message = message;
		notification.m_Type = type;
		notification.m_CreatedOn = std::chrono::system_clock::now();
		notification.m_Duration = duration;
		notification.m_Identifier = message_id;

		if (context_function)
		{
			notification.m_ContextFunc = context_function;
			notification.m_ContextFuncName = context_function_name.empty() ? "Action" : context_function_name;
		}

		m_Notifications.insert(std::make_pair(title + message, notification));

		return notification;
	}

	bool Notifications::EraseImpl(Notification notification)
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		for (auto& [id, n] : m_Notifications)
		{
			if (n.m_Identifier == notification.m_Identifier)
			{
				n.m_Erasing = true;
				return true;
			}
		}

		return false;
	}

	static float DrawNotification(Notification& notification, int index, float yPos)
	{
		const float xPos = 16.0f;
		const float cardWidth = m_CardSizeX;
		const ToastStyle toast = GetToastStyle(notification.m_Type);

		const auto& style = ImGui::GetStyle();
		const ImVec4 bgCol = style.Colors[ImGuiCol_PopupBg];
		const ImVec4 borderCol = style.Colors[ImGuiCol_Border];
		const ImVec4 textCol = style.Colors[ImGuiCol_Text];
		const ImVec4 mutedCol = style.Colors[ImGuiCol_TextDisabled];

		ImFont* bodyFont = Menu::Font::g_OptionsFont ? Menu::Font::g_OptionsFont : Menu::Font::g_DefaultFont;
		if (bodyFont)
			ImGui::PushFont(bodyFont);

		// Compute dynamic height from wrapped text so content never clips
		const float innerLeft = 22.0f;
		const float innerRight = 14.0f;
		const float wrapW = std::max(120.0f, cardWidth - innerLeft - innerRight);
		const char* title = notification.m_Localize ? TR(notification.m_Title) : notification.m_Title.c_str();
		const char* message = notification.m_Localize ? TR(notification.m_Message) : notification.m_Message.c_str();
		const ImVec2 titleSize = ImGui::CalcTextSize(title, nullptr, false, wrapW - 22.0f);
		const ImVec2 msgSize = ImGui::CalcTextSize(message, nullptr, false, wrapW);
		const float actionH = notification.m_ContextFunc ? (ImGui::GetFrameHeight() + 8.0f) : 0.0f;
		const float cardHeight = std::max(72.0f, 12.0f + titleSize.y + 6.0f + msgSize.y + actionH + 16.0f);

		ImGui::SetNextWindowSize(ImVec2(cardWidth, cardHeight), ImGuiCond_Always);
		ImGui::SetNextWindowPos(ImVec2(xPos + notification.m_AnimationOffset, yPos), ImGuiCond_Always);

		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(bgCol.x, bgCol.y, bgCol.z, 0.96f));
		ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(borderCol.x, borderCol.y, borderCol.z, std::max(borderCol.w, 0.45f)));

		std::string windowTitle = "##Notification_" + std::to_string(index) + "_" + std::to_string(notification.m_Identifier);
		const ImGuiWindowFlags flags =
		    ImGuiWindowFlags_NoTitleBar
		    | ImGuiWindowFlags_NoResize
		    | ImGuiWindowFlags_NoMove
		    | ImGuiWindowFlags_NoCollapse
		    | ImGuiWindowFlags_NoSavedSettings
		    | ImGuiWindowFlags_NoScrollbar
		    | ImGuiWindowFlags_NoScrollWithMouse
		    | ImGuiWindowFlags_NoFocusOnAppearing;

		if (ImGui::Begin(windowTitle.c_str(), nullptr, flags))
		{
			ImDrawList* dl = ImGui::GetWindowDrawList();
			const ImVec2 winMin = ImGui::GetWindowPos();
			const ImVec2 winMax(winMin.x + cardWidth, winMin.y + cardHeight);

			// Colored left accent stripe
			dl->AddRectFilled(
			    ImVec2(winMin.x + 1.0f, winMin.y + 6.0f),
			    ImVec2(winMin.x + 5.0f, winMax.y - 6.0f),
			    ImGui::GetColorU32(toast.accent),
			    2.0f);

			// Icon + title row
			ImFont* iconFont = Menu::Font::g_AwesomeFont;
			float titleX = winMin.x + innerLeft;
			const float titleY = winMin.y + 11.0f;
			if (iconFont)
			{
				const float iconSize = 14.0f;
				ImVec2 sz = iconFont->CalcTextSizeA(iconSize, FLT_MAX, 0.0f, toast.icon);
				dl->AddText(iconFont, iconSize, ImVec2(titleX, titleY + (titleSize.y - sz.y) * 0.5f), ImGui::GetColorU32(toast.accent), toast.icon);
				titleX += sz.x + 8.0f;
			}
			dl->AddText(ImVec2(titleX, titleY), ImGui::GetColorU32(textCol), title);

			// Wrapped body message
			ImGui::SetCursorScreenPos(ImVec2(winMin.x + innerLeft, titleY + titleSize.y + 5.0f));
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(std::min(mutedCol.x * 1.25f, 1.0f), std::min(mutedCol.y * 1.25f, 1.0f), std::min(mutedCol.z * 1.25f, 1.0f), 1.0f));
			ImGui::PushTextWrapPos(winMax.x - innerRight);
			ImGui::TextUnformatted(message);
			ImGui::PopTextWrapPos();
			ImGui::PopStyleColor();

			if (notification.m_ContextFunc)
			{
				ImGui::SetCursorScreenPos(ImVec2(winMin.x + innerLeft, ImGui::GetCursorScreenPos().y + 4.0f));
				if (ImGui::SmallButton(TR(notification.m_ContextFuncName)))
				{
					auto fn = notification.m_ContextFunc;
					FiberPool::Push([fn] {
						fn();
					});
					notification.m_Erasing = true;
				}
			}

			// Slim depletion progress bar along bottom
			const float timeElapsed = static_cast<float>(std::chrono::duration_cast<std::chrono::milliseconds>(
			    std::chrono::system_clock::now() - notification.m_CreatedOn)
			                                                 .count());
			const float progress = std::clamp(1.0f - (timeElapsed / static_cast<float>(std::max(1, notification.m_Duration))), 0.0f, 1.0f);
			const float barLeft = winMin.x + 10.0f;
			const float barRight = winMax.x - 10.0f;
			const float barY = winMax.y - 4.0f;
			dl->AddRectFilled(
			    ImVec2(barLeft, barY),
			    ImVec2(barRight, barY + 2.5f),
			    ImGui::GetColorU32(ImVec4(borderCol.x, borderCol.y, borderCol.z, 0.25f)),
			    1.5f);
			if (progress > 0.0f)
			{
				dl->AddRectFilled(
				    ImVec2(barLeft, barY),
				    ImVec2(barLeft + (barRight - barLeft) * progress, barY + 2.5f),
				    ImGui::GetColorU32(toast.accent),
				    1.5f);
			}
		}
		ImGui::End();

		ImGui::PopStyleColor(2);
		ImGui::PopStyleVar(3);

		if (bodyFont)
			ImGui::PopFont();

		return cardHeight;
	}

	void Notifications::DrawImpl()
	{
		std::vector<std::string> keys_to_erase;
		const float dt = std::clamp(ImGui::GetIO().DeltaTime, 0.001f, 0.1f);
		const float slideStep = std::max(m_CardAnimationSpeed * 60.0f * dt, 1.0f);

		{
			std::lock_guard<std::mutex> lock(m_mutex);
			int index = 0;
			float currentY = 16.0f;

			for (auto& [id, notification] : m_Notifications)
			{
				const float drawnH = DrawNotification(notification, index, currentY);
				currentY += drawnH + 10.0f;

				const float elapsedMs = static_cast<float>(std::chrono::duration_cast<std::chrono::milliseconds>(
				    std::chrono::system_clock::now() - notification.m_CreatedOn)
				                                               .count());
				if (elapsedMs >= static_cast<float>(notification.m_Duration))
					notification.m_Erasing = true;

				if (!notification.m_Erasing)
				{
					// Smooth ease-out slide in
					notification.m_AnimationOffset += (0.0f - notification.m_AnimationOffset) * std::min(1.0f, dt * 14.0f);
					if (notification.m_AnimationOffset > -0.5f)
						notification.m_AnimationOffset = 0.0f;
				}
				else
				{
					notification.m_AnimationOffset -= slideStep;
					if (notification.m_AnimationOffset <= -(m_CardSizeX + 24.0f))
						keys_to_erase.push_back(id);
				}

				index++;
			}

			for (const auto& key : keys_to_erase)
				m_Notifications.erase(key);
		}
	}
}
