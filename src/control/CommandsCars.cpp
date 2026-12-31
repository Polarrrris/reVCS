// Commands of the scripts: Cars. See Script.cpp for the table
#include "formats.h"
#include "tinyxml.h"
#include "palette.h"
#include "commands.h"
#include "ropes.h"

// belongs into CAutoPilot (notes/requests.md)
// Decides a chance, name ours
static inline bool
HasChance(float fProbability)
{
	return base::RandomReal() <= fProbability;
}

extern bool gbHidePlaneTrails; // 0x48A678, set and cleared by script command 534

// A vehicle that no longer exists, is wrecked or sinks (0x3D0370, name ours)
bool
IsVehicleNilOrWrecked(CVehicle *pVehicle)
{
	if (pVehicle) {
		if (pVehicle->GetStatus() == STATUS_WRECKED)
			return true;
		if (pVehicle->bIsDrowning)
			return true;
		return false;
	}
	return true;
}

// Missions that differ only in the point from which the route is left; name ours
static inline bool
IsSameCarMission(int32 missionA, int32 missionB)
{
	bool bSame = false;
	if (missionA == missionB)
		bSame = true;
	else if (missionA == MISSION_BLOCKCAR_FARAWAY || missionA == MISSION_BLOCKCAR_CLOSE) {
		if (missionB == MISSION_BLOCKCAR_FARAWAY || missionB == MISSION_BLOCKCAR_CLOSE)
			bSame = true;
	}
	return bSame;
}

// 48 CREATE_CAR
int32
CRunningScript::CommandCreateCar(int32 command)
{
	CVector pos;
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	if (CModelInfo::IsBoatModel(ScriptParams[0])) {
		CBoat *boat = new CBoat(ScriptParams[0], MISSION_VEHICLE);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		z = GetGroundZ(x, y, z);
		z += boat->GetDistanceFromCentreOfMassToBaseOfModel();
		boat->SetPosition(x, y, z);
		CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), boat, this);
		boat->SetStatus(STATUS_ABANDONED);
		boat->bIsLocked = true;
		boat->GetAutoPilot()->SetCarMission(MISSION_NONE);
		boat->GetAutoPilot()->SetTempAction(TEMPACT_NONE);
		boat->GetAutoPilot()->SetCruiseSpeed(20);
		boat->GetAutoPilot()->m_fMaxTrafficSpeed = 20.0f;
		if (m_bIsMissionScript)
			boat->bIsStaticWaitingForCollision = true;
		CWorld::Add(boat);
		ScriptParams[0] = CPools::GetVehiclePool()->GetIndex(boat);
		StoreParameters(&m_nIp, 1);
	} else {
		CVehicle *pCar;
		if (CModelInfo::IsBikeModel(ScriptParams[0])) {
			CBike *bike = new CBike(ScriptParams[0], MISSION_VEHICLE);
			pCar = bike;
			bike->bIsStanding = true;
		} else if (CModelInfo::IsBicycleModel(ScriptParams[0])) {
			CBicycle *bicycle = new CBicycle(ScriptParams[0], MISSION_VEHICLE);
			bicycle->bIsStanding = true;
			pCar = bicycle;
		} else if (CModelInfo::IsQuadModel(ScriptParams[0]))
			pCar = new CQuad(ScriptParams[0], MISSION_VEHICLE);
		else if (CModelInfo::IsHeliModel(ScriptParams[0]))
			pCar = new CHeli(ScriptParams[0], MISSION_VEHICLE);
		else if (CModelInfo::IsPlaneModel(ScriptParams[0]))
			pCar = new CAirplane(ScriptParams[0], MISSION_VEHICLE);
		else
			pCar = new CAutomobile(ScriptParams[0], MISSION_VEHICLE);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		z = GetGroundZ(x, y, z);
		z += pCar->GetDistanceFromCentreOfMassToBaseOfModel();
		pos = CVector(x, y, z);
		pCar->SetPosition(pos);
		CTheScripts::ClearSpaceForMissionEntity(pos, pCar, this);
		pCar->SetStatus(STATUS_ABANDONED);
		pCar->bIsLocked = true;
		CCarCtrl::JoinCarWithRoadSystem(pCar);
		pCar->GetAutoPilot()->SetCarMission(MISSION_NONE);
		pCar->GetAutoPilot()->SetTempAction(TEMPACT_NONE);
		pCar->GetAutoPilot()->SetDrivingStyle(DRIVINGSTYLE_STOP_FOR_CARS);
		pCar->GetAutoPilot()->SetCruiseSpeed(9);
		pCar->GetAutoPilot()->m_fMaxTrafficSpeed = 9.0f;
		pCar->GetAutoPilot()->m_aRoute[0].m_nLane = pCar->GetAutoPilot()->m_aRoute[1].m_nLane =
			pCar->GetAutoPilot()->m_aRoute[2].m_nLane = pCar->GetAutoPilot()->m_aRoute[3].m_nLane = 0;
		pCar->bEngineOn = false;
		pCar->m_nZoneLevel = gpTheZones->GetLevelFromPosition(&pos);
		pCar->bHasBeenOwnedByPlayer = true;
		if (m_bIsMissionScript)
			pCar->bIsStaticWaitingForCollision = true;
		CWorld::Add(pCar);
		ScriptParams[0] = CPools::GetVehiclePool()->GetIndex(pCar);
		StoreParameters(&m_nIp, 1);
	}
	if (m_bIsMissionScript)
		CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CAR, this);
	return 0;
}

// 49 DELETE_CAR
int32
CRunningScript::CommandDeleteCar(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (m_bIsMissionScript)
		CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CAR, this, false);
	if (pVehicle) {
		CWorld::Remove(pVehicle);
		CWorld::RemoveReferencesToDeletedObject(pVehicle);
		delete pVehicle;
	}
	return 0;
}

// 4A CAR_GOTO_COORDINATES
int32
CRunningScript::CommandCarGotoCoordinates(int32 command)
{
	CVehicle *pVehicle;
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	z += pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
	CVector pos(x, y, z);
	int8 mission = pVehicle->GetAutoPilot()->m_nCarMission;
	if (mission <= MISSION_GOTOCOORDS_STRAIGHT) {
		if (mission >= MISSION_GOTOCOORDS &&
			(pVehicle->GetAutoPilot()->m_vecDestinationCoors - pos).MagnitudeSqr() < SQR(0.1f))
			return 0;
	}
	if (CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, pos, false))
		pVehicle->GetAutoPilot()->SetCarMission(MISSION_GOTOCOORDS_STRAIGHT);
	else
		pVehicle->GetAutoPilot()->SetCarMission(MISSION_GOTOCOORDS);
	pVehicle->SetStatus(STATUS_PHYSICS);
	pVehicle->bEngineOn = true;
	int32 speed = pVehicle->GetAutoPilot()->m_nCruiseSpeed;
	pVehicle->GetAutoPilot()->SetCruiseSpeed(Max(speed, 1));
	pVehicle->GetAutoPilot()->m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	return 0;
}

// 4B CAR_WANDER_RANDOMLY
int32
CRunningScript::CommandCarWanderRandomly(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CCarCtrl::JoinCarWithRoadSystem(pVehicle);
	pVehicle->GetAutoPilot()->SetCarMission(MISSION_CRUISE);
	pVehicle->bEngineOn = true;
	int32 speed = pVehicle->GetAutoPilot()->m_nCruiseSpeed;
	pVehicle->GetAutoPilot()->SetCruiseSpeed(Max(speed, 1));
	pVehicle->GetAutoPilot()->m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	return 0;
}

// 4C CAR_SET_IDLE
int32
CRunningScript::CommandCarSetIdle(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->GetAutoPilot()->SetCarMission(MISSION_NONE);
	return 0;
}

// 4D GET_CAR_COORDINATES
int32
CRunningScript::CommandGetCarCoordinates(int32 command)
{
	CVehicle *pVehicle;
	CVector pos;
	float x, y, z;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pos = pVehicle->GetPosition();
	ScriptParams[0] = *(int32 *)&pos.x;
	ScriptParams[1] = *(int32 *)&pos.y;
	ScriptParams[2] = *(int32 *)&pos.z;
	StoreParameters(&m_nIp, 3);
	return 0;
}

// Sets a vehicle down for the script and puts it on the road again (0x3D0C80, name ours)
void
SetCarCoordinates(CRunningScript *script, CVehicle *pVehicle, float x, float y, float z, bool bDontAddHeight)
{
	if (!bDontAddHeight)
		z += pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
	pVehicle->SetIsStatic(false);
	if (pVehicle->GetVehicleType() == VEHICLE_TYPE_BOAT || pVehicle->GetVehicleType() == VEHICLE_TYPE_JETSKI) {
		pVehicle->Teleport(CVector(x, y, z));
		CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pVehicle, script);
	} else {
		pVehicle->Teleport(CVector(x, y, z));
		CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pVehicle, script);
		switch (pVehicle->GetAutoPilot()->m_nCarMission) {
		case MISSION_CRUISE: CCarCtrl::JoinCarWithRoadSystem(pVehicle); break;
		case MISSION_RAMPLAYER_FARAWAY:
		case MISSION_RAMPLAYER_CLOSE:
		case MISSION_BLOCKPLAYER_FARAWAY:
		case MISSION_BLOCKPLAYER_CLOSE:
		case MISSION_BLOCKPLAYER_HANDBRAKESTOP:
			CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, FindPlayerCoors(), false);
			break;
		case MISSION_GOTOCOORDS:
		case MISSION_GOTOCOORDS_STRAIGHT:
		case MISSION_GOTOCOORDS_ACCURATE:
		case MISSION_GOTO_COORDS_STRAIGHT_ACCURATE:
			CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, pVehicle->GetAutoPilot()->GetDestinationCoors(), false);
			break;
		case MISSION_RAMCAR_FARAWAY:
		case MISSION_RAMCAR_CLOSE:
		case MISSION_BLOCKCAR_FARAWAY:
		case MISSION_BLOCKCAR_CLOSE:
		case MISSION_BLOCKCAR_HANDBRAKESTOP:
			if (pVehicle->GetAutoPilot()->m_pTargetCar)
				CCarCtrl::JoinCarWithRoadSystemGotoCoors(
					pVehicle, pVehicle->GetAutoPilot()->m_pTargetCar->GetPosition(), false);
			else
				CCarCtrl::JoinCarWithRoadSystemGotoCoors(
					pVehicle, pVehicle->GetAutoPilot()->GetDestinationCoors(), false);
			break;
		case MISSION_NONE:
		case MISSION_WAITFORDELETION:
		case MISSION_EMERGENCYVEHICLE_STOP:
		case MISSION_STOP_FOREVER:
		case MISSION_GOTOCOORDS_ASTHECROWSWIMS:
		case MISSION_HELI_FLYTOCOORS:
		case MISSION_ATTACKPLAYER:
		case MISSION_PLANE_FLYTOCOORS: break;
		}
	}
}

