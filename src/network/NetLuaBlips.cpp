// Lua functions for the blips on the radar (new in VCS, a remainder of the PSP version); see netlua.h
#include "formats.h"
#include "tinyxml.h"
#include "netlua.h"
#include "netblips.h"
#include "hud.h"
#include "modelindices.h"
#include "pickups.h"
#include "ped.h"
#include "playerinfo.h"

#define RADARBLIP "radarblip"

static void
LuaPushBlip(lua_State *L, int32 number)
{
	*(int32 *)lua_newuserdata(L, sizeof(int32)) = number;
	luaL_getmetatable(L, RADARBLIP);
	lua_setmetatable(L, -2);
}

//! @bug the first parameter is the group as well as the place
static int32
AddSpriteBlipForContactPoint(lua_State *L)
{
	int32 group = (int32)lua_tonumber(L, 1);
	CVector pos = LuaToVector(L, 1, true);
	luaL_checknumber(L, 2);
	int32 blip = CRadar::Instance()->SetCoordBlip(BLIP_CONTACT_POINT, pos, 5, BLIP_DISPLAY_BOTH);
	CRadar::Instance()->ChangeBlipScale(blip, 3);
	cNetBlipStates *states = new cNetBlipStates(blip);
	gNetGame.FindGroup(group)->Add(states);
	CRadar::Instance()->SetBlipHidden(CRadar::Instance()->GetActualBlipArrayIndex(blip), true);
	LuaPushBlip(L, states->GetNumber());
	return 1;
}

static int32
AddBlipForCoord(lua_State *L)
{
	int32 group = (int32)lua_tonumber(L, 1);
	CVector pos = LuaToVector(L, 2, true);
	uint32 colour = 5;
	if (lua_gettop(L) >= 2)
		colour = (int32)lua_tonumber(L, 3);
	int32 blip = CRadar::Instance()->SetCoordBlip(BLIP_COORD, pos, colour, BLIP_DISPLAY_BOTH);
	if (lua_gettop(L) >= 2) {
		int32 sprite = (int32)lua_tonumber(L, 4);
		CRadar::Instance()->SetBlipSprite(blip, sprite);
		CRadar::Instance()->ChangeBlipScale(blip, 2);
	}
	if (lua_gettop(L) >= 4 && lua_isboolean(L, 5))
		CRadar::Instance()->ms_RadarTrace[CRadar::Instance()->GetActualBlipArrayIndex(blip)].m_flags.m_bShortRange =
			lua_toboolean(L, 5);
	cNetBlipStates *states = new cNetBlipStates(blip);
	gNetGame.FindGroup(group)->Add(states);
	CRadar::Instance()->SetBlipHidden(CRadar::Instance()->GetActualBlipArrayIndex(blip), true);
	LuaPushBlip(L, states->GetNumber());
	return 1;
}

static int32
AddLocalBlipForCoord(lua_State *L)
{
	if (!lua_istable(L, 1))
		return 0;
	CVector pos = LuaToVector(L, 1, true);
	uint32 colour = 5;
	if (lua_gettop(L) >= 2)
		colour = (int32)lua_tonumber(L, 2);
	int32 blip = CRadar::Instance()->SetCoordBlip(BLIP_COORD, pos, colour, BLIP_DISPLAY_BOTH);
	if (lua_gettop(L) >= 2) {
		int32 sprite = (int32)lua_tonumber(L, 3);
		CRadar::Instance()->SetBlipSprite(blip, sprite);
		CRadar::Instance()->ChangeBlipScale(blip, 2);
	}
	lua_pushnumber(L, blip);
	return 1;
}

static int32
RemoveLocalRadarBlip(lua_State *L)
{
	uint32 blip = (uint32)lua_tonumber(L, 1);
	blip = CRadar::Instance()->GetActualBlipArrayIndex(blip);
	CRadar::Instance()->ms_RadarTrace[blip].m_flags.m_bInUse = false;
	CRadar::Instance()->ms_RadarTrace[blip].m_eBlipType = BLIP_NONE;
	CRadar::Instance()->ms_RadarTrace[blip].m_flags.m_eBlipDisplay = BLIP_DISPLAY_NEITHER;
	CRadar::Instance()->ms_RadarTrace[blip].m_flags.m_bInterior = false;
	CRadar::Instance()->ms_RadarTrace[blip].m_eRadarSprite = 0;
	return 0;
}

// Nothing is left of the next four
static int32
UpdateBlipCoord(lua_State *L)
{
	luaL_checkudata(L, 1, RADARBLIP);
	//! GUESS: unused, inferred from the size of the frame
	CVector unused;
	return 0;
}

static int32
SetBlipVisibleForPlayerState(lua_State *L)
{
	luaL_checkudata(L, 1, RADARBLIP);
	return 0;
}

static int32
SetRadarBlipColour(lua_State *L)
{
	luaL_checkudata(L, 1, RADARBLIP);
	return 0;
}

static int32
SetRadarToTeamColour(lua_State *L)
{
	luaL_checkudata(L, 1, RADARBLIP);
	return 0;
}

static int32
RemoveBlip(lua_State *L)
{
	int32 *number = (int32 *)luaL_checkudata(L, 1, RADARBLIP);
	if (number && *number != -1)
		*number = -1;
	return 0;
}

static int32
DrawBlip(lua_State *L)
{
	luaL_checknumber(L, 2);
	luaL_checknumber(L, 3);
	return 0;
}

