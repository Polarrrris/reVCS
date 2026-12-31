// Commands of the scripts: Chars. See Script.cpp for the table
#include "formats.h"
#include "notext.h"
#include "commands.h"

// Called for every ped that a script creates: marks the members of five of the gangs, name ours
void
InitMissionChar(CPed *pPed)
{
	switch (pPed->m_nPedType) {
	case PEDTYPE_GANG2:
	case PEDTYPE_GANG3:
	case PEDTYPE_GANG6:
	case PEDTYPE_GANG7:
	case PEDTYPE_GANG9: pPed->bCanAttackPlayerWithCops = true; break;
	}
}

// 3E CREATE_CHAR
int32
CRunningScript::CommandCreateChar(int32 command)
{
	CPed *pPed;
	CVector pos;
	float x, y, z;
	CollectParameters(&m_nIp, 5);
	switch (ScriptParams[1]) {
	case PEDMODEL_COP:
		if (ScriptParams[0] == PEDTYPE_COP)
			ScriptParams[1] = COP_STREET;
		break;
	case PEDMODEL_COP2:
		if (ScriptParams[0] == PEDTYPE_COP)
			ScriptParams[1] = 6;
		break;
	case PEDMODEL_SWAT:
		if (ScriptParams[0] == PEDTYPE_COP)
			ScriptParams[1] = COP_SWAT;
		break;
	case PEDMODEL_FBI:
		if (ScriptParams[0] == PEDTYPE_COP)
			ScriptParams[1] = COP_FBI;
		break;
	case PEDMODEL_ARMY:
		if (ScriptParams[0] == PEDTYPE_COP)
			ScriptParams[1] = COP_ARMY;
		break;
	case PEDMODEL_MEDIC:
		if (ScriptParams[0] == PEDTYPE_EMERGENCY)
			ScriptParams[1] = PEDTYPE_EMERGENCY;
		break;
	case PEDMODEL_FIREMAN:
		if (ScriptParams[0] == PEDTYPE_FIREMAN)
			ScriptParams[1] = PEDTYPE_FIREMAN;
		break;
	default: break;
	}
	if (ScriptParams[0] == PEDTYPE_COP)
		pPed = new CCopPed((eCopType)ScriptParams[1], 0);
	else if (ScriptParams[0] == PEDTYPE_EMERGENCY || ScriptParams[0] == PEDTYPE_FIREMAN)
		pPed = new CEmergencyPed(ScriptParams[1]);
	else
		pPed = new CCivilianPed((ePedType)ScriptParams[0], ScriptParams[1]);
	pPed->SetCharCreatedBy(MISSION_CHAR);
	pPed->bRespondsToThreats = false;
	pPed->bAllowMedicsToReviveMe = false;
	pPed->bIsPlayerFriend = false;
	x = GET_FLOAT_PARAM(2);
	y = GET_FLOAT_PARAM(3);
	z = GET_FLOAT_PARAM(4);
	z = GetGroundZ(x, y, z);
	z += 1.0f;
	pos = CVector(x, y, z);
	pPed->SetPosition(pos);
	pPed->SetOrientation(0.0f, 0.0f, 0.0f);
	CTheScripts::ClearSpaceForMissionEntity(pos, pPed, this);
	if (m_bIsMissionScript)
		pPed->bIsStaticWaitingForCollision = true;
	CWorld::Add(pPed);
	pPed->m_nZoneLevel = gpTheZones->GetLevelFromPosition(&pos);
	InitMissionChar(pPed);
	ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPed);
	StoreParameters(&m_nIp, 1);
	if (m_bIsMissionScript)
		CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR, this);
	return 0;
}

// 3F DELETE_CHAR
int32
CRunningScript::CommandDeleteChar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (!pPed)
		return 0;
	if (pPed->IsPlayer())
		return 0;
	CTheScripts::RemoveThisPed(pPed);
	if (m_bIsMissionScript)
		CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CHAR, this, false);
	return 0;
}

// 43 GET_CHAR_COORDINATES
int32
CRunningScript::CommandGetCharCoordinates(int32 command)
{
	CPed *pPed;
	CVehicle *pVehicle;
	CVector pos;
	float x, y, z;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed->InVehicle())
		pVehicle = pPed->m_pMyVehicle;
	else
		pVehicle = nil;
	if (pVehicle)
		pos = pVehicle->GetPosition();
	else
		pos = pPed->GetPosition();
	ScriptParams[0] = *(int32 *)&pos.x;
	ScriptParams[1] = *(int32 *)&pos.y;
	ScriptParams[2] = *(int32 *)&pos.z;
	StoreParameters(&m_nIp, 3);
	return 0;
}

// Moves a ped, or its vehicle, with the peds that follow it; the name of the script is not used, name ours
void
SetCharCoordinates(
	CRunningScript *script, CPed *pPed, float x, float y, float z, const char *scriptName, bool bDontAddHeight)
{
	CVehicle *pVehicle;
	if (pPed->InVehicle())
		pVehicle = pPed->m_pMyVehicle;
	else
		pVehicle = nil;
	if (pVehicle) {
		if (!bDontAddHeight)
			z += pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
		if (pVehicle->GetVehicleType() == VEHICLE_TYPE_BOAT || pVehicle->GetVehicleType() == VEHICLE_TYPE_JETSKI) {
			pVehicle->Teleport(CVector(x, y, z));
			CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pVehicle, script);
		} else if (pVehicle->GetVehicleType() == VEHICLE_TYPE_BIKE) {
			pVehicle->Teleport(CVector(x, y, z));
			CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pVehicle, script);
		} else {
			pVehicle->Teleport(CVector(x, y, z));
			CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pVehicle, script);
		}
	} else {
		if (!bDontAddHeight)
			z += pPed->GetDistanceFromCentreOfMassToBaseOfModel();
		pPed->Teleport(CVector(x, y, z));
		CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pPed, script);
		for (int32 i = 0; i < pPed->m_numNearPeds; i++) {
			if (pPed->IsPlayer()) {
				if (pPed->m_nearPeds[i]->m_pedInObjective == pPed &&
					pPed->m_nearPeds[i]->m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION &&
					!pPed->m_nearPeds[i]->bIsFrozen) {
					CVector pos = pPed->m_nearPeds[i]->GetFormationPosition();
					CTheScripts::ClearSpaceForMissionEntity(pos, pPed->m_nearPeds[i], script);
					bool found = false;
					float groundZ = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, &found) + 1.0f;
					if (found) {
						pos.z = groundZ;
						if (CWorld::GetIsLineOfSightClear(
								pos, pPed->GetPosition(), true, false, false, true, false, false, false, false))
							pPed->m_nearPeds[i]->Teleport(pos);
					}
				} else if (pPed->m_nearPeds[i]->m_leader == pPed && !pPed->m_nearPeds[i]->bIsFrozen) {
					CVector pos;
					if (pPed->m_nearPeds[i]->m_pedFormation == FORMATION_UNDEFINED)
						pos = pPed->GetPosition() + pPed->m_nearPeds[i]->GetPosition();
					else
						pos = pPed->m_nearPeds[i]->GetFormationPosition();
					CTheScripts::ClearSpaceForMissionEntity(pos, pPed->m_nearPeds[i], script);
					bool found = false;
					float groundZ = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, &found) + 1.0f;
					if (found) {
						pos.z = groundZ;
						if (CWorld::GetIsLineOfSightClear(
								pos, pPed->GetPosition(), true, false, false, true, false, false, false, false))
							pPed->m_nearPeds[i]->Teleport(pos);
					}
				}
			} else if (pPed->m_nearPeds[i]->m_leader == pPed && !pPed->m_nearPeds[i]->bIsFrozen) {
				pPed->m_nearPeds[i]->Teleport(CVector(x, y, z));
				pPed->m_nearPeds[i]->PositionAnyPedOutOfCollision();
			}
		}
	}
}

// 44 SET_CHAR_COORDINATES
int32
CRunningScript::CommandSetCharCoordinates(int32 command)
{
	CPed *pPed;
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	CColStore::LoadCollision(CVector(x, y, z));
	z = GetGroundZ(x, y, z);
	SetCharCoordinates(this, pPed, x, y, z, m_abScriptName, false);
	return 0;
}

// 423 SET_CHAR_COORDINATES_NO_LOAD
// Sanny Builder library: SET_CHAR_COORDINATES_NO_OFFSET
int32
CRunningScript::CommandSetCharCoordinatesNoLoad(int32 command)
{
	CollectParameters(&m_nIp, 4);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	float x = GET_FLOAT_PARAM(1);
	float y = GET_FLOAT_PARAM(2);
	float z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	SetCharCoordinates(this, pPed, x, y, z, m_abScriptName, true);
	return 0;
}

// 45 IS_CHAR_STILL_ALIVE
int32
CRunningScript::CommandIsCharStillAlive(int32 command)
{
	CPed *pPed;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed) {
		if (pPed->IsPlayer())
			bResult = ((CPlayerPed *)pPed)->GetPlayerInfoForThisPlayerPed()->m_WBState != WBSTATE_WASTED;
		else if (pPed->GetPedState() == PED_DEAD || pPed->GetPedState() == PED_DIE)
			bResult = false;
		else
			bResult = true;
	} else
		bResult = false;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 46 IS_CHAR_IN_AREA_2D
int32
CRunningScript::CommandIsCharInArea2d(int32 command)
{
	CPed *pPed;
	CVehicle *pVehicle;
	bool bResult;
	CollectParameters(&m_nIp, 6);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed->InVehicle()) {
		pVehicle = pPed->m_pMyVehicle;
		if (IsVehicleNilOrWrecked(pVehicle))
			pVehicle = nil;
	} else
		pVehicle = nil;
	if (pVehicle)
		bResult = pVehicle->IsWithinArea(
					  GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4)) != false;
	else
		bResult =
			pPed->IsWithinArea(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4)) != false;
	UpdateCompareFlag(bResult != false);
	if (ScriptParams[5])
		CTheScripts::HighlightImportantArea((uint32)this + m_nIp, GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2),
			GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4), MAP_Z_NONE);
	return 0;
}

// 47 IS_CHAR_IN_AREA_3D
int32
CRunningScript::CommandIsCharInArea3d(int32 command)
{
	CPed *pPed;
	CVehicle *pVehicle;
	bool bResult;
	CollectParameters(&m_nIp, 8);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed->InVehicle()) {
		pVehicle = pPed->m_pMyVehicle;
		if (IsVehicleNilOrWrecked(pVehicle))
			pVehicle = nil;
	} else
		pVehicle = nil;
	if (pVehicle)
		bResult = pVehicle->IsWithinArea(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4),
					  GET_FLOAT_PARAM(5), GET_FLOAT_PARAM(6)) != false;
	else
		bResult = pPed->IsWithinArea(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4),
					  GET_FLOAT_PARAM(5), GET_FLOAT_PARAM(6)) != false;
	UpdateCompareFlag(bResult != false);
	if (ScriptParams[7])
		CTheScripts::HighlightImportantArea((uint32)this + m_nIp, GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2),
			GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5), (GET_FLOAT_PARAM(3) + GET_FLOAT_PARAM(6)) / 2);
	return 0;
}

