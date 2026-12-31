// Commands of the scripts: Collectives. See Script.cpp for the table
#include "commands.h"

// 16B COLL_WANDER_DIR
int32
CRunningScript::CommandCollWanderDir(int32 command)
{
	CollectParameters(&m_nIp, 2);
	int32 direction;
	if ((uint32)ScriptParams[1] <= 7)
		direction = ScriptParams[1];
	else
		direction = CGeneral::GetRandomNumberInRange(0, 7);
	CCollectives::GetInstance()->SetWanderPath(ScriptParams[0], direction);
	return 0;
}

// 16C SET_COLL_OBJ_NO_OBJ
int32
CRunningScript::CommandSetCollObjNoObj(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CCollectives::GetInstance()->ClearObjective(ScriptParams[0]);
	return 0;
}

// 16D SET_COLL_OBJ_WAIT_ON_FOOT
int32
CRunningScript::CommandSetCollObjWaitOnFoot(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_WAIT_ON_FOOT);
	return 0;
}

// 16E SET_COLL_OBJ_FLEE_ON_FOOT_TILL_SAFE
int32
CRunningScript::CommandSetCollObjFleeOnFootTillSafe(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
	return 0;
}

// 16F SET_COLL_OBJ_GUARD_SPOT
int32
CRunningScript::CommandSetCollObjGuardSpot(int32 command)
{
	CollectParameters(&m_nIp, 4);
	float x = GET_FLOAT_PARAM(1);
	float y = GET_FLOAT_PARAM(2);
	float z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	CCollectives *pCollectives = CCollectives::GetInstance();
	pCollectives->SetObjective(ScriptParams[0], OBJECTIVE_GUARD_SPOT, CVector(x, y, z));
	return 0;
}

// 170 SET_COLL_OBJ_GUARD_AREA
int32
CRunningScript::CommandSetCollObjGuardArea(int32 command)
{
	CollectParameters(&m_nIp, 5);
	float infX = GET_FLOAT_PARAM(1);
	float infY = GET_FLOAT_PARAM(2);
	float supX = GET_FLOAT_PARAM(3);
	float supY = GET_FLOAT_PARAM(4);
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
	float centreX = (infX + supX) / 2;
	float centreY = (infY + supY) / 2;
	float ground = CWorld::FindGroundZForCoord(centreX, centreY);
	float radius;
	if (centreX - infX > centreY - infY)
		radius = centreX - infX;
	else
		radius = centreY - infY;
	CCollectives *pCollectives = CCollectives::GetInstance();
	pCollectives->SetObjective(ScriptParams[0], OBJECTIVE_GUARD_SPOT, CVector(centreX, centreY, ground), radius);
	return 0;
}

// 171 SET_COLL_OBJ_WAIT_IN_CAR
int32
CRunningScript::CommandSetCollObjWaitInCar(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_WAIT_IN_CAR);
	return 0;
}

// 172 SET_COLL_OBJ_KILL_CHAR_ON_FOOT
int32
CRunningScript::CommandSetCollObjKillCharOnFoot(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_KILL_CHAR_ON_FOOT, pPed);
	return 0;
}

// 173 SET_COLL_OBJ_KILL_CHAR_ANY_MEANS
int32
CRunningScript::CommandSetCollObjKillCharAnyMeans(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_KILL_CHAR_ANY_MEANS, pPed);
	return 0;
}

// 174 SET_COLL_OBJ_FLEE_CHAR_ON_FOOT_ALWAYS
int32
CRunningScript::CommandSetCollObjFleeCharOnFootAlways(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, pPed);
	return 0;
}

// 175 SET_COLL_OBJ_GOTO_CHAR_ON_FOOT
int32
CRunningScript::CommandSetCollObjGotoCharOnFoot(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_GOTO_CHAR_ON_FOOT, pPed);
	return 0;
}

// 176 SET_COLL_OBJ_LEAVE_CAR
int32
CRunningScript::CommandSetCollObjLeaveCar(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_LEAVE_CAR, pVehicle);
	return 0;
}

