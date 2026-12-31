// The vehicles, the texts and the messages of the network game (new in VCS, a remainder of the PSP version): the Lua
// functions; see netlua.h
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "tinyxml.h"
#include "netlua.h"
#include "netmessages.h"
#include "net2d.h"
#include "general.h"
#include "hud.h"
#include "modelinfo.h"
#include "palette.h"
#include "ped.h"
#include "vehicle.h"

static cNetMessageType gNetMsgPrintNow("PRINTNOW", 51);

struct tNetPrintMessage : public tNetMessageStart {
	int32 m_time __attribute__((packed)); // 0x4
	int32 m_style __attribute__((packed)); // 0x8
	char m_text[264]; // 0xC, 261 to 276 characters: the frame of PrintNow
	tNetPrintMessage(const char *text, int32 time, int32 style)
		: tNetMessageStart(12 + strlen(text) + 1, gNetMsgPrintNow), m_time(time), m_style(style)
	{
		strcpy(m_text, text);
	}
};

static int32
CreateVehicle(lua_State *L)
{
	int32 model = (int32)luaL_checknumber(L, 1);
	CVector pos = LuaToVector(L, 2, true);
	float heading = lua_tonumber(L, 3);
	cNetVehicleStates *states = CreateNetVehicle(model, pos, heading);
	LuaPushStates(L, states);
	if (lua_isnumber(L, 4)) {
		CRGBA colour1((uint32)lua_tonumber(L, 4));
		states->SetCurrentColour1(colour1);
		if (lua_isnumber(L, 5)) {
			CRGBA colour2((uint32)lua_tonumber(L, 5));
			states->SetCurrentColour2(colour2);
		}
	} else {
		CVehicleModelInfo *info = (CVehicleModelInfo *)CModelInfo::GetModelInfo(model);
		uint8 n = CGeneral::GetRandomNumberInRange(0, info->m_numColours);
		CRGBA colour1, colour2;
		colour1 = info->GetColour1(n);
		colour2 = info->GetColour2(n);
		states->SetCurrentColour1(colour1);
		states->SetCurrentColour2(colour2);
	}
	if (lua_isboolean(L, 6) && lua_toboolean(L, 6)) {
		states->m_pNetEntity->m_nNetFlags |= NETFLAG_FREEZES_WITHOUT_COLLISION;
		((CPhysical *)states->m_pEntity)->m_nNetFlags |= NETFLAG_FREEZES_WITHOUT_COLLISION;
	}
	return 1;
}

static int32
DeleteVehicle(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	lua_tonumber(L, 2);
	if (states) {
		tNetVehicleMessage message(gNetMsgDeleteVehicle, states);
		if (gNetGame.IsLocalPlayer(states->GetPlayerIndex()))
			ProcessDeleteVehicle(message, message.m_player, tNetTime(), true);
		return 0;
	}
	return 0;
}

static int32
VehicleAdd3dMarker(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (states && states->GetEntity()) {
		tNetVehicleMessage message(gNetMsgSet3dMarker, states);
		if (gNetGame.IsLocalPlayer(states->GetPlayerIndex()))
			ProcessSet3dMarker(message, message.m_player, tNetTime(), true);
		lua_pushboolean(L, true);
		return 1;
	}
	lua_pushboolean(L, false);
	return 1;
}

static int32
VehicleRemove3dMarker(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (states && states->GetEntity()) {
		tNetVehicleMessage message(gNetMsgRemove3dMarker, states);
		if (gNetGame.IsLocalPlayer(states->GetPlayerIndex()))
			ProcessRemove3dMarker(message, message.m_player, tNetTime(), true);
		lua_pushboolean(L, true);
		return 1;
	}
	lua_pushboolean(L, false);
	return 1;
}

static int32
VehicleIsDrivenByPlayer(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (states == nil)
		return 0;
	lua_pushboolean(L, ((cNetVehicleState *)states->Get())->IsDrivenByPlayer());
	return 1;
}

static int32
VehicleWasRecentlyDrivenByPlayer(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (states == nil)
		return 0;
	bool b;
	if (((cNetVehicleState *)states->Get())->m_nLastDriver >= 0)
		b = true;
	else
		b = false;
	lua_pushboolean(L, b);
	return 1;
}

static int32
VehiclePosition(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (states) {
		CVector pos = states->m_pNetEntity->GetPosition();
		LuaPushVector(L, pos);
		return 1;
	}
	lua_pushnil(L);
	return 1;
}

