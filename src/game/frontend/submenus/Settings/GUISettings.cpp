#include "GUISettings.hpp"
#include "core/commands/ColorCommand.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/Commands.hpp"
#include "core/frontend/manager/styles/Compact/Compact.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/FloatCommand.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "core/frontend/manager/styles/Themes.hpp"
#include "core/renderer/Renderer.hpp"
#include "game/frontend/Menu.hpp"

#include <algorithm>
#include <cctype>

namespace YimMenu
{
	static std::vector<std::unique_ptr<ColorCommand>> g_ColorCommands;
	static std::unordered_map<std::string, float> g_RoundingValues;
	static std::unordered_map<std::string, std::unique_ptr<FloatCommand>> g_FloatCommands; // Global map for all FloatCommands
	static bool g_ColorInit = false, g_RoundingInit = false;
	static bool g_PendingThemeSave = false;
	// Layout controls are created on demand. Keep saved values from unopened tabs.
	static nlohmann::json g_ThemeValues = nlohmann::json::object();

	static const std::string kSettingsFile = [] {
		char* path = nullptr;
		size_t len = 0;
		_dupenv_s(&path, &len, "APPDATA");
		std::string full = std::string(path ? path : "") + "\\YimMenuV2\\themes.json";
		free(path);
		return full;
	}();

	static const std::string& PrettyPrintLabel(const std::string& raw)
	{
		static std::unordered_map<std::string, std::string> labels;
		static bool chinese = Localization::IsChinese();
		if (chinese != Localization::IsChinese())
		{
			chinese = !chinese;
			labels.clear();
		}
		if (auto found = labels.find(raw); found != labels.end())
			return found->second;
		std::string out = raw;
		if (out.size() > 2 && out.compare(out.size() - 2, 2, "_X") == 0)
			out.replace(out.size() - 2, 2, " Horizontal");
		else if (out.size() > 2 && out.compare(out.size() - 2, 2, "_Y") == 0)
			out.replace(out.size() - 2, 2, " Vertical");

		std::string spaced;
		spaced.reserve(out.size() + 10);
		for (size_t i = 0; i < out.size(); ++i)
		{
			if (i > 0 && std::isupper(static_cast<unsigned char>(out[i])) && std::islower(static_cast<unsigned char>(out[i - 1])))
				spaced += ' ';
			spaced += out[i] == '_' ? ' ' : out[i];
		}
		return labels.emplace(raw, Localization::TrWithId(spaced, raw)).first->second;
	}

	void SyncColorCommandsToStyle()
	{
		auto& style = ImGui::GetStyle();
		for (int i = 0; i < ImGuiCol_COUNT; i++)
			style.Colors[i] = g_ColorCommands[i]->GetState();
	}

	static void SyncRoundingToStyle()
	{
		auto& s = ImGui::GetStyle();
		for (auto& [k, v] : g_RoundingValues)
			if (k == "WindowRounding")
				s.WindowRounding = v;
			else if (k == "FrameRounding")
				s.FrameRounding = v;
			else if (k == "GrabRounding")
				s.GrabRounding = v;
			else if (k == "ScrollbarRounding")
				s.ScrollbarRounding = v;
			else if (k == "ChildRounding")
				s.ChildRounding = v;
			else if (k == "PopupRounding")
				s.PopupRounding = v;
			else if (k == "TabRounding")
				s.TabRounding = v;
	}

	static void LoadSettings()
	{
		if (!std::filesystem::exists(kSettingsFile))
			return;
		std::ifstream file(kSettingsFile);
		auto& json = g_ThemeValues;
		if (!file)
			return;
		auto loaded = nlohmann::json::parse(file, nullptr, false);
		if (!loaded.is_object())
			return;
		json = std::move(loaded);

		// Load colors
		for (int i = 0; i < ImGuiCol_COUNT; ++i)
			if (auto it = json.find(ImGui::GetStyleColorName(i)); it != json.end() && it->is_array()
			    && it->size() == 4 && std::all_of(it->begin(), it->end(), [](const auto& channel) { return channel.is_number(); }))
				g_ColorCommands[i]->SetState(ImVec4((*it)[0], (*it)[1], (*it)[2], (*it)[3]));

		// Load rounding values
		for (const char* key : {"WindowRounding", "FrameRounding", "GrabRounding", "ScrollbarRounding", "ChildRounding", "PopupRounding", "TabRounding"})
			if (auto it = json.find(key); it != json.end() && it->is_number())
				g_RoundingValues[key] = *it;
	}

