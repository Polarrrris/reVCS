// What the Lua functions of the network game have in common, and the functions for teams and events (new in VCS, a
// remainder of the PSP version); see netlua.h
#include "tostring.h"
#include "notext.h"
#include "netlua.h"
#include "netmessages.h"
#include "preferences.h"
#include "streaming.h"

extern int32 gUseBigFiles; // 0x486E08, name ours

// A vector is a table with three numbers
void
LuaPushVector(lua_State *L, float x, float y, float z)
{
	lua_newtable(L);
	lua_pushnumber(L, x);
	lua_rawseti(L, -2, 1);
	lua_pushnumber(L, y);
	lua_rawseti(L, -2, 2);
	lua_pushnumber(L, z);
	lua_rawseti(L, -2, 3);
}

void
LuaPushVector(lua_State *L, const CVector &v)
{
	LuaPushVector(L, v.x, v.y, v.z);
}

CVector
LuaToVector(lua_State *L, int32 idx, bool entityAllowed)
{
	if (idx < 0)
		idx += lua_gettop(L) + 1;
	if (!lua_istable(L, idx)) {
		cNetPedStates *states = entityAllowed ? LuaToStates(L, idx) : nil;
		if (states == nil)
			luaL_typerror(L, idx, "vector or entity");
		return GetPosition(states);
	}
	CVector v;
	lua_rawgeti(L, idx, 1);
	lua_rawgeti(L, idx, 2);
	lua_rawgeti(L, idx, 3);
	if (!lua_isnumber(L, -3) || !lua_isnumber(L, -2))
		luaL_typerror(L, idx, entityAllowed ? "vector or entity" : "vector");
	v.x = lua_tonumber(L, -3);
	v.y = lua_tonumber(L, -2);
	if (lua_isnumber(L, -1))
		v.z = lua_tonumber(L, -1);
	else
		v.z = -100.0f;
	lua_pop(L, 3);
	return v;
}

static inline float
Clamp(float v, const int32 &lo, const int32 &hi) // for colours, name ours
{
	return v < lo ? lo : v > hi ? hi : v;
}

// A colour: a number, the name of one of the table `colour`, or a table with three or four numbers
uint32
LuaToColour(lua_State *L, int32 idx)
{
	if (lua_isnumber(L, idx))
		return (int32)luaL_checknumber(L, idx);
	int32 top = lua_gettop(L);
	if (!lua_istable(L, idx)) {
		lua_getglobal(L, "colour");
		lua_pushvalue(L, idx);
		lua_rawget(L, -2);
		idx = lua_gettop(L);
	}
	lua_rawgeti(L, idx, 1);
	uint32 r = (uint32)Clamp(lua_tonumber(L, -1), 0, 255);
	lua_rawgeti(L, idx, 2);
	uint32 g = (uint32)Clamp(lua_tonumber(L, -1), 0, 255);
	lua_rawgeti(L, idx, 3);
	uint32 b = (uint32)Clamp(lua_tonumber(L, -1), 0, 255);
	lua_rawgeti(L, idx, 4);
	uint32 a;
	if (lua_isnumber(L, -1))
		a = (uint32)Clamp(lua_tonumber(L, -1), 0, 255);
	else
		a = 255;
	lua_settop(L, top);
	return a + (b << 8) + (g << 16) + (r << 24);
}

// A number for all directions, or a table where the second and the third number can be missing
CVector
LuaToScale(lua_State *L, int32 idx)
{
	CVector v;
	if (!lua_istable(L, idx))
		v.x = v.y = v.z = luaL_checknumber(L, idx);
	else {
		lua_rawgeti(L, idx, 1);
		v.x = v.y = v.z = luaL_checknumber(L, -1);
		lua_rawgeti(L, idx, 2);
		if (lua_isnumber(L, -1))
			v.y = lua_tonumber(L, -1);
		lua_rawgeti(L, idx, 3);
		if (lua_isnumber(L, -1))
			v.z = lua_tonumber(L, -1);
		lua_pop(L, 3);
	}
	return v;
}

static int32
SetTeamScore(lua_State *L)
{
	int32 team = lua_tonumber(L, 1);
	int32 score = lua_tonumber(L, 2);
	tNetTeamScoreMessage message(team, score);
	message.Process();
	return 1;
}

