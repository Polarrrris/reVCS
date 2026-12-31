// The scripts of the network game (new in VCS, a remainder of the PSP version): Lua functions that make and ask things
// of the game. Nothing in the program calls them, and the build for the PC does not contain them (tools/not_built.txt).
// The names of the functions for the scripts are the original ones (from the tables that register them); all others are
// ours
#pragma once
#include "lua.h"
#include "lauxlib.h"
#include "netplayerstates.h"
#include "singleton.h"
#include "basestring.h"
class cLuaRunner : public base::cSingleton<cLuaRunner> {
public: // vtable 0x490180, size 0x18
	base::cStringT<char> m_output; // 0xC, the errors
	lua_State *m_state; // 0x14
	cLuaRunner(); // 0x2219D8
	void Print(const base::cStringT<char> &text) { m_output += text; }
	void Run(const base::cStringT<char> &script); // 0x221C50
};
// NetLuaCommon.cpp
void LuaPushVector(lua_State *L, float x, float y, float z); // 0x21A210
void LuaPushVector(lua_State *L, const CVector &v); // 0x21A2B0
CVector LuaToVector(lua_State *L, int32 idx, bool entityAllowed); // 0x21A2D8
uint32 LuaToColour(lua_State *L, int32 idx); // 0x21A520
CVector LuaToScale(lua_State *L, int32 idx); // 0x21A7A8
void SendMpGameEvent(int32 event); // 0x21AB40
// NetLuaEntities.cpp: the things of the network game are known to the scripts by a number
bool LuaIsStates(lua_State *L, int32 idx); // 0x42BA38
cNetPedStates *LuaToStates(lua_State *L, int32 idx); // 0x42BAA8
void *LuaToStatesOfTrack(lua_State *L, int32 idx); // 0x42BB18
void LuaPushStates(lua_State *L, cNetPedStates *states); // 0x42BBD0
int32 LuaGetPosition(lua_State *L); // 0x42BCB8, the function Position of the scripts
void LuaRenameStates(int32 player, int32 number, int32 newPlayer, int32 newNumber); // 0x42BEB8
// NetMsgPlayers.cpp
bool LuaIsPlayer(lua_State *L, int32 idx); // 0x2DD350
int32 LuaToPlayer(lua_State *L, int32 idx); // 0x2DD378
int32 LuaCheckPlayer(lua_State *L, int32 idx); // 0x2DD3A8
void LuaPushPlayer(lua_State *L, int32 player); // 0x2DD3F8
// where the thing is shown now
inline CVector
GetPosition(cNetPedStates *states)
{
	if (states->IsA(PlayerType))
		return ((cNetPlayerStates *)states)->GetPosition();
	return ((cNetObjectState *)states->Get())->m_matrix.GetPosition();
}
// a colour is a number in the scripts, red in the highest byte
//! MAYBE: a function of ours
inline uint32
ToNumber(const CRGBA &colour)
{
	return (colour.r << 16) + (colour.g << 8) + colour.b;
}
inline void
LuaPushColour(lua_State *L, const CRGBA &colour)
{
	lua_pushnumber(L, ToNumber(colour));
}
