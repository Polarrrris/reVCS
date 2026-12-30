// Commands of the scripts: Objects. See Script.cpp for the table
#include "commands.h"
#include "projectileinfo.h"
#include "vumath.h"

// 92 CREATE_OBJECT
int32
CRunningScript::CommandCreateObject(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	int32 mi = ScriptParams[0] >= 0 ? ScriptParams[0] : CTheScripts::UsedObjectArray[-ScriptParams[0]].index;
	// inferred: the original has a barrier for the first cse pass here, as an empty statement macro (debug output of
	// another build) leaves it
	do {
	} while (0);
	CObject *pObject = new CObject(mi, false);
	pObject->ObjectCreatedBy = MISSION_OBJECT;
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	z += pObject->GetDistanceFromCentreOfMassToBaseOfModel();
	pObject->SetPosition(x, y, z);
	pObject->SetOrientation(0.0f, 0.0f, 0.0f);
	pObject->GetMatrix().UpdateRW();
	pObject->UpdateRslNode();
	CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pObject, this);
	CWorld::Add(pObject);
	ScriptParams[0] = CPools::GetObjectPool()->GetIndex(pObject);
	StoreParameters(&m_nIp, 1);
	if (m_bIsMissionScript)
		CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_OBJECT, this);
	return 0;
}

// 93 DELETE_OBJECT
int32
CRunningScript::CommandDeleteObject(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] > 122112) // not a handle of an object
		return 0;
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	if (m_bIsMissionScript)
		CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_OBJECT, this, false);
	if (pObject) {
		CWorld::Remove(pObject);
		CWorld::RemoveReferencesToDeletedObject(pObject);
		delete pObject;
	}
	return 0;
}

// D2 GET_OBJECT_HEADING
int32
CRunningScript::CommandGetObjectHeading(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 1);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	float angle = pObject->GetForward().Heading();
	angle = RADTODEG(angle);
	if (angle < 0.0f)
		angle += 360.0f;
	if (angle > 360.0f)
		angle -= 360.0f;
	SET_FLOAT_PARAM(0, angle);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// D3 SET_OBJECT_HEADING
int32
CRunningScript::CommandSetObjectHeading(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 2);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	CWorld::Remove(pObject, 2);
	pObject->SetHeading(DEGTORAD(GET_FLOAT_PARAM(1)));
	pObject->GetMatrix().UpdateRW();
	pObject->UpdateRslNode();
	CWorld::Add(pObject);
	return 0;
}

// 10C GET_OBJECT_COORDINATES
int32
CRunningScript::CommandGetObjectCoordinates(int32 command)
{
	CVector pos;
	CObject *pObject;
	CollectParameters(&m_nIp, 1);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	pos = pObject->GetPosition();
	SET_VECTOR_PARAM(0, pos);
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 10D SET_OBJECT_COORDINATES
int32
CRunningScript::CommandSetObjectCoordinates(int32 command)
{
	CObject *pObject;
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	pObject->Teleport(CVector(x, y, z));
	CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pObject, this);
	return 0;
}

// 114 MARK_OBJECT_AS_NO_LONGER_NEEDED
int32
CRunningScript::CommandMarkObjectAsNoLongerNeeded(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 1);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	CTheScripts::CleanUpThisObject(pObject);
	if (m_bIsMissionScript)
		CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_OBJECT, this, false);
	return 0;
}

// 117 DONT_REMOVE_OBJECT
int32
CRunningScript::CommandDontRemoveObject(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 1);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_OBJECT, this, false);
	return 0;
}

// 1AA CREATE_OBJECT_NO_OFFSET
int32
CRunningScript::CommandCreateObjectNoOffset(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	int32 model = ScriptParams[0] >= 0 ? ScriptParams[0] : CTheScripts::UsedObjectArray[-ScriptParams[0]].index;
	// inferred: the original has a barrier for the first cse pass here, as an empty statement macro (debug output of
	// another build) leaves it
	do {
	} while (0);
	CObject *pObject = new CObject(model, false);
	pObject->ObjectCreatedBy = MISSION_OBJECT;
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	pObject->SetPosition(x, y, z);
	pObject->SetOrientation(0.0f, 0.0f, 0.0f);
	pObject->GetMatrix().UpdateRW();
	pObject->UpdateRslNode();
	CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pObject, this);
	CWorld::Add(pObject);
	ScriptParams[0] = CPools::GetObjectPool()->GetIndex(pObject);
	StoreParameters(&m_nIp, 1);
	if (m_bIsMissionScript)
		CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_OBJECT, this);
	return 0;
}

// 1B9 IS_OBJECT_ON_SCREEN
int32
CRunningScript::CommandIsObjectOnScreen(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 1);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	CVector center = pObject->GetBoundCentre();
	UpdateCompareFlag(TheCamera.IsSphereVisible(center, pObject->GetBoundRadius()) != false);
	return 0;
}

