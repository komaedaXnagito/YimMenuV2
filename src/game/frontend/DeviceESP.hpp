#pragma once

#include <memory>

namespace YimMenu
{
	class Group;

	namespace DeviceESP
	{
		std::shared_ptr<Group> BuildGroup();
		void Draw();
	}
}
