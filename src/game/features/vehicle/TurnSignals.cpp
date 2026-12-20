#include "core/commands/LoopedCommand.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"

namespace YimMenu::Features
{
	class TurnSignal final : public LoopedCommand
	{
		static inline TurnSignal* s_Active = nullptr;
		const bool m_Left;
		const bool m_Right;
		int m_Vehicle = 0;

		static bool IsLocalDriver(Vehicle vehicle)
		{
			auto ped = Self::GetPed();
			return ped.IsValid() && vehicle.IsValid() && !ped.IsDead()
			    && VEHICLE::GET_PED_IN_VEHICLE_SEAT(vehicle.GetHandle(), -1, false) == ped.GetHandle()
			    && (!vehicle.IsNetworked() || vehicle.HasControl());
		}

		void SetLights(bool enabled)
		{
			// The game's indicator indices are 1 for left and 0 for right.
			if (m_Left)
				VEHICLE::SET_VEHICLE_INDICATOR_LIGHTS(m_Vehicle, 1, enabled);
			if (m_Right)
				VEHICLE::SET_VEHICLE_INDICATOR_LIGHTS(m_Vehicle, 0, enabled);
		}

		void Clear()
		{
			if (s_Active != this)
				return;

			// Clear only the sides we set on the original vehicle. Leave it
			// alone if another driver has taken the seat or control has moved.
			Vehicle previous(m_Vehicle);
			if (previous.IsValid() && (!previous.IsNetworked() || previous.HasControl()))
			{
				const int driver = VEHICLE::GET_PED_IN_VEHICLE_SEAT(m_Vehicle, -1, false);
				if (!driver || driver == Self::GetPed().GetHandle())
					SetLights(false);
			}
			m_Vehicle = 0;
			s_Active = nullptr;
		}

		void OnCall() override
		{
			// Held hotkeys repeat. Selecting a mode repeatedly should keep it on.
			if (!GetState())
				SetState(true);
		}

		void OnEnable() override
		{
			if (!GetState())
				return;
			auto vehicle = Self::GetVehicle();
			if (!IsLocalDriver(vehicle))
			{
				Notifications::Show("Turn Signals", "Take the driver's seat to use the turn signals.", NotificationType::Warning);
				SetState(false);
				return;
			}
			if (s_Active && s_Active != this)
				Stop();
			s_Active = this;
			m_Vehicle = vehicle.GetHandle();
			SetLights(true);
		}

		void OnTick() override
		{
			auto vehicle = Self::GetVehicle();
			if (vehicle.GetHandle() != m_Vehicle || !IsLocalDriver(vehicle))
				SetState(false);
		}

		void OnDisable() override
		{
			Clear();
		}

	public:
		TurnSignal(const char* name, const char* label, const char* description, bool left, bool right) :
		    LoopedCommand(name, label, description),
		    m_Left(left),
		    m_Right(right)
		{
		}

		bool ShouldSaveState() const override
		{
			return false;
		}

		static void Stop()
		{
			if (auto active = s_Active)
			{
				active->Clear();
				if (active->GetState())
					active->SetState(false);
			}
		}
	};

	class SignalsOff final : public Command
	{
		using Command::Command;

		void OnCall() override
		{
			TurnSignal::Stop();
		}
	};

	static TurnSignal _LeftSignal{"vehicleleftsignal", "Left Turn Signal", "Signal a left turn in your current vehicle", true, false};
	static TurnSignal _RightSignal{"vehiclerightsignal", "Right Turn Signal", "Signal a right turn in your current vehicle", false, true};
	static TurnSignal _Hazards{"vehiclehazards", "Hazard Lights", "Flash the left and right indicators together", true, true};
	static SignalsOff _SignalsOff{"vehiclesignalsoff", "Signals Off", "Turn off the indicators enabled here"};
}