// 4E SET_CAR_COORDINATES
int32
CRunningScript::CommandSetCarCoordinates(int32 command)
{
	CVehicle *pVehicle;
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	::SetCarCoordinates(this, pVehicle, x, y, z, false);
	return 0;
}

// 422 SET_CAR_COORDINATES_NO_LOAD
// Sanny Builder library: SET_CAR_COORDINATES_NO_OFFSET
int32
CRunningScript::CommandSetCarCoordinatesNoLoad(int32 command)
{
	CollectParameters(&m_nIp, 4);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	float x = GET_FLOAT_PARAM(1);
	float y = GET_FLOAT_PARAM(2);
	float z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	SetCarCoordinates(this, pVehicle, x, y, z, true);
	return 0;
}

// 4F IS_CAR_STILL_ALIVE
int32
CRunningScript::CommandIsCarStillAlive(int32 command)
{
	CVehicle *pVehicle;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (pVehicle)
		bResult = IsVehicleNilOrWrecked(pVehicle) == false;
	else
		bResult = false;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 50 SET_CAR_CRUISE_SPEED
int32
CRunningScript::CommandSetCarCruiseSpeed(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->GetAutoPilot()->SetCruiseSpeed((int8)GET_FLOAT_PARAM(1));
	pVehicle->GetAutoPilot()->SetCruiseSpeed(Min(
		(float)pVehicle->GetAutoPilot()->m_nCruiseSpeed, 60.0f * pVehicle->pHandling->Transmission.fMaxCruiseVelocity));
	return 0;
}

// 4FA SET_CAR_MAY_USE_DISABLED_ROADS
int32
CRunningScript::CommandSetCarMayUseDisabledRoads(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->bMayUseDisabledRoads = (uint8)ScriptParams[1];
	return 0;
}

// 51 SET_CAR_DRIVING_STYLE
int32
CRunningScript::CommandSetCarDrivingStyle(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->GetAutoPilot()->SetDrivingStyle((int8)ScriptParams[1]);
	return 0;
}

// 52 SET_CAR_MISSION
int32
CRunningScript::CommandSetCarMission(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (!IsSameCarMission(pVehicle->GetAutoPilot()->m_nCarMission, ScriptParams[1])) {
		int8 mission = ScriptParams[1];
		pVehicle->GetAutoPilot()->SetCarMission(mission);
		if (ScriptParams[1] != MISSION_EMERGENCYVEHICLE_STOP)
			CCarCtrl::JoinCarWithRoadSystem(pVehicle);
		pVehicle->GetAutoPilot()->m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	}
	pVehicle->bEngineOn = true;
	return 0;
}

// 53 IS_CAR_IN_AREA_2D
int32
CRunningScript::CommandIsCarInArea2d(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 6);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(pVehicle->IsWithinArea(
						  GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4)) != false);
	if (ScriptParams[5])
		CTheScripts::HighlightImportantArea((uint32)this + m_nIp, GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2),
			GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4), MAP_Z_NONE);
	return 0;
}

// 54 IS_CAR_IN_AREA_3D
int32
CRunningScript::CommandIsCarInArea3d(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 8);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(pVehicle->IsWithinArea(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3),
						  GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5), GET_FLOAT_PARAM(6)) != false);
	if (ScriptParams[7])
		CTheScripts::HighlightImportantArea((uint32)this + m_nIp, GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2),
			GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5), (GET_FLOAT_PARAM(3) + GET_FLOAT_PARAM(6)) / 2);
	return 0;
}

// A0 IS_CAR_DEAD
int32
CRunningScript::CommandIsCarDead(int32 command)
{
	CVehicle *pVehicle;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	bResult = false;
	if (!pVehicle)
		bResult = true;
	else if (IsVehicleNilOrWrecked(pVehicle))
		bResult = true;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// A6 IS_CAR_MODEL
int32
CRunningScript::CommandIsCarModel(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(pVehicle->GetModelIndex() == ScriptParams[1]);
	return 0;
}

// A7 GIVE_CAR_ALARM
int32
CRunningScript::CommandGiveCarAlarm(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->m_nAlarmState = -1;
	return 0;
}

// 4D1 START_CAR_ALARM
// name: Sanny Builder library
int32
CRunningScript::CommandTriggerCarAlarm(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->m_nAlarmState = 15000;
	return 0;
}

// A8 IS_CAR_CRUSHED
int32
CRunningScript::CommandIsCarCrushed(int32 command)
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag((CGarages::HasCarBeenCrushed(ScriptParams[0])) != false);
	return 0;
}

// A9 CREATE_CAR_GENERATOR
int32
CRunningScript::CommandCreateCarGenerator(int32 command)
{
	CollectParameters(&m_nIp, 12);
	ScriptParams[0] = CTheCarGenerators::CreateCarGenerator(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2),
		GET_FLOAT_PARAM(3), ScriptParams[4], ScriptParams[5], ScriptParams[6], ScriptParams[7], ScriptParams[8],
		ScriptParams[9], ScriptParams[10], ScriptParams[11]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// AA SWITCH_CAR_GENERATOR
int32
CRunningScript::CommandSwitchCarGenerator(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CCarGenerator *pCarGen = &CTheCarGenerators::CarGeneratorArray[(uint16)ScriptParams[0]];
	if (ScriptParams[1] == 0) {
		pCarGen->SwitchOff();
	} else if (ScriptParams[1] > 100) {
		pCarGen->SwitchOn();
	} else {
		uint16 uses = ScriptParams[1];
		pCarGen->SwitchOn();
		pCarGen->SetUsesRemaining(uses);
	}
	return 0;
}

// D0 GET_CAR_HEADING
int32
CRunningScript::CommandGetCarHeading(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	float angle = pVehicle->GetForward().Heading();
	angle = RADTODEG(angle);
	if (angle < 0.0f)
		angle += 360.0f;
	if (angle > 360.0f)
		angle -= 360.0f;
	SET_FLOAT_PARAM(0, angle);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// D1 SET_CAR_HEADING
int32
CRunningScript::CommandSetCarHeading(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->SetHeading(DEGTORAD(GET_FLOAT_PARAM(1)));
	return 0;
}

// D8 IS_CAR_HEALTH_GREATER
int32
CRunningScript::CommandIsCarHealthGreater(int32 command)
{
	CVehicle *pVehicle;
	bool bResult;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	bResult = false;
	if (pVehicle->m_fHealth > ScriptParams[1])
		bResult = true;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// DC IS_CAR_STUCK_ON_ROOF
int32
CRunningScript::CommandIsCarStuckOnRoof(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag((CTheScripts::UpsideDownCars.HasCarBeenUpsideDownForAWhile(ScriptParams[0], this)) != false);
	return 0;
}

// DD ADD_UPSIDEDOWN_CAR_CHECK
int32
CRunningScript::CommandAddUpsidedownCarCheck(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CTheScripts::UpsideDownCars.AddCarToCheck(ScriptParams[0], this);
	return 0;
}

// DE REMOVE_UPSIDEDOWN_CAR_CHECK
int32
CRunningScript::CommandRemoveUpsidedownCarCheck(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CTheScripts::UpsideDownCars.RemoveCarFromCheck(ScriptParams[0]);
	return 0;
}

// 100 IS_CAR_STOPPED_IN_AREA_2D, 101 IS_CAR_STOPPED_IN_AREA_3D
int32
CRunningScript::CommandIsCarStoppedInArea2d(int32 command)
{
	CarInAreaCheckCommand(command, &m_nIp);
	return 0;
}

// 111 IS_CAR_STOPPED
int32
CRunningScript::CommandIsCarStopped(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(CTheScripts::IsVehicleStopped(pVehicle, this) != false);
	return 0;
}

// 113 MARK_CAR_AS_NO_LONGER_NEEDED
int32
CRunningScript::CommandMarkCarAsNoLongerNeeded(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CTheScripts::CleanUpThisVehicle(pVehicle);
	if (m_bIsMissionScript)
		CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CAR, this, false);
	return 0;
}

// 116 DONT_REMOVE_CAR
int32
CRunningScript::CommandDontRemoveCar(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CAR, this, false);
	return 0;
}

// 123 GET_NUMBER_OF_PASSENGERS
int32
CRunningScript::CommandGetNumberOfPassengers(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = pVehicle->GetNumPassengers();
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 124 GET_MAXIMUM_NUMBER_OF_PASSENGERS
int32
CRunningScript::CommandGetMaximumNumberOfPassengers(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = pVehicle->m_nNumMaxPassengers;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 125 SET_CAR_DENSITY_MULTIPLIER
int32
CRunningScript::CommandSetCarDensityMultiplier(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CCarCtrl::CarDensityMultiplier = GET_FLOAT_PARAM(0);
	return 0;
}

// 126 SET_CAR_HEAVY
int32
CRunningScript::CommandSetCarHeavy(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0) {
		pVehicle->bIsHeavy = true;
		pVehicle->m_fMass = 3.0f * pVehicle->pHandling->fMass;
		pVehicle->m_fTurnMass = 5.0f * pVehicle->pHandling->fTurnMass;
	} else {
		pVehicle->bIsHeavy = false;
		pVehicle->m_fMass = pVehicle->pHandling->fMass;
		pVehicle->m_fTurnMass = pVehicle->pHandling->fTurnMass;
	}
	if (pVehicle->GetVehicleType() == VEHICLE_TYPE_BOAT || pVehicle->GetVehicleType() == VEHICLE_TYPE_JETSKI)
		pVehicle->m_fBuoyancy = pVehicle->m_fMass * 0.8f / pVehicle->pHandling->nPercentSubmerged;
	return 0;
}

// 4BE SET_CAR_MASS_MULTIPLIERS: 1.0 = the mass of the handling data
// name: Sanny Builder library
int32
CRunningScript::CommandSetCarMassCoefficientValues(int32 command)
{
	CollectParameters(&m_nIp, 3);
	float mass = GET_FLOAT_PARAM(1);
	float turnMass = GET_FLOAT_PARAM(2);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (mass != 1.0f || turnMass != 1.0f)
		pVehicle->bIsHeavy = true;
	else
		pVehicle->bIsHeavy = false;
	pVehicle->m_fMass = mass * pVehicle->pHandling->fMass;
	pVehicle->m_fTurnMass = turnMass * pVehicle->pHandling->fTurnMass;
	return 0;
}

// 12C IS_CAR_IN_AIR_PROPER
int32
CRunningScript::CommandIsCarInAirProper(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(pVehicle->m_nCollisionRecords == 0);
	return 0;
}

// 12D IS_CAR_UPSIDEDOWN
int32
CRunningScript::CommandIsCarUpsidedown(int32 command)
{
	CVector pos;
	CVehicle *pVehicle;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	bResult = false;
	pos = pVehicle->GetUp();
	if (pos.z <= -0.97f)
		bResult = true;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 13A LOCK_CAR_DOORS
int32
CRunningScript::CommandLockCarDoors(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->m_nDoorLock = (eCarLock)ScriptParams[1];
	return 0;
}

// 13B EXPLODE_CAR
int32
CRunningScript::CommandExplodeCar(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->bCanBeDamaged = true;
	pVehicle->BlowUpCar(nil, false);
	return 0;
}

// 13D IS_CAR_UPRIGHT
int32
CRunningScript::CommandIsCarUpright(int32 command)
{
	CVector pos;
	CVehicle *pVehicle;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	bResult = false;
	pos = pVehicle->GetUp();
	if (pos.z >= 0.0f)
		bResult = true;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 149 IS_CAR_ARMED_WITH_ANY_BOMB
int32
CRunningScript::CommandIsCarArmedWithAnyBomb(int32 command)
{
	bool bResult;
	CollectParameters(&m_nIp, 1);
	CAutomobile *pCar = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (pCar->m_bombType != 0)
		bResult = true;
	else
		bResult = false;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 14C SET_CAR_HEALTH
int32
CRunningScript::CommandSetCarHealth(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->m_fHealth = ScriptParams[1];
	return 0;
}

// 14E GET_CAR_HEALTH
int32
CRunningScript::CommandGetCarHealth(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = pVehicle->m_fHealth;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 14F IS_CAR_ARMED_WITH_BOMB
int32
CRunningScript::CommandIsCarArmedWithBomb(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CAutomobile *pCar = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(pCar->m_bombType == ScriptParams[1]);
	return 0;
}

// 150 CHANGE_CAR_COLOUR
int32
CRunningScript::CommandChangeCarColour(int32 command)
{
	char str[256];
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 3);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] >= 256 || ScriptParams[2] >= 256)
		sprintf(str, "CHANGE_CAR_COLOUR - Colours must be less than %d", 256);
	pVehicle->m_currentColour1 = cColourPalette::Instance()->GetColour(ScriptParams[1] + 128);
	pVehicle->m_currentColour2 = cColourPalette::Instance()->GetColour(ScriptParams[2] + 128);
	return 0;
}

// 15C ARM_CAR_WITH_BOMB
int32
CRunningScript::CommandArmCarWithBomb(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	((CAutomobile *)pVehicle)->m_bombType = ScriptParams[1];
	((CAutomobile *)pVehicle)->m_pBombRigger = FindPlayerPed();
	return 0;
}

// 1A6 SET_CAN_RESPRAY_CAR
int32
CRunningScript::CommandSetCanResprayCar(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1])
		((CAutomobile *)pVehicle)->bFixedColour = false;
	else
		((CAutomobile *)pVehicle)->bFixedColour = true;
	return 0;
}

// 1AB IS_BOAT
int32
CRunningScript::CommandIsBoat(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BOAT);
	return 0;
}

