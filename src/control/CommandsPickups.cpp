// Commands of the scripts: Pickups. See Script.cpp for the table
#include "commands.h"

// 13F CREATE_PICKUP
int32
CRunningScript::CommandCreatePickup(int32 command)
{
	float x, y, z;
	int32 model;
	CollectParameters(&m_nIp, 5);
	model = ScriptParams[0];
	if (model < 0)
		model = CTheScripts::UsedObjectArray[-model].index;
	x = GET_FLOAT_PARAM(2);
	y = GET_FLOAT_PARAM(3);
	z = GET_FLOAT_PARAM(4);
	if (z == MAP_Z_NONE || z <= MAP_Z_LOW_LIMIT)
		z = CWorld::FindGroundZForCoord(x, y) + PICKUP_PLACEMENT_OFFSET;
	CPickups::GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	ScriptParams[0] = CPickups::GenerateNewOne(CVector(x, y, z), model, ScriptParams[1], 0, 0, false, nil);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 140 HAS_PICKUP_BEEN_COLLECTED
int32
CRunningScript::CommandHasPickupBeenCollected(int32 command)
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(CPickups::IsPickUpPickedUp(ScriptParams[0]) != 0);
	return 0;
}

// 141 REMOVE_PICKUP
int32
CRunningScript::CommandRemovePickup(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPickups::RemovePickUp(ScriptParams[0]);
	return 0;
}

// 1C8 CREATE_MONEY_PICKUP
int32
CRunningScript::CommandCreateMoneyPickup(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	if (z == MAP_Z_NONE || z <= MAP_Z_LOW_LIMIT)
		z = CWorld::FindGroundZForCoord(x, y) + PICKUP_PLACEMENT_OFFSET;
	CPickups::GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	ScriptParams[0] = CPickups::GenerateNewOne(
		CVector(x, y, z), gpModelIndices->MI_MONEY, PICKUP_MONEY, ScriptParams[3], 0, false, nil);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 1F9 CREATE_PICKUP_WITH_AMMO
int32
CRunningScript::CommandCreatePickupWithAmmo(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 6);
	int32 model = ScriptParams[0];
	if (model < 0)
		model = CTheScripts::UsedObjectArray[-model].index;
	x = GET_FLOAT_PARAM(3);
	y = GET_FLOAT_PARAM(4);
	z = GET_FLOAT_PARAM(5);
	if (z == MAP_Z_NONE || z <= MAP_Z_LOW_LIMIT)
		z = CWorld::FindGroundZForCoord(x, y) + PICKUP_PLACEMENT_OFFSET;
	CPickups::GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	ScriptParams[0] =
		CPickups::GenerateNewOne(CVector(x, y, z), model, ScriptParams[1], ScriptParams[2], 0, false, nil);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 2D3 IS_ANY_PICKUP_AT_COORDS
int32
CRunningScript::CommandIsAnyPickupAtCoords(int32 command)
{
	int32 i;
	float x, y, z;
	CVector dist, pos;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	pos = CVector(x, y, z);
	float range = GET_FLOAT_PARAM(3);
	bool bFound = false;
	for (uint32 i = 0; i < NUMPICKUPS && !bFound; i++) {
		if (CPickups::aPickUps[i].m_eType != PICKUP_NONE) {
			dist = CPickups::aPickUps[i].m_vecPos - pos;
			if (dist.Magnitude() < range)
				bFound = true;
		}
	}
	UpdateCompareFlag(bFound == true);
	return 0;
}

// 2DD CREATE_PROTECTION_PICKUP
int32
CRunningScript::CommandCreateProtectionPickup(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 5);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	if (z == MAP_Z_NONE || z <= MAP_Z_LOW_LIMIT)
		z = CWorld::FindGroundZForCoord(x, y) + PICKUP_PLACEMENT_OFFSET;
	CPickups::GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	ScriptParams[0] = CPickups::GenerateNewOne(CVector(x, y, z), gpModelIndices->MI_PICKUP_REVENUE,
		PICKUP_ASSET_REVENUE, ScriptParams[3], ScriptParams[4], false, nil);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 39B GET_WEAPON_PICKUP_NEAR_COORDS
int32
CRunningScript::CommandGetWeaponPickupNearCoords(int32 command)
{
	CVector distance, point;
	int32 weapon = -1;
	CollectParameters(&m_nIp, 4);
	point = GET_VECTOR_PARAM(0);
	float radius = GET_FLOAT_PARAM(3);
	bool found = false;
	for (uint32 i = 0; i < NUMPICKUPS && !found; i++) {
		if (CPickups::aPickUps[i].m_eType != PICKUP_NONE) {
			distance = CPickups::aPickUps[i].m_vecPos - point;
			if (CPickups::aPickUps[i].m_eModelIndex == 4 && distance.Magnitude() < radius &&
				CPickups::aPickUps[i].m_pObject) {
				found = true;
				weapon = CPickups::WeaponForModel(CPickups::aPickUps[i].m_pObject->GetModelIndex());
			}
		}
	}
	ScriptParams[0] = weapon;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 3E3 UNUSED_3E3
int32
CRunningScript::CommandUnused3e3(int32 command)
{
	return 0;
}

// 3E4 UNUSED_3E4
int32
CRunningScript::CommandUnused3e4(int32 command)
{
	return 0;
}
