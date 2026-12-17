#pragma once

#include <format>
#include <string>
#include <string_view>

namespace YimMenu
{
	class Localization
	{
	public:
		static bool IsChinese();
		static void ToggleLanguage();
		static const char* Tr(std::string_view key);
		static std::string TrWithId(std::string_view rawLabel, std::string_view stableId = {});
		static std::string_view ChineseText();
		static const char* ListOption(std::string_view command, const char* option);

		template<typename... Args>
		static std::string Format(std::format_string<Args...> key, Args&&... args)
		{
			return std::vformat(Tr(key.get()), std::make_format_args(args...));
		}
	};

	inline const char* TR(std::string_view key)
	{
		return Localization::Tr(key);
	}
}
