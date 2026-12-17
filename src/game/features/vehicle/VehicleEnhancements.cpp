#include "core/commands/Command.hpp"
#include "core/commands/FloatCommand.hpp"
#include "core/commands/IntCommand.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "core/util/RainbowColor.hpp"
#include "game/backend/Self.hpp"
#include "game/frontend/GUI.hpp"
#include "game/gta/Natives.hpp"
#include "game/gta/Pools.hpp"
#include "types/pad/ControllerInputs.hpp"

#include <chrono>
#include <cmath>

namespace YimMenu::Features
{
	// 1. Auto Flip (翻车自动翻正)
	class AutoFlip : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		std::chrono::steady_clock::time_point m_FlippedSince{};
		bool m_TrackingFlip = false;

		void OnTick() override
		{
			auto veh = Self::GetVehicle();
			if (!veh || !veh.IsValid())
			{
				m_TrackingFlip = false;
				return;
			}

			const int handle = veh.GetHandle();
			const bool upsideDown = ENTITY::IS_ENTITY_UPSIDEDOWN(handle) != FALSE;
			const bool offWheels = VEHICLE::IS_VEHICLE_ON_ALL_WHEELS(handle) == FALSE;
			const float speed = ENTITY::GET_ENTITY_SPEED(handle);

			if (upsideDown || (offWheels && speed < 1.5f))
			{
				const auto now = std::chrono::steady_clock::now();
				if (!m_TrackingFlip)
				{
					m_FlippedSince = now;
					m_TrackingFlip = true;
				}
				else if (now - m_FlippedSince >= std::chrono::milliseconds(550))
				{
					VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(handle, 5.0f);
					m_TrackingFlip = false;
				}
			}
			else
			{
				m_TrackingFlip = false;
			}
		}

