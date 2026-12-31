// The players of the network game (new in VCS, a remainder of the PSP version): three messages and the Lua functions;
// see netlua.h. Most of what concerned the other players is gone: the functions only read their parameters
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "tinyxml.h"
#include "netlua.h"
#include "netmessages.h"
#include "netplayers.h"
#include "camera.h"
#include "colstore.h"
#include "dmaudio.h"
#include "gamelogic.h"
#include "pad.h"
#include "ped.h"
#include "script.h"
#include "timer.h"
#include "vehicle.h"
#include "world.h"

static cNetMessageType gNetMsgPlayerControl("PLAYERCONTROL", 41);
static cNetMessageType gNetMsgSetPosition("SETPOSITION", 42);
static cNetMessageType gNetMsgSetHeading("SETHEADING", 43);

struct tNetPlayerControlMessage : public tNetMessageStart { // size 6
	uint16 m_bControl : 1; // 0x4
	uint16 m_bCarOnly : 1;
	tNetPlayerControlMessage(bool control, bool carOnly)
		: tNetMessageStart(sizeof(tNetPlayerControlMessage), gNetMsgPlayerControl), m_bControl(control),
		  m_bCarOnly(carOnly)
	{
	}
};
struct tNetPositionMessage : public tNetMessageStart { // size 0x10
	tNetVector m_pos; // 0x4
	tNetPositionMessage(const tNetVector &pos)
		: tNetMessageStart(sizeof(tNetPositionMessage), gNetMsgSetPosition), m_pos(pos)
	{
	}
};
struct tNetHeadingMessage : public tNetMessageStart { // size 8
	float m_heading __attribute__((packed)); // 0x4, in degrees
	tNetHeadingMessage(float heading)
		: tNetMessageStart(sizeof(tNetHeadingMessage), gNetMsgSetHeading), m_heading(heading)
	{
	}
};

bool
LuaIsPlayer(lua_State *L, int32 idx)
{
	return luaL_checkudata(L, idx, "PlayerId") != nil;
}

int32
LuaToPlayer(lua_State *L, int32 idx)
{
	int32 *id = (int32 *)luaL_checkudata(L, idx, "PlayerId");
	return id ? *id : -1;
}

int32
LuaCheckPlayer(lua_State *L, int32 idx)
{
	int32 id = LuaToPlayer(L, idx);
	if (id < 0)
		return luaL_argerror(L, idx, "Lua PlayerId expected");
	return id;
}

void
LuaPushPlayer(lua_State *L, int32 player)
{
	lua_gettop(L);
	luaL_getmetatable(L, "PlayerId");
	lua_rawgeti(L, -1, player);
	if (lua_isnil(L, -1)) {
		lua_pop(L, 1);
		*(int32 *)lua_newuserdata(L, sizeof(int32)) = player;
		lua_pushvalue(L, -2);
		lua_setmetatable(L, -2);
		lua_pushvalue(L, -1);
		lua_rawseti(L, -3, player);
	}
	lua_remove(L, -2);
	lua_gettop(L);
}

static int32
ToString(lua_State *L)
{
	lua_getglobal(L, "tostring");
	lua_pushnumber(L, LuaToPlayer(L, 1));
	lua_call(L, 1, 1);
	return 1;
}

static int32
GameColour(lua_State *L)
{
	lua_tonumber(L, 1);
	CRGBA colour;
	colour.r = 0;
	colour.g = 0;
	colour.b = 0;
	colour.a = 0;
	lua_pushnumber(L, 0.0f);
	return 1;
}

static int32
Colour(lua_State *L)
{
	LuaCheckPlayer(L, 1);
	CRGBA colour;
	colour.r = 0;
	colour.g = 0;
	colour.b = 0;
	colour.a = 0;
	lua_pushnumber(L, 0.0f);
	return 1;
}

static int32
ColourWithAlpha(lua_State *L)
{
	LuaCheckPlayer(L, 1);
	CRGBA colour;
	colour.r = 0;
	colour.g = 0;
	colour.b = 0;
	colour.a = 0;
	lua_pushnumber(L, 0.0f);
	return 1;
}

static int32
TeamColour(lua_State *L)
{
	LuaCheckPlayer(L, 1);
	CRGBA colour;
	colour.r = 0;
	colour.g = 0;
	colour.b = 0;
	colour.a = 0;
	lua_pushnumber(L, 0.0f);
	return 1;
}

static int32
IsAreaClearOfPlayers(lua_State *L)
{
	CVector pos = LuaToVector(L, 1, true);
	//! GUESS: unused, inferred from the size of the frame
	CVector unused, unused2;
	for (int32 i = 0; i < gNetGame.GetLocalPlayer()->GetNumPlayers(); i++) {}
	lua_pushboolean(L, true);
	return 1;
}

