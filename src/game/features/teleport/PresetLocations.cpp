#include "PresetLocations.hpp"

#include "core/backend/FiberPool.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "core/commands/Command.hpp"
#include "core/frontend/Notifications.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "game/backend/SavedLocations.hpp"
#include "game/backend/Self.hpp"
#include "game/gta/Natives.hpp"

#include <chrono>

namespace YimMenu::Features
{
	extern void ResolveZCoordinate(Vector3& vec);

	const std::vector<OwnedPropertyBlip>& GetOwnedPropertyBlips()
	{
		static const std::vector<OwnedPropertyBlip> kProperties = {
			{"My Office", "我的办公室", BlipSprite::RADAR_OFFICE},
			{"My Bunker", "我的地堡", BlipSprite::RADAR_PROPERTY_BUNKER},
			{"My Nightclub", "我的夜总会", BlipSprite::RADAR_BAT_CLUB_PROPERTY},
			{"My Hangar", "我的机库", BlipSprite::RADAR_SM_HANGAR},
			{"My Facility", "我的末日设施", BlipSprite::RADAR_NHP_BASE},
			{"My Arcade", "我的街机厅", BlipSprite::RADAR_ARCADE},
			{"My Agency", "我的事务所", BlipSprite::RADAR_AGENCY},
			{"My Auto Shop", "我的改车铺", BlipSprite::RADAR_AUTO_SHOP_PROPERTY},
			{"My Clubhouse", "我的摩托帮会所", BlipSprite::RADAR_BIKER_CLUBHOUSE},
			{"My Kosatka", "我的虎鲸潜艇", BlipSprite::RADAR_SUB2},
			{"My Acid Lab", "我的致幻剂实验室", BlipSprite::RADAR_ACID_LAB},
			{"My Salvage Yard", "我的回收站", BlipSprite::RADAR_SALVAGE_YARD},
			{"My Bail Office", "我的保释办公室", BlipSprite::RADAR_BAIL_BONDS_OFFICE},
			{"My Garment Factory", "我的制衣厂", BlipSprite::RADAR_GARMENT_FACTORY},
		};
		return kProperties;
	}