static int32
GetTeamScore(lua_State *L)
{
	int32 team = lua_tonumber(L, 1);
	lua_pushnumber(L, gNetGame.m_teamScores[team]);
	return 1;
}

static int32
IsEventStackEmpty(lua_State *L)
{
	lua_pushboolean(L, gNetGame.m_events->IsEmpty());
	return 1;
}

static int32
GetEvent(lua_State *L)
{
	if (!gNetGame.m_events->IsEmpty())
		lua_pushnumber(L, gNetGame.m_events->Pop());
	else
		lua_pushnil(L);
	return 1;
}

static int32
MaskEventNumber(lua_State *L)
{
	uint32 event = (uint32)lua_tonumber(L, 1);
	event &= (uint32)lua_tonumber(L, 2);
	int32 shift = lua_tonumber(L, 3);
	if (shift > 0)
		event <<= shift;
	else if (shift < 0)
		event >>= -shift;
	lua_pushnumber(L, event);
	return 1;
}

void
SendMpGameEvent(int32 event)
{
	tNetMpGameEventMessage message(event);
	tNetTime time;
	SendNetMessage(message, gNetGame.GetLocalPlayer()->GetNumber(), time, true);
}

static int32
SendEvent(lua_State *L)
{
	if (!lua_isnumber(L, -1))
		return 0;
	SendMpGameEvent(lua_tonumber(L, -1));
	return 0;
}

//! @bug It empties a copy, and the destructor of the copy frees the memory that the stack goes on using
static int32
ClearEventStack(lua_State *L)
{
	tNetEventStack events = *gNetGame.m_events;
	while (!events.IsEmpty())
		events.Pop();
	return 0;
}

static int32
SetTeamTimer(lua_State *L)
{
	if (lua_isnumber(L, 1) && lua_isnumber(L, 2)) {
		cNetGame &game = gNetGame;
		game.SetTeamTimer((int32)lua_tonumber(L, 1), (int32)lua_tonumber(L, 2));
		return 0;
	}
	return 0;
}

static int32
GetTeamTimer(lua_State *L)
{
	int32 n;
	if (lua_isnumber(L, 1)) {
		cNetGame &game = gNetGame;
		lua_pushnumber(L, game.GetTeamTimer((int32)lua_tonumber(L, 1)));
		n = 1;
	} else
		n = 0;
	return n;
}

static int32
SetTeamTimerCounting(lua_State *L)
{
	if (lua_isnumber(L, 1) && lua_isboolean(L, 2)) {
		cNetGame &game = gNetGame;
		game.SetTeamTimerCounting((int32)lua_tonumber(L, 1), lua_toboolean(L, 2) != 0);
		return 0;
	}
	return 0;
}

static int32
DoMemoryPrint(lua_State *L)
{
	return 0;
}

static int32
DumpStreamingContents(lua_State *L)
{
	CStreaming::unk_3CBE38();
	return 0;
}

static int32
IsSphereOnScreen(lua_State *L)
{
	CVector pos = LuaToVector(L, 1, true), unused;
	lua_tonumber(L, 2);
	lua_tonumber(L, 3);
	lua_pushboolean(L, false);
	return 1;
}

static int32
UseLCFiles(lua_State *L)
{
	if (gUseBigFiles)
		lua_pushboolean(L, false);
	else
		lua_pushboolean(L, true);
	return 1;
}

static int32
GetLanguage(lua_State *L)
{
	lua_pushnumber(L, (uint32)cLanguage::Instance()->language);
	return 1;
}

extern const luaL_reg gCommonFunctions[] = {
	// 0x4AC2BC
	{ "SetTeamScore", SetTeamScore },
	{ "GetTeamScore", GetTeamScore },
	{ "IsEventStackEmpty", IsEventStackEmpty },
	{ "GetEvent", GetEvent },
	{ "SendEvent", SendEvent },
	{ "ClearEventStack", ClearEventStack },
	{ "MaskEventNumber", MaskEventNumber },
	{ "SetTeamTimer", SetTeamTimer },
	{ "GetTeamTimer", GetTeamTimer },
	{ "SetTeamTimerCounting", SetTeamTimerCounting },
	{ "IsSphereOnScreen", IsSphereOnScreen },
	{ "DoMemoryPrint", DoMemoryPrint },
	{ "DumpStreamingContents", DumpStreamingContents },
	{ "UseLCFiles", UseLCFiles },
	{ "GetLanguage", GetLanguage },
	{ nil, nil },
};
