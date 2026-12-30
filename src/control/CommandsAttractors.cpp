// Commands of the scripts: Attractors. See Script.cpp for the table
#include "commands.h"

static inline bool
IsPointOutsideArea(const CVector &pos, const CVector2D &vecMin, const CVector2D &vecMax)
{
	return pos.x > vecMax.x || pos.x < vecMin.x || pos.y > vecMax.y || pos.y < vecMin.y;
}

// 433 SET_CHAR_AREA: name ours: a rectangle that the ped does not leave; four times 0: none
// name: Sanny Builder library
int32
CRunningScript::CommandSetCharConstraintZone(int32 command)
{
	CollectParameters(&m_nIp, 6);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	float x1 = GET_FLOAT_PARAM(1);
	float y1 = GET_FLOAT_PARAM(2);
	float x2 = GET_FLOAT_PARAM(3);
	float y2 = GET_FLOAT_PARAM(4);
	if (x2 < x1) {
		float tmp = x1;
		x1 = x2;
		x2 = tmp;
	}
	if (y2 < y1) {
		float tmp = y1;
		y1 = y2;
		y2 = tmp;
	}
	if (ScriptParams[5])
		pPed->bClampsSeekPosToZone = true;
	else
		pPed->bClampsSeekPosToZone = false;
	if (x1 == 0.0f && y1 == 0.0f && x2 == 0.0f && y2 == 0.0f)
		pPed->bHasMovementZone = false;
	else {
		pPed->bHasMovementZone = true;
		CVector2D min(x1, y1);
		CVector2D max(x2, y2);
		pPed->m_areaMin = min;
		pPed->m_areaMax = max;
	}
	return 0;
}

// 439 IS_CHAR_FLAG1D8_5
// name: Sanny Builder library
int32
CRunningScript::CommandIsCharBlockedByMovementConstraintZone(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bool bResult;
	if (pPed) {
		if (pPed->bStoppedByMovementZone)
			bResult = true;
		else
			bResult = false;
	} else
		bResult = false;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 438 HAS_CHAR_AREA
// name: Sanny Builder library
int32
CRunningScript::CommandIsCharMovementConstraintZoneEnabled(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bool bResult;
	if (pPed) {
		if (pPed->bHasMovementZone)
			bResult = true;
		else
			bResult = false;
	} else
		bResult = false;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 437 IS_CHAR_OUTSIDE_AREA
// name: Sanny Builder library
int32
CRunningScript::CommandIsCharOutsideMovementConstraintZone(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	bool bResult = false;
	if (pPed)
		if (pPed->bHasMovementZone)
			bResult = IsPointOutsideArea(pPed->GetPosition(), pPed->m_areaMin, pPed->m_areaMax);
	UpdateCompareFlag(bResult != false);
	return 0;
}