	const std::vector<PresetLocation>& GetPresetLocations()
	{
		static const std::vector<PresetLocation> kPresets = {
			// Popular Landmarks
			{"Popular", "热门地标", "Diamond Casino", "名钻假日赌场", {925.33f, 46.15f, 81.11f}},
			{"Popular", "热门地标", "Maze Bank Tower Roof", "花园银行楼顶", {-75.01f, -818.22f, 326.18f}},
			{"Popular", "热门地标", "Vinewood Sign", "好麦坞标志", {711.36f, 1198.13f, 348.53f}},
			{"Popular", "热门地标", "Mount Chiliad Summit", "乞力耶德山顶", {501.77f, 5604.85f, 797.91f}},
			{"Popular", "热门地标", "Del Perro Pier", "佩罗海滩码头", {-1850.13f, -1231.75f, 13.02f}},
			{"Popular", "热门地标", "Galileo Observatory", "伽利略天文台", {-438.80f, 1076.09f, 352.41f}},
			{"Popular", "热门地标", "LS Car Meet", "洛圣都车友会", {782.58f, -1867.55f, 29.29f}},
			{"Popular", "热门地标", "Vespucci Masks", "威斯普奇面具店", {-1338.16f, -1278.11f, 4.87f}},
			{"Popular", "热门地标", "Vanilla Unicorn", "脱衣舞俱乐部", {129.22f, -1298.62f, 29.23f}},
			{"Popular", "热门地标", "Los Santos Golf Club", "高尔夫俱乐部", {-1368.38f, 56.31f, 53.70f}},
			{"Popular", "热门地标", "Bolingbroke Prison", "博林布鲁克监狱", {1845.67f, 2585.85f, 45.67f}},
			{"Popular", "热门地标", "Ammu-Nation (Downtown)", "市中心武装国度", {21.70f, -1107.41f, 29.80f}},

			// Airports & Military
			{"Airports & Military", "机场与军事", "LSIA Main Entrance", "洛圣都国际机场", {-1037.52f, -2737.84f, 20.17f}},
			{"Airports & Military", "机场与军事", "LSIA Runway", "国际机场跑道", {-1336.00f, -3044.00f, 13.94f}},
			{"Airports & Military", "机场与军事", "Fort Zancudo", "桑库多军事基地", {-2047.40f, 3132.10f, 32.81f}},
			{"Airports & Military", "机场与军事", "Fort Zancudo Control Tower", "军事基地控制塔", {-2356.09f, 3248.65f, 101.45f}},
			{"Airports & Military", "机场与军事", "Sandy Shores Airfield", "桑迪海岸机场", {1747.00f, 3273.70f, 41.10f}},
			{"Airports & Military", "机场与军事", "McKenzie Airfield", "葡萄籽麦肯锡机场", {2121.70f, 4796.30f, 41.10f}},
			{"Airports & Military", "机场与军事", "Vespucci Helipad", "威斯普奇停机坪", {-745.42f, -1468.58f, 5.00f}},

			// Mod Shops (LSC)
			{"Mod Shops", "改车王", "LSC Burton (Center)", "洛圣都改车王（伯顿中心）", {-362.78f, -132.45f, 38.68f}},
			{"Mod Shops", "改车王", "LSC La Mesa", "洛圣都改车王（拉梅萨）", {720.14f, -1088.80f, 22.17f}},
			{"Mod Shops", "改车王", "LSC LSIA", "洛圣都改车王（国际机场）", {-1144.63f, -1990.89f, 13.16f}},
			{"Mod Shops", "改车王", "Benny's Original Motor Works", "班尼原创汽车工作坊", {-205.68f, -1308.11f, 31.29f}},
			{"Mod Shops", "改车王", "LSC Route 68", "布莱恩郡改车王（68号公路）", {1175.04f, 2640.22f, 37.75f}},
			{"Mod Shops", "改车王", "Beeker's Garage (Paleto Bay)", "佩立托湾改车王", {110.90f, 6626.35f, 31.79f}},

			// CEO Offices
			{"CEO Offices", "办公室", "Maze Bank Tower", "花园银行大厦", {-69.92f, -801.07f, 44.23f}},
			{"CEO Offices", "办公室", "Maze Bank West", "花园银行西翼", {-1379.55f, -503.40f, 33.16f}},
			{"CEO Offices", "办公室", "Arcadius Business Center", "阿卡狄斯商业中心", {-158.13f, -604.26f, 33.63f}},
			{"CEO Offices", "办公室", "Lombank West", "隆班银行西翼", {-1581.36f, -558.23f, 34.95f}},

			// Nightclubs
			{"Nightclubs", "夜总会", "Downtown Vinewood", "好麦坞市区夜总会", {373.05f, 252.13f, 102.91f}},
			{"Nightclubs", "夜总会", "West Vinewood", "西好麦坞夜总会", {1.60f, 221.30f, 107.66f}},
			{"Nightclubs", "夜总会", "Del Perro", "佩罗夜总会", {-1285.04f, -652.28f, 26.52f}},
			{"Nightclubs", "夜总会", "Vespucci Canals", "维斯普奇运河夜总会", {-1174.85f, -1152.30f, 5.64f}},
			{"Nightclubs", "夜总会", "La Mesa", "拉梅萨夜总会", {757.01f, -1332.32f, 27.18f}},
			{"Nightclubs", "夜总会", "Mission Row", "米申罗夜总会", {345.75f, -978.88f, 29.27f}},
			{"Nightclubs", "夜总会", "Strawberry", "草莓区夜总会", {-120.91f, -1260.49f, 29.21f}},
			{"Nightclubs", "夜总会", "Cypress Flats", "柏树公寓夜总会", {871.47f, -2099.58f, 30.38f}},
			{"Nightclubs", "夜总会", "LSIA Nightclub", "洛圣都机场夜总会", {-676.62f, -2458.15f, 13.84f}},
			{"Nightclubs", "夜总会", "Elysian Island", "伊甸园码头夜总会", {195.53f, -3168.88f, 5.79f}},

			// Bunkers
			{"Bunkers", "地堡", "Chumash Bunker", "丘马什地堡", {-3157.87f, 1376.43f, 16.95f}},
			{"Bunkers", "地堡", "Farmhouse Bunker", "农舍地堡", {1570.37f, 2226.44f, 78.30f}},
			{"Bunkers", "地堡", "Route 68 Bunker", "68号公路地堡", {40.48f, 2930.34f, 55.80f}},
			{"Bunkers", "地堡", "Grand Senora Desert", "塞诺拉沙漠地堡", {849.60f, 3021.70f, 41.30f}},
			{"Bunkers", "地堡", "Smoke Tree Road", "烟树路地堡", {2110.02f, 3326.12f, 45.38f}},
			{"Bunkers", "地堡", "Thomson Scrapyard", "汤姆森废车场地堡", {2489.36f, 3162.12f, 48.99f}},
			{"Bunkers", "地堡", "Grapeseed Bunker", "葡萄籽地堡", {1801.27f, 4705.48f, 39.82f}},
			{"Bunkers", "地堡", "Lago Zancudo", "拉戈桑库多地堡", {-3031.36f, 3334.06f, 10.18f}},
			{"Bunkers", "地堡", "Raton Canyon", "拉顿峡谷地堡", {-388.84f, 4340.11f, 56.17f}},
			{"Bunkers", "地堡", "Paleto Forest", "佩立托森林地堡", {-755.57f, 5943.84f, 19.90f}},
			{"Bunkers", "地堡", "Grand Senora Oilfields", "塞诺拉油田地堡", {492.84f, 3014.06f, 40.97f}},
		};
		return kPresets;
	}