// 7B STORE_CAR_CHAR_IS_IN
int32
CRunningScript::CommandStoreCarCharIsIn(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CVehicle *pCurrent = nil;
	if (pPed->InVehicle()) {
		pCurrent = pPed->m_pMyVehicle;
	}
	int handle = CPools::GetVehiclePool()->GetIndex(pCurrent);
	if (handle != CTheScripts::StoreVehicleIndex && m_bIsMissionScript) {
		CVehicle *pOld = CPools::GetVehiclePool()->GetAt(CTheScripts::StoreVehicleIndex);
		if (pOld) {
			CCarCtrl::RemoveFromInterestingVehicleList(pOld);
			if (pOld->VehicleCreatedBy == MISSION_VEHICLE && CTheScripts::StoreVehicleWasRandom) {
				pOld->VehicleCreatedBy = RANDOM_VEHICLE;
				pOld->bIsLocked = false;
				CCarCtrl::NumRandomCars++;
				CCarCtrl::NumMissionCars--;
				CTheScripts::MissionCleanUp.RemoveEntityFromList(
					CTheScripts::StoreVehicleIndex, CLEANUP_CAR, this, false);
			}
		}

		CTheScripts::StoreVehicleIndex = handle;
		switch (pCurrent->VehicleCreatedBy) {
		case RANDOM_VEHICLE:
			pCurrent->VehicleCreatedBy = MISSION_VEHICLE;
			CCarCtrl::NumMissionCars++;
			CCarCtrl::NumRandomCars--;
			CTheScripts::StoreVehicleWasRandom = true;
			CTheScripts::MissionCleanUp.AddEntityToList(CTheScripts::StoreVehicleIndex, CLEANUP_CAR, this);
			break;
		case PARKED_VEHICLE:
			pCurrent->VehicleCreatedBy = MISSION_VEHICLE;
			CCarCtrl::NumMissionCars++;
			CCarCtrl::NumParkedCars--;
			CTheScripts::StoreVehicleWasRandom = true;
			CTheScripts::MissionCleanUp.AddEntityToList(CTheScripts::StoreVehicleIndex, CLEANUP_CAR, this);
			break;
		case MISSION_VEHICLE:
		case PERMANENT_VEHICLE: CTheScripts::StoreVehicleWasRandom = false; break;
		default: break;
		}
	}
	ScriptParams[0] = CTheScripts::StoreVehicleIndex;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 7C IS_CHAR_IN_CAR
int32
CRunningScript::CommandIsCharInCar(int32 command)
{
	bool bResult;
	CPed *pPed;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	CVehicle *pActualVehicle = pPed->InVehicle() ? pPed->m_pMyVehicle : nil;
	bResult = false;
	if (pActualVehicle)
		bResult = pActualVehicle == pVehicle;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 7D IS_CHAR_IN_MODEL
int32
CRunningScript::CommandIsCharInModel(int32 command)
{
	bool bResult;
	CPed *pPed;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pVehicle = pPed->InVehicle() ? pPed->m_pMyVehicle : nil;
	bResult = false;
	if (pVehicle)
		bResult = pVehicle->GetModelIndex() == ScriptParams[1];
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 7E IS_CHAR_IN_ANY_CAR
int32
CRunningScript::CommandIsCharInAnyCar(int32 command)
{
	CPed *pPed;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed->InVehicle() && pPed->m_pMyVehicle)
		bResult = true;
	else
		bResult = false;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 9E ADD_AMMO_TO_CHAR
int32
CRunningScript::CommandAddAmmoToChar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 3);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->GrantAmmo((eWeaponType)ScriptParams[1], ScriptParams[2]);
	return 0;
}

// 9F IS_CHAR_DEAD
int32
CRunningScript::CommandIsCharDead(int32 command)
{
	bool bResult;
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed) {
		if (pPed->IsPlayer())
			bResult = ((CPlayerPed *)pPed)->GetPlayerInfoForThisPlayerPed()->m_WBState == WBSTATE_WASTED;
		else if (pPed->GetPedState() == PED_DEAD || pPed->GetPedState() == PED_DIE ||
			pPed->GetObjective() == OBJECTIVE_LEAVE_CAR_AND_DIE)
			bResult = true;
		else
			bResult = false;
	} else
		bResult = true;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// A1 SET_CHAR_THREAT_SEARCH
int32
CRunningScript::CommandSetCharThreatSearch(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->m_fearFlags |= ScriptParams[1];
	return 0;
}

// A4 CREATE_CHAR_INSIDE_CAR
int32
CRunningScript::CommandCreateCharInsideCar(int32 command)
{
	CVector pos;
	CPed *pPed;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 3);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	switch (ScriptParams[2]) {
	case PEDMODEL_COP:
		if (ScriptParams[1] == PEDTYPE_COP)
			ScriptParams[2] = COP_STREET;
		break;
	case PEDMODEL_COP2:
		if (ScriptParams[1] == PEDTYPE_COP)
			ScriptParams[2] = 6;
		break;
	case PEDMODEL_SWAT:
		if (ScriptParams[1] == PEDTYPE_COP)
			ScriptParams[2] = COP_SWAT;
		break;
	case PEDMODEL_FBI:
		if (ScriptParams[1] == PEDTYPE_COP)
			ScriptParams[2] = COP_FBI;
		break;
	case PEDMODEL_ARMY:
		if (ScriptParams[1] == PEDTYPE_COP)
			ScriptParams[2] = COP_ARMY;
		break;
	case PEDMODEL_MEDIC:
		if (ScriptParams[1] == PEDTYPE_EMERGENCY)
			ScriptParams[2] = PEDTYPE_EMERGENCY;
		break;
	case PEDMODEL_FIREMAN:
		if (ScriptParams[1] == PEDTYPE_FIREMAN)
			ScriptParams[2] = PEDTYPE_FIREMAN;
		break;
	default: break;
	}
	if (ScriptParams[1] == PEDTYPE_COP)
		pPed = new CCopPed((eCopType)ScriptParams[2], 0);
	else if (ScriptParams[1] == PEDTYPE_EMERGENCY || ScriptParams[1] == PEDTYPE_FIREMAN)
		pPed = new CEmergencyPed(ScriptParams[2]);
	else
		pPed = new CCivilianPed((ePedType)ScriptParams[1], ScriptParams[2]);
	if (pPed) {
		pPed->SetCharCreatedBy(MISSION_CHAR);
		pPed->bRespondsToThreats = false;
		pPed->bAllowMedicsToReviveMe = false;
		pPed->bIsPlayerFriend = false;
		if (pVehicle->bIsBus)
			pPed->bRenderPedInCar = false;
		pos = pVehicle->GetPosition();
		pPed->SetPosition(pos);
		pPed->SetOrientation(0.0f, 0.0f, 0.0f);
		pPed->SetMyVehicle(pVehicle);
		pVehicle->SetDriverPointer(pPed);
		pPed->SetInVehicle(true);
		pPed->SetPedState(PED_DRIVING);
		pVehicle->SetStatus(STATUS_PHYSICS);
		if (pVehicle->m_vehType != VEHICLE_TYPE_BOAT) {
			if (pVehicle->m_vehType != VEHICLE_TYPE_JETSKI)
				pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
		}
		pVehicle->bEngineOn = true;
		pPed->bUsesCollision = false;
		pPed->AddInCarAnims(pVehicle, true);
		pPed->m_nZoneLevel = gpTheZones->GetLevelFromPosition(&pos);
		CWorld::Add(pPed);
		InitMissionChar(pPed);
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPed);
		StoreParameters(&m_nIp, 1);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR, this);
	} else {
		ScriptParams[0] = -1;
		StoreParameters(&m_nIp, 1);
	}
	return 0;
}

// B0 IS_CHAR_IN_ZONE
int32
CRunningScript::CommandIsCharInZone(int32 command)
{
	CVector pos;
	CPed *pPed;
	int32 zone;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	char *label = GetTextParam();
	zone = gpTheZones->FindZoneByLabelAndReturnIndex(label, ZONE_DEFAULT);
	if (pPed->InVehicle() && pPed->m_pMyVehicle)
		pos = pPed->m_pMyVehicle->GetPosition();
	else
		pos = pPed->GetPosition();
	UpdateCompareFlag(gpTheZones->PointLiesWithinZone(&pos, gpTheZones->GetNavigationZone(zone)) != false);
	return 0;
}

// CE GET_CHAR_HEADING
int32
CRunningScript::CommandGetCharHeading(int32 command)
{
	CPed *pPed;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pVehicle = pPed->InVehicle() ? pPed->m_pMyVehicle : nil;
	float angle;
	if (pVehicle)
		angle = RADTODEG(pVehicle->GetForward().Heading());
	else
		angle = RADTODEG(pPed->GetForward().Heading());
	float deg = angle;
	if (deg < 0.0f)
		deg += 360.0f;
	if (deg > 360.0f)
		deg -= 360.0f;
	SET_FLOAT_PARAM(0, deg);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// CF SET_CHAR_HEADING
int32
CRunningScript::CommandSetCharHeading(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (!GetVehicleOfPed(pPed)) {
		pPed->m_fRotationDest = pPed->m_fRotationCur = DEGTORAD(GET_FLOAT_PARAM(1));
		pPed->SetHeading(DEGTORAD(GET_FLOAT_PARAM(1)));
	}
	return 0;
}

// 0D4 IS_CHAR_TOUCHING_OBJECT
int32
CRunningScript::CommandIsCharTouchingObject(int32 command)
{
	CPed *pPed;
	bool bResult;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
	if (pPed->InVehicle() && pPed->m_pMyVehicle)
		bResult = pPed->m_pMyVehicle->GetHasCollidedWith(pObject) != false;
	else
		bResult = pPed->GetHasCollidedWith(pObject) != false;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// D5 SET_CHAR_AMMO
int32
CRunningScript::CommandSetCharAmmo(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->SetAmmo((eWeaponType)ScriptParams[1], ScriptParams[2]);
	return 0;
}

// D7 IS_CHAR_HEALTH_GREATER
int32
CRunningScript::CommandIsCharHealthGreater(int32 command)
{
	bool bResult;
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bResult = false;
	if (pPed->m_fHealth > ScriptParams[1])
		bResult = true;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// F6 IS_CHAR_IN_AREA_ON_FOOT_2D, F7 IS_CHAR_IN_AREA_IN_CAR_2D, F8 IS_CHAR_STOPPED_IN_AREA_2D, F9
// IS_CHAR_STOPPED_IN_AREA_ON_FOOT_2D, FA IS_CHAR_STOPPED_IN_AREA_IN_CAR_2D, FB IS_CHAR_IN_AREA_ON_FOOT_3D, FC
// IS_CHAR_IN_AREA_IN_CAR_3D, FD IS_CHAR_STOPPED_IN_AREA_3D, FE IS_CHAR_STOPPED_IN_AREA_ON_FOOT_3D, FF
// IS_CHAR_STOPPED_IN_AREA_IN_CAR_3D
int32
CRunningScript::CommandIsCharInAreaOnFoot2d(int32 command)
{
	CharInAreaCheckCommand(command, &m_nIp);
	return 0;
}

// 106 GIVE_WEAPON_TO_CHAR
int32
CRunningScript::CommandGiveWeaponToChar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 3);
	bool bInVehicle = false;
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->SetCurrentWeapon(pPed->GiveWeapon((eWeaponType)ScriptParams[1], ScriptParams[2]));
	if (pPed->InVehicle())
		bInVehicle = pPed->m_pMyVehicle != nil;
	if (!pPed->bPlaysAnim414) {
		if (pPed->InVehicle() && pPed->m_pMyVehicle && pPed->m_pMyVehicle->IsDriver(pPed))
			pPed->RemoveWeaponModel(
				CWeaponInfo::GetWeaponInfo(pPed->m_weapons[pPed->m_currentWeapon].m_eWeaponType)->m_nModelId);
		else if (!bInVehicle && !pPed->IsPlayer()) {
			CWeaponInfo::GetWeaponInfo(pPed->m_weapons[pPed->m_currentWeapon].m_eWeaponType);
			if (pPed->m_weapons[pPed->m_currentWeapon].IsType2Handed()) {
				pPed->SetVehicleAnim(nil);
				pPed->RestartNonPartialAnims();
				RslAnimBlendElementGroupRemoveAllAssociations(pPed->GetClump());
				pPed->m_animGroup = ASSOCGRP_PLAYER2ARMED;
				pPed->AddAnimation(pPed->GetClump(), ASSOCGRP_PLAYER2ARMED, ANIM_STD_IDLE);
			} else {
				pPed->SetVehicleAnim(nil);
				pPed->RestartNonPartialAnims();
				RslAnimBlendElementGroupRemoveAllAssociations(pPed->GetClump());
				pPed->m_animGroup = ASSOCGRP_STD;
				pPed->AddAnimation(pPed->GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE);
			}
		}
	}
	return 0;
}

// 10B SET_CURRENT_CHAR_WEAPON
int32
CRunningScript::CommandSetCurrentCharWeapon(int32 command)
{
	CPed *pPed;
	uint32 i;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] == 0) {
		pPed->SetCurrentWeapon(0);
		if (pPed->GetPedState() != PED_DRIVING) {
			RslAnimBlendElementGroupGetAssociation(pPed->GetClump(), ANIM_STD_IDLE);
			if (pPed->m_animGroup != ASSOCGRP_STD) {
				pPed->SetVehicleAnim(nil);
				pPed->RestartNonPartialAnims();
				RslAnimBlendElementGroupRemoveAllAssociations(pPed->GetClump());
				pPed->m_animGroup = ASSOCGRP_STD;
				pPed->AddAnimation(pPed->GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE);
			}
		}
	} else {
		for (i = 0; i < TOTAL_WEAPON_SLOTS; i++) {
			if (pPed->m_weapons[i].GetWeaponType() == *(uint32 *)&ScriptParams[1])
				pPed->SetCurrentWeapon(i);
		}
	}
	return 0;
}

// 10F TURN_CHAR_TO_FACE_COORD
int32
CRunningScript::CommandTurnCharToFaceCoord(int32 command)
{
	CVector dir;
	CVector pos;
	CPed *pPed;
	CVehicle *pVehicle;
	float x, y;
	CollectParameters(&m_nIp, 4);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed->InVehicle() && pPed->m_pMyVehicle) {
		pVehicle = pPed->m_pMyVehicle;
		pos = pVehicle->GetPosition();
	} else {
		pVehicle = nil;
		pos = pPed->GetPosition();
	}
	dir = pos - CVector(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3));
	float heading = CGeneral::GetATanOfXY(dir.x, dir.y);
	heading += HALFPI;
	if (heading > TWOPI)
		heading -= TWOPI;
	if (!pVehicle) {
		pPed->m_fRotationCur = heading;
		pPed->m_fRotationDest = heading;
		pPed->SetHeading(heading);
	}
	return 0;
}

// 112 MARK_CHAR_AS_NO_LONGER_NEEDED
int32
CRunningScript::CommandMarkCharAsNoLongerNeeded(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed) {
		CTheScripts::CleanUpThisPed(pPed, false, this);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CHAR, this, false);
	}
	return 0;
}

// 115 DONT_REMOVE_CHAR
int32
CRunningScript::CommandDontRemoveChar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed) {
		pPed->SetCharCreatedBy(MISSION_CHAR);
		CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CHAR, this, false);
	}
	return 0;
}

// 118 CREATE_CHAR_AS_PASSENGER
int32
CRunningScript::CommandCreateCharAsPassenger(int32 command)
{
	CVector pos;
	CPed *pPed;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 4);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	switch (ScriptParams[2]) {
	case PEDMODEL_COP:
		if (ScriptParams[1] == PEDTYPE_COP)
			ScriptParams[2] = COP_STREET;
		break;
	case PEDMODEL_COP2:
		if (ScriptParams[1] == PEDTYPE_COP)
			ScriptParams[2] = 6;
		break;
	case PEDMODEL_SWAT:
		if (ScriptParams[1] == PEDTYPE_COP)
			ScriptParams[2] = COP_SWAT;
		break;
	case PEDMODEL_FBI:
		if (ScriptParams[1] == PEDTYPE_COP)
			ScriptParams[2] = COP_FBI;
		break;
	case PEDMODEL_ARMY:
		if (ScriptParams[1] == PEDTYPE_COP)
			ScriptParams[2] = COP_ARMY;
		break;
	case PEDMODEL_MEDIC:
		if (ScriptParams[1] == PEDTYPE_EMERGENCY)
			ScriptParams[2] = PEDTYPE_EMERGENCY;
		break;
	case PEDMODEL_FIREMAN:
		if (ScriptParams[1] == PEDTYPE_FIREMAN)
			ScriptParams[2] = PEDTYPE_FIREMAN;
		break;
	default: break;
	}
	if (ScriptParams[1] == PEDTYPE_COP)
		pPed = new CCopPed((eCopType)ScriptParams[2], 0);
	else if (ScriptParams[1] == PEDTYPE_EMERGENCY || ScriptParams[1] == PEDTYPE_FIREMAN)
		pPed = new CEmergencyPed(ScriptParams[2]);
	else
		pPed = new CCivilianPed((ePedType)ScriptParams[1], ScriptParams[2]);
	if (pPed) {
		pPed->SetCharCreatedBy(MISSION_CHAR);
		pPed->bRespondsToThreats = false;
		pPed->bAllowMedicsToReviveMe = false;
		pPed->bIsPlayerFriend = false;
		if (pVehicle->bIsBus)
			pPed->bRenderPedInCar = false;
		pos = pVehicle->GetPosition();
		pPed->SetPosition(pos);
		pPed->SetOrientation(0.0f, 0.0f, 0.0f);
		pPed->m_nZoneLevel = gpTheZones->GetLevelFromPosition(&pos);
		CWorld::Add(pPed);
		if (ScriptParams[3] < 0)
			pVehicle->AddPassenger(pPed);
		else
			pVehicle->AddPassenger(pPed, ScriptParams[3]);
		pPed->SetMyVehicle(pVehicle);
		pPed->SetInVehicle(true);
		pPed->SetPedState(PED_DRIVING);
		pPed->bUsesCollision = false;
		pPed->AddInCarAnims(pVehicle, false);
		InitMissionChar(pPed);
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPed);
		StoreParameters(&m_nIp, 1);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR, this);
	} else {
		ScriptParams[0] = -1;
		StoreParameters(&m_nIp, 1);
	}
	return 0;
}