	static void SaveSettings()
	{
		auto& json = g_ThemeValues;

		// Save colors
		for (int i = 0; i < ImGuiCol_COUNT; ++i)
		{
			auto c = g_ColorCommands[i]->GetState();
			json[ImGui::GetStyleColorName(i)] = {c.x, c.y, c.z, c.w};
		}

		// Save rounding
		for (auto& [k, v] : g_RoundingValues)
			json[k] = v;

		// Save floats
		for (auto& [k, cmd] : g_FloatCommands)
			json[k] = cmd->GetState();

		std::filesystem::create_directories(std::filesystem::path(kSettingsFile).parent_path());
		std::ofstream(kSettingsFile) << json.dump(4);
		g_PendingThemeSave = false;
	}

	void ApplyThemeToImGui()
	{
		auto& style = ImGui::GetStyle();

		for (int i = 0; i < ImGuiCol_COUNT; ++i)
			style.Colors[i] = g_ColorCommands[i]->GetState();

		style.WindowRounding = g_RoundingValues["WindowRounding"];
		style.FrameRounding = g_RoundingValues["FrameRounding"];
		style.GrabRounding = g_RoundingValues["GrabRounding"];
		style.ScrollbarRounding = g_RoundingValues["ScrollbarRounding"];
		style.ChildRounding = g_RoundingValues["ChildRounding"];
		style.PopupRounding = g_RoundingValues["PopupRounding"];
		style.TabRounding = g_RoundingValues["TabRounding"];
	}

	static void SyncStyleToCommands(bool includeRounding)
	{
		const auto& style = ImGui::GetStyle();
		for (int i = 0; i < ImGuiCol_COUNT && i < static_cast<int>(g_ColorCommands.size()); ++i)
			g_ColorCommands[i]->SetState(style.Colors[i]);

		if (!includeRounding)
			return;

		g_RoundingValues["WindowRounding"] = style.WindowRounding;
		g_RoundingValues["FrameRounding"] = style.FrameRounding;
		g_RoundingValues["GrabRounding"] = style.GrabRounding;
		g_RoundingValues["ScrollbarRounding"] = style.ScrollbarRounding;
		g_RoundingValues["ChildRounding"] = style.ChildRounding;
		g_RoundingValues["PopupRounding"] = style.PopupRounding;
		g_RoundingValues["TabRounding"] = style.TabRounding;
	}

	void ApplyAndSaveThemePreset(ThemePreset preset)
	{
		InitializeColorCommands();
		ApplyColorPresetToStyle(preset);
		SyncStyleToCommands(!Compact::active);
		if (Compact::active && !Compact::wide)
			if (auto* dusk = Commands::GetCommand<BoolCommand>("compactdusk"_J); dusk && dusk->GetState())
				dusk->SetState(false);
		SaveSettings();
	}

	void ResetThemeToDefault()
	{
		InitializeColorCommands();
		DefaultStyle();
		SyncStyleToCommands(true);
		SaveSettings();
	}


	void InitializeColorCommands()
	{
		if (g_ColorInit)
			return;
		auto& style = ImGui::GetStyle();
		for (int i = 0; i < ImGuiCol_COUNT; ++i)
			g_ColorCommands.emplace_back(std::make_unique<ColorCommand>(
			    "ColorCommand." + std::string(ImGui::GetStyleColorName(i)),
			    ImGui::GetStyleColorName(i),
			    "Edit color for " + std::string(ImGui::GetStyleColorName(i)),
			    style.Colors[i]));

		if (!g_RoundingInit)
		{
			g_RoundingInit = true;
			g_RoundingValues = {
			    {"WindowRounding", style.WindowRounding},
			    {"FrameRounding", style.FrameRounding},
			    {"GrabRounding", style.GrabRounding},
			    {"ScrollbarRounding", style.ScrollbarRounding},
			    {"ChildRounding", style.ChildRounding},
			    {"PopupRounding", style.PopupRounding},
			    {"TabRounding", style.TabRounding}};
		}

		LoadSettings();
		SyncColorCommandsToStyle();
		SyncRoundingToStyle();
		g_ColorInit = true;
	}

	static std::string StyleField(const std::string& name)
	{
		const auto& label = PrettyPrintLabel(name);
		if (!Compact::active)
			return label;
		const float width = std::max(ImGui::GetFontSize() * 10.f, ImGui::GetContentRegionAvail().x * .52f);
		return Compact::Field(label, width);
	}

