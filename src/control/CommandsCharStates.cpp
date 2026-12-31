// Commands of the scripts: CharStates. See Script.cpp for the table
#include "formats.h"
#include "commands.h"

#include "pedfight.h"

// 434 SET_CHAR_FLAG_434
int32
CRunningScript::CommandSetCharFlag434(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1])
		pPed->bUnk1D8_6 = true;
	else
		pPed->bUnk1D8_6 = false;
	return 0;
}

// 435 SET_CHAR_OPPONENT
int32
CRunningScript::CommandSetCharOpponent(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (GET_FLOAT_PARAM(1) == -1.0f) {
		GetFight(pPed)->SetOpponent(pPed, nil, false);
		return 0;
	}
	CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	GetFight(pPed)->SetOpponent(pPed, pTarget, false);
	return 0;
}

// 436 IS_CHAR_FIGHTING
int32
CRunningScript::CommandIsCharFighting(int32 command)
{
	CPed *pPed;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed)
		bResult = pPed->GetPedState() == PED_FIGHT;
	else
		bResult = false;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 4F8 IS_CHAR_HELD: with a ped as opponent
int32
CRunningScript::CommandIsCharHeld(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bool bResult;
	if (pPed) {
		if (GetFight(pPed)->bIsHeld && GetFight(pPed)->m_opponent && GetFight(pPed)->m_opponent->IsPed())
			bResult = true;
		else
			bResult = false;
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 4F9 IS_CHAR_HOLDING_PED
int32
CRunningScript::CommandIsCharHoldingPed(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bool bResult;
	if (pPed) {
		if (GetFight(pPed)->bIsHolding && GetFight(pPed)->m_opponent && GetFight(pPed)->m_opponent->IsPed())
			bResult = true;
		else
			bResult = false;
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}
