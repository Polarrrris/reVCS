// Commands of the scripts: Empire. See Script.cpp for the table
#include "tostring.h"
#include "commands.h"
#include "empire.h"
#include "basestring.h"
#include "fontface.h"
#include "empirehud.h"

// names ours
enum {
	EMPIRE_STATE_NO_BUSINESS = 5,
	SCRIPT_HANDLE_EMPIRE = 0x800000,
	RADAR_SPRITE_EMPIRE = 29,
	RADAR_SPRITE_EMPIRE_DAMAGED = 30,
	RADAR_SPRITE_EMPIRE_NONE = 31
};
extern bool4 gbEmpiresEnabled; // 0x488060

// 45E EMPIRE_CREATE_SITE
// name: Sanny Builder library
int32
CRunningScript::CommandAddEmpire(int32 command)
{
	//! @bug the heading is the fourth and stays unread
	CollectParameters(&m_nIp, 3);
	CVector pos(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
	float heading = GET_FLOAT_PARAM(3);
	ScriptParams[0] = cEmpireManager::Instance()->AddSite(pos, heading);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 45F EMPIRE_SET_OWNER
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireOwnership(int32 command)
{
	CollectParameters(&m_nIp, 2);
	cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_owner = ScriptParams[1];
	return 0;
}

// 466 EMPIRE_GET_OWNER
// name: Sanny Builder library
int32
CRunningScript::CommandGetEmpireOwnership(int32 command)
{
	CollectParameters(&m_nIp, 1);
	ScriptParams[0] = cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_owner;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 460 EMPIRE_SET_BUSINESS
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireType(int32 command)
{
	CollectParameters(&m_nIp, 2);
	cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_business = ScriptParams[1];
	cEmpireManager::Instance()->UpdateSites();
	return 0;
}

// 467 EMPIRE_GET_BUSINESS
// name: Sanny Builder library
int32
CRunningScript::CommandGetEmpireType(int32 command)
{
	CollectParameters(&m_nIp, 1);
	ScriptParams[0] = cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_business;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 462 EMPIRE_SET_VALUE_C
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireCondition(int32 command)
{
	CollectParameters(&m_nIp, 2);
	cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_condition = ScriptParams[1];
	return 0;
}

// 469 EMPIRE_GET_VALUE_C
// name: Sanny Builder library
int32
CRunningScript::CommandGetEmpireCondition(int32 command)
{
	CollectParameters(&m_nIp, 1);
	ScriptParams[0] = cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_condition;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 463 EMPIRE_SET_DAMAGED
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireVisualDamageFlag(int32 command)
{
	CollectParameters(&m_nIp, 2);
	cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_bDamaged = ScriptParams[1] != 0;
	cEmpireManager::Instance()->UpdateSites();
	return 0;
}

// 46A EMPIRE_GET_DAMAGED
// name: Sanny Builder library
int32
CRunningScript::CommandGetEmpireVisualDamage(int32 command)
{
	CollectParameters(&m_nIp, 1);
	ScriptParams[0] = cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_bDamaged;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 464 EMPIRE_SET_STATE
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireState(int32 command)
{
	CollectParameters(&m_nIp, 2);
	cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_state = ScriptParams[1];
	cEmpireManager::Instance()->UpdateSites();
	return 0;
}

// 46B EMPIRE_GET_STATE
// name: Sanny Builder library
int32
CRunningScript::CommandGetEmpireState(int32 command)
{
	CollectParameters(&m_nIp, 1);
	ScriptParams[0] = cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_state;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 461 EMPIRE_SET_SIZE
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireScale(int32 command)
{
	CollectParameters(&m_nIp, 2);
	cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_size = ScriptParams[1];
	return 0;
}

// 468 EMPIRE_GET_SIZE
// name: Sanny Builder library
int32
CRunningScript::CommandGetEmpireScale(int32 command)
{
	CollectParameters(&m_nIp, 1);
	ScriptParams[0] = cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_size;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 465 EMPIRE_GET_COORDS
// name: Sanny Builder library
int32
CRunningScript::CommandGetEmpireCoords(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVector pos;
	pos = cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_pos;
	ScriptParams[0] = *(int32 *)&pos.x;
	ScriptParams[1] = *(int32 *)&pos.y;
	ScriptParams[2] = *(int32 *)&pos.z;
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 46C EMPIRE_GET_HEADING
// name: Sanny Builder library
int32
CRunningScript::CommandGetEmpireHeading(int32 command)
{
	CollectParameters(&m_nIp, 1);
	float heading = RADTODEG(cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_heading);
	ScriptParams[0] = *(int32 *)&heading;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 47B EMPIRE_GET_BUILDING: handle of the building that stands there, -1 = none
// name: Sanny Builder library
int32
CRunningScript::CommandGetEmpireBuildingTypedPoolHandle(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPhysical *pBuilding = cEmpireManager::Instance()->GetSite(ScriptParams[0])->GetBuilding();
	int32 handle = -1;
	if (pBuilding)
		handle = CPools::ms_pEmpirePool->GetJustIndex_NoFreeAssert((CEmpireObject *)pBuilding);
	if (handle >= 0)
		handle |= SCRIPT_HANDLE_EMPIRE;
	ScriptParams[0] = handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 486 EMPIRE_SET_COLOUR
// name: Sanny Builder library
int32
CRunningScript::CommandSetEmpireOwner(int32 command)
{
	CollectParameters(&m_nIp, 5);
	((CRGBA *)&cEmpireManager::Instance()->m_modelIndices[1])[ScriptParams[0]] =
		CRGBA(ScriptParams[1], ScriptParams[2], ScriptParams[3], 255);
	cEmpireManager::Instance()->m_gang[ScriptParams[0]] = ScriptParams[4];
	return 0;
}

// 489 EMPIRE_HUD_START
// name: Sanny Builder library
int32
CRunningScript::CommandLoadEmpireHud(int32 command)
{
	cEmpireHud::Instance()->LoadTextures();
	return 0;
}

// 48A EMPIRE_HUD_STOP
// Sanny Builder library: INITIALISE_EMPIRE_HUD_TEX_REFS
int32
CRunningScript::CommandEmpireHudStop(int32 command)
{
	cEmpireHud::Instance()->UnloadTextures();
	return 0;
}

// 49E EMPIRE_ADD_SHORT_RANGE_BLIP
// Sanny Builder library: ADD_SPRITE_BLIP_FOR_EMPIRE_BUILDING
int32
CRunningScript::CommandEmpireAddShortRangeBlip(int32 command)
{
	CVector pos;
	CollectParameters(&m_nIp, 1);
	pos = cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_pos;
	int32 blip = CollectNextParameterWithoutIncreasingPC(m_nIp);
	if (CRadar::Instance()->GetActualBlipArrayIndex(blip) != -1)
		CRadar::Instance()->BlipIsBeingReplaced();
	blip = CRadar::Instance()->SetShortRangeCoordBlip(BLIP_COORD, pos, 5, BLIP_DISPLAY_BOTH);
	if (cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_state == EMPIRE_STATE_NO_BUSINESS)
		CRadar::Instance()->SetBlipSprite(blip, RADAR_SPRITE_EMPIRE_NONE);
	else if (cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_bDamaged)
		CRadar::Instance()->SetBlipSprite(blip, RADAR_SPRITE_EMPIRE_DAMAGED);
	else
		CRadar::Instance()->SetBlipSprite(blip, RADAR_SPRITE_EMPIRE);
	ScriptParams[0] = blip;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 4CB EMPIRE_ADD_BLIP
// Sanny Builder library: ADD_SPRITE_BLIP_FOR_EMPIRE_BUILDING_2
int32
CRunningScript::CommandEmpireAddBlip(int32 command)
{
	CVector pos;
	CollectParameters(&m_nIp, 1);
	pos = cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_pos;
	int32 blip = CollectNextParameterWithoutIncreasingPC(m_nIp);
	if (CRadar::Instance()->GetActualBlipArrayIndex(blip) != -1)
		CRadar::Instance()->BlipIsBeingReplaced();
	blip = CRadar::Instance()->SetCoordBlip(BLIP_COORD, pos, 5, BLIP_DISPLAY_BOTH);
	if (cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_state == EMPIRE_STATE_NO_BUSINESS)
		CRadar::Instance()->SetBlipSprite(blip, RADAR_SPRITE_EMPIRE_NONE);
	else if (cEmpireManager::Instance()->GetSite(ScriptParams[0])->m_bDamaged)
		CRadar::Instance()->SetBlipSprite(blip, RADAR_SPRITE_EMPIRE_DAMAGED);
	else
		CRadar::Instance()->SetBlipSprite(blip, RADAR_SPRITE_EMPIRE);
	ScriptParams[0] = blip;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 4F6 SET_EMPIRE_FLAG488060
// name: Sanny Builder library
int32
CRunningScript::CommandEnableEmpireStats(int32 command)
{
	CollectParameters(&m_nIp, 1);
	gbEmpiresEnabled = ScriptParams[0] != 0;
	return 0;
}