// 1B0 SET_CAR_ONLY_DAMAGED_BY_PLAYER
int32
CRunningScript::CommandSetCarOnlyDamagedByPlayer(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pVehicle->bOnlyDamagedByPlayer = true;
	else
		pVehicle->bOnlyDamagedByPlayer = false;
	return 0;
}

// 1B2 SET_CAR_PROOFS
int32
CRunningScript::CommandSetCarProofs(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 6);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pVehicle->bBulletProof = true;
	else
		pVehicle->bBulletProof = false;
	if (ScriptParams[2] != 0)
		pVehicle->bFireProof = true;
	else
		pVehicle->bFireProof = false;
	if (ScriptParams[3] != 0)
		pVehicle->bExplosionProof = true;
	else
		pVehicle->bExplosionProof = false;
	if (ScriptParams[4] != 0)
		pVehicle->bCollisionProof = true;
	else
		pVehicle->bCollisionProof = false;
	if (ScriptParams[5] != 0)
		pVehicle->bMeleeProof = true;
	else
		pVehicle->bMeleeProof = false;
	return 0;
}

// 1B3 IS_CAR_IN_WATER
int32
CRunningScript::CommandIsCarInWater(int32 command)
{
	bool bResult;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	bResult = false;
	if (pVehicle && pVehicle->bIsInWater)
		bResult = true;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 1B6 CAR_GOTO_COORDINATES_ACCURATE
int32
CRunningScript::CommandCarGotoCoordinatesAccurate(int32 command)
{
	CVehicle *pVehicle;
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	z += pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
	CVector pos(x, y, z);
	int8 mission = pVehicle->GetAutoPilot()->m_nCarMission;
	if (mission <= MISSION_GOTO_COORDS_STRAIGHT_ACCURATE) {
		if (mission >= MISSION_GOTOCOORDS_ACCURATE &&
			(pVehicle->GetAutoPilot()->m_vecDestinationCoors - pos).MagnitudeSqr() < SQR(0.1f))
			return 0;
	}
	if (CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, CVector(x, y, z), false))
		pVehicle->GetAutoPilot()->SetCarMission(MISSION_GOTO_COORDS_STRAIGHT_ACCURATE);
	else
		pVehicle->GetAutoPilot()->SetCarMission(MISSION_GOTOCOORDS_ACCURATE);
	pVehicle->SetStatus(STATUS_PHYSICS);
	pVehicle->bEngineOn = true;
	int32 speed = pVehicle->GetAutoPilot()->m_nCruiseSpeed;
	pVehicle->GetAutoPilot()->SetCruiseSpeed(Max(speed, 1));
	pVehicle->GetAutoPilot()->m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	return 0;
}

// 1B7 IS_CAR_ON_SCREEN
int32
CRunningScript::CommandIsCarOnScreen(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CVector center = pVehicle->GetBoundCentre();
	UpdateCompareFlag(TheCamera.IsSphereVisible(center, pVehicle->GetBoundRadius()) != false);
	return 0;
}

// 1BF BOAT_GOTO_COORDS
int32
CRunningScript::CommandBoatGotoCoords(int32 command)
{
	CVehicle *pVehicle;
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	float level; // not set if z is given, the original uses it all the same
	if (z == MAP_Z_NONE || z <= MAP_Z_LOW_LIMIT)
		CWaterLevel::GetWaterLevel(x, y, z, &level, false);
	z = level;
	pVehicle->GetAutoPilot()->SetCarMission(MISSION_GOTOCOORDS_ASTHECROWSWIMS);
	pVehicle->GetAutoPilot()->m_vecDestinationCoors.x = x;
	pVehicle->GetAutoPilot()->m_vecDestinationCoors.y = y;
	pVehicle->GetAutoPilot()->m_vecDestinationCoors.z = z;
	pVehicle->SetStatus(STATUS_PHYSICS);
	pVehicle->bEngineOn = true;
	int32 speed = pVehicle->GetAutoPilot()->m_nCruiseSpeed;
	pVehicle->GetAutoPilot()->SetCruiseSpeed(Max(speed, 1));
	pVehicle->GetAutoPilot()->m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	return 0;
}

// 1C0 BOAT_STOP
int32
CRunningScript::CommandBoatStop(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->GetAutoPilot()->SetCarMission(MISSION_NONE);
	pVehicle->SetStatus(STATUS_PHYSICS);
	pVehicle->bEngineOn = false;
	pVehicle->GetAutoPilot()->SetCruiseSpeed(0);
	return 0;
}

// 1C3 SET_BOAT_CRUISE_SPEED
int32
CRunningScript::CommandSetBoatCruiseSpeed(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPools::GetVehiclePool()->GetAt(ScriptParams[0])->GetAutoPilot()->SetCruiseSpeed(GET_FLOAT_PARAM(1));
	return 0;
}

