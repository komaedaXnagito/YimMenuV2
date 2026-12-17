#include "Favorites.hpp"

#include <algorithm>

namespace YimMenu
{
	Favorites::Favorites() :
	    IStateSerializer("favorites")
	{
	}

	bool Favorites::IsFavorite(joaat_t hash)
	{
		std::lock_guard lock(g_Favorites.m_Mutex);
		return g_Favorites.m_Hashes.contains(hash);
	}

	bool Favorites::IsFavorite(const std::string& name)
	{
		return IsFavorite(Joaat(name));
	}

	void Favorites::Toggle(const std::string& name)
	{
		if (name.empty())
			return;

		const auto hash = Joaat(name);
		{
			std::lock_guard lock(g_Favorites.m_Mutex);
			if (g_Favorites.m_Hashes.contains(hash))
			{
				g_Favorites.m_Hashes.erase(hash);
				std::erase(g_Favorites.m_Order, name);
			}
			else
			{
				g_Favorites.m_Hashes.insert(hash);
				g_Favorites.m_Order.push_back(name);
			}
		}
		g_Favorites.MarkStateDirty();
	}

	void Favorites::Add(const std::string& name)
	{
		if (name.empty())
			return;

		const auto hash = Joaat(name);
		bool added = false;
		{
			std::lock_guard lock(g_Favorites.m_Mutex);
			if (!g_Favorites.m_Hashes.contains(hash))
			{
				g_Favorites.m_Hashes.insert(hash);
				g_Favorites.m_Order.push_back(name);
				added = true;
			}
		}
		if (added)
			g_Favorites.MarkStateDirty();
	}

	void Favorites::Remove(const std::string& name)
	{
		if (name.empty())
			return;

		const auto hash = Joaat(name);
		bool removed = false;
		{
			std::lock_guard lock(g_Favorites.m_Mutex);
			if (g_Favorites.m_Hashes.erase(hash) > 0)
			{
				std::erase(g_Favorites.m_Order, name);
				removed = true;
			}
		}
		if (removed)
			g_Favorites.MarkStateDirty();
	}

	std::vector<std::string> Favorites::GetAll()
	{
		std::lock_guard lock(g_Favorites.m_Mutex);
		return g_Favorites.m_Order;
	}

	std::size_t Favorites::Count()
	{
		std::lock_guard lock(g_Favorites.m_Mutex);
		return g_Favorites.m_Order.size();
	}

	void Favorites::SaveStateImpl(nlohmann::json& state)
	{
		std::lock_guard lock(m_Mutex);
		state["items"] = m_Order;
	}

	void Favorites::LoadStateImpl(nlohmann::json& state)
	{
		std::lock_guard lock(m_Mutex);
		m_Order.clear();
		m_Hashes.clear();

		if (auto it = state.find("items"); it != state.end() && it->is_array())
		{
			for (const auto& entry : *it)
			{
				if (!entry.is_string())
					continue;
				auto name = entry.get<std::string>();
				auto hash = Joaat(name);
				if (!name.empty() && m_Hashes.insert(hash).second)
					m_Order.push_back(std::move(name));
			}
		}
	}
}