	void TeleportToPreset(const rage::fvector3& coords)
	{
		FiberPool::Push([coords] {
			if (!Self::GetPed())
				return;
			STREAMING::REQUEST_COLLISION_AT_COORD(coords.x, coords.y, coords.z);
			Self::GetPed().TeleportTo(coords);
		});
	}

	namespace
	{
		// Probe only the floor immediately below the saved position. A ground
		// lookup from above the map would also find roofs and streets overhead.
		bool HasFloor(const SavedLocation& dest)
		{
			constexpr int worldAndObjects = 1 | 16;
			constexpr int ignoreNonColliding = 4;
			const int probe = SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(
			    dest.x, dest.y, dest.z + 0.15f, dest.x, dest.y, dest.z - 2.0f, worldAndObjects, 0, ignoreNonColliding);
			BOOL hit{};
			Vector3 point{}, normal{};
			int entity{};
			return probe && SHAPETEST::GET_SHAPE_TEST_RESULT(probe, &hit, &point, &normal, &entity) == 2
			    && hit && normal.z > 0.5f && point.z <= dest.z + 0.1f;
		}

		struct DestinationStream
		{
			bool started = false;
			Interior pinned = 0;

			~DestinationStream()
			{
				if (started)
					STREAMING::NEW_LOAD_SCENE_STOP();
				if (pinned && INTERIOR::IS_VALID_INTERIOR(pinned))
					INTERIOR::UNPIN_INTERIOR(pinned);
			}

			bool Ready(const SavedLocation& dest)
			{
				STREAMING::REQUEST_COLLISION_AT_COORD(dest.x, dest.y, dest.z);
				// Resolve handles in the current world, never restore an ID from a previous session.
				Interior interior = INTERIOR::GET_INTERIOR_AT_COORDS(dest.x, dest.y, dest.z);
				if (!interior)
					interior = INTERIOR::GET_INTERIOR_FROM_COLLISION(dest.x, dest.y, dest.z);

				if (interior)
				{
					if (!INTERIOR::IS_VALID_INTERIOR(interior) || INTERIOR::IS_INTERIOR_DISABLED(interior)
					    || INTERIOR::IS_INTERIOR_CAPPED(interior))
						return false;
					if (!INTERIOR::IS_INTERIOR_READY(interior))
					{
						if (!pinned)
						{
							INTERIOR::PIN_INTERIOR_IN_MEMORY(interior);
							pinned = interior;
						}
						return false;
					}
				}
				else if (dest.space == LocationSpace::Indoor || pinned)
				{
					return false;
				}

				return (!started || STREAMING::IS_NEW_LOAD_SCENE_LOADED()) && HasFloor(dest);
			}
		};
	}