// The pickups near the player get blips in the colour of their kind, the briefcase and the powerups always
static int32
DrawPickups(lua_State *L)
{
	uint32 i = 0;
	static int32 blips[NUMPICKUPS];
	static int32 initialised = false;
	if (!initialised) {
		memset(blips, 0, sizeof(blips));
		initialised = true;
	}
	for (; i < NUMPICKUPS; i++) {
		if (blips[i]) {
			CRadar::Instance()->ClearBlip(blips[i]);
			blips[i] = 0;
		}
		CPlayerPed *player = FindPlayerPed();
		CPickup &pickup = CPickups::aPickUps[i];
		if (!pickup.m_bRemoved && pickup.m_eType != PICKUP_NONE) {
			int32 blip;
			if (pickup.m_eType == PICKUP_15 && pickup.m_eModelIndex == gpModelIndices->MI_BRIEFCASE) {
				blip = CRadar::Instance()->SetCoordBlip(BLIP_COORD, pickup.m_vecPos, 4, BLIP_DISPLAY_BOTH);
				CRadar::Instance()->SetBlipSprite(blip, 52);
				CRadar::Instance()->ChangeBlipScale(blip, 2);
				blips[i] = blip;
			} else if (pickup.m_eType == PICKUP_15 || pickup.m_eType == PICKUP_ONCE_TIMEOUT_SECONDS) {
				blip = CRadar::Instance()->SetCoordBlip(BLIP_COORD, pickup.m_vecPos, 4, BLIP_DISPLAY_BOTH);
				CRadar::Instance()->SetBlipSprite(blip, 12);
				CRadar::Instance()->ChangeBlipScale(blip, 2);
				blips[i] = blip;
			} else {
				CVector dist = player->GetPosition() - pickup.m_vecPos;
				bool near = dist.MagnitudeSqr() < sq(luaL_checknumber(L, 1));
				if (near) {
					uint32 colour;
					int32 scale = 2;
					if (pickup.m_eModelIndex == gpModelIndices->MI_PICKUP_HEALTH)
						colour = 0xFFDFDFFF;
					else if (pickup.m_eModelIndex == gpModelIndices->MI_PICKUP_BODYARMOUR)
						colour = 0xBFFFBFFF;
					else if (pickup.m_eModelIndex >= MI_BRASS_KNUCKLES && pickup.m_eModelIndex <= MI_CHAINSAW)
						colour = 0xCFCFFFFF;
					else if (pickup.m_eModelIndex >= MI_GRENADE && pickup.m_eModelIndex <= MI_MOLOTOV)
						colour = 0x9F9FFFFF;
					else if (pickup.m_eModelIndex >= MI_COLT45 && pickup.m_eModelIndex <= MI_PYTHON)
						colour = 0xCFFF00FF;
					else if (pickup.m_eModelIndex >= MI_SHOTGUN && pickup.m_eModelIndex <= MI_STUBBY_SHOTGUN)
						colour = 0x7FFF7FFF;
					else if (pickup.m_eModelIndex >= MI_TEC9 && pickup.m_eModelIndex <= MI_MP5)
						colour = 0xFFFF7FFF;
					else if (pickup.m_eModelIndex == MI_M4 || pickup.m_eModelIndex == MI_RUGER)
						colour = 0xFFCF7FFF;
					else if (pickup.m_eModelIndex >= MI_ROCKETLAUNCHER && pickup.m_eModelIndex <= MI_MINIGUN)
						colour = 0xFF9FFFFF;
					else if (pickup.m_eModelIndex >= MI_SNIPERRIFLE && pickup.m_eModelIndex <= MI_LASERSCOPE)
						colour = 0xFF7FCFFF;
					else if (pickup.m_eModelIndex == gpModelIndices->MI_PICKUP_GOOD_CAR ||
						pickup.m_eModelIndex == gpModelIndices->MI_PICKUP_BAD_CAR) {
						colour = 0xB5FC00FF;
						scale = 3;
					} else
						colour = 1;
					blip = CRadar::Instance()->SetCoordBlip(BLIP_COORD, pickup.m_vecPos, colour, BLIP_DISPLAY_BOTH);
					CRadar::Instance()->ChangeBlipScale(blip, scale);
					blips[i] = blip;
				}
			}
		}
	}
	return 1;
}

static int32
ShowRadar(lua_State *L)
{
	if (lua_isboolean(L, 1)) {
		if (lua_toboolean(L, 1))
			CHud::Instance()->bScriptDontDisplayRadar = 0;
		else
			CHud::Instance()->bScriptDontDisplayRadar = 2;
		return 0;
	}
	lua_pushboolean(L, CHud::Instance()->bScriptDontDisplayRadar != 2);
	return 1;
}

extern const luaL_reg gBlipMethods[] = {
	// 0x4C8D48
	{ "Remove", RemoveBlip },
	{ "__gc", RemoveBlip },
	{ nil, nil },
};
extern const luaL_reg gBlipFunctions[] = {
	// 0x4C8E60
	{ "AddSpriteBlipForContactPoint", AddSpriteBlipForContactPoint },
	{ "AddBlipForCoord", AddBlipForCoord },
	{ "UpdateBlipCoord", UpdateBlipCoord },
	{ "RemoveBlip", RemoveBlip },
	{ "AddLocalBlipForCoord", AddLocalBlipForCoord },
	{ "RemoveLocalRadarBlip", RemoveLocalRadarBlip },
	{ "SetBlipVisibleForPlayerState", SetBlipVisibleForPlayerState },
	{ "DrawBlip", DrawBlip },
	{ "DrawPickups", DrawPickups },
	{ "SetRadarBlipColour", SetRadarBlipColour },
	{ "SetRadarToTeamColour", SetRadarToTeamColour },
	{ "ShowRadar", ShowRadar },
	{ nil, nil },
};
