// Places for a ped outside of a vehicle and near the leader
#include "formats.h"
#include "world.h"
#include "camera.h"
#include "pathfind.h"
#include "pedplacement.h"
#include "pedmisc.h"

int32
CPed::IsPlaceFree(CVehicle *veh, CVector from, CVector to)
{
	CColPoint point;
	CEntity *entity;
	if (!CheckCollision() && CWorld::GetIsLineOfSightClear(from, to, true, false, false, true, false, false)) {
		if (veh->GetIsInWater() || veh->GetVehicleType() == VEHICLE_TYPE_PLANE ||
			veh->GetVehicleType() == VEHICLE_TYPE_HELI || veh->GetVehicleType() == VEHICLE_TYPE_JETSKI ||
			CWorld::ProcessVerticalLine(to, to.z - 12.0f, point, entity, true, false, false, true, false, false, nil))
			return true;
	}
	return false;
}

bool
CPed::PositionPedOutOfCollision()
{
	CVehicle *veh = m_pMyVehicle;
	if (veh == NULL) {
		veh = m_carInObjective;
		if (veh == NULL)
			return false;
	}
	if (bDonePositionOutOfCollision)
		return true;

	CColModel *vehCol = veh->GetColModel();
	CVector vehPos = veh->GetPosition();
	CVector ourPos = GetPosition();
	CVector newPos = ourPos;
	bool foundAPos = false;
	CWorld::pIgnoreEntity = veh;
	CVector noSpeed(0.0f, 0.0f, 0.0f);
	bUsesCollision = false;
	bJustCheckCollision = true;
	SetMoveSpeed(noSpeed);

	if (veh->IsOnItsSide()) {
		// top of the vehicle
		newPos = vehPos;
		newPos.z += vehCol->boundingBox.max.x + FEET_OFFSET;
		GetMatrix().SetTranslate(newPos);
		foundAPos = IsPlaceFree(veh, vehPos, newPos);
	} else if (GetVehDoor() != 0) {
		// the normal way
		newPos = GetPositionToOpenCarDoor(veh, GetVehDoor(), this);
		CVector oldPos = GetPosition();
		GetMatrix().SetTranslate(newPos);
		foundAPos = IsPlaceFree(veh, vehPos, newPos);
		GetMatrix().SetTranslate(oldPos);
	}

	float exitX = vehCol->boundingBox.min.x - 0.355f;
	if (GetVehDoor() == CAR_DOOR_RF || GetVehDoor() == CAR_DOOR_RR)
		exitX = vehCol->boundingBox.max.x + 0.355f;

	if (!foundAPos) {
		float dist = DotProduct(ourPos - vehPos, veh->GetRight());
		newPos = ourPos + (exitX - dist) * veh->GetRight();
		GetMatrix().SetTranslate(newPos);
		foundAPos = IsPlaceFree(veh, vehPos, newPos);
	}
	if (!foundAPos) {
		float startY = vehCol->boundingBox.GetMin().y;
		float step = (vehCol->boundingBox.GetMax().y - vehCol->boundingBox.GetMin().y) / 3.0f;
		for (int32 i = 0; i < 4; i++) {
			newPos = vehPos + exitX * veh->GetRight() + (startY + i * step) * veh->GetForward();
			GetMatrix().SetTranslate(newPos);
			if (IsPlaceFree(veh, vehPos, newPos)) {
				foundAPos = true;
				break;
			}
		}
	}
	if (!foundAPos) {
		newPos = vehPos + (vehCol->boundingBox.GetMin().y - 0.355f) * veh->GetForward();
		GetMatrix().SetTranslate(newPos);
		if (IsPlaceFree(veh, vehPos, newPos))
			foundAPos = true;
	}
	if (!foundAPos) {
		newPos = vehPos + (vehCol->boundingBox.GetMax().y + 0.355f) * veh->GetForward();
		GetMatrix().SetTranslate(newPos);
		if (IsPlaceFree(veh, vehPos, newPos))
			foundAPos = true;
	}
	if (!foundAPos) {
		newPos = vehPos - exitX * veh->GetRight() + vehCol->boundingBox.GetMin().y * veh->GetForward();
		GetMatrix().SetTranslate(newPos);
		if (IsPlaceFree(veh, vehPos, newPos))
			foundAPos = true;
	}
	if (!foundAPos) {
		newPos = vehPos - exitX * veh->GetRight() + vehCol->boundingBox.GetMax().y * veh->GetForward();
		GetMatrix().SetTranslate(newPos);
		if (IsPlaceFree(veh, vehPos, newPos))
			foundAPos = true;
	}
	if (!foundAPos) {
		if (veh->m_vehType == VEHICLE_TYPE_CAR) {
			newPos = vehPos + vehCol->boundingBox.GetMax().z * veh->GetUp();
			newPos.z += FEET_OFFSET;
			GetMatrix().SetTranslate(newPos);
			if (IsPlaceFree(veh, vehPos, newPos))
				foundAPos = true;
		} else if (veh->m_vehType == VEHICLE_TYPE_BIKE && vehPos.x < -1313.0f && vehPos.x > -1428.0f &&
			vehPos.y < -1196.0f && vehPos.y > -1296.0f) {
			newPos = vehPos + vehCol->boundingBox.GetMax().z * veh->GetUp();
			newPos.z += FEET_OFFSET;
			GetMatrix().SetTranslate(newPos);
			if (!CheckCollision())
				foundAPos = true;
		}
	}
	if (!foundAPos && veh->m_vehType == VEHICLE_TYPE_BIKE && vehPos.x < -899.0f && vehPos.x > -911.0f &&
		vehPos.y < -827.0f && vehPos.y > -963.0f) {
		newPos = vehPos + vehCol->boundingBox.GetMax().z * veh->GetUp();
		newPos.z += FEET_OFFSET;
		GetMatrix().SetTranslate(newPos);
		foundAPos = !(int32)CheckCollision(); // returns int32, see notes/requests.md
	}

	CWorld::pIgnoreEntity = NULL;
	SetUsesCollision(true);
	bJustCheckCollision = false;
	bDonePositionOutOfCollision = true;
	if (!foundAPos)
		return PositionPedOutOfCollisionSlow();
	return true;
}

