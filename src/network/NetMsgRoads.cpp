// Roads, areas and the vehicles in them, for the network game (new in VCS, a remainder of the PSP version): two
// messages and the Lua functions; see netlua.h
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "tinyxml.h"
#include "netlua.h"
#include "netmessages.h"
#include "world.h"
#include "pathfind.h"
#include "carctrlext.h"
#include "carctrl.h"
#include "fire.h"
#include "explosion.h"
extern bool gbNoAmbients; // 0x48A64C, Game.cpp

static cNetMessageType gNetMsgEnableRoads("ENABLEROADS", 46);
static cNetMessageType gNetMsgDeleteVehiclesInArea("DELETE_VEHICLES_IN_AREA", 47);

struct tNetEnableRoadsMessage : public tNetMessageStart { // size 0x1E
	tNetVector m_corner1; // 0x4
	tNetVector m_corner2; // 0x10
	uint16 m_bEnable : 1; // 0x1C
	tNetEnableRoadsMessage(const tNetVector &corner1, const tNetVector &corner2, bool enable)
		: tNetMessageStart(sizeof(tNetEnableRoadsMessage), gNetMsgEnableRoads), m_corner1(corner1), m_corner2(corner2),
		  m_bEnable(enable)
	{
	}
} __attribute__((packed));
struct tNetDeleteVehiclesMessage : public tNetMessageStart { // size 0x14
	tNetVector m_pos; // 0x4
	float m_radius; // 0x10
	tNetDeleteVehiclesMessage(const tNetVector &pos, float radius)
		: tNetMessageStart(sizeof(tNetDeleteVehiclesMessage), gNetMsgDeleteVehiclesInArea), m_pos(pos), m_radius(radius)
	{
	}
} __attribute__((packed));

static inline void
Order(float &a, float &b) // name ours
{
	if (a > b) {
		float t = a;
		a = b;
		b = t;
	}
}

//! @bug The roads are switched off when the message says that they shall be on
static void
ProcessEnableRoads(const tNetEnableRoadsMessage &message, int32 player, const tNetTime &time, bool b)
{
	CVector corner1 = message.m_corner1;
	CVector corner2 = message.m_corner2;
	Order(corner1.x, corner2.x);
	Order(corner1.y, corner2.y);
	Order(corner1.z, corner2.z);
	gpThePaths->SwitchRoadsOffInArea(
		corner1.x, corner2.x, corner1.y, corner2.y, corner1.z, corner2.z, message.m_bEnable);
}

static void
ProcessDeleteVehiclesInArea(const tNetDeleteVehiclesMessage &message, int32 player, const tNetTime &time, bool b)
{
	CVector pos = message.m_pos;
	float radius = message.m_radius;
	if (pos.z <= -100.0f)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	int16 num;
	CEntity *objects[16];
	CWorld::FindObjectsInRange(pos, radius, true, &num, 16, objects, false, true, false, false, false);
	for (int32 i = 0; i < num; i++) {
		CEntity *entity = objects[i];
		if (entity->IsVehicle()) {
			CVehicle *vehicle = static_cast<CVehicle *>(entity);
			if (vehicle->GetDriver() != FindPlayerPed()) {
				CWorld::Remove(vehicle, true);
				delete vehicle;
				vehicle = nil;
			}
		}
	}
}

static int32
EnableRoads(lua_State *L)
{
	CVector corner1 = LuaToVector(L, 1, true);
	CVector corner2 = LuaToVector(L, 2, true);
	bool enable = lua_toboolean(L, 3) != 0;
	tNetEnableRoadsMessage message(corner1, corner2, enable);
	ProcessEnableRoads(message, 0, tNetTime(), false);
	return 0;
}

static int32
ClearArea(lua_State *L)
{
	CVector pos = LuaToVector(L, 1, true);
	int32 radius = lua_tonumber(L, 2);
	tNetDeleteVehiclesMessage message(pos, radius);
	ProcessDeleteVehiclesInArea(message, 0, tNetTime(), false);
	return 0;
}

static int32
CheckObjectSpawnPosition(lua_State *L)
{
	CVector pos = LuaToVector(L, 1, true);
	float radius = lua_tonumber(L, 2);
	if (pos.z <= -100.0f)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	bool free = true;
	int16 num = 0;
	CEntity *objects[32];
	CWorld::FindObjectsInRange(pos, radius, true, &num, 32, objects, false, true, false, false, false, true);
	for (int32 i = 0; i < num; i++) {
		if (objects[i]->IsVehicle() || objects[i]->bIsNetVehicle)
			free = false;
	}
	CWorld::FindObjectsInRange(pos, radius, true, &num, 32, objects, false, false, true, false, false, true);
	for (int32 i = 0; i < num; i++) {
		if (objects[i]->IsNetPlayer()) {
			CNetEntity *entity = (CNetEntity *)objects[i];
			if (entity && entity->GetStates() && !gNetGame.IsLocalPlayer(entity->GetStates()->m_nPlayer))
				free = false;
		}
	}
	lua_pushboolean(L, free);
	return 1;
}

static int32
FindNthNodeClosestToCoors(lua_State *L)
{
	CVector pos = LuaToVector(L, 1, true);
	int32 n = lua_tonumber(L, 2);
	int32 node = gpThePaths->FindNthNodeClosestToCoors(pos, PATH_CAR, 1000.0f, false, true, n, false);
	LuaPushVector(L, gpThePaths->FindNodeCoorsForScript(node));
	return 1;
}

static int32
SetMsBeforeNextCreateCar(lua_State *L)
{
	uint32 time = (uint32)lua_tonumber(L, 1);
	CCarCtrl::MsBeforeNextCreateCar = time;
	return 0;
}

static int32
SetMaxAmbientCars(lua_State *L)
{
	::SetMaxAmbientCars((uint32)lua_tonumber(L, 1));
	return 0;
}

static int32
GenerateAmbients(lua_State *L)
{
	gbNoAmbients = !lua_toboolean(L, 1);
	return 0;
}

static int32
ScriptControlsMpCarLimit(lua_State *L)
{
	SetScriptControlsMpCarLimit(lua_toboolean(L, 1) != 0);
	return 0;
}

static int32
ExtinguishAllFires(lua_State *L)
{
	gFireManager.ExtinguishAll();
	return 0;
}

static int32
AddExplosion(lua_State *L)
{
	CVector pos = LuaToVector(L, 1, true);
	CExplosion::AddExplosion(nil, nil, EXPLOSION_GRENADE, pos, 0, true, true, false);
	return 0;
}

static int32
PointInActivityZone(lua_State *L)
{
	CVector pos = LuaToVector(L, 1, true);
	lua_pushboolean(L, gNetGame.m_activityZones->IsInside(pos));
	return 1;
}

static const luaL_reg gRoadFunctions[] = {
	// 0x4B3070
	{ "EnableRoads", EnableRoads },
	{ "CheckObjectSpawnPosition", CheckObjectSpawnPosition },
	{ "ClearArea", ClearArea },
	{ "FindNthNodeClosestToCoors", FindNthNodeClosestToCoors },
	{ "SetMsBeforeNextCreateCar", SetMsBeforeNextCreateCar },
	{ "SetMaxAmbientCars", SetMaxAmbientCars },
	{ "GenerateAmbients", GenerateAmbients },
	{ "ScriptControlsMpCarLimit", ScriptControlsMpCarLimit },
	{ "ExtinguishAllFires", ExtinguishAllFires },
	{ "AddExplosion", AddExplosion },
	{ "PointInActivityZone", PointInActivityZone },
	{ nil, nil },
};
