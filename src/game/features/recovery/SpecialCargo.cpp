#include "core/backend/FiberPool.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/frontend/Notifications.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/renderer/D3D12Hook.hpp"
#include "game/frontend/GUI.hpp"
#include "game/gta/Natives.hpp"
#include "game/gta/Scripts.hpp"
#include "types/script/globals/GPBD_FM.hpp"
#include "types/script/globals/GPBD_FM_3.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <map>
#include <optional>

namespace YimMenu::Features::SpecialCargo
{
	using Clock = std::chrono::steady_clock;
	static constexpr int Capacity = 111;
	static constexpr auto OfficeApp = "appsecuroserv"_J;

	// Persist the property ID, not its position in the player's warehouse list.
	static const std::vector<std::pair<int, const char*>> Warehouses{
	    {0, "Select a large warehouse"},
	    {6, "Xero Gas Factory"},
	    {8, "Bilgeco Warehouse"},
	    {16, "Logistics Depot"},
	    {17, "Darnell Bros Warehouse"},
	    {18, "Wholesale Furniture"},
	    {19, "Cypress Warehouses"},
	    {20, "West Vinewood Backlot"},
	    {22, "Walker & Sons Warehouse"},
	};
	static const std::vector<std::pair<int, const char*>> Shipments{
	    {1, "1 crate"},
	    {2, "2 crates"},
	    {3, "3 crates"},
	};
	static ListCommand _Warehouse{"ceocargowarehouse", "Large warehouse", "Choose a large Special Cargo warehouse you own.", Warehouses, 0};
	static ListCommand _Crates{"ceocargocrates", "Crates per order", "The game charges the current SecuroServ price for each order.", Shipments, 3};

	static bool InFreemode(int player)
	{
		return player >= 0 && player < 32 && NETWORK::NETWORK_IS_SESSION_STARTED()
		    && !NETWORK::NETWORK_IS_IN_TRANSITION() && !NETWORK::NETWORK_IS_ACTIVITY_SESSION()
		    && !STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS() && PLAYER::PLAYER_ID() == player
		    && PLAYER::IS_PLAYER_PLAYING(player) && SCRIPT::GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH("freemode"_J) > 0;
	}

	static bool IsCeo(int player)
	{
		const auto* fm = GPBD_FM_3::Get();
		if (!fm)
			return false;
		const auto& org = fm->Entries.Data[player].BossGoon;
		return org.Boss == player && !org.IsMC;
	}

	static bool Cancelled()
	{
		return GetForegroundWindow() != D3D12Hook::GetWindow() || GUI::IsOpen() || GUI::IsMouseOverridden()
		    || HUD::IS_PAUSE_MENU_ACTIVE() || HUD::IS_WARNING_MESSAGE_ACTIVE() || HUD::IS_MP_TEXT_CHAT_TYPING()
		    || HUD::IS_SOCIAL_CLUB_ACTIVE() || CUTSCENE::IS_CUTSCENE_ACTIVE()
		    || (GetAsyncKeyState(VK_BACK) & 0x8000) || PAD::IS_CONTROL_PRESSED(2, 202)
		    || PAD::IS_DISABLED_CONTROL_PRESSED(2, 202) || PAD::IS_DISABLED_CONTROL_PRESSED(2, 238);
	}

	static bool Sourcing(int player)
	{
		const auto* fm = GPBD_FM_3::Get();
		if (!fm)
			return false;
		const auto& local = fm->Entries.Data[player];
		return local.BossGoon.CurrentActivity == eActivityType::BuySpecialCargo
		    || local.CurrentFreemodeActivity == eActivityType::BuySpecialCargo;
	}

	struct Order
	{
		int player;
		int warehouse;
		int crates;
		int slot = -1;

		bool StillAvailable() const
		{
			const auto* fm = GPBD_FM::Get();
			if (!fm || slot < 0 || slot >= 5)
				return false;
			const auto& info = fm->Entries.Data[player].PropertyData.ExecutiveWarehouseInfos.Data[slot];
			return info.Index == warehouse && info.Stock >= 0 && info.Stock <= Capacity - crates;
		}
	};