static int32
VehicleHealth(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (states) {
		float health = ((cNetVehicleState *)states->Get())->m_fHealth;
		if (((cNetVehicleState *)states->Get())->m_nStatus == STATUS_WRECKED)
			health = 0.0f;
		lua_pushnumber(L, health);
		return 1;
	}
	lua_pushnumber(L, -1.0f);
	return 1;
}

static int32
VehicleSetHealth(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	float health = lua_tonumber(L, 2);
	if (states) {
		if (((cNetVehicleState *)states->Get())->m_fHealth <= 0.0f)
			return 0;
		tNetVehicleHealthMessage message(states, health);
		if (gNetGame.IsLocalPlayer(states->GetPlayerIndex()))
			ProcessSetVehicleHealth(message, message.m_player, tNetTime(), true);
	}
	return 0;
}

static int32
VehicleSetPosition(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	CVector pos = LuaToVector(L, 2, true);
	if (states) {
		tNetVehiclePositionMessage message(states, pos);
		if (gNetGame.IsLocalPlayer(states->GetPlayerIndex()))
			ProcessSetVehiclePosition(message, message.m_player, tNetTime(), true);
		return 0;
	}
	return 0;
}

static int32
BlowupVehicle(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	lua_isnumber(L, 2);
	int32 player = (int32)lua_tonumber(L, 2);
	if (states) {
		tNetVehicleValueMessage message(gNetMsgBlowUpVehicle, states);
		message.m_value = player;
		if (gNetGame.IsLocalPlayer(states->GetPlayerIndex()))
			ProcessBlowUpVehicle(message, message.m_player, tNetTime(), true);
		return 0;
	}
	return 0;
}

static int32
VehicleGetDriverTeam(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (states == nil)
		return 0;
	int8 team = ((cNetVehicleState *)states->Get())->m_nDriver;
	if (team == -1 && ((cNetVehicleState *)states->Get())->m_nLastDriver >= 0) {
		states->Get();
		team = 0;
	}
	lua_pushnumber(L, team);
	return 1;
}

static int32
VehicleGetDriverName(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (states == nil)
		return 0;
	if (((cNetVehicleState *)states->Get())->m_nDriver != -1)
		lua_pushstring(L, nil);
	else
		lua_pushstring(L, "^T^MPEMPTY");
	return 1;
}

static int32
VehicleGetDriverPlayerId(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (states == nil)
		return 0;
	if (((cNetVehicleState *)states->Get())->HasDriver())
		lua_pushnumber(L, states->GetPlayerIndex());
	else
		lua_pushnumber(L, -1.0f);
	return 1;
}

static int32
VehicleGetDriverPlayerColour(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (states) {
		if (((cNetVehicleState *)states->Get())->HasDriver()) {
			LuaPushColour(L, CRGBA((uint32)0));
		} else
			lua_pushnumber(L, -1.0f);
		return 1;
	}
	lua_pushnumber(L, -1.0f);
	return 1;
}

static int32
VehicleForceOutPeds(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (states) {
		if (gNetGame.IsLocalPlayer(states->GetPlayerIndex())) {
			CVehicle *vehicle = (CVehicle *)states->GetEntity();
			if (vehicle->pDriver)
				vehicle->pDriver->SetExitCar(vehicle, 0);
			for (int32 i = 0; i < vehicle->m_nNumMaxPassengers; i++)
				if (vehicle->GetPassenger(i))
					vehicle->GetPassenger(i)->SetExitCar(vehicle, 0);
		} else
			tNetVehicleMessage message(gNetMsgForcePedFromVehicle, states);
	}
	return 0;
}

static int32
VehicleSetEmergencyStop(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (lua_isboolean(L, 2) && states) {
		tNetVehicleValueMessage message(gNetMsgSetVehicleEmergencyBrakeState, states);
		message.m_value = lua_toboolean(L, 2) != 0;
		if (gNetGame.IsLocalPlayer(states->GetPlayerIndex()))
			ProcessSetVehicleEmergencyBrakeState(message, message.m_player, tNetTime(), true);
		return 0;
	}
	return 0;
}

static int32
VehicleSetCarDoorLocks(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (lua_isnumber(L, -1) && states) {
		tNetVehicleValueMessage message(gNetMsgSetCarLockedState, states);
		message.m_value = (int32)lua_tonumber(L, -1);
		if (gNetGame.IsLocalPlayer(states->GetPlayerIndex()))
			ProcessSetCarLockedState(message, message.m_player, tNetTime(), true);
		return 0;
	}
	return 0;
}

