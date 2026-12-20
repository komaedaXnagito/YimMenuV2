#include "core/commands/Command.hpp"
#include "core/commands/FloatCommand.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "core/frontend/Notifications.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"
#include "types/pad/ControllerInputs.hpp"

#include <cmath>

namespace YimMenu::Features
{
	static const std::vector<std::pair<int, const char*>> g_AutoDriveModes = {
		{0, "Normal (Obey Traffic)"},
		{1, "Rush (Fast)"},
		{2, "No Shortcuts"},
		{3, "Avoid Highways"},
	};

	static ListCommand _AutoDriveMode{
		"autodrivemode",
		"Auto-Drive Mode",
		"Choose a driving style and route preference for Auto-Drive",
		g_AutoDriveModes,
		1};

	static FloatCommand _AutoDriveSpeed{
		"autodrivespeed",
		"Cruise Speed (km/h)",
		"Target cruising speed for Auto-Drive",
		20.0f,
		250.0f,
		110.0f};

	class AutoDrive : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		Vector3 m_Target{};
		int m_LastMode = -1;
		float m_LastSpeed = -1.0f;
		int m_ActiveVehicle = 0;

		static int GetDrivingStyle(int mode)
		{
			// Keep the original presets and adjust only the route flags for the other two.
			constexpr int normal = 786603;
			constexpr int rush = 1074528293;
			constexpr int useShortCutLinks = 1 << 18;
			constexpr int avoidHighways = 1 << 29;
			switch (mode)
			{
			case 1: return rush;
			case 2: return normal & ~useShortCutLinks;
			case 3: return normal | avoidHighways;
			default: return normal;
			}
		}

		void IssueDriveTask(int pedHandle, int vehHandle)
		{
			const int mode = _AutoDriveMode.GetState();
			const float speedKmh = _AutoDriveSpeed.GetState();
			const float speedMps = speedKmh / 3.6f;

			TASK::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(
			    pedHandle,
			    vehHandle,
			    m_Target.x,
			    m_Target.y,
			    m_Target.z,
			    speedMps,
			    GetDrivingStyle(mode),
			    15.0f);

			m_LastMode = mode;
			m_LastSpeed = speedKmh;
			m_ActiveVehicle = vehHandle;
		}

		void OnEnable() override
		{
			const bool zh = Localization::IsChinese();
			auto ped = Self::GetPed();
			auto veh = Self::GetVehicle();
			if (!ped || !veh || VEHICLE::GET_PED_IN_VEHICLE_SEAT(veh.GetHandle(), -1, false) != ped.GetHandle())
			{
				Notifications::Show(
				    "Auto-Drive",
				    "Take the driver's seat before starting Auto-Drive.",
				    NotificationType::Warning);
				SetState(false);
				return;
			}

			if (!HUD::IS_WAYPOINT_ACTIVE())
			{
				Notifications::Show(
				    zh ? "自动巡航" : "Auto-Drive",
				    zh ? "请先在地图上标记一个导航点。" : "Please place a waypoint on the map first.",
				    NotificationType::Warning);
				SetState(false);
				return;
			}

			auto blip = HUD::GET_CLOSEST_BLIP_INFO_ID(HUD::GET_WAYPOINT_BLIP_ENUM_ID());
			if (!HUD::DOES_BLIP_EXIST(blip))
			{
				SetState(false);
				return;
			}

			m_Target = HUD::GET_BLIP_COORDS(blip);
			IssueDriveTask(ped.GetHandle(), veh.GetHandle());

			Notifications::Show(
			    zh ? "自动巡航" : "Auto-Drive",
			    zh ? "自动巡航已启动，手动转向或刹车将自动接管驾驶。" : "Auto-Drive engaged. Steer or brake manually to take over.",
			    NotificationType::Info,
			    3500);
		}

		void OnTick() override
		{
			auto ped = Self::GetPed();
			auto veh = Self::GetVehicle();
			if (!ped || ped.IsDead() || !veh || !HUD::IS_WAYPOINT_ACTIVE()
			    || VEHICLE::GET_PED_IN_VEHICLE_SEAT(veh.GetHandle(), -1, false) != ped.GetHandle())
			{
				SetState(false);
				return;
			}

			// Manual steering / brake override returns control smoothly
			const float steer = PAD::GET_DISABLED_CONTROL_NORMAL(0, static_cast<int>(ControllerInputs::INPUT_VEH_MOVE_LR));
			const float brake = PAD::GET_DISABLED_CONTROL_NORMAL(0, static_cast<int>(ControllerInputs::INPUT_VEH_BRAKE));
			const float handbrake = PAD::GET_DISABLED_CONTROL_NORMAL(0, static_cast<int>(ControllerInputs::INPUT_VEH_HANDBRAKE));
			if (std::fabs(steer) > 0.35f || brake > 0.35f || handbrake > 0.35f)
			{
				const bool zh = Localization::IsChinese();
				Notifications::Show(
				    zh ? "自动巡航" : "Auto-Drive",
				    zh ? "已手动接管驾驶。" : "Manual control resumed.",
				    NotificationType::Info,
				    2500);
				SetState(false);
				return;
			}

			// Check arrival (2D horizontal distance)
			const auto pos = veh.GetPosition();
			const float dx = pos.x - m_Target.x;
			const float dy = pos.y - m_Target.y;
			if (std::hypot(dx, dy) < 22.0f)
			{
				veh.BringToHalt(8.0f, 2);
				const bool zh = Localization::IsChinese();
				Notifications::Show(
				    zh ? "自动巡航" : "Auto-Drive",
				    zh ? "已抵达导航目的地！" : "Arrived at waypoint destination!",
				    NotificationType::Success,
				    3500);
				SetState(false);
				return;
			}

			// Re-apply driving task if user changed mode, speed, or switched vehicle
			if (m_LastMode != _AutoDriveMode.GetState()
			    || std::fabs(m_LastSpeed - _AutoDriveSpeed.GetState()) > 0.5f
			    || m_ActiveVehicle != veh.GetHandle())
			{
				IssueDriveTask(ped.GetHandle(), veh.GetHandle());
			}
		}

		void OnDisable() override
		{
			if (auto ped = Self::GetPed(); m_ActiveVehicle && ped)
				TASK::CLEAR_PED_TASKS(ped.GetHandle());
			m_ActiveVehicle = 0;
		}
	};

	static AutoDrive _AutoDrive{"autodrive", "Auto-Drive to Waypoint", "AI automatically drives your current vehicle to the map waypoint"};

	class StopAutoDrive : public Command
	{
		using Command::Command;

		void OnCall() override
		{
			if (_AutoDrive.GetState())
				_AutoDrive.SetState(false);
			else if (auto ped = Self::GetPed())
				TASK::CLEAR_PED_TASKS(ped.GetHandle());
		}
	};

	static StopAutoDrive _StopAutoDrive{"stopautodrive", "Stop Auto-Drive", "Immediately stops Auto-Drive and returns vehicle control"};
}