	void TeleportToSavedLocation(const SavedLocation& location, bool onFootOnly)
	{
		// Explicit outdoor saves may be in the air or on water. Older saves
		// have no space marker and need the same floor check as indoor saves.
		if (!onFootOnly && location.space == LocationSpace::Outdoor)
			return TeleportToPreset({location.x, location.y, location.z});

		FiberPool::Push([location, onFootOnly] {
			auto ped = Self::GetPed();
			if (!ped || ped.IsDead() || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS() || (onFootOnly && PLAYER::PLAYER_PED_ID() != ped.GetHandle()))
			{
				if (onFootOnly)
					Notifications::Show("Coordinates", "Wait until your character is ready.", NotificationType::Warning);
				return;
			}
			if (STREAMING::IS_NEW_LOAD_SCENE_ACTIVE())
			{
				Notifications::Show("Custom Teleport", "Another scene is loading. Try again shortly.", NotificationType::Warning);
				return;
			}

			const int handle = ped.GetHandle();
			const int vehicle = PED::GET_VEHICLE_PED_IS_IN(handle, false);
			if (onFootOnly && (vehicle || PED::IS_PED_IN_ANY_VEHICLE(handle, true)))
			{
				Notifications::Show("Coordinates", "Exit the vehicle before teleporting to coordinates.", NotificationType::Warning);
				return;
			}
			DestinationStream stream;
			stream.started = STREAMING::NEW_LOAD_SCENE_START_SPHERE(location.x, location.y, location.z, 40.0f, 0);
			const auto deadline = std::chrono::steady_clock::now() + 5s;
			while (!stream.Ready(location))
			{
				if (std::chrono::steady_clock::now() >= deadline)
				{
					if (onFootOnly)
						Notifications::Show("Coordinates", "No floor loaded at this height. Check Z or enter the interior normally.", NotificationType::Warning);
					else
						Notifications::Show("Custom Teleport", "No floor loaded at the saved position. For mission interiors, enter normally first.", NotificationType::Warning);
					return;
				}
				ScriptMgr::Yield(50ms);
				if (PLAYER::PLAYER_PED_ID() != handle || !ped || ped.IsDead() || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS()
				    || PED::GET_VEHICLE_PED_IS_IN(handle, false) != vehicle || (onFootOnly && PED::IS_PED_IN_ANY_VEHICLE(handle, true)))
				{
					if (onFootOnly)
						Notifications::Show("Coordinates", "Teleport canceled because your character or vehicle changed.", NotificationType::Warning);
					return;
				}
			}

			// TeleportTo also moves a vehicle. A manual coordinate targets only the local ped.
			if (onFootOnly)
				ped.SetPosition({location.x, location.y, location.z});
			else
				ped.TeleportTo({location.x, location.y, location.z});
			// Keep the scene available until streaming follows the player.
			for (int i = 0; i < 20; ++i)
			{
				ScriptMgr::Yield(50ms);
				if (PLAYER::PLAYER_PED_ID() != handle || !ped)
					break;
				if (ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY(handle)
				    && (!stream.pinned || INTERIOR::GET_INTERIOR_FROM_ENTITY(handle) == stream.pinned))
					break;
			}
		});
	}