static int32
Locate(lua_State *L, bool (*condition)(cNetPedStates *states))
{
	int32 n = lua_gettop(L);
	CVector pos = LuaToVector(L, 1, true);
	CVector size(2.5f, 2.5f, 2.5f);
	if (n >= 2)
		size = LuaToScale(L, 2);
	CVector a, b;
	for (int32 i = 0; i < gNetGame.GetLocalPlayer()->GetNumPlayers(); i++) {}
	return 0;
}

static int32
LocatePlayer(lua_State *L)
{
	return Locate(L, nil);
}

// nothing finds the vehicle any more
inline cNetVehicleStates *
FindVehicle(int32 number)
{
	//! GUESS: some condition stood here, the compiler dropped it late; which one is not known
	if (gNetGame.m_nIsOnline)
		return nil;
	return nil;
}

static bool
IsInVehicle(cNetPedStates *states)
{
	if (states == nil)
		return false;
	cNetPedState *state = (cNetPedState *)states->Get();
	cNetVehicleStates *vehicle;
	if (state->m_nVehicle == 0xFFFF)
		vehicle = nil;
	else
		vehicle = FindVehicle(state->m_nVehicle);
	return vehicle != nil;
}

static bool
IsOnFoot(cNetPedStates *states)
{
	if (states == nil)
		return false;
	cNetPedState *state = (cNetPedState *)states->Get();
	cNetVehicleStates *vehicle;
	if (state->m_nVehicle == 0xFFFF)
		vehicle = nil;
	else
		vehicle = FindVehicle(state->m_nVehicle);
	return vehicle == nil;
}

static int32
LocatePlayerInCar(lua_State *L)
{
	return Locate(L, IsInVehicle);
}

static int32
LocatePlayerOnFoot(lua_State *L)
{
	return Locate(L, IsOnFoot);
}

static int32
Position(lua_State *L)
{
	return LuaGetPosition(L);
}

static int32
PlayerForwardVec(lua_State *L)
{
	if (LuaToStates(L, 1) == nil)
		return 0;
	CPlayerPed *ped = FindPlayerPed();
	float x, y;
	if (ped->InVehicle() && ped->m_pMyVehicle) {
		x = ped->m_pMyVehicle->GetForward().x;
		y = ped->m_pMyVehicle->GetForward().y;
	} else {
		x = ped->GetForward().x;
		y = ped->GetForward().y;
	}
	float length = Sqrt(SQR(x) + SQR(y));
	CVector result;
	result.x = x / length;
	result.y = y / length;
	LuaPushVector(L, result);
	return 1;
}

static int32
PlayerRightVec(lua_State *L)
{
	if (LuaToStates(L, 1) == nil)
		return 0;
	CPlayerPed *ped = FindPlayerPed();
	float x, y;
	if (ped->InVehicle() && ped->m_pMyVehicle) {
		x = ped->m_pMyVehicle->GetRight().x;
		y = ped->m_pMyVehicle->GetRight().y;
	} else {
		x = ped->GetRight().x;
		y = ped->GetRight().y;
	}
	float length = Sqrt(SQR(x) + SQR(y));
	CVector result;
	result.x = x / length;
	result.y = y / length;
	LuaPushVector(L, result);
	return 1;
}

static int32
IsPlayerPressingHorn(lua_State *L)
{
	if (LuaIsPlayer(L, 1))
		LuaToPlayer(L, 1);
	return 0;
}

static int32
SetRadarBlipShortRange(lua_State *L)
{
	if (LuaIsPlayer(L, 1)) {
		LuaToPlayer(L, 1);
		if (lua_isboolean(L, 2))
			return 0;
		return 0;
	}
	return 0;
}

static int32
SetRadarBlipIcon(lua_State *L)
{
	if (LuaIsPlayer(L, 1)) {
		LuaToPlayer(L, 1);
		if (lua_gettop(L) >= 2)
			lua_tonumber(L, 2);
		return 0;
	}
	return 0;
}

static int32
IsPlayerPressingExit(lua_State *L)
{
	if (LuaIsPlayer(L, 1))
		LuaToPlayer(L, 1);
	return 0;
}

static int32
Car(lua_State *L)
{
	//! GUESS: unused, inferred from the size of the frame
	CVector unused;
	if (LuaIsPlayer(L, 1))
		LuaToPlayer(L, 1);
	return 0;
}

static int32
Player(lua_State *L)
{
	if (LuaIsPlayer(L, 1))
		return 1;
	if (lua_isnumber(L, 1))
		LuaPushPlayer(L, (int32)lua_tonumber(L, 1));
	else
		LuaPushPlayer(L, gNetGame.GetLocalPlayer()->GetNumber());
	return 1;
}

static int32
AllPlayers(lua_State *L)
{
	lua_newtable(L);
	for (int32 i = 0; i < gNetGame.GetLocalPlayer()->GetNumPlayers(); i++) {}
	return 1;
}

static int32
AllPlayersExceptMe(lua_State *L)
{
	lua_newtable(L);
	for (int32 i = 0; i < gNetGame.GetLocalPlayer()->GetNumPlayers(); i++) {}
	return 1;
}

