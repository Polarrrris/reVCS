// Commands of the scripts: Garages. See Script.cpp for the table
#include "tostring.h"
#include "commands.h"

// 145 SET_GARAGE
int32
CRunningScript::CommandSetGarage(int32 command)
{
	CollectParameters(&m_nIp, 9);
	ScriptParams[0] = CGarages::AddOne(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3),
		GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5), GET_FLOAT_PARAM(6), GET_FLOAT_PARAM(7), ScriptParams[8], 0);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 146 SET_TARGET_CAR_FOR_MISSION_GARAGE
int32
CRunningScript::CommandSetTargetCarForMissionGarage(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	if (ScriptParams[1] < 0)
		CGarages::SetTargetCarForMissionGarage(ScriptParams[0], nil);
	else {
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		CGarages::SetTargetCarForMissionGarage(ScriptParams[0], (CAutomobile *)pVehicle);
	}
	return 0;
}

// 147 IS_CAR_IN_MISSION_GARAGE
int32
CRunningScript::CommandIsCarInMissionGarage(int32 command)
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(CGarages::HasCarBeenDroppedOffYet(ScriptParams[0]) != false);
	return 0;
}

// 148 SET_FREE_BOMBS
int32
CRunningScript::CommandSetFreeBombs(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0])
		CGarages::BombsAreFree = true;
	else
		CGarages::BombsAreFree = false;
	return 0;
}

// 1D6 CHANGE_GARAGE_TYPE
int32
CRunningScript::CommandChangeGarageType(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CGarages::ChangeGarageType(ScriptParams[0], ScriptParams[1], 0);
	return 0;
}

// 1D7 ACTIVATE_CRUSHER_CRANE
int32
CRunningScript::CommandActivateCrusherCrane(int32 command)
{
	float x, y;
	CollectParameters(&m_nIp, 10);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	float infX = GET_FLOAT_PARAM(2);
	float infY = GET_FLOAT_PARAM(3);
	float supX = GET_FLOAT_PARAM(4);
	float supY = GET_FLOAT_PARAM(5);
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
	CCranes::ActivateCrane(infX, supX, infY, supY, GET_FLOAT_PARAM(6), GET_FLOAT_PARAM(7), GET_FLOAT_PARAM(8),
		DEGTORAD(GET_FLOAT_PARAM(9)), true, false, x, y);
	return 0;
}

// 1FF SET_FREE_RESPRAYS
int32
CRunningScript::CommandSetFreeResprays(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CGarages::RespraysAreFree = true;
	else
		CGarages::RespraysAreFree = false;
	return 0;
}

// 214 OPEN_GARAGE
int32
CRunningScript::CommandOpenGarage(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CGarages::aGarages[ScriptParams[0]].OpenThisGarage();
	return 0;
}

// 215 CLOSE_GARAGE
int32
CRunningScript::CommandCloseGarage(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CGarages::aGarages[ScriptParams[0]].CloseThisGarage();
	return 0;
}

// 242 IS_GARAGE_OPEN
int32
CRunningScript::CommandIsGarageOpen(int32 command)
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(CGarages::IsGarageOpen(ScriptParams[0]) != false);
	return 0;
}

// 243 IS_GARAGE_CLOSED
int32
CRunningScript::CommandIsGarageClosed(int32 command)
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(CGarages::IsGarageClosed(ScriptParams[0]) != false);
	return 0;
}

// 247 SET_ROTATING_GARAGE_DOOR
int32
CRunningScript::CommandSetRotatingGarageDoor(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CGarages::SetGarageDoorToRotate(ScriptParams[0]);
	return 0;
}

// 25C HAS_IMPORT_GARAGE_SLOT_BEEN_FILLED
int32
CRunningScript::CommandHasImportGarageSlotBeenFilled(int32 command)
{
	CollectParameters(&m_nIp, 2);
	UpdateCompareFlag(CGarages::HasImportExportGarageCollectedThisCar(ScriptParams[0], ScriptParams[1] - 1) != false);
	return 0;
}

// 262 NO_SPECIAL_CAMERA_FOR_THIS_GARAGE
int32
CRunningScript::CommandNoSpecialCameraForThisGarage(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CGarages::SetLeaveCameraForThisGarage(ScriptParams[0]);
	return 0;
}

// 28F DOES_GARAGE_CONTAIN_CAR
int32
CRunningScript::CommandDoesGarageContainCar(int32 command)
{
	bool bResult;
	CollectParameters(&m_nIp, 2);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	bResult = CGarages::IsThisCarWithinGarageArea(ScriptParams[0], pVehicle);
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 353 SET_MAXIMUM_NUMBER_OF_CARS_IN_GARAGE
int32
CRunningScript::CommandSetMaximumNumberOfCarsInGarage(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CGarages::aGarages[ScriptParams[0]].m_nMaxStoredCars = ScriptParams[1];
	return 0;
}

// 3FC LOCK_GARAGE
int32
CRunningScript::CommandLockGarage(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CGarages::LockGarage(ScriptParams[0], ScriptParams[1] != 0);
	return 0;
}

// 1F7 HAS_RESPRAY_HAPPENED
int32
CRunningScript::CommandHasResprayHappened(int32 command)
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(CGarages::HasResprayHappened(ScriptParams[0]) != false);
	return 0;
}

//@@TODO