	static void DrawStyleFloat(const std::string& name, float& v, float min, float max)
	{
		auto& cmd = g_FloatCommands[name];
		if (!cmd)
		{
			if (auto it = g_ThemeValues.find(name); it != g_ThemeValues.end() && it->is_number())
				v = std::clamp(it->get<float>(), min, max);
			cmd = std::make_unique<FloatCommand>(name, name, "Adjust " + name, min, max, v);
		}
		float newVal = cmd->GetState();
		if (ImGui::SliderFloat(StyleField(name).c_str(), &newVal, min, max, "%.1f"))
		{
			cmd->SetState(newVal);
			v = newVal;
			g_PendingThemeSave = true;
		}
	}

	static void DrawStyleVec2(const std::string& label, float& x, float& y, float min, float max)
	{
		DrawStyleFloat(label + "_X", x, min, max);
		DrawStyleFloat(label + "_Y", y, min, max);
	}

	static void DrawColorsTab()
	{
		bool changed = false;
		ImGui::TextUnformatted(TR("Modify Colors:"));
		ImGui::Separator();
		for (int i = 0; i < ImGuiCol_COUNT; ++i)
		{
			auto& cmd = g_ColorCommands[i];
			auto col = cmd->GetState();

			if (ImGui::ColorEdit4(StyleField(ImGui::GetStyleColorName(i)).c_str(), &col.x))
			{
				cmd->SetState(col);
				changed = true;
			}
		}
		if (changed)
		{
			SyncColorCommandsToStyle();
			g_PendingThemeSave = true;
		}
	}

	static void DrawRoundingTab()
	{
		bool changed = false;
		ImGui::TextUnformatted(TR("Adjust Rounding:"));
		ImGui::Separator();
		for (auto& [k, v] : g_RoundingValues)
			if (ImGui::SliderFloat(StyleField(k).c_str(), &v, 0.0f, 20.0f, "%.1f"))
				changed = true;

		if (changed)
		{
			SyncRoundingToStyle();
			g_PendingThemeSave = true;
		}
	}

	static void DrawLayoutTab()
	{
		auto& s = ImGui::GetStyle();
		ImGui::TextUnformatted(TR("Layout & Alignment:"));
		ImGui::Separator();
		DrawStyleVec2("WindowPadding", s.WindowPadding.x, s.WindowPadding.y, 0.f, 32.f);
		DrawStyleVec2("ItemSpacing", s.ItemSpacing.x, s.ItemSpacing.y, 0.f, 32.f);
		DrawStyleVec2("ItemInnerSpacing", s.ItemInnerSpacing.x, s.ItemInnerSpacing.y, 0.f, 32.f);
		DrawStyleVec2("TouchExtraPadding", s.TouchExtraPadding.x, s.TouchExtraPadding.y, 0.f, 32.f);
		DrawStyleVec2("DisplaySafeAreaPadding", s.DisplaySafeAreaPadding.x, s.DisplaySafeAreaPadding.y, 0.f, 32.f);

		DrawStyleFloat("IndentSpacing", s.IndentSpacing, 0.f, 64.f);
		DrawStyleFloat("ColumnsMinSpacing", s.ColumnsMinSpacing, 0.f, 64.f);

		DrawStyleVec2("WindowTitleAlign", s.WindowTitleAlign.x, s.WindowTitleAlign.y, 0.f, 1.f);
		DrawStyleVec2("ButtonTextAlign", s.ButtonTextAlign.x, s.ButtonTextAlign.y, 0.f, 1.f);
		DrawStyleVec2("SelectableTextAlign", s.SelectableTextAlign.x, s.SelectableTextAlign.y, 0.f, 1.f);
	}

	static void DrawBorderTab()
	{
		auto& s = ImGui::GetStyle();
		ImGui::TextUnformatted(TR("Border Sizes:"));
		ImGui::Separator();
		DrawStyleFloat("WindowBorderSize", s.WindowBorderSize, 0.f, 8.f);
		DrawStyleFloat("FrameBorderSize", s.FrameBorderSize, 0.f, 8.f);
		DrawStyleFloat("TabBorderSize", s.TabBorderSize, 0.f, 8.f);
		DrawStyleFloat("PopupBorderSize", s.PopupBorderSize, 0.f, 8.f);
	}

	static void DrawGlobalTab()
	{
		auto& s = ImGui::GetStyle();
		ImGui::TextUnformatted(TR("Global Settings:"));
		ImGui::Separator();
		DrawStyleFloat("GlobalAlpha", s.Alpha, 0.1f, 1.f);
		DrawStyleFloat("DisabledAlpha", s.DisabledAlpha, 0.f, 1.f);
		DrawStyleFloat("MouseCursorScale", s.MouseCursorScale, 0.5f, 2.f);
		DrawStyleFloat("CurveTessellationTol", s.CurveTessellationTol, 0.1f, 10.f);
	}

