#pragma once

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
	};

	inline const char* TR(std::string_view key)
	{
		return Localization::Tr(key);
	}
}
