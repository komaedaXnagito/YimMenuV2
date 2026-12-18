#pragma once

namespace YimMenu
{
	enum class LocationSpace
	{
		Unknown, // Older records contain only coordinates and rotation.
		Outdoor,
		Indoor
	};

	NLOHMANN_JSON_SERIALIZE_ENUM(LocationSpace, {
	    {LocationSpace::Unknown, "unknown"},
	    {LocationSpace::Outdoor, "outdoor"},
	    {LocationSpace::Indoor, "indoor"},
	})

	struct SavedLocation
	{
		std::string name;
		float x = 0.0f, y = 0.0f, z = 0.0f;
		float yaw = 0.0f, pitch = 0.0f, roll = 0.0f;
		LocationSpace space = LocationSpace::Unknown;
	};

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(SavedLocation, name, x, y, z, yaw, pitch, roll, space);

	class SavedLocations
	{
	private:
		std::filesystem::path GetSavedLocationsFilePath();
		std::map<std::string, std::vector<SavedLocation>> m_AllSavedLocations;

	private:
		bool FetchSavedLocationsImpl();
		bool SaveNewLocationImpl(const std::string& category, SavedLocation t);
		bool DeleteSavedLocationImpl(const std::string& category, const std::string& location_name);
		SavedLocation* GetSavedLocationByNameImpl(std::string);
		std::vector<SavedLocation> SavedLocationsFilteredListImpl(std::string filter = "");

		static SavedLocations& GetInstance()
		{
			static SavedLocations instance{};
			return instance;
		}

	public:
		static std::map<std::string, std::vector<SavedLocation>>& GetAllSavedLocations()
		{
			return GetInstance().m_AllSavedLocations;
		}

		static bool FetchSavedLocations()
		{
			return GetInstance().FetchSavedLocationsImpl();
		};

		static bool SaveNewLocation(const std::string& category, SavedLocation t)
		{
			return GetInstance().SaveNewLocationImpl(category, t);
		};

		static bool DeleteSavedLocation(const std::string& category, const std::string& location_name)
		{
			return GetInstance().DeleteSavedLocationImpl(category, location_name);
		};

		static SavedLocation* GetSavedLocationByName(std::string location_name)
		{
			return GetInstance().GetSavedLocationByNameImpl(location_name);
		};

		static std::vector<SavedLocation> SavedLocationsFilteredList(std::string filter = "")
		{
			return GetInstance().SavedLocationsFilteredListImpl(filter);
		};
	};

}
