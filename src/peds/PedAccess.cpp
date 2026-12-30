// CPed, second part: access to the members and the state (0x218400 to 0x219F08), new in VCS. Functions in the order of
// the original. Names ours except where the caller in Vice City has the member itself. With gbPathSeekForAll the way of
// the ped is kept in m_seek
#include "ped.h"
#include "seektarget.h"
#include "pedfight.h"
#include "animation.h"
#include "vehicle.h"
#include "pathfind.h"
#include "world.h"
#include "general.h"
#include "game.h"
#include "entityext.h"
#include "population.h"

void
CPed::SetSeekTarget(CEntity *target)
{
	if (m_pSeekTarget)
		m_pSeekTarget->CleanUpOldReference(&m_pSeekTarget);
	m_pSeekTarget = target;
	if (target) {
		SetPathDirTo(target->GetPosition());
		if (m_pSeekTarget)
			m_pSeekTarget->RegisterReference(&m_pSeekTarget);
	}
	if (gbPathSeekForAll && target == NULL)
		m_seek.Clear();
}

void
CPed::SetDistanceToCountSeekDone(float distance)
{
	m_distanceToCountSeekDone = distance;
	if (gbPathSeekForAll) {
		CSeekTargetEntity target(this);
		m_seek.m_nDoneDistance = distance / target.GetRadius() * 4.0f;
	}
}

void
CPed::SetSeekPos(const CVector &pos)
{
	m_vecSeekPos = pos;
	SetPathDirTo(pos);
	if (gbPathSeekForAll) {
		if (pos.x != 0.0f || pos.y != 0.0f) {
			CPedSeek *seek = &m_seek;
			if (seek->m_nKind) {
				CVector nextPos = seek->GetPos();
				CVector targetPos = seek->GetTargetPos();
			}
		} else
			m_seek.Clear();
	}
}

void
CPed::SetFleeFrom(CEntity *entity)
{
	if (m_fleeFrom)
		m_fleeFrom->CleanUpOldReference(&m_fleeFrom);
	m_fleeFrom = entity;
	if (entity)
		entity->RegisterReference(&m_fleeFrom);
	if (gbPathSeekForAll && entity == NULL)
		m_seek.Clear();
}

void
CPed::SetFleeFromPos(const CVector2D &pos)
{
	m_fleeFromPos.x = pos.x;
	m_fleeFromPos.y = pos.y;
	if (gbPathSeekForAll && pos.x == 0.0f && pos.y == 0.0f)
		m_seek.Clear();
}

void
CPed::SetNextPathNode(CPathNode *node)
{
	m_pNextPathNode = node;
	if (gbPathSeekForAll && node == NULL)
		m_seek.Clear();
}

void
CPed::SetThreatEntity(CEntity *entity)
{
	if (m_threatEntity)
		m_threatEntity->CleanUpOldReference(&m_threatEntity);
	m_threatEntity = entity;
	if (entity)
		entity->RegisterReference(&m_threatEntity);
}

void
CPed::SetEventOrThreat(const CVector2D &pos)
{
	m_eventOrThreat.x = pos.x;
	m_eventOrThreat.y = pos.y;
}

void
CPed::ClearNextPathNode()
{
	m_pNextPathNode = NULL;
}

bool
CPed::HasNextPathNode()
{
	if (gbPathSeekForAll)
		return !m_seek.IsFinished();
	return m_pNextPathNode != NULL;
}

void
CPed::GetNextPathNodePos(CVector2D &pos)
{
	if (gbPathSeekForAll)
		pos = CVector2D(m_seek.GetPos());
	else
		m_pNextPathNode->GetPosition2D(pos);
}

void
CPed::GetNextPathNodePos(CVector &pos)
{
	if (gbPathSeekForAll)
		pos = m_seek.GetPos();
	else
		m_pNextPathNode->GetPosition(pos);
}

void
CPed::SetPathNodeTimer(uint32 time)
{
	m_pathNodeTimer = time;
}

uint32
CPed::GetPathNodeTimer()
{
	return m_pathNodeTimer;
}

CVector
CPed::GetFollowPathDestPos()
{
	if (gbPathSeekForAll)
		return m_seek.GetPos();
	return m_followPathDestPos;
}

void
CPed::SetFollowPathDestPos(const CVector &pos)
{
	if (!gbPathSeekForAll)
		m_followPathDestPos = pos;
}