// 20B ROTATE_OBJECT
int32
CRunningScript::CommandRotateObject(int32 command)
{
	CVector cp1, cp2, cp3, cp4;
	CVector min, max;
	CMatrix tmp_matrix;
	CVector pos;
	CObject *pObject;
	float infX, infY, supX, supY;
	float x, y, z;
	int16 collisions;
	bool bResult;
	CollectParameters(&m_nIp, 4);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	float heading = RADTODEG(pObject->GetForward().Heading());
	if (heading < 0.0f)
		heading += 360.0f;
	bResult = false;
	float target = GET_FLOAT_PARAM(1);
	float step = GET_FLOAT_PARAM(2);
	if (heading == target)
		bResult = true;
	else {
		float angleClockwise = target - heading;
		float angleCounterclockwise = heading - target;
		if (angleClockwise < 0.0f)
			angleClockwise += 360.0f;
		if (angleCounterclockwise < 0.0f)
			angleCounterclockwise += 360.0f;
		if (angleClockwise < angleCounterclockwise) {
			if (angleClockwise < step)
				heading = target;
			else
				heading += step;
		} else {
			if (angleCounterclockwise < step)
				heading = target;
			else
				heading -= step;
		}
		bool obstacleInPath = false;
		if (ScriptParams[3] != 0) {
			pos = pObject->GetPosition();
			tmp_matrix.SetRotateZ(DEGTORAD(heading));
			tmp_matrix.Translate(pos.x, pos.y, pos.z);
			min = pObject->GetColModel()->boundingBox.min;
			max = pObject->GetColModel()->boundingBox.max;
			cp1 = CVector(min.x, min.y, min.z);
			cp2 = CVector(max.x, min.y, max.z);
			cp3 = CVector(max.x, max.y, min.z);
			cp4 = CVector(min.x, max.y, max.z);
			cp1 = tmp_matrix * cp1;
			cp2 = tmp_matrix * cp2;
			cp3 = tmp_matrix * cp3;
			cp4 = tmp_matrix * cp4;
			infX = FMin(FMin(FMin(cp1.x, cp2.x), cp3.x), cp4.x);
			supX = FMax(FMax(FMax(cp1.x, cp2.x), cp3.x), cp4.x);
			infY = FMin(FMin(FMin(cp1.y, cp2.y), cp3.y), cp4.y);
			supY = FMax(FMax(FMax(cp1.y, cp2.y), cp3.y), cp4.y);
			CWorld::FindObjectsIntersectingAngledCollisionBox(pObject->GetColModel()->boundingBox, tmp_matrix, pos,
				infX, infY, supX, supY, &collisions, 2, nil, false, true, true, false, false);
			if (collisions > 0)
				obstacleInPath = true;
		}
		if (obstacleInPath)
			bResult = true;
		else {
			pObject->SetHeading(DEGTORAD(heading));
			pObject->UpdateRW();
			pObject->UpdateRslNode();
			if (heading == target)
				bResult = true;
		}
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 20C SLIDE_OBJECT
int32
CRunningScript::CommandSlideObject(int32 command)
{
	CVector cp1, cp2, cp3, cp4;
	CVector min, max;
	CMatrix tmp_matrix;
	CVector pos;
	CObject *pObject;
	float infX, infY, supX, supY;
	float x, y, z;
	int16 collisions;
	bool bResult;
	CollectParameters(&m_nIp, 8);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	float targetX = GET_FLOAT_PARAM(1);
	float targetY = GET_FLOAT_PARAM(2);
	float targetZ = GET_FLOAT_PARAM(3);
	pos = pObject->GetPosition();
	if (pos.x == targetX && pos.y == targetY && pos.z == targetZ)
		bResult = true;
	else {
		float diffX = pos.x - targetX;
		float diffY = pos.y - targetY;
		float diffZ = pos.z - targetZ;
		float slideX = GET_FLOAT_PARAM(4);
		float slideY = GET_FLOAT_PARAM(5);
		float slideZ = GET_FLOAT_PARAM(6);
		if (diffX >= 0.0f) {
			if (slideX < diffX)
				pos.x -= slideX;
			else
				pos.x = targetX;
		} else {
			diffX = -diffX;
			if (slideX < diffX)
				pos.x += slideX;
			else
				pos.x = targetX;
		}
		if (diffY >= 0.0f) {
			if (slideY < diffY)
				pos.y -= slideY;
			else
				pos.y = targetY;
		} else {
			diffY = -diffY;
			if (slideY < diffY)
				pos.y += slideY;
			else
				pos.y = targetY;
		}
		if (diffZ >= 0.0f) {
			if (slideZ < diffZ)
				pos.z -= slideZ;
			else
				pos.z = targetZ;
		} else {
			diffZ = -diffZ;
			if (slideZ < diffZ)
				pos.z += slideZ;
			else
				pos.z = targetZ;
		}
		bool obstacleInPath = false;
		if (ScriptParams[7] != 0) {
			tmp_matrix = *pObject;
			tmp_matrix.px = pos.x;
			tmp_matrix.py = pos.y;
			tmp_matrix.pz = pos.z;
			min = pObject->GetColModel()->boundingBox.min;
			max = pObject->GetColModel()->boundingBox.max;
			cp1 = CVector(min.x, min.y, min.z);
			cp2 = CVector(max.x, min.y, max.z);
			cp3 = CVector(max.x, max.y, min.z);
			cp4 = CVector(min.x, max.y, max.z);
			cp1 = tmp_matrix * cp1;
			cp2 = tmp_matrix * cp2;
			cp3 = tmp_matrix * cp3;
			cp4 = tmp_matrix * cp4;
			infX = FMin(FMin(FMin(cp1.x, cp2.x), cp3.x), cp4.x);
			supX = FMax(FMax(FMax(cp1.x, cp2.x), cp3.x), cp4.x);
			infY = FMin(FMin(FMin(cp1.y, cp2.y), cp3.y), cp4.y);
			supY = FMax(FMax(FMax(cp1.y, cp2.y), cp3.y), cp4.y);
			CWorld::FindObjectsIntersectingAngledCollisionBox(pObject->GetColModel()->boundingBox, tmp_matrix, pos,
				infX, infY, supX, supY, &collisions, 2, nil, false, true, true, false, false);
			if (collisions > 0)
				obstacleInPath = true;
		}
		if (obstacleInPath)
			bResult = true;
		else {
			pObject->Teleport(pos);
			bResult = false;
			if (pos.x == targetX && pos.y == targetY && pos.z == targetZ)
				bResult = true;
		}
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 211 PLACE_OBJECT_RELATIVE_TO_CAR
int32
CRunningScript::CommandPlaceObjectRelativeToCar(int32 command)
{
	CVehicle *pVehicle;
	CObject *pObject;
	float x, y, z;
	CollectParameters(&m_nIp, 5);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	x = GET_FLOAT_PARAM(2);
	y = GET_FLOAT_PARAM(3);
	z = GET_FLOAT_PARAM(4);
	CPhysical::PlacePhysicalRelativeToOtherPhysical(pVehicle, pObject, CVector(x, y, z));
	return 0;
}

// 212 MAKE_OBJECT_TARGETTABLE
int32
CRunningScript::CommandMakeObjectTargettable(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	CPlayerPed *pPlayerPed = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
	pPlayerPed->MakeObjectTargettable(ScriptParams[0]);
	return 0;
}

// 217 SET_VISIBILITY_OF_CLOSEST_OBJECT_OF_TYPE
int32
CRunningScript::CommandSetVisibilityOfClosestObjectOfType(int32 command)
{
	float x, y, z;
	CEntity *apEntities[16];
	CVector entityPos;
	CVector dir;
	int16 total;
	CollectParameters(&m_nIp, 6);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	float radius = GET_FLOAT_PARAM(3);
	CEntity *pClosestEntity = nil;
	float min_dist = 2.0f * radius;
	int32 mi = ScriptParams[4];
	if (mi < 0)
		mi = CTheScripts::UsedObjectArray[-mi].index;
	CWorld::FindObjectsOfTypeInRange(
		mi, CVector(x, y, z), radius, true, &total, 16, apEntities, true, false, false, true, true);
	if (total == 0)
		CWorld::FindObjectsOfTypeInRangeSectorList(
			mi, CWorld::GetBigBuildingList(LEVEL_GENERIC), CVector(x, y, z), radius, true, &total, 16, apEntities);
	if (total == 0)
		CWorld::FindObjectsOfTypeInRangeSectorList(mi,
			CWorld::GetBigBuildingList((int16)gpTheZones->GetLevelFromPosition(&CVector(x, y, z))), CVector(x, y, z),
			radius, true, &total, 16, apEntities);
	for (uint16 i = 0; i < total; i++) {
		entityPos = apEntities[i]->GetPosition();
		dir = entityPos - CVector(x, y, z);
		float dist = dir.Magnitude();
		if (dist < min_dist) {
			min_dist = dist;
			pClosestEntity = apEntities[i];
		}
	}
	if (pClosestEntity) {
		if (ScriptParams[5] != 0) {
			pClosestEntity->bIsVisible = true;
			CTheScripts::AddToInvisibilitySwapArray(pClosestEntity, true, this);
		} else {
			pClosestEntity->bIsVisible = false;
			CTheScripts::AddToInvisibilitySwapArray(pClosestEntity, false, this);
		}
	}
	return 0;
}

static inline void
CheckObjectDamaged(CObject *pObject, bool &bResult)
{
	if (pObject->bIsVisible == true && pObject->bRenderDamaged == false)
		bResult = false;
	else
		bResult = true;
}

// 21A HAS_OBJECT_BEEN_DAMAGED
int32
CRunningScript::CommandHasObjectBeenDamaged(int32 command)
{
	CObject *pObject;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	CheckObjectDamaged(pObject, bResult);
	UpdateCompareFlag(bResult == true);
	return 0;
}

// 224 SET_OBJECT_VELOCITY
int32
CRunningScript::CommandSetObjectVelocity(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 4);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	pObject->SetMoveSpeed(GET_FLOAT_PARAM(1) * METERS_PER_SECOND_TO_GAME_SPEED,
		GET_FLOAT_PARAM(2) * METERS_PER_SECOND_TO_GAME_SPEED, GET_FLOAT_PARAM(3) * METERS_PER_SECOND_TO_GAME_SPEED);
	return 0;
}

// 225 SET_OBJECT_COLLISION
int32
CRunningScript::CommandSetObjectCollision(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 2);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pObject->bUsesCollision = true;
	else
		pObject->bUsesCollision = false;
	return 0;
}

// 229 ADD_TO_OBJECT_VELOCITY
int32
CRunningScript::CommandAddToObjectVelocity(int32 command)
{
	CVector velocity;
	CObject *pObject;
	CollectParameters(&m_nIp, 4);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	velocity = pObject->GetMoveSpeed();
	velocity.x += GET_FLOAT_PARAM(1) * METERS_PER_SECOND_TO_GAME_SPEED;
	velocity.y += GET_FLOAT_PARAM(2) * METERS_PER_SECOND_TO_GAME_SPEED;
	velocity.z += GET_FLOAT_PARAM(3) * METERS_PER_SECOND_TO_GAME_SPEED;
	pObject->SetMoveSpeed(velocity);
	return 0;
}

// 22A SET_OBJECT_DYNAMIC
int32
CRunningScript::CommandSetObjectDynamic(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 2);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1]) {
		if (pObject->bIsStatic == true) {
			pObject->SetIsStatic(false);
			pObject->AddToMovingList();
		}
	} else {
		if (pObject->bIsStatic == false) {
			pObject->SetIsStatic(true);
			pObject->RemoveFromMovingList();
		}
	}
	return 0;
}