// 1CA GET_CAR_SPEED
int32
CRunningScript::CommandGetCarSpeed(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	float speed = pVehicle->GetMoveSpeed().Magnitude() * GAME_SPEED_TO_METERS_PER_SECOND;
	if (DotProduct(pVehicle->GetMoveSpeed(), pVehicle->GetForward()) < 0.0f)
		speed = -speed;
	SET_FLOAT_PARAM(0, speed);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 1D4 GET_CAR_FORWARD_X
int32
CRunningScript::CommandGetCarForwardX(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	float forwardX = pVehicle->GetForward().x / pVehicle->GetForward().Magnitude2D();
	SET_FLOAT_PARAM(0, forwardX);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 1D5 GET_CAR_FORWARD_Y
int32
CRunningScript::CommandGetCarForwardY(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	float forwardY = pVehicle->GetForward().y / pVehicle->GetForward().Magnitude2D();
	SET_FLOAT_PARAM(0, forwardY);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 1EF HAS_CAR_BEEN_DAMAGED_BY_WEAPON
int32
CRunningScript::CommandHasCarBeenDamagedByWeapon(int32 command)
{
	bool bResult;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	bResult = false;
	if (pVehicle) {
		if (ScriptParams[1] == WEAPONTYPE_ANYMELEE || ScriptParams[1] == WEAPONTYPE_ANYWEAPON)
			bResult = CheckDamagedWeaponType(pVehicle->m_nLastWeaponToDamage, ScriptParams[1]) != 0;
		else if (pVehicle->m_nLastWeaponToDamage == ScriptParams[1])
			bResult = true;
		else
			bResult = false;
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 1F2 ANCHOR_BOAT
int32
CRunningScript::CommandAnchorBoat(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		((CBoat *)pVehicle)->m_bIsAnchored = true;
	else
		((CBoat *)pVehicle)->m_bIsAnchored = false;
	return 0;
}

// 1F6 GET_RANDOM_CAR_OF_TYPE_IN_AREA
int32
CRunningScript::CommandGetRandomCarOfTypeInArea(int32 command)
{
	CVehicle *pVehicle;
	int32 handle;
	CollectParameters(&m_nIp, 5);
	handle = -1;
	int32 i = CPools::GetVehiclePool()->GetSize();
	while (i-- && handle == -1) {
		pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (!pVehicle)
			continue;
		if (pVehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_CAR &&
			pVehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_BIKE)
			continue;
		if (pVehicle->bIsLawEnforcer)
			continue;
		if (pVehicle->GetModelIndex() != ScriptParams[4] && ScriptParams[4] >= 0)
			continue;
		//! MAYBE: the variable is used for the new value as well, needed for the match
		uint8 createdBy = pVehicle->VehicleCreatedBy;
		if (createdBy != RANDOM_VEHICLE)
			continue;
		if (!pVehicle->IsWithinArea(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3)))
			continue;
		handle = CPools::GetVehiclePool()->GetIndex(pVehicle);
		//! FAKE: through a variable: the constant is not shared with VEHICLE_APPEARANCE_BIKE in the original
		createdBy = MISSION_VEHICLE;
		pVehicle->VehicleCreatedBy = createdBy;
		++CCarCtrl::NumMissionCars;
		--CCarCtrl::NumRandomCars;
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(handle, CLEANUP_CAR, this);
	}
	ScriptParams[0] = handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 1FA SET_CAR_RAM_CAR
int32
CRunningScript::CommandSetCarRamCar(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CVehicle *pTarget = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	CCarAI::TellCarToRamOtherCar(pVehicle, pTarget);
	return 0;
}

// 1FE SET_CAR_BIG_WHEELS
int32
CRunningScript::CommandSetCarBigWheels(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CAutomobile *pCar = (CAutomobile *)pVehicle;
	if (ScriptParams[1] != 0)
		pCar->bBigWheels = true;
	else
		pCar->bBigWheels = false;
	return 0;
}

// 201 SET_CAR_VISIBLE
int32
CRunningScript::CommandSetCarVisible(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pVehicle->bIsVisible = true;
	else
		pVehicle->bIsVisible = false;
	return 0;
}

// 21D SWITCH_CAR_RADIO
int32
CRunningScript::CommandSwitchCarRadio(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		DMAudio.ChangeMusicMode(1);
	else
		DMAudio.ChangeMusicMode(0);
	return 0;
}

// 22E SWITCH_CAR_SIREN
int32
CRunningScript::CommandSwitchCarSiren(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pVehicle->m_bSirenOrAlarm = true;
	else
		pVehicle->m_bSirenOrAlarm = false;
	return 0;
}

// 230 SET_CAR_WATERTIGHT
int32
CRunningScript::CommandSetCarWatertight(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (pVehicle->m_vehType == VEHICLE_TYPE_CAR) {
		CAutomobile *pCar = (CAutomobile *)pVehicle;
		if (ScriptParams[1] != 0)
			pCar->bWaterTight = true;
		else
			pCar->bWaterTight = false;
	} else if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
		CBike *pBike = (CBike *)pVehicle;
		if (ScriptParams[1] != 0)
			pBike->bWaterTight = true;
		else
			pBike->bWaterTight = false;
	}
	return 0;
}

// 233 TURN_CAR_TO_FACE_COORD
int32
CRunningScript::CommandTurnCarToFaceCoord(int32 command)
{
	CVector pos;
	CVector dist;
	CVehicle *pVehicle;
	float x, y;
	CollectParameters(&m_nIp, 3);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pos = pVehicle->GetPosition();
	dist = pos - CVector(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), 0.0f);
	float angle = CGeneral::GetATanOfXY(dist.x, dist.y);
	float heading = angle + HALFPI;
	if (heading > TWOPI)
		heading -= TWOPI;
	pVehicle->SetHeading(heading);
	return 0;
}

// 236 SET_CAR_STATUS
int32
CRunningScript::CommandSetCarStatus(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->SetStatus(ScriptParams[1]);
	return 0;
}

// 23D SET_CAR_STRONG
int32
CRunningScript::CommandSetCarStrong(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pVehicle->bTakeLessDamage = true;
	else
		pVehicle->bTakeLessDamage = false;
	return 0;
}

// 246 CLEAR_AREA_OF_CARS
int32
CRunningScript::CommandClearAreaOfCars(int32 command)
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
	CWorld::ClearCarsFromArea(infX, infY, infZ, supX, supY, supZ);
	return 0;
}

// 24E CREATE_RANDOM_CAR_FOR_CAR_PARK
int32
CRunningScript::CommandCreateRandomCarForCarPark(int32 command)
{
	CVector pos;
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	if (CCarCtrl::NumRandomCars < 30) {
		uint16 attempts = 0;
		int32 model = -1;
		bool bSkipBike = true; // name ours: the first bike found is left out
		int32 index = CGeneral::GetRandomNumberInRange(0, MAXVEHICLESLOADED);
		for (; model == -1 && attempts < MAXVEHICLESLOADED; attempts++) {
			model = CStreaming::GetLoadedVehicle(index);
			if (bSkipBike && model != -1 && CModelInfo::IsBikeModel(model)) {
				bSkipBike = false;
				model = -1;
			}
			if (model != -1) {
				if (CModelInfo::IsCarModel(model) || CModelInfo::IsBikeModel(model)) {
					// Every number that the original names, read out of its comparisons; the negative ones are cars
					// that are not in this game (names not known)
					switch (model) {
					case MI_CAR_960:
					case MI_CHEETAH:
					case MI_BANSHEE:
					case MI_PEREN:
					case MI_BOBCAT:
					case MI_ESPERANT:
					case MI_GLENDALE:
					case MI_GREENWOO:
					case MI_IDAHO:
					case MI_MANANA:
					case MI_OCEANIC:
					case MI_STALLION:
					case MI_PONY:
					case MI_SENTINEL:
					case MI_PCJ600:
					case MI_MOONBEAM:
					case MI_RUMPO:
					case MI_TAXI:
					case MI_FAGGIO:
					case MI_VIRGO:
					case MI_STINGER:
					case MI_INFERNUS:
					case MI_REGINA:
					case MI_SABRE:
					case MI_WASHING: break;
					case MI_CADDY_VC:
					case MI_TRUCK_999:
					case MI_CAR_998:
					case MI_DINGHY_VC:
					case MI_SEASPAR_VC:
					case MI_SPARROW_VC:
					case MI_VOODOO_VC:
					case MI_CAR_993:
					case MI_SIREN_992:
					case MI_PHEONIX_VC:
					case MI_CAR_990:
					case MI_LOVEFIST:
					case MI_CAR_988:
					case MI_CAR_987:
					case MI_CAR_986:
					case MI_CAR_985:
					case MI_RCBARON:
					case MI_VCNMAV_VC:
					case MI_RCRAIDER:
					case MI_RCGOBLIN:
					case MI_SCOOTER_969:
					case MI_SCOOTER_968:
					case MI_BFINJECT_VC:
					case MI_BUS:
					case MI_HEARSE:
					case MI_MAVERICK_VC:
					case MI_DEADDODO:
					case MI_CAR_961:
					case MI_BORGNINE:
					case MI_SECURICA_VC:
					case MI_TOPFUN_VC:
					case MI_CAR_956:
					case MI_CAR_955:
					case MI_RCBANDIT:
					case MI_KAUFMAN:
					case MI_BAGGAGE:
					case MI_BURRITO:
					case MI_CABBIE:
					case MI_SPEEDER2:
					case MI_DELUXO:
					case MI_FBICAR:
					case MI_FIRETRUCK:
					case MI_HERMES:
					case MI_LANDSTAL:
					case MI_VICECHEE:
					case MI_POLICE:
					case MI_PATRIOT:
					case MI_REEFER:
					case MI_SPEEDER:
					case MI_LINERUN:
					case MI_BARRACKS:
					case MI_PREDATOR:
					case MI_FLATBED:
					case MI_AMBULAN:
					case MI_STRETCH:
					case MI_FREEWAY:
					case MI_ENFORCER:
					case MI_BOXVIL:
					case MI_BENSON:
					case MI_COACH:
					case MI_MULE:
					case MI_VOODOO:
					case MI_TRASH:
					case MI_YANKEE:
					case MI_MRWHOOP:
					case MI_SANDKING:
					case MI_RHINO:
					case MI_MARQUIS:
					case MI_RIO:
					case MI_TROPIC:
					case MI_SQUALO:
					case MI_JETMAX:
					case MI_MESA:
					case MI_POLMAV:
					case MI_COMET:
					case MI_GANGBUR:
					case MI_SABRETB:
					case MI_HUNTER:
					case MI_COASTG:
					case MI_SKIMMER:
					case MI_AIRTRAIN: model = -1; break;
					default: model = -1; break;
					}
				} else
					model = -1;
			}
			if (++index >= MAXVEHICLESLOADED)
				index = 0;
		}
		if (model != -1) {
			CVehicle *car;
			if (CModelInfo::IsBikeModel(model)) {
				CBike *bike = new CBike(model, RANDOM_VEHICLE);
				bike->bIsStanding = true;
				car = bike;
			} else
				car = new CAutomobile(model, RANDOM_VEHICLE);
			x = GET_FLOAT_PARAM(0);
			y = GET_FLOAT_PARAM(1);
			z = GET_FLOAT_PARAM(2);
			z += car->GetHeightAboveRoad();
			pos = CVector(x, y, z);
			car->SetPosition(pos);
			car->SetHeading(DEGTORAD(GET_FLOAT_PARAM(3)));
			CTheScripts::ClearSpaceForMissionEntity(pos, car, this);
			car->SetStatus(STATUS_ABANDONED);
			car->bIsLocked = false;
			car->bIsCarParkVehicle = true;
			CCarCtrl::JoinCarWithRoadSystem(car);
			car->GetAutoPilot()->SetCarMission(MISSION_NONE);
			car->GetAutoPilot()->SetTempAction(TEMPACT_NONE);
			car->GetAutoPilot()->SetDrivingStyle(DRIVINGSTYLE_STOP_FOR_CARS);
			car->GetAutoPilot()->m_nCruiseSpeed = 9;
			car->GetAutoPilot()->m_fMaxTrafficSpeed = 9.0f;
			car->GetAutoPilot()->m_aRoute[0].m_nLane = car->GetAutoPilot()->m_aRoute[1].m_nLane =
				car->GetAutoPilot()->m_aRoute[2].m_nLane = car->GetAutoPilot()->m_aRoute[3].m_nLane = 0;
			car->bEngineOn = false;
			car->m_nZoneLevel = gpTheZones->GetLevelFromPosition(&pos);
			CWorld::Add(car);
		}
	}
	return 0;
}

// 251 IS_CAR_VISIBLY_DAMAGED
int32
CRunningScript::CommandIsCarVisiblyDamaged(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	bool flag = true;
	if (!pVehicle->bIsDamaged)
		flag = false;
	UpdateCompareFlag(flag);
	return 0;
}

// 254 ADD_STUCK_CAR_CHECK
int32
CRunningScript::CommandAddStuckCarCheck(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 3);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CTheScripts::StuckCars.AddCarToCheck(ScriptParams[0], GET_FLOAT_PARAM(1), ScriptParams[2], this);
	return 0;
}

// 255 REMOVE_STUCK_CAR_CHECK
int32
CRunningScript::CommandRemoveStuckCarCheck(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CTheScripts::StuckCars.RemoveCarFromCheck(ScriptParams[0]);
	return 0;
}

// 256 IS_CAR_STUCK
int32
CRunningScript::CommandIsCarStuck(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag((CTheScripts::StuckCars.HasCarBeenStuckForAWhile(ScriptParams[0], this)) != false);
	return 0;
}

// 26D SET_UPSIDEDOWN_CAR_NOT_DAMAGED
int32
CRunningScript::CommandSetUpsidedownCarNotDamaged(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CAutomobile *pCar = (CAutomobile *)pVehicle;
	if (ScriptParams[1] != 0)
		pCar->bNotDamagedUpsideDown = true;
	else
		pCar->bNotDamagedUpsideDown = false;
	return 0;
}

// 273 GET_CAR_COLOURS
int32
CRunningScript::CommandGetCarColours(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	// the colours are no longer numbers: the two parameters are stored as they are
	StoreParameters(&m_nIp, 2);
	return 0;
}

// 274 SET_ALL_CARS_CAN_BE_DAMAGED
int32
CRunningScript::CommandSetAllCarsCanBeDamaged(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CWorld::SetAllCarsCanBeDamaged(true);
	else {
		CWorld::SetAllCarsCanBeDamaged(false);
		CWorld::ExtinguishAllCarFiresInArea(FindPlayerCoors(), 4000.0f);
	}
	return 0;
}

// 275 SET_CAR_CAN_BE_DAMAGED
int32
CRunningScript::CommandSetCarCanBeDamaged(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pVehicle->SetCanBeDamaged(true);
	else {
		pVehicle->ExtinguishCarFire();
		pVehicle->bCanBeDamaged = false;
	}
	return 0;
}

// 27F GET_OFFSET_FROM_CAR_IN_WORLD_COORDS
int32
CRunningScript::CommandGetOffsetFromCarInWorldCoords(int32 command)
{
	CVector offset, result;
	float x, y, z;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 4);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	offset = CVector(x, y, z);
	result = Multiply3x3(pVehicle->GetMatrix(), offset);
	result += pVehicle->GetPosition();
	ScriptParams[0] = *(int32 *)&result.x;
	ScriptParams[1] = *(int32 *)&result.y;
	ScriptParams[2] = *(int32 *)&result.z;
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 28E SET_RADIO_CHANNEL
int32
CRunningScript::CommandSetRadioChannel(int32 command)
{
	CollectParameters(&m_nIp, 2);
	if (ScriptParams[1] != -1)
		ScriptParams[1] = DMAudio.ScriptTimeToMilliseconds(ScriptParams[1]);
	cUserTracks::Instance();
	DMAudio.SetRadioChannel(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 290 SET_CAR_TRACTION
int32
CRunningScript::CommandSetCarTraction(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	float fTraction = GET_FLOAT_PARAM(1);
	if (pVehicle->IsCar())
		((CAutomobile *)pVehicle)->m_fTraction = fTraction;
	else if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE)
		((CBike *)pVehicle)->m_fTraction = fTraction;
	else
		((CAutomobile *)pVehicle)->m_fTraction = fTraction;
	return 0;
}

// 294 SET_CAR_AVOID_LEVEL_TRANSITIONS
int32
CRunningScript::CommandSetCarAvoidLevelTransitions(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pVehicle->GetAutoPilot()->SetStayInCurrentLevel(true);
	else
		pVehicle->GetAutoPilot()->SetStayInCurrentLevel(false);
	return 0;
}

// 299 IS_CAR_PASSENGER_SEAT_FREE
int32
CRunningScript::CommandIsCarPassengerSeatFree(int32 command)
{
	bool bResult;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	bResult = false;
	if (ScriptParams[1] < pVehicle->m_nNumMaxPassengers)
		bResult = pVehicle->GetPassenger(ScriptParams[1]) == nil;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2A3 GET_CAR_MODEL
int32
CRunningScript::CommandGetCarModel(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = pVehicle->GetModelIndex();
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 2B3 SET_ALL_OCCUPANTS_OF_CAR_LEAVE_CAR
int32
CRunningScript::CommandSetAllOccupantsOfCarLeaveCar(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CCarAI::TellOccupantsToLeaveCar(pVehicle);
	return 0;
}

// 2B9 SET_CAR_STAY_IN_FAST_LANE
int32
CRunningScript::CommandSetCarStayInFastLane(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	//! @bug the wrong way round
	if (ScriptParams[1])
		pVehicle->GetAutoPilot()->SetStayInFastLane(false);
	else
		pVehicle->GetAutoPilot()->SetStayInFastLane(true);
	return 0;
}

// 2BB CLEAR_CAR_LAST_WEAPON_DAMAGE
int32
CRunningScript::CommandClearCarLastWeaponDamage(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (pVehicle)
		pVehicle->m_nLastWeaponToDamage = -1;
	return 0;
}

// 2BD GET_DRIVER_OF_CAR
int32
CRunningScript::CommandGetDriverOfCar(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CPed *pDriver = pVehicle->pDriver;
	if (pDriver)
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pDriver);
	else
		ScriptParams[0] = -1;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 2C7 SET_CAR_TEMP_ACTION
int32
CRunningScript::CommandSetCarTempAction(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 3);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->GetAutoPilot()->SetTempAction((int8)ScriptParams[1]);
	pVehicle->GetAutoPilot()->m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + ScriptParams[2];
	return 0;
}

// 2CA SET_ENTER_CAR_RANGE_MULTIPLIER
int32
CRunningScript::CommandSetEnterCarRangeMultiplier(int32 command)
{
	CollectParameters(&m_nIp, 1);
	nEnterCarRangeMultiplier = GET_FLOAT_PARAM(0);
	return 0;
}

// 2D2 SET_CAR_RANDOM_ROUTE_SEED
int32
CRunningScript::CommandSetCarRandomRouteSeed(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->m_nRouteSeed = ScriptParams[1];
	return 0;
}

// 2D6 SET_TANK_DETONATE_CARS
int32
CRunningScript::CommandSetTankDetonateCars(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		((CAutomobile *)pVehicle)->bTankDetonateCars = true;
	else
		((CAutomobile *)pVehicle)->bTankDetonateCars = false;
	return 0;
}

// 2D8 IS_CAR_ON_FIRE
int32
CRunningScript::CommandIsCarOnFire(int32 command)
{
	bool bResult;
	CVehicle *pVehicle;
	bResult = false;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (pVehicle->m_pCarFire)
		bResult = true;
	if (pVehicle->m_vehType == VEHICLE_TYPE_CAR && ((CAutomobile *)pVehicle)->Damage.GetEngineStatus() >= 225)
		bResult = true;
	if (pVehicle->m_fHealth < 250.0f)
		bResult = true;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2D9 IS_CAR_TYRE_BURST
int32
CRunningScript::CommandIsCarTyreBurst(int32 command)
{
	uint32 j;
	bool bResult;
	CVehicle *pVehicle;
	bResult = false;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CBike *pBike = (CBike *)pVehicle;
	if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
		if (ScriptParams[1] == 4) {
			for (j = 0; j < 2; j++) {
				if (pBike->m_wheelStatus[j] == WHEEL_STATUS_BURST)
					bResult = true;
			}
		} else {
			if (ScriptParams[1] == 2)
				ScriptParams[1] = 0;
			else if (ScriptParams[1] == 3)
				ScriptParams[1] = 1;
			bResult = pBike->m_wheelStatus[ScriptParams[1]] == WHEEL_STATUS_BURST;
		}
	} else {
		CAutomobile *pCar = (CAutomobile *)pVehicle;
		if (ScriptParams[1] == 4) {
			for (j = 0; j < 4; j++) {
				if (pCar->Damage.GetWheelStatus(j) == WHEEL_STATUS_BURST)
					bResult = true;
			}
		} else
			bResult = pCar->Damage.GetWheelStatus(ScriptParams[1]) == WHEEL_STATUS_BURST;
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2DA HELI_GOTO_COORDS
int32
CRunningScript::CommandHeliGotoCoords(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 5);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	((CAutomobile *)pVehicle)->TellHeliToGoToCoors(x, y, z, ScriptParams[4]);
	return 0;
}

// 2E9 SET_CAR_FORWARD_SPEED
int32
CRunningScript::CommandSetCarForwardSpeed(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	float speed = GET_FLOAT_PARAM(1) / 60.0f;
	pVehicle->SetMoveSpeed(pVehicle->GetForward() * speed);
	if ((pVehicle->pHandling->ModelFlags & HANDLING_IS_HELI) && pVehicle->IsCar())
		((CAutomobile *)pVehicle)->m_aWheelSpeed[1] = 0.22f;
	return 0;
}

// 2EB MARK_CAR_AS_CONVOY_CAR
int32
CRunningScript::CommandMarkCarAsConvoyCar(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pVehicle->bPartOfConvoy = true;
	else
		pVehicle->bPartOfConvoy = false;
	return 0;
}

// 2F2 SET_HELI_ORIENTATION
int32
CRunningScript::CommandSetHeliOrientation(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	float angle = GET_FLOAT_PARAM(1);
	angle -= 90.0f;
	angle = DEGTORAD(angle);
	while (angle < 0.0f)
		angle += TWOPI;
	while (angle > TWOPI)
		angle -= TWOPI;
	((CAutomobile *)pVehicle)->SetHeliOrientation(angle);
	return 0;
}

// 2F3 CLEAR_HELI_ORIENTATION
int32
CRunningScript::CommandClearHeliOrientation(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CAutomobile *pHeli = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pHeli->ClearHeliOrientation();
	return 0;
}

// 2F4 PLANE_GOTO_COORDS
int32
CRunningScript::CommandPlaneGotoCoords(int32 command)
{
	CollectParameters(&m_nIp, 5);
	CAutomobile *pPlane = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pPlane->TellPlaneToGoToCoors(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3), ScriptParams[4]);
	return 0;
}

// 2FF SET_HELI_STABILISER
int32
CRunningScript::CommandSetHeliStabiliser(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pVehicle->bHeliMinimumTilt = true;
	else
		pVehicle->bHeliMinimumTilt = false;
	return 0;
}

// 300 SET_CAR_STRAIGHT_LINE_DISTANCE
int32
CRunningScript::CommandSetCarStraightLineDistance(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->GetAutoPilot()->SetSwitchDistance(ScriptParams[1]);
	return 0;
}

// 301 POP_CAR_BOOT
int32
CRunningScript::CommandPopCarBoot(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CAutomobile *pCar = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pCar->PopBoot();
	return 0;
}

// 316 BURST_CAR_TYRE
int32
CRunningScript::CommandBurstCarTyre(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
		if (ScriptParams[1] == 2)
			ScriptParams[1] = 0;
		else if (ScriptParams[1] == 3)
			ScriptParams[1] = 1;
		pVehicle->BurstTyre(ScriptParams[1], true);
	} else {
		pVehicle->BurstTyre(ScriptParams[1], true);
	}
	return 0;
}

// 31B SET_CAR_MODEL_COMPONENTS
int32
CRunningScript::CommandSetCarModelComponents(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CVehicleModelInfo *pModelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(ScriptParams[0]);
	pModelInfo->SetComponentsToUse(ScriptParams[1], ScriptParams[2]);
	return 0;
}

// 31C CLOSE_ALL_CAR_DOORS
int32
CRunningScript::CommandCloseAllCarDoors(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (pVehicle->IsCar()) {
		((CAutomobile *)pVehicle)->CloseDoors();
		((CAutomobile *)pVehicle)->CloseBoot();
	} else if (pVehicle->m_vehType == VEHICLE_TYPE_HELI)
		((CHeli *)pVehicle)->OpenAllDoors();
	return 0;
}

// 31F POP_CAR_BOOT_USING_PHYSICS
int32
CRunningScript::CommandPopCarBootUsingPhysics(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CAutomobile *pCar = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pCar->PopBootUsingPhysics();
	return 0;
}

// 325 FREEZE_CAR_POSITION
int32
CRunningScript::CommandFreezeCarPosition(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0) {
		pVehicle->bIsFrozen = true;
		pVehicle->bInfiniteMass = true;
	} else {
		pVehicle->bIsFrozen = false;
		pVehicle->bInfiniteMass = false;
		if (!CColStore::HasCollisionLoaded(pVehicle->GetPosition())) {
			pVehicle->bWaitsForCollision = false;
			pVehicle->WaitForCollision();
		}
	}
	return 0;
}

// 328 HAS_CAR_BEEN_DAMAGED_BY_CHAR
int32
CRunningScript::CommandHasCarBeenDamagedByChar(int32 command)
{
	CPed *pPed;
	CVehicle *pVehicle;
	bool bResult;
	CollectParameters(&m_nIp, 2);
	bResult = false;
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	if (pVehicle && pVehicle->m_pLastDamageEntity) {
		if (pVehicle->m_pLastDamageEntity == pPed)
			bResult = true;
		if (pPed->InVehicle()) {
			CVehicle *pPedVehicle = pPed->m_pMyVehicle;
			if (pVehicle->m_pLastDamageEntity == pPedVehicle)
				bResult = true;
		}
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 329 HAS_CAR_BEEN_DAMAGED_BY_CAR
int32
CRunningScript::CommandHasCarBeenDamagedByCar(int32 command)
{
	CVehicle *pVehicle, *pTestedVehicle;
	bool bResult;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pTestedVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	bResult = false;
	if (pVehicle && pVehicle->m_pLastDamageEntity)
		bResult = pVehicle->m_pLastDamageEntity == pTestedVehicle;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 32A GET_RADIO_CHANNEL
int32
CRunningScript::CommandGetRadioChannel(int32 command)
{
	uint32 channel = DMAudio.GetRadioInCar();
	if (channel < 9 || channel == 111)
		ScriptParams[0] = channel;
	else
		ScriptParams[0] = -1;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 333 GET_RANDOM_CAR_OF_TYPE_IN_AREA_NO_SAVE
int32
CRunningScript::CommandGetRandomCarOfTypeInAreaNoSave(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 5);
	int handle = -1;
	int32 i = CPools::GetVehiclePool()->GetSize();
	while (i-- && handle == -1) {
		pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (!pVehicle)
			continue;
		if (pVehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_CAR &&
			pVehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_BIKE)
			continue;
		if (pVehicle->GetModelIndex() != ScriptParams[4] && ScriptParams[4] >= 0)
			continue;
		if (pVehicle->VehicleCreatedBy != RANDOM_VEHICLE)
			continue;
		if (!pVehicle->IsWithinArea(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3)))
			continue;
		handle = CPools::GetVehiclePool()->GetIndex(pVehicle);
	}
	ScriptParams[0] = handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 334 SET_CAN_BURST_CAR_TYRES
int32
CRunningScript::CommandSetCanBurstCarTyres(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pVehicle->bTyresDontBurst = false;
	else
		pVehicle->bTyresDontBurst = true;
	return 0;
}

// 335 FIRE_HUNTER_GUN
int32
CRunningScript::CommandFireHunterGun(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (CTimer::GetTimeInMilliseconds() > pVehicle->m_nGunFiringTime + 150) {
		CWeapon gun(WEAPONTYPE_HELICANNON, 5000);
		CVector worldGunPos;
		worldGunPos = vecHunterGunPos;
		worldGunPos = (pVehicle->GetMatrix() * worldGunPos) + (CTimer::GetTimeStep() * pVehicle->m_vecMoveSpeed);
		gun.FireInstantHit(pVehicle, &worldGunPos);
		gun.AddGunshell(pVehicle, worldGunPos, CVector2D(0.f, 0.1f), 0.025f);
		DMAudio.PlayOneShot(pVehicle->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.f);
		pVehicle->m_nGunFiringTime = CTimer::GetTimeInMilliseconds();
	}
	return 0;
}

// 33C CLEAR_CAR_LAST_DAMAGE_ENTITY
int32
CRunningScript::CommandClearCarLastDamageEntity(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (pVehicle)
		pVehicle->m_pLastDamageEntity = nil;
	return 0;
}

// 34B DOES_VEHICLE_EXIST
int32
CRunningScript::CommandDoesVehicleExist(int32 command)
{
	CVehicle *pVehicle;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	bResult = false;
	if (pVehicle)
		if ((ScriptParams[0] >> 8) >= 1 && (ScriptParams[0] >> 8) <= 39)
			bResult = true;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 34E SET_ALL_TAXIS_HAVE_NITRO
int32
CRunningScript::CommandSetAllTaxisHaveNitro(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CVehicle::bAllTaxisHaveNitro = true;
	else
		CVehicle::bAllTaxisHaveNitro = false;
	return 0;
}

// 350 FREEZE_CAR_POSITION_AND_DONT_LOAD_COLLISION
int32
CRunningScript::CommandFreezeCarPositionAndDontLoadCollision(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1]) {
		pVehicle->bIsFrozen = true;
		pVehicle->bInfiniteMass = true;
		if (m_bIsMissionScript) {
			CWorld::Remove(pVehicle, 2);
			pVehicle->bIsStaticWaitingForCollision = true;
			CWorld::Add(pVehicle);
		}
	} else {
		pVehicle->bIsFrozen = false;
		pVehicle->bInfiniteMass = false;
		if (!CColStore::HasCollisionLoaded(pVehicle->GetPosition())) {
			pVehicle->bWaitsForCollision = false;
			pVehicle->WaitForCollision();
		}
	}
	return 0;
}

// 35E SET_LOAD_COLLISION_FOR_CAR_FLAG
int32
CRunningScript::CommandSetLoadCollisionForCarFlag(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1]) {
		pVehicle->bDontLoadCollision = false;
		if (m_bIsMissionScript) {
			CWorld::Remove(pVehicle, 2);
			pVehicle->bIsStaticWaitingForCollision = true;
			CWorld::Add(pVehicle);
		}
	} else {
		pVehicle->bDontLoadCollision = true;
		if (pVehicle->bIsStaticWaitingForCollision != 0) {
			pVehicle->bIsStaticWaitingForCollision = false;
			if (!pVehicle->GetIsStatic())
				pVehicle->AddToMovingList();
		}
	}
	return 0;
}

// 366 UNLOCK_ALL_CAR_DOORS_IN_AREA
int32
CRunningScript::CommandUnlockAllCarDoorsInArea(int32 command)
{
	float supX, infY, supY, infX;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 4);
	int32 i = CPools::GetVehiclePool()->GetSize();
	infX = GET_FLOAT_PARAM(0);
	infY = GET_FLOAT_PARAM(1);
	supX = GET_FLOAT_PARAM(2);
	supY = GET_FLOAT_PARAM(3);
	while (i--) {
		pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (!pVehicle)
			continue;
		if (pVehicle->IsWithinArea(infX, infY, supX, supY))
			pVehicle->m_nDoorLock = CARLOCK_UNLOCKED;
	}
	return 0;
}