// 119 SET_CHAR_AS_LEADER
int32
CRunningScript::CommandSetCharAsLeader(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->SetObjective(OBJECTIVE_SET_LEADER, pTarget);
	return 0;
}

// 11A LEAVE_GROUP
int32
CRunningScript::CommandLeaveGroup(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->ClearLeader();
	return 0;
}

// 11C ADD_ROUTE_POINT
int32
CRunningScript::CommandAddRoutePoint(int32 command)
{
	CollectParameters(&m_nIp, 4);
	CRouteNode::AddRoutePoint(ScriptParams[0], GET_VECTOR_PARAM(1));
	return 0;
}

// 127 CLEAR_CHAR_THREAT_SEARCH
int32
CRunningScript::CommandClearCharThreatSearch(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->m_fearFlags = 0;
	pPed->SetScriptTarget(nil);
	return 0;
}

// 13E TURN_CHAR_TO_FACE_CHAR
int32
CRunningScript::CommandTurnCharToFaceChar(int32 command)
{
	CVector dir, sourcePos, targetPos;
	CPed *pPed;
	CVehicle *pVehicle;
	float x, y;
	float angle;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed *pTargetPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	if (pPed->InVehicle() && pPed->m_pMyVehicle) {
		pVehicle = pPed->m_pMyVehicle;
		sourcePos = pVehicle->GetPosition();
	} else {
		pVehicle = nil;
		sourcePos = pPed->GetPosition();
	}
	if (pTargetPed->InVehicle() && pTargetPed->m_pMyVehicle)
		targetPos = pTargetPed->m_pMyVehicle->GetPosition();
	else
		targetPos = pTargetPed->GetPosition();
	dir = sourcePos - targetPos;
	angle = CGeneral::GetATanOfXY(dir.x, dir.y) + HALFPI;
	if (angle > TWOPI)
		angle -= TWOPI;
	if (!pVehicle) {
		pPed->m_fRotationCur = angle;
		pPed->m_fRotationDest = angle;
		pPed->SetHeading(angle);
	}
	return 0;
}

// 14B SET_CHAR_HEALTH
int32
CRunningScript::CommandSetCharHealth(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] == 0) {
		if (pPed->InVehicle() && pPed->m_pMyVehicle) {
			pPed->SetDead();
			if (!pPed->IsPlayer())
				pPed->FlagToDestroyWhenNextProcessed();
		} else
			pPed->SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f, false);
	} else
		pPed->m_fHealth = ScriptParams[1];
	return 0;
}

// 14D GET_CHAR_HEALTH
int32
CRunningScript::CommandGetCharHealth(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = pPed->m_fHealth;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 153 CHAR_LOOK_AT_CHAR_ALWAYS
int32
CRunningScript::CommandCharLookAtCharAlways(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed *pTargetPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->SetLookFlag(pTargetPed, true, true, false);
	pPed->SetLookTimer(60000);
	pPed->bKeepsLooking = true;
	return 0;
}

// 154 STOP_CHAR_LOOKING
int32
CRunningScript::CommandStopCharLooking(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bKeepsLooking = false;
	pPed->ClearLookFlag();
	pPed->bKeepTryingToLook = false;
	if (pPed->GetPedState() == PED_LOOK_HEADING || pPed->GetPedState() == PED_LOOK_ENTITY)
		pPed->RestorePreviousState();
	return 0;
}

// 15D SET_CHAR_PERSONALITY
int32
CRunningScript::CommandSetCharPersonality(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->SetPedStats((ePedStats)ScriptParams[1]);
	return 0;
}

// 15F SET_ANIM_GROUP_FOR_CHAR
int32
CRunningScript::CommandSetAnimGroupForChar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->m_animGroup = (AssocGroupId)ScriptParams[1];
	pPed->bKeepsOwnAnimGroup = false;
	return 0;
}

// 1A4 SET_CHAR_HEED_THREATS
int32
CRunningScript::CommandSetCharHeedThreats(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPed->SetRespondsToThreats(true);
	else
		pPed->SetRespondsToThreats(false);
	return 0;
}

// 1AC IS_CHAR_STOPPED
int32
CRunningScript::CommandIsCharStopped(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag((CTheScripts::IsPedStopped(pPed, this)) != false);
	return 0;
}

// 1AF SET_CHAR_ONLY_DAMAGED_BY_PLAYER
int32
CRunningScript::CommandSetCharOnlyDamagedByPlayer(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPed->bOnlyDamagedByPlayer = true;
	else
		pPed->bOnlyDamagedByPlayer = false;
	return 0;
}

// 1B1 SET_CHAR_PROOFS
int32
CRunningScript::CommandSetCharProofs(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 6);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPed->bBulletProof = true;
	else
		pPed->bBulletProof = false;
	if (ScriptParams[2] != 0)
		pPed->bFireProof = true;
	else
		pPed->bFireProof = false;
	if (ScriptParams[3] != 0)
		pPed->bExplosionProof = true;
	else
		pPed->bExplosionProof = false;
	if (ScriptParams[4] != 0)
		pPed->bCollisionProof = true;
	else
		pPed->bCollisionProof = false;
	if (ScriptParams[5] != 0)
		pPed->bMeleeProof = true;
	else
		pPed->bMeleeProof = false;
	return 0;
}

// 1B8 IS_CHAR_ON_SCREEN
int32
CRunningScript::CommandIsCharOnScreen(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CVector center = pPed->GetBoundCentre();
	UpdateCompareFlag(TheCamera.IsSphereVisible(center, pPed->GetBoundRadius()) != false);
	return 0;
}

// 1C1 IS_PLAYER_SHOOTING_IN_AREA
int32
CRunningScript::CommandIsPlayerShootingInArea(int32 command)
{
	bool bResult;
	CollectParameters(&m_nIp, 6);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bResult = pPed->bIsShooting &&
		pPed->IsWithinArea(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4));
	UpdateCompareFlag(bResult != false);
	if (ScriptParams[5])
		CTheScripts::HighlightImportantArea((uint32)this + m_nIp, GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2),
			GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4), MAP_Z_NONE);
	return 0;
}

// 1C2 IS_CURRENT_CHAR_WEAPON
int32
CRunningScript::CommandIsCurrentCharWeapon(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(pPed->GetWeapon()->m_eWeaponType == ScriptParams[1]);
	return 0;
}

// 1C4 GET_RANDOM_CHAR_IN_AREA
int32
CRunningScript::CommandGetRandomCharInArea(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 7);
	int32 handle = -1;
	float infX = GET_FLOAT_PARAM(0);
	float infY = GET_FLOAT_PARAM(1);
	float supX = GET_FLOAT_PARAM(2);
	float supY = GET_FLOAT_PARAM(3);
	int32 i = CPools::GetPedPool()->GetSize();
	float playerZ = FindPlayerCoors().z;
	while (i-- && handle == -1) {
		pPed = CPools::GetPedPool()->GetSlot(i);
		if (!pPed)
			continue;
		if (CPools::GetPedPool()->GetIndex(pPed) == CTheScripts::LastRandomPedId)
			continue;
		if (pPed->CharCreatedBy != RANDOM_CHAR)
			continue;
		if (!pPed->IsPedInControl())
			continue;
		if (pPed->bRemoveFromWorld == true)
			continue;
		if (pPed->bFadeOut)
			continue;
		if (pPed->m_nWaitState != WAITSTATE_FALSE)
			continue;
		if (!ThisIsAValidRandomPed(pPed->m_nPedType, ScriptParams[4], ScriptParams[5], ScriptParams[6]))
			continue;
		if (!pPed->IsWithinArea(infX, infY, supX, supY))
			continue;
		if (playerZ - PED_FIND_Z_OFFSET <= pPed->GetPosition().z &&
			pPed->GetPosition().z <= playerZ + PED_FIND_Z_OFFSET) {
			handle = CPools::GetPedPool()->GetIndex(pPed);
			CTheScripts::LastRandomPedId = handle;
			pPed->SetCharCreatedBy(MISSION_CHAR);
			pPed->bRespondsToThreats = false;
			if (m_bIsMissionScript)
				CTheScripts::MissionCleanUp.AddEntityToList(handle, CLEANUP_CHAR, this);
		}
	}
	ScriptParams[0] = handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 1C5 GET_RANDOM_CHAR_IN_ZONE
int32
CRunningScript::CommandGetRandomCharInZone(int32 command)
{
	CVector pedPos;
	CPed *pPed;
	float z;
	char *label = GetTextParam();
	int32 zone = gpTheZones->FindZoneByLabelAndReturnIndex(label, ZONE_DEFAULT);
	CZone *pZone = gpTheZones->GetNavigationZone(zone);
	CollectParameters(&m_nIp, 3);
	int32 handle = -1;
	int32 i = CPools::GetPedPool()->GetSize();
	float playerZ = FindPlayerCoors().z;
	while (i-- && handle == -1) {
		pPed = CPools::GetPedPool()->GetSlot(i);
		if (!pPed)
			continue;
		if (CPools::GetPedPool()->GetIndex(pPed) == CTheScripts::LastRandomPedId)
			continue;
		if (pPed->CharCreatedBy != RANDOM_CHAR)
			continue;
		if (!pPed->IsPedInControl())
			continue;
		if (pPed->bRemoveFromWorld == true)
			continue;
		if (pPed->bFadeOut)
			continue;
		if (pPed->m_nWaitState != WAITSTATE_FALSE)
			continue;
		if (!ThisIsAValidRandomPed(pPed->m_nPedType, ScriptParams[0], ScriptParams[1], ScriptParams[2]))
			continue;
		if (pPed->bIsLeader || pPed->m_leader)
			continue;
		pedPos = pPed->GetPosition();
		z = pedPos.z;
		if (!gpTheZones->PointLiesWithinZone(&pedPos, pZone))
			continue;
		if (playerZ - PED_FIND_Z_OFFSET <= z && z <= playerZ + PED_FIND_Z_OFFSET) {
			handle = CPools::GetPedPool()->GetIndex(pPed);
			CTheScripts::LastRandomPedId = handle;
			pPed->SetCharCreatedBy(MISSION_CHAR);
			pPed->bRespondsToThreats = false;
			if (m_bIsMissionScript)
				CTheScripts::MissionCleanUp.AddEntityToList(handle, CLEANUP_CHAR, this);
		}
	}
	ScriptParams[0] = handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 1C7 IS_CHAR_SHOOTING
int32
CRunningScript::CommandIsCharShooting(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bool flag = true;
	if (!pPed->bIsShooting)
		flag = false;
	UpdateCompareFlag(flag);
	return 0;
}

// 1C9 SET_CHAR_ACCURACY
int32
CRunningScript::CommandSetCharAccuracy(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->m_wepAccuracy = Min(100.0f, (uint8)ScriptParams[1] * 1.25f);
	return 0;
}

// 1D0 IS_CHAR_MODEL
int32
CRunningScript::CommandIsCharModel(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(pPed->GetModelIndex() == ScriptParams[1]);
	return 0;
}

// 1EC SET_CHAR_RUNNING
int32
CRunningScript::CommandSetCharRunning(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPed->bIsRunning = true;
	else
		pPed->bIsRunning = false;
	return 0;
}

// 1EE HAS_CHAR_BEEN_DAMAGED_BY_WEAPON
int32
CRunningScript::CommandHasCharBeenDamagedByWeapon(int32 command)
{
	bool bResult;
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bResult = false;
	if (pPed) {
		if (ScriptParams[1] == WEAPONTYPE_ANYMELEE || ScriptParams[1] == WEAPONTYPE_ANYWEAPON)
			bResult = CheckDamagedWeaponType(pPed->m_nLastWeaponToDamage, ScriptParams[1]) != 0;
		else if (pPed->m_nLastWeaponToDamage == ScriptParams[1])
			bResult = true;
		else
			bResult = false;
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 1F0 IS_CHAR_IN_CHARS_GROUP
int32
CRunningScript::CommandIsCharInCharsGroup(int32 command)
{
	bool bResult;
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed *pLeader = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	bResult = false;
	if (pPed->m_leader == pLeader && !pPed->bWaitForLeaderToComeCloser)
		bResult = true;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 1F1 EXPLODE_CHAR_HEAD
int32
CRunningScript::CommandExplodeCharHead(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->InflictDamage(nil, WEAPONTYPE_SNIPERRIFLE, 1000.0f, PEDPIECE_HEAD, 0);
	return 0;
}

// 1FD SET_CHAR_BLEEDING
int32
CRunningScript::CommandSetCharBleeding(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPed->bPedIsBleeding = true;
	else
		pPed->bPedIsBleeding = false;
	return 0;
}

// 200 SET_CHAR_VISIBLE
int32
CRunningScript::CommandSetCharVisible(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0) {
		pPed->bIsVisible = true;
		pPed->bIsHidden = false;
	} else {
		pPed->bIsVisible = false;
		pPed->bIsHidden = true;
	}
	return 0;
}

// 20D REMOVE_CHAR_ELEGANTLY
int32
CRunningScript::CommandRemoveCharElegantly(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed) {
		if (!pPed->IsPlayer() && pPed->CharCreatedBy == MISSION_CHAR) {
			if (pPed->InVehicle() && pPed->m_pMyVehicle)
				CTheScripts::RemoveThisPed(pPed);
			else {
				pPed->SetCharCreatedBy(RANDOM_CHAR);
				pPed->SetRespondsToThreats(true);
				pPed->bScriptObjectiveCompleted = false;
				pPed->ClearLeader();
				pPed->bFadeOut = true;
				CWorld::RemoveReferencesToDeletedObject(pPed);
			}
		}
		if (!pPed->IsPlayer() && m_bIsMissionScript)
			CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CHAR, this, false);
	}
	return 0;
}

// 20E SET_CHAR_STAY_IN_SAME_PLACE
int32
CRunningScript::CommandSetCharStayInSamePlace(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPed->SetStayInSamePlace(true);
	else
		pPed->SetStayInSamePlace(false);
	return 0;
}

// 20F DRESS_CHAR
int32
CRunningScript::CommandDressChar(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	char *name = GetTextParam();
	for (uint8 i = 0; name[i]; i++) {
		if (name[i] >= 'A' && name[i] <= 'Z')
			name[i] += 'a' - 'A';
	}
	pPed->Undress(name);
	CTimer::Stop();
	CStreaming::LoadAllRequestedModels(false);
	CTimer::Update();
	pPed->Dress();
	return 0;
}

// 213 ADD_ARMOUR_TO_CHAR
int32
CRunningScript::CommandAddArmourToChar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->m_fArmour += ScriptParams[1];
	if (pPed->IsPlayer())
		pPed->m_fArmour = FMin(((CPlayerPed *)pPed)->GetPlayerInfoForThisPlayerPed()->m_nMaxArmour, pPed->m_fArmour);
	else
		pPed->m_fArmour = FMin(100.0f, pPed->m_fArmour);
	pPed->m_fArmour = FMax(0.0f, pPed->m_fArmour);
	return 0;
}