CEntity *
CPed::GetSeekTarget()
{
	if (gbPathSeekForAll)
		return m_seek.GetTarget();
	return m_pSeekTarget;
}

CVector
CPed::GetSeekPos()
{
	if (gbPathSeekForAll)
		return m_seek.GetTargetPos();
	return m_vecSeekPos;
}

CEntity *
CPed::GetFleeFrom()
{
	if (gbPathSeekForAll)
		return m_seek.GetTarget();
	return m_fleeFrom;
}

CVector2D
CPed::GetFleeFromPos()
{
	if (gbPathSeekForAll)
		return CVector2D(m_seek.GetTargetPos());
	return m_fleeFromPos;
}

void
CPed::SetSeekPosFromTarget()
{
	if (!gbPathSeekForAll)
		m_vecSeekPos = m_pSeekTarget->GetPosition();
}

CEntity *
CPed::GetThreatEntity()
{
	return m_threatEntity;
}

CVector2D
CPed::GetEventOrThreat()
{
	return m_eventOrThreat;
}

void
CPed::SetFollowPathWalkAroundEnt(CEntity *entity)
{
	if (m_followPathWalkAroundEnt)
		m_followPathWalkAroundEnt->CleanUpOldReference(&m_followPathWalkAroundEnt);
	m_followPathWalkAroundEnt = entity;
	if (entity)
		entity->RegisterReference(&m_followPathWalkAroundEnt);
}

CEntity *
CPed::GetFollowPathWalkAroundEnt()
{
	if (gbPathSeekForAll)
		return NULL;
	return m_followPathWalkAroundEnt;
}

CVector
CPed::GetNextPathNodeOffsetPos()
{
	if (gbPathSeekForAll)
		return m_seek.GetPos();
	return CPathFind::TakeWidthIntoAccountForWandering(m_pNextPathNode, m_randomSeed);
}

CVector2D
CPed::GetFollowPathNodePos()
{
	if (gbPathSeekForAll)
		return CVector2D(m_seek.GetPos());
	return CVector2D(m_pathNodesToGo[m_nCurPathNodeId]->GetPosition());
}

void
CPed::SetSeekPosFromFollowPathNode()
{
	if (!gbPathSeekForAll) {
		CVector2D pos = GetFollowPathNodePos();
		SetSeekPos(CVector(pos.x, pos.y, GetPosition().z));
	}
}

bool
CPed::NextPathNodeCrossesRoad()
{
	if (gbPathSeekForAll)
		return m_seek.CrossesRoad();
	if (m_pLastPathNode && m_pNextPathNode && m_pLastPathNode != m_pNextPathNode &&
		gpThePaths->TestCrossesRoad(m_pLastPathNode, m_pNextPathNode))
		return true;
	return false;
}

bool
CPed::NextPathNodeHasTrafficLight()
{
	if (gbPathSeekForAll)
		return m_seek.HasTrafficLight();
	if (m_pLastPathNode && m_pNextPathNode && m_pLastPathNode != m_pNextPathNode &&
		gpThePaths->TestForPedTrafficLight(m_pLastPathNode, m_pNextPathNode))
		return true;
	return false;
}

void
CPed::SetLastPathNodeFromNext()
{
	if (!gbPathSeekForAll)
		m_pLastPathNode = m_pNextPathNode;
}

void
CPed::unk_218e38(CPathNode *node)
{
}

void
CPed::unk_218e40(CPathNode *node)
{
}

bool
CPed::IsNextPathNodeOther(CPathNode *node)
{
	if (gbPathSeekForAll)
		return false;
	if (m_pNextPathNode == NULL || m_pNextPathNode == node || m_pNextPathNode == m_pLastPathNode)
		return true;
	return false;
}

bool
CPed::FindNextWanderNode(uint8 oldDir, uint8 *newDir, bool skateable)
{
	if (gbPathSeekForAll)
		*newDir = 0;
	else {
		gpThePaths->FindNextNodeWandering(
			PATH_PED, GetPosition(), &m_pLastPathNode, &m_pNextPathNode, oldDir, newDir, skateable);
		if (!m_pNextPathNode)
			return false;
	}
	return true;
}

void
CPed::SetFollowPathAbortDist(float dist)
{
	if (gbPathSeekForAll)
		m_seek.SetDistances(dist, dist + 2.0f);
	else
		m_followPathAbortDist = dist;
}