static int32
TeamPlayers(lua_State *L)
{
	if (!lua_isnumber(L, 1))
		return 0;
	lua_tonumber(L, 1);
	lua_newtable(L);
	for (int32 i = 0; i < gNetGame.GetLocalPlayer()->GetNumPlayers(); i++) {}
	return 1;
}

static int32
Name(lua_State *L)
{
	if (lua_isstring(L, 1)) {
		lua_tostring(L, 1);
		return 0;
	}
	if (LuaIsPlayer(L, 1))
		LuaToPlayer(L, 1);
	lua_pushstring(L, "");
	return 1;
}

static int32
PlayerNum(lua_State *L)
{
	int32 id = gNetGame.GetLocalPlayer()->GetNumber();
	if (LuaIsPlayer(L, 1))
		id = LuaToPlayer(L, 1);
	lua_pushnumber(L, id);
	return 1;
}

static int32
TeamName(lua_State *L)
{
	if (LuaIsPlayer(L, 1))
		LuaToPlayer(L, 1);
	lua_pushstring(L, nil);
	return 1;
}

static int32
TeamId(lua_State *L)
{
	if (LuaIsPlayer(L, 1))
		LuaToPlayer(L, 1);
	lua_pushnumber(L, 0.0f);
	return 1;
}

static int32
TeamPeerGroup(lua_State *L)
{
	if (LuaIsPlayer(L, 1))
		LuaToPlayer(L, 1);
	lua_pushnumber(L, (int8)cNetOtherPlayers::Instance()->m_nPeerGroup);
	return 1;
}

//! MAYBE: a function of ours
static inline float
GetAverage(const cNetOtherPlayer *player)
{
	const cNetOtherPlayer::tLatency &latency = player->m_latency;
	uint32 count = player->m_latency.m_count;
	if (count == 0)
		return 0.0f;
	return latency.m_sum / count;
}

static int32
Latency(lua_State *L)
{
	int32 id = LuaCheckPlayer(L, 1);
	lua_pushnumber(L, floorf(GetAverage(cNetOtherPlayers::Instance()->Get(id)) * 1000.0f + 0.5f));
	return 1;
}

static int32
IsConnected(lua_State *L)
{
	LuaCheckPlayer(L, 1);
	lua_pushboolean(L, false);
	return 1;
}

static int32
CreatePlayer(lua_State *L)
{
	luaL_checknumber(L, 1);
	luaL_checknumber(L, 2);
	if (lua_gettop(L) >= 3)
		luaL_checknumber(L, 3);
	return 0;
}

static int32
IsPlayerCreationQueued(lua_State *L)
{
	lua_pushboolean(L, gNetGame.m_bPlayerCreationQueued);
	return 0;
}

static int32
IsLocalPlayerEnteringAVehicle(lua_State *L)
{
	CPlayerPed *ped = FindPlayerPed();
	if (ped->m_nPedState == PED_CARJACK || ped->m_nPedState == PED_ENTER_CAR)
		lua_pushboolean(L, true);
	else
		lua_pushboolean(L, false);
	return 1;
}

static int32
WarpPlayerIntoCar(lua_State *L)
{
	//! GUESS: unused, inferred from the size of the frame
	CVector unused, unused2;
	luaL_checknumber(L, 1);
	FindPlayerPed();
	if (LuaToStates(L, 2)) {
		lua_pushboolean(L, false);
		return 1;
	}
	lua_pushboolean(L, false);
	return 1;
}

static int32
PlayerId(lua_State *L)
{
	uint32 id = gNetGame.GetLocalPlayer()->GetNumber();
	lua_pushnumber(L, id);
	return 1;
}

static int32
ActivatePlayers(lua_State *L)
{
	CPlayerPed::ReactivatePlayerPed(0);
	return 0;
}

static int32
PlayerControl(lua_State *L)
{
	luaL_checknumber(L, 1);
	tNetPlayerControlMessage message(lua_toboolean(L, 2) != 0, false);
	//! GUESS: unused, inferred from the size of the frame
	CVector unused;
	return 0;
}

static int32
PlayerCarControl(lua_State *L)
{
	luaL_checknumber(L, 1);
	tNetPlayerControlMessage message(lua_toboolean(L, 2) != 0, false);
	//! GUESS: unused, inferred from the size of the frame
	CVector unused;
	return 0;
}

static int32
ToggleLocalPlayerControls(lua_State *L)
{
	if (lua_toboolean(L, 1))
		CPad::GetPad(0)->DisablePlayerControls &= ~PLAYERCONTROL_PLAYERINFO;
	else
		CPad::GetPad(0)->DisablePlayerControls |= PLAYERCONTROL_PLAYERINFO;
	return 0;
}

static int32
SetMultiplayerMissionCash(lua_State *L)
{
	CWorld::Players[CWorld::PlayerInFocus].m_nMultiplayerMissionCash = (int32)lua_tonumber(L, 1);
	return 0;
}