// 252 DOES_OBJECT_EXIST
int32
CRunningScript::CommandDoesObjectExist(int32 command)
{
	CObject *pObject;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	bResult = false;
	if (pObject)
		if ((ScriptParams[0] >> 8) >= 1 && (ScriptParams[0] >> 8) <= 474)
			bResult = true;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 279 GET_OFFSET_FROM_OBJECT_IN_WORLD_COORDS
int32
CRunningScript::CommandGetOffsetFromObjectInWorldCoords(int32 command)
{
	CVector offset, result;
	float x, y, z;
	CObject *pObject;
	CollectParameters(&m_nIp, 4);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	offset = CVector(x, y, z);
	result = Multiply3x3(pObject->GetMatrix(), offset);
	result += pObject->GetPosition();
	ScriptParams[0] = *(int32 *)&result.x;
	ScriptParams[1] = *(int32 *)&result.y;
	ScriptParams[2] = *(int32 *)&result.z;
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 28A SET_OBJECT_DRAW_LAST
int32
CRunningScript::CommandSetObjectDrawLast(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 2);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pObject->bDrawLast = true;
	else
		pObject->bDrawLast = false;
	return 0;
}

// 2AC SET_OBJECT_ROTATION
int32
CRunningScript::CommandSetObjectRotation(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 4);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	CWorld::Remove(pObject, 2);
	pObject->SetOrientation(DEGTORAD(GET_FLOAT_PARAM(1)), DEGTORAD(GET_FLOAT_PARAM(2)), DEGTORAD(GET_FLOAT_PARAM(3)));
	pObject->GetMatrix().UpdateRW();
	pObject->UpdateRslNode();
	CWorld::Add(pObject);
	return 0;
}