static int32
VehicleSetTyresNoBurst(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (lua_isboolean(L, -1) && states) {
		tNetVehicleValueMessage message(gNetMsgSetTyresNoBurst, states);
		message.m_value = lua_toboolean(L, -1) != 0;
		if (gNetGame.IsLocalPlayer(states->GetPlayerIndex()))
			ProcessSetTyresNoBurst(message, message.m_player, tNetTime(), true);
		return 0;
	}
	return 0;
}

static int32
VehicleSetColours(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (lua_isnumber(L, 2)) {
		if (lua_isnumber(L, 3) && states && gNetGame.IsLocalPlayer(states->GetPlayerIndex())) {
			CRGBA colour1((uint32)lua_tonumber(L, 2));
			CRGBA colour2((uint32)lua_tonumber(L, 3));
			states->SetCurrentColour1(colour1);
			states->SetCurrentColour2(colour2);
		}
		return 0;
	}
	return 0;
}

static int32
GetVehicleColour(lua_State *L)
{
	int32 n = (int32)lua_tonumber(L, 1);
	CRGBA colour = cColourPalette::Instance()->GetColour(n + 128);
	lua_pushnumber(L, (uint32)((colour.r << 24) + (colour.g << 16) + (colour.b << 8) + colour.a));
	return 1;
}

static int32
VehicleRepair(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (states) {
		tNetVehicleMessage message(gNetMsgRepairCar, states);
		int32 local = gNetGame.GetLocalPlayer()->GetNumber();
		if (states->GetPlayerIndex() == local)
			SendNetVehicleMessage(message, message.m_player, tNetTime(), true);
	}
	return 0;
}

static int32
IsVehicleWrecked(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (states) {
		if (((cNetVehicleState *)states->Get())->IsWrecked() || ((cNetVehicleState *)states->Get())->IsDrowning()) {
			lua_pushboolean(L, true);
		} else {
			lua_pushboolean(L, false);
		}
		return 1;
	}
	lua_pushboolean(L, true);
	return 1;
}

static int32
VehicleGetLastDamageAmount(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (states == nil) {
		lua_pushnumber(L, -1.0f);
		return 1;
	}
	lua_pushnumber(L, ((cNetVehicleState *)states->Get())->m_fLastDamage);
	return 1;
}

static int32
VehicleGetLastDamagePlayerID(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (states == nil)
		lua_pushnumber(L, -1.0f);
	else
		lua_pushnumber(L, ((cNetVehicleState *)states->Get())->m_nLastDamagePlayer);
	return 1;
}

static int32
VehicleClearLastDamagePlayerID(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (states && states->GetEntity())
		((CVehicle *)states->GetEntity())->m_nLastDamagePlayer = -1;
	return 0;
}

static int32
VehicleAdjustSpeed(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	float factor = lua_tonumber(L, 2);
	if (states && states->GetEntity()) {
		CPhysical *vehicle = (CPhysical *)states->GetEntity();
		vehicle->SetMoveSpeed(factor * vehicle->GetMoveSpeed());
	}
	return 0;
}

static int32
LimitTankSpeed(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	lua_tonumber(L, 2);
	if (states && states->GetEntity()) {
		CPhysical *vehicle = (CPhysical *)states->GetEntity();
		if (vehicle->GetMoveSpeed().MagnitudeSqr() <= 0.35f)
			vehicle->SetMoveSpeed(0.925f * vehicle->GetMoveSpeed());
	}
	return 0;
}

static int32
LimitVehicleSpeed(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	float limit = lua_tonumber(L, 2);
	float factor = lua_tonumber(L, 3);
	if (states && states->GetEntity()) {
		CPhysical *vehicle = (CPhysical *)states->GetEntity();
		if (vehicle->GetMoveSpeed().MagnitudeSqr() <= limit)
			vehicle->SetMoveSpeed(factor * vehicle->GetMoveSpeed());
	}
	return 0;
}

static int32
VehicleGetModelId(lua_State *L)
{
	cNetVehicleStates *states = (cNetVehicleStates *)LuaToStates(L, 1);
	if (states) {
		CEntity *entity = gNetGame.IsLocalPlayer(states->GetPlayerIndex()) ? states->GetEntity() : states->m_pNetEntity;
		lua_pushnumber(L, (uint32)entity->GetModelIndex());
		return 1;
	}
	lua_pushnumber(L, 0.0f);
	return 1;
}

static int32
IsModelIdHeli(lua_State *L)
{
	if (!lua_isnumber(L, 1)) {
		lua_pushboolean(L, false);
	} else {
		int32 id = (int32)lua_tonumber(L, 1);
		if (((CVehicleModelInfo *)CModelInfo::GetModelInfo(id))->GetVehicleType() == VEHICLE_TYPE_HELI) {
			lua_pushboolean(L, true);
		} else {
			lua_pushboolean(L, false);
		}
		return 1;
	}
	return 1;
}

