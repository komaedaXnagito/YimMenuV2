#include "core/frontend/manager/Localization.hpp"
#include "Menu.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "core/renderer/Renderer.hpp"
#include "core/settings/IStateSerializer.hpp"
#include "game/frontend/fonts/Fonts.hpp"
#include "submenus/Self.hpp"
#include "submenus/Vehicle.hpp"
#include "submenus/Teleport.hpp"
#include "submenus/Network.hpp"
#include "submenus/Players.hpp"
#include "submenus/Recovery.hpp"
#include "submenus/Settings.hpp"
#include "submenus/Debug.hpp"
#include "submenus/World.hpp"
#include "Onboarding.hpp"

namespace YimMenu
{
	namespace Menu::Font
	{
		namespace
		{
			struct FontPreference final : IStateSerializer
			{
				FontPreference() : IStateSerializer("menu_font") {}

				std::atomic<int> manualPercent{0};

				void SaveStateImpl(nlohmann::json& state) override
				{
					state["percent"] = manualPercent.load();
				}

				void LoadStateImpl(nlohmann::json& state) override
				{
					const auto value = state.find("percent");
					manualPercent = value != state.end() && value->is_number_integer()
					        && *value >= MinPercent && *value <= MaxPercent
					    ? value->get<int>() : 0;
				}
			} preference;
		}

		int GetPercent()
		{
			if (int percent = preference.manualPercent.load())
				return percent;
			const auto size = ImGui::GetIO().DisplaySize;
			return AutomaticPercent(size.x, size.y);
		}

		bool IsAutomatic()
		{
			return preference.manualPercent.load() == 0;
		}

		void SetPercent(int percent)
		{
			if (percent != 0)
				percent = std::clamp(percent, MinPercent, MaxPercent);
			if (preference.manualPercent.exchange(percent) != percent)
				preference.MarkStateDirty();
		}
	}

	void Menu::Init()
	{
		// Arguably the only place this file should be edited at for more menus
		UIManager::AddSubmenu(std::make_shared<Submenus::Self>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Vehicle>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Teleport>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Network>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Players>());
		UIManager::AddSubmenu(std::make_shared<Submenus::World>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Recovery>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Settings>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Debug>());

		Renderer::AddRendererCallback(
		    [&] {
			    ProcessOnboarding();
			    if (!GUI::IsOpen())
				    return;

			    // ImGui 1.92 rasterizes at this size. Nested font switches inherit
			    // it, and PopFont restores the size used by other overlays.
			    ImGui::PushFont(Menu::Font::g_DefaultFont, Menu::Font::g_DefaultFontSize * Menu::Font::GetPercent() / 100.0f);

			    UIManager::Draw();

			    ImGui::PopFont();
		    },
		    -1);
	}

	static const ImWchar* GetGlyphRangesCyrillicOnly()
	{
		static const ImWchar ranges[] =
		    {
		        0x0400,
		        0x052F, // Cyrillic + Cyrillic Supplement
		        0x2DE0,
		        0x2DFF, // Cyrillic Extended-A
		        0xA640,
		        0xA69F, // Cyrillic Extended-B
		        0,
		    };
		return &ranges[0];
	}

	static const ImWchar* GetChineseGlyphRanges(ImFontAtlas* atlas)
	{
		// The atlas keeps this pointer until Build(). Include uncommon characters from the dictionary.
		static ImVector<ImWchar> ranges;
		if (ranges.empty())
		{
			ImFontGlyphRangesBuilder builder;
			builder.AddRanges(atlas->GetGlyphRangesChineseSimplifiedCommon());
			builder.AddText(Localization::ChineseText().data());
			// Bilingual landmark names and status messages also contain text outside the dictionary.
			builder.AddText("「」『』，。！？：；（）【】、…“”共词乞伽俱剂博坊坪峡废戈柏汤狄田甸翼耶脱舍舞谷郡锡鲁抵");
			builder.BuildRanges(&ranges);
		}
		return ranges.Data;
	}