	void TeleportToOwnedProperty(BlipSprite sprite, std::string_view nameEn, std::string_view nameZh)
	{
		std::string labelEn(nameEn);
		std::string labelZh(nameZh);
		FiberPool::Push([sprite, labelEn = std::move(labelEn), labelZh = std::move(labelZh)] {
			if (!Self::GetPed())
				return;

			auto blip = HUD::GET_FIRST_BLIP_INFO_ID(static_cast<int>(sprite));
			if (!HUD::DOES_BLIP_EXIST(blip))
			{
				const bool zh = Localization::IsChinese();
				Notifications::Show(
				    zh ? "快捷传送" : "Quick Teleport",
				    zh ? ("地图上未找到「" + labelZh + "」，请确认已拥有该产业并处于自由模式。")
				       : ("Could not find " + labelEn + " on the map. Make sure you own it in Freemode."),
				    NotificationType::Warning);
				return;
			}

			Vector3 coords = HUD::GET_BLIP_COORDS(blip);
			if (coords.z <= 0.5f)
				ResolveZCoordinate(coords);
			else
				coords.z += 0.5f;

			STREAMING::REQUEST_COLLISION_AT_COORD(coords.x, coords.y, coords.z);
			Self::GetPed().TeleportTo(coords);
		});
	}

	// Quick searchable / pinnable / hotkey-bindable commands for top destinations
	class QuickCoordTeleportCommand : public Command
	{
		rage::fvector3 m_Coords;

	public:
		QuickCoordTeleportCommand(std::string name, std::string label, std::string desc, rage::fvector3 coords) :
		    Command(std::move(name), std::move(label), std::move(desc)),
		    m_Coords(coords)
		{
		}

		void OnCall() override
		{
			if (!Self::GetPed())
				return;
			STREAMING::REQUEST_COLLISION_AT_COORD(m_Coords.x, m_Coords.y, m_Coords.z);
			Self::GetPed().TeleportTo(m_Coords);
		}
	};

	class QuickBlipTeleportCommand : public Command
	{
		BlipSprite m_Sprite;
		std::string_view m_NameEn;
		std::string_view m_NameZh;

	public:
		QuickBlipTeleportCommand(std::string name, std::string label, std::string desc, BlipSprite sprite, std::string_view nameEn, std::string_view nameZh) :
		    Command(std::move(name), std::move(label), std::move(desc)),
		    m_Sprite(sprite),
		    m_NameEn(nameEn),
		    m_NameZh(nameZh)
		{
		}

		void OnCall() override
		{
			TeleportToOwnedProperty(m_Sprite, m_NameEn, m_NameZh);
		}
	};

	static QuickCoordTeleportCommand _TpCasino{"tpcasino", "Teleport to Diamond Casino", "Teleports directly to the Diamond Casino entrance", {925.33f, 46.15f, 81.11f}};
	static QuickCoordTeleportCommand _TpAirport{"tpairport", "Teleport to LSIA Airport", "Teleports to Los Santos International Airport", {-1037.52f, -2737.84f, 20.17f}};
	static QuickCoordTeleportCommand _TpMilitaryBase{"tpmilitarybase", "Teleport to Fort Zancudo", "Teleports to Fort Zancudo Military Base", {-2047.40f, 3132.10f, 32.81f}};
	static QuickCoordTeleportCommand _TpLSC{"tplsc", "Teleport to Los Santos Customs", "Teleports to Los Santos Customs (Burton Center)", {-362.78f, -132.45f, 38.68f}};
	static QuickBlipTeleportCommand _TpMyOffice{"tpmyofficeloc", "Teleport to My Office", "Automatically locates and teleports to your owned CEO Office", BlipSprite::RADAR_OFFICE, "My Office", "我的办公室"};
	static QuickBlipTeleportCommand _TpMyBunker{"tpmybunker", "Teleport to My Bunker", "Automatically locates and teleports to your owned Bunker", BlipSprite::RADAR_PROPERTY_BUNKER, "My Bunker", "我的地堡"};
	static QuickBlipTeleportCommand _TpMyNightclub{"tpmynightclub", "Teleport to My Nightclub", "Automatically locates and teleports to your owned Nightclub", BlipSprite::RADAR_BAT_CLUB_PROPERTY, "My Nightclub", "我的夜总会"};
	static QuickBlipTeleportCommand _TpMyKosatka{"tpmykosatka", "Teleport to My Kosatka", "Automatically locates and teleports to your active Kosatka submarine", BlipSprite::RADAR_SUB2, "My Kosatka", "我的虎鲸潜艇"};
}