bool
CPed::PositionPedOutOfCollisionSlow()
{
	int steps = 15;
	float step = 0.5f;
	CVehicle *obstacle = NULL;
	CVector potentialPos;
	CVector vehPos;
	CVector diff;
	CVector posAway;
	CVector posClose;
	CVector posNearVeh;
	int smallestDistClose;
	int smallestDistNearVeh;
	bool putClose = false;
	bool putNearVeh = false;
	smallestDistClose = 999;
	smallestDistNearVeh = 999;

	CVehicle *veh = m_pMyVehicle;
	if (veh == NULL) {
		veh = m_carInObjective;
		if (veh == NULL)
			return false;
	}

	vehPos = veh->GetPosition();
	potentialPos.y = GetPosition().y - step * (steps - 1) * 0.5f;
	potentialPos.z = GetPosition().z;
	for (int yTry = 0; yTry < steps; yTry++) {
		potentialPos.x = GetPosition().x - step * (steps - 1) * 0.5f;
		for (int xTry = 0; xTry < steps; xTry++) {
			CPedPlacement::FindZCoorForPed(&potentialPos, false);
			diff = potentialPos - vehPos;
			float length = diff.Magnitude();
			posAway = vehPos + (length + 0.6f) / length * diff;
			if (CWorld::GetIsLineOfSightClear(vehPos, posAway, true, false, false, true, false, false, false) &&
				!CWorld::TestSphereAgainstWorld(potentialPos, 0.6f, this, true, false, false, true, false, false)) {
				float distSqr = (potentialPos - GetPosition()).MagnitudeSqr();
				obstacle = (CVehicle *)CWorld::TestSphereAgainstWorld(
					potentialPos, 0.6f, this, false, true, false, false, false, false);
				if (obstacle == NULL) {
					if (distSqr < smallestDistClose) {
						posClose = potentialPos;
						putClose = true;
						smallestDistClose = distSqr;
					}
				} else {
					if (distSqr < smallestDistNearVeh) {
						posNearVeh = potentialPos;
						putNearVeh = true;
						smallestDistNearVeh = distSqr;
					}
				}
			}
			potentialPos.x += step;
		}
		potentialPos.y += step;
	}

	if (putClose || putNearVeh) {
		if (putClose) {
			SetPosition(posClose);
		} else {
			CVector vehSize = obstacle->GetColModel()->boundingBox.max;
			posNearVeh.z += vehSize.z;
			SetPosition(posNearVeh);
		}
		return true;
	}
	int node = gpThePaths->FindNodeClosestToCoors(vehPos, PATH_PED, 999999.9f, true, false, false, false);
	if (node >= 0) {
		CVector nodePos = gpThePaths->m_pathNodes[node].GetPosition();
		CPedPlacement::FindZCoorForPed(&nodePos, false);
		GetMatrix().SetTranslate(nodePos);
		SetHeading(veh->GetForward().Heading());
		return true;
	}
	return false;
}

