// Commands of the scripts: World. See Script.cpp for the table
#include "formats.h"
#include "commands.h"
#include "shadows.h"
#include "coronas.h"
#include "pointlights.h"
#include "game.h"
#include "carctrl.h"

// 0x30C984, name ours
extern float gfUnk486520; // 0x486520
enum { SCRIPT_HANDLE_BUILDING = 0x1000000 }; // name ours

// 244 SWAP_NEAREST_BUILDING_MODEL
int32
CRunningScript::CommandSwapNearestBuildingModel(int32 command)
{
	CollectParameters(&m_nIp, 6);
	CTheScripts::SwapNearestBuildingModel(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2),
		GET_FLOAT_PARAM(3), ScriptParams[4], ScriptParams[5], this);
	return 0;
}

// 3C7 UNUSED_3C7
// name: Sanny Builder library
int32
CRunningScript::CommandStoreBuildingSwap(int32 command)
{
	CollectParameters(&m_nIp, 4);
	return 0;
}

// 3DA SWAP_BUILDING
// Sanny Builder library: SWAP_BUILDINGS
int32
CRunningScript::CommandSwapBuilding(int32 command)
{
	CollectParameters(&m_nIp, 2);
	WorldStream.SwapBuilding(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 3DB STREAM_BUILDING_SWAPS
int32
CRunningScript::CommandStreamBuildingSwaps(int32 command)
{
	UpdateCompareFlag(WorldStream.StreamBuildingSwaps());
	return 0;
}

// 3DC IS_WORLD_STREAMING_COMPLETE
int32
CRunningScript::CommandIsWorldStreamingComplete(int32 command)
{
	UpdateCompareFlag(WorldStream.IsStreamingComplete());
	return 0;
}

// 3DD UNUSED_3DD
int32
CRunningScript::CommandUnused3dd(int32 command)
{
	return 0;
}

// 3FE SET_VALUES_3D9BF0_3D9BF4
// name: Sanny Builder library
int32
CRunningScript::CommandSetAllowedCollision(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CTheScripts::aIslands[0] = ScriptParams[0];
	CTheScripts::aIslands[1] = ScriptParams[1];
	return 0;
}

// 3C6 RETURN_FALSE_1567
// name: Sanny Builder library
int32
CRunningScript::CommandBuildWorldGeometry(int32 command)
{
	int32 bResult;
	CollectParameters(&m_nIp, 1);
	bResult = false;
	UpdateCompareFlag(bResult);
	return 0;
}

// 42E IS_CURRENT_LEVEL
// name: Sanny Builder library
int32
CRunningScript::CommandIsPlayerInThisLevel(int32 command)
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag((CGame::currLevel == ScriptParams[0]) != false);
	return 0;
}

// 478 DRAW_SPOTLIGHT: a light, its spot on the ground and a corona
int32
CRunningScript::CommandDrawSpotlight(int32 command)
{
	CollectParameters(&m_nIp, 13);
	CVector pos(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
	CVector dir(GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5));
	dir = dir - pos;
	dir.Normalise();
	int32 r = ScriptParams[6];
	int32 g = ScriptParams[7];
	int32 b = ScriptParams[8];
	int32 intensity = ScriptParams[9];
	float size = GET_FLOAT_PARAM(10);
	float radius = GET_FLOAT_PARAM(11);
	int32 flags = ScriptParams[12];
	bool bNoCorona = (flags & 1) != 0;
	bool bNoSpot = (flags & 2) != 0;
	uint32 id = (uint32)this + m_nIp + (uint32)GET_FLOAT_PARAM(3) + (uint32)GET_FLOAT_PARAM(4) +
		(uint32)GET_FLOAT_PARAM(5) + (uint32)radius;
	CVector end = pos + dir * 130.0f;
	CVector spot = pos;
	CColPoint point;
	CEntity *pEntity;
	if (!bNoSpot) {
		if (CWorld::ProcessLineOfSight(
				pos, end, point, pEntity, true, false, false, false, false, false, false, false, false)) {
			spot = point.GetPoint();
			spot.z += 2.0f * radius;
			if (spot.z > pos.z)
				spot.z = pos.z;
			CShadows::StoreStaticShadow(id, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &spot, 2.0f * radius, 0.0f, 0.0f,
				2.0f * -radius, intensity, r, g, b, 12.0f, 1.0f, 80.0f, false, 0.0f);
		}
	}
	CPointLights::AddLight(
		CPointLights::LIGHT_DIRECTIONAL, spot, CVector(0.0f, 0.0f, -1.0f), 2.0f * radius, r, g, b, 1, true);
	if (!bNoCorona)
		CCoronas::RegisterCorona(id, r, g, b, intensity, pos, size * 3.0f, 50.0f, CCoronas::TYPE_STAR,
			CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	return 0;
}

// 484 RETURN_VALUE_484: gives the parameter back
// name: Sanny Builder library
int32
CRunningScript::CommandGetHashKey(int32 command)
{
	CollectParameters(&m_nIp, 1);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 482 SWAP_BUILDING_VISIBLE
// name: Sanny Builder library
int32
CRunningScript::CommandToggleBuildingSwapState(int32 command)
{
	CollectParameters(&m_nIp, 2);
	int32 swap = ScriptParams[0];
	int32 value = ScriptParams[1];
	WorldStream.SetSwapBuildingState(swap, value);
	return 0;
}

// 483 GET_BUILDING_OF_SWAP: handle of the building with this number in the level file
// name: Sanny Builder library
int32
CRunningScript::CommandGetBuildingTypedPoolHandle(int32 command)
{
	CollectParameters(&m_nIp, 1);
	int32 swap = ScriptParams[0];
	int32 handle = WorldStream.GetSwapBuildingIndex(swap);
	if (handle >= 0)
		handle |= SCRIPT_HANDLE_BUILDING;
	ScriptParams[0] = handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 493 GET_BUILDING_OF_SWAP_HEADING
// name: Sanny Builder library
int32
CRunningScript::CommandGetInteriorRadius(int32 command)
{
	CVector pos;
	float heading;
	CollectParameters(&m_nIp, 1);
	int32 swap = ScriptParams[0];
	WorldStream.GetSwapBuildingSphere(swap, &pos, &heading);
	ScriptParams[0] = *(int32 *)&heading;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 494 GET_BUILDING_OF_SWAP_COORDS
// name: Sanny Builder library
int32
CRunningScript::CommandGetInteriorPosition(int32 command)
{
	CVector pos;
	float heading;
	CollectParameters(&m_nIp, 1);
	int32 swap = ScriptParams[0];
	WorldStream.GetSwapBuildingSphere(swap, &pos, &heading);
	ScriptParams[0] = *(int32 *)&pos.x;
	ScriptParams[1] = *(int32 *)&pos.y;
	ScriptParams[2] = *(int32 *)&pos.z;
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 4C5 SET_TIMECYCLE_4C5
// name: Sanny Builder library
int32
CRunningScript::CommandTogglePlayerLongDistanceSwimming(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0])
		gfUnk486520 = 0.0f;
	else
		gfUnk486520 = -1.0f;
	return 0;
}

// 4C6 SET_FLAG_48A9C0
// name: Sanny Builder library
int32
CRunningScript::CommandToggleBoatsSpawn(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CCarCtrl::bGenerateBoats = ScriptParams[0] != 0;
	return 0;
}

// 4ED DRAW_SHADOW
// Sanny Builder library: ADD_FIGHT_RING_STATIC_SHADOW_AT_COORDS_RGB_INTENSITY_RADIUS
int32
CRunningScript::CommandDrawShadow(int32 command)
{
	CollectParameters(&m_nIp, 8);
	CVector pos(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
	int32 r = ScriptParams[3];
	int32 g = ScriptParams[4];
	int32 b = ScriptParams[5];
	int32 intensity = ScriptParams[6];
	float size = GET_FLOAT_PARAM(7);
	uint32 id = (uint32)this + m_nIp;
	id += (uint32)pos.x;
	id += (uint32)pos.y;
	id += (uint32)pos.z;
	CShadows::StoreStaticShadow(id, SHADOWTYPE_DARK, gpFightRingTex, &pos, 2.0f * size, 0.0f, 0.0f, 2.0f * -size,
		intensity, r, g, b, 12.0f, 1.0f, 200.0f, false, 0.0f);
	return 0;
}

// 52D DRAW_SHADOW_BELOW: like DRAW_SPOTLIGHT, only the spot and that dark
// Sanny Builder library: ADD_PED_STATIC_SHADOW_CORNERA_CORNERB_INTENSITY_RADIUS_UNUSED
int32
CRunningScript::CommandDrawShadowBelow(int32 command)
{
	CollectParameters(&m_nIp, 9);
	CVector pos(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
	CVector dir(GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5));
	dir = dir - pos;
	dir.Normalise();
	int32 intensity = ScriptParams[6];
	float radius = GET_FLOAT_PARAM(7);
	uint32 id = (uint32)this + m_nIp + (uint32)GET_FLOAT_PARAM(3) + (uint32)GET_FLOAT_PARAM(4) +
		(uint32)GET_FLOAT_PARAM(5) + (uint32)radius;
	CVector end = pos + dir * 130.0f;
	CVector spot = pos;
	CColPoint point;
	CEntity *pEntity;
	if (CWorld::ProcessLineOfSight(
			pos, end, point, pEntity, true, false, false, false, false, false, false, false, false)) {
		spot = point.GetPoint();
		spot.z += 2.0f * radius;
		if (spot.z > pos.z)
			spot.z = pos.z;
		CShadows::StoreStaticShadow(id, SHADOWTYPE_DARK, gpShadowPedTex, &spot, 2.0f * radius, 0.0f, 0.0f,
			2.0f * -radius, intensity, 0, 0, 0, 12.0f, 1.0f, 120.0f, false, 0.0f);
	}
	return 0;
}

// 544 SET_FLAG_4CD2DC
// name: Sanny Builder library
int32
CRunningScript::CommandSetBlockSniperBulletByBuildings(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CWorld::bBuildingsBlockSniperBullets = ScriptParams[0];
	return 0;
}
