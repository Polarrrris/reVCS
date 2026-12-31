// Lua functions for the meters (new in VCS, a remainder of the PSP version); see netlua.h
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "netlua.h"
#include "net2d.h"

#define METER "net2dMeter"

// nothing finds the meter any more
//! MAYBE: inlined, only the test of the number is left of it; name ours
static inline cNetMeterStates *
FindMeter(int32)
{
	return nil;
}

static cNetMeterStates *
LuaToMeter(lua_State *L, int32)
{
	int32 *number = (int32 *)luaL_checkudata(L, 1, METER);
	if (number && *number != -1)
		return FindMeter(*number);
	return nil;
}

static void
LuaPushMeter(lua_State *L, cNetMeterStates *states)
{
	*(int32 *)lua_newuserdata(L, sizeof(int32)) = states->GetNumber();
	luaL_getmetatable(L, METER);
	lua_setmetatable(L, -2);
}

static int32
NetMeter2d(lua_State *L)
{
	int32 group = (int32)lua_tonumber(L, 1);
	float x = lua_tonumber(L, 2);
	float y = lua_tonumber(L, 3);
	float width = lua_tonumber(L, 4);
	float height = lua_tonumber(L, 5);
	LuaPushMeter(L, new cNetMeterStates(group, x, y, width, height));
	return 1;
}

static int32
FillRatio(lua_State *L)
{
	cNetMeterStates *states = LuaToMeter(L, 1);
	if (states == nil)
		return 0;
	if (lua_isnumber(L, 2)) {
		float ratio = lua_tonumber(L, 2);
		ratio = _STL::min(ratio, 1.0f);
		ratio = _STL::max(ratio, 0.0f);
		states->SetRatio(ratio);
		return 0;
	}
	lua_pushnumber(L, states->GetRatio());
	return 1;
}

static int32
Alpha(lua_State *L)
{
	cNetMeterStates *states = LuaToMeter(L, 1);
	if (states) {
		if (!lua_isnumber(L, 2)) {
			lua_pushnumber(L, states->GetAlpha());
			return 1;
		}
		states->SetAlpha((int32)lua_tonumber(L, 2));
	}
	return 0;
}

static int32
Flashing(lua_State *L)
{
	cNetMeterStates *states = LuaToMeter(L, 1);
	if (states == nil)
		return 0;
	if (lua_isboolean(L, 2)) {
		states->SetFlashing(lua_toboolean(L, 2) != 0);
		return 0;
	}
	lua_pushnumber(L, states->IsFlashing());
	return 1;
}

static int32
Colour(lua_State *L)
{
	cNetMeterStates *states = LuaToMeter(L, 1);
	if (states == nil)
		return 0;
	if (lua_isnumber(L, 2)) {
		states->SetColour(CRGBA((LuaToColour(L, 2) << 8) + 255));
		return 0;
	}
	LuaPushColour(L, states->GetColour());
	return 1;
}

static int32
UseTitle(lua_State *L)
{
	cNetMeterStates *states = LuaToMeter(L, 1);
	if (states == nil)
		return 0;
	if (lua_isnumber(L, 2)) {
		states->SetTitleShown((int32)lua_tonumber(L, 2));
		return 0;
	}
	return 0;
}

static int32
SetTitleKey(lua_State *L)
{
	cNetMeterStates *states = LuaToMeter(L, 1);
	if (states) {
		if (!lua_isstring(L, 2))
			return 0;
		states->SetTitle(lua_tostring(L, 2));
	}
	return 0;
}

extern const luaL_reg gMeterMethods[] = {
	// 0x4B7800
	{ "FillRatio", FillRatio },
	{ "Alpha", Alpha },
	{ "Flashing", Flashing },
	{ "Colour", Colour },
	{ "UseTitle", UseTitle },
	{ "SetTitleKey", SetTitleKey },
	{ nil, nil },
};
extern const luaL_reg gMeterFunctions[] = {
	// 0x4B7848
	{ "NetMeter2d", NetMeter2d },
	{ nil, nil },
};
