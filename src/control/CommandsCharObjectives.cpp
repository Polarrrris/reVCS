// Commands of the scripts: CharObjectives. See Script.cpp for the table
#include "commands.h"

// 40 CHAR_WANDER_DIR
int32
CRunningScript::CommandCharWanderDir(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->ClearAll();
	int32 path;
	if (ScriptParams[1] < 0 || ScriptParams[1] > 7)
		path = CGeneral::GetRandomNumberInRange(0, 7);
	else
		path = ScriptParams[1];
	pPed->SetWanderPath(path);
	return 0;
}

// 42 CHAR_SET_IDLE
int32
CRunningScript::CommandCharSetIdle(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
	return 0;
}

// A2 SET_CHAR_OBJ_NO_OBJ
int32
CRunningScript::CommandSetCharObjNoObj(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->ClearObjective();
	pPed->m_prevObjective = OBJECTIVE_NONE;
	return 0;
}

// A3 IS_CHAR_OBJECTIVE_PASSED
int32
CRunningScript::CommandIsCharObjectivePassed(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bool flag = true;
	if (!pPed->bScriptObjectiveCompleted)
		flag = false;
	UpdateCompareFlag(flag);
	return 0;
}

// DF SET_CHAR_OBJ_WAIT_ON_FOOT
int32
CRunningScript::CommandSetCharObjWaitOnFoot(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
	return 0;
}

// E0 SET_CHAR_OBJ_FLEE_ON_FOOT_TILL_SAFE
int32
CRunningScript::CommandSetCharObjFleeOnFootTillSafe(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
	return 0;
}

// E1 SET_CHAR_OBJ_GUARD_SPOT
int32
CRunningScript::CommandSetCharObjGuardSpot(int32 command)
{
	CollectParameters(&m_nIp, 4);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	float x = GET_FLOAT_PARAM(1);
	float y = GET_FLOAT_PARAM(2);
	float z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_GUARD_SPOT, CVector(x, y, z));
	return 0;
}

// E2 SET_CHAR_OBJ_GUARD_AREA
int32
CRunningScript::CommandSetCharObjGuardArea(int32 command)
{
	CPed *pPed;
	float infX, infY, supX, supY;
	CollectParameters(&m_nIp, 5);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	infX = GET_FLOAT_PARAM(1);
	infY = GET_FLOAT_PARAM(2);
	supX = GET_FLOAT_PARAM(3);
	supY = GET_FLOAT_PARAM(4);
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
	float ground = FindPlayerPed()->GetPosition().z - PED_FEET_OFFSET + 0.1f;
	float radius;
	if (centreX - infX > centreY - infY)
		radius = centreX - infX;
	else
		radius = centreY - infY;
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_GUARD_SPOT, CVector(centreX, centreY, ground), radius);
	return 0;
}

// E3 SET_CHAR_OBJ_WAIT_IN_CAR
int32
CRunningScript::CommandSetCharObjWaitInCar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_WAIT_IN_CAR);
	return 0;
}

// E4 SET_CHAR_OBJ_KILL_CHAR_ON_FOOT
int32
CRunningScript::CommandSetCharObjKillCharOnFoot(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, pTarget);
	return 0;
}

// E5 SET_CHAR_OBJ_KILL_CHAR_ANY_MEANS
int32
CRunningScript::CommandSetCharObjKillCharAnyMeans(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_KILL_CHAR_ANY_MEANS, pTarget);
	return 0;
}

// E6 SET_CHAR_OBJ_FLEE_CHAR_ON_FOOT_ALWAYS
int32
CRunningScript::CommandSetCharObjFleeCharOnFootAlways(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, pTarget);
	return 0;
}

// E7 SET_CHAR_OBJ_GOTO_CHAR_ON_FOOT
int32
CRunningScript::CommandSetCharObjGotoCharOnFoot(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, pTarget);
	return 0;
}

// E8 SET_CHAR_OBJ_LEAVE_CAR
int32
CRunningScript::CommandSetCharObjLeaveCar(int32 command)
{
	CPed *pPed;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_LEAVE_CAR, pVehicle);
	return 0;
}

