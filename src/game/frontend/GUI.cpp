#include "core/frontend/manager/UIManager.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/HotkeySystem.hpp"
#include "GUI.hpp"
#include "Menu.hpp"
#include "ESP.hpp"
#include "Overlay.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "core/renderer/Renderer.hpp"
#include "core/scripting/LuaManager.hpp"
#include "core/scripting/LuaScript.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/frontend/ChatDisplay.hpp"
#include "game/features/recovery/BusinessMonitor.hpp"
#include "game/gta/Natives.hpp"
#include "types/pad/ControllerInputs.hpp"

namespace YimMenu
{
	static BoolCommand _CompactKeypad{"compactkeypad", "Keypad navigation", "In the panel and compact layouts, use 8/2/4/6 to move, 5 to select, 0 to go back and 7/1 to switch pages.", true};

	// Translate keypad input only in supported layouts. Release a
	// forwarded key even when focus moved to a text field after the press.
	static void HandleMenuKey(UINT msg, WPARAM key)
	{
		if (msg != WM_KEYDOWN && msg != WM_KEYUP)
			return;
		if (key < VK_NUMPAD0 || key > VK_NUMPAD9)
			return;
		static constexpr ImGuiKey keys[] = {
		    ImGuiKey_Escape, ImGuiKey_PageDown, ImGuiKey_DownArrow, ImGuiKey_None,
		    ImGuiKey_LeftArrow, ImGuiKey_Enter, ImGuiKey_RightArrow, ImGuiKey_PageUp,
		    ImGuiKey_UpArrow, ImGuiKey_None};
		static bool pressed[std::size(keys)]{};
		const auto index = key - VK_NUMPAD0;
		auto& io = ImGui::GetIO();
		if (keys[index] == ImGuiKey_None)
			return;
		if (msg == WM_KEYDOWN && !pressed[index] && !io.WantTextInput && GUI::IsOpen()
		    && _CompactKeypad.GetState() && !g_HotkeySystem.IsRecording()
		    && (UIManager::GetActiveTheme() == UITheme::Compact || UIManager::GetActiveTheme() == UITheme::Panel))
		{
			io.AddKeyEvent(keys[index], true);
			pressed[index] = true;
		}
		else if (msg == WM_KEYUP && pressed[index])
		{
			io.AddKeyEvent(keys[index], false);
			pressed[index] = false;
		}
	}

	void GUI::InitImpl()
	{
		Menu::Init();

		Renderer::AddWindowProcedureCallback([this](HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
			GUI::WndProc(hwnd, msg, wparam, lparam);
		});

		Renderer::AddWindowProcedureCallback([this](HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
			LuaManager::DispatchEvent(MenuEvent::WndProc, [hwnd, msg, wparam, lparam](lua_State* state)
			{
				lua_pushinteger(state, reinterpret_cast<uintptr_t>(hwnd));
				lua_pushinteger(state, msg);
				lua_pushinteger(state, wparam);
				lua_pushinteger(state, lparam);

				return 4;
			});
		});

		Renderer::AddRendererCallback(
		    [&] {
			    Notifications::Draw();
		    },
		    -2);
		Renderer::AddRendererCallback(
		    [&] {
			    ESP::Draw();
		    },
		    -3);
		Renderer::AddRendererCallback(
		    [&] {
			    ChatDisplay::Draw();
		    },
		    -5);
		Renderer::AddRendererCallback(
		    [&] {
			    Overlay::Draw();
		    },
		    -6);
		Renderer::AddRendererCallback(
		    [] {
			    LuaManager::ForAllLoadedScripts([](std::shared_ptr<LuaScript>& script) {
				    script->GetUserInterface().DrawAlwaysDrawImGuiCallbacks();
			    });
		    },
		    -7);
		Renderer::AddRendererCallback(
		    [] {
			    if (!GUI::IsOpen())
				    return;
			    LuaManager::ForAllLoadedScripts([](std::shared_ptr<LuaScript>& script) {
				    script->GetUserInterface().DrawImGuiCallbacks();
			    });
		    },
		    -4);
		
		Renderer::SetSafeToRender();
	}