static void
ProcessSetPosition(const tNetPositionMessage &message, int32 player, const tNetTime &time, bool b)
{
	CPlayerPed *ped = FindPlayerPed();
	CVector pos = message.m_pos;
	pos.z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z, nil) + 1.0f;
	if (ped->InVehicle() && ped->m_pMyVehicle)
		ped->m_pMyVehicle->GetMatrix().SetTranslateOnly(pos);
	else
		ped->Teleport(pos);
}

static void
ProcessSetHeading(const tNetHeadingMessage &message, int32 player, const tNetTime &time, bool b)
{
	CPlayerPed *ped = FindPlayerPed();
	if (ped->InVehicle() && ped->m_pMyVehicle) {
		ped->m_pMyVehicle->SetHeading(DEGTORAD(message.m_heading));
	} else {
		ped->m_fRotationDest = ped->m_fRotationCur = DEGTORAD(message.m_heading);
		ped->SetHeading(DEGTORAD(message.m_heading));
	}
}

static int32
SetPosition(lua_State *L)
{
	int32 id = LuaToPlayer(L, 1);
	CVector pos = LuaToVector(L, 2, true);
	tNetPositionMessage message(pos);
	if (id == -1 || gNetGame.IsLocalPlayer(id))
		ProcessSetPosition(message, 0, tNetTime(), false);
	return 0;
}

static int32
SetHeading(lua_State *L)
{
	int32 id = LuaToPlayer(L, 1);
	tNetHeadingMessage message(lua_tonumber(L, 2));
	if (id == -1 || gNetGame.IsLocalPlayer(id))
		ProcessSetHeading(message, 0, tNetTime(), false);
	return 0;
}

static int32
StartDown(lua_State *L)
{
	int32 id = LuaToPlayer(L, 1);
	if (id == -1 || gNetGame.IsLocalPlayer(id)) {
		lua_pushboolean(L, CPad::GetPad(0)->NewState.Start);
		return 1;
	}
	return 0;
}

static int32
LeftDown(lua_State *L)
{
	int32 id = LuaToPlayer(L, 1);
	if (id == -1 || gNetGame.IsLocalPlayer(id)) {
		bool down = false;
		if (CPad::GetPad(0)->GetDPadLeft() || CPad::GetPad(0)->GetAnalogueLeftRight() < 0)
			down = true;
		lua_pushboolean(L, down);
		return 1;
	}
	return 0;
}

static int32
RightDown(lua_State *L)
{
	int32 id = LuaToPlayer(L, 1);
	if (id == -1 || gNetGame.IsLocalPlayer(id)) {
		bool down = false;
		if (CPad::GetPad(0)->GetDPadRight() || CPad::GetPad(0)->GetAnalogueLeftRight() > 0)
			down = true;
		lua_pushboolean(L, down);
		return 1;
	}
	return 0;
}

static int32
UpDown(lua_State *L)
{
	int32 id = LuaToPlayer(L, 1);
	if (id == -1 || gNetGame.IsLocalPlayer(id)) {
		bool down = false;
		if (CPad::GetPad(0)->GetDPadUp() || CPad::GetPad(0)->GetAnalogueUpDown() < 0)
			down = true;
		lua_pushboolean(L, down);
		return 1;
	}
	return 0;
}

static int32
DownDown(lua_State *L)
{
	int32 id = LuaToPlayer(L, 1);
	if (id == -1 || gNetGame.IsLocalPlayer(id)) {
		bool down = false;
		if (CPad::GetPad(0)->GetDPadDown() || CPad::GetPad(0)->GetAnalogueUpDown() > 0)
			down = true;
		lua_pushboolean(L, down);
		return 1;
	}
	return 0;
}

static int32
CrossDown(lua_State *L)
{
	int32 id = LuaToPlayer(L, 1);
	if (id == -1 || gNetGame.IsLocalPlayer(id)) {
		lua_pushboolean(L, CPad::GetPad(0)->NewState.Cross);
		return 1;
	}
	return 0;
}

static int32
CircleDown(lua_State *L)
{
	int32 id = LuaToPlayer(L, 1);
	if (id == -1 || gNetGame.IsLocalPlayer(id)) {
		lua_pushboolean(L, CPad::GetPad(0)->NewState.Circle);
		return 1;
	}
	return 0;
}

static int32
TriangleDown(lua_State *L)
{
	int32 id = LuaToPlayer(L, 1);
	if (id == -1 || gNetGame.IsLocalPlayer(id)) {
		lua_pushboolean(L, CPad::GetPad(0)->NewState.Triangle);
		return 1;
	}
	return 0;
}

static int32
HasFlagBall(lua_State *L)
{
	LuaToPlayer(L, 1);
	lua_pushboolean(L, FindPlayerPed()->HasBonus20());
	return 1;
}

static int32
DropFlagBall(lua_State *L)
{
	LuaToPlayer(L, 1);
	FindPlayerPed()->unk_23adb8();
	return 0;
}