// 216 WARP_CHAR_FROM_CAR_TO_COORD
int32
CRunningScript::CommandWarpCharFromCarToCoord(int32 command)
{
	CPed *pPed;
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	if (pPed->InVehicle() && pPed->m_pMyVehicle) {
		if (pPed->m_pMyVehicle->bIsBus)
			pPed->bRenderPedInCar = true;
		if (pPed->m_pMyVehicle->pDriver == pPed) {
			pPed->m_pMyVehicle->RemoveDriver();
			pPed->m_pMyVehicle->SetStatus(STATUS_ABANDONED);
			pPed->m_pMyVehicle->bEngineOn = false;
			pPed->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
			pPed->m_pMyVehicle->SetMoveSpeed(0.0f, 0.0f, -0.00001f);
			pPed->m_pMyVehicle->GetTurnSpeed() = CVector(0.0f, 0.0f, 0.0f);
		} else {
			pPed->m_pMyVehicle->RemovePassenger(pPed);
		}
		if (pPed->m_vehDoor) {
			eDoors door;
			switch (pPed->m_vehDoor) {
			case CAR_DOOR_LR: door = DOOR_REAR_LEFT; break;
			case CAR_DOOR_RF: door = DOOR_FRONT_RIGHT; break;
			case CAR_DOOR_RR: door = DOOR_REAR_RIGHT; break;
			case CAR_DOOR_LF:
			default: door = DOOR_FRONT_LEFT; break;
			}
			if (pPed->GetPedState() == PED_EXIT_CAR || pPed->GetPedState() == PED_DRAG_FROM_CAR ||
				!pPed->m_pMyVehicle->IsDoorClosed(door)) {
				int32 flags = 0;
				if (pPed->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
					if (pPed->m_vehDoor == CAR_DOOR_LF || pPed->m_vehDoor == CAR_DOOR_RF ||
						pPed->m_vehDoor == CAR_WINDSCREEN)
						flags = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
					else if (pPed->m_vehDoor == CAR_DOOR_LR || pPed->m_vehDoor == CAR_DOOR_RR)
						flags = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
				} else {
					switch (pPed->m_vehDoor) {
					case CAR_DOOR_LF:
						flags = pPed->m_pMyVehicle->m_nNumMaxPassengers != 0 ? CAR_DOOR_FLAG_LF
																			 : CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR;
						break;
					case CAR_DOOR_LR:
						flags = pPed->m_pMyVehicle->m_nNumMaxPassengers != 0 ? CAR_DOOR_FLAG_LR
																			 : CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR;
						break;
					case CAR_DOOR_RF: flags = CAR_DOOR_FLAG_RF; break;
					case CAR_DOOR_RR: flags = CAR_DOOR_FLAG_RR; break;
					}
				}
				pPed->m_pMyVehicle->m_nGettingOutFlags &= ~flags;
				pPed->m_pMyVehicle->ProcessOpenDoor(pPed->m_vehDoor, ANIM_STD_NUM, 0.0f);
			}
		}
	}
	pPed->RemoveInCarAnims(true);
	pPed->SetInVehicle(false);
	pPed->SetPedState(PED_IDLE);
	pPed->SetLastPedState(PED_NONE);
	pPed->SetMyVehicle(nil);
	pPed->SetUsesCollision(true);
	pPed->SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
	pPed->ReplaceWeaponWhenExitingVehicle();
	if (pPed->GetVehicleAnim())
		pPed->GetVehicleAnim()->blendDelta = -1000.0f;
	pPed->SetVehicleAnim(nil);
	pPed->RestartNonPartialAnims();
	pPed->SetMoveState(PEDMOVE_NONE);
	CAnimManager::Instance()->BlendAnimation(pPed->GetClump(), pPed->m_animGroup, ANIM_STD_IDLE, 1000.0f);
	z += pPed->GetDistanceFromCentreOfMassToBaseOfModel();
	pPed->Teleport(CVector(x, y, z));
	CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pPed, this);
	return 0;
}

// 218 HAS_CHAR_SPOTTED_CHAR
int32
CRunningScript::CommandHasCharSpottedChar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	UpdateCompareFlag(pPed->OurPedCanSeeThisOne(pTarget, true) != false);
	return 0;
}

// 21C WARP_CHAR_INTO_CAR
int32
CRunningScript::CommandWarpCharIntoCar(int32 command)
{
	CPed *pPed;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	pPed->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, pVehicle);
	pPed->WarpPedIntoCar(pVehicle);
	pPed->RestorePreviousObjective();
	return 0;
}

// 220 SET_CHAR_WAIT_STATE
int32
CRunningScript::CommandSetCharWaitState(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 3);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	int32 time = ScriptParams[2];
	if (pPed) {
		if (time < 0)
			pPed->SetWaitState((eWaitState)ScriptParams[1], nil, false, false);
		else
			pPed->SetWaitState((eWaitState)ScriptParams[1], &time, false, false);
	}
	return 0;
}

// 222 CREATE_RANDOM_CHAR
int32
CRunningScript::CommandCreateRandomChar(int32 command)
{
	CVector pos;
	CZoneInfo zoneinfo;
	CVector playerPos;
	CPed *pPed;
	float x, y, z;
	CollectParameters(&m_nIp, 3);
	playerPos = CWorld::Players[CWorld::PlayerInFocus].GetPos();
	gpTheZones->GetZoneInfoForTimeOfDay(&playerPos, &zoneinfo);
	int mi;
	ePedType pedtype = PEDTYPE_COP;
	uint16 attempt = 0;
	do {
		mi = CPopulation::ChooseCivilianOccupation(zoneinfo.pedGroup);
		if (CModelInfo::GetModelInfo(mi)->GetRslObject())
			pedtype = (ePedType)((CPedModelInfo *)(CModelInfo::GetModelInfo(mi)))->m_pedType;
		attempt++;
		if (pedtype == PEDTYPE_CIVMALE || pedtype == PEDTYPE_CIVFEMALE)
			break;
	} while (attempt < 5);
	if (!CModelInfo::GetModelInfo(mi)->GetRslObject()) {
		mi = PEDMODEL_MALE01;
		pedtype = (ePedType)((CPedModelInfo *)(CModelInfo::GetModelInfo(mi)))->m_pedType;
	}
	pPed = new CCivilianPed(pedtype, mi);
	if (pPed) {
		pPed->SetCharCreatedBy(MISSION_CHAR);
		pPed->bRespondsToThreats = false;
		pPed->bAllowMedicsToReviveMe = false;
		pPed->bIsPlayerFriend = false;
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		z = GetGroundZ(x, y, z);
		z += 1.0f;
		pos = CVector(x, y, z);
		pPed->SetPosition(pos);
		pPed->SetOrientation(0.0f, 0.0f, 0.0f);
		CTheScripts::ClearSpaceForMissionEntity(pos, pPed, this);
		pPed->m_nZoneLevel = gpTheZones->GetLevelFromPosition(&pos);
		if (m_bIsMissionScript)
			pPed->bIsStaticWaitingForCollision = true;
		CWorld::Add(pPed);
		InitMissionChar(pPed);
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPed);
		StoreParameters(&m_nIp, 1);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR, this);
	} else {
		ScriptParams[0] = -1;
		StoreParameters(&m_nIp, 1);
	}
	return 0;
}

// 232 SET_CHAR_CANT_BE_DRAGGED_OUT
int32
CRunningScript::CommandSetCharCantBeDraggedOut(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPed->bDontDragMeOutCar = true;
	else
		pPed->bDontDragMeOutCar = false;
	return 0;
}

// 237 IS_CHAR_MALE
int32
CRunningScript::CommandIsCharMale(int32 command)
{
	CPed *pPed;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bResult = false;
	if (!pPed->IsFemale())
		bResult = true;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 23E REMOVE_ROUTE
int32
CRunningScript::CommandRemoveRoute(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CRouteNode::RemoveRoute(ScriptParams[0]);
	return 0;
}

// 24B STORE_CAR_CHAR_IS_IN_NO_SAVE
int32
CRunningScript::CommandStoreCarCharIsInNoSave(int32 command)
{
	CVehicle *pVehicle;
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pVehicle = pPed->InVehicle() ? pPed->m_pMyVehicle : nil;
	ScriptParams[0] = CPools::GetVehiclePool()->GetIndex(pVehicle);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 264 SET_PED_DENSITY_MULTIPLIER
int32
CRunningScript::CommandSetPedDensityMultiplier(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPopulation::PedDensityMultiplier = GET_FLOAT_PARAM(0);
	return 0;
}

// 265 FORCE_RANDOM_PED_TYPE
int32
CRunningScript::CommandForceRandomPedType(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPopulation::m_AllRandomPedsThisType = ScriptParams[0];
	return 0;
}

// 26A IS_CHAR_IN_CONTROL
int32
CRunningScript::CommandIsCharInControl(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(pPed->IsPedInControl() != false);
	return 0;
}

// 271 SET_THREAT_FOR_PED_TYPE
int32
CRunningScript::CommandSetThreatForPedType(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPedType::AddThreat(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 272 CLEAR_THREAT_FOR_PED_TYPE
int32
CRunningScript::CommandClearThreatForPedType(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPedType::RemoveThreat(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 4C3 CLEAR_THREATS_OF_PED_TYPE
// name: Sanny Builder library
int32
CRunningScript::CommandClearAllThreatsForPedType(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPedType::SetThreats(ScriptParams[0], 0);
	return 0;
}

// 276 SET_CHARS_CHATTING
int32
CRunningScript::CommandSetCharsChatting(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 3);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed *pPed2 = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->SetChat(pPed2, ScriptParams[2]);
	pPed2->SetChat(pPed, ScriptParams[2]);
	return 0;
}

// 278 SET_CHAR_MONEY
int32
CRunningScript::CommandSetCharMoney(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->m_nPedMoney = ScriptParams[1];
	pPed->bMoneyHasBeenGivenByScript = true;
	return 0;
}

// 285 SET_CHAR_USE_PEDNODE_SEEK
int32
CRunningScript::CommandSetCharUsePednodeSeek(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0) {
		pPed->ClearNextPathNode();
		pPed->bUsePedNodeSeek = true;
		pPed->m_seek.SetDistances(2, 15);
	} else {
		pPed->bUsePedNodeSeek = false;
		pPed->m_seek.SetDistances(15, 30);
	}
	return 0;
}

// 4B6 SET_CHAR_USES_FOLLOW_PATH_SEEK
int32
CRunningScript::CommandSetCharUsesFollowPathSeek(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1])
		pPed->bUsesFollowPathSeek = true;
	else
		pPed->bUsesFollowPathSeek = false;
	return 0;
}

// 4B7 SET_CHAR_USES_PATH_SEEK
int32
CRunningScript::CommandSetCharUsesPathSeek(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1])
		pPed->bUsesPathSeek = true;
	else
		pPed->bUsesPathSeek = false;
	return 0;
}

// 4B9 SET_CHAR_USE_PEDNODE_SEEK_FLAGS: like SET_CHAR_USE_PEDNODE_SEEK, with two more flags
int32
CRunningScript::CommandSetCharUsePednodeSeekFlags(int32 command)
{
	CollectParameters(&m_nIp, 4);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1]) {
		pPed->ClearNextPathNode();
		pPed->bUsePedNodeSeek = true;
		pPed->m_seek.SetDistances(2, 15);
	} else {
		pPed->bUsePedNodeSeek = false;
		pPed->m_seek.SetDistances(15, 30);
	}
	if (ScriptParams[2])
		pPed->bUsesPathSeek = true;
	else
		pPed->bUsesPathSeek = false;
	if (ScriptParams[3])
		pPed->bUsesFollowPathSeek = true;
	else
		pPed->bUsesFollowPathSeek = false;
	return 0;
}

// 4E4 SET_CHAR_STOPS_BEFORE_DROPS
int32
CRunningScript::CommandSetCharStopsBeforeDrops(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1])
		pPed->bStopsBeforeDrops = true;
	else
		pPed->bStopsBeforeDrops = false;
	return 0;
}

// 28C SET_CHAR_SAY
int32
CRunningScript::CommandSetCharSay(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	switch (ScriptParams[1]) {
	case 15: pPed->Say(SOUND_PED_146); break;
	}
	return 0;
}

