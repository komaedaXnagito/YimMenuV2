#pragma once
#include "core/settings/IStateSerializer.hpp"
#include "core/util/Joaat.hpp"

#include <mutex>
#include <string>
#include <unordered_set>
#include <vector>

namespace YimMenu
{
	class Favorites final : public IStateSerializer
	{
	public:
		Favorites();

		static bool IsFavorite(joaat_t hash);
		static bool IsFavorite(const std::string& name);
		static void Toggle(const std::string& name);
		static void Add(const std::string& name);
		static void Remove(const std::string& name);
		static std::vector<std::string> GetAll();
		static std::size_t Count();

		void SaveStateImpl(nlohmann::json& state) override;
		void LoadStateImpl(nlohmann::json& state) override;

	private:
		mutable std::mutex m_Mutex;
		std::vector<std::string> m_Order;
		std::unordered_set<joaat_t> m_Hashes;
	};

	inline Favorites g_Favorites;
}