static int32
GiveFlagBall(lua_State *L)
{
	LuaToPlayer(L, 1);
	FindPlayerPed()->unk_23adb0();
	return 0;
}

static int32
DisablePlayer(lua_State *L)
{
	bool disable = lua_toboolean(L, 1) != 0;
	CPad::GetPad(0)->DisablePlayerControls = disable;
	return 1;
}

static int32
PlayerHealth(lua_State *L)
{
	//! GUESS: unused, inferred from the size of the frame
	CVector unused;
	if (LuaIsPlayer(L, 1))
		LuaToPlayer(L, 1);
	lua_pushnumber(L, 0.0f);
	return 1;
}

static int32
SetHealth(lua_State *L)
{
	if (LuaIsPlayer(L, 1)) {
		LuaToPlayer(L, 1);
		FindPlayerPed()->m_fHealth = lua_tonumber(L, 2);
	}
	return 0;
}

static int32
IsPlaying(lua_State *L)
{
	//! GUESS: unused, inferred from the size of the frame
	CVector unused;
	int32 id = LuaToPlayer(L, 1);
	if (id == -1 || gNetGame.IsLocalPlayer(id)) {
		lua_pushboolean(L, CWorld::Players[CWorld::PlayerInFocus].m_WBState == WBSTATE_PLAYING);
		return 1;
	}
	return 0;
}

static int32
IsPlayerDead(lua_State *L)
{
	//! GUESS: unused, inferred from the size of the frame
	CVector unused;
	if (LuaIsPlayer(L, 1)) {
		LuaToPlayer(L, 1);
		return 0;
	}
	return 0;
}

// the buttons that are held down, one bit for each
//! MAYBE: a function of ours
static inline int32
With(int32 buttons, int16 pressed, int32 bit)
{
	return pressed ? buttons + bit : buttons;
}

static int32
GetButtons()
{
	int32 buttons = 0;
	buttons = With(buttons, CPad::GetPad(0)->NewState.Circle, 1);
	buttons = With(buttons, CPad::GetPad(0)->NewState.Square, 2);
	buttons = With(buttons, CPad::GetPad(0)->NewState.Triangle, 4);
	buttons = With(buttons, CPad::GetPad(0)->NewState.Cross, 8);
	buttons = With(buttons, CPad::GetPad(0)->NewState.Start, 0x10);
	buttons = With(buttons, CPad::GetPad(0)->NewState.Select, 0x20);
	return buttons;
}

static int32
WaitKeyPressStep(lua_State *L)
{
	int32 old = (int32)lua_touserdata(L, lua_upvalueindex(1));
	int32 buttons = GetButtons();
	if (buttons != old) {
		lua_pushboolean(L, true);
		return 1;
	} else {
		lua_pushlightuserdata(L, (void *)buttons);
		lua_replace(L, lua_upvalueindex(1));
		return 0;
	}
}

static int32
WaitKeyPress(lua_State *L)
{
	int32 id = LuaToPlayer(L, 1);
	if (id == -1 || gNetGame.IsLocalPlayer(id)) {
		lua_pushlightuserdata(L, (void *)GetButtons());
		lua_pushcclosure(L, WaitKeyPressStep, 1);
		return lua_yield(L, 1);
	}
	return 0;
}

static int32
WaitKeyPressAndCameraCheckStep(lua_State *L)
{
	int32 old = (int32)lua_touserdata(L, lua_upvalueindex(1));
	int32 buttons = GetButtons();
	if (buttons == old) {
		if (TheCamera.GetPosition().z -
				CWorld::FindGroundZForCoord(TheCamera.GetPosition().x, TheCamera.GetPosition().y) >
			80.0f) {
			lua_pushboolean(L, true);
			return 1;
		}
		lua_pushlightuserdata(L, (void *)buttons);
		lua_replace(L, lua_upvalueindex(1));
		return 0;
	}
	lua_pushboolean(L, true);
	return 1;
}

static int32
WaitKeyPressAndCameraCheck(lua_State *L)
{
	int32 id = LuaToPlayer(L, 1);
	if (id == -1 || gNetGame.IsLocalPlayer(id)) {
		lua_pushlightuserdata(L, (void *)GetButtons());
		lua_pushcclosure(L, WaitKeyPressAndCameraCheckStep, 1);
		return lua_yield(L, 1);
	}
	return 0;
}