// 177 SET_COLL_OBJ_ENTER_CAR_AS_PASSENGER
int32
CRunningScript::CommandSetCollObjEnterCarAsPassenger(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_ENTER_CAR_AS_PASSENGER, pVehicle);
	return 0;
}

// 178 SET_COLL_OBJ_ENTER_CAR_AS_DRIVER
int32
CRunningScript::CommandSetCollObjEnterCarAsDriver(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_ENTER_CAR_AS_DRIVER, pVehicle);
	return 0;
}

// 179 SET_COLL_OBJ_DESTROY_OBJECT
int32
CRunningScript::CommandSetCollObjDestroyObject(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_DESTROY_OBJECT, pObject);
	return 0;
}

// 17A SET_COLL_OBJ_DESTROY_CAR
int32
CRunningScript::CommandSetCollObjDestroyCar(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_DESTROY_CAR, pVehicle);
	return 0;
}

// 17B SET_COLL_OBJ_GOTO_AREA_ON_FOOT
int32
CRunningScript::CommandSetCollObjGotoAreaOnFoot(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 5);
	float infX = GET_FLOAT_PARAM(1);
	float infY = GET_FLOAT_PARAM(2);
	float supX = GET_FLOAT_PARAM(3);
	float supY = GET_FLOAT_PARAM(4);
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
	x = (infX + supX) / 2;
	y = (infY + supY) / 2;
	z = CWorld::FindGroundZForCoord(x, y);
	float radius;
	if (x - infX > y - infY)
		radius = x - infX;
	else
		radius = y - infY;
	CCollectives *pCollectives = CCollectives::GetInstance();
	pCollectives->SetObjective(ScriptParams[0], OBJECTIVE_GOTO_AREA_ON_FOOT, CVector(x, y, z), radius);
	return 0;
}

// 17C SET_COLL_OBJ_GOTO_COORD_ON_FOOT
int32
CRunningScript::CommandSetCollObjGotoCoordOnFoot(int32 command)
{
	CollectParameters(&m_nIp, 3);
	float x = GET_FLOAT_PARAM(1);
	float y = GET_FLOAT_PARAM(2);
	float z = CWorld::FindGroundZForCoord(x, y);
	CCollectives *pCollectives = CCollectives::GetInstance();
	pCollectives->SetObjective(ScriptParams[0], OBJECTIVE_GOTO_AREA_ON_FOOT, CVector(x, y, z));
	return 0;
}

// 17D SET_COLL_OBJ_FOLLOW_CHAR_IN_FORMATION
int32
CRunningScript::CommandSetCollObjFollowCharInFormation(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	CCollectives::GetInstance()->FollowInFormation(ScriptParams[0], pPed, (eFormation)ScriptParams[2]);
	return 0;
}

// 17E SET_COLL_OBJ_STEAL_ANY_CAR
int32
CRunningScript::CommandSetCollObjStealAnyCar(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_STEAL_ANY_CAR);
	return 0;
}

// 17F SET_COLL_OBJ_LEAVE_ANY_CAR
int32
CRunningScript::CommandSetCollObjLeaveAnyCar(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_LEAVE_CAR);
	return 0;
}

// 180 SET_COLL_OBJ_FLEE_CAR
int32
CRunningScript::CommandSetCollObjFleeCar(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_FLEE_CAR, pVehicle);
	return 0;
}

// 181 SET_COLL_OBJ_WALK_TO_CHAR
int32
CRunningScript::CommandSetCollObjWalkToChar(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING, pPed);
	return 0;
}

// 182 SET_COLL_OBJ_AIM_GUN_AT_CHAR
int32
CRunningScript::CommandSetCollObjAimGunAtChar(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_AIM_GUN_AT, pPed);
	return 0;
}

// 183 SET_COLL_OBJ_SPRINT_TO_COORD
int32
CRunningScript::CommandSetCollObjSprintToCoord(int32 command)
{
	CollectParameters(&m_nIp, 3);
	float x = GET_FLOAT_PARAM(1);
	float y = GET_FLOAT_PARAM(2);
	float z = CWorld::FindGroundZForCoord(x, y);
	CCollectives *pCollectives = CCollectives::GetInstance();
	pCollectives->SetObjective(ScriptParams[0], OBJECTIVE_SPRINT_TO_AREA, CVector(x, y, z));
	return 0;
}