// 2FA SET_OBJECT_RECORDS_COLLISIONS
int32
CRunningScript::CommandSetObjectRecordsCollisions(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 2);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pObject->SetUseCollisionRecords(true);
	else
		pObject->SetUseCollisionRecords(false);
	return 0;
}

// 2FB HAS_OBJECT_COLLIDED_WITH_ANYTHING
int32
CRunningScript::CommandHasObjectCollidedWithAnything(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 1);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(pObject->m_nCollisionRecords != 0);
	return 0;
}

// 306 IS_OBJECT_IN_WATER
int32
CRunningScript::CommandIsObjectInWater(int32 command)
{
	CObject *pObject;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	bResult = pObject && pObject->bIsInWater;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 321 SORT_OUT_OBJECT_COLLISION_WITH_CAR
int32
CRunningScript::CommandSortOutObjectCollisionWithCar(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 2);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	pObject->m_pCollidingEntity = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	return 0;
}

// 32C HAS_GLASS_BEEN_SHATTERED_NEARBY
int32
CRunningScript::CommandHasGlassBeenShatteredNearby(int32 command)
{
	bool bResult;
	CollectParameters(&m_nIp, 3);

	bResult = false;
	if (CGlass::HasGlassBeenShatteredAtCoors(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2)))
		bResult = true;

	UpdateCompareFlag(bResult);
	return 0;
}