static int32
Respawn(lua_State *L)
{
	int32 id = LuaToPlayer(L, 1);
	if (id == -1 || gNetGame.IsLocalPlayer(id)) {
		CVector pos = LuaToVector(L, 2, true);
		float heading = lua_tonumber(L, 3);
		CPlayerInfo *info = &CWorld::Players[CWorld::PlayerInFocus];
		info->m_WBState = WBSTATE_PLAYING;
		CVehicle *vehicle = info->m_pPed->m_pMyVehicle;
		if (vehicle && (vehicle->pDriver == info->m_pPed || vehicle->bPlayerIsEntering)) {
			bool keep = vehicle->pDriver && vehicle->pDriver->IsPlayer();
			if (info->m_pPed->m_pMyVehicle->m_nNetDriver >= 0)
				keep = true;
			if (!keep) {
				CWorld::Remove(info->m_pPed->m_pMyVehicle, true);
				delete info->m_pPed->m_pMyVehicle;
			} else {
				info->m_pPed->m_pMyVehicle->SetDriverPointer(nil);
				info->m_pPed->m_pMyVehicle->m_nNetDriver = -1;
				info->m_pPed->m_pMyVehicle->bIsBeingCarJacked = false;
				info->m_pPed->m_pMyVehicle->bPlayerIsEntering = false;
				if (info->m_pPed->m_pMyVehicle->GetStatus() != STATUS_WRECKED)
					info->m_pPed->m_pMyVehicle->SetStatus(STATUS_ABANDONED);
			}
		}
		CColStore::RemoveAllCollision();
		TheCamera.m_fCamShakeForce = 0.0f;
		TheCamera.m_mblur.Reset();
		TheCamera.m_bCameraJustRestored = true;
		TheCamera.m_bCamDirectlyBehind = true;
		CPad::GetPad(CWorld::PlayerInFocus)->DisablePlayerControls = 0;
		if (pos.z <= MAP_Z_NONE)
			pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
		CGameLogic::RestoreNetworkPlayerDuringResurrection(info->m_pPed, pos, heading);
		info->m_WBState = WBSTATE_PLAYING;
		info->m_pPed->GiveWeapon(WEAPONTYPE_COLT45, 34, true);
		info->m_pPed->GiveWeapon(WEAPONTYPE_TEC9, 100, true);
		info->m_pPed->SetCurrentWeapon(WEAPONTYPE_TEC9);
		info->m_pPed->bBodyPartJustCameOff = false;
		info->m_pPed->m_bodyPartBleeding = -1;
		FindPlayerPed()->RestoreCarHandling();
		if (FindPlayerPed()->m_nPedState != PED_DRIVING && !FindPlayerPed()->InVehicle() &&
			(FindPlayerPed()->m_nPedState != PED_FIGHT ||
				(!GetFight(FindPlayerPed())->bIsHolding && !GetFight(FindPlayerPed())->bIsHeld)))
			FindPlayerPed()->SetIdleAndResetAnim();
		CPad::GetPad(0)->Clear(true);
		CTimer::Suspend();
		DMAudio.SetEffectsFadeVol(0);
		CPad::StopPadsShaking();
		DMAudio.Service();
		CTimer::Resume();
		DMAudio.SetEffectsFadeVol(127);
		TheCamera.RestoreWithJumpCut();
		TheCamera.SetFadeColour(0, 0, 0);
		TheCamera.Fade(0.0f, FADE_OUT);
		TheCamera.ProcessFade();
		TheCamera.Fade(4.0f, FADE_IN);
		tNetPlayerRespawnMessage message;
		tNetTime time;
		ProcessPlayerRespawn(message, gNetGame.GetLocalPlayer()->GetNumber(), time, true);
		return 0;
	}
	return 0;
}

static int32
RepairPlayersVehicle(lua_State *L)
{
	CVehicle *vehicle = FindPlayerVehicle();
	if (vehicle == nil) {
		lua_pushboolean(L, false);
		return 1;
	}
	if (vehicle->IsCar()) {
		((CAutomobile *)vehicle)->m_fFireBlowUpTimer = 0.0f;
		((CAutomobile *)vehicle)->Fix();
		((CAutomobile *)vehicle)->CloseDoors();
		((CAutomobile *)vehicle)->CloseBoot();
		((CAutomobile *)vehicle)->CloseBonnet();
		((cNetCarStates *)gNetGame.FindStates(vehicle))->Fix();
	} else {
		((CBike *)vehicle)->m_fFireBlowUpTimer = 0.0f;
		((CBike *)vehicle)->Fix();
		((cNetBikeStates *)gNetGame.FindStates(vehicle))->Fix();
	}
	vehicle->m_nDoorLock = CARLOCK_UNLOCKED;
	vehicle->m_fHealth = 1000.0f;
	lua_pushboolean(L, true);
	return 1;
}

static int32
SetPlayersVehicleOnFire(lua_State *L)
{
	CVehicle *vehicle = FindPlayerVehicle();
	if (vehicle == nil) {
		lua_pushboolean(L, false);
		return 1;
	}
	vehicle->m_fHealth = 249.0f;
	lua_pushboolean(L, true);
	return 1;
}

