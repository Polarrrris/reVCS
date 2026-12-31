// Lua functions for pickups (new in VCS, a remainder of the PSP version); see netlua.h
#include "tostring.h"
#include "notext.h"
#include "netlua.h"
#include "netpickup.h"
#include "modelindices.h"

#define PICKUP "pickup"

// A pickup is known to the scripts by a block that contains its number, -1 when it is removed
static void
LuaPushPickup(lua_State *L, int32 id)
{
	*(int32 *)lua_newuserdata(L, sizeof(int32)) = id;
	luaL_getmetatable(L, PICKUP);
	lua_setmetatable(L, -2);
}

static int32
CreatePickup(lua_State *L)
{
	int32 model = lua_tonumber(L, 1);
	bool powerup = false;
	CVector pos = LuaToVector(L, 2, true);
	if (pos.z <= -100.0f)
		return luaL_argerror(L, 2, "vector must have a Z coordinate for pickups!");
	int32 quantity = lua_tonumber(L, 3);
	cNetGame &game = gNetGame;
	if ((game.m_flags & 1) == 0) {
		if (model == gpModelIndices->MI_PICKUP_KILLFRENZY || model == gpModelIndices->MI_PICKUP_MEGADAMAGE ||
			model == gpModelIndices->MI_PICKUP_REGENERATOR || model == gpModelIndices->MI_PICKUP_INVISIBLE)
			return 1;
	}
	if (model == gpModelIndices->MI_PICKUP_KILLFRENZY || model == gpModelIndices->MI_PICKUP_MEGADAMAGE ||
		model == gpModelIndices->MI_PICKUP_REGENERATOR || model == gpModelIndices->MI_PICKUP_INVISIBLE ||
		model == gpModelIndices->MI_BRIEFCASE)
		powerup = true;
	int32 id = CPickups::GenerateNewOne(pos, model, powerup ? 15 : 2, quantity, 0, false, nil);
	LuaPushPickup(L, id);
	cNetPickupStates *states = new cNetPickupStates(id);
	gNetGame.FindGroup(-1)->Add(states);
	return 1;
}

static int32
DoesPowerupExist(lua_State *L)
{
	//! GUESS: unused, inferred from the size of the frame
	CVector unused;
	uint8 n = 0;
	for (uint32 i = 0; i < gNetGame.m_pLocalPlayer->GetNumPlayers(); i++)
		;
	for (int32 i = 0; i < NUMPICKUPS; i++) {
		if (CPickups::aPickUps[i].m_eType == 15 || CPickups::aPickUps[i].m_eType == 16)
			n++;
	}
	lua_pushnumber(L, n);
	return 1;
}

static int32
Remove(lua_State *L)
{
	int32 *id = (int32 *)luaL_checkudata(L, 1, PICKUP);
	if (id && *id != -1) {
		CPickups::RemovePickUp(*id);
		*id = -1;
	}
	return 0;
}

static int32
IsCollectable(lua_State *L)
{
	int32 *id = (int32 *)luaL_checkudata(L, 1, PICKUP);
	if (id && *id != -1) {
		lua_pushboolean(L, !CPickups::aPickUps[CPickups::GetActualPickupIndex(*id)].m_bRemoved);
		return 1;
	}
	return 0;
}

static int32
Position(lua_State *L)
{
	int32 *id = (int32 *)luaL_checkudata(L, 1, PICKUP);
	if (id && *id != -1) {
		LuaPushVector(L, CPickups::aPickUps[CPickups::GetActualPickupIndex(*id)].m_vecPos);
		return 1;
	}
	return 0;
}

static int32
RegenerateAllPickups(lua_State *L)
{
	CPickups::PassTime(120000);
	return 0;
}

static int32
GetFlagballPosition(lua_State *L)
{
	cNetGame &game = gNetGame;
	LuaPushVector(L, game.m_flagballPos);
	return 1;
}

static int32
DestroyFlagBall(lua_State *L)
{
	CPickups::RemoveNetBriefcases();
	return 0;
}

extern const luaL_reg gPickupMethods[] = {
	// 0x4AD5B4
	{ "Remove", Remove },
	{ "IsCollectable", IsCollectable },
	{ "Position", Position },
	{ nil, nil },
};
extern const luaL_reg gPickupFunctions[] = {
	// 0x4AD63C
	{ "CreatePickup", CreatePickup },
	{ "DoesPowerupExist", DoesPowerupExist },
	{ "RegenerateAllPickups", RegenerateAllPickups },
	{ "GetFlagballPosition", GetFlagballPosition },
	{ "DestroyFlagBall", DestroyFlagBall },
	{ nil, nil },
};
