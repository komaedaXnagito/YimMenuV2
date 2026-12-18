#include "SavedLocations.hpp"

#include "core/filemgr/FileMgr.hpp"
#include "core/frontend/Notifications.hpp"

namespace YimMenu
{
	std::filesystem::path SavedLocations::GetSavedLocationsFilePath()
	{
		return FileMgr::GetProjectFile("./saved_locations.json").Path();
	}

	std::vector<SavedLocation> SavedLocations::SavedLocationsFilteredListImpl(std::string filter)
	{
		std::vector<SavedLocation> filterList{};

		static auto toLower = [=](std::string text) -> std::string {
			std::transform(text.begin(), text.end(), text.begin(), ::tolower);
			return text;
		};

		for (auto& location : m_AllSavedLocations | std::views::values | std::views::join)
			if (toLower(location.name).find(toLower(filter)) != std::string::npos)
				filterList.push_back(location);

		return filterList;
	}

	bool SavedLocations::FetchSavedLocationsImpl()
	{
		m_AllSavedLocations.clear();

		auto path = GetSavedLocationsFilePath();
		std::ifstream file(path, std::ios::binary);

		try
		{
			if (!file.is_open())
				return false;

			nlohmann::json j;
			file >> j;
			m_AllSavedLocations = j.get<std::map<std::string, std::vector<SavedLocation>>>();

			return true;
		}
		catch (const std::exception& e)
		{
			LOG(WARNING) << "Failed fetching saved locations: " << e.what() << '\n';
			return false;
		}

		return false;
	}

	bool SavedLocations::SaveNewLocationImpl(const std::string& category, SavedLocation t)
	{
		nlohmann::json j = m_AllSavedLocations;
		j[category].push_back(t);
		const auto contents = j.dump(4);

		std::ofstream fileOut(GetSavedLocationsFilePath(), std::ofstream::trunc | std::ofstream::binary);
		if (!fileOut.is_open())
			return false;

		fileOut << contents;
		fileOut.close();
		if (!fileOut)
			return false;

		m_AllSavedLocations[category].push_back(std::move(t));
		return true;
	}

	bool SavedLocations::DeleteSavedLocationImpl(const std::string& category, const std::string& locationName)
	{
		auto path = GetSavedLocationsFilePath();

		const auto& it = m_AllSavedLocations.find(category);
		if (it == m_AllSavedLocations.end())
			return false;

		std::erase_if(it->second, [locationName](SavedLocation t) {
			return t.name == locationName;
		});

		if (!it->second.size())
		{
			m_AllSavedLocations.erase(category);
		}

		std::ofstream fileOut(path, std::ofstream::trunc | std::ofstream::binary);
		if (!fileOut.is_open())
			return false;

		nlohmann::json j = m_AllSavedLocations;
		fileOut << j.dump(4);
		fileOut.close();

		return true;
	}

	SavedLocation* SavedLocations::GetSavedLocationByNameImpl(std::string name)
	{
		for (auto& loc : m_AllSavedLocations | std::views::values | std::views::join)
			if (loc.name == name)
				return &loc;

		return nullptr;
	}
}