// 33D FREEZE_OBJECT_POSITION
int32
CRunningScript::CommandFreezeObjectPosition(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 2);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0) {
		pObject->bIsFrozen = true;
		pObject->bInfiniteMass = true;
	} else {
		pObject->bIsFrozen = false;
		if (!CColStore::HasCollisionLoaded(pObject->GetPosition())) {
			pObject->bWaitsForCollision = false;
			pObject->WaitForCollision();
		}
		pObject->bInfiniteMass = false;
	}
	return 0;
}

// 3A9 SET_OBJECT_TURN_SPEED
int32
CRunningScript::CommandSetObjectTurnSpeed(int32 command)
{
	CollectParameters(&m_nIp, 4);
	CObject *object = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	object->m_vecTurnSpeed = CVector(GET_FLOAT_PARAM(1) * METERS_PER_SECOND_TO_GAME_SPEED,
		GET_FLOAT_PARAM(2) * METERS_PER_SECOND_TO_GAME_SPEED, GET_FLOAT_PARAM(3) * METERS_PER_SECOND_TO_GAME_SPEED);
	return 0;
}

// 3AA SET_OBJECT_MASS
int32
CRunningScript::CommandSetObjectMass(int32 command)
{
	CollectParameters(&m_nIp, 4);
	CObject *object = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	object->m_fMass = GET_FLOAT_PARAM(1);
	object->m_fTurnMass = GET_FLOAT_PARAM(2);
	object->m_fAirResistance = GET_FLOAT_PARAM(3);
	if (object->m_fMass < 99998.0f) {
		object->bInfiniteMass = false;
		object->m_phy_flagA08 = false;
		object->bAffectedByGravity = true;
	} else {
		object->bInfiniteMass = true;
		object->m_phy_flagA08 = true;
		object->bAffectedByGravity = false;
	}
	return 0;
}

// 346 SET_OBJECT_AREA_VISIBLE
int32
CRunningScript::CommandSetObjectAreaVisible(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	pObject->m_area = ScriptParams[1];
	return 0;
}

// 3B1 HAS_OBJECT_BEEN_DAMAGED_BY_WEAPON
int32
CRunningScript::CommandHasObjectBeenDamagedByWeapon(int32 command)
{
	CObject *pObject;
	bool bResult;
	CollectParameters(&m_nIp, 2);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	bResult = false;
	if (pObject) {
		if (ScriptParams[1] == WEAPONTYPE_ANYMELEE || ScriptParams[1] == WEAPONTYPE_ANYWEAPON)
			bResult = CheckDamagedWeaponType(pObject->m_nLastWeaponToDamage, ScriptParams[1]) != 0;
		else if (pObject->m_nLastWeaponToDamage == ScriptParams[1])
			bResult = true;
		else
			bResult = false;
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 3B2 CLEAR_OBJECT_LAST_WEAPON_DAMAGE
int32
CRunningScript::CommandClearObjectLastWeaponDamage(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 1);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	if (pObject)
		pObject->m_nLastWeaponToDamage = -1;
	return 0;
}

// 3B5 SET_OBJECT_PROOFS
int32
CRunningScript::CommandSetObjectProofs(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 6);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pObject->bBulletProof = true;
	else
		pObject->bBulletProof = false;
	if (ScriptParams[2] != 0)
		pObject->bFireProof = true;
	else
		pObject->bFireProof = false;
	if (ScriptParams[3] != 0)
		pObject->bExplosionProof = true;
	else
		pObject->bExplosionProof = false;
	if (ScriptParams[4] != 0)
		pObject->bCollisionProof = true;
	else
		pObject->bCollisionProof = false;
	if (ScriptParams[5] != 0)
		pObject->bMeleeProof = true;
	else
		pObject->bMeleeProof = false;
	return 0;
}

// 3BE SET_OBJECT_RENDER_DAMAGED
// Sanny Builder library: RENDER_OBJECT_DAMAGED
int32
CRunningScript::CommandSetObjectRenderDamaged(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 1);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	pObject->bRenderDamaged = true;
	return 0;
}