// E9 SET_CHAR_OBJ_ENTER_CAR_AS_PASSENGER
int32
CRunningScript::CommandSetCharObjEnterCarAsPassenger(int32 command)
{
	CPed *pPed;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, pVehicle);
	return 0;
}

// EA SET_CHAR_OBJ_ENTER_CAR_AS_DRIVER
int32
CRunningScript::CommandSetCharObjEnterCarAsDriver(int32 command)
{
	CPed *pPed;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, pVehicle);
	return 0;
}

// EB SET_CHAR_OBJ_DESTROY_OBJECT
int32
CRunningScript::CommandSetCharObjDestroyObject(int32 command)
{
	CPed *pPed;
	CObject *pObject;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_DESTROY_OBJECT, pObject);
	return 0;
}

// EC SET_CHAR_OBJ_DESTROY_CAR
int32
CRunningScript::CommandSetCharObjDestroyCar(int32 command)
{
	CPed *pPed;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_DESTROY_CAR, pVehicle);
	return 0;
}

// ED SET_CHAR_OBJ_GOTO_AREA_ON_FOOT
int32
CRunningScript::CommandSetCharObjGotoAreaOnFoot(int32 command)
{
	CPed *pPed;
	float infX, infY, supX, supY;
	CollectParameters(&m_nIp, 5);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	infX = GET_FLOAT_PARAM(1);
	infY = GET_FLOAT_PARAM(2);
	supX = GET_FLOAT_PARAM(3);
	supY = GET_FLOAT_PARAM(4);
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
	float ground = FindPlayerPed()->GetPosition().z - PED_FEET_OFFSET + 0.1f;
	float radius;
	if (centreX - infX > centreY - infY)
		radius = centreX - infX;
	else
		radius = centreY - infY;
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, CVector(centreX, centreY, ground), radius);
	return 0;
}

// EE SET_CHAR_OBJ_GOTO_COORD_ON_FOOT
int32
CRunningScript::CommandSetCharObjGotoCoordOnFoot(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 3);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	float targetX = GET_FLOAT_PARAM(1);
	float targetY = GET_FLOAT_PARAM(2);
	float targetZ = FindPlayerPed()->GetPosition().z - PED_FEET_OFFSET + 0.1f;
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, CVector(targetX, targetY, targetZ));
	return 0;
}

// EF SET_CHAR_OBJ_FOLLOW_CHAR_IN_FORMATION
int32
CRunningScript::CommandSetCharObjFollowCharInFormation(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 3);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed *pTargetPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_FOLLOW_CHAR_IN_FORMATION, pTargetPed);
	pPed->SetFormation((eFormation)ScriptParams[2]);
	return 0;
}

// F0 SET_CHAR_OBJ_STEAL_ANY_CAR
int32
CRunningScript::CommandSetCharObjStealAnyCar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_STEAL_ANY_CAR);
	return 0;
}

// F1 SET_CHAR_OBJ_LEAVE_ANY_CAR
int32
CRunningScript::CommandSetCharObjLeaveAnyCar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_LEAVE_CAR, pPed->m_pMyVehicle);
	return 0;
}

// F2 SET_CHAR_OBJ_FLEE_CAR
int32
CRunningScript::CommandSetCharObjFleeCar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_FLEE_CAR, pVehicle);
	return 0;
}

// F3 SET_CHAR_OBJ_WALK_TO_CHAR
int32
CRunningScript::CommandSetCharObjWalkToChar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed *pTargetPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING, pTargetPed);
	return 0;
}

// F4 SET_CHAR_OBJ_AIM_GUN_AT_CHAR
int32
CRunningScript::CommandSetCharObjAimGunAtChar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed *pTargetPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_AIM_GUN_AT, pTargetPed);
	return 0;
}