static int32
BurstTyresOnPlayersVehicle(lua_State *L)
{
	CVehicle *vehicle = FindPlayerVehicle();
	if (vehicle == nil) {
		lua_pushboolean(L, false);
		return 1;
	}
	if (vehicle->IsCar()) {
		vehicle->BurstTyre(CAR_PIECE_WHEEL_LF, true);
		vehicle->BurstTyre(CAR_PIECE_WHEEL_LR, true);
		vehicle->BurstTyre(CAR_PIECE_WHEEL_RF, true);
		vehicle->BurstTyre(CAR_PIECE_WHEEL_RR, true);
	} else {
		vehicle->BurstTyre(CAR_PIECE_WHEEL_LF, true);
		vehicle->BurstTyre(CAR_PIECE_WHEEL_LR, true);
	}
	lua_pushboolean(L, true);
	return 1;
}

static int32
IsLocalPlayerInVehicle(lua_State *L)
{
	lua_pushboolean(L, IsInVehicle(nil));
	return 1;
}

static int32
LocalPlayerMsSinceLastFired(lua_State *L)
{
	lua_pushnumber(L, CTimer::GetTimeInMilliseconds() - FindPlayerPed()->m_nPadDownPressedInMilliseconds);
	return 1;
}

static int32
GivePlayerHandlingPowerup(lua_State *L)
{
	FindPlayerPed()->GiveCarHandling(30000);
	return 0;
}

static int32
GiveLocalPlayerNoRadarForEnemy(lua_State *L)
{
	FindPlayerPed()->m_nNetFlags |= NETFLAG_NO_RADAR_FOR_ENEMY;
	return 0;
}

static int32
RemoveLocalPlayerNoRadarForEnemy(lua_State *L)
{
	FindPlayerPed()->m_nNetFlags &= ~NETFLAG_NO_RADAR_FOR_ENEMY;
	return 0;
}

static int32
InATank(lua_State *L)
{
	//! GUESS: unused, inferred from the size of the frame
	CVector unused;
	if (LuaIsPlayer(L, 1))
		LuaToPlayer(L, 1);
	lua_pushboolean(L, false);
	return 1;
}

static int32
InitialSpawnPoint(lua_State *L)
{
	if (LuaIsPlayer(L, 1))
		LuaToPlayer(L, 1);
	lua_pushnumber(L, 0.0f);
	return 1;
}

static inline cNetVehicleStates *
FindVehicleStates(CEntity *entity)
{
	cNetPedStates *states = gNetGame.FindStates(entity);
	return states && states->IsA(VehicleType) ? (cNetVehicleStates *)states : nil;
}

static int32
GetLocalPlayersVehicle(lua_State *L)
{
	CPlayerPed *ped = FindPlayerPed();
	cNetVehicleStates *states;
	if (!ped->InVehicle() || (states = FindVehicleStates(ped->m_pMyVehicle)) == nil)
		return 0;
	LuaPushStates(L, states);
	return 1;
}

static int32
SetRadarBlipVisibleState(lua_State *L)
{
	int32 id = 0;
	if (LuaIsPlayer(L, 1))
		id = LuaToPlayer(L, 1);
	else if (lua_isnumber(L, 1))
		id = (int32)lua_tonumber(L, 1);
	if (lua_isboolean(L, 2)) {
		tNetBlipVisibleMessage message(id, lua_toboolean(L, 2) != 0);
		if (gNetGame.IsLocalPlayer(id))
			ProcessSetPlayerBlipVisibleState(message, id, tNetTime(), true);
		return 0;
	}
	return 0;
}

static int32
ClearLocalPlayerLockOn(lua_State *L)
{
	FindPlayerPed()->ClearWeaponTarget(false);
	return 0;
}

static int32
IsLocalPlayerDrowning(lua_State *L)
{
	FindPlayerPed();
	lua_pushboolean(L, FindPlayerPed()->m_nPedState == PED_DROWNING);
	return 1;
}

static int32
MapPlayerColourToCarColour(lua_State *L)
{
	lua_tonumber(L, 1);
	CRGBA colour;
	colour.r = 0;
	colour.g = 0;
	colour.b = 0;
	colour.a = 0;
	lua_pushnumber(L, 0.0f);
	return 1;
}

static int32
SetCenterBlipVisible(lua_State *L)
{
	LuaToPlayer(L, 1);
	if (lua_isboolean(L, 2)) {
		FindPlayerPed()->m_bCentreBlipVisible = lua_toboolean(L, 2) != 0;
		return 0;
	}
	return 0;
}