// 3C3 DELETE_OBJECTS_IN_AREA
// Sanny Builder library: CLEAR_AREA_OF_OBJECTS
int32
CRunningScript::CommandDeleteObjectsInArea(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 6);
	int32 i = CPools::GetObjectPool()->GetSize();
	while (i--) {
		pObject = CPools::GetObjectPool()->GetSlot(i);
		if (pObject && pObject->CanBeDeleted() &&
			pObject->IsWithinArea(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3),
				GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5))) {
			pObject->DeleteRslObject();
			CWorld::Remove(pObject);
			delete pObject;
		}
	}
	i = CPools::GetDummyPool()->GetSize();
	while (i--) {
		CDummy *dummy = CPools::GetDummyPool()->GetSlot(i);
		if (dummy && dummy->IsObject() &&
			dummy->IsWithinArea(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3),
				GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5))) {
			dummy->DeleteRslObject();
			CWorld::Remove(dummy);
			delete dummy;
		}
	}
	return 0;
}

// 3E7 ATTACH_OBJECT_TO_CAR
int32
CRunningScript::CommandAttachObjectToCar(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 5);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	CVehicle *car = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	pObject->AttachObjectToEntity(car, GET_VECTOR_PARAM(2), -1);
	return 0;
}

// 3E8 DETACH_OBJECT
// Sanny Builder library: DETACH_OBJECT_FROM_CAR
int32
CRunningScript::CommandDetachObject(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 1);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	if (pObject && pObject->m_attachedTo)
		pObject->DettachObjectFromEntity();
	return 0;
}

// 3F5 GET_OBJECT_ROTATION
// Sanny Builder library: GET_OBJECT_ORIENTATION
int32
CRunningScript::CommandGetObjectRotation(int32 command)
{
	CVector vec;
	CObject *pObject;
	CollectParameters(&m_nIp, 1);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	vec.y = RADTODEG(Asin(pObject->GetForward().z));
	vec.z = RADTODEG(Atan2(-pObject->GetForward().x, pObject->GetForward().y));
	vec.x = RADTODEG(Atan2(-pObject->GetRight().z, pObject->GetUp().z));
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

// 3F6 SET_OBJECT_ROTATION_DEGREES
// Sanny Builder library: SET_OBJECT_ORIENTATION
int32
CRunningScript::CommandSetObjectRotationDegrees(int32 command)
{
	CVector vec;
	CollectParameters(&m_nIp, 4);
	CObject *object = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	vec.x = DEGTORAD(GET_FLOAT_PARAM(2));
	vec.y = DEGTORAD(GET_FLOAT_PARAM(1));
	vec.z = DEGTORAD(GET_FLOAT_PARAM(3));
	object->SetRotation(vec);
	return 0;
}

// 307 IS_OBJECT_IN_AREA_2D, 308 IS_OBJECT_IN_AREA_3D
int32
CRunningScript::CommandIsObjectInArea2d(int32 command)
{
	ObjectInAreaCheckCommand(command, &m_nIp);
	return 0;
}

// 43E CREATE_PROJECTILE
// name: Sanny Builder library
int32
CRunningScript::CommandFireProjectileFromChar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 7);
	eWeaponType weapon = (eWeaponType)ScriptParams[0];
	float x = GET_FLOAT_PARAM(1);
	float y = GET_FLOAT_PARAM(2);
	float z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	float angle = GET_FLOAT_PARAM(4);
	int32 handle = *(int32 *)&ScriptParams[5];
	pPed = handle != -1 ? CPools::GetPedPool()->GetAt(handle) : nil;
	bool flag = *(bool *)&ScriptParams[6];
	int32 index = CProjectileInfo::AddProjectile(nil, weapon, CVector(x, y, z), angle, flag);
	ScriptParams[0] = index;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 43F REMOVE_PROJECTILE
// Sanny Builder library: REMOVE_PROJECTILE_DO_EXPLOSION
int32
CRunningScript::CommandRemoveProjectile(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CProjectileInfo::RemoveProjectile(ScriptParams[0], ScriptParams[1] != 0);
	return 0;
}

// 440 IS_PROJECTILE_OF_TYPE
// Sanny Builder library: IS_PROJECTILE_OF_TYPE_WEAPON_TYPE
int32
CRunningScript::CommandIsProjectileOfType(int32 command)
{
	CollectParameters(&m_nIp, 2);
	UpdateCompareFlag((gaProjectileInfo[ScriptParams[0]].m_eWeaponType == ScriptParams[1]) != false);
	return 0;
}

// 441 IS_PROJECTILE_ACTIVE
// Sanny Builder library: IS_PROJECTILE_DESTROYED
int32
CRunningScript::CommandIsProjectileActive(int32 command)
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(gaProjectileInfo[ScriptParams[0]].m_bInUse);
	return 0;
}

// 4B8 HAS_OBJECT_COLLIDED_WITH_CAR
// Sanny Builder library: HAS_OBJECT_COLLIDED_WITH_CAR_CAR
int32
CRunningScript::CommandHasObjectCollidedWithCar(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	UpdateCompareFlag(pObject->GetHasCollidedWith(pVehicle) != false);
	return 0;
}