// F5 SET_CHAR_OBJ_SPRINT_TO_COORD
int32
CRunningScript::CommandSetCharObjSprintToCoord(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 3);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	float x = GET_FLOAT_PARAM(1);
	float y = GET_FLOAT_PARAM(2);
	float z = FindPlayerPed()->GetPosition().z - PED_FEET_OFFSET + 0.1f;
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_SPRINT_TO_AREA, CVector(x, y, z));
	return 0;
}

// 11B SET_CHAR_OBJ_FOLLOW_ROUTE
int32
CRunningScript::CommandSetCharObjFollowRoute(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 3);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_FOLLOW_ROUTE, ScriptParams[1], ScriptParams[2]);
	return 0;
}

// 158 SET_CHAR_OBJ_RUN_TO_COORD
int32
CRunningScript::CommandSetCharObjRunToCoord(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 3);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	float targetX = GET_FLOAT_PARAM(1);
	float targetY = GET_FLOAT_PARAM(2);
	float targetZ = FindPlayerPed()->GetPosition().z - PED_FEET_OFFSET + 0.1f;
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_RUN_TO_AREA, CVector(targetX, targetY, targetZ));
	return 0;
}

// 219 SET_CHAR_OBJ_HAIL_TAXI
int32
CRunningScript::CommandSetCharObjHailTaxi(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_HAIL_TAXI);
	return 0;
}

// 317 IS_CHAR_OBJ_NO_OBJ
int32
CRunningScript::CommandIsCharObjNoObj(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag((pPed->m_prevObjective == OBJECTIVE_NONE && pPed->m_objective == OBJECTIVE_NONE) != false);
	return 0;
}

// 359 SET_CHAR_OBJ_BUY_ICE_CREAM
int32
CRunningScript::CommandSetCharObjBuyIceCream(int32 command)
{
	CPed *pPed;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	ScriptParams[0] = 0;
	if (pPed->m_objective == OBJECTIVE_NONE && !pPed->bHasAlreadyUsedAttractor) {
		// has to be casted, because inner methods are const
		C2dEffect *pEffect =
			(C2dEffect *)GetPedAttractorManager()->GetEffectForIceCreamVan(pVehicle, pPed->GetPosition());
		if (pEffect) {
			CVector pos;
			CPedAttractorManager::ComputeEffectPos(pEffect, pVehicle->GetMatrix(), pos);
			if ((pPed->GetPosition() - pos).MagnitudeSqr() < SQR(20.0f)) {
				if (GetPedAttractorManager()->HasEmptySlot(pEffect) &&
					GetPedAttractorManager()->IsApproachable(pEffect, pVehicle->GetMatrix(), 0, pPed)) {
					if (GetPedAttractorManager()->RegisterPedWithAttractor(pPed, pEffect, pVehicle->GetMatrix()))
						ScriptParams[0] = 1;
				}
			}
		}
	}
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 41 CHAR_FOLLOW_PATH
int32
CRunningScript::CommandCharFollowPath(int32 command)
{
	CPed *pPed;
	float x, y, z;
	CollectParameters(&m_nIp, 6);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed->GetPedState() == PED_ATTACK || !pPed->IsPedInControl() || pPed->GetPedState() == PED_FIGHT)
		return 0;
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	float radius;
	radius = GET_FLOAT_PARAM(4);
	eMoveState state;
	switch (ScriptParams[5]) {
	case 0: state = PEDMOVE_WALK; break;
	case 1: state = PEDMOVE_RUN; break;
	default: state = PEDMOVE_WALK; break; // not set in the source of the original, its machine code gives this value
	}
	pPed->ClearAll();
	pPed->SetPathNodeTimer(0);
	pPed->SetFollowPath(CVector(x, y, z), radius, state, nil, nil, 999999);
	return 0;
}

// 338 CLEAR_CHAR_FOLLOW_PATH
int32
CRunningScript::CommandClearCharFollowPath(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed->GetPedState() == PED_FOLLOW_PATH) {
		pPed->RestorePreviousState();
		pPed->ClearFollowPath();
	}
	return 0;
}

//@@TODO
