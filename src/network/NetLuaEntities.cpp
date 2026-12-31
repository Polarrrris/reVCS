// The things of the network game in the Lua scripts (new in VCS, a remainder of the PSP version); see netlua.h. A
// script holds a number that is made of the player and the number of the states; a table of the registry,
// "EntityTrack", leads from it to the number that is valid now, if the thing has got another owner
#include "tostring.h"
#include "notext.h"
#include "netlua.h"
#define ENTITY_TRACK "EntityTrack"
#define STATES_TAG 0xA8000000

static inline void *
StatesId(int32 player, uint16 number)
{
	uint32 id = number | STATES_TAG;
	return (void *)(player << 16 | id);
}

bool
LuaIsStates(lua_State *L, int32 idx)
{
	return lua_islightuserdata(L, idx) && ((uint32)lua_touserdata(L, idx) & 0xFF000000) == STATES_TAG;
}

// always nil: the list of the things is gone
cNetPedStates *
LuaToStates(lua_State *L, int32 idx)
{
	if (!LuaIsStates(L, idx)) {
		if (LuaIsPlayer(L, idx))
			LuaToPlayer(L, idx);
		return nil;
	}
	LuaToStatesOfTrack(L, idx);
	return nil;
}

void *
LuaToStatesOfTrack(lua_State *L, int32 idx)
{
	void *id = lua_touserdata(L, idx);
	luaL_getmetatable(L, ENTITY_TRACK);
	if (lua_isnil(L, -1))
		lua_pop(L, 1);
	else {
		lua_pushvalue(L, idx);
		lua_gettable(L, -2);
		if (!lua_isnil(L, -1))
			id = lua_touserdata(L, -1);
		lua_pop(L, 2);
	}
	return id;
}

void
LuaPushStates(lua_State *L, cNetPedStates *states)
{
	lua_pushlightuserdata(L, StatesId(states->GetPlayerIndex(), states->GetNumber()));
	luaL_getmetatable(L, ENTITY_TRACK);
	if (lua_isnil(L, -1)) {
		lua_pop(L, 1);
		luaL_newmetatable(L, ENTITY_TRACK);
		lua_pushliteral(L, "__mode");
		lua_pushliteral(L, "k");
		lua_rawset(L, -3);
	}
	lua_pushvalue(L, -2);
	lua_pushvalue(L, -1);
	lua_settable(L, -3);
	lua_setmetatable(L, -2);
}

int32
LuaGetPosition(lua_State *L)
{
	cNetPedStates *states = LuaToStates(L, 1);
	if (states == nil)
		return 0;
	LuaPushVector(L, GetPosition(states));
	return 1;
}

static int32
IsDead(lua_State *L)
{
	cNetPedStates *states = nil;
	if (LuaIsPlayer(L, 1))
		LuaToPlayer(L, 1);
	else
		states = LuaToStates(L, 1);
	bool dead = false;
	if (states == nil)
		dead = true;
	else if (states->IsA(VehicleType))
		dead = ((cNetVehicleState *)states->Get())->m_nStatus == STATUS_WRECKED;
	else
		states->IsA(PlayerType);
	lua_pushboolean(L, dead);
	return 1;
}

// The states have another player and number now
void
LuaRenameStates(int32 player, int32 number, int32 newPlayer, int32 newNumber)
{
	lua_State *L = cLuaRunner::Instance()->m_state;
	luaL_getmetatable(L, ENTITY_TRACK);
	if (lua_isnil(L, -1)) {
		lua_pop(L, 1);
		return;
	}
	void *id = StatesId(player, number);
	void *newId = StatesId(newPlayer, newNumber);
	lua_pushnil(L);
	while (lua_next(L, -2)) {
		if (lua_touserdata(L, -1) == id) {
			void *key = lua_touserdata(L, -2);
			lua_pop(L, 1);
			lua_pushlightuserdata(L, newId);
			lua_settable(L, -3);
			lua_pushlightuserdata(L, key);
		} else
			lua_pop(L, 1);
	}
	lua_pop(L, 1);
}

extern const luaL_reg gEntityTrackFunctions[] = {
	// 0x4C881C
	{ "IsDead", IsDead },
	{ "Position", LuaGetPosition },
	{ nil, nil },
};