// 295 CLEAR_AREA_OF_CHARS
int32
CRunningScript::CommandClearAreaOfChars(int32 command)
{
	float infX, infY, infZ, supX, supY, supZ;
	CollectParameters(&m_nIp, 6);
	infX = GET_FLOAT_PARAM(0);
	infY = GET_FLOAT_PARAM(1);
	infZ = GET_FLOAT_PARAM(2);
	supX = GET_FLOAT_PARAM(3);
	supY = GET_FLOAT_PARAM(4);
	supZ = GET_FLOAT_PARAM(5);
	if (supX < infX) {
		float temp = infX;
		infX = supX;
		supX = temp;
	}
	if (supY < infY) {
		float temp = infY;
		infY = supY;
		supY = temp;
	}
	if (supZ < infZ) {
		float temp = infZ;
		infZ = supZ;
		supZ = temp;
	}
	CWorld::ClearPedsFromArea(infX, infY, infZ, supX, supY, supZ);
	return 0;
}

// 298 WARP_CHAR_INTO_CAR_AS_PASSENGER
int32
CRunningScript::CommandWarpCharIntoCarAsPassenger(int32 command)
{
	CPed *pPed;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 3);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	if (ScriptParams[2] < 0)
		pPed->WarpPedIntoCarAsPassenger(pVehicle, ScriptParams[2]);
	else
		pPed->WarpPedIntoCarAsPassenger(pVehicle, ScriptParams[2]);
	return 0;
}

// 29A GET_CHAR_IN_CAR_PASSENGER_SEAT
int32
CRunningScript::CommandGetCharInCarPassengerSeat(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (pVehicle->GetPassenger(ScriptParams[1])) {
		CPed *pPassenger = pVehicle->GetPassenger(ScriptParams[1]);
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPassenger);
	} else
		ScriptParams[0] = -1;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 29B SET_CHAR_IS_CHRIS_CRIMINAL
int32
CRunningScript::CommandSetCharIsChrisCriminal(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPed->bChrisCriminal = true;
	else
		pPed->bChrisCriminal = false;
	return 0;
}

// 2A5 SET_CHAR_SUFFERS_CRITICAL_HITS
int32
CRunningScript::CommandSetCharSuffersCriticalHits(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPed->bNoCriticalHits = false;
	else
		pPed->bNoCriticalHits = true;
	return 0;
}

// 2A6 IS_CHAR_SITTING_IN_CAR
int32
CRunningScript::CommandIsCharSittingInCar(int32 command)
{
	bool bResult;
	CPed *pPed;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	if (pPed->GetPedState() == PED_DRIVING && pPed->m_objective != OBJECTIVE_LEAVE_CAR)
		bResult = pPed->m_pMyVehicle == pVehicle;
	else
		bResult = false;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2A7 IS_CHAR_SITTING_IN_ANY_CAR
int32
CRunningScript::CommandIsCharSittingInAnyCar(int32 command)
{
	bool bResult;
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed->GetPedState() == PED_DRIVING && pPed->m_objective != OBJECTIVE_LEAVE_CAR)
		bResult = true;
	else
		bResult = false;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2A8 IS_CHAR_ON_FOOT
int32
CRunningScript::CommandIsCharOnFoot(int32 command)
{
	bool bResult;
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bResult = !pPed->InVehicle() && pPed->GetObjective() != OBJECTIVE_ENTER_CAR_AS_PASSENGER &&
		pPed->GetObjective() != OBJECTIVE_ENTER_CAR_AS_DRIVER;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2AE IS_PLAYER_TARGETTING_CHAR
int32
CRunningScript::CommandIsPlayerTargettingChar(int32 command)
{
	bool bResult;
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	CPed *pPlayerPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	bResult = false;
	CEntity *pTarget = pPlayerPed->m_pPointGunAt;
	if (pTarget && pTarget->IsPed())
		bResult = pTarget == pPed;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2AF IS_PLAYER_TARGETTING_OBJECT
int32
CRunningScript::CommandIsPlayerTargettingObject(int32 command)
{
	bool bResult;
	CObject *pObject;
	CollectParameters(&m_nIp, 2);
	CPed *pPlayerPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
	bResult = false;
	CEntity *pTarget = pPlayerPed->m_pPointGunAt;
	if (pTarget && pTarget->IsObject())
		bResult = pTarget == pObject;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2B6 ATTACH_CHAR_TO_CAR
int32
CRunningScript::CommandAttachCharToCar(int32 command)
{
	float x, y, z;
	CPed *pPed;
	CollectParameters(&m_nIp, 8);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	x = GET_FLOAT_PARAM(2);
	y = GET_FLOAT_PARAM(3);
	z = GET_FLOAT_PARAM(4);
	pPed->AttachPedToEntity(
		pVehicle, CVector(x, y, z), ScriptParams[5], DEGTORAD(GET_FLOAT_PARAM(6)), (eWeaponType)ScriptParams[7]);
	return 0;
}

// 2B7 DETACH_CHAR_FROM_CAR
int32
CRunningScript::CommandDetachCharFromCar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed && pPed->m_attachedTo) {
		pPed->DettachPedFromEntity();
		pPed->bIsAimingGun = false;
		if (pPed->IsPlayer()) {
			((CPlayerPed *)pPed)->m_fAttachedCamMinAlpha = 0;
			((CPlayerPed *)pPed)->m_fAttachedCamMaxAlpha = 0;
		}
	}
	return 0;
}

// 2B8 SET_CHAR_STAY_IN_HEADING
int32
CRunningScript::CommandSetCharStayInHeading(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed && pPed->m_attachedTo && pPed->IsPlayer()) {
		((CPlayerPed *)pPed)->m_fAttachedCamMaxAlpha = DEGTORAD(GET_FLOAT_PARAM(1));
		((CPlayerPed *)pPed)->m_fAttachedCamMinAlpha = DEGTORAD(GET_FLOAT_PARAM(1));
	}
	return 0;
}

// 2BA CLEAR_CHAR_LAST_WEAPON_DAMAGE
int32
CRunningScript::CommandClearCharLastWeaponDamage(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed)
		pPed->m_nLastWeaponToDamage = -1;
	return 0;
}

// 2BC GET_RANDOM_COP_IN_AREA
int32
CRunningScript::CommandGetRandomCopInArea(int32 command)
{
	int32 i;
	CPed *pPed;
	CollectParameters(&m_nIp, 9);
	int ped_handle = -1;
	i = CPools::GetPedPool()->GetSize();
	float fPlayerZ = FindPlayerCoors().z;
	while (i-- && ped_handle == -1) {
		pPed = CPools::GetPedPool()->GetSlot(i);
		if (!pPed)
			continue;
		if (CPools::GetPedPool()->GetIndex(pPed) == CTheScripts::LastRandomPedId)
			continue;
		if (pPed->m_nPedType != PEDTYPE_COP)
			continue;
		if (!ThisIsAValidRandomCop(pPed->GetModelIndex(), ScriptParams[4], ScriptParams[5], ScriptParams[6],
				ScriptParams[7], ScriptParams[8]))
			continue;
		if (pPed->CharCreatedBy != RANDOM_CHAR)
			continue;
		if (!pPed->IsPedInControl() && pPed->GetPedState() != PED_DRIVING && pPed->GetPedState() != PED_ABSEIL)
			continue;
		if (pPed->bRemoveFromWorld == true)
			continue;
		if (pPed->bFadeOut == true)
			continue;
		if (pPed->bIsLeader || pPed->m_leader)
			continue;
		if (!pPed->IsWithinArea(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3)))
			continue;
		if (fPlayerZ - COP_PED_FIND_Z_OFFSET <= pPed->GetPosition().z &&
			fPlayerZ + COP_PED_FIND_Z_OFFSET >= pPed->GetPosition().z) {
			ped_handle = CPools::GetPedPool()->GetIndex(pPed);
			CTheScripts::LastRandomPedId = ped_handle;
			pPed->SetCharCreatedBy(MISSION_CHAR);
			pPed->bRespondsToThreats = false;
			if (m_bIsMissionScript)
				CTheScripts::MissionCleanUp.AddEntityToList(ped_handle, CLEANUP_CHAR, this);
		}
	}
	ScriptParams[0] = ped_handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 2BE GET_NUMBER_OF_FOLLOWERS
