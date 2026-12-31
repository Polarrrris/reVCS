// Lua functions for garages (new in VCS, a remainder of the PSP version); see netlua.h
#include "tostring.h"
#include "netlua.h"
#include "garages.h"
#include "netmessages.h"

static int32
CreateGarage(lua_State *L)
{
	CVector pos = LuaToVector(L, 1, true);
	float angle = lua_tonumber(L, 2);
	lua_pushnumber(L, CGarages::CreateGarageAt(pos, angle));
	return 1;
}

static int32
SetVehicleForGarage(lua_State *L)
{
	int32 unk = lua_tonumber(L, 1);
	int32 garage = lua_tonumber(L, 2);
	cNetPedStates *states = LuaToStates(L, 3);
	if (states && garage >= 0)
		CGarages::SetCarrierForThisGarage(unk, garage, states);
	return 0;
}

static int32
SetPlayersVehicleForGarage(lua_State *L)
{
	//! GUESS: unused, inferred from the size of the frame
	CVector unused;
	lua_tonumber(L, 1);
	if (LuaIsPlayer(L, 2))
		LuaToPlayer(L, 2);
	return 0;
}

static int32
HasGarageAcceptedVehicle(lua_State *L)
{
	lua_pushboolean(L, CGarages::IsDeliveryDone(lua_tonumber(L, 1)));
	return 1;
}

static int32
IsVehicleInGarage(lua_State *L)
{
	int32 garage = lua_tonumber(L, 1);
	cNetPedStates *states = LuaToStates(L, 2);
	if (states == nil)
		return 0;
	CEntity *entity;
	if (gNetGame.IsLocalPlayer(states->m_nPlayer))
		entity = states->m_pEntity;
	else
		entity = ((cNetObjectStates *)states)->m_pNetEntity;
	if (entity == nil) {
		lua_pushboolean(L, false);
		return 1;
	}
	if (CGarages::aGarages[garage].IsEntityEntirelyInside3D(entity, 0.0f))
		lua_pushboolean(L, true);
	else
		lua_pushboolean(L, false);
	return 1;
}

static int32
DoesGarageContainSSVehicle(lua_State *L)
{
	CGarage &garage = CGarages::aGarages[(int32)lua_tonumber(L, 1)];
	if (garage.m_pDelivered)
		lua_pushboolean(L, true);
	else
		lua_pushboolean(L, false);
	return 1;
}

static int32
GetGarageState(lua_State *L)
{
	int32 garage = lua_tonumber(L, 1);
	lua_pushnumber(L, CGarages::aGarages[garage].m_eGarageState);
	return 1;
}

static int32
SetGarageState(lua_State *L)
{
	int32 garage = lua_tonumber(L, 1);
	int32 state = lua_tonumber(L, 2);
	CGarages::aGarages[garage].m_eGarageState = state;
	return 0;
}

static int32
IsSSGarageStateChanging(lua_State *L)
{
	int32 n;
	if (lua_isnumber(L, 1)) {
		CGarage &garage = CGarages::aGarages[(int32)lua_tonumber(L, 1)];
		lua_pushboolean(L, garage.m_bStateChanging);
		n = 1;
	} else
		n = 0;
	return n;
}

extern const luaL_reg gGarageFunctions[] = {
	// 0x4A76D4
	{ "CreateGarage", CreateGarage },
	{ "SetVehicleForGarage", SetVehicleForGarage },
	{ "SetPlayersVehicleForGarage", SetPlayersVehicleForGarage },
	{ "HasGarageAcceptedVehicle", HasGarageAcceptedVehicle },
	{ "IsVehicleInGarage", IsVehicleInGarage },
	{ "DoesGarageContainSSVehicle", DoesGarageContainSSVehicle },
	{ "SetGarageState", SetGarageState },
	{ "GetGarageState", GetGarageState },
	{ "IsSSGarageStateChanging", IsSSGarageStateChanging },
	{ nil, nil },
};