bool
CPed::PositionAnyPedOutOfCollision()
{
	int steps = 15;
	float step = 0.5f;
	CVector potentialPos;
	CVector origPos;
	CVector diff;
	CVector posClose;
	CVector posNearVeh;
	int smallestDistClose;
	int smallestDistNearVeh;
	bool putClose = false;
	bool putNearVeh = false;
	CVehicle *veh = NULL;
	smallestDistClose = 999;
	smallestDistNearVeh = 999;
	origPos = GetPosition();
	potentialPos.y = GetPosition().y - step * (steps - 1) * 0.5f;
	potentialPos.z = GetPosition().z;
	for (int yTry = 0; yTry < steps; yTry++) {
		potentialPos.x = GetPosition().x - step * (steps - 1) * 0.5f;
		for (int xTry = 0; xTry < steps; xTry++) {
			CPedPlacement::FindZCoorForPed(&potentialPos, false);
			diff = potentialPos - origPos; // not used
			if (!CWorld::TestSphereAgainstWorld(potentialPos, 0.6f, this, true, false, false, true, false, false)) {
				float distSqr = (potentialPos - GetPosition()).MagnitudeSqr();
				veh = (CVehicle *)CWorld::TestSphereAgainstWorld(
					potentialPos, 0.6f, this, false, true, false, false, false, false);
				if (veh == NULL) {
					if (distSqr < smallestDistClose) {
						posClose = potentialPos;
						putClose = true;
						smallestDistClose = distSqr;
					}
				} else {
					if (distSqr < smallestDistNearVeh) {
						posNearVeh = potentialPos;
						putNearVeh = true;
						smallestDistNearVeh = distSqr;
					}
				}
			}
			potentialPos.x += step;
		}
		potentialPos.y += step;
	}
	if (putClose || putNearVeh) {
		if (putClose) {
			SetPosition(posClose);
		} else {
			CVector vehSize = veh->GetColModel()->boundingBox.max;
			posNearVeh.z += vehSize.z;
			SetPosition(posNearVeh);
		}
		return true;
	}
	return false;
}

bool
CPed::WarpPedToNearLeaderOffScreen()
{
	bool teleported = false;
	if (GetIsOnScreen() || m_leaveCarTimer > CTimer::GetTimeInMilliseconds())
		return false;
	CVector warpToPos = m_leader->GetPosition();
	CVector pos = GetPosition();
	CVector distVec, step, appropriatePos, zCorrectedPos;
	distVec = warpToPos - pos;
	float halfOfDist = distVec.Magnitude() * 0.5f;
	step = distVec * (1.0f / halfOfDist);
	appropriatePos = pos;
	int tryCount = halfOfDist;
	if (tryCount > 10)
		tryCount = 10;
	for (int i = 0; i < tryCount; i++) {
		appropriatePos += step;
		zCorrectedPos = appropriatePos;
		CPedPlacement::FindZCoorForPed(&zCorrectedPos, false);
		bool zIsNear = Abs(zCorrectedPos.z - warpToPos.z) < 3.0f || Abs(zCorrectedPos.z - appropriatePos.z) < 3.0f;
		if (zIsNear) {
			appropriatePos.z = zCorrectedPos.z;
			if (!TheCamera.IsSphereVisible(appropriatePos, 0.6f) &&
				CWorld::GetIsLineOfSightClear(
					appropriatePos, warpToPos, true, true, false, true, false, false, false) &&
				!CWorld::TestSphereAgainstWorld(
					CVector(appropriatePos), 0.6f, this, true, true, false, true, false, false)) {
				teleported = true;
				Teleport(CVector(appropriatePos));
			}
		}
	}
	m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 3000;
	return teleported;
}

bool
CPed::WarpPedToNearEntityOffScreen(CEntity *warpTo)
{
	bool teleported = false;
	if (GetIsOnScreen() || m_leaveCarTimer > CTimer::GetTimeInMilliseconds())
		return false;
	CVector warpToPos = warpTo->GetPosition();
	CVector pos = GetPosition();
	CVector distVec, step, appropriatePos, zCorrectedPos;
	distVec = warpToPos - pos;
	float halfOfDist = distVec.Magnitude() * 0.5f;
	step = distVec * (1.0f / halfOfDist);
	appropriatePos = pos;
	int tryCount = halfOfDist;
	if (tryCount > 10)
		tryCount = 10;
	for (int i = 0; i < tryCount; i++) {
		appropriatePos += step;
		zCorrectedPos = appropriatePos;
		CPedPlacement::FindZCoorForPed(&zCorrectedPos, false);
		bool zIsNear = Abs(zCorrectedPos.z - warpToPos.z) < 3.0f || Abs(zCorrectedPos.z - appropriatePos.z) < 3.0f;
		if (zIsNear) {
			appropriatePos.z = zCorrectedPos.z;
			if (!TheCamera.IsSphereVisible(appropriatePos, 0.6f) &&
				CWorld::GetIsLineOfSightClear(
					appropriatePos, warpToPos, true, true, false, true, false, false, false) &&
				!CWorld::TestSphereAgainstWorld(
					CVector(appropriatePos), 0.6f, this, true, true, false, true, false, false)) {
				teleported = true;
				Teleport(CVector(appropriatePos));
			}
		}
	}
	m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 3000;
	return teleported;
}