int32
CRunningScript::CommandGetNumberOfFollowers(int32 command)
{
	int32 i;
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	uint8 total = 0;
	i = CPools::GetPedPool()->GetSize();
	while (i--) {
		CPed *pTestPed = CPools::GetPedPool()->GetSlot(i);
		if (!pTestPed)
			continue;
		if (pTestPed->m_leader == pPed)
			total++;
	}
	ScriptParams[0] = total;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 2C0 GET_CURRENT_CHAR_WEAPON
int32
CRunningScript::CommandGetCurrentCharWeapon(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = pPed->GetWeapon()->m_eWeaponType;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 2C8 IS_CHAR_ON_ANY_BIKE
int32
CRunningScript::CommandIsCharOnAnyBike(int32 command)
{
	bool bResult;
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	bResult = false;
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed->InVehicle() && pPed->m_pMyVehicle)
		bResult = pPed->m_pMyVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2C9 CAN_CHAR_SEE_DEAD_CHAR
int32
CRunningScript::CommandCanCharSeeDeadChar(int32 command)
{
	uint32 j;
	bool bResult;
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	int32 pedtype = ScriptParams[1];
	bResult = false;
	for (j = 0; j < pPed->m_numNearPeds; j++) {
		CPed *pTestPed = pPed->m_nearPeds[j];
		if (pTestPed->m_fHealth <= 0.0f && pTestPed->m_nPedType == pedtype && pPed->OurPedCanSeeThisOne(pTestPed))
			bResult = true;
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2CB SET_THREAT_REACTION_RANGE_MULTIPLIER
int32
CRunningScript::CommandSetThreatReactionRangeMultiplier(int32 command)
{
	CollectParameters(&m_nIp, 1);
	nThreatReactionRangeMultiplier = MaxRef<int16>(GET_FLOAT_PARAM(0), 1);
	return 0;
}

// 2CC SET_CHAR_CEASE_ATTACK_TIMER
int32
CRunningScript::CommandSetCharCeaseAttackTimer(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->m_ceaseAttackTimer = ScriptParams[1];
	return 0;
}

// 2D0 SHUT_CHAR_UP
int32
CRunningScript::CommandShutCharUp(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		DMAudio.SetPedTalkingStatus(pPed, 0);
	else
		DMAudio.SetPedTalkingStatus(pPed, 1);
	return 0;
}

// 2D4 REMOVE_ALL_CHAR_WEAPONS
int32
CRunningScript::CommandRemoveAllCharWeapons(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (!pPed->IsPlayer()) {
		pPed->SetVehicleAnim(nil);
		pPed->RestartNonPartialAnims();
		RslAnimBlendElementGroupRemoveAllAssociations(pPed->GetClump());
		pPed->m_animGroup = ASSOCGRP_STD;
		pPed->AddAnimation(pPed->GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE);
	}
	pPed->ClearWeapons();
	pPed->bIsAimingGun = false;
	return 0;
}

// 42A REMOVE_WEAPON_FROM_CHAR
// name: Sanny Builder library
int32
CRunningScript::CommandRemoveCharWeaponInSlot(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (!pPed->IsPlayer()) {
		pPed->SetVehicleAnim(nil);
		pPed->RestartNonPartialAnims();
		RslAnimBlendElementGroupRemoveAllAssociations(pPed->GetClump());
		pPed->m_animGroup = ASSOCGRP_STD;
		pPed->AddAnimation(pPed->GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE);
	}
	pPed->m_weapons[ScriptParams[1]].Shutdown();
	return 0;
}

// 2D5 HAS_CHAR_GOT_WEAPON
int32
CRunningScript::CommandHasCharGotWeapon(int32 command)
{
	uint32 j;
	bool bResult;
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bResult = false;
	for (j = 0; j < TOTAL_WEAPON_SLOTS; j++) {
		if (pPed->m_weapons[j].m_eWeaponType == ScriptParams[1]) {
			bResult = true;
			break;
		}
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2DC GET_DEAD_CHAR_PICKUP_COORDS
int32
CRunningScript::CommandGetDeadCharPickupCoords(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 1);
	CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pTarget->CreateDeadPedPickupCoors(&x, &y, &z);
	ScriptParams[0] = *(int32 *)&x;
	ScriptParams[1] = *(int32 *)&y;
	ScriptParams[2] = *(int32 *)&z;
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 2E1 IS_CHAR_IN_WATER
int32
CRunningScript::CommandIsCharInWater(int32 command)
{
	bool bResult;
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bResult = false;
	if (pPed && pPed->bIsInWater)
		bResult = true;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2E7 GET_CHAR_WEAPON_IN_SLOT
int32
CRunningScript::CommandGetCharWeaponInSlot(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = pPed->m_weapons[ScriptParams[1] - 1].GetWeaponType();
	ScriptParams[1] = pPed->m_weapons[ScriptParams[1] - 1].GetAmmoTotal();
	ScriptParams[2] = CPickups::ModelForWeapon((eWeaponType)ScriptParams[0]);
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 2EE GET_OFFSET_FROM_CHAR_IN_WORLD_COORDS
int32
CRunningScript::CommandGetOffsetFromCharInWorldCoords(int32 command)
{
	CVector offset;
	CVector result;
	float x, y, z;
	CPed *pPed;
	CollectParameters(&m_nIp, 4);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	offset = CVector(x, y, z);
	result = Multiply3x3(pPed->GetMatrix(), offset);
	result += pPed->GetPosition();
	ScriptParams[0] = *(int32 *)&result.x;
	ScriptParams[1] = *(int32 *)&result.y;
	ScriptParams[2] = *(int32 *)&result.z;
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 2EF HAS_CHAR_BEEN_PHOTOGRAPHED
int32
CRunningScript::CommandHasCharBeenPhotographed(int32 command)
{
	CPed *pPed;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bResult = false;
	if (pPed->bHasBeenPhotographed) {
		bResult = true;
		pPed->bHasBeenPhotographed = false;
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2F8 FREEZE_CHAR_POSITION
int32
CRunningScript::CommandFreezeCharPosition(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPed->bIsFrozen = true;
	else {
		pPed->bIsFrozen = false;
		if (!CColStore::HasCollisionLoaded(pPed->GetPosition())) {
			pPed->bWaitsForCollision = false;
			pPed->WaitForCollision();
		}
	}
	return 0;
}

// 2F9 SET_CHAR_DROWNS_IN_WATER
int32
CRunningScript::CommandSetCharDrownsInWater(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPed->bDrownsInWater = true;
	else
		pPed->bDrownsInWater = false;
	return 0;
}

// 2FE GET_CHAR_ARMOUR
int32
CRunningScript::CommandGetCharArmour(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = pPed->m_fArmour;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 309 SET_CHAR_CROUCH
int32
CRunningScript::CommandSetCharCrouch(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 3);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1]) {
		pPed->bCrouchWhenShooting = true;
		pPed->SetDuck(ScriptParams[2], true);
	} else {
		pPed->ClearDuck(true);
		pPed->bCrouchWhenShooting = false;
	}
	return 0;
}

// 30E SET_CHAR_SHUFFLE_INTO_DRIVERS_SEAT
int32
CRunningScript::CommandSetCharShuffleIntoDriversSeat(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->PedShuffle();
	return 0;
}

// 30F ATTACH_CHAR_TO_OBJECT
int32
CRunningScript::CommandAttachCharToObject(int32 command)
{
	float x, y, z;
	CPed *pPed;
	CObject *pObject;
	CollectParameters(&m_nIp, 8);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
	x = GET_FLOAT_PARAM(2);
	y = GET_FLOAT_PARAM(3);
	z = GET_FLOAT_PARAM(4);
	pPed->AttachPedToEntity(
		pObject, CVector(x, y, z), ScriptParams[5], DEGTORAD(GET_FLOAT_PARAM(6)), (eWeaponType)ScriptParams[7]);
	return 0;
}

// 310 SET_CHAR_AS_PLAYER_FRIEND
int32
CRunningScript::CommandSetCharAsPlayerFriend(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 3);
	GetPlayerInfo(ScriptParams[1]);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[2] != 0) {
		pPed->bIsPlayerFriend = true;
		pPed->m_fearFlags &= ~PED_FLAG_PLAYER1;
	} else
		pPed->bIsPlayerFriend = false;
	return 0;
}

// 320 IS_CHAR_LEAVING_VEHICLE_TO_DIE
int32
CRunningScript::CommandIsCharLeavingVehicleToDie(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(pPed->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE);
	return 0;
}

// 324 SET_CHAR_CAN_BE_DAMAGED_BY_MEMBERS_OF_GANG
int32
CRunningScript::CommandSetCharCanBeDamagedByMembersOfGang(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 3);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	uint8 flag = 1 << ScriptParams[1];
	if (ScriptParams[2])
		pPed->m_gangFlags |= flag;
	else
		pPed->m_gangFlags &= ~flag;

	return 0;
}

// 326 HAS_CHAR_BEEN_DAMAGED_BY_CHAR
int32
CRunningScript::CommandHasCharBeenDamagedByChar(int32 command)
{
	CPed *pPed;
	bool bResult;
	CollectParameters(&m_nIp, 2);
	bResult = false;
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed *pTestedPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	if (pPed) {
		if (pPed->m_lastDamEntity) {
			if (pPed->m_lastDamEntity == pTestedPed)
				bResult = true;
			if (pTestedPed->InVehicle()) {
				CVehicle *pPedVehicle = pTestedPed->m_pMyVehicle;
				if (pPed->m_lastDamEntity == pPedVehicle)
					bResult = true;
			}
		}
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 327 HAS_CHAR_BEEN_DAMAGED_BY_CAR
int32
CRunningScript::CommandHasCharBeenDamagedByCar(int32 command)
{
	CPed *pPed;
	CVehicle *pVehicle;
	bool bResult;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	bResult = false;
	if (pPed) {
		if (pPed->m_lastDamEntity)
			bResult = pPed->m_lastDamEntity == pVehicle;
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 32B IS_CHAR_DROWNING_IN_WATER
int32
CRunningScript::CommandIsCharDrowningInWater(int32 command)
{
	CPed *pPed;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bResult = pPed && pPed->GetPedState() == PED_DROWNING;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 32D SET_CHAR_STAY_IN_CAR_WHEN_JACKED
int32
CRunningScript::CommandSetCharStayInCarWhenJacked(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPed->bStayInCarOnJack = true;
	else
		pPed->bStayInCarOnJack = false;
	return 0;
}

// 32F SET_CHAR_ANSWERING_MOBILE
int32
CRunningScript::CommandSetCharAnsweringMobile(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1])
		pPed->SetAnswerMobile();
	else
		pPed->ClearAnswerMobile();
	return 0;
}

// 331 SET_CHAR_IN_PLAYERS_GROUP_CAN_FIGHT
int32
CRunningScript::CommandSetCharInPlayersGroupCanFight(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPed->bDontFight = false;
	else
		pPed->bDontFight = true;
	return 0;
}

// 332 CLEAR_CHAR_WAIT_STATE
int32
CRunningScript::CommandClearCharWaitState(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->ClearWaitState();
	return 0;
}

// 336 IS_PLAYER_TOUCHING_VEHICLE
int32
CRunningScript::CommandIsPlayerTouchingVehicle(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPlayerPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	bool bResult;
	if (pPlayerPed->InVehicle() && pPlayerPed->m_pMyVehicle)
		bResult = pPlayerPed->m_pMyVehicle->GetHasCollidedWith(pVehicle) != false;
	else
		bResult = pPlayerPed->GetHasCollidedWith(pVehicle) != false;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 337 CHECK_FOR_PED_MODEL_AROUND_PLAYER
int32
CRunningScript::CommandCheckForPedModelAroundPlayer(int32 command)
{
	float x, y, z;
	CPed *pPed;
	bool bResult;
	CollectParameters(&m_nIp, 6);
	CPed *pPlayerPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	float infX = pPlayerPed->GetPosition().x - x;
	float infY = pPlayerPed->GetPosition().y - y;
	float infZ = pPlayerPed->GetPosition().z - z;
	float supX = pPlayerPed->GetPosition().x + x;
	float supY = pPlayerPed->GetPosition().y + y;
	float supZ = pPlayerPed->GetPosition().z + z;
	int i = CPools::GetPedPool()->GetSize();
	bResult = false;
	while (i-- && !bResult) {
		pPed = CPools::GetPedPool()->GetSlot(i);
		if (!pPed)
			continue;
		if (pPed->GetModelIndex() != ScriptParams[4] && pPed->GetModelIndex() != ScriptParams[5])
			continue;
		if (pPed->IsWithinArea(infX, infY, infZ, supX, supY, supZ))
			bResult = true;
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 339 SET_CHAR_CAN_BE_SHOT_IN_VEHICLE
int32
CRunningScript::CommandSetCharCanBeShotInVehicle(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPed->bCanBeShotInVehicle = true;
	else
		pPed->bCanBeShotInVehicle = false;
	return 0;
}

// 33B CLEAR_CHAR_LAST_DAMAGE_ENTITY
int32
CRunningScript::CommandClearCharLastDamageEntity(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed)
		pPed->m_lastDamEntity = nil;
	return 0;
}

// 342 CREATE_RANDOM_CHAR_AS_DRIVER
int32
CRunningScript::CommandCreateRandomCharAsDriver(int32 command)
{
	CVector pos;
	CPed *pPed;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pPed = CPopulation::AddPedInCar(pVehicle, true);
	if (pPed) {
		pPed->SetCharCreatedBy(MISSION_CHAR);
		pPed->bRespondsToThreats = false;
		pPed->bAllowMedicsToReviveMe = false;
		pPed->bIsPlayerFriend = false;
		if (pVehicle->bIsBus)
			pPed->bRenderPedInCar = false;
		pos = pVehicle->GetPosition();
		pPed->SetMyVehicle(pVehicle);
		pPed->SetInVehicle(true);
		pPed->SetPedState(PED_DRIVING);
		pPed->AddInCarAnims(pVehicle, true);
		pVehicle->SetDriverPointer(pPed);
		pVehicle->SetStatus(STATUS_PHYSICS);
		if (pVehicle->m_vehType != VEHICLE_TYPE_BOAT) {
			if (pVehicle->m_vehType != VEHICLE_TYPE_JETSKI)
				pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
		}
		pVehicle->bEngineOn = true;
		pPed->m_nZoneLevel = gpTheZones->GetLevelFromPosition(&pos);
		InitMissionChar(pPed);
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPed);
		StoreParameters(&m_nIp, 1);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR, this);
	} else {
		ScriptParams[0] = -1;
		StoreParameters(&m_nIp, 1);
	}
	return 0;
}

// 343 CREATE_RANDOM_CHAR_AS_PASSENGER
int32
CRunningScript::CommandCreateRandomCharAsPassenger(int32 command)
{
	CVector pos;
	CPed *pPed;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pPed = CPopulation::AddPedInCar(pVehicle, false);
	if (pPed) {
		pPed->SetCharCreatedBy(MISSION_CHAR);
		pPed->bRespondsToThreats = false;
		pPed->bAllowMedicsToReviveMe = false;
		pPed->bIsPlayerFriend = false;
		if (pVehicle->bIsBus)
			pPed->bRenderPedInCar = false;
		pos = pVehicle->GetPosition();
		pPed->m_nZoneLevel = gpTheZones->GetLevelFromPosition(&pos);
		if (ScriptParams[1] < 0)
			pVehicle->AddPassenger(pPed);
		else
			pVehicle->AddPassenger(pPed, ScriptParams[1]);

		pPed->SetMyVehicle(pVehicle);
		pPed->SetInVehicle(true);
		pPed->SetPedState(PED_DRIVING);
		pPed->AddInCarAnims(pVehicle, false);
		InitMissionChar(pPed);
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPed);
		StoreParameters(&m_nIp, 1);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR, this);
	} else {
		ScriptParams[0] = -1;
		StoreParameters(&m_nIp, 1);
	}
	return 0;
}

// 344 SET_CHAR_IGNORE_THREATS_BEHIND_OBJECTS
int32
CRunningScript::CommandSetCharIgnoreThreatsBehindObjects(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPed->bIgnoreThreatsBehindObjects = true;
	else
		pPed->bIgnoreThreatsBehindObjects = false;
	return 0;
}

// 347 SET_CHAR_NEVER_TARGETTED
int32
CRunningScript::CommandSetCharNeverTargetted(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPed->bNeverEverTargetThisPed = true;
	else
		pPed->bNeverEverTargetThisPed = false;
	return 0;
}

// 348 SET_CHAR_CROUCH_WHEN_THREATENED
int32
CRunningScript::CommandSetCharCrouchWhenThreatened(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPed->bCrouchWhenScared = true;
	else
		pPed->bCrouchWhenScared = false;
	return 0;
}

// 349 IS_CHAR_IN_ANY_POLICE_VEHICLE
int32
CRunningScript::CommandIsCharInAnyPoliceVehicle(int32 command)
{
	CPed *pPed;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bResult = pPed->InVehicle() && pPed->m_pMyVehicle && pPed->m_pMyVehicle->IsLawEnforcementVehicle() &&
		pPed->m_pMyVehicle->GetModelIndex() != VEHMODEL_PREDATOR;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 34A DOES_CHAR_EXIST
int32
CRunningScript::CommandDoesCharExist(int32 command)
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(CPools::GetPedPool()->GetAt(ScriptParams[0]) != 0);
	return 0;
}

// 34D IS_CHAR_STUCK
int32
CRunningScript::CommandIsCharStuck(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(pPed->m_nWaitState == WAITSTATE_STUCK);
	return 0;
}

// 34F SET_CHAR_STOP_SHOOT_DONT_SEEK_ENTITY
int32
CRunningScript::CommandSetCharStopShootDontSeekEntity(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1]) {
		pPed->SetStayInSamePlace(true);
		pPed->bStopAndShoot = true;
		pPed->SetLastPedState(PED_NONE);
	} else {
		pPed->SetStayInSamePlace(false);
		pPed->bStopAndShoot = false;
		pPed->SetLastPedState(PED_NONE);
	}
	return 0;
}

// 352 CLEAR_ALL_CHAR_ANIMS
int32
CRunningScript::CommandClearAllCharAnims(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed && pPed->GetPedState() != PED_DRIVING && pPed->GetPedState() != PED_AIM_GUN) {
		pPed->SetVehicleAnim(nil);
		pPed->RestartNonPartialAnims();
		if (pPed->GetPedState() == PED_ENTER_CAR || pPed->GetPedState() == PED_CARJACK)
			pPed->QuitEnteringCar();
		RslAnimBlendElementGroupRemoveAllAssociations(pPed->GetClump());
		pPed->SetPedState(PED_IDLE);
		pPed->SetMoveState(PEDMOVE_STILL);
		pPed->SetLastPedState(PED_NONE);
		pPed->bIsLanding = false;
		pPed->bIsInTheAir = false;
		pPed->ClearAimFlag();
		pPed->ClearLookFlag();
		pPed->bIsPointingGunAt = false;
		if (pPed->IsPlayer())
			((CPlayerPed *)pPed)->m_fMoveSpeed = 0.0f;
		else
			pPed->SetStoredMoveState(PEDMOVE_STILL);
		pPed->AddAnimation(pPed->GetClump(), pPed->m_animGroup, ANIM_STD_IDLE);
		pPed->bIsPedDieAnimPlaying = false;
	}
	return 0;
}

// 35C CLEAR_CHAR_ICE_CREAM_PURCHASE
int32
CRunningScript::CommandClearCharIceCreamPurchase(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed->m_attractor)
		GetPedAttractorManager()->DeRegisterPed(pPed, pPed->m_attractor, false);
	return 0;
}

// 35D HAS_CHAR_ATTEMPTED_ATTRACTOR
int32
CRunningScript::CommandHasCharAttemptedAttractor(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bool flag = true;
	if (!pPed->bHasAlreadyUsedAttractor)
		flag = false;
	UpdateCompareFlag(flag);
	return 0;
}

// 35F SET_LOAD_COLLISION_FOR_CHAR_FLAG
int32
CRunningScript::CommandSetLoadCollisionForCharFlag(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1]) {
		pPed->bDontLoadCollision = false;
		if (m_bIsMissionScript) {
			CWorld::Remove(pPed, 2);
			pPed->bIsStaticWaitingForCollision = true;
			CWorld::Add(pPed);
		}
	} else {
		pPed->bDontLoadCollision = true;
		if (pPed->bIsStaticWaitingForCollision != 0) {
			pPed->bIsStaticWaitingForCollision = false;
			if (!pPed->GetIsStatic())
				pPed->AddToMovingList();
		}
	}
	return 0;
}

// 361 HAS_CHAR_BOUGHT_ICE_CREAM
int32
CRunningScript::CommandHasCharBoughtIceCream(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bool flag = true;
	if (!pPed->bBoughtIceCream)
		flag = false;
	UpdateCompareFlag(flag);
	return 0;
}

// 365 GET_RANDOM_ICE_CREAM_CUSTOMER_IN_AREA
int32
CRunningScript::CommandGetRandomIceCreamCustomerInArea(int32 command)
{
	float playerZ, supX, infY, supY, infX;
	CPed *pPed;
	CollectParameters(&m_nIp, 7);
	infX = GET_FLOAT_PARAM(0);
	infY = GET_FLOAT_PARAM(1);
	supX = GET_FLOAT_PARAM(2);
	supY = GET_FLOAT_PARAM(3);
	int32 i = CPools::GetPedPool()->GetSize();
	playerZ = FindPlayerCoors().z;
	int32 ped_handle = -1;
	while (i-- && ped_handle == -1) {
		pPed = CPools::GetPedPool()->GetSlot(i);
		if (pPed && CPools::GetPedPool()->GetIndex(pPed) != CTheScripts::LastRandomPedId &&
			pPed->CharCreatedBy == RANDOM_CHAR && pPed->IsPedInControl() && pPed->bRemoveFromWorld == 0 &&
			!pPed->bFadeOut && pPed->m_nWaitState == WAITSTATE_FALSE && !pPed->bHasAlreadyUsedAttractor &&
			!pPed->m_attractor &&
			ThisIsAValidRandomPed(pPed->m_nPedType, ScriptParams[4], ScriptParams[5], ScriptParams[6]) &&
			!pPed->bIsLeader && !pPed->m_leader && pPed->IsWithinArea(infX, infY, supX, supY) &&
			playerZ - PED_FIND_Z_OFFSET <= pPed->GetPosition().z &&
			playerZ + PED_FIND_Z_OFFSET >= pPed->GetPosition().z) {
			ped_handle = CPools::GetPedPool()->GetIndex(pPed);
			CTheScripts::LastRandomPedId = ped_handle;
			pPed->SetCharCreatedBy(MISSION_CHAR);
			pPed->bRespondsToThreats = false;
			if (m_bIsMissionScript)
				CTheScripts::MissionCleanUp.AddEntityToList(ped_handle, CLEANUP_CHAR, this);
		}
	}
	ScriptParams[0] = ped_handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 367 SET_GANG_ATTACK_PLAYER_WITH_COPS
int32
CRunningScript::CommandSetGangAttackPlayerWithCops(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CGangs::SetWillAttackPlayerWithCops((ePedType)(PEDTYPE_GANG1 + ScriptParams[0]), ScriptParams[1] != 0);
	return 0;
}

// 368 SET_CHAR_FRIGHTENED_IN_JACKED_CAR
int32
CRunningScript::CommandSetCharFrightenedInJackedCar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0) {
		pPed->bHeldHostageInCar = true;
		pPed->bFrightenedInJackedCar = true;
	} else {
		pPed->bHeldHostageInCar = false;
		pPed->bFrightenedInJackedCar = false;
	}
	return 0;
}