extern const luaL_reg gPlayerMethods[] = {
	// 0x4B38B0
	{ "__tostring", ToString },
	{ "Name", Name },
	{ "PlayerNum", PlayerNum },
	{ "TeamName", TeamName },
	{ "TeamId", TeamId },
	{ "TeamPeerGroup", TeamPeerGroup },
	{ "Car", Car },
	{ "Colour", Colour },
	{ "ColourWithAlpha", ColourWithAlpha },
	{ "TeamColour", TeamColour },
	{ "IsConnected", IsConnected },
	{ "Position", Position },
	{ "StartDown", StartDown },
	{ "LeftDown", LeftDown },
	{ "RightDown", RightDown },
	{ "UpDown", UpDown },
	{ "DownDown", DownDown },
	{ "CrossDown", CrossDown },
	{ "CircleDown", CircleDown },
	{ "TriangleDown", TriangleDown },
	{ "HasFlagBall", HasFlagBall },
	{ "DropFlagBall", DropFlagBall },
	{ "GiveFlagBall", GiveFlagBall },
	{ "Latency", Latency },
	{ "IsPlaying", IsPlaying },
	{ "Respawn", Respawn },
	{ "WaitKeyPress", WaitKeyPress },
	{ "WaitKeyPressAndCameraCheck", WaitKeyPressAndCameraCheck },
	{ "SetPosition", SetPosition },
	{ "SetHeading", SetHeading },
	{ "SetRadarBlipShortRange", SetRadarBlipShortRange },
	{ "SetRadarBlipIcon", SetRadarBlipIcon },
	{ "SetRadarBlipVisibleState", SetRadarBlipVisibleState },
	{ "InATank", InATank },
	{ "SetHealth", SetHealth },
	{ "IsDead", IsPlayerDead },
	{ "SetCenterBlipVisible", SetCenterBlipVisible },
	{ nil, nil },
};
static const luaL_reg gPlayerFunctions[] = {
	// 0x4B3E18
	{ "AllPlayers", AllPlayers },
	{ "AllPlayersExceptMe", AllPlayersExceptMe },
	{ "CreatePlayer", CreatePlayer },
	{ "WarpPlayerIntoCar", WarpPlayerIntoCar },
	{ "PlayerId", PlayerId },
	{ "ActivatePlayers", ActivatePlayers },
	{ "Player", Player },
	{ "PlayerName", Name },
	{ "IsConnected", IsConnected },
	{ "PlayerCar", Car },
	{ "GameColour", GameColour },
	{ "PlayerColour", Colour },
	{ "PlayerTeamColour", TeamColour },
	{ "PlayerPosition", Position },
	{ "IsPlayerPressingHorn", IsPlayerPressingHorn },
	{ "IsPlayerPressingExit", IsPlayerPressingExit },
	{ "LocatePlayer", LocatePlayer },
	{ "LocatePlayerInCar", LocatePlayerInCar },
	{ "LocatePlayerOnFoot", LocatePlayerOnFoot },
	{ "PlayerControl", PlayerControl },
	{ "PlayerCarControl", PlayerCarControl },
	{ "StartDown", StartDown },
	{ "LeftDown", LeftDown },
	{ "RightDown", RightDown },
	{ "UpDown", UpDown },
	{ "DownDown", DownDown },
	{ "CrossDown", CrossDown },
	{ "CircleDown", CircleDown },
	{ "TriangleDown", TriangleDown },
	{ "PlayerForwardVec", PlayerForwardVec },
	{ "PlayerRightVec", PlayerRightVec },
	{ "SetPosition", SetPosition },
	{ "SetHeading", SetHeading },
	{ "DisablePlayer", DisablePlayer },
	{ "PlayerHealth", PlayerHealth },
	{ "TeamPlayers", TeamPlayers },
	{ "SetPlayerRadarBlipShortRange", SetRadarBlipShortRange },
	{ "SetPlayerRadarIcon", SetRadarBlipIcon },
	{ "SetPlayerBlipVisibleState", SetRadarBlipVisibleState },
	{ "SetMultiplayerMissionCash", SetMultiplayerMissionCash },
	{ "RepairPlayersVehicle", RepairPlayersVehicle },
	{ "SetPlayersVehicleOnFire", SetPlayersVehicleOnFire },
	{ "BurstTyresOnPlayersVehicle", BurstTyresOnPlayersVehicle },
	{ "IsLocalPlayerInVehicle", IsLocalPlayerInVehicle },
	{ "LocalPlayerMsSinceLastFired", LocalPlayerMsSinceLastFired },
	{ "GivePlayerHandlingPowerup", GivePlayerHandlingPowerup },
	{ "GiveLocalPlayerNoRadarForEnemy", GiveLocalPlayerNoRadarForEnemy },
	{ "RemoveLocalPlayerNoRadarForEnemy", RemoveLocalPlayerNoRadarForEnemy },
	{ "GetLocalPlayersVehicle", GetLocalPlayersVehicle },
	{ "InitialSpawnPoint", InitialSpawnPoint },
	{ "IsLocalPlayerEnteringAVehicle", IsLocalPlayerEnteringAVehicle },
	{ "SetPlayerHealth", SetHealth },
	{ "ClearLocalPlayerLockOn", ClearLocalPlayerLockOn },
	{ "IsAreaClearOfPlayers", IsAreaClearOfPlayers },
	{ "IsPlayerDead", IsPlayerDead },
	{ "ToggleLocalPlayerControls", ToggleLocalPlayerControls },
	{ "IsLocalPlayerDrowning", IsLocalPlayerDrowning },
	{ "MapPlayerColourToCarColour", MapPlayerColourToCarColour },
	{ "IsPlayerCreationQueued", IsPlayerCreationQueued },
	{ nil, nil },
};