	// SecuroServ exposes the current screen, hovered button and selected property.
	// Let the game handle pricing, purchase confirmation, cooldowns and job creation.
	class OfficeScreen
	{
		enum Screen { Login = 0, Stats = 1, Map = 2, Branch = 3 };
		enum Button { SignIn = 1001, SpecialCargo = 1001, FirstWarehouse = 2007, FirstShipment = 3008, Confirm = 3012, Cancel = 3013 };

		const Order m_Order;
		int m_Thread;
		int m_Movie = 0;
		Clock::time_point m_Deadline = Clock::now() + 20s;
		std::optional<ImVec2> m_OrderCursor;

		static ImVec2 Cursor()
		{
			return {PAD::GET_DISABLED_CONTROL_NORMAL(2, 239), PAD::GET_DISABLED_CONTROL_NORMAL(2, 240)};
		}

		bool Active() const
		{
			if (m_OrderCursor)
			{
				const auto cursor = Cursor();
				if (std::abs(cursor.x - m_OrderCursor->x) > 0.003f || std::abs(cursor.y - m_OrderCursor->y) > 0.003f)
					return false;
			}
			return Clock::now() < m_Deadline && InFreemode(m_Order.player) && SCRIPT::IS_THREAD_ACTIVE(m_Thread)
			    && !Cancelled() && !PAD::IS_DISABLED_CONTROL_PRESSED(2, 237) && !PAD::IS_CONTROL_PRESSED(2, 237)
			    && !PAD::IS_DISABLED_CONTROL_PRESSED(2, 201) && !PAD::IS_CONTROL_PRESSED(2, 201);
		}

		int Query(const char* name) const
		{
			if (!GRAPHICS::BEGIN_SCALEFORM_MOVIE_METHOD(m_Movie, name))
				return -1;
			return GRAPHICS::END_SCALEFORM_MOVIE_METHOD_RETURN_VALUE();
		}

		std::optional<int> Result(int query) const
		{
			const auto until = Clock::now() + 750ms;
			if (query < 0)
				return std::nullopt;
			while (!GRAPHICS::IS_SCALEFORM_MOVIE_METHOD_RETURN_VALUE_READY(query))
			{
				if (Clock::now() >= until || !Active())
					return std::nullopt;
				ScriptMgr::Yield();
			}
			return GRAPHICS::GET_SCALEFORM_MOVIE_METHOD_RETURN_VALUE_INT(query);
		}

		bool WaitForScreen(Screen expected) const
		{
			const auto until = Clock::now() + 5s;
			while (Active() && Clock::now() < until)
			{
				const auto current = Result(Query("GET_CURRENT_SCREEN_ID"));
				if (!current)
					return false;
				if (*current == expected)
					return true;
				ScriptMgr::Yield();
			}
			return false;
		}

		bool MoveCursor(ImVec2 point) const
		{
			if (!GRAPHICS::BEGIN_SCALEFORM_MOVIE_METHOD(m_Movie, "SET_MOUSE_INPUT"))
				return false;
			GRAPHICS::SCALEFORM_MOVIE_METHOD_ADD_PARAM_FLOAT(point.x);
			GRAPHICS::SCALEFORM_MOVIE_METHOD_ADD_PARAM_FLOAT(point.y);
			GRAPHICS::END_SCALEFORM_MOVIE_METHOD();
			return true;
		}

		int Hover(ImVec2 point) const
		{
			return MoveCursor(point) ? Query("GET_CURRENT_SELECTION") : -1;
		}