static const luaL_reg gVehicleFunctions[] = {
	// 0x4C9380
	{ "CreateVehicle", CreateVehicle },
	{ "VehicleAdd3dMarker", VehicleAdd3dMarker },
	{ "VehicleRemove3dMarker", VehicleRemove3dMarker },
	{ "VehiclePosition", VehiclePosition },
	{ "VehicleHealth", VehicleHealth },
	{ "VehicleSetHealth", VehicleSetHealth },
	{ "VehicleSetPosition", VehicleSetPosition },
	{ "BlowupVehicle", BlowupVehicle },
	{ "VehicleGetDriverTeam", VehicleGetDriverTeam },
	{ "VehicleGetDriverName", VehicleGetDriverName },
	{ "VehicleIsDrivenByPlayer", VehicleIsDrivenByPlayer },
	{ "VehicleWasRecentlyDrivenByPlayer", VehicleWasRecentlyDrivenByPlayer },
	{ "VehicleForceOutPeds", VehicleForceOutPeds },
	{ "VehicleSetEmergencyStop", VehicleSetEmergencyStop },
	{ "VehicleSetCarDoorLocks", VehicleSetCarDoorLocks },
	{ "VehicleSetTyresNoBurst", VehicleSetTyresNoBurst },
	{ "VehicleSetColours", VehicleSetColours },
	{ "GetVehicleColour", GetVehicleColour },
	{ "VehicleRepair", VehicleRepair },
	{ "DeleteVehicle", DeleteVehicle },
	{ "IsVehicleWrecked", IsVehicleWrecked },
	{ "VehicleGetDriverPlayerId", VehicleGetDriverPlayerId },
	{ "VehicleGetDriverPlayerColour", VehicleGetDriverPlayerColour },
	{ "VehicleGetLastDamageAmount", VehicleGetLastDamageAmount },
	{ "VehicleGetLastDamagePlayerID", VehicleGetLastDamagePlayerID },
	{ "VehicleClearLastDamagePlayerID", VehicleClearLastDamagePlayerID },
	{ "VehicleAdjustSpeed", VehicleAdjustSpeed },
	{ "LimitTankSpeed", LimitTankSpeed },
	{ "LimitVehicleSpeed", LimitVehicleSpeed },
	{ "VehicleGetModelId", VehicleGetModelId },
	{ "IsModelIdHeli", IsModelIdHeli },
	{ nil, nil },
};

static int32
PrintNow(lua_State *L)
{
	luaL_checknumber(L, 1);
	const char *text = luaL_checkstring(L, 2);
	int32 time = (int32)luaL_checknumber(L, 3);
	int32 style = (int32)luaL_checknumber(L, 4);
	tNetPrintMessage message(text, time, style);
	return 0;
}

// nothing finds the text any more
//! MAYBE: inlined, only the test of the number is left of it; name ours
static inline cNetTextSpriteStates *
FindTextSprite(int32)
{
	return nil;
}

static cNetTextSpriteStates *
LuaToTextSprite(lua_State *L, int32)
{
	int32 *number = (int32 *)luaL_checkudata(L, 1, "textsprite");
	if (number && *number != -1)
		return FindTextSprite(*number);
	return nil;
}

static void
LuaPushTextSprite(lua_State *L, cNetTextSpriteStates *states)
{
	*(int32 *)lua_newuserdata(L, sizeof(int32)) = states->GetNumber();
	luaL_getmetatable(L, "textsprite");
	lua_setmetatable(L, -2);
}

static int32
TextSprite(lua_State *L)
{
	int32 group = (int32)lua_tonumber(L, 1);
	float x = lua_tonumber(L, 2);
	float y = lua_tonumber(L, 3);
	LuaPushTextSprite(L, new cNetTextSpriteStates(group, (int32)lua_tonumber(L, 4), x, y));
	return 1;
}

static int32
Pos(lua_State *L)
{
	cNetTextSpriteStates *states = LuaToTextSprite(L, 1);
	if (states == nil)
		return 0;
	if (lua_gettop(L) < 2) {
		lua_pushnumber(L, states->GetTarget().x);
		lua_pushnumber(L, states->GetTarget().y);
		return 2;
	}
	float x = luaL_checknumber(L, 2);
	float y = luaL_checknumber(L, 3);
	states->MoveTo(x, y, lua_tonumber(L, 4));
	return 0;
}

