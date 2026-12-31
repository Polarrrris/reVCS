// CRoadBlocks (0x3506f0-0x352158)
#include "formats.h"
#include "types.h"
#include "roadblocks.h"
#include "ped.h"
#include "carctrl.h"
#include "general.h"
#include "modelindices.h"
#include "modelinfo.h"
#include "object.h"
#include "pathfind.h"
#include "pedplacement.h"
#include "playerinfo.h"
#include "streaming.h"
#include "timer.h"
#include "visibility.h"
#include "wanted.h"
#include "world.h"

#define HALFPI (PI / 2.0f)
#define ROADBLOCKDIST (160.0f)

void
CRoadBlocks::Init()
{
	NumRoadBlocks = 0;
	for (int i = 0; i < gpThePaths->m_numCarPathNodes; i++) {
		if (gpThePaths->m_pathNodes[i].bUseInRoadBlock && gpThePaths->m_pathNodes[i].numLinks == 2) {
			if (NumRoadBlocks < NUMROADBLOCKS) {
				RoadBlockNodes[NumRoadBlocks] = i;
				InOrOut[NumRoadBlocks] = true;
				NumRoadBlocks++;
			}
		}
	}
	ClearScriptRoadBlocks();
}

// new in VCS: this was a part of GenerateRoadBlocks. Name ours
#define LINK(n) \
	gpThePaths->m_carPathLinks[gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[node].firstLink + n]]
void
CRoadBlocks::CreateRoadBlockAtNode(int32 node)
{
	float length = Max(LINK(0).numLeftLanes + LINK(0).numRightLanes, LINK(1).numLeftLanes + LINK(1).numRightLanes);
	length = length * 5.0f + 5.0f;
	CVector2D dir;
	CVector forward;
	{
		CVector diff = LINK(1).GetPosition() - LINK(0).GetPosition();
		dir.x = diff.x;
		dir.y = diff.y;
		forward.x = dir.y;
		forward.y = -dir.x;
		forward.z = 0.0f;
	}
	forward.Normalise();
	if (gpThePaths->m_pathNodes[node].HasDivider()) {
		float width = gpThePaths->m_pathNodes[node].GetDividerWidth();
		CreateRoadBlockBetween2Points(gpThePaths->m_pathNodes[node].GetPosition() + (length * 0.5f + width) * forward,
			gpThePaths->m_pathNodes[node].GetPosition() + width * forward);
		CreateRoadBlockBetween2Points(gpThePaths->m_pathNodes[node].GetPosition() - width * forward,
			gpThePaths->m_pathNodes[node].GetPosition() - (length * 0.5f + width) * forward);
	} else {
		CreateRoadBlockBetween2Points(gpThePaths->m_pathNodes[node].GetPosition() + (length * 0.5f) * forward,
			gpThePaths->m_pathNodes[node].GetPosition() - (length * 0.5f) * forward);
	}
}

void
CRoadBlocks::GenerateRoadBlocks()
{
	CMatrix tmp1, tmp2; // unused

	int32 frame = CTimer::GetFrameCounter() & 0xF;
	CVector unused1, unused2;
	CVector2D pos;
	CVector2D dist;
	CVector playerPos3D;
	playerPos3D = FindPlayerCoors();
	CVector2D playerPos(playerPos3D);
	CVehicle *pPlayerVehicle = FindPlayerVehicle();
	int32 end = (frame + 1) * NUMROADBLOCKS / 16;
	int32 count = NumRoadBlocks;
	//! MAYBE: Min(end, count) does not match
	int32 last;
	if (end <= count)
		last = end;
	else
		last = count;
	int32 first = frame * NUMROADBLOCKS / 16;
	for (int32 nRoadblockNode = first; nRoadblockNode < last; nRoadblockNode++) {
		int32 node = RoadBlockNodes[nRoadblockNode];
		gpThePaths->m_pathNodes[node].GetPosition2D(pos);
		dist = pos - playerPos;
		if (dist.MagnitudeSqr() < SQR(ROADBLOCKDIST)) {
			if (!InOrOut[nRoadblockNode]) {
				InOrOut[nRoadblockNode] = true;
				if (pPlayerVehicle &&
					(CGeneral::GetRandomNumber() & 100) <
						CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_RoadblockDensity)
					CreateRoadBlockAtNode(node);
			}
		} else
			InOrOut[nRoadblockNode] = false;
	}

	int32 i = CTimer::GetFrameCounter() & 0xF;
	if (aScriptRoadBlocks[i].m_bInUse) {
		CVector mid;
		mid = (aScriptRoadBlocks[i].m_vInf + aScriptRoadBlocks[i].m_vSup) * 0.5f;
		float distSqr = (mid - FindPlayerCoors()).MagnitudeSqr();
		if (distSqr < SQR(170.0f)) {
			CreateRoadBlockBetween2Points(aScriptRoadBlocks[i].m_vInf, aScriptRoadBlocks[i].m_vSup);
			aScriptRoadBlocks[i].m_bInUse = false;
		}
	}
}

