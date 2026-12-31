// Commands of the scripts: Blips. See Script.cpp for the table
#include "formats.h"
#include "tinyxml.h"
#include "commands.h"

// BB REMOVE_BLIP
int32
CRunningScript::CommandRemoveBlip(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CRadar::Instance()->ClearBlip(ScriptParams[0]);
	return 0;
}

// 4BB CLEAR_ALL_BLIPS
// name: Sanny Builder library
int32
CRunningScript::CommandClearAllRadarBlips(int32 command)
{
	CRadar::Instance()->ClearAllBlips();
	return 0;
}

// BC CHANGE_BLIP_COLOUR
int32
CRunningScript::CommandChangeBlipColour(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CRadar::Instance()->ChangeBlipColour(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// BD DIM_BLIP
int32
CRunningScript::CommandDimBlip(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CRadar::Instance()->ChangeBlipBrightness(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// BE ADD_BLIP_FOR_COORD_OLD
int32
CRunningScript::CommandAddBlipForCoordOld(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 5);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	int32 blip = CollectNextParameterWithoutIncreasingPC(m_nIp);
	if (CRadar::Instance()->GetActualBlipArrayIndex(blip) != -1)
		CRadar::Instance()->BlipIsBeingReplaced();
	ScriptParams[0] =
		CRadar::Instance()->SetCoordBlip(BLIP_COORD, CVector(x, y, z), ScriptParams[3], (eBlipDisplay)ScriptParams[4]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// BF CHANGE_BLIP_SCALE
int32
CRunningScript::CommandChangeBlipScale(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CRadar::Instance()->ChangeBlipScale(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// C0 ADD_BLIP_FOR_CAR
int32
CRunningScript::CommandAddBlipForCar(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	int32 blip = CollectNextParameterWithoutIncreasingPC(m_nIp);
	if (CRadar::Instance()->GetActualBlipArrayIndex(blip) != -1)
		CRadar::Instance()->BlipIsBeingReplaced();
	blip = CRadar::Instance()->SetEntityBlip(BLIP_CAR, ScriptParams[0], 0, BLIP_DISPLAY_BOTH);
	CRadar::Instance()->ChangeBlipScale(blip, 3);
	ScriptParams[0] = blip;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// C1 ADD_BLIP_FOR_CHAR
int32
CRunningScript::CommandAddBlipForChar(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	int32 blip = CollectNextParameterWithoutIncreasingPC(m_nIp);
	if (CRadar::Instance()->GetActualBlipArrayIndex(blip) != -1)
		CRadar::Instance()->BlipIsBeingReplaced();
	blip = CRadar::Instance()->SetEntityBlip(BLIP_CHAR, ScriptParams[0], 0, BLIP_DISPLAY_BOTH);
	CRadar::Instance()->ChangeBlipScale(blip, 3);
	ScriptParams[0] = blip;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// C2 ADD_BLIP_FOR_OBJECT
int32
CRunningScript::CommandAddBlipForObject(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	int32 blip = CollectNextParameterWithoutIncreasingPC(m_nIp);
	if (CRadar::Instance()->GetActualBlipArrayIndex(blip) != -1)
		CRadar::Instance()->BlipIsBeingReplaced();
	blip = CRadar::Instance()->SetEntityBlip(BLIP_OBJECT, ScriptParams[0], 1, BLIP_DISPLAY_BOTH);
	CRadar::Instance()->ChangeBlipScale(blip, 3);
	ScriptParams[0] = blip;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// C3 ADD_BLIP_FOR_COORD
int32
CRunningScript::CommandAddBlipForCoord(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 3);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	int32 blip = CollectNextParameterWithoutIncreasingPC(m_nIp);
	if (CRadar::Instance()->GetActualBlipArrayIndex(blip) != -1)
		CRadar::Instance()->BlipIsBeingReplaced();
	blip = CRadar::Instance()->SetCoordBlip(BLIP_COORD, CVector(x, y, z), 5, BLIP_DISPLAY_BOTH);
	CRadar::Instance()->ChangeBlipScale(blip, 3);
	ScriptParams[0] = blip;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 0C4 CHANGE_BLIP_DISPLAY_NOW
int32
CRunningScript::CommandChangeBlipDisplayNow(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CRadar::Instance()->ChangeBlipDisplay(ScriptParams[0], (eBlipDisplay)ScriptParams[1]);
	return 0;
}

// C5 ADD_SPRITE_BLIP_FOR_CONTACT_POINT
int32
CRunningScript::CommandAddSpriteBlipForContactPoint(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	int32 blip = CollectNextParameterWithoutIncreasingPC(m_nIp);
	if (CRadar::Instance()->GetActualBlipArrayIndex(blip) != -1)
		CRadar::Instance()->BlipIsBeingReplaced();
	blip = CRadar::Instance()->SetCoordBlip(BLIP_CONTACT_POINT, CVector(x, y, z), 2, BLIP_DISPLAY_BOTH);
	CRadar::Instance()->SetBlipSprite(blip, ScriptParams[3]);
	ScriptParams[0] = blip;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// C6 ADD_SPRITE_BLIP_FOR_COORD
int32
CRunningScript::CommandAddSpriteBlipForCoord(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	int32 blip = CollectNextParameterWithoutIncreasingPC(m_nIp);
	if (CRadar::Instance()->GetActualBlipArrayIndex(blip) != -1)
		CRadar::Instance()->BlipIsBeingReplaced();
	blip = CRadar::Instance()->SetCoordBlip(BLIP_COORD, CVector(x, y, z), 5, BLIP_DISPLAY_BOTH);
	CRadar::Instance()->SetBlipSprite(blip, ScriptParams[3]);
	ScriptParams[0] = blip;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// C7 ADD_SHORT_RANGE_SPRITE_BLIP_FOR_COORD
int32
CRunningScript::CommandAddShortRangeSpriteBlipForCoord(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	int32 blip = CollectNextParameterWithoutIncreasingPC(m_nIp);
	if (CRadar::Instance()->GetActualBlipArrayIndex(blip) != -1)
		CRadar::Instance()->BlipIsBeingReplaced();
	blip = CRadar::Instance()->SetShortRangeCoordBlip(BLIP_COORD, CVector(x, y, z), 5, BLIP_DISPLAY_BOTH);
	CRadar::Instance()->SetBlipSprite(blip, ScriptParams[3]);
	ScriptParams[0] = blip;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 263 ADD_BLIP_FOR_PICKUP
int32
CRunningScript::CommandAddBlipForPickup(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 1);
	int32 index = CPickups::GetActualPickupIndex(ScriptParams[0]);
	pObject = CPickups::aPickUps[index].m_pObject;
	int32 blip = CollectNextParameterWithoutIncreasingPC(m_nIp);
	if (CRadar::Instance()->GetActualBlipArrayIndex(blip) != -1)
		CRadar::Instance()->BlipIsBeingReplaced();
	int32 object = CPools::GetObjectPool()->GetIndex(pObject);
	blip = CRadar::Instance()->SetEntityBlip(BLIP_OBJECT, object, 1, BLIP_DISPLAY_BOTH);
	CRadar::Instance()->ChangeBlipScale(blip, 3);
	ScriptParams[0] = blip;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 34C ADD_SHORT_RANGE_SPRITE_BLIP_FOR_CONTACT_POINT
int32
CRunningScript::CommandAddShortRangeSpriteBlipForContactPoint(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	int32 blip = CollectNextParameterWithoutIncreasingPC(m_nIp);
	if (CRadar::Instance()->GetActualBlipArrayIndex(blip) != -1)
		CRadar::Instance()->BlipIsBeingReplaced();
	blip = CRadar::Instance()->SetShortRangeCoordBlip(BLIP_CONTACT_POINT, CVector(x, y, z), 2, BLIP_DISPLAY_BOTH);
	CRadar::Instance()->SetBlipSprite(blip, ScriptParams[3]);
	ScriptParams[0] = blip;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 4F5 SET_RADAR_RANGE
// name: Sanny Builder library
int32
CRunningScript::CommandSetRadarZoom(int32 command)
{
	float range;
	CollectParameters(&m_nIp, 1);
	range = GET_FLOAT_PARAM(0);
	CRadar::Instance()->SetFixedRange(range);
	return 0;
}
