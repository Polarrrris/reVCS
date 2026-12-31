// Commands of the scripts: Records. See Script.cpp for the table
#include "commands.h"
#include "empire.h"
#include "modelpoints.h"

#ifdef LCS_LIBRW
static inline int32
ToLower(int32 c)
{
	return c >= 'A' && c <= 'Z' ? c + 32 : c;
}
#else
static inline int32
ToLower(int32 c)
{
	int32 lower = c + 32;
	if (((_ctype_ + 1)[c] & 1) == 0)
		lower = c;
	return lower;
}
#endif
CEntity *GetEntityOfScriptHandle(int32 handle);

sModelPoint *
cModelPoints::Find(int32 list, int32 nth, int32 type, int32 number, int32 letter)
{
	sList *pList = &data->lists[list];
	int32 found = 0;
	for (int32 i = 0; i < pList->num; i++) {
		sModelPoint *pPoint = pList->GetPoint(i);
		if (pPoint->type == type && (pPoint->number == number || number < 0) &&
			(ToLower(pPoint->letter) == ToLower(letter) || letter < 0)) {
			if (found == nth)
				return pPoint;
			found++;
		}
	}
	return nil;
}

inline int32
cModelPoints::Count(int32 list, int32 type, int32 number)
{
	sList *pList = &data->lists[list];
	int32 n = 0;
	for (int32 i = 0; i < pList->num; i++) {
		sModelPoint *pPoint = pList->GetPoint(i);
		if (pPoint->type == type && (pPoint->number == number || number < 0))
			n++;
	}
	return n;
}

inline int32
cModelPoints::Count(int32 list, int32 type, int32 number, const char *letter)
{
	sList *pList = &data->lists[list];
	int32 n = 0;
	for (int32 i = 0; i < pList->num; i++) {
		sModelPoint *pPoint = pList->GetPoint(i);
		if (pPoint->type == type && (pPoint->number == number || number < 0) &&
			ToLower(pPoint->letter) == ToLower(*letter))
			n++;
	}
	return n;
}

// 0x1E5F78, name ours: a building (bit 24), a building of an empire (bit 23) or an object
CEntity *
GetEntityOfScriptHandle(int32 handle)
{
	if ((handle & 0x1000000) > 0)
		return CPools::GetBuildingPool()->GetSlot(handle & 0x7FFFFF);
	if ((handle & 0x800000) > 0)
		return CPools::ms_pEmpirePool->GetSlot(handle & 0x7FFFFF);
	return CPools::GetObjectPool()->GetSlot(handle >> 8);
}

static inline int32
GetModelPointList(CEntity *pEntity)
{
	return CModelInfo::GetModelInfo(pEntity->GetModelIndex2())->m_nPointList;
}

// 47C GET_OBJECT_OF_MODEL_NEAR: gives the place in the pool, not a handle
// name: Sanny Builder library
int32
CRunningScript::CommandGetRandomObjectOfSpecifiedModelInArea(int32 command)
{
	CollectParameters(&m_nIp, 5);
	int32 model = ScriptParams[0];
	CVector pos(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3));
	float radius = GET_FLOAT_PARAM(4);
	radius = SQR(radius);
	for (int32 i = 0; i < CPools::GetObjectPool()->GetSize(); i++) {
		CObject *pObject = CPools::GetObjectPool()->GetSlot(i);
		if (pObject && pObject->GetModelIndex() == model && (pos - pObject->GetPosition()).MagnitudeSqr() < radius) {
			ScriptParams[0] = i;
			StoreParameters(&m_nIp, 1);
			return 0;
		}
	}
	ScriptParams[0] = -1;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 47D GET_NUM_MODEL_POINTS_OF_TYPE
// name: Sanny Builder library
int32
CRunningScript::CommandGetCountInteriorElementsByType(int32 command)
{
	CollectParameters(&m_nIp, 2);
	int32 type = ScriptParams[1];
	CEntity *pEntity = GetEntityOfScriptHandle(ScriptParams[0]);
	if (pEntity) {
		int32 list = GetModelPointList(pEntity);
		if (list >= 0) {
			ScriptParams[0] = cModelPoints::Instance()->Count(list, type, -1);
			StoreParameters(&m_nIp, 1);
			return 0;
		}
	}
	ScriptParams[0] = 0;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 47E GET_MODEL_POINT_OF_TYPE
// name: Sanny Builder library
int32
CRunningScript::CommandGetPositionHeadingInteriorElementByTypedPoolHandle(int32 command)
{
	CollectParameters(&m_nIp, 3);
	int32 handle = ScriptParams[0];
	int32 type = ScriptParams[1];
	int32 nth = ScriptParams[2];
	CVector pos(0.0f, 0.0f, 0.0f);
	float heading = 0.0f;
	CEntity *pEntity = GetEntityOfScriptHandle(handle);
	if (pEntity) {
		int32 list = CModelInfo::GetModelInfo(pEntity->GetModelIndex2())->m_nPointList;
		if (list >= 0) {
			sModelPoint *pPoint = cModelPoints::Instance()->Find(list, nth, type, -1, -1);
			if (pPoint) {
				pos = pPoint->pos;
				pos = pEntity->GetMatrix() * pos;
				heading = RADTODEG(pEntity->GetHeading() - pPoint->heading);
			}
		}
	}
	SET_VECTOR_PARAM(0, pos);
	ScriptParams[3] = *(int32 *)&heading;
	StoreParameters(&m_nIp, 4);
	return 0;
}

// 47F GET_NUM_MODEL_POINTS
// name: Sanny Builder library
int32
CRunningScript::CommandGetCountInteriorElementsByFilter(int32 command)
{
	CollectParameters(&m_nIp, 3);
	int32 handle = ScriptParams[0];
	int32 type = ScriptParams[1];
	int32 number = ScriptParams[2];
	char *letter = GetTextParam();
	CEntity *pEntity = GetEntityOfScriptHandle(handle);
	if (pEntity) {
		int32 list = GetModelPointList(pEntity);
		if (list >= 0) {
			ScriptParams[0] = cModelPoints::Instance()->Count(list, type, number, letter);
			StoreParameters(&m_nIp, 1);
			return 0;
		}
	}
	ScriptParams[0] = 0;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 480 GET_MODEL_POINT
// name: Sanny Builder library
int32
CRunningScript::CommandGetPositionHeadingInteriorElement(int32 command)
{
	CollectParameters(&m_nIp, 4);
	int32 handle = ScriptParams[0];
	int32 type = ScriptParams[1];
	int32 nth = ScriptParams[2];
	int32 number = ScriptParams[3];
	char *letter = GetTextParam();
	CVector pos(0.0f, 0.0f, 0.0f);
	float heading = 0.0f;
	CEntity *pEntity = GetEntityOfScriptHandle(handle);
	if (pEntity) {
		int32 list = CModelInfo::GetModelInfo(pEntity->GetModelIndex2())->m_nPointList;
		sModelPoint *pPoint = cModelPoints::Instance()->Find(list, nth, type, number, *letter);
		if (pPoint) {
			pos = pPoint->pos;
			pos = pEntity->GetMatrix() * pos;
			heading = RADTODEG(pEntity->GetHeading() - pPoint->heading);
		}
	}
	SET_VECTOR_PARAM(0, pos);
	ScriptParams[3] = *(int32 *)&heading;
	StoreParameters(&m_nIp, 4);
	return 0;
}