bool
CRoadBlocks::GenerateRoadBlockCopsForCar(CVehicle *pVehicle, int32 roadBlockType)
{
	CMatrix tmp; // unused
	const CVector vecRoadBlockOffets[6] = { CVector(-1.5f, 1.8f, 0.0f), CVector(-1.5f, -1.8f, 0.0f),
		CVector(1.5f, 1.8f, 0.0f), CVector(1.5f, -1.8f, 0.0f), CVector(-1.5f, 0.0f, 0.0f), CVector(1.5f, 0.0f, 0.0f) };
	CEntity *pEntityToAttack;
	if (FindPlayerVehicle())
		pEntityToAttack = FindPlayerVehicle();
	else
		pEntityToAttack = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
	float fRadius = pVehicle->GetBoundRadius() / CModelInfo::GetColModel(MI_POLICE)->boundingSphere.radius;
	for (int32 i = 0; i < 2; i++) {
		CVector posForZ;
		posForZ = *pVehicle * (fRadius * vecRoadBlockOffets[i + 2 * roadBlockType]);
		int32 modelInfoId;
		eCopType copType;
		switch (pVehicle->GetModelIndex()) {
		case MI_ENFORCER:
			copType = COP_SWAT;
			modelInfoId = MI_SWAT;
			break;
		case MI_FBICAR:
			copType = COP_FBI;
			modelInfoId = MI_FBI;
			break;
		case MI_BARRACKS:
			copType = COP_ARMY;
			modelInfoId = MI_ARMY;
			break;
		case MI_POLICEBIKE: // (sic) the model of the bike
			copType = (eCopType)6;
			modelInfoId = MI_POLICEBIKE;
			break;
		default:
			copType = COP_STREET;
			modelInfoId = MI_COP;
			break;
		}
		CCopPed *pCopPed;
		if (CStreaming::HasModelLoaded(modelInfoId)) {
			pCopPed = new CCopPed(copType);
			if (copType == COP_STREET)
				pCopPed->SetCurrentWeapon(WEAPONTYPE_COLT45);
		} else {
			pCopPed = new CCopPed(COP_STREET);
			pCopPed->SetCurrentWeapon(WEAPONTYPE_COLT45);
		}
		CPedPlacement::FindZCoorForPed(&posForZ, false);
		pCopPed->SetPosition(posForZ);
		pCopPed->SetOrientation(0.0f, 0.0f, -HALFPI);
		pCopPed->m_bIsDisabledCop = true;
		pCopPed->SetIdle();
		pCopPed->bKindaStayInSamePlace = true;
		pCopPed->bNotAllowedToDuck = false;
		pCopPed->m_nExtendedRangeTimer = CTimer::GetTimeInMilliseconds() + 10000;
		pCopPed->m_nRoadblockVeh = pVehicle;
		if (pVehicle)
			pVehicle->RegisterReference((CEntity **)&pCopPed->m_nRoadblockVeh);
		if (roadBlockType == 2)
			pCopPed->bCrouchWhenShooting = false;
		else
			pCopPed->bCrouchWhenShooting = true;
		if (pEntityToAttack) {
			pCopPed->SetWeaponLockOnTarget(pEntityToAttack);
			pCopPed->SetAttack(pEntityToAttack);
		}
		pCopPed->SetMyVehicle(pVehicle);
		pCopPed->bCullExtraFarAway = true;
		CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)pCopPed->m_rslObject, 0);
		CWorld::Add(pCopPed);
	}
	return true;
}

