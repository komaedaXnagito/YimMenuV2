#pragma once

#include <cstdint>
#include <memory>
#include <vector>

namespace YimMenu
{
	class Group;

	namespace DeviceESP
	{
		// UI data only. Labels refer to constant localization keys.
		struct Marker
		{
			float x, y, distance, elevation;
			const char* label;
			std::uint32_t tint;
			bool uncertain;
		};

		std::shared_ptr<Group> BuildGroup();
		std::shared_ptr<Group> BuildSearchGroup();
		void AppendSearchMarkers(std::vector<Marker>& markers);
		void Draw();
	}
}
