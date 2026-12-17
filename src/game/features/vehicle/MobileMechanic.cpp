#include "core/commands/BoolCommand.hpp"
#include "core/commands/Command.hpp"
#include "core/frontend/Notifications.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "game/backend/PersonalVehicles.hpp"
#include "game/pointers/Pointers.hpp"

namespace YimMenu::Features
{
	BoolCommand _MechanicDeliverInside{
		"mechanicdeliverinside",
		"Deliver Inside Vehicle",
		"Automatically places you inside your personal vehicle upon delivery",
		true};

	class InstantDeliverPV : public Command
	{
		using Command::Command;

		void OnCall() override
		{
			const bool zh = Localization::IsChinese();
			if (!*Pointers.IsSessionStarted)
			{
				Notifications::Show(
				    zh ? "随身技工" : "Mobile Mechanic",
				    zh ? "请先进入 GTA 在线模式后再呼叫个人载具。" : "Join GTA Online first to request personal vehicles.",
				    NotificationType::Warning);
				return;
			}

			auto current = PersonalVehicles::GetCurrent();
			if (!current)
			{
				Notifications::Show(
				    zh ? "随身技工" : "Mobile Mechanic",
				    zh ? "未检测到当前活跃的个人载具，请在随身技工车库列表中选择一辆。" : "No active personal vehicle found. Pick one from the Mobile Mechanic garage list.",
				    NotificationType::Warning);
				return;
			}

			if (current->Request(_MechanicDeliverInside.GetState()))
			{
				Notifications::Show(
				    zh ? "随身技工" : "Mobile Mechanic",
				    zh ? "个人载具已无冷却送达！" : "Personal vehicle delivered with zero cooldown!",
				    NotificationType::Success,
				    3000);
			}
			else
			{
				Notifications::Show(
				    zh ? "随身技工" : "Mobile Mechanic",
				    zh ? "个人载具送达失败，请稍后重试。" : "Failed to deliver personal vehicle. Try again in a moment.",
				    NotificationType::Error);
			}
		}
	};

	static InstantDeliverPV _InstantDeliverPV{
		"instantdeliverpv",
		"Instant Deliver PV",
		"Instantly repairs, clears cooldown, and delivers your current personal vehicle anywhere"};
}