void
CRoadBlocks::CreateRoadBlockBetween2Points(CVector point1, CVector point2)
{
	CVector forward, pos, dir, right;
	CMatrix tmp;
	forward = point2 - point1;
	float distBetween = forward.Magnitude();
	pos = (point1 + point2) * 0.5f;
	dir = forward;
	dir.Normalise();
	right.x = dir.y;
	right.y = -dir.x;
	right.z = 0.0f;
	right.Normalise();
	if (DotProduct(FindPlayerCoors() - pos, right) < 0.0f) {
		right.x = -right.x;
		right.y = -right.y;
		right.z = -right.z;
	}

	int16 colliding;
	float angle, offset;
	int32 i;
	int32 vehicleId;
	if (FindPlayerPed()->m_Wanted.AreArmyRequired())
		vehicleId = MI_BARRACKS;
	else if (FindPlayerPed()->m_Wanted.AreFbiRequired())
		vehicleId = MI_FBICAR;
	else
		vehicleId = FindPlayerPed()->m_Wanted.AreSwatRequired() ? MI_ENFORCER : MI_POLICE;
	if (!CStreaming::HasModelLoaded(vehicleId))
		vehicleId = MI_POLICE;

	float fModelRadius = 1.5f * CModelInfo::GetColModel(vehicleId)->boundingSphere.radius + 0.25f;
	const float aOffsets[8] = { 0.0f, -0.25f, 0.25f, -0.5f, 0.5f, -1.0f, 1.0f, 0.0f }; // tried until the place is free
	int32 numRoadblockVehicles = Min((int32)(distBetween / fModelRadius), 6);
	float space = distBetween / numRoadblockVehicles;
	for (i = 0; i < numRoadblockVehicles; i++) {
		offset = distBetween * -0.5f + space * 0.5f + space * i;
		tmp.SetTranslate(0.0f, 0.0f, 0.0f);
		tmp.fx = dir.x;
		tmp.fy = dir.y;
		tmp.fz = dir.z;
		tmp.rx = -dir.y;
		tmp.ry = dir.x;
		tmp.rz = 0.0f;
		tmp.ux = 0.0f;
		tmp.uy = 0.0f;
		tmp.uz = 1.0f;
		angle = ((CGeneral::GetRandomNumber() & 0xFF) - 128.0f) * 0.003f;
		tmp.RotateZ(angle);
		if (CGeneral::GetRandomNumber() & 1)
			tmp.RotateZ(PI);
		CVector testPos;
		for (uint32 j = 0; j < 8; j++) {
			tmp.GetPosition() = pos + (offset + aOffsets[j]) * dir;
			tmp.pz += 0.6f;
			float margin = 0.25f;
			testPos = tmp.GetPosition();
			CWorld::FindObjectsKindaColliding(testPos,
				CModelInfo::GetColModel(vehicleId)->boundingSphere.radius - margin, false, &colliding, 2, nil, false,
				true, true, false, false);
			if (colliding == 0)
				break;
		}
		CAutomobile *pVehicle = new CAutomobile(vehicleId, RANDOM_VEHICLE, true);
		pVehicle->SetStatus(STATUS_ABANDONED);
		tmp.pz += pVehicle->GetHeightAboveRoad() - 0.6f;
		*(CMatrix *)pVehicle = tmp;
		pVehicle->PlaceOnRoadProperly();
		pVehicle->bIsStatic = false;
		pVehicle->UpdateRW();
		pVehicle->m_nDoorLock = CARLOCK_UNLOCKED;
		CCarCtrl::JoinCarWithRoadSystem(pVehicle);
		pVehicle->bIsLocked = false;
		pVehicle->GetAutoPilot()->m_nCarMission = MISSION_NONE;
		pVehicle->GetAutoPilot()->m_nTempAction = TEMPACT_NONE;
		pVehicle->GetAutoPilot()->m_aRoute[0].m_nLane = pVehicle->GetAutoPilot()->m_aRoute[1].m_nLane =
			pVehicle->GetAutoPilot()->m_aRoute[2].m_nLane = pVehicle->GetAutoPilot()->m_aRoute[3].m_nLane = 0;
		pVehicle->GetAutoPilot()->m_nCruiseSpeed = 0;
		pVehicle->GetAutoPilot()->m_fMaxTrafficSpeed = 0.0f;
		pVehicle->bExtendedRange = true;
		if (pVehicle->UsesSiren() && CGeneral::GetRandomNumber() & 1)
			pVehicle->m_bSirenOrAlarm = true;
		if (pVehicle->GetUp().z > 0.94f) {
			CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)pVehicle->m_rslObject, 0);
			CWorld::Add(pVehicle);
			pVehicle->bCreateRoadBlockPeds = true;
			if (DotProduct(pVehicle->GetRight(), pVehicle->GetPosition() - FindPlayerCoors()) < 0.0f)
				pVehicle->m_nRoadblockType = 0;
			else
				pVehicle->m_nRoadblockType = 1;
			pVehicle->m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + 7000;
		} else
			delete pVehicle;
	}

	int32 numBarriers = distBetween * 0.25f;
	float barrierSpace = distBetween / (numBarriers - 0.5f);
	CStreaming::RequestModel(gpModelIndices->MI_ROADWORKBARRIER1, STREAMFLAGS_DONT_REMOVE, "Road Block");
	if (CStreaming::HasModelLoaded(gpModelIndices->MI_ROADWORKBARRIER1)) {
		for (i = 0; i < numBarriers; i++) {
			offset = distBetween * -0.5f + barrierSpace * 0.25f + barrierSpace * (numBarriers - i - 1);
			tmp.SetTranslate(0.0f, 0.0f, 0.0f);
			tmp.fx = dir.x;
			tmp.fy = dir.y;
			tmp.fz = dir.z;
			tmp.rx = -dir.y;
			tmp.ry = dir.x;
			tmp.rz = 0.0f;
			tmp.ux = 0.0f;
			tmp.uy = 0.0f;
			tmp.uz = 1.0f;
			angle = ((CGeneral::GetRandomNumber() & 0xFF) - 128.0f) * 0.003f;
			tmp.RotateZ(angle);
			tmp.GetPosition() = pos + offset * dir + right * 5.0f;
			tmp.px += (CGeneral::GetRandomNumber() & 0xF) * 0.1f;
			tmp.py += (CGeneral::GetRandomNumber() & 0xF) * 0.1f;
			bool found;
			tmp.pz = CWorld::FindGroundZFor3DCoord(tmp.px, tmp.py, tmp.pz + 2.0f, &found);
			if (found) {
				tmp.pz -= CModelInfo::GetColModel(gpModelIndices->MI_ROADWORKBARRIER1)->boundingBox.min.z;
				CVector testPos(tmp.GetPosition());
				float radius = CModelInfo::GetColModel(gpModelIndices->MI_ROADWORKBARRIER1)->boundingSphere.radius;
				CWorld::FindObjectsKindaColliding(
					testPos, radius, false, &colliding, 2, nil, false, true, true, false, false);
				if (colliding == 0) {
					CObject *pObject = new CObject(gpModelIndices->MI_ROADWORKBARRIER1, true);
					*(CMatrix *)pObject = tmp;
					pObject->ObjectCreatedBy = TEMP_OBJECT;
					pObject->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 600000;
					CWorld::Add(pObject);
				}
			}
		}
	}
}

void
CRoadBlocks::ClearScriptRoadBlocks()
{
	for (int i = 0; i < NUM_SCRIPT_ROADBLOCKS; i++)
		aScriptRoadBlocks[i].m_bInUse = false;
}

CScriptRoadblock CRoadBlocks::aScriptRoadBlocks[NUM_SCRIPT_ROADBLOCKS];
int16 CRoadBlocks::NumRoadBlocks;
int16 CRoadBlocks::RoadBlockNodes[NUMROADBLOCKS];
uint8 CRoadBlocks::InOrOut[NUMROADBLOCKS];