	static void DrawFontTab()
	{
		using namespace Menu::Font;
		const int current = GetPercent();
		static int pending = current;
		static int previous = current;
		if (previous != current)
			pending = previous = current;

		ImGui::TextUnformatted(TR("Font Configuration:"));
		ImGui::Separator();
		ImGui::Text(IsAutomatic() ? TR("Automatic scale: %d%%") : TR("Manual scale: %d%%"), current);
		ImGui::TextUnformatted(TR("Font Scale"));
		ImGui::SetNextItemWidth(std::min(ImGui::GetContentRegionAvail().x, ImGui::GetFontSize() * 18.0f));
		ImGui::SliderInt("##menu_font_percent", &pending, MinPercent, MaxPercent, "%d%%", ImGuiSliderFlags_AlwaysClamp);
		if (ImGui::Button(TR("Apply Font Scale")))
			SetPercent(pending);
		const char* reset = TR("Use Automatic Scaling");
		const auto& style = ImGui::GetStyle();
		if (ImGui::GetItemRectSize().x + style.ItemSpacing.x + ImGui::CalcTextSize(reset).x + 2 * style.FramePadding.x <= ImGui::GetContentRegionAvail().x)
			ImGui::SameLine();
		if (ImGui::Button(reset))
		{
			SetPercent(0);
			pending = GetPercent();
		}
	}

	std::shared_ptr<Category> DrawGUISettingsMenu()
	{
		InitializeColorCommands();
		// Keep live preview during drags, including popup color pickers. Run the
		// deferred save outside the page so switching tabs or closing still flushes.
		Renderer::AddRendererCallback([] {
			if (g_PendingThemeSave && (!GUI::IsOpen() || (!ImGui::IsAnyItemActive() && !ImGui::IsMouseDown(ImGuiMouseButton_Left))))
				SaveSettings();
		}, 0);
		auto imGuiCustomStyle = std::make_shared<Category>("Customize");
		imGuiCustomStyle->AddItem(std::make_unique<ImGuiItem>([] {
			ImGui::Text("%s", TR("Theme Presets"));
			ImGui::Spacing();

			constexpr int presetCount = static_cast<int>(ThemePreset::Count);
			const float maxRight = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
			const float spacingX = ImGui::GetStyle().ItemSpacing.x;
			const float padX = ImGui::GetStyle().FramePadding.x * 2.0f;

			for (int i = 0; i < presetCount; ++i)
			{
				const auto preset = static_cast<ThemePreset>(i);
				const char* rawName = GetThemePresetName(preset);
				const char* name = TR(rawName);
				if (i > 0)
				{
					const float nextW = ImGui::CalcTextSize(name).x + padX;
					if (ImGui::GetItemRectMax().x + spacingX + nextW < maxRight)
						ImGui::SameLine();
				}
				auto btnLabel = Localization::TrWithId(rawName, rawName);
				if (ImGui::Button(btnLabel.c_str()))
					ApplyAndSaveThemePreset(preset);
			}

			{
				const char* resetLabel = TR("Reset Defaults");
				const float resetW = ImGui::CalcTextSize(resetLabel).x + padX;
				if (ImGui::GetItemRectMax().x + spacingX + resetW < maxRight)
					ImGui::SameLine();
				auto resetBtn = Localization::TrWithId("Reset Defaults", "reset_defaults");
				if (ImGui::Button(resetBtn.c_str()))
					ResetThemeToDefault();
			}

			ImGui::Spacing();
			ImGui::Separator();
			ImGui::Spacing();

			if (ImGui::BeginTabBar("StyleTabs", ImGuiTabBarFlags_FittingPolicyScroll | ImGuiTabBarFlags_TabListPopupButton))
			{
				if (ImGui::BeginTabItem(Localization::TrWithId("Colors", "Colors").c_str()))
				{
					DrawColorsTab();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(Localization::TrWithId("Rounding", "Rounding").c_str()))
				{
					DrawRoundingTab();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(Localization::TrWithId("Layout", "Layout").c_str()))
				{
					DrawLayoutTab();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(Localization::TrWithId("Border", "Border").c_str()))
				{
					DrawBorderTab();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(Localization::TrWithId("Global", "Global").c_str()))
				{
					DrawGlobalTab();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(Localization::TrWithId("Fonts", "Fonts").c_str()))
				{
					DrawFontTab();
					ImGui::EndTabItem();
				}
				ImGui::EndTabBar();
			}
		}));
		return imGuiCustomStyle;
	}
}