float
CPed::GetFollowPathAbortDist()
{
	if (gbPathSeekForAll)
		return m_seek.m_nDistance;
	return m_followPathAbortDist;
}

bool
CPed::IsFollowPathFinished()
{
	if (gbPathSeekForAll)
		return m_seek.IsFinished();
	return m_nNumPathNodes == 0 || m_nCurPathNodeId >= m_nNumPathNodes || m_pathNodesToGo[m_nCurPathNodeId] == NULL;
}

void
CPed::SetFollowPathReached()
{
	if (gbPathSeekForAll)
		m_seek.SetReached();
}

void
CPed::SetSeekPosFromNextPathNode(float z)
{
	if (!gbPathSeekForAll) {
		CVector pos = GetNextPathNodeOffsetPos();
		pos.z += z;
		SetSeekPos(pos);
	}
}

void
CPed::SetPedInObjective(CPed *ped)
{
	if (gbPathSeekForAll)
		SetSeekTarget(ped);
	m_pedInObjective = ped;
}

void
CPed::SetLastPedState(PedState state)
{
	m_nLastPedState = state;
}

bool
CPed::CanBeInterrupted()
{
	bool result = false;
	if (GetPedState() != PED_FIGHT || !GetFight(this)->GetFightMove().CannotBeInterrupted())
		result = true;
	return result;
}

void
CPed::ChooseWalkAroundSide()
{
	bWalkAroundLeft = CGeneral::GetRandomNumberInRange(0, 2) == 0;
}

int32
CPed::WrapPathDir(int32 dir)
{
	if (dir >= 8)
		return 0;
	if (dir < 0)
		return 7;
	return dir;
}

void
CPed::TurnPathDir()
{
	int32 dir;
	if (bWalkAroundLeft)
		dir = WrapPathDir(m_nWalkAroundDir + 1);
	else
		dir = WrapPathDir(m_nWalkAroundDir - 1);
	m_nWalkAroundDir = dir;
}

void
CPed::TurnPathDirBack()
{
	int32 dir;
	if (bWalkAroundLeft)
		dir = WrapPathDir(m_nWalkAroundDir - 1);
	else
		dir = WrapPathDir(m_nWalkAroundDir + 1);
	m_nWalkAroundDir = dir;
}

bool
CPed::IsLyingOnGround()
{
	if (IsDead())
		return false;
	if (GetPedState() == PED_ARRESTED)
		return true;
	if (GetPedState() != PED_FALL)
		return false;
	return bFallenDown && !bGetUpAnimStarted;
}

void
CPed::SetPedState(PedState state)
{
	if (state == m_nPedState)
		return;
	switch (m_nPedState) {
	case PED_UNK_44: LeaveGrip(); break;
	case PED_FOLLOW_PATH:
		if (m_followPathTargetEnt) {
			m_followPathTargetEnt->CleanUpOldReference(&m_followPathTargetEnt);
			m_followPathTargetEnt = NULL;
		}
		ClearFollowPath();
		break;
	}
	if (state == PED_UNK_50)
		SetLastPedState(PED_UNK_50);
	if (state == PED_FIGHT)
		GetFight(this)->Start(this);
	m_nPedState = state;
	SetMoveAnim();
}

void
CPed::SetVehicleAnim(CAnimBlendAssociation *anim)
{
	m_pVehicleAnim = anim;
	if (anim) {
		m_nVehicleAnimGroup = anim->groupId;
		m_nVehicleAnimId = anim->animId;
	}
}

CAnimBlendAssociation *
CPed::GetVehicleAnim()
{
	return m_pVehicleAnim;
}

void
CPed::SetObstacle(const tPlayerTarget &target)
{
	if (m_obstacle.m_pEntity)
		m_obstacle.m_pEntity->CleanUpOldReference(&m_obstacle.m_pEntity);
	m_obstacle = target;
	if (m_obstacle.m_pEntity)
		m_obstacle.m_pEntity->RegisterReference(&m_obstacle.m_pEntity);
}

void
CPed::SetCharCreatedBy(uint32 createdBy)
{
	if (createdBy == CharCreatedBy)
		return;
	if (createdBy == MISSION_CHAR)
		CPopulation::ms_nTotalMissionPeds++;
	else if (CharCreatedBy == MISSION_CHAR)
		CPopulation::ms_nTotalMissionPeds--;
	CharCreatedBy = createdBy;
}