// 369 SET_VEHICLE_TO_FADE_IN
int32
CRunningScript::CommandSetVehicleToFadeIn(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)pVehicle->m_rslObject, ScriptParams[1]);
	return 0;
}

// 370 DISARM_CAR_BOMB
int32
CRunningScript::CommandDisarmCarBomb(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (pVehicle->IsCar() && ((CAutomobile *)pVehicle)->m_bombType != CARBOMB_NONE) {
		((CAutomobile *)pVehicle)->m_bombType = CARBOMB_NONE;
		((CAutomobile *)pVehicle)->m_pBombRigger = nil;
	}
	return 0;
}

// 37C IS_CAR_A_CAR
int32
CRunningScript::CommandIsCarACar(int32 command)
{
	bool bResult;
	CollectParameters(&m_nIp, 1);
	CVehicle *pVeh = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	bResult = false;
	if (pVeh->GetModelIndex() >= MI_6ATV)
		bResult = (uint32)pVeh->GetModelIndex() <= (uint32)-948;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 37D IS_CAR_A_BIKE
int32
CRunningScript::CommandIsCarABike(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVeh = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(pVeh->IsBike());
	return 0;
}

// 37E IS_CAR_A_PLANE
int32
CRunningScript::CommandIsCarAPlane(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVeh = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(pVeh->IsPlane());
	return 0;
}

// 37F IS_CAR_A_HELI
int32
CRunningScript::CommandIsCarAHeli(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVeh = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(pVeh->IsHeli());
	return 0;
}

// 397 IS_BOAT_IN_WATER
int32
CRunningScript::CommandIsBoatInWater(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pBoat = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	bool flag = true;
	if (!((CBoat *)pBoat)->bBoatInWater)
		flag = false;
	UpdateCompareFlag(flag);
	return 0;
}

// 398 IS_CAR_BEING_CARJACKED
int32
CRunningScript::CommandIsCarBeingCarjacked(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pCar = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	bool flag = true;
	if (!pCar->bIsBeingCarJacked)
		flag = false;
	UpdateCompareFlag(flag);
	return 0;
}

// 39A PUSH_CAR_BY_CHAR
int32
CRunningScript::CommandPushCarByChar(int32 command)
{
	CPed *pPed;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pVehicle->ApplyTurnForce(0.0f, 0.0f, CGeneral::GetRandomNumberInRange(-0.8f, -1.2f) * pPed->m_fMass,
		pPed->GetPosition().x - pVehicle->GetPosition().x, pPed->GetPosition().y - pVehicle->GetPosition().y, 0.0f);
	DMAudio.PlayOneShot(pVehicle->m_audioEntityId, SOUND_CAR_JERK, 0.0f);
	return 0;
}

// 3A3 GET_RANDOM_CAR_IN_AREA_NO_SAVE
int32
CRunningScript::CommandGetRandomCarInAreaNoSave(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 4);
	int handle = -1;
	int i = CPools::GetVehiclePool()->GetSize();
	while (i-- && handle == -1) {
		pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (pVehicle &&
			pVehicle->IsWithinArea(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3)))
			handle = CPools::GetVehiclePool()->GetIndex(pVehicle);
	}
	ScriptParams[0] = handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 3A4 GET_CAR_LAST_DAMAGE_VEHICLE
