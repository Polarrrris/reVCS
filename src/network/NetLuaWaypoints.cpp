// Lua functions for the waypoints and the halos (new in VCS, a remainder of the PSP version); see netlua.h
#include "tostring.h"
#include "notext.h"
#include "netlua.h"
#include "navarrow.h"

#define WAYPOINT "waypoint"
#define HALO "halo"

static void
LuaPushWaypoint(lua_State *L, int32 id)
{
	*(uint16 *)lua_newuserdata(L, sizeof(uint16)) = id;
	luaL_getmetatable(L, WAYPOINT);
	lua_setmetatable(L, -2);
}

static uint16 *
LuaToWaypoint(lua_State *L, int32 idx)
{
	return (uint16 *)luaL_checkudata(L, idx, WAYPOINT);
}

static int32
SetWaypoint(lua_State *L)
{
	int32 player = (int32)lua_tonumber(L, 1);
	CVector pos = LuaToVector(L, 2, true);
	CVector next = LuaToVector(L, 3, true);
	CVector scale(7.0f, 7.0f, 7.0f);
	if (lua_gettop(L) >= 4)
		scale = LuaToScale(L, 4);
	int32 i = 0;
	uint8 r = 0, g = 0, b = 0, a = 255;
	float radius = scale.x * 0.875f;
	if (lua_gettop(L) >= 5) {
		r = (int32)lua_tonumber(L, 5);
		g = (int32)lua_tonumber(L, 6);
		b = (int32)lua_tonumber(L, 7);
		a = (int32)lua_tonumber(L, 8);
	}
	CRGBA colour(r, g, b, a);
	if (lua_gettop(L) >= 9)
		radius = lua_tonumber(L, 9);
	float f = 0.0f;
	if (lua_gettop(L) >= 10)
		f = lua_tonumber(L, 10);
	bool flag = true;
	if (lua_gettop(L) >= 11)
		flag = lua_toboolean(L, 11);
	if (lua_gettop(L) >= 12)
		i = (int32)lua_tonumber(L, 12);
	cNetGame &game = gNetGame;
	LuaPushWaypoint(L,
		game.m_waypoints.Set(player, pos, next, scale, radius,
			(colour.a << 24) + (colour.b << 16) + (colour.g << 8) | colour.r, f, flag, i));
	return 1;
}

static int32
RemoveWaypoint(lua_State *L)
{
	uint16 *waypoint = LuaToWaypoint(L, 1);
	if (waypoint && *waypoint != 0xFFFF) {
		cNetGame &game = gNetGame;
		game.m_waypoints.Remove(*waypoint);
		*waypoint = 0xFFFF;
	}
	return 0;
}

static int32
HasWaypointBeenHit(lua_State *L)
{
	uint16 *waypoint = LuaToWaypoint(L, 1);
	if (waypoint && *waypoint != 0xFFFF) {
		cNetGame &game = gNetGame;
		lua_pushboolean(L, game.m_waypoints.IsHit(*waypoint));
		return 1;
	}
	return 0;
}

static int32
RaceArrowVisible(lua_State *L)
{
	bool visible = lua_toboolean(L, 1);
	cNetGame &game = gNetGame;
	game.m_waypoints.SetArrowVisible(visible);
	return 0;
}

static int32
SetPointerArrow(lua_State *L)
{
	CVector pos = LuaToVector(L, 1, true);
	cNavArrow::SetTarget(pos.x, pos.y, pos.z, true);
	return 0;
}

static int32
ClearPointerArrow(lua_State *L)
{
	cNavArrow::ClearTarget();
	return 0;
}

static void
LuaPushHalo(lua_State *L, int32 id)
{
	*(uint16 *)lua_newuserdata(L, sizeof(uint16)) = id;
	luaL_getmetatable(L, HALO);
	lua_setmetatable(L, -2);
}

static uint16 *
LuaToHalo(lua_State *L, int32 idx)
{
	return (uint16 *)luaL_checkudata(L, idx, HALO);
}

//! @bug the colour of the script is read but not used: the halo is black
static int32
SetHalo(lua_State *L)
{
	CVector pos = LuaToVector(L, 1, true);
	CVector scale(7.0f, 7.0f, 7.0f);
	if (lua_gettop(L) >= 2)
		scale = LuaToScale(L, 2);
	float radius = scale.x * 0.875f;
	uint32 colour = 0xFF0000;
	if (lua_gettop(L) >= 3) {
		lua_tonumber(L, 3);
		colour = ToNumber(CRGBA((int32)0));
	}
	if (lua_gettop(L) >= 4)
		radius = lua_tonumber(L, 4);
	cNetGame &game = gNetGame;
	LuaPushHalo(L, game.m_halos.Add(pos, scale, radius, colour));
	return 1;
}

static int32
RemoveHalo(lua_State *L)
{
	uint16 *halo = LuaToHalo(L, 1);
	if (halo && *halo != 0xFFFF) {
		cNetGame &game = gNetGame;
		game.m_halos.Remove(*halo);
		*halo = 0xFFFF;
	}
	return 0;
}

extern const luaL_reg gWaypointMethods[] = {
	// 0x4B8120
	{ "Remove", RemoveWaypoint },
	{ "HasBeenHit", HasWaypointBeenHit },
	{ "__gc", RemoveWaypoint },
	{ nil, nil },
};
extern const luaL_reg gWaypointFunctions[] = {
	// 0x4B81B8
	{ "SetWaypoint", SetWaypoint },
	{ "HasWaypointBeenHit", HasWaypointBeenHit },
	{ "RemoveWaypoint", RemoveWaypoint },
	{ "RaceArrowVisible", RaceArrowVisible },
	{ "SetPointerArrow", SetPointerArrow },
	{ "ClearPointerArrow", ClearPointerArrow },
	{ nil, nil },
};
extern const luaL_reg gHaloMethods[] = {
	// 0x4B81F0
	{ "Remove", RemoveHalo },
	{ nil, nil },
};
extern const luaL_reg gHaloFunctions[] = {
	// 0x4B8218
	{ "SetHalo", SetHalo },
	{ "RemoveHalo", RemoveHalo },
	{ nil, nil },
};