		// Use the app's hit testing rather than assuming a fixed screen resolution.
		// Moving the in-game cursor here never accepts a button.
		bool Focus(Screen screen, int button) const
		{
			if (!Active() || Result(Query("GET_CURRENT_SCREEN_ID")) != screen)
				return false;
			if (!GRAPHICS::BEGIN_SCALEFORM_MOVIE_METHOD(m_Movie, "SET_INPUT_EVENT"))
				return false;
			GRAPHICS::SCALEFORM_MOVIE_METHOD_ADD_PARAM_INT(300); // KEY_DOWN enables the app's selection reporting
			GRAPHICS::END_SCALEFORM_MOVIE_METHOD();

			static std::map<std::pair<int, int>, ImVec2> positions;
			const auto key = std::make_pair(static_cast<int>(screen), button);
			if (auto it = positions.find(key); it != positions.end())
			{
				const auto hovered = Result(Hover(it->second));
				if (!hovered)
					return false;
				if (*hovered == button)
					return true;
			}

			constexpr int columns = 32, rows = 24, batch = 8;
			for (int base = 0; base < columns * rows && Active(); base += batch)
			{
				std::array<int, batch> queries{};
				std::array<ImVec2, batch> points{};
				for (int i = 0; i < batch; ++i)
				{
					// Visit the center and different rows first, then fill in the gaps.
					const int cell = ((base + i) * 197 + (rows / 2) * columns + columns / 2) % (columns * rows);
					points[i] = {(cell % columns + 0.5f) / columns, (cell / columns + 0.5f) / rows};
					queries[i] = Hover(points[i]);
				}
				// Restore the visible cursor before the next frame.
				MoveCursor(Cursor());
				std::optional<ImVec2> found;
				for (int i = 0; i < batch; ++i)
				{
					const auto id = Result(queries[i]);
					if (!id)
						return false;
					if (*id == button)
						found = points[i];
				}
				if (found)
				{
					if (!Active() || Result(Hover(*found)) != button)
						return false;
					positions[key] = *found;
					return true;
				}
				ScriptMgr::Yield();
			}
			return false;
		}

		bool Accept(Screen screen, int button) const
		{
			if (!Focus(screen, button))
				return false;
			// The app numbers properties from zero. Never substitute another warehouse.
			const auto page = Query("GET_CURRENT_SCREEN_ID");
			const auto selection = Query("GET_CURRENT_SELECTION");
			const auto warehouse = screen == Map ? Query("GET_SELECTED_WAREHOUSE_ID") : -1;
			const auto current = Result(page);
			const auto hovered = Result(selection);
			const auto selected = screen == Map ? Result(warehouse) : std::optional<int>{};
			if (current != screen || hovered != button || (screen == Map && selected != m_Order.warehouse - 1)
			    || !Active() || !IsCeo(m_Order.player) || !m_Order.StillAvailable() || Sourcing(m_Order.player))
				return false;
			if (!PAD::SET_CONTROL_VALUE_NEXT_FRAME(2, 201, 1.0f))
				return false;
			ScriptMgr::Yield();
			if (button != Confirm && Cancelled())
				return false;
			ScriptMgr::Yield();
			return true;
		}

	public:
		OfficeScreen(Order order, int thread) : m_Order(order), m_Thread(thread) {}
		~OfficeScreen()
		{
			if (m_Movie)
				GRAPHICS::SET_SCALEFORM_MOVIE_AS_NO_LONGER_NEEDED(&m_Movie);
		}

		const char* Submit()
		{
			const auto unavailable = TR("Could not open the SecuroServ computer.");
			const auto until = Clock::now() + 5s;
			while (Active() && !GRAPHICS::HAS_SCALEFORM_MOVIE_FILENAME_LOADED("securoserv") && Clock::now() < until)
				ScriptMgr::Yield();
			if (!Active() || !GRAPHICS::HAS_SCALEFORM_MOVIE_FILENAME_LOADED("securoserv"))
				return unavailable;
			m_Movie = GRAPHICS::REQUEST_SCALEFORM_MOVIE("securoserv");
			while (m_Movie && Active() && !GRAPHICS::HAS_SCALEFORM_MOVIE_LOADED(m_Movie) && Clock::now() < until)
				ScriptMgr::Yield();
			if (!m_Movie || !Active() || !GRAPHICS::HAS_SCALEFORM_MOVIE_LOADED(m_Movie))
				return unavailable;

			auto page = Result(Query("GET_CURRENT_SCREEN_ID"));
			if (!page)
				return unavailable;
			if (*page == Login || *page == -1)
			{
				if (!WaitForScreen(Login) || !Accept(Login, SignIn) || !WaitForScreen(Branch))
					return TR("Stopped at the SecuroServ login screen.");
				page = Branch;
			}
			if (*page == Branch && (!Accept(Branch, SpecialCargo) || !WaitForScreen(Stats)))
				return TR("Could not open the Special Cargo list.");
			if ((*page != Stats && *page != Branch) || !Accept(Stats, FirstWarehouse + m_Order.slot)
			    || !WaitForScreen(Map) || Result(Query("GET_SELECTED_WAREHOUSE_ID")) != m_Order.warehouse - 1)
				return TR("Could not confirm the selected warehouse. Order stopped.");

			m_OrderCursor = Cursor();
			if (!Accept(Map, FirstShipment + m_Order.crates - 1))
				return TR("Shipment unavailable. Check warehouse space and cooldown.");
			// A rejected order has only an OK button. Require a two-button confirmation.
			if (!Focus(Map, Cancel) || !Accept(Map, Confirm))
				return TR("Purchase not confirmed. Check the SecuroServ message.");
			return nullptr;
		}
	};