	void GUI::ToggleMouse()
	{
		if (!ImGui::GetCurrentContext())
			return;
		auto& io = ImGui::GetIO();
		const bool enabled = IsOpen() || IsOnboarding() || IsMouseOverridden();
		io.MouseDrawCursor = enabled;
		if (enabled)
			io.ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
		else
			io.ConfigFlags |= ImGuiConfigFlags_NoMouse;
	}

	void GUI::WndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
	{
		HandleMenuKey(msg, wparam);
		if (msg == WM_KEYUP 
			&& (wparam == VK_INSERT || (wparam == VK_OEM_5 && (GetKeyState(VK_CONTROL) & 0x8000) != 0)))
		{
			// Persist and restore the cursor position between menu instances
			static POINT CursorCoords{};
			if (m_IsOpen)
			{
				GetCursorPos(&CursorCoords);
				HotkeySystem::SetBeingModifed(false);
			}
			else if (CursorCoords.x + CursorCoords.y)
			{
				RECT client{};
				auto local = CursorCoords;
				if (GetClientRect(hwnd, &client) && ScreenToClient(hwnd, &local) && PtInRect(&client, local))
					SetCursorPos(CursorCoords.x, CursorCoords.y);
			}
			if (!GUI::IsOnboarding())
				Toggle();
			ToggleMouse(); 
		}
	}
	
	void GUI::SetOnboardingImpl(bool state)
	{
		m_Onboarding = state;
		ToggleMouse();
	}

	void GUI::RunScriptImpl()
	{
		while (g_Running)
		{
			BusinessMonitor::Update();
			if (Renderer::IsInitialized() && (GUI::IsOpen() || GUI::IsMouseOverridden()))
			{
				if (UIManager::ShowingContentWindow() || GUI::IsMouseOverridden())
				{
					if (GUI::IsUsingKeyboard() && PAD::IS_USING_KEYBOARD_AND_MOUSE(0))
					{
						PAD::DISABLE_ALL_CONTROL_ACTIONS(0);
					}
					else
					{
						static constexpr auto controls = std::to_array<ControllerInputs>({ControllerInputs::INPUT_LOOK_LR, ControllerInputs::INPUT_LOOK_UD, ControllerInputs::INPUT_ATTACK, ControllerInputs::INPUT_AIM, ControllerInputs::INPUT_DUCK, ControllerInputs::INPUT_SELECT_WEAPON, ControllerInputs::INPUT_VEH_AIM, ControllerInputs::INPUT_VEH_ATTACK, ControllerInputs::INPUT_VEH_ATTACK2, ControllerInputs::INPUT_VEH_NEXT_RADIO, ControllerInputs::INPUT_VEH_PASSENGER_AIM, ControllerInputs::INPUT_VEH_PASSENGER_ATTACK, ControllerInputs::INPUT_VEH_SELECT_NEXT_WEAPON, ControllerInputs::INPUT_VEH_SELECT_PREV_WEAPON, ControllerInputs::INPUT_VEH_MOUSE_CONTROL_OVERRIDE, ControllerInputs::INPUT_MELEE_ATTACK_ALTERNATE, ControllerInputs::INPUT_FRONTEND_Y, ControllerInputs::INPUT_ATTACK2, ControllerInputs::INPUT_PREV_WEAPON, ControllerInputs::INPUT_NEXT_WEAPON, ControllerInputs::INPUT_VEH_DRIVE_LOOK, ControllerInputs::INPUT_VEH_DRIVE_LOOK2});

						for (const auto& control : controls)
							PAD::DISABLE_CONTROL_ACTION(0, static_cast<int>(control), true);
					}
				}
			}

			ScriptMgr::Yield();
		}
	}
}