// 36C IS_CHAR_DUCKING
int32
CRunningScript::CommandIsCharDucking(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(RslAnimBlendElementGroupGetAssociation(pPed->GetClump(), ANIM_STD_DUCK_DOWN) != nil);
	return 0;
}

// 393 SET_CHAR_1A0_9_OFF
// name: Sanny Builder library
int32
CRunningScript::CommandSetCharOnlyAllowedToSitBehind(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bOnlySitsInRear = ScriptParams[1] == 0;
	return 0;
}

// 399 SET_CHAR_1A0_10
// name: Sanny Builder library
int32
CRunningScript::CommandSetCharOnlyAllowedToSitInFront(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bOnlySitsInFront = ScriptParams[1] != 0;
	return 0;
}

// 3A2 GET_RANDOM_CHAR_IN_AREA_ANY_TYPE
int32
CRunningScript::CommandGetRandomCharInAreaAnyType(int32 command)
{
	float playerZ;
	CPed *pPed;
	CollectParameters(&m_nIp, 4);
	float infX = GET_FLOAT_PARAM(0);
	float infY = GET_FLOAT_PARAM(1);
	float supX = GET_FLOAT_PARAM(2);
	float supY = GET_FLOAT_PARAM(3);
	int32 i = CPools::GetPedPool()->GetSize();
	playerZ = FindPlayerCoors().z;
	int32 ped_handle = -1;
	while (i-- && ped_handle == -1) {
		pPed = CPools::GetPedPool()->GetSlot(i);
		if (pPed && pPed->bRemoveFromWorld == false && !pPed->IsPlayer() && !pPed->bFadeOut &&
			pPed->m_nWaitState == WAITSTATE_FALSE && pPed->IsWithinArea(infX, infY, supX, supY) &&
			playerZ - PED_FIND_Z_OFFSET <= pPed->GetPosition().z &&
			playerZ + PED_FIND_Z_OFFSET >= pPed->GetPosition().z) {
			ped_handle = CPools::GetPedPool()->GetIndex(pPed);
			CTheScripts::LastRandomPedId = ped_handle;
			pPed->SetCharCreatedBy(MISSION_CHAR);
			pPed->bRespondsToThreats = false;
			if (m_bIsMissionScript)
				CTheScripts::MissionCleanUp.AddEntityToList(ped_handle, CLEANUP_CHAR, this);
		}
	}
	ScriptParams[0] = ped_handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 419 GET_RANDOM_CHAR_ON_FOOT_IN_AREA
// name: Sanny Builder library
int32
CRunningScript::CommandGetAnyCharInArea(int32 command)
{
	float playerZ;
	CPed *pPed;
	CollectParameters(&m_nIp, 4);
	float infX = GET_FLOAT_PARAM(0);
	float infY = GET_FLOAT_PARAM(1);
	float supX = GET_FLOAT_PARAM(2);
	float supY = GET_FLOAT_PARAM(3);
	int32 i = CPools::GetPedPool()->GetSize();
	playerZ = FindPlayerCoors().z;
	int32 ped_handle = -1;
	while (i-- && ped_handle == -1) {
		pPed = CPools::GetPedPool()->GetSlot(i);
		if (pPed && pPed->bRemoveFromWorld == false && !pPed->IsPlayer() && !pPed->bFadeOut &&
			pPed->m_nWaitState == WAITSTATE_FALSE && !pPed->InVehicle() && pPed->IsWithinArea(infX, infY, supX, supY) &&
			playerZ - PED_FIND_Z_OFFSET <= pPed->GetPosition().z &&
			playerZ + PED_FIND_Z_OFFSET >= pPed->GetPosition().z) {
			ped_handle = CPools::GetPedPool()->GetIndex(pPed);
			CTheScripts::LastRandomPedId = ped_handle;
			pPed->SetCharCreatedBy(MISSION_CHAR);
			pPed->bRespondsToThreats = false;
			if (m_bIsMissionScript)
				CTheScripts::MissionCleanUp.AddEntityToList(ped_handle, CLEANUP_CHAR, this);
		}
	}
	ScriptParams[0] = ped_handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 3A5 SET_CHAR_FLAG_1A4_0
// name: Sanny Builder library
int32
CRunningScript::CommandSetCharDropsWeaponsWhenDead(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bDoesNotDropWeapons = ScriptParams[1] == 0;
	return 0;
}

// 3A6 IS_CHAR_DUCKING_2
// name: Sanny Builder library
int32
CRunningScript::CommandIsCharCrouching(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bool flag = true;
	if (!ped->bIsDucking)
		flag = false;
	UpdateCompareFlag(flag);
	return 0;
}

// 3AE SET_CHAR_EVASIVE_DIVE
int32
CRunningScript::CommandSetCharEvasiveDive(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CVehicle *car = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	pPed->bRespondsToThreats = true;
	pPed->SetEvasiveDive(car, 1);
	return 0;
}

// 429 GET_CHAR_POINTED_GUN_AT: the ped at which a ped points its gun, or -1
// name: Sanny Builder library
int32
CRunningScript::CommandGetCharCharIsTargetting(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = -1;
	if (pPed) {
		CEntity *pTarget = pPed->m_pPointGunAt;
		if (pTarget && pTarget->IsPed())
			ScriptParams[0] = CPools::GetPedPool()->GetIndex((CPed *)pTarget);
	}
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 3BC GET_CHAR_THREAT_CHAR
int32
CRunningScript::CommandGetCharThreatChar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = -1;
	if (pPed && pPed->GetThreatEntity() && pPed->GetThreatEntity()->IsPed()) {
		CPed *pThreat = (CPed *)pPed->GetThreatEntity();
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pThreat);
	}
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 3D5 SET_CHAR_MAX_HEALTH
int32
CRunningScript::CommandSetCharMaxHealth(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->m_fHealth = pPed->m_fMaxHealth = ScriptParams[1];
	return 0;
}

// 3D6 SET_CHAR_SHOOT_TIMER
int32
CRunningScript::CommandSetCharShootTimer(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	ped->m_nShootTimerOverride = ScriptParams[1];
	return 0;
}

// 3D7 SET_CHAR_ATTACK_TIMER
int32
CRunningScript::CommandSetCharAttackTimer(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	ped->m_nAttackTimerOverride = ScriptParams[1];
	return 0;
}

// 3DE SET_CHAR_FLAG_1A4_2
// name: Sanny Builder library
int32
CRunningScript::CommandSetCharAttacksPlayerWithCops(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bAttacksPlayerNearCops = ScriptParams[1];
	return 0;
}

// 3EF SET_CHAR_FLAG_1A0_13
// name: Sanny Builder library
int32
CRunningScript::CommandOverrideCharMoveAnim(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bKeepsOwnAnimGroup = true;
	return 0;
}

// 3FB SET_CHAR_WAIT_STATE_ALWAYS
// Sanny Builder library: SET_CHAR_WAIT_STATE_REPEAT
int32
CRunningScript::CommandSetCharWaitStateAlways(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 3);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	int32 time = ScriptParams[2];
	if (pPed) {
		if (time < 0)
			pPed->SetWaitState((eWaitState)ScriptParams[1], nil, true, false);
		else
			pPed->SetWaitState((eWaitState)ScriptParams[1], &time, true, false);
	}
	return 0;
}

// 405 SET_CHAR_FLAG_1A4_8
// name: Sanny Builder library
int32
CRunningScript::CommandSetCharCanBeTargettedByLeader(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	//! @bug only two parameters are read, the third is an older value
	if (ScriptParams[2] != 0)
		pPed->bCanBeTargetedByLeader = ScriptParams[2];
	else
		pPed->bCanBeTargetedByLeader = false;
	return 0;
}

// 322 IS_CHAR_WANDER_PATH_CLEAR
int32
CRunningScript::CommandIsCharWanderPathClear(int32 command)
{
	float x, y, z;
	CPed *pPed;
	bool bResult;
	CollectParameters(&m_nIp, 5);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	bResult = CWorld::IsWanderPathClear(pPed->GetPosition(), CVector(x, y, z), GET_FLOAT_PARAM(4), 4);
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 41B SET_CHAR_8B0
// name: Sanny Builder library
int32
CRunningScript::CommandCharSetLockOnPriority(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->m_nLockOnPriority = ScriptParams[1];
	return 0;
}

// 41C GET_CHAR_8B0
// name: Sanny Builder library
int32
CRunningScript::CommandCharGetLockOnPriority(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = pPed->m_nLockOnPriority;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 425 GET_RANDOM_CHAR_WITH_MODELS_IN_AREA: one of two models in a box
// name: Sanny Builder library
int32
CRunningScript::CommandGetRandomCharOfSpecifiedModelInArea3d(int32 command)
{
	CollectParameters(&m_nIp, 8);
	bool bFound = false;
	int32 i = CPools::GetPedPool()->GetSize();
	float infX = GET_FLOAT_PARAM(0);
	float infY = GET_FLOAT_PARAM(1);
	float infZ = GET_FLOAT_PARAM(2);
	float supX = GET_FLOAT_PARAM(3);
	float supY = GET_FLOAT_PARAM(4);
	float supZ = GET_FLOAT_PARAM(5);
	CPed *pPed;
	//! GUESS: unused, inferred from the size of the frame
	CVector unused;
	while (i-- && !bFound) {
		pPed = CPools::GetPedPool()->GetSlot(i);
		if (pPed && pPed->CharCreatedBy == RANDOM_CHAR && pPed->IsPedInControl() && pPed->bRemoveFromWorld == false &&
			!pPed->bFadeOut && (pPed->GetModelIndex() == ScriptParams[6] || pPed->GetModelIndex() == ScriptParams[7]) &&
			pPed->IsWithinArea(infX, infY, infZ, supX, supY, supZ)) {
			CTheScripts::LastRandomPedId = i;
			pPed->SetCharCreatedBy(MISSION_CHAR);
			pPed->bRespondsToThreats = false;
			if (m_bIsMissionScript)
				CTheScripts::MissionCleanUp.AddEntityToList(CPools::GetPedPool()->GetIndex(pPed), CLEANUP_CHAR, this);
			bFound = true;
		}
	}
	if (!bFound)
		ScriptParams[0] = -1;
	else
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPed);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 42C IS_CHAR_ARMOUR_GREATER
// name: Sanny Builder library
int32
CRunningScript::CommandIsArmourHealthGreaterThan(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bool bResult = false;
	if (pPed->m_fArmour > ScriptParams[1])
		bResult = true;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 42D IS_CHAR_PED_TYPE
int32
CRunningScript::CommandIsCharPedType(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag((pPed->m_nPedType == ScriptParams[1]) != false);
	return 0;
}

// 431 GET_CHAR_FORWARD_X
// Sanny Builder library: GET_OBJECT_HEADING_VECTOR_INVERSE_SQUARED_X
int32
CRunningScript::CommandGetCharForwardX(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	float component = pPed->GetForward().x / Sqrt(SQR(pPed->GetForward().x) + SQR(pPed->GetForward().y));
	ScriptParams[0] = *(int32 *)&component;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 432 GET_CHAR_FORWARD_Y
// Sanny Builder library: GET_OBJECT_HEADING_VECTOR_INVERSE_SQUARED_Y
int32
CRunningScript::CommandGetCharForwardY(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	float component = pPed->GetForward().y / Sqrt(SQR(pPed->GetForward().x) + SQR(pPed->GetForward().y));
	ScriptParams[0] = *(int32 *)&component;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 442 SET_CHAR_FLAG1D83
// name: Sanny Builder library
int32
CRunningScript::CommandSetCharDrivebyMode(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed)
		pPed->bMayShootFromVehicle = ScriptParams[1];
	return 0;
}

// 446 IS_CHAR_WAITING446
// name: Sanny Builder library
int32
CRunningScript::CommandIsCharSurrendering(int32 command)
{
	CPed *pPed;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed->GetWaitState() == WAITSTATE_PLAYANIM_HANDSUP || pPed->GetWaitState() == WAITSTATE_PLAYANIM_HANDSCOWER)
		bResult = true;
	else
		bResult = false;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 448 GET_CHAR_COORDINATES448
// name: Sanny Builder library
int32
CRunningScript::CommandGetDeadCharCoordinates(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	const CVector &pos = pPed->GetPosition();
	ScriptParams[0] = *(int32 *)&pos.x;
	ScriptParams[1] = *(int32 *)&pos.y;
	ScriptParams[2] = *(int32 *)&pos.z;
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 449 GET_NUM_CHAR_MODEL_COLOURS
// name: Sanny Builder library
int32
CRunningScript::CommandGetNumberOfCharColourSets(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = ((CPedModelInfo *)CModelInfo::GetModelInfo(pPed->GetModelIndex()))->m_numColours;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 44A SET_CHAR_MODEL_COLOUR: like CHANGE_CHAR_COLOUR_SET, without the note of the number
// name: Sanny Builder library
int32
CRunningScript::CommandChangeCharColourSetDontUpdateSavedOne(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	((CPedModelInfo *)CModelInfo::GetModelInfo(pPed->GetModelIndex()))
		->GetColourSet(ScriptParams[1], (CRGBA *)pPed->m_colours);
	return 0;
}

// 44C IS_CHAR_WALKING
// Sanny Builder library: CAN_CHAR_BE_CONTROLLED
// name ours
static inline bool
IsPedJumping(CPed *pPed)
{
	return pPed->GetPedState() == PED_JUMP || pPed->GetPedState() == PED_UNK_44;
}
int32
CRunningScript::CommandIsCharWalking(int32 command)
{
	bool bResult;
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	float speedSqr = pPed->m_vecMoveSpeed.MagnitudeSqr();
	if ((pPed->m_nMoveState == PEDMOVE_WALK || pPed->m_nMoveState == PEDMOVE_THROWN || speedSqr > 0.0f) &&
		pPed->m_nMoveState <= PEDMOVE_WALK && !IsPedJumping(pPed) && pPed->GetPedState() != PED_FALL &&
		!pPed->InVehicle())
		bResult = true;
	else
		bResult = false;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 46D GET_CHAR_MODEL_SCREEN_RECT
int32
CRunningScript::CommandGetCharModelScreenRect(int32 command)
{
	CVector centre;
	CRect rect;
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	centre = *pPed * CModelInfo::GetColModel(pPed->GetModelIndex())->boundingSphere.center;
	float radius = CModelInfo::GetColModel(pPed->GetModelIndex())->boundingSphere.radius;
	rect = CRect(centre.x - radius, centre.z + radius, centre.x + radius, centre.z - radius);
	float left, unused, right, bottom, top;
	GetDistancesToScreenEdges(CVector(rect.left, centre.y, centre.z), &left, &unused, &unused, &unused);
	GetDistancesToScreenEdges(CVector(rect.right, centre.y, centre.z), &unused, &right, &unused, &unused);
	GetDistancesToScreenEdges(CVector(centre.x, centre.y, rect.bottom), &unused, &unused, &bottom, &unused);
	GetDistancesToScreenEdges(CVector(centre.x, centre.y, rect.top), &unused, &unused, &unused, &top);
	ScriptParams[0] = *(int32 *)&left;
	ScriptParams[1] = *(int32 *)&right;
	ScriptParams[2] = *(int32 *)&bottom;
	ScriptParams[3] = *(int32 *)&top;
	StoreParameters(&m_nIp, 4);
	return 0;
}

// 487 SET_CHAR_VALUE1D812
// name: Sanny Builder library
int32
CRunningScript::CommandSetCharDrawFootprints(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->m_nFootprintKind = ScriptParams[1];
	pPed->m_bloodyFootprintCountOrDeathTime = ScriptParams[2];
	return 0;
}

// 4A3 SET_CHAR_POINT_GUN_AT_CHAR
// Sanny Builder library: SET_CHAR_FORCED_THREAT_TO_CHAR
int32
CRunningScript::CommandSetCharPointGunAtChar(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->SetScriptTarget(pTarget);
	return 0;
}

// 4A4 SET_CHAR_POINT_GUN_AT_CAR
// Sanny Builder library: SET_CHAR_FORCED_THREAT_TO_CAR
int32
CRunningScript::CommandSetCharPointGunAtCar(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CVehicle *pTarget = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	pPed->SetScriptTarget(pTarget);
	return 0;
}

// 4AE CHANGE_CHAR_COLOUR_SET
int32
CRunningScript::CommandChangeCharColourSet(int32 command)
{
	char str[256];
	CollectParameters(&m_nIp, 2);
	int32 colour = ScriptParams[1];
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPedModelInfo *pInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(pPed->GetModelIndex());
	if (colour >= pInfo->m_numColours)
		sprintf(str, "CHANGE_CHAR_COLOUR_SET - There are %d colours - requested %d", pInfo->m_numColours, colour);
	pInfo->GetColourSet(colour, (CRGBA *)pPed->m_colours);
	pPed->m_nColourSet = colour;
	pPed->m_nScriptColourSet = -1;
	return 0;
}

// 4AF CHANGE_CHAR_SCRIPT_COLOUR_SET
int32
CRunningScript::CommandChangeCharScriptColourSet(int32 command)
{
	char str[256];
	CollectParameters(&m_nIp, 2);
	int32 colour = ScriptParams[1];
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPedModelInfo *pInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(pPed->GetModelIndex());
	if (colour >= pInfo->m_numScriptColours)
		sprintf(str, "CHANGE_CHAR_SCRIPT_COLOUR_SET - There are %d script colours - requested %d",
			pInfo->m_numScriptColours, colour);
	pInfo->GetScriptColourSet(colour, (CRGBA *)pPed->m_colours);
	pPed->m_nScriptColourSet = colour;
	pPed->m_nColourSet = -1;
	return 0;
}

// 4B0 GET_CHAR_COLOUR_SET
int32
CRunningScript::CommandGetCharColourSet(int32 command)
{
	char str[256]; // not used, name ours
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = pPed->m_nColourSet;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 4B1 GET_CHAR_SCRIPT_COLOUR_SET
int32
CRunningScript::CommandGetCharScriptColourSet(int32 command)
{
	char str[256]; // not used, name ours
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = pPed->m_nScriptColourSet;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 4B2 GET_NUM_CHAR_COLOUR_SETS
// name: Sanny Builder library
int32
CRunningScript::CommandGetNumberOfCharColourSets2(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = ((CPedModelInfo *)CModelInfo::GetModelInfo(pPed->GetModelIndex()))->m_numColours;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 4B3 GET_NUM_CHAR_SCRIPT_COLOUR_SETS
// name: Sanny Builder library
int32
CRunningScript::CommandGetNumberOfCharScriptColourSets(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = ((CPedModelInfo *)CModelInfo::GetModelInfo(pPed->GetModelIndex()))->m_numScriptColours;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 4B5 SET_CHAR_USES_COLLISION
// name: Sanny Builder library
int32
CRunningScript::CommandSetPedCollision(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bUsesCollision = ScriptParams[1] != 0;
	return 0;
}

// 4C2 SET_CHAR_NOT_KNOCKED_DOWN_BY_SHOTS
int32
CRunningScript::CommandSetCharNotKnockedDownByShots(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bNotKnockedDownByShots = ScriptParams[1];
	return 0;
}

// 4CF SET_CHAR_HEADING_LIMIT_LEFT
// name: Sanny Builder library
int32
CRunningScript::CommandSetAttachedPlayerVerticalCameraAngleMinLimit(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed && pPed->m_attachedTo && pPed->IsPlayer())
		((CPlayerPed *)pPed)->m_fAttachedCamMaxAlpha = DEGTORAD(GET_FLOAT_PARAM(1));
	return 0;
}

// 4D0 SET_CHAR_HEADING_LIMIT_RIGHT
// name: Sanny Builder library
int32
CRunningScript::CommandSetAttachedPlayerVerticalCameraAngleMaxLimit(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed && pPed->m_attachedTo && pPed->IsPlayer())
		((CPlayerPed *)pPed)->m_fAttachedCamMinAlpha = DEGTORAD(GET_FLOAT_PARAM(1));
	return 0;
}

// 4D3 CLEAR_LEADER_OF_FOLLOWERS
// name: Sanny Builder library
int32
CRunningScript::CommandClearCharLeadership(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	for (int32 i = 0; i < pPed->m_numNearPeds; i++)
		if (pPed->m_nearPeds[i]->m_leader == pPed)
			pPed->m_nearPeds[i]->ClearLeader();
	return 0;
}

// 4E6 SET_CHAR_RENDER_IN_CAR_FROM_ANY_DISTANCE
int32
CRunningScript::CommandSetCharRenderInCarFromAnyDistance(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed)
		pPed->bRenderInCarFromAnyDistance = ScriptParams[1];
	return 0;
}

// 4EE SET_CHAR_INVISIBLE
// name: Sanny Builder library
int32
CRunningScript::CommandMakeCharInvisible(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CVisibilityComponents::SetElementGroupAlpha(pPed->GetClump(), 0);
	return 0;
}

// 500 SET_CHAR_BIT79C
// name: Sanny Builder library
int32
CRunningScript::CommandSetCharCantBeAttackedByMembersOfGang(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->m_nGangsThatDoNotAttack |= 1 << ScriptParams[1];
	return 0;
}

// 501 CLEAR_CHAR_BIT79C
// name: Sanny Builder library
int32
CRunningScript::CommandSetCharCanBeAttackedByMembersOfGang(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->m_nGangsThatDoNotAttack &= ~(1 << ScriptParams[1]);
	return 0;
}

// 502 CLEAR_CHAR_BITS79C
// name: Sanny Builder library
int32
CRunningScript::CommandClearCharGangAttackedFlags(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->m_nGangsThatDoNotAttack = 0;
	return 0;
}

// 506 SET_CHAR_HIT_BY_SHOTS_AT_VEHICLE
int32
CRunningScript::CommandSetCharHitByShotsAtVehicle(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1])
		pPed->bHitByShotsAtVehicle = true;
	else
		pPed->bHitByShotsAtVehicle = false;
	return 0;
}

// 503 SET_CHAR_MOVES_WITHOUT_COLLISION
int32
CRunningScript::CommandSetCharMovesWithoutCollision(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed)
		pPed->bMovesWithoutCollision = ScriptParams[1] != 0;
	return 0;
}

// 505 SET_CHAR_ENTER_CAR_505
// name: Sanny Builder library
int32
CRunningScript::CommandCharAttackEntityUsingFlyby(int32 command)
{
	CollectParameters(&m_nIp, 4);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPhysical *pTarget;
	if (ScriptParams[1])
		pTarget = CPools::GetVehiclePool()->GetAt(ScriptParams[2]);
	else
		pTarget = CPools::GetPedPool()->GetAt(ScriptParams[2]);
	pPed->AttackUsingFlyby(pTarget, ScriptParams[3]);
	return 0;
}

// 504 UNUSED_504: only looks for the ped
// Sanny Builder library: NOP_CHAR_VCS_0504_COORDS
int32
CRunningScript::CommandUnused504(int32 command)
{
	CollectParameters(&m_nIp, 4);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	return 0;
}

// 508 SET_CHAR_CANNOT_BE_HIT_IN_FIGHT
int32
CRunningScript::CommandSetCharCannotBeHitInFight(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1])
		pPed->bCannotBeHitInFight = true;
	else
		pPed->bCannotBeHitInFight = false;
	return 0;
}

// 527 IS_CHAR_ON_FIRE
int32
CRunningScript::CommandIsCharOnFire(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag((pPed->m_pFire != nil) != false);
	return 0;
}

// 531 SET_CHAR_DOES_NOT_GET_BACK_ON
int32
CRunningScript::CommandSetCharDoesNotGetBackOn(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bDoesNotGetBackOn = ScriptParams[1];
	return 0;
}

// 542 SET_CHAR_IS_FREE_TO_ATTACK
int32
CRunningScript::CommandSetCharIsFreeToAttack(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1])
		pPed->bIsFreeToAttack = true;
	else
		pPed->bIsFreeToAttack = false;
	return 0;
}

// 543 SET_CHAR_DUCKS_LIKE_RANDOM_CHAR
int32
CRunningScript::CommandSetCharDucksLikeRandomChar(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1])
		pPed->bDucksLikeRandomChar = true;
	else
		pPed->bDucksLikeRandomChar = false;
	return 0;
}