	class SourceCargo : public Command
	{
		using Command::Command;
		bool m_Running = false;
		Clock::time_point m_LastPress{};

		void OnCall() override
		{
			const auto now = Clock::now();
			const auto last = m_LastPress;
			m_LastPress = now;
			if (m_Running || now - last < 750ms)
				return;
			m_Running = true;
			FiberPool::Push([this] {
				Run();
				m_LastPress = Clock::now();
				m_Running = false;
			});
		}

		static void Run()
		{
			Order order{PLAYER::PLAYER_ID(), _Warehouse.GetState(), _Crates.GetState()};
			if (!InFreemode(order.player) || !IsCeo(order.player))
			{
				Notifications::Show("Special Cargo", "Register as a CEO in Freemode first.", NotificationType::Warning);
				return;
			}
			if (Sourcing(order.player) || Scripts::IsScriptActive(OfficeApp))
			{
				Notifications::Show("Special Cargo", "Finish the current sourcing job or close SecuroServ first.", NotificationType::Warning);
				return;
			}
			const auto* fm = GPBD_FM::Get();
			if (!fm || !order.warehouse || order.crates < 1 || order.crates > 3
			    || std::ranges::find(Warehouses, order.warehouse, &std::pair<int, const char*>::first) == Warehouses.end())
			{
				Notifications::Show("Special Cargo", "Select a large warehouse and a shipment size.", NotificationType::Warning);
				return;
			}

			const auto& warehouses = fm->Entries.Data[order.player].PropertyData.ExecutiveWarehouseInfos;
			for (int i = 0; i < 5; ++i)
				if (warehouses.Data[i].Index == order.warehouse)
					order.slot = i;
			if (order.slot == -1)
			{
				Notifications::Show("Special Cargo", "This character does not own the selected warehouse.", NotificationType::Warning);
				return;
			}
			if (!order.StillAvailable())
			{
				Notifications::Show("Special Cargo", "The selected warehouse has insufficient space.", NotificationType::Warning);
				return;
			}

			if (GUI::IsOpen())
			{
				GUI::Toggle();
				GUI::ToggleMouse();
			}
			const auto settle = Clock::now() + 200ms;
			do
			{
				ScriptMgr::Yield();
				if (Cancelled())
					return;
			} while (Clock::now() < settle);
			if (!InFreemode(order.player) || !IsCeo(order.player) || !order.StillAvailable() || Sourcing(order.player)
			    || Scripts::IsScriptActive(OfficeApp))
				return;

			const int thread = Scripts::StartScript(OfficeApp, eStackSizes::APP_INTERNET);
			const char* failure = thread ? OfficeScreen(order, thread).Submit() : TR("Could not open the SecuroServ computer.");
			if (failure)
			{
				LOG(WARNING) << "Special Cargo: " << failure;
				Notifications::Show("Special Cargo", failure, NotificationType::Warning);
				return;
			}

			const auto until = Clock::now() + 12s;
			while (InFreemode(order.player) && Clock::now() < until)
			{
				if (Sourcing(order.player))
				{
					Notifications::Show("Special Cargo", Localization::Format("Sourcing started for {} crates.", order.crates), NotificationType::Success);
					return;
				}
				ScriptMgr::Yield(200ms);
			}
			Notifications::Show("Special Cargo", "Order submitted. Mission start unconfirmed. Check the game before retrying.", NotificationType::Warning);
		}
	};

	static SourceCargo _SourceCargo{"ceosourcecargo", "Source Special Cargo", "Opens SecuroServ and confirms one paid shipment for your selected warehouse. Press Backspace to stop before confirmation."};
}