static int32
Text(lua_State *L)
{
	cNetTextSpriteStates *states = LuaToTextSprite(L, 1);
	if (states == nil)
		return 0;
	if (lua_gettop(L) >= 2) {
		states->SetText(luaL_checkstring(L, 2));
	} else {
		lua_pushstring(L, states->GetText().begin());
		return 1;
	}
	return 0;
}

static int32
Scale(lua_State *L)
{
	cNetTextSpriteStates *states = LuaToTextSprite(L, 1);
	if (states == nil)
		return 0;
	if (lua_gettop(L) < 2) {
		lua_pushnumber(L, states->GetScale().x);
		lua_pushnumber(L, states->GetScale().y);
		return 2;
	}
	float x = lua_tonumber(L, 2);
	float y = lua_tonumber(L, 3);
	states->SetScale(x, y == 0.0f ? x : y);
	return 0;
}

static int32
Colour(lua_State *L)
{
	cNetTextSpriteStates *states = LuaToTextSprite(L, 1);
	if (states == nil)
		return 0;
	if (lua_gettop(L) < 2) {
		const CRGBA &colour = states->GetColour();
		lua_pushnumber(L, (uint32)((colour.r << 24) + (colour.g << 16) + (colour.b << 8) + colour.a));
		return 1;
	}
	if (lua_gettop(L) < 3) {
		states->SetColour(CRGBA((uint32)((LuaToColour(L, 2) << 8) + 255)));
	} else {
		CRGBA colour;
		colour.r = (int32)luaL_checknumber(L, 2);
		colour.g = (int32)luaL_checknumber(L, 3);
		colour.b = (int32)luaL_checknumber(L, 4);
		colour.a = (int32)luaL_checknumber(L, 5);
		states->SetColour(colour);
	}
	return 0;
}

static int32
WrapX(lua_State *L)
{
	cNetTextSpriteStates *states = LuaToTextSprite(L, 1);
	if (states == nil)
		return 0;
	if (lua_gettop(L) < 2) {
		lua_pushnumber(L, states->GetWrapX());
		return 1;
	}
	states->SetWrapX((int32)luaL_checknumber(L, 2));
	return 0;
}

static int32
Style(lua_State *L)
{
	cNetTextSpriteStates *states = LuaToTextSprite(L, 1);
	if (states == nil)
		return 0;
	if (lua_gettop(L) < 2) {
		lua_pushnumber(L, states->GetStyle());
		return 1;
	}
	states->SetStyle((int32)luaL_checknumber(L, 2));
	return 0;
}

static int32
Align(lua_State *L)
{
	cNetTextSpriteStates *states = LuaToTextSprite(L, 1);
	if (states == nil)
		return 0;
	if (lua_gettop(L) < 2) {
		lua_pushnumber(L, states->GetAlign());
		return 1;
	}
	states->SetAlign((int32)luaL_checknumber(L, 2));
	return 0;
}

static int32
Remove(lua_State *L)
{
	int32 *number = (int32 *)luaL_checkudata(L, 1, "textsprite");
	if (number && *number != -1)
		*number = -1;
	return 0;
}

static int32
ClearMessages(lua_State *L)
{
	CHud::Instance()->ClearBigMessagesExcept(-1, -1);
	return 0;
}

static int32
Order(lua_State *L)
{
	cNetTextSpriteStates *states = LuaToTextSprite(L, 1);
	if (states == nil)
		return 0;
	if (lua_gettop(L) < 2) {
		lua_pushnumber(L, states->GetOrder());
		return 1;
	}
	states->SetOrder(luaL_checknumber(L, 2));
	return 0;
}

static int32
Flash(lua_State *L)
{
	cNetTextSpriteStates *states = LuaToTextSprite(L, 1);
	if (states == nil)
		return 0;
	if (lua_gettop(L) < 2) {
		lua_pushnumber(L, states->GetFlash());
		return 1;
	}
	states->SetFlash((int32)luaL_checknumber(L, 2));
	return 0;
}

extern const luaL_reg gTextSpriteMethods[] = {
	// 0x4C9530
	{ "Flash", Flash },
	{ "Order", Order },
	{ "Scale", Scale },
	{ "Style", Style },
	{ "Colour", Colour },
	{ "WrapX", WrapX },
	{ "Align", Align },
	{ "Text", Text },
	{ "Pos", Pos },
	{ "Remove", Remove },
	{ "__gc", Remove },
	{ nil, nil },
};

static const luaL_reg gTextFunctions[] = {
	// 0x4C95C0
	{ "PrintNow", PrintNow },
	{ "TextSprite", TextSprite },
	{ "ClearMessages", ClearMessages },
	{ nil, nil },
};
