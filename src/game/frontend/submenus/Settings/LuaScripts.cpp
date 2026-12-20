#include "LuaScripts.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/scripting/LuaManager.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/widgets/imgui_colors.h"
#include "core/filemgr/FileMgr.hpp"
#include "core/frontend/Notifications.hpp"
#include <shellapi.h>

namespace YimMenu::Submenus
{
	static std::string GetScriptLabel(std::string_view path, bool disabled = false)
	{
		static const auto root = std::filesystem::canonical(FileMgr::GetProjectFolder("./scripts").Path());
		auto relative = std::filesystem::path(path).lexically_normal().lexically_relative(root);
		if (relative.empty() || *relative.begin() == "..")
			relative = std::filesystem::path(path).filename();
		if (disabled && *relative.begin() == "disabled")
			relative = relative.lexically_relative("disabled");
		return relative.generic_string();
	}

	static void DrawLoadedScript(std::shared_ptr<LuaScript>& script, std::shared_ptr<LuaScript>& selected_script)
	{
		auto label = GetScriptLabel(script->GetPath());
		if (script->GetLoadState() == LuaScript::LoadState::PAUSED)
			label += TR(" (Paused)");
		ImGui::PushID(script->GetPath().data());
		if (ImGui::Selectable(label.c_str(), script == selected_script))
			selected_script = script;
		ImGui::PopID();
		if (ImGui::IsItemHovered())
			ImGui::SetTooltip("%s", script->GetLoadState() == LuaScript::LoadState::PAUSED ? TR("Paused. Select this script to resume it.") : script->GetPath().data());
	}

	std::shared_ptr<Category> BuildLuaScriptsMenu()
	{
		auto menu = std::make_shared<Category>("Lua Scripts");

		static std::shared_ptr<LuaScript> selectedScript;

		menu->AddItem(std::make_unique<ImGuiItem>([] {
			const auto& style = ImGui::GetStyle();
			const float available = ImGui::GetContentRegionAvail().x;
			const bool columns = available >= 30.0f * ImGui::GetFontSize() + style.ItemSpacing.x;
			const float width = columns ? (available - style.ItemSpacing.x) * 0.5f : available;
			const float height = (columns ? 15.0f : 6.0f) * ImGui::GetTextLineHeightWithSpacing();
			ImGui::BeginGroup();
			ImGui::TextUnformatted(TR("Enabled"));
			if (ImGui::BeginListBox("##enabledluascripts", {width, height}))
			{
				LuaManager::ForAllLoadedScripts([](std::shared_ptr<LuaScript>& script) {
					if (!LuaManager::IsIncludeScript(std::filesystem::path(script->GetPath())) && script->GetLoadState() != LuaScript::LoadState::UNLOADED)
						DrawLoadedScript(script, selectedScript);
				});
				ImGui::EndListBox();
			}
			ImGui::EndGroup();
			if (columns)
				ImGui::SameLine();
			ImGui::BeginGroup();
			ImGui::TextUnformatted(TR("Disabled"));
			if (ImGui::BeginListBox("##disabledluascripts", {width, height}))
			{
				static std::optional<std::string> loadingScript;

				ImGui::PushStyleColor(ImGuiCol_Text, ImGui::Colors::Gray.Value);
				LuaManager::ForAllUnloadedScripts([](LuaManager::UnloadedScript& script) {
					if (LuaManager::IsIncludeScript(std::filesystem::path(script.m_Path)))
						return;
					auto label = GetScriptLabel(script.m_Path, true);
					ImGui::PushID(script.m_Path.c_str());
					if (ImGui::Selectable(label.c_str(), false))
					{
						loadingScript = script.m_Path;
					}
					ImGui::PopID();

					if (ImGui::IsItemHovered())
					{
						ImGui::SetTooltip("%s", TR("Click to enable this script"));
					}
				});
				ImGui::PopStyleColor();

				if (loadingScript)
				{
					LuaManager::LoadScript(*loadingScript);
					loadingScript = std::nullopt;
				}

				ImGui::EndListBox();
			}
			ImGui::EndGroup();

			if (ImGui::Button(TR("Open Lua Scripts Folder")))
			{
				auto folder = std::filesystem::canonical(FileMgr::GetProjectFolder("./scripts").Path());
				auto result = ShellExecuteW(nullptr, L"open", folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
				if (reinterpret_cast<std::intptr_t>(result) <= 32)
					Notifications::Show("Lua Scripts", "Unable to open the scripts folder", NotificationType::Error);
			}

			ImGui::BeginGroup();
			if (selectedScript && (selectedScript->GetLoadState() == LuaScript::LoadState::UNLOADED || LuaManager::IsIncludeScript(std::filesystem::path(selectedScript->GetPath()))))
				selectedScript.reset();

			if (selectedScript)
			{
				auto label = GetScriptLabel(selectedScript->GetPath());
				ImGui::TextWrapped("%s", label.c_str());

				bool paused = selectedScript->GetLoadState() == LuaScript::LoadState::PAUSED;
				bool running = selectedScript->IsRunning();
				const char* pauseLabel = paused ? TR("Resume") : TR("Pause");
				const bool inlineActions = available >= ImGui::CalcTextSize(pauseLabel).x + ImGui::CalcTextSize(TR("Reload")).x
				    + ImGui::CalcTextSize(TR("Disable")).x + 6.0f * style.FramePadding.x + 2.0f * style.ItemSpacing.x;
				ImGui::BeginDisabled(!paused && !running);
				if (ImGui::Button(pauseLabel))
				{
					FiberPool::Push([script = selectedScript, paused] {
						if (paused)
							script->Resume();
						else
							script->Pause();
					});
				}
				ImGui::EndDisabled();
				if (inlineActions)
					ImGui::SameLine();
				ImGui::BeginDisabled(!running);
				if (ImGui::Button(TR("Reload")))
				{
					FiberPool::Push([script = selectedScript] {
						script->Reload();
					});
				}
				if (inlineActions)
					ImGui::SameLine();
				if (ImGui::Button(TR("Disable")))
				{
					LuaManager::DisableScript(std::string(selectedScript->GetPath()));
				}
				ImGui::EndDisabled();
			}
			ImGui::EndGroup();
		}));

		return menu;
	}
}