// 4BA SET_OBJECT_UNK136
// name: Sanny Builder library
int32
CRunningScript::CommandResetObjectNumCollidedEntities(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	pObject->m_nCollisionRecords = 0;
	return 0;
}

// 421 GET_RANDOM_OBJECT_IN_AREA
// name: Sanny Builder library
int32
CRunningScript::CommandGetRandomObjectInAreaNoSave(int32 command)
{
	CObject *pObject;
	CollectParameters(&m_nIp, 4);
	int32 i = CPools::GetObjectPool()->GetSize();
	int32 object_handle = -1;
	while (--i != -1 && object_handle == -1) {
		pObject = CPools::GetObjectPool()->GetSlot(i);
		if (pObject &&
			pObject->IsWithinArea(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3)))
			object_handle = CPools::GetObjectPool()->GetIndex(pObject);
	}
	ScriptParams[0] = object_handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 475 SET_OBJECT_COLLISION_AND_DAMAGE
// name: Sanny Builder library
int32
CRunningScript::CommandSetObjectCollisionDamageMultiplier(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[2]) {
		pObject->SetUsesCollision(true);
		pObject->m_fCollisionDamageMultiplier = GET_FLOAT_PARAM(1);
	} else {
		pObject->m_nCollisionDamageEffect = 0;
		pObject->SetUsesCollision(false);
	}
	return 0;
}

// 490 SET_OBJECT_VALUE_1DE
// name: Sanny Builder library
int32
CRunningScript::CommandSetObjectHealth(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	int8 health = ScriptParams[1];
	pObject->m_nHealth = health;
	pObject->SetUsesCollision(true);
	pObject->bExplosionProof = false;
	return 0;
}