int32
CRunningScript::CommandGetCarLastDamageVehicle(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (pVehicle) {
		if (pVehicle->m_pLastDamageEntity) {
			ScriptParams[0] = CPools::GetVehiclePool()->GetIndex((CVehicle *)pVehicle->m_pLastDamageEntity);
			pVehicle->m_pLastDamageEntity = nil;
		} else
			ScriptParams[0] = -1;
	}
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 3AF WRECK_CAR
int32
CRunningScript::CommandWreckCar(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CAutomobile *car = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	car->SetStatus(STATUS_WRECKED);
	car->bRenderScorched = true;
	car->m_fHealth = 0.0f;
	if (car->IsCar()) {
		car->Damage.FuckCarCompletely();
		if (car->m_modelIndex != MI_RCBANDIT) { // the RC car
			car->SetBumperDamage(CAR_BUMP_FRONT, VEHBUMPER_FRONT);
			car->SetBumperDamage(CAR_BUMP_REAR, VEHBUMPER_REAR);
			car->SetDoorDamage(CAR_BONNET, DOOR_BONNET);
			car->SetDoorDamage(CAR_BOOT, DOOR_BOOT);
			car->SetDoorDamage(CAR_DOOR_LF, DOOR_FRONT_LEFT);
			car->SetDoorDamage(CAR_DOOR_RF, DOOR_FRONT_RIGHT);
			car->SetDoorDamage(CAR_DOOR_LR, DOOR_REAR_LEFT);
			car->SetDoorDamage(CAR_DOOR_RR, DOOR_REAR_RIGHT);
		}
		car->m_fHealth = 0.0f;
		car->m_nBombTimer = 0;
		car->m_bombType = 0;
		car->bTaxiLight = false;
	}
	car->bEngineOn = false;
	car->bLightsOn = false;
	car->m_bSirenOrAlarm = false;
	return 0;
}

// 3B3 SET_CAR_TURN_SPEED
int32
CRunningScript::CommandSetCarTurnSpeed(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 4);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->m_vecTurnSpeed = CVector(GET_FLOAT_PARAM(1) * METERS_PER_SECOND_TO_GAME_SPEED,
		GET_FLOAT_PARAM(2) * METERS_PER_SECOND_TO_GAME_SPEED, GET_FLOAT_PARAM(3) * METERS_PER_SECOND_TO_GAME_SPEED);
	return 0;
}