// 184 SET_COLL_OBJ_FOLLOW_ROUTE
int32
CRunningScript::CommandSetCollObjFollowRoute(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CCollectives::GetInstance()->SetObjective(
		ScriptParams[0], OBJECTIVE_FOLLOW_ROUTE, ScriptParams[1], ScriptParams[2]);
	return 0;
}

// 185 SET_COLL_OBJ_RUN_TO_COORD
int32
CRunningScript::CommandSetCollObjRunToCoord(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 3);
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = CWorld::FindGroundZForCoord(x, y);
	CCollectives *pCollectives = CCollectives::GetInstance();
	pCollectives->SetObjective(ScriptParams[0], OBJECTIVE_RUN_TO_AREA, CVector(x, y, z));
	return 0;
}

// 186 SET_COLL_OBJ_186
int32
CRunningScript::CommandSetCollObj186(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CCollectives::GetInstance()->SetObjective(ScriptParams[0], OBJECTIVE_HAIL_TAXI);
	return 0;
}

// 187 COLL_FOLLOW_PATH
int32
CRunningScript::CommandCollFollowPath(int32 command)
{
	CollectParameters(&m_nIp, 6);
	float x = GET_FLOAT_PARAM(1);
	float y = GET_FLOAT_PARAM(2);
	float z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	float range = GET_FLOAT_PARAM(4);
	eMoveState moveState;
	switch (ScriptParams[5]) {
	case 0: moveState = PEDMOVE_WALK; break;
	case 1: moveState = PEDMOVE_RUN; break;
	default: moveState = PEDMOVE_WALK; break;
	}
	CCollectives *pCollectives = CCollectives::GetInstance();
	pCollectives->SetFollowPath(ScriptParams[0], CVector(x, y, z), range, moveState);
	return 0;
}

// 188 CLEAR_COLL_FOLLOW_PATH
int32
CRunningScript::CommandClearCollFollowPath(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CCollectives::GetInstance()->ClearFollowPath(ScriptParams[0]);
	return 0;
}

// 18E CLEAR_COLL
int32
CRunningScript::CommandClearColl(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CCollectives::GetInstance()->Clear(ScriptParams[0]);
	return 0;
}