void
CPed::SetMyVehicle(CVehicle *vehicle)
{
	if (vehicle == m_pMyVehicle)
		return;
	CVehicle *oldVehicle = m_pMyVehicle;
	if (oldVehicle && vehicle) {
		if (oldVehicle->pDriver == this)
			oldVehicle->RemoveDriver();
		else
			oldVehicle->RemovePassenger(this);
		if (m_pMyVehicle)
			m_pMyVehicle->CleanUpOldReference((CEntity **)&m_pMyVehicle);
		m_pMyVehicle = NULL;
	}
	if (m_pMyVehicle)
		m_pMyVehicle->CleanUpOldReference((CEntity **)&m_pMyVehicle);
	m_pMyVehicle = vehicle;
	if (vehicle)
		vehicle->RegisterReference((CEntity **)&m_pMyVehicle);
}

void
CPed::SetCarInObjective(CVehicle *vehicle)
{
	if (m_carInObjective)
		m_carInObjective->CleanUpOldReference((CEntity **)&m_carInObjective);
	m_carInObjective = vehicle;
	if (vehicle)
		vehicle->RegisterReference((CEntity **)&m_carInObjective);
}

void
CPed::StopFight(CEntity *)
{
	if (!Fleeing() && !GetFight(this)->GetFightMove().bCannotBeInterrupted && GetPedState() == PED_FIGHT) {
		GetFight(this)->SetOpponent(this, nil, true);
		SetIdle();
	}
}

void
CPed::TalkInFight()
{
	if (GetFight(this)->m_opponent && GetFight(this)->m_opponent->IsPed()) {
		CPed *opponent = (CPed *)GetFight(this)->m_opponent;
		bool dead = opponent->DyingOrDead();
		if ((FindPlayerPed() == this || FindPlayerPed() == opponent) && !dead)
			Say(SOUND_PED_ATTACK);
	}
}

// A ped in a fight is put back when one of its spheres is in a wall: to the last place where the feet were free, or
// where all of it was
void
CPed::KeepFightOutOfWalls()
{
	if (m_nPedState == PED_FIGHT || GetFight(this)->m_opponent) {
		CEntity *hit = NULL;
		int32 sphere = FindCollidingSphere(&hit);
		if (hit && hit != m_pMyVehicle && m_nPedState != PED_DRIVING && !InVehicle()) {
			if (sphere >= 3) {
				if (GetFight(this)->bIsHolding)
					SetTranslateOnly(m_vecLastHoldPosOutOfWalls);
				else
					m_vecLastPosOutOfWalls = GetPosition();
			} else {
				if (GetFight(this)->bIsHolding)
					SetTranslateOnly(m_vecLastHoldPosOutOfWalls);
				else
					SetTranslateOnly(m_vecLastPosOutOfWalls);
			}
			return;
		}
	}
	m_vecLastPosOutOfWalls = GetPosition();
	m_vecLastHoldPosOutOfWalls = GetPosition();
}

CSector *
CPed::WaitForCollision()
{
	if (m_attachedTo)
		return NULL;
	return CPhysical::WaitForCollision();
}

void
CPed::RemoveUnloadedAnims()
{
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend((RslElementGroup *)m_rslObject);
	CAnimBlendAssociation *assoc = (CAnimBlendAssociation *)data->link.next;
	while (assoc) {
		CAnimBlock *block = CAnimManager::Instance()->GetGroup(assoc->groupId)->animBlock;
		if (block == NULL || !block->isLoaded) {
			assoc->Remove();
			assoc = (CAnimBlendAssociation *)data->link.next;
		} else
			assoc = assoc->next;
	}
}

void
CPed::SetInVehicle(bool)
{
}

bool
CPed::IsInVehicleState()
{
	switch (GetPedState()) {
	case PED_ATTACK:
	case 22: return m_pMyVehicle && m_pMyVehicle->IsPassenger(this);
	case 65: return m_objective != OBJECTIVE_LEAVE_CAR && m_objective != 38;
	case 50:
	case 51:
	case 55:
	case 57:
	case 58:
	case 60:
	case 63:
	case 69: return true;
	}
	return false;
}

bool
CPed::InVehicle()
{
	bool result;
	if (m_pMyVehicle)
		result = IsInVehicleState();
	else
		result = false;
	return result;
}