// 54B SET_CHAR_DIVE_AWAY_SIDE: the car is not used
int32
CRunningScript::CommandSetCharDiveAwaySide(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	int32 value = ScriptParams[2];
	if (value < 3)
		if (value >= 0)
			pPed->m_nDiveAwaySide = value;
	return 0;
}

// 54D SET_CHAR_MOVES_OVER_WHEN_JACKED
int32
CRunningScript::CommandSetCharMovesOverWhenJacked(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1])
		pPed->bMovesOverWhenJacked = true;
	else
		pPed->bMovesOverWhenJacked = false;
	return 0;
}

// 557 SET_CHAR_FINDS_NODES_TO_TARGET
int32
CRunningScript::CommandSetCharFindsNodesToTarget(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1])
		pPed->bFindsNodesToTarget = true;
	else
		pPed->bFindsNodesToTarget = false;
	return 0;
}

// 558 SET_CHAR_NO_PATH_SEARCH_DISTANCE
int32
CRunningScript::CommandSetCharNoPathSearchDistance(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->m_nNoPathSearchDistance = ScriptParams[1];
	return 0;
}

// 563 SET_CHAR_CAN_BE_HELD
int32
CRunningScript::CommandSetCharCanBeHeld(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1])
		pPed->bCanBeHeld = true;
	else
		pPed->bCanBeHeld = false;
	return 0;
}