// 3B4 SET_CAR_MOVE_SPEED
int32
CRunningScript::CommandSetCarMoveSpeed(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 4);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->SetMoveSpeed(GET_FLOAT_PARAM(1) * METERS_PER_SECOND_TO_GAME_SPEED,
		GET_FLOAT_PARAM(2) * METERS_PER_SECOND_TO_GAME_SPEED, GET_FLOAT_PARAM(3) * METERS_PER_SECOND_TO_GAME_SPEED);
	return 0;
}

// 3B8 GET_CAR_ROTATION
int32
CRunningScript::CommandGetCarRotation(int32 command)
{
	CVector vec;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	vec.y = RADTODEG(Asin(pVehicle->GetForward().z));
	vec.z = RADTODEG(Atan2(-pVehicle->GetForward().x, pVehicle->GetForward().y));
	vec.x = RADTODEG(Atan2(-pVehicle->GetRight().z, pVehicle->GetUp().z));
	if (vec.x < 0.0f)
		vec.x += 360.0f;
	else if (vec.x > 360.0f)
		vec.x -= 360.0f;
	if (vec.y < 0.0f)
		vec.y += 360.0f;
	else if (vec.y > 360.0f)
		vec.y -= 360.0f;
	if (vec.z < 0.0f)
		vec.z += 360.0f;
	else if (vec.z > 360.0f)
		vec.z -= 360.0f;
	SET_VECTOR_PARAM(0, vec);
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 3B9 SET_CAR_ROTATION
int32
CRunningScript::CommandSetCarRotation(int32 command)
{
	CVector vec;
	CollectParameters(&m_nIp, 4);
	CVehicle *car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	vec.x = DEGTORAD(GET_FLOAT_PARAM(2));
	vec.y = DEGTORAD(GET_FLOAT_PARAM(1));
	vec.z = DEGTORAD(GET_FLOAT_PARAM(3));
	car->CPlaceable::SetOrientation(vec);
	return 0;
}

// 3BB OPEN_VAN_REAR_DOORS
// Sanny Builder library: OPEN_VAN_BACK_DOORS
int32
CRunningScript::CommandOpenVanRearDoors(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->ProcessOpenDoor(CAR_DOOR_RR, ANIM_STD_VAN_OPEN_DOOR_REAR_RHS, 1.0f);
	pVehicle->ProcessOpenDoor(CAR_DOOR_LR, ANIM_STD_VAN_OPEN_DOOR_REAR_LHS, 1.0f);
	return 0;
}

// 3BF GET_RANDOM_CAR_OR_BIKE_IN_AREA
// Sanny Builder library: GET_RANDOM_CAR_IN_AREA_NO_SAVE
int32
CRunningScript::CommandGetRandomCarOrBikeInArea(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 5);
	int32 i = CPools::GetVehiclePool()->GetSize();
	int32 handle = -1;
	while (i-- && handle == -1) {
		pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (pVehicle &&
			(pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_CAR ||
				pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE) &&
			pVehicle->m_fHealth != 0.0f && (pVehicle->GetModelIndex() == ScriptParams[4] || ScriptParams[4] < 0) &&
			pVehicle->VehicleCreatedBy == RANDOM_VEHICLE &&
			pVehicle->IsWithinArea(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3)))
			handle = CPools::GetVehiclePool()->GetIndex(pVehicle);
	}
	ScriptParams[0] = handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 3D1 REMOVE_CAR_BOOT
int32
CRunningScript::CommandRemoveCarBoot(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CAutomobile *pCar = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pCar->Damage.SetDoorStatus(DOOR_BOOT, DOOR_STATUS_SMASHED);
	pCar->SetDoorDamage(CAR_BOOT, DOOR_BOOT, true);
	pCar->Damage.SetDoorStatus(DOOR_BOOT, DOOR_STATUS_MISSING);
	pCar->SetDoorDamage(CAR_BOOT, DOOR_BOOT, true);
	return 0;
}

// 3D8 SET_HELI_ROTOR_FULL_SPEED
// Sanny Builder library: SET_HELI_ROTOR_BLADES_FULLSPEED
int32
CRunningScript::CommandSetHeliRotorFullSpeed(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 1);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI)
		((CAutomobile *)pVehicle)->m_aWheelSpeed[1] = 0.22f;
	return 0;
}

// 40A SET_CAR_FLAG_258_30
// name: Sanny Builder library
int32
CRunningScript::CommandSetCarIsReward(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CVehicle *car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		car->bIsReward = true;
	else
		car->bIsReward = false;
	return 0;
}

// 424 IS_CAR_SIREN_OR_ALARM_ON
// name: Sanny Builder library
int32
CRunningScript::CommandIsCarSirenOn(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	bool bResult = true;
	if (!pVehicle->m_bSirenOrAlarm)
		bResult = false;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 42F SET_CAR_HEALTH_AND_MAXIMUM
// name: Sanny Builder library
int32
CRunningScript::CommandSetCarMaxHealth(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->m_fHealth = pVehicle->m_fMaxHealth = ScriptParams[1];
	return 0;
}

// 430 GET_CAR_MAXIMUM_HEALTH
// name: Sanny Builder library
int32
CRunningScript::CommandGetCarMaxHealth(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = pVehicle->m_fMaxHealth;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 43A SET_CAR_CAN_FIRE_PROJECTILES
int32
CRunningScript::CommandSetCarCanFireProjectiles(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1])
		pVehicle->bCanFireProjectiles = true;
	else
		pVehicle->bCanFireProjectiles = false;
	return 0;
}

// 447 DAMAGE_CAR_RANDOMLY
// name: Sanny Builder library
int32
CRunningScript::CommandApplyVisibleDamageToCar(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CAutomobile *pCar = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	for (int32 i = COMPONENT_DOOR_BONNET; i <= COMPONENT_BUMPER_REAR; i++) {
		if (HasChance(0.6f)) {
			pCar->Damage.ApplyDamage((tComponent)i, 128.0f, GET_FLOAT_PARAM(1));
			switch (i) {
			case COMPONENT_DOOR_BONNET: pCar->SetDoorDamage(CAR_BONNET, DOOR_BONNET, true); break;
			case COMPONENT_DOOR_BOOT: pCar->SetDoorDamage(CAR_BOOT, DOOR_BOOT, true); break;
			case COMPONENT_DOOR_FRONT_LEFT: pCar->SetDoorDamage(CAR_DOOR_LF, DOOR_FRONT_LEFT, true); break;
			case COMPONENT_DOOR_FRONT_RIGHT: pCar->SetDoorDamage(CAR_DOOR_RF, DOOR_FRONT_RIGHT, true); break;
			case COMPONENT_DOOR_REAR_LEFT: pCar->SetDoorDamage(CAR_DOOR_LR, DOOR_REAR_LEFT, true); break;
			case COMPONENT_DOOR_REAR_RIGHT: pCar->SetDoorDamage(CAR_DOOR_RR, DOOR_REAR_RIGHT, true); break;
			case COMPONENT_PANEL_FRONT_LEFT: pCar->SetPanelDamage(CAR_WING_LF, VEHPANEL_FRONT_LEFT, true); break;
			case COMPONENT_PANEL_FRONT_RIGHT: pCar->SetPanelDamage(CAR_WING_RF, VEHPANEL_FRONT_RIGHT, true); break;
			case COMPONENT_PANEL_REAR_LEFT: pCar->SetPanelDamage(CAR_WING_LR, VEHPANEL_REAR_LEFT, true); break;
			case COMPONENT_PANEL_REAR_RIGHT: pCar->SetPanelDamage(CAR_WING_RR, VEHPANEL_REAR_RIGHT, true); break;
			case COMPONENT_PANEL_WINDSCREEN: pCar->SetPanelDamage(CAR_WINDSCREEN, VEHPANEL_WINDSCREEN, true); break;
			case COMPONENT_BUMPER_FRONT: pCar->SetPanelDamage(CAR_BUMP_FRONT, VEHBUMPER_FRONT, true); break;
			case COMPONENT_BUMPER_REAR: pCar->SetPanelDamage(CAR_BUMP_REAR, VEHBUMPER_REAR, true); break;
			}
		}
	}
	return 0;
}