// 1A3 GET_NUMBER_OF_PEDS_IN_COLL
int32
CRunningScript::CommandGetNumberOfPedsInColl(int32 command)
{
	CollectParameters(&m_nIp, 1);
	ScriptParams[0] = CCollectives::GetInstance()->GetNumPeds(ScriptParams[0]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 19D IS_CHAR_IN_COLL
int32
CRunningScript::CommandIsCharInColl(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	UpdateCompareFlag(CCollectives::GetInstance()->Contains(ScriptParams[0], pPed) != false);
	return 0;
}

// 189 ADD_CHAR_TO_COLL
int32
CRunningScript::CommandAddCharToColl(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	UpdateCompareFlag(CCollectives::GetInstance()->AddPed(ScriptParams[0], pPed) != false);
	return 0;
}

// 18A REMOVE_CHAR_FROM_COLL
int32
CRunningScript::CommandRemoveCharFromColl(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	CCollectives::GetInstance()->RemovePed(ScriptParams[0], pPed);
	return 0;
}

// 18B REMOVE_CHAR_FROM_ALL_COLLS
int32
CRunningScript::CommandRemoveCharFromAllColls(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CCollectives::GetInstance()->RemovePedFromAll(pPed);
	return 0;
}

// 18C ADD_PEDS_IN_AREA_TO_COLL
int32
CRunningScript::CommandAddPedsInAreaToColl(int32 command)
{
	CollectParameters(&m_nIp, 4);
	float x = GET_FLOAT_PARAM(1);
	float y = GET_FLOAT_PARAM(2);
	float z = CWorld::FindGroundZForCoord(x, y);
	UpdateCompareFlag(CTheScripts::AddPedsInAreaToCollective(ScriptParams[0], x, y, z, GET_FLOAT_PARAM(3), this));
	return 0;
}

// 18D ADD_PEDS_IN_VEHICLE_TO_COLL
int32
CRunningScript::CommandAddPedsInVehicleToColl(int32 command)
{
	CollectParameters(&m_nIp, 1); // one is missing, the vehicle is what the last command left there
	UpdateCompareFlag(CTheScripts::AddPedsInVehicleToCollective(ScriptParams[0], ScriptParams[1], this));
	return 0;
}

// 18F IS_COLL_IN_CARS
int32
CRunningScript::CommandIsCollInCars(int32 command)
{
	bool bResult;
	CollectParameters(&m_nIp, 1);
	bResult = true;
	CCollectives *pCollectives = CCollectives::GetInstance();
	int32 numPeds = pCollectives->GetNumPeds(ScriptParams[0]);
	for (int32 i = 0; i < numPeds; i++) {
		CEntity *pEntity = pCollectives->GetPed(ScriptParams[0], i);
		if (pEntity->IsPed() && !((CPed *)pEntity)->InVehicle()) {
			bResult = false;
			break;
		}
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 190 LOCATE_COLL_ANY_MEANS_2D, 191 LOCATE_COLL_ON_FOOT_2D, 192 LOCATE_COLL_IN_CAR_2D, 193
// LOCATE_STOPPED_COLL_ANY_MEANS_2D, 194 LOCATE_STOPPED_COLL_ON_FOOT_2D, 195 LOCATE_STOPPED_COLL_IN_CAR_2D
int32
CRunningScript::CommandLocateCollAnyMeans2d(int32 command)
{
	LocateCollectiveCommand(command, &m_nIp);
	return 0;
}

// 196 LOCATE_COLL_ANY_MEANS_CHAR_2D, 197 LOCATE_COLL_ON_FOOT_CHAR_2D, 198 LOCATE_COLL_IN_CAR_CHAR_2D
int32
CRunningScript::CommandLocateCollAnyMeansChar2d(int32 command)
{
	LocateCollectiveCharCommand(command, &m_nIp);
	return 0;
}

// 199 LOCATE_COLL_ANY_MEANS_CAR_2D, 19A LOCATE_COLL_ON_FOOT_CAR_2D, 19B LOCATE_COLL_IN_CAR_CAR_2D
int32
CRunningScript::CommandLocateCollAnyMeansCar2d(int32 command)
{
	LocateCollectiveCarCommand(command, &m_nIp);
	return 0;
}

// 19C IS_COLL_IN_AREA_2D, 19E IS_COLL_IN_AREA_ON_FOOT_2D, 19F IS_COLL_IN_AREA_IN_CAR_2D, 1A0
// IS_COLL_STOPPED_IN_AREA_2D, 1A1 IS_COLL_STOPPED_IN_AREA_ON_FOOT_2D, 1A2 IS_COLL_STOPPED_IN_AREA_IN_CAR_2D
int32
CRunningScript::CommandIsCollInArea2d(int32 command)
{
	CollectiveInAreaCheckCommand(command, &m_nIp);
	return 0;
}

// 43B HAS_COLL_NO_OBJ
int32
CRunningScript::CommandHasCollNoObj(int32 command)
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(CCollectives::GetInstance()->HasNoObjective(ScriptParams[0]));
	return 0;
}

// 43C SET_COLL_43C
int32
CRunningScript::CommandSetColl43c(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CCollectives::GetInstance()->SetAttackMode(ScriptParams[0], ScriptParams[1], 1, ScriptParams[2]);
	return 0;
}

// 43D SET_COLL_43D
int32
CRunningScript::CommandSetColl43d(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CCollectives::GetInstance()->SetAttackMode(ScriptParams[0], ScriptParams[1], 2, ScriptParams[2]);
	return 0;
}

// 4FD RESET_ALL_COLLS
int32
CRunningScript::CommandResetAllColls(int32 command)
{
	CCollectives::GetInstance()->m_bUpdateNow = 1;
	return 0;
}