// 491 GET_OBJECT_VALUE_1DE
// name: Sanny Builder library
int32
CRunningScript::CommandGetObjectHealth(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	ScriptParams[0] = pObject->m_nHealth;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 4BC FIRE_PROJECTILE_FROM_CAR: from one position to another
// name: Sanny Builder library
int32
CRunningScript::CommandFireRocketProjectileFromCar(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 10);
	eWeaponType weapon = (eWeaponType)ScriptParams[0];
	float x1 = GET_FLOAT_PARAM(1);
	float y1 = GET_FLOAT_PARAM(2);
	float z1 = GET_FLOAT_PARAM(3);
	z1 = GetGroundZ(x1, y1, z1);
	float x2 = GET_FLOAT_PARAM(4);
	float y2 = GET_FLOAT_PARAM(5);
	float z2 = GET_FLOAT_PARAM(6);
	z2 = GetGroundZ(x2, y2, z2);
	float speed = GET_FLOAT_PARAM(7);
	if (ScriptParams[8] == -1)
		pVehicle = nil;
	else
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[8]);
	ScriptParams[0] = CProjectileInfo::AddProjectile(
		pVehicle, weapon, CVector(x1, y1, z1), CVector(x2, y2, z2), speed, *(bool *)&ScriptParams[9]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 4C0 ATTACH_OBJECT_TO_CHAR
int32
CRunningScript::CommandAttachObjectToChar(int32 command)
{
	CollectParameters(&m_nIp, 6);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	int32 bone = ScriptParams[2];
	pObject->AttachObjectToEntity(pPed, GET_VECTOR_PARAM(3), bone);
	return 0;
}

// 4C1 DETACH_OBJECT2: the same as DETACH_OBJECT
// name: Sanny Builder library
int32
CRunningScript::CommandDetachObjectFromChar(int32 command)
{
	CommandDetachObject(command);
	return 0;
}

// 4D8 IS_OBJECT_GONE
// Sanny Builder library: IS_OBJECT_STILL_ALIVE
int32
CRunningScript::CommandIsObjectGone(int32 command)
{
	bool bResult;
	CollectParameters(&m_nIp, 1);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	if (pObject && (uint32)((ScriptParams[0] >> 8) - 1) < 474) // not a number that belongs to the peds or vehicles
		bResult = pObject->m_nHealth == 0;
	else
		bResult = true;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 4E3 FIRE_PROJECTILE_FROM_CHAR
// name: Sanny Builder library
int32
CRunningScript::CommandFireRocketProjectileFromChar(int32 command)
{
	CollectParameters(&m_nIp, 10);
	eWeaponType weapon = (eWeaponType)ScriptParams[0];
	float x1 = GET_FLOAT_PARAM(1);
	float y1 = GET_FLOAT_PARAM(2);
	float z1 = GET_FLOAT_PARAM(3);
	z1 = GetGroundZ(x1, y1, z1);
	float x2 = GET_FLOAT_PARAM(4);
	float y2 = GET_FLOAT_PARAM(5);
	float z2 = GET_FLOAT_PARAM(6);
	z2 = GetGroundZ(x2, y2, z2);
	float speed = GET_FLOAT_PARAM(7);
	CPed *pPed;
	if (ScriptParams[8] == -1)
		pPed = nil;
	else
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[8]);
	ScriptParams[0] = CProjectileInfo::AddProjectile(
		pPed, weapon, CVector(x1, y1, z1), CVector(x2, y2, z2), speed, *(bool *)&ScriptParams[9]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 559 SET_OBJECT_RENDER_WITH_ALPHA
int32
CRunningScript::CommandSetObjectRenderWithAlpha(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	pObject->bRenderWithAlpha = true;
	return 0;
}

// 4F1 SLIDE_OBJECT_RELATIVE: like SLIDE_OBJECT, with the distances in the space of the object
int32
CRunningScript::CommandSlideObjectRelative(int32 command)
{
	CVector cp1, cp2, cp3, cp4;
	CVector min, max;
	CMatrix tmp_matrix;
	CVector pos;
	CObject *pObject;
	float infX, infY, supX, supY;
	float x, y, z;
	int16 collisions;
	bool bResult;
	CollectParameters(&m_nIp, 8);
	pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	float targetX = GET_FLOAT_PARAM(1);
	float targetY = GET_FLOAT_PARAM(2);
	float targetZ = GET_FLOAT_PARAM(3);
	CVector slide;
	float slideX = GET_FLOAT_PARAM(4);
	float slideY = GET_FLOAT_PARAM(5);
	float slideZ = GET_FLOAT_PARAM(6);
	slide.x = slideX;
	slide.y = slideY;
	slide.z = slideZ;
	slide.w = 0.0f;
	CMatrix rotation;
	// error of the original: the position is not taken out, so that it is added to the distances
	*(RslMatrix *)&rotation = *(RslMatrix *)pObject;
	slide = rotation * slide;
	slideX = Abs(slide.x);
	slideY = Abs(slide.y);
	slideZ = Abs(slide.z);
	pos = pObject->GetPosition();
	if (pos.x == targetX && pos.y == targetY && pos.z == targetZ)
		bResult = true;
	else {
		float diffX = pos.x - targetX;
		float diffY = pos.y - targetY;
		float diffZ = pos.z - targetZ;
		if (diffX >= 0.0f) {
			if (slideX < diffX)
				pos.x -= slideX;
			else
				pos.x = targetX;
		} else {
			diffX = -diffX;
			if (slideX < diffX)
				pos.x += slideX;
			else
				pos.x = targetX;
		}
		if (diffY >= 0.0f) {
			if (slideY < diffY)
				pos.y -= slideY;
			else
				pos.y = targetY;
		} else {
			diffY = -diffY;
			if (slideY < diffY)
				pos.y += slideY;
			else
				pos.y = targetY;
		}
		if (diffZ >= 0.0f) {
			if (slideZ < diffZ)
				pos.z -= slideZ;
			else
				pos.z = targetZ;
		} else {
			diffZ = -diffZ;
			if (slideZ < diffZ)
				pos.z += slideZ;
			else
				pos.z = targetZ;
		}
		bool obstacleInPath = false;
		if (ScriptParams[7] != 0) {
			tmp_matrix = *pObject;
			tmp_matrix.px = pos.x;
			tmp_matrix.py = pos.y;
			tmp_matrix.pz = pos.z;
			min = pObject->GetColModel()->boundingBox.min;
			max = pObject->GetColModel()->boundingBox.max;
			cp1 = CVector(min.x, min.y, min.z);
			cp2 = CVector(max.x, min.y, max.z);
			cp3 = CVector(max.x, max.y, min.z);
			cp4 = CVector(min.x, max.y, max.z);
			cp1 = tmp_matrix * cp1;
			cp2 = tmp_matrix * cp2;
			cp3 = tmp_matrix * cp3;
			cp4 = tmp_matrix * cp4;
			infX = FMin(FMin(FMin(cp1.x, cp2.x), cp3.x), cp4.x);
			supX = FMax(FMax(FMax(cp1.x, cp2.x), cp3.x), cp4.x);
			infY = FMin(FMin(FMin(cp1.y, cp2.y), cp3.y), cp4.y);
			supY = FMax(FMax(FMax(cp1.y, cp2.y), cp3.y), cp4.y);
			CWorld::FindObjectsIntersectingAngledCollisionBox(pObject->GetColModel()->boundingBox, tmp_matrix, pos,
				infX, infY, supX, supY, &collisions, 2, nil, false, true, true, false, false);
			if (collisions > 0)
				obstacleInPath = true;
		}
		if (obstacleInPath)
			bResult = true;
		else {
			pObject->Teleport(pos);
			bResult = false;
			if (pos.x == targetX && pos.y == targetY && pos.z == targetZ)
				bResult = true;
		}
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}