		void OnDisable() override
		{
			m_TrackingFlip = false;
		}
	};

	static AutoFlip _AutoFlip{"autoflip", "Auto Flip", "Automatically flips your vehicle upright when rolled over"};

	// 2. Vehicle Jump (载具跳跃)
	static FloatCommand _VehicleJumpForce{
		"vehiclejumpforce",
		"Jump Force",
		"Upward impulse strength for Vehicle Jump",
		4.0f,
		25.0f,
		11.0f};

	class VehicleJump : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		std::chrono::steady_clock::time_point m_LastJump{};

		void OnTick() override
		{
			if (GUI::IsOpen() || HUD::IS_PAUSE_MENU_ACTIVE())
				return;

			auto veh = Self::GetVehicle();
			if (!veh || !veh.IsValid())
				return;

			const int handle = veh.GetHandle();
			if (!VEHICLE::IS_VEHICLE_ON_ALL_WHEELS(handle))
				return;

			if (PAD::IS_CONTROL_JUST_PRESSED(0, static_cast<int>(ControllerInputs::INPUT_VEH_HANDBRAKE)))
			{
				const auto now = std::chrono::steady_clock::now();
				if (now - m_LastJump >= std::chrono::milliseconds(550))
				{
					ENTITY::APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS(
					    handle,
					    1,
					    0.0f,
					    0.0f,
					    _VehicleJumpForce.GetState(),
					    FALSE,
					    FALSE,
					    TRUE,
					    FALSE);
					m_LastJump = now;
				}
			}
		}
	};

	static VehicleJump _VehicleJump{"vehiclejump", "Vehicle Jump", "Press Space (Handbrake) to jump your vehicle into the air"};

	// 3. Engine Power / Top Speed Multiplier (引擎动力倍率)
	static FloatCommand _VehiclePowerMultiplier{
		"vehpowermult",
		"Power Multiplier",
		"Engine torque and top speed boost multiplier",
		1.0f,
		20.0f,
		2.0f};

	class VehiclePowerMod : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		void OnTick() override
		{
			auto veh = Self::GetVehicle();
			if (!veh || !veh.IsValid())
				return;

			const int handle = veh.GetHandle();
			const float mult = _VehiclePowerMultiplier.GetState();
			VEHICLE::MODIFY_VEHICLE_TOP_SPEED(handle, mult * 15.0f);
			VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE(handle, mult);
		}

		void OnDisable() override
		{
			if (auto veh = Self::GetVehicle(); veh && veh.IsValid())
			{
				const int handle = veh.GetHandle();
				VEHICLE::MODIFY_VEHICLE_TOP_SPEED(handle, 1.0f);
				VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE(handle, 1.0f);
			}
		}
	};

	static VehiclePowerMod _VehiclePowerMod{"vehpowermod", "Engine Power Multiplier", "Increases your current vehicle's acceleration and top speed"};

	// 4. Rainbow Paint (彩虹渐变车漆)
	static IntCommand _RainbowPaintSpeed{
		"rainbowpaintspeed",
		"Rainbow Speed",
		"Color transition speed for Rainbow Paint",
		1,
		20,
		3};

	class RainbowPaint : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		Color m_Color{255.0f, 0.0f, 0.0f, 255.0f};

		void OnTick() override
		{
			auto veh = Self::GetVehicle();
			if (!veh || !veh.IsValid())
				return;

			RainbowColor(m_Color, _RainbowPaintSpeed.GetState(), RainbowColorStyle::Fade);

			const int handle = veh.GetHandle();
			const int r = static_cast<int>(m_Color.r);
			const int g = static_cast<int>(m_Color.g);
			const int b = static_cast<int>(m_Color.b);

			VEHICLE::SET_VEHICLE_CUSTOM_PRIMARY_COLOUR(handle, r, g, b);
			VEHICLE::SET_VEHICLE_CUSTOM_SECONDARY_COLOUR(handle, r, g, b);
		}
	};

	static RainbowPaint _RainbowPaint{"rainbowpaint", "Rainbow Paint", "Smoothly cycles custom RGB rainbow colors on your current vehicle"};

	// 5. Clear Road (一键清障 & 自动清障)
	static void PushNearbyTrafficAway(float radius, float impulse)
	{
		auto selfPed = Self::GetPed();
		if (!selfPed)
			return;

		auto selfVeh = Self::GetVehicle();
		const int selfVehHandle = (selfVeh && selfVeh.IsValid()) ? selfVeh.GetHandle() : 0;
		const auto selfPos = selfPed.GetPosition();

		for (auto veh : Pools::GetVehicles())
		{
			if (!veh || !veh.IsValid())
				continue;

			const int handle = veh.GetHandle();
			if (handle == selfVehHandle)
				continue;

			// Skip vehicles driven by players
			const int driver = VEHICLE::GET_PED_IN_VEHICLE_SEAT(handle, -1, FALSE);
			if (driver && PED::IS_PED_A_PLAYER(driver))
				continue;

			const auto vPos = veh.GetPosition();
			const float dx = vPos.x - selfPos.x;
			const float dy = vPos.y - selfPos.y;
			const float dist = std::hypot(dx, dy);
			if (dist < 0.5f || dist > radius)
				continue;

			const float nx = dx / dist;
			const float ny = dy / dist;

			NETWORK::NETWORK_REQUEST_CONTROL_OF_ENTITY(handle);
			ENTITY::APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS(
			    handle,
			    1,
			    nx * impulse,
			    ny * impulse,
			    impulse * 0.35f,
			    FALSE,
			    FALSE,
			    TRUE,
			    FALSE);
		}
	}

	class ClearRoad : public Command
	{
		using Command::Command;

		void OnCall() override
		{
			PushNearbyTrafficAway(32.0f, 32.0f);
		}
	};

	static ClearRoad _ClearRoad{"clearroad", "Clear Road", "Pushes nearby blocking NPC vehicles out of your way"};

	class AutoClearRoad : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		void OnTick() override
		{
			auto veh = Self::GetVehicle();
			if (!veh || !veh.IsValid())
				return;

			PushNearbyTrafficAway(18.0f, 18.0f);
		}
	};

	static AutoClearRoad _AutoClearRoad{"autoclearroad", "Auto Clear Road", "Continuously parts nearby traffic vehicles while driving"};
}