bool
CPed::unk_219d80()
{
	if (CGame::nastyGame)
		return true;
	if (GetPedType() == PEDTYPE_GANG1 || GetPedType() == PEDTYPE_GANG2 || GetPedType() == PEDTYPE_GANG3 ||
		GetPedType() == PEDTYPE_GANG6 || GetPedType() == PEDTYPE_GANG7 || GetPedType() == PEDTYPE_GANG9)
		return true;
	else
		return false;
}

bool
IsBikerGang(ePedType type)
{
	return type == PEDTYPE_GANG4;
}

void
CPed::MoveToRootBone()
{
	RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject);
	int32 index = RslTAnimIDGetIndex(tree, m_pFrames[PED_MID]->nodeID);
	RslMatrix *mat = &RslTAnimTreeGetMatrixArray(tree)[index];
	CMatrix matrix(mat, false);
	CVector pos = matrix.GetPosition();
	pos.z = GetPosition().z;
	SetTranslateOnly(pos.x, pos.y, pos.z);
}

void
CPed::RemoveFromVehicle(PedState state)
{
	if (m_pMyVehicle) {
		if (m_pMyVehicle->pDriver == this) {
			m_pMyVehicle->RemoveDriver();
			CVehicleDoorInfo door(m_pMyVehicle, CAR_DOOR_LF);
		} else {
			m_pMyVehicle->RemovePassenger(this);
			if (m_pMyVehicle->GetPassenger(0) == this)
				CVehicleDoorInfo door(m_pMyVehicle, CAR_DOOR_RF);
			if (m_pMyVehicle->GetPassenger(1) == this)
				CVehicleDoorInfo door(m_pMyVehicle, CAR_DOOR_LR);
			if (m_pMyVehicle->GetPassenger(2) == this)
				CVehicleDoorInfo door(m_pMyVehicle, CAR_DOOR_RR);
		}
		SetPedState(state);
		SetMyVehicle(NULL);
	}
}

void
CPed::unk_219ff8()
{
}

bool
CPed::IsFreeToAttack(CPed *victim)
{
	if (m_nPedType == PEDTYPE_COP)
		return true;
	if (CharCreatedBy == MISSION_CHAR && bIsFreeToAttack)
		return true;
	bool notMelee = !GetWeapon()->IsTypeMelee();
	if (notMelee)
		return true;
	if (!victim->IsPlayer())
		return true;
	for (int i = 0; i < victim->m_numNearPeds; i++) {
		CPed *ped = victim->m_nearPeds[i];
		if (ped) {
			CVector dist = ped->GetPosition() - victim->GetPosition();
			if (dist.MagnitudeSqr() < 900.0f && ped->GetWeapon() && ped->GetWeapon()->IsTypeGun() &&
				ped->m_pPointGunAt == victim)
				return false;
		}
	}
	return true;
}

AssocGroupId
CPed::GetGroupForWeapon()
{
	CWeapon *weapon = GetWeapon();
	if (weapon->GetWeaponType() == WEAPONTYPE_ROCKETLAUNCHER)
		return ASSOCGRP_PLAYERROCKET;
	if (weapon->GetWeaponType() == WEAPONTYPE_COLT45 || weapon->GetWeaponType() == WEAPONTYPE_PYTHON ||
		weapon->GetWeaponType() == WEAPONTYPE_TEC9 || weapon->GetWeaponType() == WEAPONTYPE_UZI ||
		weapon->GetWeaponType() == WEAPONTYPE_SILENCED_INGRAM || weapon->GetWeaponType() == WEAPONTYPE_MP5 ||
		weapon->GetWeaponType() == WEAPONTYPE_GOLFCLUB || weapon->GetWeaponType() == WEAPONTYPE_KATANA ||
		weapon->GetWeaponType() == WEAPONTYPE_BASEBALLBAT || weapon->GetWeaponType() == WEAPONTYPE_MACHETE)
		return ASSOCGRP_PLAYER1ARMED;
	if (weapon->GetWeaponType() == WEAPONTYPE_CHAINSAW || weapon->GetWeaponType() == WEAPONTYPE_FLAMETHROWER ||
		weapon->GetWeaponType() == WEAPONTYPE_MINIGUN)
		return ASSOCGRP_PLAYERCHAINSAW;
	if (weapon->IsType2Handed())
		return ASSOCGRP_PLAYER2ARMED;
	return ASSOCGRP_PLAYER;
}

// False when the other ped is in the air high above this one
bool
CPed::CanReach(CPed *other) // 0x21A158
{
	return other->IsNotFlyingAbove(GetMatrix().pz);
}