	static ImFont* CreateFontWithCyrillicSupport(ImGuiIO& io, float size)
	{
		ImFontConfig FontCfg{};
		FontCfg.FontDataOwnedByAtlas = false;

		auto font = io.Fonts->AddFontFromMemoryTTF(const_cast<std::uint8_t*>(Fonts::MainFont), sizeof(Fonts::MainFont), size, &FontCfg, io.Fonts->GetGlyphRangesDefault());

		FontCfg.MergeMode = true;
		const auto fontDir = std::filesystem::path(std::getenv("SYSTEMROOT")) / "Fonts";
		auto merge = [&](const char* file, const ImWchar* ranges) {
			const auto path = fontDir / file;
			return std::filesystem::exists(path) && io.Fonts->AddFontFromFileTTF(path.string().c_str(), size, &FontCfg, ranges);
		};

		merge("arial.ttf", GetGlyphRangesCyrillicOnly());
		const auto* chinese = GetChineseGlyphRanges(io.Fonts);
		if (!merge("msyh.ttc", chinese) && !merge("Deng.ttf", chinese))
			merge("simsun.ttc", chinese);
		merge("meiryo.ttc", io.Fonts->GetGlyphRangesJapanese());
		merge("malgun.ttf", io.Fonts->GetGlyphRangesKorean());

		io.Fonts->Build();

		return font;
	}

	void Menu::SetupFonts()
	{
		auto& IO = ImGui::GetIO();
		auto file_path = std::filesystem::path(std::getenv("appdata")) / "YimMenuV2" / "imgui.ini";
		static auto path = file_path.string();
		IO.IniFilename = path.c_str();
		IO.LogFilename = NULL;
		ImFontConfig FontCfg{};
		FontCfg.FontDataOwnedByAtlas = false;

		IO.Fonts->Clear();
		Menu::Font::g_DefaultFont = CreateFontWithCyrillicSupport(IO, Menu::Font::g_DefaultFontSize);
		Menu::Font::g_OptionsFont = CreateFontWithCyrillicSupport(IO, Menu::Font::g_OptionsFontSize);
		Menu::Font::g_ChildTitleFont = CreateFontWithCyrillicSupport(IO, Menu::Font::g_ChildTitleFontSize);
		Menu::Font::g_ChatFont = CreateFontWithCyrillicSupport(IO, Menu::Font::g_ChatFontSize);
		Menu::Font::g_OverlayFont = CreateFontWithCyrillicSupport(IO, Menu::Font::g_OverlayFontSize);
		static const ImWchar full_range[] = {0x0020, 0xFFFF, 0};
		Menu::Font::g_AwesomeFont = IO.Fonts->AddFontFromMemoryTTF(const_cast<std::uint8_t*>(Fonts::IconFont), sizeof(Fonts::IconFont), Menu::Font::g_AwesomeFontSize, &FontCfg, full_range);

		// The panel uses the same system typefaces as its standalone preview.
		// Keep other layouts and overlay fonts unchanged.
		const auto fontDir = std::filesystem::path(std::getenv("SYSTEMROOT")) / "Fonts";
		auto panelFont = [&](const char* name, float size, ImFont* fallback) {
			const auto path = fontDir / name;
			if (std::filesystem::exists(path))
				if (auto* font = IO.Fonts->AddFontFromFileTTF(path.string().c_str(), size))
					return font;
			return fallback;
		};
		Menu::Font::g_PanelFont = panelFont("msyh.ttc", 20.f, Menu::Font::g_DefaultFont);
		Menu::Font::g_PanelBold = panelFont("msyhbd.ttc", 20.f, Menu::Font::g_PanelFont);
		Menu::Font::g_PanelBrand = panelFont("segoeuib.ttf", 30.f, Menu::Font::g_PanelBold);

		UIManager::SetOptionsFont(Menu::Font::g_OptionsFont);
		Renderer::SetFontsUpdated();
	}
}