// 46E TEST_AND_CLEAR_CAR_PHOTOGRAPHED
int32
CRunningScript::CommandTestAndClearCarPhotographed(int32 command)
{
	bool bResult;
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	bResult = false;
	if (pVehicle->bHasBeenPhotographed) {
		pVehicle->bHasBeenPhotographed = false;
		bResult = true;
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 46F GET_CAR_MODEL_SCREEN_RECT
int32
CRunningScript::CommandGetCarModelScreenRect(int32 command)
{
	CVector centre;
	CRect rect;
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	centre = *pVehicle * CModelInfo::GetColModel(pVehicle->GetModelIndex())->boundingSphere.center;
	float radius = CModelInfo::GetColModel(pVehicle->GetModelIndex())->boundingSphere.radius;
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

// 495 CHANGE_CAR_COLOUR_SET
int32
CRunningScript::CommandChangeCarColourSet(int32 command)
{
	char str[256];
	CollectParameters(&m_nIp, 2);
	int32 colour = ScriptParams[1];
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (colour >= ((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))->m_numColours)
		sprintf(str, "CHANGE_CAR_COLOUR_SET - There are %d script colours - requested %d",
			((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))->m_numColours, colour);
	pVehicle->m_currentColour1 =
		((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))->GetColour1(colour);
	pVehicle->m_currentColour2 =
		((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))->GetColour2(colour);
	pVehicle->m_nColourVariation = colour;
	pVehicle->m_nScriptColourSet = -1;
	return 0;
}

// 496 CHANGE_CAR_SCRIPT_COLOUR_SET
int32
CRunningScript::CommandChangeCarScriptColourSet(int32 command)
{
	char str[256];
	CollectParameters(&m_nIp, 2);
	int32 colour = ScriptParams[1];
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (colour >= ((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))->m_numAlternateColours)
		sprintf(str, "CHANGE_CAR_SCRIPT_COLOUR_SET - There are %d script colours - requested %d",
			((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))->m_numAlternateColours, colour);
	pVehicle->m_currentColour1 =
		((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))->GetAlternateColour1(colour);
	pVehicle->m_currentColour2 =
		((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))->GetAlternateColour2(colour);
	pVehicle->m_nScriptColourSet = colour;
	pVehicle->m_nColourVariation = -1;
	return 0;
}

// 497 GET_CAR_COLOUR_SET
int32
CRunningScript::CommandGetCarColourSet(int32 command)
{
	char str[256]; // not used, name ours
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = pVehicle->m_nColourVariation;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 498 GET_CAR_SCRIPT_COLOUR_SET
int32
CRunningScript::CommandGetCarScriptColourSet(int32 command)
{
	char str[256]; // not used, name ours
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = pVehicle->m_nScriptColourSet;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 499 GET_NUM_CAR_COLOUR_SETS
// name: Sanny Builder library
int32
CRunningScript::CommandGetNumberOfCarColourSets(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))->m_numColours;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 49A GET_NUM_CAR_SCRIPT_COLOUR_SETS
// name: Sanny Builder library
int32
CRunningScript::CommandGetNumberOfCarScriptColourSets(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))->m_numAlternateColours;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 4A5 REMOVE_CAR_BONNET
// name: Sanny Builder library
int32
CRunningScript::CommandPopCarBonnet(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CAutomobile *pCar = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if ((uint8)pCar->Damage.GetDoorStatus(DOOR_BONNET) != DOOR_STATUS_OK && pCar->m_aCarNodes[CAR_BONNET]) {
		pCar->Damage.SetDoorStatus(DOOR_BONNET, DOOR_STATUS_MISSING);
		pCar->SetComponentVisibility(pCar->m_aCarNodes[CAR_BONNET], 0);
	}
	return 0;
}

// 4A6 ADD_HELI_ROPE
// name: Sanny Builder library
int32
CRunningScript::CommandCreateRopeForCar(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	int32 type = ScriptParams[1];
	pVehicle->m_nRopeType = type;
	if (type)
		CRopes::RegisterRope(
			(uint32)pVehicle, pVehicle->m_nRopeType, *pVehicle * pVehicle->m_vecRopeOffset, pVehicle, false);
	return 0;
}

// 4A7 REMOVE_HELI_ROPE
// name: Sanny Builder library
int32
CRunningScript::CommandDeleteRopeFromCar(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->m_nRopeType = 0;
	return 0;
}

// 4A8 GET_OBJECT_ON_ROPE
// name: Sanny Builder library
int32
CRunningScript::CommandGetHookedRopeObjectFromCar(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CEntity *pEntity = pVehicle->GetEntityOnRope();
	if (pEntity && pEntity->IsObject())
		ScriptParams[0] = CPools::GetObjectPool()->GetIndex((CObject *)pEntity);
	else
		ScriptParams[0] = -1;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 4A9 GET_CAR_ON_ROPE
// name: Sanny Builder library
int32
CRunningScript::CommandGetHookedRopeCarFromCar(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CEntity *pEntity = pVehicle->GetEntityOnRope();
	if (pEntity && pEntity->IsVehicle())
		ScriptParams[0] = CPools::GetVehiclePool()->GetIndex((CVehicle *)pEntity);
	else
		ScriptParams[0] = -1;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 4AA SET_OBJECT_FLAG4853
// name: Sanny Builder library
int32
CRunningScript::CommandSetObjectAllowHookedRopeFlag(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	pObject->bCanHangOnRope = ScriptParams[1] != 0;
	return 0;
}

// 4AB SET_CAR_FLAG4853
// name: Sanny Builder library
int32
CRunningScript::CommandSetCarAllowHookedRopeFlag(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->bCanHangOnRope = ScriptParams[1] != 0;
	return 0;
}

// 4AC SET_ROPE_COORDS
// name: Sanny Builder library
int32
CRunningScript::CommandSetCarHookedRopeStartOffset(int32 command)
{
	CollectParameters(&m_nIp, 4);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	float x = GET_FLOAT_PARAM(1);
	float y = GET_FLOAT_PARAM(2);
	float z = GET_FLOAT_PARAM(3);
	pVehicle->m_vecRopeOffset.x = x;
	pVehicle->m_vecRopeOffset.y = y;
	pVehicle->m_vecRopeOffset.z = z;
	return 0;
}

// 4AD GET_ROPE_HOOK: the object at the end of the rope
// name: Sanny Builder library
int32
CRunningScript::CommandGetHookedRopeHookObjectFromCar(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CObject *pHook = pVehicle->GetRopeHook();
	ScriptParams[0] = CPools::GetObjectPool()->GetIndex(pHook);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 4D2 SET_BIKE_FLAG58833
// name: Sanny Builder library
int32
CRunningScript::CommandSetBikeStanding(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CBike *pBike = (CBike *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pBike->bIsStanding = (uint8)ScriptParams[1];
	return 0;
}

// 4DD SET_CAR_INVISIBLE
// name: Sanny Builder library
int32
CRunningScript::CommandMakeVehicleInvisible(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)pVehicle->m_rslObject, 0);
	return 0;
}

// 0x3D8FE0, name ours: the player's bike or bicycle has been on its rear (or front) wheel for a moment
static bool
IsBikeOnOneWheel(CVehicle *pVehicle, bool bRear)
{
	if (pVehicle && (pVehicle->m_vehType == VEHICLE_TYPE_BIKE || pVehicle->m_vehType == VEHICLE_TYPE_BICYCLE) &&
		pVehicle->GetStatus() != STATUS_WRECKED) {
		CPlayerInfo *pInfo = FindPlayerPed()->GetPlayerInfoForThisPlayerPed();
		uint32 time = bRear ? pInfo->m_nTimeSpentOnWheelie : pInfo->m_nTimeSpentOnStoppie;
		if (time > 50)
			return true;
		return false;
	}
	return false;
}

// 4E8 IS_CAR_DOING_WHEELIE
// name: Sanny Builder library
int32
CRunningScript::CommandIsVehiclePerformingWheelie(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(IsBikeOnOneWheel(pVehicle, true) != false);
	return 0;
}

// 4E9 IS_CAR_DOING_STOPPIE
// name: Sanny Builder library
int32
CRunningScript::CommandIsVehiclePerformingStoppie(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(IsBikeOnOneWheel(pVehicle, false) != false);
	return 0;
}

// 533 REMOVE_CAR_DOOR
int32
CRunningScript::CommandRemoveCarDoor(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	int32 door = ScriptParams[1];
	int32 aDoors[4] = { DOOR_FRONT_RIGHT, DOOR_REAR_RIGHT, DOOR_FRONT_LEFT, DOOR_REAR_LEFT };
	int32 aNodes[4] = { CAR_DOOR_RF, CAR_DOOR_RR, CAR_DOOR_LF, CAR_DOOR_LR };
	if (pVehicle->m_vehType == VEHICLE_TYPE_CAR || pVehicle->m_vehType == VEHICLE_TYPE_HELI ||
		pVehicle->m_vehType == VEHICLE_TYPE_PLANE) {
		((CAutomobile *)pVehicle)->Damage.SetDoorStatus(aDoors[door], DOOR_STATUS_MISSING);
		pVehicle->SetComponentVisibility(((CAutomobile *)pVehicle)->m_aCarNodes[aNodes[door]], 0);
	}
	return 0;
}

// 534 SET_FLAG_48A678: name ours: 0 = the flag is set
// name: Sanny Builder library
int32
CRunningScript::CommandAllowPlanesToMove(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0])
		gbHidePlaneTrails = false;
	else
		gbHidePlaneTrails = true;
	return 0;
}

// 541 GET_CAR_ROUTE_POINT
// name: Sanny Builder library
int32
CRunningScript::CommandGetCarPathNodePosition(int32 command)
{
	CVector point;
	CollectParameters(&m_nIp, 2);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->GetAutoPilot()->GetRoutePoint(ScriptParams[1], &point);
	ScriptParams[0] = *(int32 *)&point.x;
	ScriptParams[1] = *(int32 *)&point.y;
	ScriptParams[2] = *(int32 *)&point.z;
	StoreParameters(&m_nIp, 3);
	return 0;
}
