#include "StoryWeapon.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "core/util/Math.hpp"

#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>

namespace YimMenu::Features
{
	class NoSpread : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		std::optional<StoryWeapon> m_Current;
		std::uint32_t m_LastShot{};
		std::uint32_t m_Interval{};
		bool m_Holding{};

		static bool Enabled(joaat_t id)
		{
			auto* command = Commands::GetCommand<BoolCommand>(id);
			return command && command->GetState();
		}

		struct Shot
		{
			rage::fvector3 muzzle;
			rage::fvector3 end;
		};

		static std::optional<Shot> AimFromMuzzle(int ped)
		{
			const int object = WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX(ped, TRUE);
			if (!object || !ENTITY::DOES_ENTITY_EXIST(object))
				return std::nullopt;
			int bone = ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME(object, "gun_muzzle");
			if (bone < 0)
				bone = ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME(object, "gun_barrel");
			const float range = WEAPON::GET_MAX_RANGE_OF_CURRENT_PED_WEAPON(ped);
			if (bone < 0 || !std::isfinite(range) || range <= 0.0f)
				return std::nullopt;

			// The third-person camera is offset from the gun. Find the crosshair's
			// world point first, but always start the actual shot at the muzzle.
			const rage::fvector3 muzzle = ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE(object, bone);
			const rage::fvector3 camera = CAMERA::GET_GAMEPLAY_CAM_COORD();
			const auto direction = Math::RotationToDirection(CAMERA::GET_GAMEPLAY_CAM_ROT(2));
			auto end = camera + direction * range;
			const int ray = SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(
			    camera.x, camera.y, camera.z, end.x, end.y, end.z, -1, ped, 7);
			BOOL hit{};
			Vector3 point{}, normal{};
			int entity{};
			if (!ray || SHAPETEST::GET_SHAPE_TEST_RESULT(ray, &hit, &point, &normal, &entity) != 2)
				return std::nullopt;
			if (hit)
				end = static_cast<rage::fvector3>(point);

			const auto delta = end - muzzle;
			const float ahead = delta.x * direction.x + delta.y * direction.y + delta.z * direction.z;
			if (!std::isfinite(ahead) || ahead <= 0.01f)
				return std::nullopt;

			// Extend slightly past a surface to avoid stopping just short of the hit.
			if (hit)
				end = end + delta * (0.05f / delta.GetMagnitude());
			return Shot{muzzle, end};
		}

		static bool SpendRound(const StoryWeapon& current, int clip, int total)
		{
			if (Enabled("infiniteclip"_J))
				return true;
			if (!WEAPON::SET_AMMO_IN_CLIP(current.ped, current.weapon, clip - 1))
				return false;

			// Some weapons count the round removed from the clip against total
			// ammo already. Never subtract it a second time.
			const int remaining = Enabled("infiniteammo"_J) ? total : total - 1;
			if (WEAPON::GET_AMMO_IN_PED_WEAPON(current.ped, current.weapon) != remaining)
				WEAPON::SET_PED_AMMO(current.ped, current.weapon, remaining, FALSE);
			return true;
		}

		void OnTick() override
		{
			const bool wasHolding = std::exchange(m_Holding, false);
			const auto current = StoryWeapon::Current();
			if (current != m_Current)
			{
				m_Current = current;
				m_Interval = 0;
			}
			if (!current || (!CAMERA::IS_AIM_CAM_ACTIVE() && !CAMERA::IS_FIRST_PERSON_AIM_CAM_ACTIVE())
			    || !PAD::IS_CONTROL_PRESSED(0, static_cast<int>(ControllerInputs::INPUT_ATTACK)))
				return;

			const auto [ped, weapon] = *current;
			const Hash group = WEAPON::GET_WEAPONTYPE_GROUP(weapon);
			if (group != "GROUP_RIFLE"_J && group != "GROUP_SMG"_J && group != "GROUP_MG"_J && group != "GROUP_PISTOL"_J)
				return;
			if (PED::IS_PED_IN_COVER(ped, FALSE) || PED::IS_PED_GOING_INTO_COVER(ped)
			    || PED::IS_PED_FALLING(ped) || PED::IS_PED_CLIMBING(ped)
			    || Enabled("rapidfire"_J) || Enabled("customweapon"_J))
				return;

			const auto now = static_cast<std::uint32_t>(MISC::GET_GAME_TIMER());
			const auto elapsed = now - m_LastShot;
			if (elapsed < m_Interval)
			{
				m_Holding = true;
				PLAYER::DISABLE_PLAYER_FIRING(PLAYER::PLAYER_ID(), TRUE);
				return;
			}

			const float seconds = WEAPON::GET_WEAPON_TIME_BETWEEN_SHOTS(weapon);
			if (!std::isfinite(seconds) || seconds <= 0.0f || seconds > 10.0f)
				return;
			const auto interval = static_cast<std::uint32_t>(std::lround(seconds * 1000.0f));
			if (!interval)
				return;

			// If the game already fired on the entry frame, count that round.
			if (PED::IS_PED_SHOOTING(ped))
			{
				m_LastShot = now;
				m_Interval = interval;
				return;
			}

			int clip{};
			if (!WEAPON::IS_PED_WEAPON_READY_TO_SHOOT(ped) || !WEAPON::HAS_WEAPON_ASSET_LOADED(weapon)
			    || !WEAPON::GET_AMMO_IN_CLIP(ped, weapon, &clip) || clip <= 0)
				return;
			const int total = WEAPON::GET_AMMO_IN_PED_WEAPON(ped, weapon);
			const float damage = WEAPON::GET_WEAPON_DAMAGE(weapon, 0);
			if (total <= 0 || !std::isfinite(damage) || damage < 1.0f || damage >= static_cast<float>(std::numeric_limits<int>::max()))
				return;

			const auto shot = AimFromMuzzle(ped);
			if (!shot || !SpendRound(*current, clip, total))
				return;

			// Suppression lasts one frame. Do not add a second shot to native gunfire.
			PLAYER::DISABLE_PLAYER_FIRING(PLAYER::PLAYER_ID(), TRUE);
			// Keep the scheduled cadence across fractional frames, but never queue
			// catch-up rounds after a stall or a new trigger press.
			const bool continuous = wasHolding && m_Interval == interval && elapsed - interval < interval / 2;
			m_LastShot = continuous ? m_LastShot + interval : now;
			m_Interval = interval;
			m_Holding = true;
			const auto& [start, end] = *shot;
			MISC::SHOOT_SINGLE_BULLET_BETWEEN_COORDS(start.x, start.y, start.z, end.x, end.y, end.z,
			    static_cast<int>(damage), TRUE, weapon, ped, !WEAPON::IS_PED_CURRENT_WEAPON_SILENCED(ped), FALSE, -1.0f);

			if (clip == 1 && !Enabled("infiniteclip"_J) && WEAPON::GET_AMMO_IN_PED_WEAPON(ped, weapon) > 0)
				WEAPON::MAKE_PED_RELOAD(ped);
		}

		void OnDisable() override
		{
			m_Current.reset();
			m_Interval = 0;
			m_Holding = false;
		}
	};

	static NoSpread _NoSpread{"nospread", "No Spread", "Fire accurate shots on foot in Story Mode while aiming with a pistol, SMG, rifle or machine gun. Paused in cover or with Rapid Fire or Custom Weapon enabled."};
}
