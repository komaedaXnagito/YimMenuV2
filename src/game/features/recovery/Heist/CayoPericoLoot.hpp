#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <nlohmann/json.hpp>

namespace YimMenu::Features::CayoPericoHeist
{
	enum class Loot
	{
		Empty,
		Cash,
		Cocaine,
		Weed,
		Gold
	};

	// Each table has one occupant. Paintings use a separate set of wall slots.
	struct SecondaryLoot
	{
		std::array<Loot, 24> island{};
		std::array<Loot, 8> compound{};
		std::array<bool, 7> paintings{};
		std::array<int, 5> values{83250, 202500, 135000, 333333, 180000};

		constexpr SecondaryLoot()
		{
			// Preserve the original setup for users without a saved layout.
			for (std::size_t i = 0; i < island.size(); ++i)
				island[i] = i < 8 ? Loot::Cocaine : i < 16 ? Loot::Weed : Loot::Cash;
			compound.fill(Loot::Gold);
			paintings.fill(true);
		}

		bool operator==(const SecondaryLoot&) const = default;

		bool Valid() const
		{
			const auto known = [](Loot type) { return type >= Loot::Empty && type <= Loot::Gold; };
			return std::ranges::all_of(island, known) && std::ranges::all_of(compound, known)
			    && std::ranges::all_of(values, [](int amount) { return amount >= 0; });
		}

		template<typename T, std::size_t N>
		static constexpr int Mask(const std::array<T, N>& slots, T match)
		{
			static_assert(N <= 31);
			int result = 0;
			for (std::size_t i = 0; i < N; ++i)
				if (slots[i] == match)
					result |= 1 << i;
			return result;
		}
	};

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(SecondaryLoot, island, compound, paintings, values);

	SecondaryLoot GetSecondaryLoot();
	void SetSecondaryLoot(const SecondaryLoot& loot);
}
