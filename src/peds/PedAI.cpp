// PedAI.cpp. Follows Vice City, adapted to the LCS code; state of every function: notes/progress.md
#include "ped.h"
#include "pedfight.h"
#include "animation.h"
#include "modelinfo.h"
#include "world.h"
#include "routenode.h"
#include "vehicle.h"
#include "object.h"
#include "general.h"
#include "netped.h"
#include "timer.h"
#include "pools.h"
#include "streaming.h"
#include "camera.h"
#include "pedvehicleanims.h"
#include "dmaudio.h"
#include "surface.h"
#include "weather.h"
#include "stats.h"
#include "pad.h"
#include "pathfind.h"
#include "population.h"
#include "fire.h"
#include "pickups.h"
#include "phones.h"
#include "accident.h"
#include "explosion.h"
#include "particle.h"
#include "script.h"
#include "carctrl.h"
#include "radar.h"
#include "waterlevel.h"
#include "pointlights.h"
#include "shotinfo.h"
#include "bulletinfo.h"
#include "projectileinfo.h"
#include "darkel.h"
#include "pedplacement.h"
#include "particleobject.h"
#include "glass.h"
#include "carai.h"
#include "collision.h"
#include "coronas.h"
#include "shadows.h"
#include "timecycle.h"
#include "effect2d.h"
#include "pedattractor.h"
#include "pedmisc.h"
#include "render.h"
#include "trafficlights.h"
#include "clock.h"
#include "zones.h"
#include "garages.h"
// whether the ped sits on passenger seat n of the vehicle
static inline bool
IsPassengerNo(CPed *ped, int32 n)
{
	return ped == ped->m_pMyVehicle->GetPassenger(n);
}
bool unk_199bb8(); // 0x199BB8: TheCamera.m_WideScreenOn, a function without this
// variables of this file (read through $gp)
CPedAnimInfo *PedAnimInfo = NULL; // 0x4883A8
int16 nEnterCarRangeMultiplier = 1; // 0x4883AC
float fGetInBlendTime = 0.5f; // 0x4883B0, name ours
float fJackedBlendTime = 0.3f; // 0x4883B4, name ours

void
CPed::SetObjectiveTimer(uint32 time)
{
	if (time != 0) {
		if (m_objectiveTimer < CTimer::GetTimeInMilliseconds())
			m_objectiveTimer = CTimer::GetTimeInMilliseconds() + time;
	} else
		m_objectiveTimer = 0;
}

void
CPed::SetStoredObjective()
{
	if (m_prevObjective == GetObjective())
		return;
	switch (GetObjective()) {
	case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
	case OBJECTIVE_KILL_CHAR_ON_FOOT:
	case OBJECTIVE_KILL_CHAR_ANY_MEANS:
	case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
	case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
	case OBJECTIVE_GOTO_CHAR_ON_FOOT:
	case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
	case OBJECTIVE_HASSLE_CHAR:
	case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
	case OBJECTIVE_LEAVE_CAR:
	case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
	case OBJECTIVE_ENTER_CAR_AS_DRIVER:
	case OBJECTIVE_GOTO_AREA_ON_FOOT:
	case OBJECTIVE_RUN_TO_AREA:
	case OBJECTIVE_GOTO_SEAT_ON_FOOT:
	case OBJECTIVE_GOTO_ATM_ON_FOOT:
	case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
	case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
	case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
	case OBJECTIVE_SPRINT_TO_AREA:
	case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT: return;
	default: m_prevObjective = m_objective;
	}
}

void
CPed::ForceStoredObjective(eObjective objective)
{
	if (objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
		switch (GetObjective()) {
		case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
		case OBJECTIVE_HASSLE_CHAR:
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
		case OBJECTIVE_GOTO_AREA_ON_FOOT:
		case OBJECTIVE_RUN_TO_AREA:
		case OBJECTIVE_GOTO_SEAT_ON_FOOT:
		case OBJECTIVE_GOTO_ATM_ON_FOOT:
		case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
		case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
		case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
		case OBJECTIVE_SPRINT_TO_AREA:
		case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT: return;
		default: break;
		}
	}
	m_prevObjective = m_objective;
}

bool
CPed::IsTemporaryObjective(eObjective objective)
{
	if (objective == OBJECTIVE_LEAVE_CAR || objective == OBJECTIVE_SET_LEADER ||
		objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER ||
		objective == OBJECTIVE_LEAVE_CAR_AND_DIE)
		return true;
	return false;
}

void
CPed::SetObjective(eObjective newObj)
{
	if (m_carInObjective)
		m_carInObjective->bUnk268_1 = false;
	if (GetPedState() == PED_DIE || GetPedState() == PED_DEAD)
		return;
	if (m_attachedTo)
		return;
	if (newObj == OBJECTIVE_NONE) {
		switch (GetObjective()) {
		case OBJECTIVE_LEAVE_CAR:
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
		case OBJECTIVE_LEAVE_CAR_AND_DIE:
			if (!IsPedInControl() && !IsPlayer()) {
				bStartWanderPathOnFoot = true;
				return;
			}
		// fall through
		//! GUESS: a third case value above 38 must exist here (shape of the tree), which one is a guess
		case OBJECTIVE_FLEE_CAR:
		default:
			m_objective = newObj;
			m_prevObjective = OBJECTIVE_NONE;
			return;
		}
	}
	if (m_prevObjective == newObj && newObj != OBJECTIVE_NONE)
		return;
	SetObjectiveTimer(0);
	if (GetObjective() == newObj)
		return;
	if (IsTemporaryObjective(GetObjective()))
		m_prevObjective = newObj;
	else {
		if (GetObjective() != newObj)
			SetStoredObjective();
		m_objective = newObj;
	}
	bObjectiveCompleted = false;
	switch (newObj) {
	case OBJECTIVE_HAIL_TAXI:
		m_nWaitTimer = 0;
		SetIdle();
		SetMoveState(PEDMOVE_STILL);
		break;
	case OBJECTIVE_NONE: m_prevObjective = OBJECTIVE_NONE; break;
	case OBJECTIVE_WAIT_ON_FOOT:
	case OBJECTIVE_WAIT_ON_FOOT_FOR_COP:
	case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
	case OBJECTIVE_GUARD_SPOT:
	case OBJECTIVE_GUARD_AREA:
	case OBJECTIVE_WAIT_IN_CAR:
	case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT:
	case OBJECTIVE_KILL_CHAR_ON_FOOT:
	case OBJECTIVE_KILL_CHAR_ANY_MEANS:
	case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
	case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
	case OBJECTIVE_GOTO_CHAR_ON_FOOT:
	case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
	case OBJECTIVE_HASSLE_CHAR:
	case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
	case OBJECTIVE_LEAVE_CAR:
	case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
	case OBJECTIVE_ENTER_CAR_AS_DRIVER:
	case OBJECTIVE_FOLLOW_CAR_IN_CAR:
	case OBJECTIVE_FIRE_AT_OBJECT_FROM_VEHICLE:
	case OBJECTIVE_DESTROY_OBJECT:
	case OBJECTIVE_DESTROY_CAR:
	case OBJECTIVE_GOTO_AREA_ANY_MEANS:
	case OBJECTIVE_GOTO_AREA_ON_FOOT:
	case OBJECTIVE_RUN_TO_AREA:
	case OBJECTIVE_GOTO_AREA_IN_CAR:
	case OBJECTIVE_FOLLOW_CAR_ON_FOOT_WITH_OFFSET:
	case OBJECTIVE_GUARD_ATTACK:
	case OBJECTIVE_SET_LEADER:
	case OBJECTIVE_FOLLOW_ROUTE:
	case OBJECTIVE_SOLICIT_VEHICLE:
	case OBJECTIVE_CATCH_TRAIN:
	case OBJECTIVE_BUY_ICE_CREAM:
	case OBJECTIVE_STEAL_ANY_CAR:
	case OBJECTIVE_STEAL_ANY_MISSION_CAR:
	case OBJECTIVE_MUG_CHAR:
	case OBJECTIVE_LEAVE_CAR_AND_DIE:
	case OBJECTIVE_GOTO_SEAT_ON_FOOT:
	case OBJECTIVE_GOTO_ATM_ON_FOOT:
	case OBJECTIVE_FLEE_CAR:
	case OBJECTIVE_SUN_BATHE:
	case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
	case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
	case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
	case OBJECTIVE_AIM_GUN_AT:
	case OBJECTIVE_WANDER:
	case OBJECTIVE_WAIT_ON_FOOT_AT_SHELTER:
	case OBJECTIVE_SPRINT_TO_AREA:
	case OBJECTIVE_KILL_CHAR_ON_BOAT:
	case OBJECTIVE_SOLICIT_FOOT:
	case OBJECTIVE_WAIT_ON_FOOT_AT_BUS_STOP:
	case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT:
	case OBJECTIVE_WAIT_ON_FOOT_AT_ICE_CREAM_VAN:
	default: break;
	}
}

void
CPed::SetObjective(eObjective newObj, void *entity)
{
	if (entity == NULL || GetPedState() == PED_DIE || GetPedState() == PED_DEAD || GetPedState() == (PedState)32 ||
		GetFight(this)->bIsHeld)
		return;
	if (m_prevObjective == newObj && newObj != OBJECTIVE_NONE)
		return;
	if (entity == (void *)this)
		return;
	if (m_attachedTo && newObj != OBJECTIVE_KILL_CHAR_ON_FOOT && newObj != OBJECTIVE_KILL_CHAR_ANY_MEANS &&
		newObj != OBJECTIVE_DESTROY_OBJECT && newObj != OBJECTIVE_DESTROY_CAR)
		return;
	if (GetObjective() == newObj) {
		switch (newObj) {
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
		case OBJECTIVE_DESTROY_CAR:
		case OBJECTIVE_SOLICIT_VEHICLE:
		case OBJECTIVE_BUY_ICE_CREAM:
			if ((void *)m_carInObjective == entity)
				return;
			if (newObj == OBJECTIVE_BUY_ICE_CREAM && bBoughtIceCream)
				return;
			break;
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
		case OBJECTIVE_KILL_CHAR_ANY_MEANS:
		case OBJECTIVE_KILL_CHAR_ON_BOAT:
			if ((void *)m_pedInObjective == entity)
				return;
			if (CTimer::GetTimeInMilliseconds() < m_shootTimer && m_pedInObjective &&
				CanSeeEntity(m_pedInObjective, DEGTORAD(60.0f)))
				return;
			break;
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
		case OBJECTIVE_HASSLE_CHAR:
		case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
		case OBJECTIVE_GOTO_AREA_ANY_MEANS:
		case OBJECTIVE_GUARD_ATTACK:
		case OBJECTIVE_SOLICIT_FOOT:
			if ((void *)m_pedInObjective == entity)
				return;
			if (bFollowsWayOnGrid)
				ClearFollowPath();
			break;
		case OBJECTIVE_SET_LEADER:
			if ((void *)m_leader == entity)
				return;
			break;
		case OBJECTIVE_AIM_GUN_AT:
			if ((void *)m_pedInObjective == entity)
				return;
			break;
		case OBJECTIVE_DESTROY_OBJECT:
			if ((void *)m_pPointGunAt == entity)
				return;
			break;
		case OBJECTIVE_LEAVE_CAR:
		case OBJECTIVE_LEAVE_CAR_AND_DIE:
		case OBJECTIVE_FLEE_CAR: return;
		case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT:
		default: break;
		}
	} else {
		switch (newObj) {
		case OBJECTIVE_LEAVE_CAR:
		case OBJECTIVE_LEAVE_CAR_AND_DIE:
			if (!InVehicle())
				return;
			break;
		//! GUESS: a third case value below 16, which one is a guess
		case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT:
		default: break;
		}
	}
	bObjectiveCompleted = false;
	ClearPointGunAt();
	SetObjectiveTimer(0);
	if (IsTemporaryObjective(GetObjective()) && !IsTemporaryObjective(newObj))
		m_prevObjective = newObj;
	else {
		if (GetObjective() != newObj) {
			if (IsTemporaryObjective(newObj))
				ForceStoredObjective(newObj);
			else
				SetStoredObjective();
		}
		m_objective = newObj;
	}
	switch (newObj) {
	case OBJECTIVE_DESTROY_OBJECT: SetWeaponLockOnTarget((CEntity *)entity); break;
	case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
	case OBJECTIVE_ENTER_CAR_AS_DRIVER:
		if (GetMoveState() == PEDMOVE_STILL)
			SetMoveState(PEDMOVE_RUN);
		if ((((CVehicle *)entity)->GetVehicleType() == VEHICLE_TYPE_BOAT ||
				((CVehicle *)entity)->GetVehicleType() == VEHICLE_TYPE_JETSKI) &&
			m_pCurrentPhysSurface != entity && !IsPlayer()) {
			RestorePreviousObjective();
			break;
		}
		// fall through
	case OBJECTIVE_DESTROY_CAR:
	case OBJECTIVE_SOLICIT_VEHICLE:
	case OBJECTIVE_BUY_ICE_CREAM:
		SetCarInObjective((CVehicle *)entity);
		SetSeekTarget(m_carInObjective);
		SetSeekPos(CVector(0.0f, 0.0f, 0.0f));
		if (newObj == OBJECTIVE_SOLICIT_VEHICLE)
			m_objectiveTimer = CTimer::GetTimeInMilliseconds() + 10000;
		else if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER && CharCreatedBy == MISSION_CHAR &&
			(m_carInObjective->GetStatus() == STATUS_PLAYER_DISABLED ||
				CPad::GetPad(CWorld::PlayerInFocus)->ArePlayerControlsDisabled()))
			SetObjectiveTimer(14000);
		else
			m_objectiveTimer = 0;
		break;
	case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
		SetPedInObjective((CPed *)entity);
		if (m_pedInObjective)
			m_pedInObjective->RegisterReference((CEntity **)&m_pedInObjective);
		m_pedFormation = FORMATION_REAR;
		break;
	case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT:
		SetObjectiveTimer((uint32)entity); // a time here
		break;
	case OBJECTIVE_SET_LEADER:
		SetLeader((CPed *)entity);
		RestorePreviousObjective();
		break;
	case OBJECTIVE_LEAVE_CAR:
	case OBJECTIVE_LEAVE_CAR_AND_DIE:
	case OBJECTIVE_FLEE_CAR:
		SetCarInObjective((CVehicle *)entity);
		if (m_carInObjective->bIsBus && m_leaveCarTimer == 0) {
			for (int i = 0; i < m_carInObjective->m_nNumMaxPassengers; i++) {
				if (m_carInObjective->GetPassenger(i) == this) {
					m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + i * 1200;
					break;
				}
			}
		}
		break;
	case OBJECTIVE_KILL_CHAR_ON_FOOT:
	case OBJECTIVE_KILL_CHAR_ANY_MEANS:
	case OBJECTIVE_MUG_CHAR:
	case OBJECTIVE_KILL_CHAR_ON_BOAT:
		ClearNextPathNode();
		bUsePedNodeSeek = false;
		if (m_pedInObjective)
			m_pedInObjective->CleanUpOldReference((CEntity **)&m_pedInObjective);
		if (m_pLookTarget)
			m_pLookTarget->CleanUpOldReference((CEntity **)&m_pLookTarget);
		m_pLookTarget = (CEntity *)entity;
		SetPedInObjective((CPed *)entity);
		SetSeekPos(CVector(0.0f, 0.0f, 0.0f));
		if (m_pedInObjective)
			m_pedInObjective->RegisterReference((CEntity **)&m_pedInObjective);
		m_pLookTarget = (CEntity *)entity;
		if (m_pLookTarget)
			m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
		if (!IsPlayer() && GetFight(this)->m_opponent && GetFight(this)->m_opponent->IsPed() &&
			((CPed *)GetFight(this)->m_opponent)->DyingOrDead())
			GetFight(this)->SetOpponent(this, nil, false);
		if (GetWeapon()->IsTypeGun())
			unk_1009f8(true);
		break;
	case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
	case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
	case OBJECTIVE_GOTO_CHAR_ON_FOOT:
	case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
	case OBJECTIVE_HASSLE_CHAR:
	case OBJECTIVE_GUARD_ATTACK:
		if (m_pedInObjective)
			m_pedInObjective->CleanUpOldReference((CEntity **)&m_pedInObjective);
		SetPedInObjective((CPed *)entity);
		SetSeekPos(CVector(0.0f, 0.0f, 0.0f));
		if (m_pedInObjective)
			m_pedInObjective->RegisterReference((CEntity **)&m_pedInObjective);
		break;
	case OBJECTIVE_AIM_GUN_AT:
	case OBJECTIVE_SOLICIT_FOOT:
		SetPedInObjective((CPed *)entity);
		if (m_pedInObjective)
			m_pedInObjective->RegisterReference((CEntity **)&m_pedInObjective);
		break;
	case OBJECTIVE_WAIT_ON_FOOT_FOR_COP:
		SetPedInObjective((CPed *)entity);
		if (m_pedInObjective)
			m_pedInObjective->RegisterReference((CEntity **)&m_pedInObjective);
		SetIdle();
		SetLook(m_pedInObjective);
		break;
	default: break;
	}
}

void
CPed::SetObjective(eObjective newObj, CVector dest, float safeDist)
{
	if (GetPedState() == PED_DIE || GetPedState() == PED_DEAD)
		return;
	if (m_prevObjective == newObj && newObj != OBJECTIVE_NONE)
		return;
	if (GetObjective() == newObj) {
		switch (newObj) {
		case OBJECTIVE_GOTO_AREA_ANY_MEANS:
		case OBJECTIVE_GOTO_AREA_ON_FOOT:
		case OBJECTIVE_RUN_TO_AREA:
		case OBJECTIVE_SPRINT_TO_AREA:
			if (m_nextRoutePointPos == dest && m_distanceToCountSeekDone == safeDist)
				return;
			if (bFollowsWayOnGrid)
				ClearFollowPath();
			break;
		case OBJECTIVE_GUARD_SPOT:
			if (m_vecSpotToGuard == dest && m_radiusToGuard == safeDist)
				return;
			break;
		default: break;
		}
	}
	ClearPointGunAt();
	SetObjectiveTimer(0);
	bObjectiveCompleted = false;
	if (IsTemporaryObjective(GetObjective())) {
		m_prevObjective = newObj;
	} else {
		if (GetObjective() != newObj)
			SetStoredObjective();
		m_objective = newObj;
	}
	switch (newObj) {
	case OBJECTIVE_GOTO_AREA_ANY_MEANS:
	case OBJECTIVE_GOTO_AREA_ON_FOOT:
	case OBJECTIVE_RUN_TO_AREA:
	case OBJECTIVE_SPRINT_TO_AREA:
		ClearNextPathNode();
		m_nextRoutePointPos = dest;
		SetSeekPos(m_nextRoutePointPos);
		bUsePedNodeSeek = true;
		if (bFollowsWayOnGrid)
			ClearFollowPath();
		break;
	case OBJECTIVE_GUARD_SPOT:
		m_vecSpotToGuard = dest;
		m_radiusToGuard = safeDist;
		break;
	default: break;
	}
}

void
CPed::SetObjective(eObjective newObj, CVector dest)
{
	float guardRadius = 5.0f;

	if (GetPedState() == PED_DIE || GetPedState() == PED_DEAD)
		return;
	if (m_prevObjective == newObj && newObj != OBJECTIVE_NONE)
		return;
	if (GetObjective() == newObj) {
		switch (newObj) {
		case OBJECTIVE_GOTO_AREA_ANY_MEANS:
		case OBJECTIVE_GOTO_AREA_ON_FOOT:
		case OBJECTIVE_RUN_TO_AREA:
		case OBJECTIVE_SPRINT_TO_AREA:
			if (m_nextRoutePointPos == dest)
				return;
			if (bFollowsWayOnGrid)
				ClearFollowPath();
			break;
		case OBJECTIVE_GUARD_SPOT:
			if (m_vecSpotToGuard == dest)
				return;
			break;
		default: break;
		}
	}
	ClearPointGunAt();
	SetObjectiveTimer(0);
	bObjectiveCompleted = false;
	switch (newObj) {
	case OBJECTIVE_RUN_TO_AREA:
	case OBJECTIVE_SPRINT_TO_AREA: {
		bIsRunning = true;
		ClearNextPathNode();
		m_nextRoutePointPos = dest;
		SetSeekPos(m_nextRoutePointPos);
		SetDistanceToCountSeekDone(0.5f);
		bUsePedNodeSeek = true;
		CVector dist;
		dist = m_nextRoutePointPos - GetPosition();
		dist.z = 0.0f;
		if (dist.MagnitudeSqr() < sq(m_distanceToCountSeekDone))
			return;
		break;
	}
	case OBJECTIVE_GOTO_AREA_ANY_MEANS:
	case OBJECTIVE_GOTO_AREA_ON_FOOT:
	case OBJECTIVE_GOTO_SEAT_ON_FOOT:
	case OBJECTIVE_GOTO_ATM_ON_FOOT:
	case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
	case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
	case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
	case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT: {
		bIsRunning = false;
		ClearNextPathNode();
		m_nextRoutePointPos = dest;
		SetSeekPos(m_nextRoutePointPos);
		SetDistanceToCountSeekDone(0.5f);
		if (bFollowsWayOnGrid)
			ClearFollowPath();
		if (newObj == OBJECTIVE_GOTO_SEAT_ON_FOOT) {
			SetDistanceToCountSeekDone(m_attractor->GetDistanceToCountSeekDone());
			m_acceptableHeadingOffset = m_attractor->GetAcceptableHeading();
		}
		if (newObj == OBJECTIVE_GOTO_ATM_ON_FOOT) {
			SetDistanceToCountSeekDone(m_attractor->GetDistanceToCountSeekDone());
			m_acceptableHeadingOffset = m_attractor->GetAcceptableHeading();
		}
		if (newObj == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT) {
			SetDistanceToCountSeekDone(m_attractor->GetDistanceToCountSeekDone());
			m_acceptableHeadingOffset = m_attractor->GetAcceptableHeading();
		}
		if (newObj == OBJECTIVE_GOTO_PIZZA_ON_FOOT) {
			SetDistanceToCountSeekDone(m_attractor->GetDistanceToCountSeekDone());
			m_acceptableHeadingOffset = m_attractor->GetAcceptableHeading();
		}
		if (newObj == OBJECTIVE_GOTO_SHELTER_ON_FOOT) {
			bIsRunning = true;
			SetDistanceToCountSeekDone(m_attractor->GetDistanceToCountSeekDone());
			m_acceptableHeadingOffset = m_attractor->GetAcceptableHeading();
		}
		if (newObj == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT) {
			bIsRunning = true;
			SetDistanceToCountSeekDone(m_attractor->GetDistanceToCountSeekDone());
			m_acceptableHeadingOffset = m_attractor->GetAcceptableHeading();
		}
		bUsePedNodeSeek = false;
		CVector dist;
		dist = m_nextRoutePointPos - GetPosition();
		dist.z = 0.0f;
		if (dist.MagnitudeSqr() < sq(m_distanceToCountSeekDone)) {
			if (newObj != OBJECTIVE_GOTO_SEAT_ON_FOOT && newObj != OBJECTIVE_GOTO_ATM_ON_FOOT &&
				newObj != OBJECTIVE_GOTO_BUS_STOP_ON_FOOT && newObj != OBJECTIVE_GOTO_PIZZA_ON_FOOT &&
				newObj != OBJECTIVE_GOTO_SHELTER_ON_FOOT && newObj != OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT)
				return;
			if (Abs(m_fRotationCur - m_attractorHeading) < m_acceptableHeadingOffset)
				return;
		}
		break;
	}
	case OBJECTIVE_GUARD_SPOT:
		m_vecSpotToGuard = dest;
		m_radiusToGuard = guardRadius;
		SetMoveState(PEDMOVE_STILL);
		break;
	default: break;
	}
	if (IsTemporaryObjective(GetObjective()))
		m_prevObjective = newObj;
	else {
		if (GetObjective() != newObj)
			SetStoredObjective();
		m_objective = newObj;
	}
}

void
CPed::SetObjective(eObjective newObj, float heading, const CVector &pos)
{
	if (newObj == OBJECTIVE_GOTO_ATM_ON_FOOT || newObj == OBJECTIVE_GOTO_SEAT_ON_FOOT ||
		newObj == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT || newObj == OBJECTIVE_GOTO_PIZZA_ON_FOOT ||
		newObj == OBJECTIVE_GOTO_SHELTER_ON_FOOT || newObj == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT) {
		ClearPointGunAt();
		SetObjective(newObj, pos);
		m_attractorHeading = heading;
	}
}

void
CPed::SetObjective(eObjective newObj, int16 routePoint, int16 routeType)
{
	if (GetPedState() == PED_DIE || GetPedState() == PED_DEAD)
		return;
	if (m_prevObjective == newObj && newObj != OBJECTIVE_NONE)
		return;
	if (GetObjective() == newObj && newObj == OBJECTIVE_FOLLOW_ROUTE && IsFollowingRoute(routePoint, routeType))
		return;
	ClearPointGunAt();
	SetObjectiveTimer(0);
	bObjectiveCompleted = false;
	if (IsTemporaryObjective(GetObjective()))
		m_prevObjective = newObj;
	else {
		if (GetObjective() != newObj)
			SetStoredObjective();
		m_objective = newObj;
	}
	if (newObj == OBJECTIVE_FOLLOW_ROUTE)
		SetFollowRoute(routePoint, routeType);
}

void
CPed::ClearObjective()
{
	if (IsPedInControl() || GetPedState() == PED_DRIVING) {
		m_objective = OBJECTIVE_NONE;
		SetPedInObjective(NULL);
		SetCarInObjective(NULL);
		if (GetPedState() == PED_DRIVING && m_pMyVehicle) {
			if (m_pMyVehicle->pDriver != this) {
				if ((m_fHealth < 1.0f && !IsPedHeadAbovePos(-0.3f)) || bBodyPartJustCameOff) {
					SetObjective(OBJECTIVE_LEAVE_CAR_AND_DIE, m_pMyVehicle);
					if (!IsPlayer())
						bWanderPathAfterExitingCar = false;
				} else {
					SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
					if (!IsPlayer())
						bWanderPathAfterExitingCar = true;
				}
			}
			SetLastPedState(PED_NONE);
		} else {
			SetIdle();
			SetMoveState(PEDMOVE_STILL);
		}
	} else {
		bClearObjective = true;
	}
}

void
CPed::ClearLeader()
{
	if (!m_leader)
		return;
	m_leader = NULL;
	if (IsPedInControl()) {
		SetObjective(OBJECTIVE_NONE);
		if (CharCreatedBy == MISSION_CHAR) {
			SetIdle();
		} else {
			SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
		}
	} else if (GetObjective() != OBJECTIVE_NONE) {
		bClearObjective = true;
	}
}

void
CPed::UpdateFromLeader()
{
	bool leaderIsFar = false;
	CVector leaderDist;
	if (m_leader) {
		if (!m_leader->InVehicle() || !m_leader->m_pMyVehicle)
			leaderDist = m_leader->GetPosition() - GetPosition();
		else
			leaderDist = m_leader->m_pMyVehicle->GetPosition() - GetPosition();
		if (leaderDist.MagnitudeSqr() > sq(15.0f))
			leaderIsFar = true;
		if (m_leader->InVehicle() != InVehicle() && m_leader->IsPlayer()) {
			switch (GetPedState()) {
			case PED_ATTACK:
			case PED_AIM_GUN:
			case PED_UNK_50: m_objectiveTimer = CTimer::GetTimeInMilliseconds() - 1; break;
			}
		}
	}
	if (CTimer::GetTimeInMilliseconds() <= m_objectiveTimer && !leaderIsFar)
		return;
	if (!m_leader)
		return;
	if (leaderDist.Magnitude() > 30.0f) {
		if (bWaitForLeaderToComeCloser) {
			if (IsPedInControl()) {
				if (CharCreatedBy == RANDOM_CHAR) {
					SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, m_leader);
					SetObjectiveTimer(0);
				} else {
					SetObjective(OBJECTIVE_NONE);
					SetIdle();
					SetMoveState(PEDMOVE_STILL);
				}
			}
			return;
		}
		bWaitForLeaderToComeCloser = true;
	} else
		bWaitForLeaderToComeCloser = false;
	if (IsPedInControl()) {
		if (m_nWaitState == WAITSTATE_PLAYANIM_TAXI)
			WarpPedToNearLeaderOffScreen();
		if (m_leader->GetPedState() == PED_DEAD) {
			SetLeader(NULL);
			SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
			return;
		}
		if (!m_leader->InVehicle()) {
			if (m_leader->GetObjective() != OBJECTIVE_ENTER_CAR_AS_DRIVER) {
				if (InVehicle()) {
					if (GetObjective() != OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT && GetObjective() != OBJECTIVE_LEAVE_CAR)
						SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
					return;
				}
				if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
					RestorePreviousObjective();
					RestorePreviousState();
				}
			}
			if (m_nPedType == PEDTYPE_PROSTITUTE && CharCreatedBy == RANDOM_CHAR) {
				SetLeader(NULL);
				return;
			}
		}
		if (!InVehicle() && m_leader->InVehicle() && m_leader->GetPedState() == PED_DRIVING) {
			if (GetObjective() != OBJECTIVE_ENTER_CAR_AS_PASSENGER && GetObjective() != OBJECTIVE_ENTER_CAR_AS_DRIVER) {
				if (m_leader->m_pMyVehicle->GetNumPassengers() < m_leader->m_pMyVehicle->m_nNumMaxPassengers)
					SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, m_leader->m_pMyVehicle);
			}
		} else if (m_leader->GetObjective() == OBJECTIVE_NONE ||
			(m_leader->IsPlayer() && m_leader->GetObjective() == OBJECTIVE_WAIT_ON_FOOT)) {
			if (m_leader->GetPedState() == PED_ATTACK && !bDontFight) {
				CEntity *lookTarget = m_leader->m_pLookTarget;
				if (lookTarget && GetObjective() != OBJECTIVE_KILL_CHAR_ON_FOOT &&
					lookTarget->GetType() == ENTITY_TYPE_PED && lookTarget != this) {
					SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, lookTarget);
					SetObjectiveTimer(8000);
					SetLookFlag(m_leader->m_pLookTarget, false);
					SetLookTimer(500);
				}
			} else {
				bool follow = IsPedInControl() && GetPedState() != PED_ATTACK;
				if (m_leader->IsPlayer() && !m_leader->m_pPointGunAt && m_leader->GetPedState() != PED_AIM_GUN &&
					m_leader->m_nMoveState >= PEDMOVE_WALK && !GetFight(m_leader)->m_opponent &&
					leaderDist.Magnitude() > 15.0f)
					follow = true;
				if (follow) {
					if (m_leader->GetObjective() == OBJECTIVE_NONE && GetObjective() == OBJECTIVE_NONE &&
						m_leader->GetPedState() == PED_CHAT && GetPedState() == PED_CHAT)
						SetObjective(OBJECTIVE_NONE);
					else {
						SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, m_leader);
						SetObjectiveTimer(0);
					}
				}
				if (GetPedState() == PED_IDLE && m_leader->IsPlayer() && !bDontFight) {
					if (ScanForThreats()) {
						// without an own threat: the one of the leader, if they are near
						if (!GetThreatEntity() && m_leader->GetThreatEntity() && leaderDist.Magnitude() < 15.0f) {
							if (m_leader->GetThreatEntity()->IsPed()) {
								if (((CPed *)m_leader->GetThreatEntity())->m_leader != m_leader)
									SetThreatEntity(m_leader->GetThreatEntity());
							} else
								SetThreatEntity(m_leader->GetThreatEntity());
						}
						if (GetThreatEntity()) {
							m_pLookTarget = GetThreatEntity();
							if (m_pLookTarget)
								m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
							TurnBody();
							if (m_attackTimer < CTimer::GetTimeInMilliseconds() && !GetWeapon()->IsTypeMelee()) {
								SetWeaponLockOnTarget(GetThreatEntity());
								SetAttack(GetThreatEntity());
							}
						}
					}
				}
			}
		} else if (GetObjective() != m_leader->GetObjective()) {
			switch (m_leader->GetObjective()) {
			case OBJECTIVE_HAIL_TAXI:
				m_leader = NULL;
				SetObjective(OBJECTIVE_NONE);
				break;
			case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
			case OBJECTIVE_ENTER_CAR_AS_DRIVER:
				if (m_leader->m_carInObjective && m_leader->m_carInObjective->m_nNumMaxPassengers != 0) {
					m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 150;
					SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, m_leader->m_carInObjective);
					CVector dist = GetPosition() - m_leader->m_carInObjective->GetPosition();
					if (dist.MagnitudeSqr() < sq(10.0f)) {
						if (m_leader->GetPedState() == PED_ENTER_CAR || m_leader->GetPedState() == PED_CARJACK) {
							SetCarInObjective(m_leader->m_carInObjective);
							SetPedState(PED_SEEK_CAR);
						}
					}
				}
				break;
			case OBJECTIVE_WAIT_ON_FOOT:
			case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
			case OBJECTIVE_WAIT_IN_CAR:
			case OBJECTIVE_FOLLOW_ROUTE:
				SetObjective(m_leader->GetObjective());
				m_objectiveTimer = m_leader->m_objectiveTimer;
				break;
			case OBJECTIVE_GUARD_SPOT:
				SetObjective(OBJECTIVE_GUARD_SPOT, CVector(m_leader->m_vecSpotToGuard));
				m_objectiveTimer = m_leader->m_objectiveTimer;
				break;
			case OBJECTIVE_KILL_CHAR_ON_FOOT:
			case OBJECTIVE_KILL_CHAR_ANY_MEANS:
			case OBJECTIVE_GOTO_CHAR_ON_FOOT:
			case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
			case OBJECTIVE_HASSLE_CHAR:
				if (m_leader->m_pedInObjective) {
					SetObjective(m_leader->m_objective, m_leader->m_pedInObjective);
					m_objectiveTimer = m_leader->m_objectiveTimer;
				}
				break;
			case OBJECTIVE_GUARD_ATTACK: break;
			case OBJECTIVE_NONE:
			default:
				SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, m_leader);
				SetObjectiveTimer(0);
				break;
			}
		}
	} else if (InVehicle()) {
		if ((!m_leader->InVehicle() || m_leader->GetPedState() == PED_EXIT_CAR) &&
			GetObjective() != OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT) {
			switch (m_leader->GetObjective()) {
			case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
			case OBJECTIVE_ENTER_CAR_AS_DRIVER:
				if (m_pMyVehicle == m_leader->m_pMyVehicle || m_pMyVehicle == m_leader->m_carInObjective)
					break;
				// fall through
			default:
				if (m_pMyVehicle && GetObjective() != OBJECTIVE_LEAVE_CAR) {
					m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(250, 1500);
					SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
				}
				break;
			}
		}
	}
}

void
CPed::RestorePreviousObjective()
{
	if (GetObjective() == OBJECTIVE_NONE)
		return;
	if (GetObjective() != OBJECTIVE_LEAVE_CAR && GetObjective() != OBJECTIVE_ENTER_CAR_AS_DRIVER &&
		GetObjective() != OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
		if (GetPedState() != PED_CARJACK)
			SetPedInObjective(NULL);
	}
	if (GetObjective() == OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT) {
		m_objective = OBJECTIVE_NONE;
		if (m_pMyVehicle)
			SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
	} else {
		m_objective = m_prevObjective;
		m_prevObjective = OBJECTIVE_NONE;
	}
	bObjectiveCompleted = false;
}

// name ours
//! MAYBE: a helper of ours, whether the original had one is not known
static inline float
GetShotRange(const CWeaponInfo *info)
{
	if (info->m_eWeaponFire == WEAPON_FIRE_MELEE)
		return 1.5f;
	return info->m_fRange;
}

void
CPed::ProcessObjective()
{
	if (bClearObjective && (IsPedInControl() || GetPedState() == PED_DRIVING)) {
		ClearObjective();
		bClearObjective = false;
	}
	UpdateFromLeader();
	CVector distWithTarget;
	CVector targetCarOrHisPos;
	CVector carOrOurPos;
	if ((GetObjective() != OBJECTIVE_NONE || (GetPedState() == PED_UNKNOWN && !m_leader)) &&
		(IsPedInControl() || GetPedState() == PED_DRIVING || GetPedState() == PED_PASSENGER ||
			GetPedState() == PED_UNK_50)) {
		if (InVehicle()) {
			if (m_pMyVehicle) {
				carOrOurPos = m_pMyVehicle->GetPosition();
			} else {
				if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER ||
					GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER)
					QuitEnteringCar();
				SetInVehicle(false);
				return;
			}
		} else {
			carOrOurPos = GetPosition();
		}
		if (GetPedInObjective()) {
			if (GetPedInObjective()->InVehicle() && GetPedInObjective()->GetPedState() != PED_DRAG_FROM_CAR &&
				GetPedInObjective()->m_pMyVehicle) {
				targetCarOrHisPos = GetPedInObjective()->m_pMyVehicle->GetPosition();
			} else {
				targetCarOrHisPos = GetPedInObjective()->GetPosition();
			}
			distWithTarget = targetCarOrHisPos - carOrOurPos;
		} else if (GetCarInObjective()) {
			targetCarOrHisPos = GetCarInObjective()->GetPosition();
			distWithTarget = targetCarOrHisPos - carOrOurPos;
		}
		switch (GetObjective()) {
		case OBJECTIVE_NONE: break;
		case OBJECTIVE_DESTROY_OBJECT:
			if (m_pPointGunAt) {
				if (GetPedState() != PED_ATTACK)
					SetAttack(m_pPointGunAt);
			} else {
				SetScriptObjectiveCompleted(true);
				RestorePreviousObjective();
			}
			break;
		case OBJECTIVE_STEAL_ANY_CAR:
		case OBJECTIVE_STEAL_ANY_MISSION_CAR: {
			if (InVehicle()) {
				SetScriptObjectiveCompleted(true);
				RestorePreviousObjective();
			} else if (m_carJackTimer < CTimer::GetTimeInMilliseconds()) {
				CVehicle *carToSteal = NULL;
				float closestCarDist = nEnterCarRangeMultiplier * ENTER_CAR_MAX_DIST;
				CVector vehDistVec;
				int16 lastVehicle;
				CEntity *vehicles[8];
				CWorld::FindObjectsInRange(CVector(GetPosition()), closestCarDist, true, &lastVehicle, 6, vehicles,
					false, true, false, false, false);
				for (int16 i = 0; i < lastVehicle; i++) {
					CVehicle *nearVeh = (CVehicle *)vehicles[i];
					if (GetObjective() != OBJECTIVE_STEAL_ANY_MISSION_CAR &&
						nearVeh->VehicleCreatedBy == MISSION_VEHICLE)
						continue;
					if (nearVeh->m_vecMoveSpeed.Magnitude() > 0.1f)
						continue;
					if (nearVeh->CanPedOpenLocks(this)) {
						vehDistVec = GetPosition() - nearVeh->GetPosition();
						float vehDist = vehDistVec.Magnitude();
						if (vehDist < closestCarDist) {
							closestCarDist = vehDist;
							carToSteal = nearVeh;
						}
					}
				}
				if (carToSteal == NULL) {
					RestorePreviousObjective();
					RestorePreviousState();
				} else {
					SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, carToSteal);
					m_carJackTimer = CTimer::GetTimeInMilliseconds() + 5000;
				}
			}
			break;
		}
		case OBJECTIVE_HAIL_TAXI:
			if (!GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_HAILTAXI) &&
				CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
				Say(SOUND_PED_TAXI_WAIT);
				BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HAILTAXI, 4.0f);
				m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 2000;
			}
			break;
		case OBJECTIVE_WAIT_IN_CAR:
			if (!InVehicle()) {
				m_objective = OBJECTIVE_NONE;
				break;
			}
			SetPedState(PED_DRIVING);
			break;
		case OBJECTIVE_WAIT_ON_FOOT:
			if (GetPedState() == PED_DRIVING)
				m_objective = OBJECTIVE_NONE;
			else {
				SetIdle();
				if (m_attractor) {
					if (m_objectiveTimer && CTimer::GetTimeInMilliseconds() > m_objectiveTimer) {
						GetPedAttractorManager()->BroadcastDeparture(this, m_attractor);
						m_objectiveTimer = 0;
					}
				} else {
					m_objective = OBJECTIVE_NONE;
					SetMoveState(PEDMOVE_STILL);
				}
			}
			break;
		case OBJECTIVE_WAIT_ON_FOOT_FOR_COP:
			if (!GetPedInObjective()) {
				m_objective = OBJECTIVE_NONE;
				SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
			} else if (GetPedInObjective()->m_nPedType == PEDTYPE_COP &&
				GetPedInObjective()->GetPedState() == PED_DEAD) {
				m_objective = OBJECTIVE_NONE;
				SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
				SetPedInObjective(NULL);
			}
			break;
		case OBJECTIVE_WAIT_ON_FOOT_AT_SHELTER:
			SetIdle();
			if (m_attractor && CWeather::Rain < 0.2f)
				GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
			break;
		case OBJECTIVE_WAIT_ON_FOOT_AT_ICE_CREAM_VAN: {
			SetIdle();
			CVehicle *pIceCreamVan = GetPedAttractorManager()->GetIceCreamVanForEffect(m_attractor->GetEffect());
			if (m_attractor && m_nWaitState != WAITSTATE_PLAYANIM_CHAT && pIceCreamVan && pIceCreamVan->pDriver &&
				pIceCreamVan->pDriver->IsPlayer()) {
				int time = 5000;
				SetWaitState(WAITSTATE_PLAYANIM_CHAT, &time);
				break;
			}
			if (!m_attractor)
				break;
			CVehicle *pVan = GetPedAttractorManager()->GetIceCreamVanForEffect(m_attractor->GetEffect());
			if (!pVan)
				break;
			if (pVan->m_fDistanceTravelled > CTimer::GetTimeStep() * (5.0f * 0.01f)) {
				GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
				break;
			}
			if (!pVan->pDriver || !pVan->pDriver->IsPlayer() ||
				(pVan->pDriver &&
					(pVan->pDriver->GetPedState() == PED_ARRESTED || pVan->pDriver->GetPedState() == PED_DEAD))) {
				GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
				break;
			}
			if (!pVan->m_bSirenOrAlarm) {
				GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
				return; // Why?
			}
			if (pVan->GetStatus() == STATUS_WRECKED) {
				GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
				return; // Why?
			}
			break;
		}
		case OBJECTIVE_WAIT_ON_FOOT_AT_BUS_STOP:
			SetIdle();
			if (m_attractor) {
				int32 xstart = Max(CWorld::SectorIndexX(GetPosition().x - 10.0f), 0);
				int32 ystart = Max(CWorld::SectorIndexY(GetPosition().y - 10.0f), 0);
				int32 xend = Min(CWorld::SectorIndexX(GetPosition().x + 10.0f), NUMSECTORS_X - 1);
				int32 yend = Min(CWorld::SectorIndexY(GetPosition().y + 10.0f), NUMSECTORS_Y - 1);
				CVehicle *pBus = NULL;
				float minDistance = SQR(10.0f);
				for (int y = ystart; y <= yend; y++) {
					for (int x = xstart; x <= xend; x++) {
						CSector *s = CWorld::GetSector(x, y);
						for (CPtrNode *pNode = s->m_lists[ENTITYLIST_VEHICLES].first; pNode != NULL;) {
							CEntity *pEntity = (CEntity *)pNode->item;
							pNode = pNode->next;
							if (pEntity->GetType() == ENTITY_TYPE_VEHICLE) {
								CVehicle *pVehicle = (CVehicle *)pEntity;
								if (pVehicle->bIsBus && pVehicle->GetMoveSpeed().MagnitudeSqr() < SQR(0.005f)) {
									float distanceSq = (GetPosition() - pVehicle->GetPosition()).MagnitudeSqr();
									if (distanceSq < minDistance) {
										minDistance = distanceSq;
										pBus = pVehicle;
									}
								}
							}
						}
					}
				}
				if (pBus) {
					if (pBus->GetNumPassengers() < pBus->m_nNumMaxPassengers - 1) {
						GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
						SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, pBus);
						bDontDragMeOutCar = true;
						bRemoveMeWhenIGotIntoCar = true;
						CPlayerPed *player = FindPlayerPed();
						if (pBus->IsPassenger(player) || pBus->IsDriver(player))
							bCollectBusFare = true;
					} else {
						SetObjective(OBJECTIVE_WAIT_ON_FOOT);
					}
				}
			}
			break;
		case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
			if (m_leaveCarTimer >= CTimer::GetTimeInMilliseconds())
				break;
			if (InVehicle() && m_pMyVehicle) {
				SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
				bFleeAfterExitingCar = true;
			} else if (GetPedState() != PED_FLEE_POS) {
				CVector2D fleePos = GetPosition();
				SetFlee(fleePos, 10000);
				bUsePedNodeSeek = true;
				ClearNextPathNode();
			}
			break;
		case OBJECTIVE_BUY_ICE_CREAM:
			if (GetCarInObjective()) {
				if (GetPedState() != PED_BUY_ICECREAM && GetPedState() != PED_FLEE_ENTITY && GetPedState() != PED_CHAT)
					SetSeekCar(GetCarInObjective(), 0);
			}
			break;
		case OBJECTIVE_SOLICIT_VEHICLE:
			if (GetCarInObjective()) {
				if (CTimer::GetTimeInMilliseconds() < m_objectiveTimer) {
					if (GetPedState() != PED_SOLICIT && GetPedState() != PED_FLEE_ENTITY)
						SetSeekCar(GetCarInObjective(), 0);
				} else if (!InVehicle()) {
					SetObjective(OBJECTIVE_NONE);
					SetWanderPath(CGeneral::GetRandomNumber() & 7);
					m_objectiveTimer = CTimer::GetTimeInMilliseconds() + 10000;
					if (IsPedInControl())
						SetMyVehicle(NULL);
				}
			} else {
				RestorePreviousObjective();
				RestorePreviousState();
				if (IsPedInControl())
					SetMyVehicle(NULL);
			}
			break;
		case OBJECTIVE_SOLICIT_FOOT:
			if (GetPedInObjective()) {
				if (m_objectiveTimer < CTimer::GetTimeInMilliseconds())
					SetScriptObjectiveCompleted(true);
			} else {
				SetScriptObjectiveCompleted(true);
			}
			break;
		case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT: SetPedState(PED_DRIVING); break;
		case OBJECTIVE_FOLLOW_ROUTE:
			if (!AdvanceOnRoute(1.0f)) {
				SetSeek(m_nextRoutePointPos, 0.8f);
			} else if (GetNextPointOnRoute() == -1) {
				bObjectiveCompleted = true;
				SetScriptObjectiveCompleted(true);
			} else {
				m_nextRoutePointPos = CRouteNode::GetPointPosition(GetNextPointOnRoute());
			}
			break;
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER: {
			if (GetPedState() == PED_FIGHT)
				break;
			if (GetCarInObjective()) {
				if (!InVehicle() &&
					GetCarInObjective()->GetNumPassengers() >= GetCarInObjective()->m_nNumMaxPassengers) {
					RestorePreviousObjective();
					RestorePreviousState();
					if (IsPedInControl())
						SetMyVehicle(NULL);
					break;
				}
				if (m_prevObjective == OBJECTIVE_HAIL_TAXI && !((CAutomobile *)GetCarInObjective())->bTaxiLight) {
					RestorePreviousObjective();
					ClearObjective();
					SetWanderPath(CGeneral::GetRandomNumber() & 7);
					bIsRunning = false;
					break;
				}
				if (m_objectiveTimer && m_objectiveTimer < CTimer::GetTimeInMilliseconds()) {
					if (GetPedState() != PED_ENTER_CAR && GetPedState() != PED_CARJACK) {
						bool foundSeat = false;
						// bit 9: must not sit in front, bit 10: must not sit in the back
						if (!bOnlySitsInRear && !GetCarInObjective()->GetPassenger(0) &&
							!(GetCarInObjective()->m_nGettingInFlags & CAR_DOOR_FLAG_RF)) {
							m_vehDoor = CAR_DOOR_RF;
							foundSeat = true;
						} else if (!bOnlySitsInFront) {
							if (!GetCarInObjective()->GetPassenger(1) &&
								!(GetCarInObjective()->m_nGettingInFlags & CAR_DOOR_FLAG_LR)) {
								m_vehDoor = CAR_DOOR_LR;
								foundSeat = true;
							} else if (!GetCarInObjective()->GetPassenger(2) &&
								!(GetCarInObjective()->m_nGettingInFlags & CAR_DOOR_FLAG_RR)) {
								m_vehDoor = CAR_DOOR_RR;
								foundSeat = true;
							}
						}
						for (int i = 2; i < GetCarInObjective()->m_nNumMaxPassengers; ++i) {
							if (!GetCarInObjective()->GetPassenger(i) &&
								!(GetCarInObjective()->m_nGettingInFlags & CAR_DOOR_FLAG_RF)) {
								m_vehDoor = CAR_DOOR_RF;
								foundSeat = true;
							}
						}
						if (foundSeat) {
							CVector doorPos;
							doorPos = GetPositionToOpenCarDoor(GetCarInObjective(), m_vehDoor, this);
							SetPosition(doorPos);
							SetEnterCar(GetCarInObjective(), m_vehDoor);
						}
					}
					m_objectiveTimer = 0;
				}
			}
			// fall through
		}
		case OBJECTIVE_ENTER_CAR_AS_DRIVER: {
			if (GetCarInObjective() && !InVehicle()) {
				if (GetCarInObjective()->Is7())
					break;
				if (m_leaveCarTimer > CTimer::GetTimeInMilliseconds()) {
					SetMoveState(PEDMOVE_STILL);
					break;
				}
				if (IsPedInControl() && GetPedState() != PED_FIGHT && GetPedState() != PED_ATTACK &&
					GetPedState() != PED_AIM_GUN) {
					if (m_prevObjective == OBJECTIVE_KILL_CHAR_ANY_MEANS) {
						if (distWithTarget.Magnitude() < 20.0f) {
							RestorePreviousObjective();
							RestorePreviousState();
							return;
						}
						if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
							if (GetCarInObjective()->pDriver && !IsPlayer()) {
								if (GetCarInObjective()->pDriver->GetObjective() == OBJECTIVE_KILL_CHAR_ANY_MEANS &&
									GetCarInObjective()->pDriver != GetPedInObjective()) {
									SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, GetCarInObjective());
									GetCarInObjective()->bIsBeingCarJacked = false;
								}
							}
						}
					} else if (GetCarInObjective() && GetCarInObjective()->pDriver &&
						GetObjective() != OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
						if (GetCarInObjective()->pDriver->m_nPedType == m_nPedType &&
							(CharCreatedBy != MISSION_CHAR ||
								GetCarInObjective()->pDriver->CharCreatedBy != RANDOM_CHAR)) {
							SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, GetCarInObjective());
							GetCarInObjective()->bIsBeingCarJacked = false;
						}
					}
					if (GetCarInObjective()->IsUpsideDown() &&
						GetCarInObjective()->GetVehicleType() != VEHICLE_TYPE_BIKE) {
						RestorePreviousObjective();
						RestorePreviousState();
						return;
					}
					if (GetCarInObjective()->GetVehicleType() == VEHICLE_TYPE_BOAT &&
						GetPedState() != PED_SEEK_IN_BOAT) {
						SetSeekBoatPosition(GetCarInObjective());
					} else {
						if (GetPedState() != PED_SEEK_CAR)
							SetSeekCar(GetCarInObjective(), 0);
					}
					if (GetMoveState() == PEDMOVE_STILL && !bVehEnterDoorIsBlocked)
						SetMoveState(PEDMOVE_RUN);
					if (GetCarInObjective() && GetCarInObjective()->m_fHealth > 0.0f) {
						distWithTarget = GetCarInObjective()->GetPosition() - GetPosition();
						if (!InVehicle()) {
							if (distWithTarget.Magnitude() > nEnterCarRangeMultiplier * ENTER_CAR_MAX_DIST) {
								if (!GetCarInObjective()->pDriver && !GetCarInObjective()->GetIsOnScreen() &&
									!GetIsOnScreen())
									WarpPedToNearEntityOffScreen(GetCarInObjective());
								if (CharCreatedBy == MISSION_CHAR && m_prevObjective != OBJECTIVE_KILL_CHAR_ANY_MEANS &&
									(!IsPlayer() || CPad::GetPad(0)->ArePlayerControlsDisabled())) {
									SetIdle();
									SetMoveState(PEDMOVE_STILL);
								} else {
									RestorePreviousObjective();
									RestorePreviousState();
									if (IsPedInControl())
										SetMyVehicle(NULL);
								}
							}
						}
					} else if (!InVehicle()) {
						RestorePreviousObjective();
						RestorePreviousState();
						if (IsPedInControl())
							SetMyVehicle(NULL);
					}
				}
			} else if (InVehicle() && m_pMyVehicle != m_carInObjective) {
				SetExitCar(m_pMyVehicle, 0);
			} else if (GetPedState() != PED_FIGHT) {
				bObjectiveCompleted = true;
				SetScriptObjectiveCompleted(true);
			}
			break;
		}
		case OBJECTIVE_FLEE_CAR:
			if (!InVehicle()) {
				if (GetPedState() != PED_FLEE_ENTITY && GetCarInObjective()) {
					RestorePreviousObjective();
					SetFlee(GetCarInObjective(), 6000);
				}
				break;
			}
			// fall through
		case OBJECTIVE_LEAVE_CAR:
			if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer) {
				CPed *player = FindPlayerPed();
				bool leave = false;
				bool giveUp = false;
				if (player == this) {
					if (InVehicle() && m_pMyVehicle) {
						// a player who accelerates stays in the vehicle
						if (!CPad::GetPad(0)->GetAccelerate())
							leave = true;
						else if (m_pMyVehicle->pDriver != this && !m_pMyVehicle->IsPassenger(this))
							leave = true;
						giveUp = !leave;
					} else
						giveUp = true;
				} else {
					if (InVehicle() && m_pMyVehicle) {
						// a cop waits until the vehicle stands
						if (m_nPedType != PEDTYPE_COP || m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_BOAT)
							leave = true;
						else {
							CVector speed = m_pMyVehicle->GetMoveSpeed();
							speed.z = 0.0f;
							if (speed.MagnitudeSqr() < SQR(0.005f))
								leave = true;
						}
					} else
						giveUp = true;
				}
				if (leave) {
					if (GetPedState() != PED_EXIT_CAR && GetPedState() != PED_DRAG_FROM_CAR &&
						GetPedState() != PED_EXIT_TRAIN) {
						if (m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_BOAT)
							SetExitBoat(m_pMyVehicle);
						else
							SetExitCar(m_pMyVehicle, 0);
					}
				} else if (giveUp) {
					RestorePreviousObjective();
				}
			}
			if (CTheScripts::IsPlayerOnAMission() && FindPlayerVehicle() && FindPlayerVehicle()->IsPassenger(this)) {
				if (m_leaveCarTimer != 0)
					m_leaveCarTimer = 0;
			}
			break;
		case OBJECTIVE_LEAVE_CAR_AND_DIE: {
			if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer) {
				if (InVehicle() && m_pMyVehicle) {
					if (GetPedState() != PED_EXIT_CAR && GetPedState() != PED_DRAG_FROM_CAR &&
						GetPedState() != PED_EXIT_TRAIN) {
						if (m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_BOAT)
							SetExitBoat(m_pMyVehicle);
						else if (m_pMyVehicle->bIsBus)
							SetExitCar(m_pMyVehicle, 0);
						else {
							eCarNodes doorNode = CAR_DOOR_LF;
							if (m_pMyVehicle->pDriver != this) {
								if (m_pMyVehicle->GetPassenger(0) == this) {
									doorNode = CAR_DOOR_RF;
								} else if (m_pMyVehicle->GetPassenger(1) == this) {
									doorNode = CAR_DOOR_LR;
								} else if (m_pMyVehicle->GetPassenger(2) == this) {
									doorNode = CAR_DOOR_RR;
								}
							}
							SetBeingDraggedFromCar(m_pMyVehicle, doorNode, false);
						}
					}
				}
			}
			break;
		}
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS: {
			if (InVehicle() == true && m_pMyVehicle) {
				if (GetPedState() == PED_DRIVING)
					SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
			} else if (GetPedState() != PED_FLEE_ENTITY && !GetFight(this)->GetFightMove().CannotBeInterrupted()) {
				if (GetObjective() == OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS)
					SetFlee(GetPedInObjective(), 0);
				else
					SetFlee(GetPedInObjective(), 6000);
				bUsePedNodeSeek = true;
				ClearNextPathNode();
				if (m_pedStats == CPedStats::ms_apPedStats[PEDSTAT_COWARD])
					bMakeFleeScream = true;
			}
			break;
		}
		case OBJECTIVE_GUARD_ATTACK: {
			if (GetPedInObjective()) {
				SetLookFlag(GetPedInObjective(), true);
				m_pLookTarget = GetPedInObjective();
				if (m_pLookTarget)
					m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
				m_lookTimer = m_attackTimer;
				TurnBody();
				float distWithTargetSc = distWithTarget.Magnitude();
				if (distWithTargetSc < 20.0f) {
					if (m_attackTimer < CTimer::GetTimeInMilliseconds()) {
						if (GetPedState() == PED_SEEK_ENTITY || distWithTargetSc < 2.0f) {
							SetAttack(GetPedInObjective());
							SetShootTimer(CGeneral::GetRandomNumberInRange(500, 1500));
						} else {
							SetSeek(GetPedInObjective(), 1.0f);
						}
						SetAttackTimer(1000);
					}
				} else {
					RestorePreviousObjective();
				}
			} else {
				RestorePreviousObjective();
			}
			break;
		}
		case OBJECTIVE_GUARD_SPOT: {
			distWithTarget = m_vecSpotToGuard - GetPosition();
			if (GetPedInObjective()) {
				SetLookFlag(GetPedInObjective(), true);
				m_pLookTarget = GetPedInObjective();
				if (m_pLookTarget)
					m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
				TurnBody();
			}
			float distWithTargetSc = distWithTarget.Magnitude();
			if (distWithTargetSc > 2.0f * m_radiusToGuard) {
				SetSeek(m_vecSpotToGuard, m_radiusToGuard);
			} else {
				if (!GetPedInObjective() || GetPedInObjective()->GetPedState() == PED_DEAD) {
					if (CTimer::GetTimeInMilliseconds() > m_lookTimer) {
						int threatType = ScanForThreats();
						SetLookTimer(CGeneral::GetRandomNumberInRange(500, 1500));
						if (threatType == PED_FLAG_GUN || (threatType == PED_FLAG_EXPLOSION && GetThreatEntity()) ||
							GetThreatEntity()) {
							if (GetThreatEntity()->GetType() == ENTITY_TYPE_PED)
								SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, GetThreatEntity());
						}
					}
				} else if (distWithTargetSc > m_radiusToGuard)
					SetSeek(m_vecSpotToGuard, m_radiusToGuard);
				else
					SetIdle();
			}
			break;
		}
		case OBJECTIVE_GOTO_AREA_ANY_MEANS: {
			distWithTarget = m_nextRoutePointPos - GetPosition();
			distWithTarget.z = 0.0f;
			if (InVehicle() == true && m_pMyVehicle) {
				CCarAI::GetCarToGoToCoors(m_pMyVehicle, &m_nextRoutePointPos);
				CCarCtrl::RegisterVehicleOfInterest(m_pMyVehicle);
				if (distWithTarget.MagnitudeSqr() < SQR(20.0f)) {
					m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
					ForceStoredObjective(OBJECTIVE_GOTO_AREA_ANY_MEANS);
					SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
				}
				break;
			}
			if (distWithTarget.Magnitude() > ENTER_CAR_MAX_DIST) {
				if (!m_pMyVehicle) {
					float closestVehDist = SQR(60.0f);
					int16 lastVehicle;
					CEntity *vehicles[8];
					CVector vehDistVec;
					// NB: 25.0f in here is prolly a forgotten setting, all other places now use 50.0f
					// (ENTER_CAR_MAX_DIST)
					CWorld::FindObjectsInRange(CVector(GetPosition()), 25.0f, true, &lastVehicle, 6, vehicles, false,
						true, false, false, false);
					CVehicle *foundVeh = NULL;
					for (int16 i = 0; i < lastVehicle; i++) {
						CVehicle *nearVeh = (CVehicle *)vehicles[i];
						/*
						Not used.
						CVector vehSpeed = nearVeh->GetSpeed();
						CVector ourSpeed = GetSpeed();
						*/
						vehDistVec = nearVeh->GetPosition() - GetPosition();
						if (vehDistVec.MagnitudeSqr() < closestVehDist &&
							GetPedInObjective()->m_pMyVehicle != nearVeh) {
							foundVeh = nearVeh;
							closestVehDist = vehDistVec.MagnitudeSqr();
						}
					}
					SetMyVehicle(foundVeh);
					if (m_pMyVehicle) {
						m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
						SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, m_pMyVehicle);
					}
				} else {
					m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
				}
				break;
			}
			// fall through
		}
		case OBJECTIVE_GOTO_SEAT_ON_FOOT:
		case OBJECTIVE_GOTO_ATM_ON_FOOT:
		case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
		case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
		case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
		case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT:
			if (m_objectiveTimer < CTimer::GetTimeInMilliseconds()) {
				m_objectiveTimer = 0;
				if (m_attractor)
					GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
			} else {
				if (bFollowsWayOnGrid)
					ClearFollowPath();
				distWithTarget = m_nextRoutePointPos - GetPosition();
				distWithTarget.z = 0.0f;
				if (GetObjective() == OBJECTIVE_GOTO_SHELTER_ON_FOOT) {
					if (GetMoveState() == PEDMOVE_RUN && distWithTarget.MagnitudeSqr() < SQR(2.0f)) {
						SetMoveState(PEDMOVE_WALK);
						bIsRunning = false;
					}
					if (CWeather::Rain < 0.2f && m_attractor) {
						GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
						return;
					}
				} else if (GetObjective() == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT) {
					if (GetMoveState() == PEDMOVE_RUN && distWithTarget.MagnitudeSqr() < SQR(4.0f)) {
						SetMoveState(PEDMOVE_WALK);
						bIsRunning = false;
					}
					CVehicle *pIceCreamVan =
						GetPedAttractorManager()->GetIceCreamVanForEffect(m_attractor->GetEffect());
					if (pIceCreamVan) {
						if (pIceCreamVan->m_fDistanceTravelled > CTimer::GetTimeStep() * (5.0f * 0.01f)) {
							GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
							return;
						}
						if (!pIceCreamVan->pDriver || !pIceCreamVan->pDriver->IsPlayer() ||
							(pIceCreamVan->pDriver &&
								(pIceCreamVan->pDriver->GetPedState() == PED_ARRESTED ||
									pIceCreamVan->pDriver->GetPedState() == PED_DEAD))) {
							GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
							return;
						}
						if (!pIceCreamVan->m_bSirenOrAlarm) {
							GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
							return;
						}
						if (pIceCreamVan->GetStatus() == STATUS_WRECKED) {
							GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
							return;
						}
					}
				}
				if (distWithTarget.MagnitudeSqr() <= SQR(m_distanceToCountSeekDone)) {
					if (!bReachedAttractorHeadingTarget) {
						float fHeadingDistance = m_fRotationCur - m_attractorHeading;
						float fSinHeading = Sin(fHeadingDistance);
						if (fSinHeading > 0.0f) {
							float fCosHeading = Cos(fHeadingDistance);
							if (fCosHeading > 0.0f)
								m_attractorHeading = m_fRotationCur - Asin(fSinHeading);
							else
								m_attractorHeading = m_fRotationCur - Acos(fCosHeading);
						} else if (fSinHeading <= 0.0f) {
							float fCosHeading = Cos(fHeadingDistance);
							if (fCosHeading > 0.0f)
								m_attractorHeading = m_fRotationCur - Asin(fSinHeading);
							else
								m_attractorHeading = m_fRotationCur + Acos(fCosHeading);
						}
						m_fRotationDest = m_attractorHeading;
						m_headingRate = 3.5f;
						bReachedAttractorHeadingTarget = true;
						bTurnedAroundOnAttractor = false;
					}
					if (Abs(m_fRotationCur - m_attractorHeading) < m_acceptableHeadingOffset ||
						Abs(m_fRotationCur - m_attractorHeading + TWOPI) < m_acceptableHeadingOffset ||
						Abs(m_fRotationCur - m_attractorHeading - TWOPI) < m_acceptableHeadingOffset) {
						m_fRotationDest = m_fRotationCur;
						bReachedAttractorHeadingTarget = false;
						bObjectiveCompleted = true;
						SetScriptObjectiveCompleted(true);
						RestoreHeadingRate();
						GetPedAttractorManager()->BroadcastArrival(this, m_attractor);
						if (GetPedAttractorManager()->IsAtHeadOfQueue(this, m_attractor)) {
							if (GetObjective() == OBJECTIVE_GOTO_SEAT_ON_FOOT) {
								if (bTurnedAroundOnAttractor) {
									ClearObjective();
									SetWaitState(WAITSTATE_SIT_DOWN_RVRS, 0);
								} else {
									ClearObjective();
									SetWaitState(WAITSTATE_SIT_DOWN, 0);
								}
							} else if (GetObjective() == OBJECTIVE_GOTO_ATM_ON_FOOT) {
								ClearObjective();
								SetWaitState(WAITSTATE_USE_ATM, 0);
							} else if (GetObjective() == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT) {
								ClearObjective();
								SetObjective(OBJECTIVE_WAIT_ON_FOOT_AT_BUS_STOP);
							} else if (GetObjective() == OBJECTIVE_GOTO_PIZZA_ON_FOOT) {
								ClearObjective();
								m_prevObjective = OBJECTIVE_NONE;
								SetObjective(OBJECTIVE_WAIT_ON_FOOT);
								float waitTime = m_attractor->GetHeadOfQueueWaitTime();
								m_objectiveTimer = CTimer::GetTimeInMilliseconds() + waitTime;
							} else if (GetObjective() == OBJECTIVE_GOTO_SHELTER_ON_FOOT) {
								m_prevObjective = OBJECTIVE_NONE;
								SetObjective(OBJECTIVE_WAIT_ON_FOOT_AT_SHELTER);
							} else if (GetObjective() == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT) {
								m_prevObjective = OBJECTIVE_NONE;
								SetObjective(OBJECTIVE_WAIT_ON_FOOT_AT_ICE_CREAM_VAN);
							}
						} else {
							m_prevObjective = OBJECTIVE_NONE;
							SetObjective(OBJECTIVE_WAIT_ON_FOOT);
							m_objectiveTimer = 0;
						}
					} else
						SetMoveState(PEDMOVE_STILL);
				} else if (CTimer::GetTimeInMilliseconds() > m_nPedStateTimer || GetPedState() != PED_SEEK_POS) {
					SetSeekPos(m_nextRoutePointPos);
					SetSeek(GetSeekPos(), m_distanceToCountSeekDone);
				}
			}
			return;
		case OBJECTIVE_GOTO_AREA_ON_FOOT:
		case OBJECTIVE_RUN_TO_AREA:
		case OBJECTIVE_SPRINT_TO_AREA: {
			if (InVehicle() == true && m_pMyVehicle) {
				SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
			} else {
				distWithTarget = m_nextRoutePointPos - GetPosition();
				distWithTarget.z = 0.0f;
				if (distWithTarget.MagnitudeSqr() > SQR(m_distanceToCountSeekDone)) {
					if (CTimer::GetTimeInMilliseconds() > m_nPedStateTimer || GetPedState() != PED_SEEK_POS) {
						if (bUsePedNodeSeek) {
							CVector bestCoords(0.0f, 0.0f, 0.0f);
							SetSeekPos(m_nextRoutePointPos);
							if (!HasNextPathNode()) {
								bool found = FindBestCoordsFromNodes(GetSeekPos(), &bestCoords);
								if (HasNextPathNode()) {
									// Because it already does that if it finds better coords.
									if (!found)
										bestCoords = GetNextPathNodeOffsetPos();
									if ((bestCoords - GetPosition()).Magnitude2D() < m_distanceToCountSeekDone) {
										ClearNextPathNode();
										bUsePedNodeSeek = false;
									}
								}
							}
							if (HasNextPathNode())
								SetSeekPosFromNextPathNode(0.0f);
						}
						SetSeek(GetSeekPos(), m_distanceToCountSeekDone);
					}
				} else {
					bObjectiveCompleted = true;
					SetScriptObjectiveCompleted(true);
					SetMoveState(PEDMOVE_STILL);
				}
			}
			break;
		}
		case OBJECTIVE_KILL_CHAR_ANY_MEANS: {
			if (GetPedInObjective()) {
				if (GetPedInObjective()->IsPlayer() && CharCreatedBy != MISSION_CHAR && m_nPedType != PEDTYPE_COP &&
					FindPlayerPed()->m_Wanted.m_CurrentCops != 0 && !bKindaStayInSamePlace) {
					SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
					break;
				}
				if (InVehicle() == true && m_pMyVehicle) {
					if (distWithTarget.Magnitude() < 20.0f &&
						m_pMyVehicle->m_vecMoveSpeed.MagnitudeSqr() < SQR(0.02f)) {
						if (!GetPedInObjective()->InVehicle() ||
							(GetPedInObjective()->InVehicle() &&
								GetPedInObjective()->m_pMyVehicle->CanPedExitCar(false))) {
							m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
							m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
							SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
						}
					} else {
						if (((m_pMyVehicle->pDriver == this && m_pMyVehicle->AutoPilot.m_nCarMission == MISSION_NONE) ||
								m_pMyVehicle->AutoPilot.m_nCarMission == MISSION_CRUISE) &&
							!m_pMyVehicle->m_nGettingInFlags) {
							m_pMyVehicle->SetStatus(STATUS_PHYSICS);
							if (m_nPedType == PEDTYPE_COP) {
								m_pMyVehicle->AutoPilot.m_nCruiseSpeed =
									(m_pMyVehicle->pHandling->Transmission.fMaxCruiseVelocity *
										GAME_SPEED_TO_CARAI_SPEED) *
									(CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.GetWantedLevel() * 0.1f +
										0.6f);
								CVehicle *vehicle = m_pMyVehicle;
								vehicle->AutoPilot.m_nCarMission = CCarAI::FindPoliceCarMissionForWantedLevel(vehicle);
							} else {
								m_pMyVehicle->AutoPilot.m_nCruiseSpeed =
									m_pMyVehicle->pHandling->Transmission.fMaxCruiseVelocity *
									(0.8f * GAME_SPEED_TO_CARAI_SPEED);
								m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_RAMPLAYER_FARAWAY;
							}
							m_pMyVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
						}
					}
					break;
				}
				if (distWithTarget.Magnitude() > ENTER_CAR_MAX_DIST && !bKindaStayInSamePlace && !m_attachedTo) {
					if (!m_pMyVehicle) {
						float closestVehDist = 15.0f;
						int16 lastVehicle;
						CEntity *vehicles[8];
						CVector vehDistVec;
						CWorld::FindObjectsInRange(CVector(GetPosition()), ENTER_CAR_MAX_DIST, true, &lastVehicle, 6,
							vehicles, false, true, false, false, false);
						CVehicle *foundVeh = NULL;
						for (int16 i = 0; i < lastVehicle; i++) {
							CVehicle *nearVeh = (CVehicle *)vehicles[i];
							/*
							Not used.
							CVector vehSpeed = nearVeh->GetSpeed();
							CVector ourSpeed = GetSpeed();
							*/
							vehDistVec = nearVeh->GetPosition() - GetPosition();
							if (vehDistVec.Magnitude() < closestVehDist &&
								GetPedInObjective()->m_pMyVehicle != nearVeh && nearVeh->CanPedOpenLocks(this) &&
								nearVeh->m_fHealth > 250.0f && nearVeh->GetStatus() != STATUS_WRECKED) {
								foundVeh = nearVeh;
								closestVehDist = vehDistVec.Magnitude();
							}
						}
						SetMyVehicle(foundVeh);
						if (m_pMyVehicle) {
							m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
							SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, m_pMyVehicle);
							bIsRunning = true;
						} else {
							if (!GetIsOnScreen()) {
								CZoneInfo zoneInfo;
								CVector ourPos = GetPosition();
								int closestNode = gpThePaths->FindNodeClosestToCoors(
									ourPos, PATH_CAR, 20.0f, false, false, false, false);
								if (closestNode >= 0) {
									int16 colliding;
									CWorld::FindObjectsKindaColliding(
										gpThePaths->m_pathNodes[closestNode].GetPosition(), 10.0f, true, &colliding, 2,
										NULL, false, true, true, false, false);
									if (!colliding) {
										int32 chosenCarClass;
										gpTheZones->GetZoneInfoForTimeOfDay(&ourPos, &zoneInfo);
										int chosenModel = CCarCtrl::ChooseModel(&zoneInfo, &chosenCarClass);
										CVehicle *newVeh = NULL;
										if (chosenModel != -1) {
											if (CModelInfo::IsBikeModel(chosenModel)) {
												newVeh = new CBike(chosenModel, RANDOM_VEHICLE);
											} else {
												newVeh = new CAutomobile(chosenModel, RANDOM_VEHICLE);
											}
										}
										if (newVeh) {
											CVector nodePos;
											gpThePaths->m_pathNodes[closestNode].GetPosition(nodePos);
											newVeh->SetPosition(nodePos + CVector(0.0f, 0.0f, 4.0f));
											newVeh->SetOrientation(0.0f, 0.0f, DEGTORAD(200.0f));
											newVeh->SetStatus(STATUS_ABANDONED);
											newVeh->m_nDoorLock = CARLOCK_UNLOCKED;
											CWorld::Add(newVeh);
											SetMyVehicle(newVeh);
											if (m_pMyVehicle) {
												m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
												SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, m_pMyVehicle);
												bIsRunning = true;
											}
										}
									}
								}
							}
							if (m_pMyVehicle)
								break;
						}
					} else {
						m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
						SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, m_pMyVehicle);
						bIsRunning = true;
						break;
					}
				}
			} else {
				ClearLookFlag();
				bObjectiveCompleted = true;
			}
		}
		case OBJECTIVE_KILL_CHAR_ON_FOOT: {
			if (GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT && (InVehicle() == true && m_pMyVehicle)) {
				SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
				break;
			}
			if (!GetPedInObjective() || GetPedInObjective()->DyingOrDead()) {
				bObjectiveCompleted = true;
				ClearLookFlag();
				SetMoveAnim();
				break;
			}
			if (GetPedInObjective()) {
				int status;
				if (GetWeapon()->IsTypeMelee())
					status = KillCharOnFootMelee(carOrOurPos, targetCarOrHisPos, distWithTarget);
				else
					status = KillCharOnFootArmed(carOrOurPos, targetCarOrHisPos, distWithTarget);
				if (status == WATCH_UNTIL_HE_DISAPPEARS) {
					SetMoveAnim();
					return;
				} else if (status == CANT_ATTACK) {
					SetMoveAnim();
					break;
				}
			}
			SetMoveAnim();
			break;
		}
		case OBJECTIVE_KILL_CHAR_ON_BOAT:
			SetPedStats(PEDSTAT_TOUGH_GUY);
			if (InVehicle()) {
				CVehicle *vehicle = m_pMyVehicle;
				if (m_pedInObjective && m_pedInObjective->m_pCurrentPhysSurface != vehicle) {
					bObjectiveCompleted = true;
					ClearObjective();
					CCarCtrl::SwitchVehicleToRealPhysics(m_pMyVehicle);
					m_pMyVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
					m_pMyVehicle->AutoPilot.m_nCruiseSpeed =
						m_pMyVehicle->pHandling->Transmission.fMaxCruiseVelocity * GAME_SPEED_TO_CARAI_SPEED;
					m_pMyVehicle->SetStatus(STATUS_PHYSICS);
				} else {
					SetObjective(OBJECTIVE_LEAVE_CAR, vehicle);
				}
			} else if (!GetPedInObjective() || GetPedInObjective()->GetPedState() == PED_DIE ||
				GetPedInObjective()->GetPedState() == PED_DEAD ||
				(m_pCurrentPhysSurface && GetPedInObjective()->m_pCurrentPhysSurface &&
					GetPedInObjective()->m_pCurrentPhysSurface != m_pCurrentPhysSurface && !InVehicle())) {
				ClearLookFlag();
				SetMoveAnim();
				if (m_pCurrentPhysSurface && m_pCurrentPhysSurface->IsVehicle())
					SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, m_pCurrentPhysSurface);
			} else {
				CVehicle *boatWeAreOn = NULL;
				if (m_pCurrentPhysSurface && m_pCurrentPhysSurface->GetType() == ENTITY_TYPE_VEHICLE &&
					(((CVehicle *)m_pCurrentPhysSurface)->GetVehicleType() == VEHICLE_TYPE_BOAT ||
						((CVehicle *)m_pCurrentPhysSurface)->GetVehicleType() == VEHICLE_TYPE_JETSKI))
					boatWeAreOn = (CVehicle *)m_pCurrentPhysSurface;
				if (m_nPedType == PEDTYPE_COP) {
					if (boatWeAreOn) {
						if (GetPedInObjective() && GetPedInObjective()->GetPedState() == PED_DRIVING &&
							GetPedInObjective()->m_pMyVehicle == boatWeAreOn) {
							if (GetPedInObjective()->IsPlayer())
								((CCopPed *)this)->SetArrestPlayer(GetPedInObjective());
							else
								SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, boatWeAreOn);
						} else if (GetPedInObjective())
							SetObjective(OBJECTIVE_KILL_CHAR_ANY_MEANS, GetPedInObjective());
						else
							ClearObjective();
					} else if (GetIsInWater())
						SetDrowning();
				} else if (boatWeAreOn) {
					CVector runTo = boatWeAreOn->GetPosition() - boatWeAreOn->GetForward() * 10.0f;
					SetObjective(OBJECTIVE_RUN_TO_AREA, runTo);
				} else if (GetPedInObjective()) {
					SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, GetPedInObjective());
				}
				SetMoveAnim();
			}
			break;
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
		case OBJECTIVE_HASSLE_CHAR: {
			if (GetPedInObjective()) {
				float safeDistance = 2.0f;
				if (GetPedInObjective()->InVehicle())
					safeDistance = 3.0f;
				if (GetObjective() == OBJECTIVE_HASSLE_CHAR)
					safeDistance = 1.0f;
				float distWithTargetSc = distWithTarget.Magnitude();
				if (m_nPedStateTimer < CTimer::GetTimeInMilliseconds()) {
					if (distWithTargetSc > safeDistance) {
						SetSeek(GetPedInObjective(), safeDistance);
						if (distWithTargetSc < 5.0f) {
							if (m_leader && m_leader->GetMoveState() != PEDMOVE_STILL &&
								m_leader->GetMoveState() != PEDMOVE_NONE) {
								if (m_leader->IsPlayer()) {
									if (distWithTargetSc < 3.0f || FindPlayerPed()->m_fMoveSpeed < 1.3f)
										SetMoveState(PEDMOVE_WALK);
									else
										SetMoveState(PEDMOVE_RUN);
								} else {
									SetMoveState(m_leader->GetMoveState());
								}
							} else if (distWithTargetSc > 3.0f) {
								SetMoveState(PEDMOVE_RUN);
							} else {
								SetMoveState(PEDMOVE_WALK);
							}
						} else if (m_leader && m_leader->GetMoveState() == PEDMOVE_SPRINT) {
							SetMoveState(PEDMOVE_SPRINT);
						} else {
							SetMoveState(PEDMOVE_RUN);
						}
					} else {
						SetScriptObjectiveCompleted(true);
						if (GetPedState() != PED_ATTACK && !GetFight(this)->m_opponent) {
							SetIdle();
							if (m_pLookTarget)
								m_pLookTarget->CleanUpOldReference(&m_pLookTarget);
							m_pLookTarget = GetPedInObjective();
							if (m_pLookTarget)
								m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
							TurnBody();
						}
						if (distWithTargetSc <= 2.0f)
							SetMoveState(PEDMOVE_STILL);
						else
							SetMoveState(GetPedInObjective()->GetMoveState());
						if (GetObjective() == OBJECTIVE_HASSLE_CHAR) {
							Say(SOUND_PED_COP_ASK_FOR_ID);
							GetPedInObjective()->Say(SOUND_PED_INNOCENT);
							m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 3000;
							GetPedInObjective()->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 3000;
							SetObjective(OBJECTIVE_WANDER);
							GetPedInObjective()->SetObjective(OBJECTIVE_WANDER);
							float distX = GetPosition().x - GetPedInObjective()->GetPosition().x;
							float distY = GetPosition().y - GetPedInObjective()->GetPosition().y;
							m_nPathDir = CGeneral::GetNodeHeadingFromVector(distX, distY);
							GetPedInObjective()->m_nPathDir = CGeneral::GetNodeHeadingFromVector(-distX, -distY);
						}
					}
					if (GetObjective() == OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING && GetMoveState() > PEDMOVE_STILL)
						SetMoveState(PEDMOVE_WALK);
				}
			} else {
				SetObjective(OBJECTIVE_NONE);
			}
			break;
		}
		case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION: {
			if (GetPedInObjective()) {
				CVector posToGo;
				posToGo = GetFormationPosition();
				distWithTarget = posToGo - carOrOurPos;
				SetSeek(posToGo, 1.0f);
				if (distWithTarget.Magnitude() > 3.0f) {
					SetSeek(posToGo, 1.0f);
					SetMoveState(PEDMOVE_RUN);
				} else {
					SetSeek(posToGo, 1.0f);
					if (GetPedInObjective() && GetPedInObjective()->GetMoveState() != PEDMOVE_STILL)
						SetMoveState(GetPedInObjective()->GetMoveState());
				}
			} else {
				SetObjective(OBJECTIVE_NONE);
			}
			break;
		}
		case OBJECTIVE_DESTROY_CAR: {
			if (GetCarInObjective()) {
				if (GetFight(this)->m_opponent)
					break;
				float distWithTargetSc = distWithTarget.Magnitude();
				CWeaponInfo *wepInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
				float wepRange = wepInfo->m_fRange;
				m_pLookTarget = GetCarInObjective();
				if (m_pLookTarget)
					m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
				SetSeekTarget(GetCarInObjective());
				TurnBody();
				if (distWithTargetSc >= wepRange)
					SetStayInSamePlace(false);
				// it burns from 250 on
				if ((wepInfo->m_eWeaponFire != WEAPON_FIRE_MELEE && GetCarInObjective()->m_fHealth <= 0.0f) ||
					GetCarInObjective()->m_fHealth <= 250.0f) {
					ClearLookFlag();
					SetScriptObjectiveCompleted(true);
					SetStayInSamePlace(false);
				} else if (m_attackTimer < CTimer::GetTimeInMilliseconds() && distWithTargetSc < wepRange) {
					CVector ourHead(0.5f, 0.0f, 0.6f);
					CVector maxShotPos;
					ourHead = GetMatrix() * ourHead;
					maxShotPos = GetCarInObjective()->GetPosition();
					float shotRange = GetShotRange(wepInfo);
					maxShotPos -= ourHead;
					maxShotPos *= shotRange / maxShotPos.Magnitude();
					maxShotPos += ourHead;
					CColPoint foundCol;
					CEntity *foundEnt;
					CWorld::bIncludeDeadPeds = true;
					CWorld::ProcessLineOfSight(
						ourHead, maxShotPos, foundCol, foundEnt, true, true, true, true, false, true, false);
					CWorld::bIncludeDeadPeds = false;
					if (foundEnt == GetCarInObjective()) {
						if (GetPedState() != PED_FIGHT) {
							SetMoveState(PEDMOVE_STILL);
							SetMoveAnim();
							bKindaStayInSamePlace = true;
							SetAttack(GetCarInObjective());
							SetWeaponLockOnTarget(GetCarInObjective());
							SetShootTimer(CGeneral::GetRandomNumberInRange(500, 2000));
						}
						if (distWithTargetSc > 10.0f && !bKindaStayInSamePlace) {
							SetAttackTimer(CGeneral::GetRandomNumberInRange(2000, 5000));
						} else {
							SetAttackTimer(CGeneral::GetRandomNumberInRange(50, 300));
						}
					}
				} else if (GetPedState() != PED_ATTACK && !bKindaStayInSamePlace) {
					if (wepRange > 5.0f) {
						SetSeek(GetCarInObjective(), wepRange * 0.25f);
						SetMoveState(PEDMOVE_RUN);
					} else if (Abs(distWithTarget.x) > wepRange || Abs(distWithTarget.y) > wepRange ||
						(distWithTarget.z > -1.0f && distWithTarget.z < 0.3f)) {
						SetSeek(GetCarInObjective(), 3.0f);
						SetMoveState(PEDMOVE_RUN);
					} else {
						SetIdle();
					}
				}
				SetLookFlag(GetCarInObjective(), false);
				TurnBody();
			} else {
				ClearLookFlag();
				bObjectiveCompleted = true;
			}
			break;
		}
		case OBJECTIVE_CATCH_TRAIN: {
			if (!GetCarInObjective()) {
				float closestCarDist = 15.0f;
				int16 lastVehicle;
				CEntity *vehicles[8];
				CVector vehDistVec;
				CWorld::FindObjectsInRange(
					CVector(GetPosition()), 10.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
				CVehicle *trainToEnter = NULL;
				for (int16 i = 0; i < lastVehicle; i++) {
					CVehicle *nearVeh = (CVehicle *)vehicles[i];
					if (nearVeh->GetVehicleType() == VEHICLE_TYPE_TRAIN) {
						vehDistVec = nearVeh->GetPosition() - GetPosition();
						float vehDist = vehDistVec.Magnitude();
						if (vehDist < closestCarDist && GetPedInObjective()->m_pMyVehicle != nearVeh) {
							trainToEnter = nearVeh;
							closestCarDist = vehDist;
						}
					}
				}
				if (trainToEnter) {
					SetCarInObjective(trainToEnter);
				}
			} else {
				SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, GetCarInObjective());
			}
			break;
		}
		case OBJECTIVE_AIM_GUN_AT:
			if (GetPedInObjective()) {
				if (!bObstacleShowedUpDuringKillObjective)
					SetPointGunAt(GetPedInObjective());
				if (GetMoveState() == PEDMOVE_STILL && IsPedInControl()) {
					SetLookFlag(GetPedInObjective(), false);
					TurnBody();
				}
			} else {
				ClearObjective();
			}
			break;
		case OBJECTIVE_MUG_CHAR: {
			if (GetPedInObjective()) {
				if (GetPedInObjective()->IsPlayer() || GetPedInObjective()->InVehicle() ||
					GetPedInObjective()->m_fHealth <= 0.0f || GetPedInObjective()->GetMoveState() > PEDMOVE_WALK) {
					ClearObjective();
					return;
				}
				if (GetPedInObjective()->GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT &&
					GetPedInObjective()->GetPedInObjective() == this) {
					SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, GetPedInObjective());
					SetMoveState(PEDMOVE_SPRINT);
					return;
				}
				if (GetPedInObjective()->GetPedState() == PED_FLEE_ENTITY && GetFleeFrom() == this ||
					GetPedInObjective()->GetObjective() == OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE &&
						GetPedInObjective()->GetPedInObjective() == this) {
					ClearObjective();
					SetFlee(GetPedInObjective(), 15000);
					bUsePedNodeSeek = true;
					ClearNextPathNode();
					SetMoveState(PEDMOVE_WALK);
					return;
				}
				CVector dist = GetPedInObjective()->GetPosition() - GetPosition();
				float distWithTargetScSqr = dist.MagnitudeSqr();
				if (distWithTargetScSqr > SQR(10.0f)) {
					ClearObjective();
					SetWanderPath(CGeneral::GetRandomNumber() & 7);
				} else {
					if (distWithTargetScSqr > SQR(1.4f)) {
						SetSeek(GetPedInObjective(), 1.0f);
						CAnimBlendAssociation *walkAssoc =
							GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_WALK);
						if (walkAssoc)
							walkAssoc->speed = 1.3f;
					} else {
						CAnimBlendAssociation *reloadAssoc =
							GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_PARTIAL_FUCKU);
						m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(GetPedInObjective()->GetPosition().x,
							GetPedInObjective()->GetPosition().y, GetPosition().x, GetPosition().y);
						if (!reloadAssoc && GetPedInObjective()->IsPedShootable()) {
							eWeaponType weaponType = GetWeapon()->m_eWeaponType;
							if (weaponType != WEAPONTYPE_UNARMED && weaponType != WEAPONTYPE_BASEBALLBAT)
								SetCurrentWeapon(WEAPONTYPE_UNARMED);
							reloadAssoc = BlendAnimation(
								(RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_PARTIAL_FUCKU, 8.0f);
							reloadAssoc->flags |= ASSOC_DELETEFADEDOUT;
							reloadAssoc->flags |= ASSOC_FADEOUTWHENDONE;
						} else {
							if (reloadAssoc && (!reloadAssoc->IsRunning() || reloadAssoc->GetProgress() > 0.8f)) {
								reloadAssoc = BlendAnimation(
									(RslElementGroup *)m_rslObject, ASSOCGRP_UNARMED, ANIM_MELEE_ATTACK, 8.0f);
								reloadAssoc->flags |= ASSOC_DELETEFADEDOUT;
								reloadAssoc->flags |= ASSOC_FADEOUTWHENDONE;
								GetPedInObjective()->ReactToAttack(this);
								GetPedInObjective()->Say(SOUND_PED_ROBBED);
								Say(SOUND_PED_MUGGING);
								bRichFromMugging = true;
								ClearObjective();
								// ClearObjective() usually clears GetPedInObjective(): the original reads it all the
								// same
								if (GetPedInObjective()->GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT &&
									GetPedInObjective()->GetPedInObjective() == this) {
									SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, GetPedInObjective());
									SetMoveState(PEDMOVE_SPRINT);
									SetLastPedState(PED_WANDER_PATH);
								} else {
									SetFlee(GetPedInObjective(), 15000);
									bUsePedNodeSeek = true;
									ClearNextPathNode();
									SetMoveState(PEDMOVE_WALK);
									SetLastPedState(PED_WANDER_PATH);
								}
							}
						}
					}
				}
			} else {
				m_objective = OBJECTIVE_NONE;
				ClearObjective();
			}
		}
		// fall through
		case OBJECTIVE_WANDER:
			if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer && !InVehicle()) {
				m_leaveCarTimer = 0;
				m_objective = OBJECTIVE_NONE;
				SetWanderPath(m_nPathDir);
			}
			break;
		}
		if (bObjectiveCompleted || m_objectiveTimer != 0 && CTimer::GetTimeInMilliseconds() > m_objectiveTimer) {
			bool wander = CharCreatedBy == RANDOM_CHAR && !InVehicle();
			bool restore = true;
			if (wander && GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT && GetPedState() == PED_FIGHT &&
				GetFight(this)->m_opponent && GetFight(this)->m_opponent->IsPed() &&
				!((CPed *)GetFight(this)->m_opponent)->DyingOrDead()) {
				// does not stop in the middle of a fight
				restore = false;
				if (m_objectiveTimer) {
					m_objectiveTimer = CTimer::GetTimeInMilliseconds() - 1;
					SetObjectiveTimer(2000);
				}
			}
			if (restore) {
				RestorePreviousObjective();
				if (m_objectiveTimer > CTimer::GetTimeInMilliseconds() || !m_objectiveTimer)
					m_objectiveTimer = CTimer::GetTimeInMilliseconds() - 1;
				if (wander) {
					m_nPedState = PED_IDLE;
					SetWanderPath(CGeneral::GetRandomNumber() & 7);
				} else if (IsPedInControl()) {
					RestorePreviousState();
				}
				ClearAimFlag();
				ClearLookFlag();
			}
		}
	}
}

void
CPed::SetFollowRoute(int16 currentPoint, int16 routeType)
{
	m_routeLastPoint = currentPoint;
	m_routeStartPoint = CRouteNode::GetRouteStart(currentPoint);
	m_routePointsPassed = 0;
	m_routeType = routeType;
	m_routePointsBeingPassed = 1;
	m_objective = OBJECTIVE_FOLLOW_ROUTE;
	m_nextRoutePointPos = CRouteNode::GetPointPosition(GetNextPointOnRoute());
}

int16
CPed::GetNextPointOnRoute()
{
	int16 nextPoint = m_routeStartPoint + m_routePointsPassed + m_routePointsBeingPassed;
	// Route is complete
	if (nextPoint < 0 || nextPoint > NUMPEDROUTES || CRouteNode::GetRouteThisPointIsOn(nextPoint) != m_routeLastPoint) {
		switch (m_routeType) {
		case PEDROUTE_STOP_WHEN_DONE: nextPoint = -1; break;
		case PEDROUTE_GO_BACKWARD_WHEN_DONE:
			m_routePointsBeingPassed = -m_routePointsBeingPassed;
			nextPoint = m_routeStartPoint + m_routePointsPassed + m_routePointsBeingPassed;
			break;
		case PEDROUTE_GO_TO_START_WHEN_DONE:
			m_routePointsPassed = -1;
			nextPoint = m_routeStartPoint + m_routePointsPassed + m_routePointsBeingPassed;
			break;
		default: break;
		}
	}
	return nextPoint;
}

CVehicleDoorInfo::CVehicleDoorInfo(CVehicle *vehicle, uint32 component)
{
	bool isBike;
	if (vehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE || vehicle->m_vehType == VEHICLE_TYPE_JETSKI)
		isBike = true;
	else
		isBike = false;
	switch (component) {
	case CAR_DOOR_LF:
	case CAR_WINDSCREEN:
		m_door = DOOR_FRONT_LEFT;
		m_occupant = vehicle->pDriver;
		if (isBike)
			m_flag = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
		else
			m_flag = CAR_DOOR_FLAG_LF;
		break;
	case CAR_DOOR_LR:
		m_door = DOOR_REAR_LEFT;
		if (isBike) {
			m_occupant = vehicle->GetPassenger(0);
			m_flag = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
		} else {
			m_occupant = vehicle->GetPassenger(1);
			m_flag = CAR_DOOR_FLAG_LR;
		}
		break;
	case CAR_DOOR_RF:
		m_door = DOOR_FRONT_RIGHT;
		if (isBike) {
			m_occupant = vehicle->pDriver;
			m_flag = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
		} else {
			m_occupant = vehicle->GetPassenger(0);
			m_flag = CAR_DOOR_FLAG_RF;
		}
		break;
	case CAR_DOOR_RR:
		m_door = DOOR_REAR_RIGHT;
		if (isBike) {
			m_occupant = vehicle->GetPassenger(0);
			m_flag = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
		} else {
			m_occupant = vehicle->GetPassenger(2);
			m_flag = CAR_DOOR_FLAG_RR;
		}
		break;
	default:
		m_occupant = NULL;
		m_door = DOOR_FRONT_LEFT;
		m_flag = 0;
		break;
	}
	if (vehicle->m_nNumMaxPassengers == 0)
		m_flag = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RF | CAR_DOOR_FLAG_RR;
	m_vehicle = vehicle;
}

bool
CPed::CanSeeEntity(CEntity *entity, float threshold)
{
	float neededAngle = DEGTORAD(CGeneral::GetAngleBetweenPoints(
		entity->GetPosition().x, entity->GetPosition().y, GetPosition().x, GetPosition().y));
	if (neededAngle > TWOPI)
		neededAngle -= TWOPI;
	else if (neededAngle < 0.0f)
		neededAngle += TWOPI;
	float ourAngle = m_fRotationCur;
	if (ourAngle > TWOPI)
		ourAngle -= TWOPI;
	else if (ourAngle < 0.0f)
		ourAngle += TWOPI;
	float neededTurn = Abs(neededAngle - ourAngle);
	if (neededTurn < threshold || TWOPI - threshold < neededTurn)
		return true;
	return false;
}

bool
CPed::SelectGunIfArmed()
{
	for (int i = 0; i < TOTAL_WEAPON_SLOTS; i++) {
		CWeapon &weapon = m_weapons[i];
		if (weapon.m_nAmmoTotal > 0 && weapon.IsTypeGun()) {
			SetCurrentWeapon(i);
			return true;
		}
	}
	SetCurrentWeapon(WEAPONTYPE_UNARMED);
	return false;
}

void
CPed::ReactToPointGun(CEntity *entWithGun)
{
	CPed *pedWithGun = (CPed *)entWithGun;
	int waitTime;
	CVector2D dist(GetPosition().x - pedWithGun->GetPosition().x, GetPosition().y - pedWithGun->GetPosition().y);
	if (IsPlayer() || !IsPedInControl() || (CharCreatedBy == MISSION_CHAR && !bCrouchWhenScared) ||
		m_leader == pedWithGun || m_nWaitState == WAITSTATE_PLAYANIM_HANDSUP ||
		m_nWaitState == WAITSTATE_PLAYANIM_HANDSCOWER || dist.MagnitudeSqr() > 225.0f ||
		(IsInPlayersGang() && pedWithGun == FindPlayerPed()))
		return;
	if (m_leader) {
		if (FindPlayerPed() == m_leader)
			return;
		ClearLeader();
	}
	if (m_pedStats->m_flags & STAT_GUN_PANIC && (GetPedState() != PED_ATTACK || GetWeapon()->IsTypeMelee()) &&
		GetPedState() != PED_FLEE_ENTITY && GetPedState() != PED_AIM_GUN) {
		waitTime = CGeneral::GetRandomNumberInRange(3000, 6000);
		SetWaitState(WAITSTATE_PLAYANIM_HANDSCOWER, &waitTime);
		Say(118, 1500);
		m_pLookTarget = pedWithGun;
		m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
		SetMoveState(PEDMOVE_NONE);
		return;
	}
	if (m_nPedType == pedWithGun->m_nPedType)
		return;
	if (IsGangMember() || m_nPedType == PEDTYPE_EMERGENCY || m_nPedType == PEDTYPE_FIREMAN)
		RegisterThreatWithGangPeds(pedWithGun);
	if (m_nPedType == PEDTYPE_COP && pedWithGun->IsPlayer()) {
		((CPlayerPed *)pedWithGun)->m_Wanted.SetWantedLevelNoDrop(2);
		if (bCrouchWhenShooting || bKindaStayInSamePlace) {
			SetDuck(CGeneral::GetRandomNumberInRange(1000, 3000));
			return;
		}
	}
	if (m_nPedType != PEDTYPE_COP && (GetPedState() != PED_ATTACK || GetWeapon()->IsTypeMelee()) &&
		(GetPedState() != PED_FLEE_ENTITY || (pedWithGun->IsPlayer() && GetFleeFrom() != pedWithGun)) &&
		GetPedState() != PED_AIM_GUN && GetObjective() != OBJECTIVE_KILL_CHAR_ON_FOOT) {
		waitTime = CGeneral::GetRandomNumberInRange(3000, 6000);
		SetWaitState(WAITSTATE_PLAYANIM_HANDSUP, &waitTime);
		Say(118);
		m_pLookTarget = pedWithGun;
		m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
		SetMoveState(PEDMOVE_NONE);
		if (GetPedState() == PED_FLEE_ENTITY) {
			SetFleeFrom(pedWithGun);
		}
		if (FindPlayerPed() == pedWithGun && bRichFromMugging) {
			int money = CGeneral::GetRandomNumberInRange(100, 300);
			int pickupCount = money / 40 + 1;
			int moneyPerPickup = money / pickupCount;
			for (int i = 0; i < pickupCount; i++) {
				bool found;
				CVector pickupPos = GetPosition();
				pickupPos.x += Sin((CGeneral::GetRandomNumber() & 0xFF) * (TWOPI / 256.0f)) * 1.5f;
				pickupPos.y += Cos((CGeneral::GetRandomNumber() & 0xFF) * (TWOPI / 256.0f)) * 1.5f;
				pickupPos.z = CWorld::FindGroundZFor3DCoord(pickupPos.x, pickupPos.y, pickupPos.z, &found) + 0.5f;
				if (found)
					CPickups::GenerateNewOne(CVector(pickupPos), gpModelIndices->MI_MONEY, PICKUP_MONEY,
						moneyPerPickup + (CGeneral::GetRandomNumber() & 7), 0, false, NULL);
			}
			bRichFromMugging = false;
		}
	}
}

// new in VCS, name ours: called by CWeapon::Fire for the ped the shooter points the gun at
void
CPed::ReactToBeingAimedAt(CEntity *shooter)
{
	if (IsInPlayersGang() && shooter->IsPed() && ((CPed *)shooter)->IsPlayer())
		return;
	if (IsPlayer() && shooter->IsPed()) {
		InformMyGangOfAttack(shooter);
		SetLookFlag(shooter, true, false);
		SetLookTimer(700);
	}
}

void
CPed::ReactToAttack(CEntity *attacker)
{
	CPed *attackerPed = NULL;
	if (attacker->IsPed())
		attackerPed = (CPed *)attacker;
	if (CharCreatedBy == RANDOM_CHAR && m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT && attackerPed &&
		m_pedInObjective == attackerPed) {
		SetObjectiveTimer(0);
		SetObjectiveTimer(20000);
	}
	if (m_nPedState == PED_FIGHT || IsPlayer())
		return;
	if (GetPedState() == PED_DRIVING && InVehicle() && m_pMyVehicle &&
		(m_pMyVehicle->pDriver == this ||
			m_pMyVehicle->pDriver && m_pMyVehicle->pDriver->GetPedState() == PED_DRIVING &&
				m_pMyVehicle->pDriver->GetObjective() != OBJECTIVE_LEAVE_CAR_AND_DIE)) {
		if (m_pMyVehicle->VehicleCreatedBy == RANDOM_VEHICLE &&
			(m_pMyVehicle->GetStatus() == STATUS_SIMPLE || m_pMyVehicle->GetStatus() == STATUS_PHYSICS) &&
			m_pMyVehicle->AutoPilot.m_nCarMission == MISSION_CRUISE) {
			CCarCtrl::SwitchVehicleToRealPhysics(m_pMyVehicle);
			m_pMyVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			m_pMyVehicle->AutoPilot.m_nCruiseSpeed =
				GAME_SPEED_TO_CARAI_SPEED * m_pMyVehicle->pHandling->Transmission.fMaxCruiseVelocity;
			m_pMyVehicle->SetStatus(STATUS_PHYSICS);
		}
	} else if ((IsPedInControl() || GetPedState() == PED_DRIVING) &&
		(CharCreatedBy != MISSION_CHAR || bRespondsToThreats)) {
		if (m_leader != attacker && (!m_leader || FindPlayerPed() != m_leader) && attackerPed) {
			if (bNotAllowedToDuck) {
				if (!attackerPed->GetWeapon()->IsTypeMelee()) {
					m_duckAndCoverTimer = CTimer::GetTimeInMilliseconds();
					return;
				}
			} else if (bCrouchWhenShooting || bKindaStayInSamePlace) {
				SetDuck(CGeneral::GetRandomNumberInRange(1000, 3000));
				return;
			}
			if (m_nWaitState == WAITSTATE_STRIPPER) {
				ClearWaitState();
				SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, attacker);
				SetObjectiveTimer(20000);
			} else {
				if (m_pedStats->m_fear > 100 - attackerPed->m_pedStats->m_temper) {
					SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, attacker);
					SetMoveState(PEDMOVE_RUN);
					if (attackerPed->GetWeapon()->IsTypeMelee())
						Say(SOUND_PED_FLEE_RUN);
				} else if (m_pedStats != ((CPed *)attacker)->m_pedStats) {
					bool flee; // not set in all cases in the original either
					if ((attackerPed->m_nGangsThatDoNotAttack >> (m_nPedType - PEDTYPE_GANG1)) & 1)
						;
					else if (IsFreeToAttack(attackerPed))
						flee = false;
					if (!flee) {
						if (IsGangMember() || m_nPedType == PEDTYPE_EMERGENCY || m_nPedType == PEDTYPE_FIREMAN)
							RegisterThreatWithGangPeds(attacker);
						int32 numGuards = 0;
						switch (m_nPedType) {
						case PEDTYPE_COP:
						case PEDTYPE_GANG4:
						case PEDTYPE_GANG5: numGuards++; break;
						}
						if (attacker->IsPed()) {
							switch (((CPed *)attacker)->m_nPedType) {
							case PEDTYPE_COP:
							case PEDTYPE_GANG4:
							case PEDTYPE_GANG5: numGuards++; break;
							}
						}
						if (numGuards != 2 &&
							(attackerPed->GetWeapon()->IsTypeMelee() || !GetWeapon()->IsTypeMelee())) {
							SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, attacker);
							SetObjectiveTimer(20000);
						} else {
							SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, attacker);
							SetMoveState(PEDMOVE_RUN);
						}
					} else {
						SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, attacker);
						SetMoveState(PEDMOVE_RUN);
					}
				}
			}
		}
	}
}

void
CPed::PedAnimAlignCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	if (animAssoc) {
		if (animAssoc == ped->GetVehicleAnim())
			ped->SetVehicleAnim(NULL);
		animAssoc->blendDelta = -1000.0f;
	}
	if (veh == NULL || veh->GetStatus() == STATUS_WRECKED)
		return;
	if (!(ped->GetPedState() == PED_ENTER_CAR || ped->GetPedState() == PED_CARJACK)) {
		if (ped->GetPedState() != PED_DRIVING)
			ped->QuitEnteringCar();
		return;
	}
	uint32 door = ped->m_vehDoor;
	if (door == 0 || ped->m_fHealth == 0.0f) {
		ped->QuitEnteringCar();
		return;
	}
	CVehicleDoorInfo info(veh, door);
	veh->PedStartOpeningDoor(ped, info.m_door);
}

void
CPed::PedAnimDoorOpenCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	if (veh == NULL || veh->GetStatus() == STATUS_WRECKED)
		return;
	if (ped->m_nPedState != PED_ENTER_CAR && ped->m_nPedState != PED_CARJACK) {
		if (ped->m_nPedState != PED_DRIVING)
			ped->QuitEnteringCar();
		return;
	}
	CVehicleDoorInfo info(veh, ped->GetVehDoor());
	CPedVehicleAnim anim(ped, veh, info.m_door);
	if (info.IsDoor(DOOR_FRONT_RIGHT) && info.m_occupant == NULL && ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER)
		info.m_occupant = veh->pDriver;
	if (ped->m_fHealth == 0.0f ||
		(CPad::GetPad(0)->ArePlayerControlsDisabled() && info.m_occupant && info.m_occupant->IsPlayer())) {
		ped->QuitEnteringCar();
		return;
	}
	bool vehUpsideDown = false;
	if (veh->IsUpsideDown())
		vehUpsideDown = true;
	if (ped->bCancelEnteringCar) {
		if (ped->IsPlayer() && veh->pDriver && veh->pDriver->m_nPedType == PEDTYPE_COP)
			FindPlayerPed()->SetWantedLevelNoDrop(1);
		ped->QuitEnteringCar();
		ped->RestorePreviousObjective();
		ped->bCancelEnteringCar = false;
		return;
	}
	if (!veh->IsDoorMissing(info.m_door) && veh->m_vehType == VEHICLE_TYPE_CAR)
		((CAutomobile *)veh)->SetDoorSwinging(info.m_door);
	if (veh->m_vecMoveSpeed.Magnitude() > 0.2f) {
		ped->QuitEnteringCar();
		if (ped->GetVehDoor() == CAR_DOOR_LF || ped->GetVehDoor() == CAR_DOOR_LR)
			ped->SetFall(1000, ANIM_STD_HIGHIMPACT_RIGHT, false);
		else
			ped->SetFall(1000, ANIM_STD_HIGHIMPACT_LEFT, false);
		return;
	}
	veh->ProcessOpenDoor(ped->GetVehDoor(), ANIM_STD_CAR_OPEN_DOOR_LHS, 1.0f);
	if (ped->m_nPedState == PED_CARJACK && !veh->bIsBus) {
		if (vehUpsideDown) {
			ped->QuitEnteringCar();
			if (ped->m_nPedType == PEDTYPE_COP)
				((CCopPed *)ped)->SetArrestPlayer(ped->m_pedInObjective);
		}
		if (info.IsLeft()) {
			if (info.m_occupant) {
				if (info.m_occupant->m_nPedState == PED_DRIVING && !info.m_occupant->bDontDragMeOutCar) {
					anim.Add(VEHICLEACTION_PULL_OUT_PED);
					ped->GetVehicleAnim()->SetFinishCallback(PedAnimPullPedOutCB, ped);
				} else {
					ped->QuitEnteringCar();
					info.m_occupant = NULL;
				}
			} else {
				anim.Add(VEHICLEACTION_GET_IN);
				ped->GetVehicleAnim()->SetFinishCallback(PedAnimGetInCB, ped);
			}
		} else {
			if (info.m_occupant && !info.m_occupant->bDontDragMeOutCar) {
				if (info.m_occupant->m_nPedState == PED_DRIVING) {
					anim.Add(VEHICLEACTION_PULL_OUT_PED);
					ped->GetVehicleAnim()->SetFinishCallback(PedAnimPullPedOutCB, ped);
				} else {
					ped->QuitEnteringCar();
					info.m_occupant = NULL;
				}
			} else if (ped->m_nPedType == PEDTYPE_COP) {
				CPed *victim = ped->m_pedInObjective;
				ped->QuitEnteringCar();
				if (victim && victim->m_nPedState == PED_DRIVING) {
					veh->SetStatus(STATUS_PLAYER_DISABLED);
					if (victim->IsPlayer())
						((CCopPed *)ped)->SetArrestPlayer(victim);
					else {
						ped->ClearObjective();
						ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
					}
				} else if (!veh->IsDoorMissing(DOOR_FRONT_RIGHT))
					((CAutomobile *)veh)->SetDoorSwinging(DOOR_FRONT_RIGHT);
			} else {
				anim.Add(VEHICLEACTION_GET_IN);
				ped->GetVehicleAnim()->SetFinishCallback(PedAnimGetInCB, ped);
			}
		}
		if (info.m_occupant) {
			CPlayerPed *player = NULL;
			CCopPed *cop = NULL;
			veh->MakeNonDraggedPedsLeaveVehicle(info.m_occupant, ped, player, cop);
			if (player && cop) {
				cop->QuitEnteringCar();
				veh->SetStatus(STATUS_PLAYER_DISABLED);
				cop->SetArrestPlayer(player);
			}
			if (player != info.m_occupant) {
				if (!info.m_occupant->bDontDragMeOutCar)
					info.m_occupant->SetBeingDraggedFromCar(veh, ped->GetVehDoor(), false);
				if (info.m_occupant->IsGangMember())
					info.m_occupant->RegisterThreatWithGangPeds(ped);
			}
		}
	} else
		veh->PedStartGettingIn(ped);
}

void
CPed::PedAnimPullPedOutCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	CPad *pad;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	if (ped->m_nPedState != PED_ENTER_CAR && ped->m_nPedState != PED_CARJACK) {
		if (ped->m_nPedState != PED_DRIVING)
			ped->QuitEnteringCar();
		return;
	}
	if (veh == NULL || veh->GetStatus() == STATUS_WRECKED)
		return;
	if (ped->IsPlayer()) {
		switch (ped->m_nPedType) {
		case PEDTYPE_PLAYER1: pad = CPad::GetPad(0); break;
		case PEDTYPE_PLAYER2: pad = CPad::GetPad(1); break;
		case PEDTYPE_PLAYER3: pad = CPad::GetPad(2); break;
		case PEDTYPE_PLAYER4: pad = CPad::GetPad(3); break;
		default: pad = NULL; break;
		}
		if (!pad->ArePlayerControlsDisabled()) {
			if (pad->GetTarget() || pad->GetLeftStickX() || pad->GetLeftStickY() || pad->GetDPadUp() ||
				pad->GetDPadDown() || pad->GetDPadLeft() || pad->GetDPadRight()) {
				ped->QuitEnteringCar();
				ped->RestorePreviousObjective();
				return;
			}
		}
	}
	if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER)
		veh->PedStartGettingInAfterPullOut(ped);
	else
		ped->QuitEnteringCar();
}

void
CPed::PedAnimGetInCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	if (veh == NULL || veh->GetStatus() == STATUS_WRECKED || ped->m_nPedState == PED_DIE ||
		ped->m_nPedState == PED_DEAD)
		return;
	if (ped->m_nPedState != PED_ENTER_CAR && ped->m_nPedState != PED_CARJACK) {
		if (ped->m_nPedState != PED_DRIVING)
			ped->QuitEnteringCar();
		return;
	}
	ped->RemoveWeaponWhenEnteringVehicle();
	if (ped->IsPlayer() && ped->bGonnaKillTheCarJacker && ((CPlayerPed *)ped)->m_pArrestingCop) {
		PedSetInCarCB(NULL, ped);
		ped->SetLastPedState(ped->m_nPedState);
		ped->SetPedState(PED_ARRESTED);
		ped->bGonnaKillTheCarJacker = false;
		if (ped->m_pMyVehicle) {
			ped->m_pMyVehicle->m_nNumGettingIn = 0;
			ped->m_pMyVehicle->m_nGettingInFlags = 0;
			ped->m_pMyVehicle->SetHandbrake(true);
			ped->m_pMyVehicle->SetStatus(STATUS_PLAYER_DISABLED);
		}
		return;
	}
	if (ped->IsPlayer() && ped->m_vehDoor == CAR_DOOR_LF &&
		(Pads[0].GetAccelerate() >= 255.0f || Pads[0].GetBrake() >= 255.0f) && veh->m_vehType == VEHICLE_TYPE_CAR &&
		!veh->GetDriver()) {
		if (!animAssoc || animAssoc->GetAnimId() != ANIM_STD_CAR_JUMP_IN_LO_LHS)
			if (((CAutomobile *)veh)->Damage.GetDoorStatus(DOOR_FRONT_LEFT) != DOOR_STATUS_MISSING)
				((CAutomobile *)veh)->SetDoorSwinging(DOOR_FRONT_LEFT);
		PedSetInCarCB(NULL, ped);
		return;
	}
	if (veh->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE || veh->m_vehType == VEHICLE_TYPE_JETSKI) {
		PedSetInCarCB(NULL, ped);
		return;
	}
	CVehicleDoorInfo info(veh, ped->m_vehDoor);
	CPedVehicleAnim anim(ped, veh, info.m_door);
	bool closeDoor = true;
	if (veh->IsOpenTopCar() && info.m_door == DOOR_FRONT_LEFT && veh->IsDoorClosed(DOOR_FRONT_LEFT))
		closeDoor = false;
	else if (!ped->m_pMyVehicle->IsDoorMissing(info.m_door) && ped->m_pMyVehicle->m_vehType == VEHICLE_TYPE_CAR)
		((CAutomobile *)ped->m_pMyVehicle)->SetDoorSwinging(info.m_door);
	if (veh->GetDriver() && (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->m_nPedState == PED_CARJACK)) {
		if (veh->bIsBus) {
			veh->GetDriver()->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
			if (veh->GetDriver()->IsPlayer()) {
				veh->SetHandbrake(true);
				veh->SetStatus(STATUS_PLAYER_DISABLED);
			}
			veh->GetDriver()->bBusJacked = true;
			veh->bIsBeingCarJacked = false;
			CPed *driver = veh->GetDriver();
			driver->SetPedState((PedState)1);
			veh->SetDriver(NULL);
			driver->SetPedState(PED_DRIVING);
			PedSetInCarCB(NULL, ped);
			if (ped->m_nPedType == PEDTYPE_COP || ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT ||
				ped->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS)
				ped->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
			ped->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 400;
			return;
		}
		if (veh->GetDriver() != ped && ped->m_vehDoor != CAR_DOOR_LF) {
			if (!veh->GetDriver()->IsPlayer()) {
				veh->GetDriver()->bUsePedNodeSeek = true;
				veh->GetDriver()->ClearNextPathNode();
				if (veh->GetDriver()->m_pedStats->m_temper > veh->GetDriver()->m_pedStats->m_fear &&
					veh->GetDriver()->CharCreatedBy != MISSION_CHAR && veh->VehicleCreatedBy != MISSION_VEHICLE) {
					veh->GetDriver()->bGonnaKillTheCarJacker = true;
					veh->GetDriver()->bFleeAfterExitingCar = false;
					veh->GetDriver()->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, ped);
					if (veh->GetDriver()->m_nPedType == PEDTYPE_COP && ped->IsPlayer())
						FindPlayerPed()->SetWantedLevelNoDrop(1);
				} else
					veh->GetDriver()->bFleeAfterExitingCar = true;
			}
			if ((ped->m_nPedType == PEDTYPE_EMERGENCY && ped->m_nPedType == veh->GetDriver()->m_nPedType) ||
				(ped->m_nPedType == PEDTYPE_COP && ped->m_nPedType == veh->GetDriver()->m_nPedType)) {
				ped->m_objective = OBJECTIVE_ENTER_CAR_AS_PASSENGER;
			} else {
				veh->GetDriver()->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
				if (veh->m_vehType == VEHICLE_TYPE_CAR)
					veh->GetDriver()->Say(SOUND_PED_CAR_JACKED);
				veh->GetDriver()->SetRadioStation();
				if (veh->m_nDoorLock == CARLOCK_UNLOCKED && veh->m_vehType == VEHICLE_TYPE_CAR)
					ped->Say(SOUND_PED_CAR_JACKING);
			}
		}
	}
	if (!veh->IsDoorMissing(info.m_door) && closeDoor && !veh->bIsBus) {
		anim.Add(VEHICLEACTION_CLOSE_DOOR);
		ped->GetVehicleAnim()->SetFinishCallback(PedAnimDoorCloseCB, ped);
	} else
		PedAnimDoorCloseCB(NULL, ped);
}

void
CPed::PedShuffle()
{
	CVehicleDoorInfo info(m_pMyVehicle, m_vehDoor);
	CPedVehicleAnim anim(this, m_pMyVehicle, info.m_door);
	if (m_pMyVehicle->GetPassenger(0) != this)
		return;
	if (m_pMyVehicle->pDriver && m_pMyVehicle->pDriver->m_objective != OBJECTIVE_LEAVE_CAR)
		return;
	m_pMyVehicle->RemovePassenger(this);
	anim.Add(VEHICLEACTION_SHUFFLE);
	m_objective = OBJECTIVE_ENTER_CAR_AS_DRIVER;
	SetInVehicle(false);
	GetVehicleAnim()->SetFinishCallback(PedSetInCarCB, this);
}

void
CPed::PedAnimDoorCloseCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CAutomobile *veh = (CAutomobile *)(ped->m_pMyVehicle);
	if (veh == NULL || veh->GetStatus() == STATUS_WRECKED || ped->m_nPedState == PED_DIE ||
		ped->m_nPedState == PED_DEAD)
		return;
	if (ped->m_nPedState != PED_ENTER_CAR && ped->m_nPedState != PED_CARJACK) {
		if (ped->m_nPedState != PED_DRIVING)
			ped->QuitEnteringCar();
		return;
	}
	CVehicleDoorInfo info(veh, ped->m_vehDoor);
	CPedVehicleAnim anim(ped, veh, info.m_door);
	bool swingDoor = !veh->bIsBus && !veh->UsesGetInAnim78();
	if (swingDoor)
		veh->ProcessOpenDoor(ped->m_vehDoor, ANIM_STD_CAR_CLOSE_DOOR_LHS, 1.0f);
	if (veh->Damage.GetDoorStatus(info.m_door) == DOOR_STATUS_SWINGING)
		veh->Damage.SetDoorStatus(info.m_door, DOOR_STATUS_OK);
	bool noShuffle = false;
	uint32 rolling = veh->pHandling->ModelFlags & 0x4000;
	if (rolling || veh->pHandling->ModelFlags & 0x200)
		noShuffle = true;
	if (info.m_door == DOOR_FRONT_LEFT || ped->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER || noShuffle ||
		veh->bIsBus || veh->m_nNumMaxPassengers == 0) {
		PedSetInCarCB(NULL, ped);
	} else if (ped->m_vehDoor == CAR_DOOR_RF &&
		(veh->m_nGettingInFlags & CAR_DOOR_FLAG_LF ||
			(veh->pDriver != NULL && veh->pDriver->m_objective != OBJECTIVE_LEAVE_CAR &&
				veh->pDriver->m_objective != OBJECTIVE_LEAVE_CAR_AND_DIE))) {
		if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->m_nPedState == PED_CARJACK)
			veh->bIsBeingCarJacked = false;
		ped->m_objective = OBJECTIVE_ENTER_CAR_AS_PASSENGER;
		PedSetInCarCB(NULL, ped);
		if (veh->pDriver) {
			veh->pDriver->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
			if (!veh->pDriver->IsPlayer())
				veh->pDriver->bFleeAfterExitingCar = true;
			veh->pDriver->bUsePedNodeSeek = true;
			veh->pDriver->ClearNextPathNode();
		}
	} else {
		if (animAssoc)
			animAssoc->blendDelta = -1000.0f;
		if (veh->pHandling->ModelFlags & 0x200) {
			PedSetInCarCB(animAssoc, ped);
			return;
		}
		anim.Add(VEHICLEACTION_SHUFFLE);
		ped->GetVehicleAnim()->SetFinishCallback(PedSetInCarCB, ped);
	}
}

void
CPed::SetFormation(eFormation type)
{
	switch (m_pedFormation) {
	case FORMATION_UNDEFINED:
	case FORMATION_REAR:
	case FORMATION_REAR_LEFT:
	case FORMATION_REAR_RIGHT:
	case FORMATION_FRONT_LEFT:
	case FORMATION_FRONT_RIGHT:
	case FORMATION_LEFT:
	case FORMATION_RIGHT: break;
	default: Error("Unknown formation type, PedAI.cpp"); break;
	}
	m_pedFormation = type;
}

CVector
CPed::GetFormationPosition()
{
	if (m_pedInObjective == NULL)
		return GetPosition();
	if (m_pedInObjective->GetPedState() == PED_DEAD) {
		if (m_pedInObjective->m_pedInObjective == NULL) {
			m_pedInObjective = NULL;
			return GetPosition();
		}
		m_pedInObjective = m_pedInObjective->m_pedInObjective;
	}
	CVector leaderPos = m_pedInObjective->GetPosition();
	CVector formationOffset;
	CVector result;
	float offset = 1.75f * (1.0f + CGeneral::GetRandomNumberInRange(0.0f, 0.25f));
	switch (m_pedFormation) {
	case FORMATION_FRONT: formationOffset = CVector(0.0f, offset, 0.0f); break;
	case FORMATION_REAR: formationOffset = CVector(0.0f, -offset, 0.0f); break;
	case FORMATION_FRONT_LEFT: formationOffset = CVector(-offset, offset, 0.0f); break;
	case FORMATION_FRONT_RIGHT: formationOffset = CVector(offset, offset, 0.0f); break;
	case FORMATION_REAR_LEFT: formationOffset = CVector(-offset, -offset, 0.0f); break;
	case FORMATION_REAR_RIGHT: formationOffset = CVector(offset, -offset, 0.0f); break;
	case FORMATION_LEFT: formationOffset = CVector(-offset, 0.0f, 0.0f); break;
	case FORMATION_RIGHT: formationOffset = CVector(offset, 0.0f, 0.0f); break;
	case FORMATION_UNDEFINED:
	default: formationOffset = CVector(0.0f, 0.0f, 0.0f); break;
	}
	result = Multiply3x3(m_pedInObjective->GetMatrix(), formationOffset) + leaderPos;
	return result;
}

void
CPed::PedAnimStepOutCarCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	if (animAssoc) {
		if ((animAssoc->GetAnimId() == ANIM_STD_ROLLOUT_LHS || animAssoc->GetAnimId() == ANIM_STD_ROLLOUT_RHS) && ped &&
			ped->m_nPedState == PED_FALL) {
			ped->RestoreHeadingRate();
			return;
		}
		animAssoc->blendDelta = -1000.0f;
		if (animAssoc->GetAnimId() == ANIM_BIKE_GETOFF_BACK)
			ped->RestoreHeadingRate();
	}
	if (veh == NULL) {
		PedSetOutCarCB(NULL, ped);
		return;
	}
	CVector posForZ = ped->GetPosition();
	bool foundGround = CPedPlacement::FindZCoorForPed(&posForZ, true);
	if (veh->m_vehType == VEHICLE_TYPE_HELI) {
		float waterLevel;
		if (CWaterLevel::GetWaterLevel(posForZ.x, posForZ.y, posForZ.z, &waterLevel, true) && !foundGround &&
			ped->GetPosition().z < waterLevel) {
			posForZ.z = waterLevel - 1.0f;
			ped->SetPosition(posForZ);
		}
		CVehicleDoorInfo info(veh, ped->m_vehDoor);
		((CAutomobile *)veh)->SetDoorSwinging(info.m_door);
		ped->MoveToRootBone();
		CWorld::pIgnoreEntity = NULL;
		ped->PositionPedOutOfCollision();
		PedSetOutCarCB(NULL, ped);
		return;
	}
	if (posForZ.z < veh->GetPosition().z - 0.5f) {
		CVehicleDoorInfo info(veh, ped->m_vehDoor);
		((CAutomobile *)veh)->SetDoorSwinging(info.m_door);
		PedSetOutCarCB(NULL, ped);
		return;
	}
	veh->m_nStaticFrames = 0;
	veh->SetMoveSpeed(veh->m_vecMoveSpeed + CVector(0.001f, 0.001f, 0.001f));
	veh->m_vecTurnSpeed += CVector(0.001f, 0.001f, 0.001f);
	if (!veh->bIsBus && !veh->UsesGetInAnim78())
		veh->ProcessOpenDoor(ped->m_vehDoor, ANIM_STD_GETOUT_LHS, 1.0f);
	if (veh) {
		CVehicleDoorInfo info(veh, ped->m_vehDoor);
		CPedVehicleAnim anim(ped, veh, info.m_door);
		bool closeDoor = !veh->IsDoorMissing(info.m_door);
		if (ped->IsPlayer()) {
			CPad *pad;
			switch (ped->m_nPedType) {
			case PEDTYPE_PLAYER1: pad = CPad::GetPad(0); break;
			case PEDTYPE_PLAYER2: pad = CPad::GetPad(1); break;
			case PEDTYPE_PLAYER3: pad = CPad::GetPad(2); break;
			case PEDTYPE_PLAYER4: pad = CPad::GetPad(3); break;
			default: pad = NULL; break;
			}
			bool engineIsIntact =
				veh->m_vehType == VEHICLE_TYPE_CAR && ((CAutomobile *)veh)->Damage.GetEngineStatus() >= 225u;
			if ((!pad->ArePlayerControlsDisabled() && veh->m_nDoorLock != CARLOCK_FORCE_SHUT_DOORS &&
					(pad->GetTarget() || pad->GetLeftStickX() || pad->GetLeftStickY() || pad->GetDPadUp() ||
						pad->GetDPadDown() || pad->GetDPadLeft() || pad->GetDPadRight())) ||
				veh->bIsBus || veh->m_pCarFire || engineIsIntact)
				closeDoor = false;
		}
		if (ped->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE)
			closeDoor = false;
		if (closeDoor) {
			if (!(ped->bFleeAfterExitingCar || ped->bGonnaKillTheCarJacker))
				anim.Add(VEHICLEACTION_CLOSE);
			else if (!veh->IsDoorMissing(info.m_door))
				((CAutomobile *)veh)->SetDoorSwinging(info.m_door);
			if (ped->GetVehicleAnim())
				ped->GetVehicleAnim()->SetFinishCallback(PedSetOutCarCB, ped);
		} else {
			if (!veh->IsDoorMissing(info.m_door) && !veh->bIsBus)
				((CAutomobile *)veh)->SetDoorSwinging(info.m_door);
			PedSetOutCarCB(NULL, ped);
		}
	} else
		PedSetOutCarCB(NULL, ped);
}

void
CPed::LineUpPedWithCar(uint32 phase)
{
	CVector neededPos;
	CVector autoZPos;
	bool multExtractedFromAnim = false;
	bool vehIsUpsideDown = false;
	bool multExtractedFromAnimBus = false;
	bool stillGettingInOut = false;
	float zBlend = 0.0f;
	float seatPosMult;
	float animTime, animLength, animFraction; // used for several things

	if (GetVehicleAnim() && GetVehicleAnim()->GetAnimId() == 412) { // sits on the other side
		CVector pos =
			((CVehicleModelInfo *)CModelInfo::GetModelInfo(m_pMyVehicle->GetModelIndex()))->GetFrontSeatPosn();
		pos.x = -pos.x;
		pos = m_pMyVehicle->GetMatrix() * pos;
		SetPosition(pos);
		m_fRotationCur = m_pMyVehicle->GetForward().Heading();
		return;
	}
	if (!bChangedSeat && phase != LINE_UP_TO_CAR_2) {
		if (m_pMyVehicle->IsBikeType()) {
			if (GetAnimAssociation(GetClump(), ANIM_BIKE_RIDE) || GetAnimAssociation(GetClump(), ANIM_BIKE_RIDE_P)) {
				SetPedPositionInCar();
				return;
			}
		} else {
			if (GetAnimAssociation(GetClump(), ANIM_STD_CAR_SIT) ||
				GetAnimAssociation(GetClump(), ANIM_STD_CAR_SIT_LO) ||
				GetAnimAssociation(GetClump(), ANIM_STD_CAR_SIT_P) ||
				GetAnimAssociation(GetClump(), ANIM_STD_CAR_SIT_P_LO)) {
				SetPedPositionInCar();
				return;
			}
		}
		bChangedSeat = true;
	}
	if (phase == LINE_UP_TO_CAR_FALL) {
		SetPedPositionInCar();
		autoZPos = GetPosition();
		CPedPlacement::FindZCoorForPed(&autoZPos, true);
		if (GetVehicleAnim() &&
			(GetVehicleAnim()->GetAnimId() == ANIM_STD_ROLLOUT_LHS ||
				GetVehicleAnim()->GetAnimId() == ANIM_STD_ROLLOUT_RHS)) {
			if (autoZPos.z > GetPosition().z)
				GetMatrix().pz = autoZPos.z;
		}
		if (GetVehicleAnim() && GetVehicleAnim()->GetAnimId() == ANIM_BIKE_HIT) {
			if (autoZPos.z > GetPosition().z) {
				zBlend = GetVehicleAnim()->currentTime;
				zBlend /= GetVehicleAnim()->hierarchy->totalLength;
				GetMatrix().pz += (autoZPos.z - GetMatrix().pz) * zBlend;
			}
		} else if (GetVehicleAnim() && GetVehicleAnim()->GetAnimId() == ANIM_BIKE_GETOFF_BACK) {
			float blendTime = 0.35f;
			if (m_pMyVehicle->GetModelIndex() == 229 || m_pMyVehicle->GetModelIndex() == 232 ||
				m_pMyVehicle->GetModelIndex() == 231)
				blendTime = 0.55f;
			if (autoZPos.z > GetPosition().z)
				GetMatrix().pz += (autoZPos.z - GetMatrix().pz) * (GetVehicleAnim()->currentTime / blendTime);
		}
		return;
	}
	if (phase == LINE_UP_TO_CAR_START)
		SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
	CVehicle *veh = m_pMyVehicle;
	if (veh->GetUp().z <= -0.8f)
		vehIsUpsideDown = true;

	if (vehIsUpsideDown) {
		if (GetVehDoor() == CAR_DOOR_RF || GetVehDoor() == CAR_DOOR_RR)
			m_fRotationDest = veh->GetForward().Heading() - PI;
		else
			m_fRotationDest = veh->GetForward().Heading();
	} else if (veh->bIsBus) {
		if (GetAnimAssociation(GetClump(), ANIM_STD_ROLLOUT_LHS))
			m_fRotationDest = veh->GetForward().Heading();
		else if (GetVehDoor() == CAR_DOOR_LF || GetVehDoor() == CAR_DOOR_LR)
			m_fRotationDest = veh->GetForward().Heading() - HALFPI;
		else
			m_fRotationDest = veh->GetForward().Heading() + HALFPI;
	} else if (m_vehDoor == CAR_WINDSCREEN)
		m_fRotationDest = veh->GetForward().Heading() + PI;
	else
		m_fRotationDest = veh->GetForward().Heading();

	if (GetVehicleAnim()) {
		int32 animId = GetVehicleAnim()->GetAnimId();
		switch (animId) {
		case ANIM_STD_CAR_CLOSE_LHS:
		case ANIM_STD_CAR_CLOSE_RHS:
		case ANIM_STD_COACH_OPEN_LHS:
		case ANIM_STD_COACH_OPEN_RHS:
		case ANIM_STD_COACH_GET_IN_LHS:
		case ANIM_STD_COACH_GET_IN_RHS:
		case ANIM_STD_COACH_GET_OUT_LHS: seatPosMult = 1.0f; break;
		case ANIM_STD_CAR_GET_IN_LHS:
		case ANIM_STD_CAR_GET_IN_RHS:
			if (veh && veh->GetVehicleType() == VEHICLE_TYPE_CAR && veh->bIsBig) {
				multExtractedFromAnimBus = true;
				zBlend = GetVehicleAnim()->currentTime;
				zBlend /= GetVehicleAnim()->hierarchy->totalLength;
				zBlend = Min(fGetInBlendTime, zBlend);
				zBlend /= fGetInBlendTime;
			}
			// fall through
		case ANIM_STD_QUICKJACK:
		case ANIM_STD_CAR_GET_IN_LO_LHS:
		case ANIM_STD_CAR_GET_IN_LO_RHS:
		case ANIM_STD_BOAT_DRIVE:
			animTime = GetVehicleAnim()->currentTime;
			animLength = GetVehicleAnim()->hierarchy->totalLength;
			animTime = animLength - animTime;
			seatPosMult = animTime / animLength;
			break;
		case ANIM_STD_CAR_JUMP_IN_LO_LHS:
			animTime = GetVehicleAnim()->currentTime;
			animLength = GetVehicleAnim()->hierarchy->totalLength;
			animTime = Max(0.0f, animLength * 0.5f - animTime);
			seatPosMult = animTime / animLength;
			break;
		case ANIM_STD_80:
		case ANIM_STD_81:
			animTime = GetVehicleAnim()->currentTime;
			animLength = GetVehicleAnim()->hierarchy->totalLength;
			animTime = Max(0.0f, animLength * 0.5f - animTime);
			seatPosMult = 1.0f - animTime / animLength;
			break;
		case ANIM_STD_78:
		case ANIM_STD_79:
		case ANIM_STD_VAN_GET_IN_REAR_LHS:
		case ANIM_STD_VAN_GET_IN_REAR_RHS:
			animTime = GetVehicleAnim()->currentTime;
			animLength = GetVehicleAnim()->hierarchy->totalLength;
			seatPosMult = 1.0f - animTime / animLength;
			break;
		case ANIM_STD_JACKEDCAR_RHS:
		case ANIM_STD_JACKEDCAR_LO_RHS:
		case ANIM_STD_JACKEDCAR_LHS:
		case ANIM_STD_JACKEDCAR_LO_LHS:
			multExtractedFromAnim = true;
			zBlend =
				Max(0.0f,
					GetVehicleAnim()->GetCurrentTime() / GetVehicleAnim()->hierarchy->totalLength - fJackedBlendTime) /
				(1.0f - fJackedBlendTime);
			// fall through
		case ANIM_STD_QUICKJACKED:
		case ANIM_STD_GETOUT_LHS:
		case ANIM_STD_GETOUT_LO_LHS:
		case ANIM_STD_GETOUT_RHS:
		case ANIM_STD_GETOUT_LO_RHS:
			if (!multExtractedFromAnim) {
				multExtractedFromAnim = true;
				zBlend = Max(0.0f,
							 GetVehicleAnim()->GetCurrentTime() / GetVehicleAnim()->hierarchy->totalLength -
								 fGetInBlendTime) /
					(1.0f - fGetInBlendTime);
			}
			// fall through
		case ANIM_STD_CRAWLOUT_LHS:
		case ANIM_STD_CRAWLOUT_RHS:
		case ANIM_STD_VAN_GET_OUT_REAR_LHS:
		case ANIM_STD_VAN_GET_OUT_REAR_RHS:
		case ANIM_BIKE_GETOFF_LHS:
		case ANIM_BIKE_GETOFF_RHS:
		case ANIM_212:
		case ANIM_213:
			animTime = GetVehicleAnim()->currentTime;
			animLength = GetVehicleAnim()->hierarchy->totalLength;
			seatPosMult = animTime / animLength;
			break;
		case ANIM_STD_CAR_CLOSE_DOOR_LHS:
		case ANIM_STD_CAR_CLOSE_DOOR_LO_LHS:
		case ANIM_STD_CAR_CLOSE_DOOR_RHS:
		case ANIM_STD_CAR_CLOSE_DOOR_LO_RHS:
		case ANIM_STD_CAR_SHUFFLE_RHS:
		case ANIM_STD_CAR_SHUFFLE_LO_RHS: seatPosMult = 0.0f; break;
		default:
			if (veh->IsBikeType())
				seatPosMult = 0.0f;
			else if (InVehicle())
				seatPosMult = 0.0f;
			else
				seatPosMult = 1.0f;
			break;
		}
	} else {
		if (veh->IsBikeType())
			seatPosMult = 0.0f;
		else if (InVehicle())
			seatPosMult = 0.0f;
		else
			seatPosMult = 1.0f;
	}

	if (phase == LINE_UP_TO_CAR_2)
		neededPos = GetPosition();
	else
		neededPos = GetPositionToOpenCarDoor(veh, m_vehDoor, seatPosMult, this);
	autoZPos = neededPos;
	if (!veh->bIsInWater)
		CPedPlacement::FindZCoorForPed(&autoZPos, true);
	else if (veh->GetVehicleType() == VEHICLE_TYPE_BOAT && veh->IsUpsideDown())
		autoZPos.z += 1.0f;
	if (veh->GetVehicleType() == VEHICLE_TYPE_JETSKI && veh->IsUpsideDown())
		autoZPos.z += 1.0f;

	if (phase == LINE_UP_TO_CAR_END || phase == LINE_UP_TO_CAR_2) {
		neededPos.z = GetPosition().z;
		if (!veh->bIsBus || vehIsUpsideDown) {
			float nextZSpeed = GetMoveSpeed().z - 0.008f * CTimer::GetTimeStep();
			if (neededPos.z + nextZSpeed < autoZPos.z) {
				neededPos.z = autoZPos.z;
				SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
			} else {
				CVector speed = m_vecMoveSpeed;
				speed.z = nextZSpeed;
				SetMoveSpeed(speed);
				ApplyMoveSpeed();
				neededPos.z = GetPosition().z;
			}
		}
	}

	if (autoZPos.z > neededPos.z || veh->IsBikeType()) {
		if (veh->IsBikeType() && GetVehicleAnim()) {
			float bikeBlend;
			if (GetVehicleAnim()->GetAnimId() == ANIM_BIKE_GETOFF_LHS ||
				GetVehicleAnim()->GetAnimId() == ANIM_BIKE_GETOFF_RHS)
				bikeBlend = 1.0f - seatPosMult;
			else if (GetVehicleAnim()->GetAnimId() == ANIM_208 || GetVehicleAnim()->GetAnimId() == ANIM_209 ||
				GetVehicleAnim()->GetAnimId() == ANIM_212 || GetVehicleAnim()->GetAnimId() == ANIM_213)
				bikeBlend = 0.0f;
			else if (GetVehicleAnim()->GetAnimId() == ANIM_BIKE_JUMPON_LHS ||
				GetVehicleAnim()->GetAnimId() == ANIM_BIKE_JUMPON_RHS)
				bikeBlend =
					Min(1.0f, 2.0f * GetVehicleAnim()->GetCurrentTime() / GetVehicleAnim()->hierarchy->totalLength);
			else if (GetVehicleAnim()->GetAnimId() == ANIM_BIKE_KICK)
				bikeBlend = GetVehicleAnim()->GetCurrentTime() / GetVehicleAnim()->hierarchy->totalLength;
			else {
				bikeBlend = 0.0f;
				if (GetVehicleAnim()->GetAnimId() == ANIM_BIKE_RIDE && veh->GetVehicleType() != VEHICLE_TYPE_JETSKI)
					bikeBlend = 1.0f;
			}
			neededPos.z =
				autoZPos.z + bikeBlend * (veh->GetPosition().z - veh->GetHeightAboveRoad() + FEET_OFFSET - autoZPos.z);
		} else if (multExtractedFromAnim)
			neededPos.z += zBlend * (autoZPos.z - neededPos.z);
		else if (GetVehicleAnim() && GetVehicleAnim()->GetAnimId() != ANIM_STD_VAN_GET_IN_REAR_LHS &&
			GetVehicleAnim()->GetAnimId() != ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS &&
			GetVehicleAnim()->GetAnimId() != ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS &&
			GetVehicleAnim()->GetAnimId() != ANIM_STD_VAN_GET_IN_REAR_RHS) {
			neededPos.z = autoZPos.z;
			SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
		} else if (GetVehicleAnim() && GetVehicleAnim()->GetAnimId() != ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS &&
			GetVehicleAnim()->GetAnimId() != ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS) {
			animTime = GetVehicleAnim()->currentTime;
			animLength = GetVehicleAnim()->hierarchy->totalLength;
			animTime = animLength - animTime;
			animFraction = animTime / animLength;
			neededPos.z += animFraction * (autoZPos.z - neededPos.z);
		}
	} else if (phase == LINE_UP_TO_CAR_START) {
		if (neededPos.z > GetPosition().z) {
			if (multExtractedFromAnimBus)
				neededPos.z = GetPosition().z + zBlend * (neededPos.z - GetPosition().z);
			else if (GetVehicleAnim() &&
				(GetVehicleAnim()->GetAnimId() == ANIM_STD_CAR_GET_IN_RHS ||
					GetVehicleAnim()->GetAnimId() == ANIM_STD_CAR_GET_IN_LHS ||
					GetVehicleAnim()->GetAnimId() == ANIM_STD_CAR_GET_IN_LO_RHS ||
					GetVehicleAnim()->GetAnimId() == ANIM_STD_CAR_GET_IN_LO_LHS ||
					GetVehicleAnim()->GetAnimId() == ANIM_STD_QUICKJACK ||
					GetVehicleAnim()->GetAnimId() == ANIM_STD_VAN_GET_IN_REAR_LHS ||
					GetVehicleAnim()->GetAnimId() == ANIM_STD_VAN_GET_IN_REAR_RHS)) {
				animTime = GetVehicleAnim()->currentTime;
				animLength = GetVehicleAnim()->hierarchy->totalLength;
				animTime = animLength - animTime;
				animFraction = animTime / Max(0.1f, GetVehicleAnim()->timeStep);
				neededPos.z = GetPosition().z + (neededPos.z - GetPosition().z) / animFraction;
			} else if (GetPedState() == PED_ENTER_CAR || GetPedState() == PED_CARJACK ||
				(GetPedState() == PED_DRIVING && m_pMyVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE)) {
				if (GetPosition().z < autoZPos.z)
					neededPos.z = autoZPos.z;
				else
					neededPos.z = GetPosition().z;
			}
		}
	}

	if (CTimer::GetTimeInMilliseconds() < m_nPedStateTimer) {
		if ((veh->GetVehicleType() == VEHICLE_TYPE_BOAT || veh->GetVehicleType() == VEHICLE_TYPE_JETSKI) && !bOnBoat)
			stillGettingInOut = false;
		else
			stillGettingInOut = true;
	}
	if (stillGettingInOut) {
		float limitedDest = CGeneral::LimitRadianAngle(m_fRotationDest);
		float currentRot = m_fRotationCur;
		uint32 timeLeft = m_nPedStateTimer - CTimer::GetTimeInMilliseconds();
		animLength = 600.0f;
		animTime = timeLeft;
		if (animLength > 0.0f)
			animFraction = animTime / animLength;
		else
			animFraction = 0.0f;
		if (animFraction <= 0.0f) {
			m_vecOffsetSeek.x = 0.0f;
			m_vecOffsetSeek.y = 0.0f;
		}
		m_vecOffsetSeek.z = 0.0f;
		neededPos = neededPos - animFraction * m_vecOffsetSeek;
		if (currentRot + PI < limitedDest)
			limitedDest -= 2 * PI;
		else if (currentRot - PI > limitedDest)
			limitedDest += 2 * PI;
		currentRot -= (currentRot - limitedDest) * (1.0f - animFraction);
		m_fRotationCur = currentRot;
	} else
		m_fRotationCur = m_fRotationDest;

	if (seatPosMult <= 0.2f && !vehIsUpsideDown && veh->GetVehicleAppearance() != VEHICLE_APPEARANCE_BIKE &&
		veh->GetVehicleType() != VEHICLE_TYPE_JETSKI) {
		CMatrix vehDoorMat(veh->GetMatrix());
		CVector offset;
		CVector pos;
		offset = GetLocalPositionToOpenCarDoor(veh, m_vehDoor, 0.0f, this, 0);
		pos = Multiply3x3(vehDoorMat, offset);
		vehDoorMat.px += pos.x;
		vehDoorMat.py += pos.y;
		vehDoorMat.pz += pos.z;
		if (m_vehDoor == CAR_WINDSCREEN || veh->bIsBus) {
			CMatrix correctionMat;
			if (veh->bIsBus && (GetVehDoor() == CAR_DOOR_LF || GetVehDoor() == CAR_DOOR_LR))
				correctionMat.SetRotateZ(-HALFPI);
			else if (veh->bIsBus && (GetVehDoor() == CAR_DOOR_RF || GetVehDoor() == CAR_DOOR_RR))
				correctionMat.SetRotateZ(HALFPI);
			else
				correctionMat.SetRotateZ(PI);
			vehDoorMat *= correctionMat;
		}
		GetMatrix() = vehDoorMat;
	} else {
		SetPosition(neededPos);
		SetOrientation(0.0f, 0.0f, m_fRotationCur);
	}
}

void
CPed::SetCarJack(CVehicle *car)
{
	if (car->GetVehicleType() == VEHICLE_TYPE_BOAT || car->GetVehicleType() == VEHICLE_TYPE_JETSKI || m_fHealth <= 0.0f)
		return;
	CVehicleDoorInfo info(car, m_vehDoor);
	if (info.IsDoor(DOOR_FRONT_RIGHT) && info.m_occupant == NULL &&
		(m_nPedType == PEDTYPE_COP || car->pHandling->ModelFlags & 0x4000))
		info.m_occupant = car->pDriver;
	if (car->bIsBus)
		info.m_occupant = car->pDriver;
	if (!(IsPlayer() || GetObjective() == OBJECTIVE_KILL_CHAR_ANY_MEANS ||
			GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT || CharCreatedBy == MISSION_CHAR ||
			(car->VehicleCreatedBy != MISSION_VEHICLE && car->GetModelIndex() != -950)))
		return;
	if (info.m_occupant->IsPedDoingDriveByShooting())
		return;
	if (info.m_occupant->IsPlayer() && !IsPlayer() && (CTimer::GetFrameCounter() & 7) != (m_randomSeed & 7))
		return;
	if (GetPedState() != PED_CARJACK && !(car->m_nGettingInFlags & info.m_flag) &&
		!(car->m_nGettingOutFlags & info.m_flag) && !car->bIsBeingCarJacked && info.m_occupant &&
		(info.m_occupant->GetPedState() == PED_DRIVING || info.m_occupant->GetPedState() == PED_PASSENGER) &&
		car->IsDoorReadyOrFullyOpen(info.m_door) && !GetVehicleAnim())
		SetCarJack_AllClear(car, m_vehDoor, info.m_flag);
}

void
CPed::SetCarJack_AllClear(CVehicle *car, uint32 doorNode, uint32 doorFlag)
{
	if (GetPedState() != PED_SEEK_CAR)
		SetStoredState();
	SetSeekTarget(car);
	SetPedState(PED_CARJACK);
	car->bIsBeingCarJacked = true;
	SetMyVehicle((CVehicle *)GetSeekTarget());
	((CVehicle *)GetSeekTarget())->m_nNumGettingIn++;
	if (m_nPedType == PEDTYPE_COP)
		Say(SOUND_PED_ARREST_COP);
	else if (car->m_nDoorLock == CARLOCK_UNLOCKED && car->m_vehType == VEHICLE_TYPE_CAR)
		Say(SOUND_PED_CAR_JACKING, 1000);
	CVector carEnterPos;
	carEnterPos = GetPositionToOpenCarDoor(car, m_vehDoor, this);
	car->m_nGettingInFlags |= doorFlag;
	m_vecOffsetSeek = carEnterPos - GetPosition();
	m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 600;
	if (car->m_vehType == VEHICLE_TYPE_BIKE || car->m_vehType == VEHICLE_TYPE_BICYCLE || car->bIsBus) {
		bUsesCollision = false;
		PedAnimAlignCB(NULL, this);
	} else {
		// LCS alignment height; CPedVehicleAnim::ChooseAction now does the height test
		float zDiff = carEnterPos.z - GetPosition().z;
		if (zDiff < 0.0f)
			zDiff = 0.0f;
		bUsesCollision = false;
		CVehicleDoorInfo info(car, m_vehDoor);
		CPedVehicleAnim anim(this, car, info.m_door);
		anim.Blend(VEHICLEACTION_ALIGN, 4.0f);
		GetVehicleAnim()->SetFinishCallback(PedAnimAlignCB, this);
	}
}

void
CPed::SetBeingDraggedFromCar(CVehicle *veh, uint32 vehEnterType, bool quickJack)
{
	if (m_nPedState == PED_DRAG_FROM_CAR)
		return;
	HoldPosition();
	bUsesCollision = false;
	SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
	SetLastPedState(PED_IDLE);
	SetMoveState(PEDMOVE_STILL);
	SetSeekTarget(veh);
	if (veh->m_vehType == VEHICLE_TYPE_BIKE || veh->m_vehType == VEHICLE_TYPE_BICYCLE) {
		((CBike *)veh)->bIsBeingPickedUp = true;
		if (this == veh->GetPassenger(0) || (vehEnterType == CAR_WINDSCREEN && veh->GetPassenger(0) == NULL))
			m_vehDoor = CAR_DOOR_LR;
		else
			m_vehDoor = CAR_DOOR_LF;
	} else
		m_vehDoor = vehEnterType;
	if (m_vehDoor == CAR_DOOR_LF) {
		if (veh->pDriver && veh->pDriver->IsPlayer())
			veh->SetStatus(STATUS_PLAYER_DISABLED);
		else
			veh->SetStatus(STATUS_ABANDONED);
	}
	RemoveInCarAnims(false);
	SetMoveState(PEDMOVE_NONE);
	if (veh->m_vehType == VEHICLE_TYPE_BIKE || veh->m_vehType == VEHICLE_TYPE_BICYCLE ||
		veh->m_vehType == VEHICLE_TYPE_QUAD)
		LineUpPedWithCar(LINE_UP_TO_CAR_FALL);
	else
		LineUpPedWithCar(LINE_UP_TO_CAR_START);
	SetVehicleAnim(NULL);
	SetPedState(PED_DRAG_FROM_CAR);
	bChangedSeat = false;
	bWillBeQuickJacked = quickJack;
	SetOrientation(0.0f, 0.0f, m_fRotationCur);
	if (veh->m_vehType == VEHICLE_TYPE_CAR)
		Say(SOUND_PED_CAR_JACKED);
	SetRadioStation();
	CVehicleDoorInfo info(veh, m_vehDoor);
	veh->m_nGettingOutFlags |= info.m_flag;
}

// size 0x18
struct tNetPedAnim {
	uint8 unk_0[8];
	float m_fTime;
	uint8 unk_C[6];
	int16 m_nAnimId;
	uint8 unk_14[4];
	int16 GetAnimId() const { return m_nAnimId; }
};
// the animations in a cNetPedState
struct tNetPedAnims {
	uint8 unk_0[0xD6];
	uint8 m_num;
	tNetPedAnim m_anims[5];
	tNetPedAnim *GetAnim(int32 i) { return &m_anims[i]; }
};
struct tJackedAnims {
	uint16 anim, group, jackedAnim;
}; // the animation of the one who pulls, and that of the driver

// What is left of the pulling out of a driver in the net game: the states are never set any more, so that the second
// part does not work
void
CPed::ProcessBeingJacked()
{
	if (bIgnoresBeingJacked)
		return;
	tJackedAnims anims[5] = {
		{ ANIM_STD_QUICKJACK, ASSOCGRP_STD, ANIM_STD_QUICKJACKED },
		{ ANIM_STD_CAR_PULL_OUT_PED_LHS, ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LHS },
		{ ANIM_STD_CAR_PULL_OUT_PED_LO_LHS, ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LO_LHS },
		{ ANIM_STD_BIKE_ELBOW_LHS, ASSOCGRP_BIKE_STANDARD, ANIM_BIKE_HIT },
		{ ANIM_STD_BIKE_ELBOW_RHS, ASSOCGRP_BIKE_STANDARD, ANIM_BIKE_HIT },
	};
	int32 animId = -1;
	cNetPedStates *states = nil;
	if (GetVehicleAnim())
		animId = GetVehicleAnim()->animId;
	if (animId != ANIM_STD_QUICKJACKED && animId != ANIM_STD_JACKEDCAR_LHS && animId != ANIM_STD_JACKEDCAR_LO_LHS &&
		animId != ANIM_BIKE_HIT && animId != ANIM_STD_BIKE_FALLOFF) {
		CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(m_nJackedModel);
		CVector pos, offset;
		CMatrix matrix = m_jackedMatrix;
		CMatrix unused;
		pos = mi->GetFrontSeatPosn();
		AdjustFrontSeatPosition(pos);
		pos.x = -pos.x;
		offset = Multiply3x3(matrix, pos);
		//! GUESS: unused, inferred from the size of the frame; number and place found by trying
		CVector unused1, unused2, unused3;
		matrix.Translate(offset);
		unused.SetUnity();
		m_fRotationCur = m_fJackedHeading;
		GetMatrix() = matrix;
		unk_301280();
	} else if (GetVehicleAnim()->animId != ANIM_BIKE_HIT && GetVehicleAnim()->animId != ANIM_STD_BIKE_FALLOFF) {
		bool found = false;
		for (int32 i = 0; i < ((tNetPedAnims *)states->Get())->m_num; i++) {
			if (((tNetPedAnims *)states->Get())->GetAnim(i)->GetAnimId() == anims[m_nJackedAnimPair].anim) {
				float time = ((tNetPedAnims *)states->Get())->GetAnim(i)->m_fTime;
				found = true;
				GetVehicleAnim()->SetCurrentTime(time);
				PlaceBeingJacked();
				break;
			}
		}
		if (!found)
			GetVehicleAnim()->flags |= ASSOC_RUNNING;
	} else {
		CVector delta(m_vecAnimMoveDelta.x, m_vecAnimMoveDelta.y, 0.0f);
		CMatrix matrix;
		float heading = GetForward().Heading();
		matrix.SetRotateZ(heading);
		delta = matrix * delta;
		CVector pos = GetPosition() + delta;
		SetTranslateOnly(pos.x, pos.y, pos.z);
	}
}

void
CPed::unk_301280()
{
}

void
CPed::DoBumpNoiseWhenPassengerPulledOut()
{
	if (!GetVehicleAnim() || m_bBumpNoiseDone || bBodyPartJustCameOff)
		return;
	int32 animId = GetVehicleAnim()->animId; // not used
	float animTime = GetVehicleAnim()->currentTime; // not used
	if (GetVehicleAnim()->animId == ANIM_STD_JACKEDCAR_RHS && GetVehicleAnim()->currentTime > 0.6f) {
		m_bBumpNoiseDone = 1;
		DMAudio.PlayOneShot(m_audioEntityId, 187, 3.0f);
	} else if (GetVehicleAnim()->animId == ANIM_STD_JACKEDCAR_LO_RHS && GetVehicleAnim()->currentTime > 1.2f) {
		m_bBumpNoiseDone = 1;
		DMAudio.PlayOneShot(m_audioEntityId, 188, 3.0f);
	} else if (GetVehicleAnim()->animId == ANIM_STD_JACKEDCAR_LHS && GetVehicleAnim()->currentTime > 0.4f) {
		m_bBumpNoiseDone = 1;
		DMAudio.PlayOneShot(m_audioEntityId, 188, 3.0f);
	} else if (GetVehicleAnim()->animId == ANIM_STD_JACKEDCAR_LO_LHS && GetVehicleAnim()->currentTime > 1.2f) {
		m_bBumpNoiseDone = 1;
		DMAudio.PlayOneShot(m_audioEntityId, 188, 3.0f);
	} else if (GetVehicleAnim()->animId == ANIM_STD_QUICKJACKED && GetVehicleAnim()->currentTime > 1.6f) {
		m_bBumpNoiseDone = 1;
		DMAudio.PlayOneShot(m_audioEntityId, 207, 3.0f);
		DMAudio.PlayOneShot(m_audioEntityId, 33, 1.0f);
		DMAudio.PlayOneShot(m_audioEntityId, 34, 1.0f);
		Say(138);
	}
}

void
CPed::BeingDraggedFromCar()
{
	static float mult = 5.0f;
	if (GetVehicleAnim()) {
		if (GetVehicleAnim()->animId == ANIM_STD_JACKEDCAR_LHS && bBodyPartJustCameOff &&
			GetVehicleAnim()->currentTime > 1.4f) {
			PedSetDraggedOutCarCB(GetVehicleAnim(), this);
			return;
		}
		if (GetVehicleAnim()->animId == ANIM_BIKE_HIT)
			LineUpPedWithCar(LINE_UP_TO_CAR_FALL);
		else if (GetVehicleAnim()->currentTime > 1.4f)
			LineUpPedWithCar(LINE_UP_TO_CAR_2);
		else {
			SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
			LineUpPedWithCar(LINE_UP_TO_CAR_START);
		}
		DoBumpNoiseWhenPassengerPulledOut();
		if (m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE) {
			CVehicle *veh = m_pMyVehicle;
			if (veh)
				veh->ProcessOpenDoor(m_vehDoor, ANIM_STD_NUM, mult * GetVehicleAnim()->currentTime);
		}
		return;
	}
	m_bBumpNoiseDone = 0;
	BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 1000.0f);
	if (m_pMyVehicle) {
		if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE || m_pMyVehicle->m_vehType == VEHICLE_TYPE_BICYCLE ||
			m_pMyVehicle->m_vehType == VEHICLE_TYPE_QUAD || m_pMyVehicle->m_vehType == VEHICLE_TYPE_JETSKI) {
			AssocGroupId group = m_pMyVehicle->GetAnimGroupId();
			SetVehicleAnim(AddAnimation(GetClump(), group, ANIM_BIKE_HIT));
		} else {
			CVehicleDoorInfo info(m_pMyVehicle, m_vehDoor);
			CPedVehicleAnim anim(this, m_pMyVehicle, info.m_door);
			anim.Add(VEHICLEACTION_JACKED);
			bool rightSide = !info.IsLeft();
			if (rightSide && bBodyPartJustCameOff)
				GetVehicleAnim()->flags |= 0x40;
		}
	}
	GetVehicleAnim()->SetFinishCallback(PedSetDraggedOutCarCB, this);
	if (m_pMyVehicle && m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE)
		LineUpPedWithCar(LINE_UP_TO_CAR_FALL);
	else
		LineUpPedWithCar(LINE_UP_TO_CAR_START);
}

void
CPed::SetEnterCar(CVehicle *car, uint32 unused, bool force)
{
	if (CCranes::IsThisCarBeingCarriedByAnyCrane(car)) {
		RestorePreviousState();
		RestorePreviousObjective();
		return;
	}
	CVehicleDoorInfo info(car, m_vehDoor);
	if ((IsPedInControl() || force) && m_fHealth > 0.0f && !(car->m_nGettingInFlags & info.m_flag) &&
		!(car->m_nGettingOutFlags & info.m_flag) && !car->bIsBeingCarJacked &&
		(info.m_flag == 0 || car->IsDoorReadyOrFullyOpen(info.m_door)) && (!GetVehicleAnim() || force)) {
		if (car->GetVehicleAppearance() != VEHICLE_APPEARANCE_BIKE) {
			if ((m_vehDoor == CAR_DOOR_LF && car->pDriver && car->pDriver->bDontDragMeOutCar) ||
				(m_vehDoor == CAR_DOOR_LR && car->GetPassenger(1) && car->GetPassenger(1)->bDontDragMeOutCar) ||
				(m_vehDoor == CAR_DOOR_RR && car->GetPassenger(2) && car->GetPassenger(2)->bDontDragMeOutCar)) {
				QuitEnteringCar();
				return;
			}
		}
		SetEnterCar_AllClear(car, m_vehDoor, info.m_flag, force);
	} else {
		SetMyVehicle(NULL);
		SetMoveState(PEDMOVE_STILL);
	}
}

void
CPed::SetEnterCar_AllClear(CVehicle *car, uint32 doorNode, uint32 doorFlag, bool force)
{
	float zDiff = 0.0f;
	car->m_nGettingInFlags |= doorFlag;
	bVehEnterDoorIsBlocked = false;
	if (GetPedState() != PED_SEEK_CAR && GetPedState() != PED_SEEK_IN_BOAT)
		SetStoredState();
	SetSeekTarget(car);
	m_vehDoor = doorNode;
	SetPedState(PED_ENTER_CAR);
	if (m_vehDoor == CAR_DOOR_RF && GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER &&
		car->m_vehType != VEHICLE_TYPE_BIKE && car->m_vehType != VEHICLE_TYPE_BICYCLE)
		car->bIsBeingCarJacked = true;
	SetMyVehicle((CVehicle *)GetSeekTarget());
	((CVehicle *)GetSeekTarget())->m_nNumGettingIn++;
	bUsesCollision = false;
	CVector doorOpenPos;
	doorOpenPos = GetPositionToOpenCarDoor(car, m_vehDoor, this);
	if (!m_pMyVehicle->bIsBus)
		zDiff = doorOpenPos.z - GetPosition().z; // no longer used
	if (zDiff < 0.0f)
		zDiff = 0.0f;
	m_vecOffsetSeek = doorOpenPos - GetPosition();
	m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 600;
	if (car->m_vehType == VEHICLE_TYPE_JETSKI) {
		if (force) {
			PedSetInCarCB(NULL, this);
			car->m_nGettingInFlags &= ~doorFlag;
			bVehExitWillBeInstant = true;
		} else {
			CVehicleDoorInfo info(car, m_vehDoor);
			CPedVehicleAnim anim(this, car, info.m_door);
			anim.Blend(VEHICLEACTION_ALIGN, 4.0f);
			GetVehicleAnim()->SetFinishCallback(PedAnimAlignCB, this);
			car->AutoPilot.m_nCruiseSpeed = 0;
		}
	} else if (car->m_vehType == VEHICLE_TYPE_BOAT) {
		PedSetInCarCB(NULL, this);
		if (car->pHandling->ModelFlags & 0x400)
			SetVehicleAnim(BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT, 100.0f));
		else
			SetVehicleAnim(BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_BOAT_DRIVE, 100.0f));
		car->m_nGettingInFlags &= ~doorFlag;
		bVehExitWillBeInstant = true;
	} else if (car->GetVehicleAppearance() != VEHICLE_APPEARANCE_BIKE) { // so in the original
		PedAnimAlignCB(NULL, this);
		car->AutoPilot.m_nCruiseSpeed = 0;
	} else if (car->bIsBus) {
		PedAnimAlignCB(NULL, this);
	} else {
		CVehicleDoorInfo info(car, m_vehDoor);
		CPedVehicleAnim anim(this, car, info.m_door);
		anim.Blend(VEHICLEACTION_ALIGN, 4.0f);
		GetVehicleAnim()->SetFinishCallback(PedAnimAlignCB, this);
	}
}

void
CPed::EnterCar()
{
	CVehicle *veh = m_pMyVehicle;
	if (IsPlayer()) {
		bKnockedUpIntoAir = false;
		bKnockedOffBike = false;
	}
	if (m_pMyVehicle == NULL || m_pMyVehicle->GetStatus() == STATUS_WRECKED || m_fHealth <= 1.0f) {
		QuitEnteringCar();
		SetDie();
		return;
	}
	CVector posForDoor;
	posForDoor = GetPositionToOpenCarDoor(veh, m_vehDoor, this);
	//! GUESS: inferred from SetEnterCar_AllClear; the clamped height is no longer used
	float zDiff = posForDoor.z - GetPosition().z;
	if (zDiff < 0.0f)
		zDiff = 0.0f;
	if (veh->CanPedOpenLocks(this) && m_vehDoor && GetVehicleAnim()) {
		veh->ProcessOpenDoor(m_vehDoor, GetVehicleAnim()->animId, GetVehicleAnim()->currentTime);
	}
	bIsInTheAir = false;
	CAnimBlendAssociation *anim = GetVehicleAnim(); // not used
	LineUpPedWithCar(LINE_UP_TO_CAR_START);
	if (veh->GetVehicleType() == VEHICLE_TYPE_BIKE || veh->GetVehicleType() == VEHICLE_TYPE_BICYCLE) {
		CBike *bike = (CBike *)veh;
		if (bike->GetStatus() == STATUS_ABANDONED && !bike->bIsBeingPickedUp && GetVehicleAnim()) {
			if ((GetVehicleAnim()->GetAnimId() == ANIM_STD_BIKE_PICKUP_LHS ||
					GetVehicleAnim()->GetAnimId() == ANIM_STD_BIKE_PICKUP_RHS) &&
				GetVehicleAnim()->currentTime > 0.4667f)
				bike->bIsBeingPickedUp = true;
			else if ((GetVehicleAnim()->GetAnimId() == ANIM_STD_BIKE_PULLUP_LHS ||
						 GetVehicleAnim()->GetAnimId() == ANIM_STD_BIKE_PULLUP_RHS) &&
				GetVehicleAnim()->currentTime > 0.4667f)
				bike->bIsBeingPickedUp = true;
		} else if (GetPedState() == PED_CARJACK && GetVehicleAnim()) {
			if (GetVehicleAnim()->currentTime > 0.4f) {
				float lastTime = GetVehicleAnim()->currentTime;
				lastTime -= GetVehicleAnim()->timeStep;
				if (lastTime <= 0.4f) {
					if (GetVehicleAnim()->GetAnimId() == ANIM_BIKE_KICK)
						DMAudio.PlayOneShot(m_audioEntityId, SOUND_188, 3.0f);
					else if (GetVehicleAnim()->GetAnimId() == ANIM_STD_BIKE_ELBOW_LHS ||
						GetVehicleAnim()->GetAnimId() == ANIM_STD_BIKE_ELBOW_RHS)
						DMAudio.PlayOneShot(m_audioEntityId, SOUND_187, 3.0f);
				}
			}
		}
	}
}

void
CPed::QuitEnteringCar()
{
	CVehicle *veh = m_pMyVehicle;
	if (GetVehicleAnim())
		GetVehicleAnim()->blendDelta = -1000.0f;
	RestartNonPartialAnims();
	if (!GetAnimAssociation(GetClump(), ANIM_STD_IDLE))
		BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 100.0f);
	if (veh) {
		if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER || GetPedState() == PED_CARJACK)
			veh->bIsBeingCarJacked = false;
		if (veh->m_nNumGettingIn != 0)
			veh->m_nNumGettingIn--;
		if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER || GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER)
			if (veh->GetModelIndex() != MI_AMBULAN)
				RestorePreviousObjective();
		if (veh->m_vehType == VEHICLE_TYPE_BIKE || veh->m_vehType == VEHICLE_TYPE_BICYCLE ||
			veh->m_vehType == VEHICLE_TYPE_JETSKI) {
			CVehicleDoorInfo info(veh, m_vehDoor);
			veh->m_nGettingInFlags &= ~info.m_flag;
			((CBike *)veh)->bIsBeingPickedUp = false;
		} else {
			CVehicleDoorInfo info(veh, m_vehDoor);
			veh->m_nGettingInFlags &= ~info.m_flag;
		}
	}
	SetUsesCollision(true);
	if (GetPedState() != PED_DEAD && GetPedState() != PED_DIE) {
		SetPedState(PED_UNK_69);
		SetMyVehicle(NULL);
		SetIdle();
	} else if (GetVehicleAnim()) {
		GetVehicleAnim()->blendDelta = -4.0f;
		GetVehicleAnim()->flags |= ASSOC_DELETEFADEDOUT;
		GetVehicleAnim()->flags &= ~ASSOC_RUNNING;
	}
	SetVehicleAnim(NULL);
	if (veh && veh->VehicleCreatedBy == RANDOM_VEHICLE && veh->GetAutoPilot()->m_nCruiseSpeed == 0)
		veh->GetAutoPilot()->m_nCruiseSpeed = 17;
}

void
CPed::SetExitBoat(CVehicle *boat)
{
	SetPedState(PED_IDLE);
	CVector newPos = GetPosition();
	BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 100.0f);
	RemoveInCarAnims(false);
	if (boat->IsUpsideDown()) {
		newPos = CModelInfo::ms_modelInfoPtrs[boat->GetModelIndex()]->GetColModel()->boundingBox.min;
		newPos.x = 0.0f;
		newPos.y = 0.0f;
		newPos = boat->GetMatrix() * newPos;
		newPos.z += 1.0f;
		m_vehDoor = CAR_DOOR_RF;
		PedSetOutCarCB(NULL, this);
		SetIsStanding(true);
		m_pCurSurface = boat;
		m_pCurSurface->RegisterReference((CEntity **)&m_pCurSurface);
		m_pCurrentPhysSurface = boat;
	} else {
		if (boat->GetModelIndex() == MI_SKIMMER) {
			if (!boat->bIsInWater) {
				m_vehDoor = CAR_DOOR_RF;
				PedSetOutCarCB(NULL, this);
				SetIsStanding(true);
				SetMoveState(PEDMOVE_STILL);
				bTryingToReachDryLand = true;
				newPos = boat->GetPosition() +
					CModelInfo::ms_modelInfoPtrs[boat->GetModelIndex()]->GetColModel()->boundingBox.max.x * 0.6f *
						boat->GetRight() +
					(CModelInfo::ms_modelInfoPtrs[boat->GetModelIndex()]->GetColModel()->boundingBox.min.z + 1.04f) *
						boat->GetUp();
				SetPosition(newPos);
				if (m_pMyVehicle) {
					PositionPedOutOfCollision();
				} else {
					SetMyVehicle(boat);
					PositionPedOutOfCollision();
					SetMyVehicle(NULL);
				}
				return;
			}
			newPos.z += 2.0f;
		}
		m_vehDoor = CAR_DOOR_RF;
		PedSetOutCarCB(NULL, this);
		SetIsStanding(true);
		m_pCurSurface = boat;
		m_pCurSurface->RegisterReference((CEntity **)&m_pCurSurface);
		m_pCurrentPhysSurface = boat;
		CColPoint foundCol;
		CEntity *foundEnt = NULL;
		newPos.z += 1.0f;
		if (CWorld::ProcessVerticalLine(
				newPos, newPos.z - 2.4f, foundCol, foundEnt, false, true, false, false, false, false, NULL))
			newPos.z = foundCol.GetPoint().z + 1.04f;
	}
	SetPosition(newPos);
	SetMoveState(PEDMOVE_STILL);
	SetMoveSpeed(boat->m_vecMoveSpeed);
}

void
CPed::SetExitCar(CVehicle *veh, uint32 wantedDoorNode)
{
	CVector exitPos;
	uint32 optedDoorNode = wantedDoorNode;
	bool canJumpOut = false;
	bool isPlayer = IsPlayer();
	bool teleportNeeded = false;
	bool noDriver = false;
	if (!isPlayer && CharCreatedBy == MISSION_CHAR)
		noDriver = veh->pDriver == NULL;
	if (!veh->CanPedExitCar(noDriver)) {
		if (IsPlayer())
			canJumpOut = veh->CanPedJumpOutCar();
		if (!canJumpOut) {
			if (veh->pDriver) {
				if (!veh->pDriver->IsPlayer() && veh->GetAutoPilot()->m_nCarMission != 28) {
					veh->GetAutoPilot()->m_nCruiseSpeed = 0;
					veh->GetAutoPilot()->m_nCarMission = MISSION_NONE;
				} else if (veh->pDriver != this) {
					m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 5000;
					if (bFrightenedInJackedCar)
						bHeldHostageInCar = true;
				}
			}
			return;
		}
	}
	if (m_nPedState == PED_EXIT_CAR || m_nPedState == PED_DRAG_FROM_CAR)
		return;
	SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
	m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
	CPed *pedOnSideSeat = NULL;
	if (wantedDoorNode == 0) {
		optedDoorNode = CAR_DOOR_LF;
		if (veh->IsBikeType()) {
			if (canJumpOut) {
				optedDoorNode = CAR_BOOT;
				if (veh->GetPassenger(0) == this)
					optedDoorNode = CAR_BUMP_REAR;
			} else {
				optedDoorNode = CAR_DOOR_LF;
				if (veh->GetPassenger(0) == this)
					optedDoorNode = CAR_DOOR_LR;
			}
		} else if (veh->bIsBus) {
			optedDoorNode = CAR_DOOR_LF;
		} else if (veh->pDriver == this) {
			optedDoorNode = CAR_DOOR_LF;
		} else if (veh->GetPassenger(0) == this) {
			optedDoorNode = CAR_DOOR_RF;
		} else if (veh->GetPassenger(1) == this) {
			optedDoorNode = CAR_DOOR_LR;
		} else if (veh->GetPassenger(2) == this) {
			optedDoorNode = CAR_DOOR_RR;
		} else {
			for (int i = 3; i < veh->m_nNumMaxPassengers; i++) {
				if (veh->GetPassenger(i) == this) {
					if (i & 1)
						optedDoorNode = CAR_DOOR_RR;
					else
						optedDoorNode = CAR_DOOR_LR;
					break;
				}
			}
		}
	}
	CVehicleDoorInfo info(veh, optedDoorNode);
	bool someoneEntersFromOurExitDoor, someoneExitsFromOurExitDoor;
	if (veh->m_nGettingInFlags & info.m_flag)
		someoneEntersFromOurExitDoor = true;
	else
		someoneEntersFromOurExitDoor = false;
	if (veh->m_nGettingOutFlags & info.m_flag)
		someoneExitsFromOurExitDoor = true;
	else
		someoneExitsFromOurExitDoor = false;
	if (someoneEntersFromOurExitDoor && m_objective == OBJECTIVE_LEAVE_CAR) {
		RestorePreviousObjective();
		return;
	}
	if (someoneExitsFromOurExitDoor && !(m_nPedType == PEDTYPE_COP && veh->bIsBus))
		return;
	bool thereIsRoom;
	if (canJumpOut) {
		exitPos = GetPosition();
		if (veh->m_vehType == VEHICLE_TYPE_HELI)
			thereIsRoom = veh->IsRoomForPedToLeaveCar(optedDoorNode, NULL);
		else
			thereIsRoom = true;
	} else {
		exitPos = GetPositionToOpenCarDoor(veh, optedDoorNode, this);
		thereIsRoom = veh->IsRoomForPedToLeaveCar(optedDoorNode, NULL);
	}
	if (!thereIsRoom) {
		uint32 firstOptedDoor = optedDoorNode;
		bool trySideSeat = false;
		if (veh->m_vehType != VEHICLE_TYPE_HELI || !IsPlayer()) {
			if (veh->IsBikeType()) {
				switch (optedDoorNode) {
				case CAR_DOOR_RF: optedDoorNode = CAR_DOOR_LF; break;
				case CAR_DOOR_LR: optedDoorNode = CAR_DOOR_RR; break;
				case CAR_DOOR_LF: optedDoorNode = CAR_DOOR_RF; break;
				case CAR_DOOR_RR: optedDoorNode = CAR_DOOR_LR; break;
				default: break;
				}
			} else {
				switch (optedDoorNode) {
				case CAR_DOOR_LF:
					if (veh->GetPassenger(0) == NULL && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RF) &&
						!(veh->m_nGettingOutFlags & CAR_DOOR_FLAG_RF))
						optedDoorNode = CAR_DOOR_RF;
					else {
						pedOnSideSeat = veh->GetPassenger(0);
						trySideSeat = true;
					}
					break;
				case CAR_DOOR_LR:
					if (veh->GetPassenger(2) == NULL && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RR) &&
						!(veh->m_nGettingOutFlags & CAR_DOOR_FLAG_RR))
						optedDoorNode = CAR_DOOR_RR;
					else {
						pedOnSideSeat = veh->GetPassenger(2);
						trySideSeat = true;
					}
					break;
				case CAR_DOOR_RF:
					if (veh->pDriver == NULL && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_LF) &&
						!(veh->m_nGettingOutFlags & CAR_DOOR_FLAG_LF))
						optedDoorNode = CAR_DOOR_LF;
					else {
						pedOnSideSeat = veh->pDriver;
						trySideSeat = true;
					}
					break;
				case CAR_DOOR_RR:
					if (veh->GetPassenger(1) == NULL && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_LR) &&
						!(veh->m_nGettingOutFlags & CAR_DOOR_FLAG_LR))
						optedDoorNode = CAR_DOOR_LR;
					else {
						pedOnSideSeat = veh->GetPassenger(1);
						trySideSeat = true;
					}
					break;
				default: break;
				}
			}
			if (trySideSeat) {
				if (pedOnSideSeat && !IsPlayer() && CharCreatedBy != MISSION_CHAR)
					return;
				switch (optedDoorNode) {
				case CAR_DOOR_LF: optedDoorNode = CAR_DOOR_RF; break;
				case CAR_DOOR_LR: optedDoorNode = CAR_DOOR_RR; break;
				case CAR_DOOR_RF: optedDoorNode = CAR_DOOR_LF; break;
				case CAR_DOOR_RR: optedDoorNode = CAR_DOOR_LR; break;
				default: break;
				}
			}
			exitPos = GetPositionToOpenCarDoor(veh, optedDoorNode, this);
			thereIsRoom = veh->IsRoomForPedToLeaveCar(optedDoorNode, NULL);
		}
		if (!thereIsRoom) {
			if (!IsPlayer() && CharCreatedBy != MISSION_CHAR)
				return;
			optedDoorNode = firstOptedDoor; // needed for PositionPedOutOfCollision()
			m_vehDoor = optedDoorNode;
			PositionPedOutOfCollision();
			teleportNeeded = true;
		}
	}
	if (!someoneExitsFromOurExitDoor && (optedDoorNode == CAR_DOOR_LF || optedDoorNode == CAR_DOOR_RF) && !IsPlayer() &&
		m_nPedType != PEDTYPE_COP) {
		int playerState = FindPlayerPed()->GetPedState();
		if (playerState == PED_EXIT_CAR)
			return;
		if (playerState == PED_IDLE) {
			CVector doorPos = GetPositionToOpenCarDoor(veh, optedDoorNode);
			CVector dist = FindPlayerPed()->GetPosition() - doorPos;
			if (dist.MagnitudeSqr() < sq(0.6f))
				return;
		}
	}
	uint16 exitDoor = optedDoorNode;
	if (!teleportNeeded && veh->IsOnItsSide()) {
		m_vehDoor = exitDoor;
		PositionPedOutOfCollision();
		teleportNeeded = true;
	}
	if (GetPedState() == PED_FLEE_POS) {
		SetLastPedState(PED_FLEE_POS);
		SetPrevMoveState(PEDMOVE_RUN);
		SetMoveState(PEDMOVE_SPRINT);
	} else {
		SetLastPedState(PED_IDLE);
		SetPrevMoveState(PEDMOVE_STILL);
		SetMoveState(PEDMOVE_STILL);
	}
	bUsesCollision = false;
	SetSeekTarget(veh);
	m_vehDoor = exitDoor;
	SetPedState(PED_EXIT_CAR);
	CVehicleDoorInfo exitInfo(veh, m_vehDoor);
	CPedVehicleAnim anim(this, veh, exitInfo.m_door);
	if (GetVehicleAnim() && GetVehicleAnim()->flags & ASSOC_PARTIAL)
		GetVehicleAnim()->blendDelta = -1000.0f;
	RemoveVehicleAimAnims();
	RemoveInCarAnims(false);
	SetMoveState(PEDMOVE_NONE);
	BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 100.0f);
	veh->AutoPilot.m_nCruiseSpeed = 0;
	if (teleportNeeded) {
		PedSetOutCarCB(NULL, this);
	} else if (veh->GetUp().z <= -0.8f && veh->m_vehType != VEHICLE_TYPE_BIKE &&
		veh->m_vehType != VEHICLE_TYPE_BICYCLE && veh->m_vehType != VEHICLE_TYPE_JETSKI) {
		anim.Add(VEHICLEACTION_CRAWL_OUT);
		GetVehicleAnim()->SetFinishCallback(PedSetOutCarCB, this);
		HoldPosition();
	} else {
		if (veh->UsesGetInAnim78() && !canJumpOut)
			anim.Add(VEHICLEACTION_14);
		else
			anim.Add(VEHICLEACTION_GET_OUT);
		if (!canJumpOut && !bBusJacked)
			veh->m_nGettingOutFlags |= exitInfo.m_flag;
		if (!canJumpOut || veh->m_vehType == VEHICLE_TYPE_HELI || veh->m_vehType == VEHICLE_TYPE_PLANE)
			GetVehicleAnim()->SetFinishCallback(PedAnimStepOutCarCB, this);
		else {
			GetVehicleAnim()->SetFinishCallback(RestoreHeadingRateCB, this);
			m_headingRate = 0.0f;
		}
		HoldPosition();
	}
	bChangedSeat = false;
	if (veh->bIsBus)
		bRenderPedInCar = true;
	SetRadioStation();
	if (this == veh->pDriver) {
		if (IsPlayer())
			veh->SetStatus(STATUS_PLAYER_DISABLED);
		else
			veh->SetStatus(STATUS_ABANDONED);
	}
}

void
CPed::ExitCar()
{
	CVehicle *veh = m_pMyVehicle;
	if (bAimsFromVehicle) {
		bAimsFromVehicle = false;
		return;
	}
	if (!GetVehicleAnim())
		return;
	AnimationId exitAnim = (AnimationId)GetVehicleAnim()->animId;
	float animTime = GetVehicleAnim()->currentTime;
	if (exitAnim == ANIM_BIKE_GETOFF_BACK) {
		float knockOffTime = 0.35f;
		if (m_pMyVehicle->GetModelIndex() == 229 || m_pMyVehicle->GetModelIndex() == 232 ||
			m_pMyVehicle->GetModelIndex() == 231)
			knockOffTime = 0.55f;
		if (animTime > knockOffTime && m_pMyVehicle && m_pMyVehicle->IsBikeType())
			((CBike *)m_pMyVehicle)->KnockOffRider(WEAPONTYPE_UNARMED, 0, this, false);
		else
			LineUpPedWithCar(LINE_UP_TO_CAR_FALL);
	} else if (exitAnim == ANIM_STD_ROLLOUT_LHS || exitAnim == ANIM_STD_ROLLOUT_RHS) {
		if (animTime > 0.07f && m_pMyVehicle &&
			(m_pMyVehicle->IsSeaplane() || m_pMyVehicle->m_vehType == VEHICLE_TYPE_CAR || m_pMyVehicle->bIsBus)) {
			if (exitAnim == ANIM_STD_ROLLOUT_LHS)
				((CAutomobile *)m_pMyVehicle)->KnockPedOutCar(WEAPONTYPE_UNIDENTIFIED, CAR_DOOR_LF, this);
			else
				((CAutomobile *)m_pMyVehicle)->KnockPedOutCar(WEAPONTYPE_UNIDENTIFIED, CAR_DOOR_RF, this);
		} else
			LineUpPedWithCar(LINE_UP_TO_CAR_FALL);
	} else {
		veh->ProcessOpenDoor(m_vehDoor, GetVehicleAnim()->animId, GetVehicleAnim()->currentTime);
		if (GetSeekTarget()) {
			if (veh->GetUp().z <= -0.8f || exitAnim == ANIM_STD_CAR_CLOSE_RHS || exitAnim == ANIM_STD_CAR_CLOSE_LHS ||
				animTime > 0.3f || m_pMyVehicle->GetModelIndex() == MI_DODO)
				LineUpPedWithCar(LINE_UP_TO_CAR_END);
			else
				LineUpPedWithCar(LINE_UP_TO_CAR_START);
		}
		if (m_nPedState == PED_EXIT_CAR) {
			CPed *foundPed = NULL;
			for (int i = 0; i < m_numNearPeds; i++) {
				CVector2D dist;
				dist = CVector2D(m_nearPeds[i]->GetPosition() - GetPosition());
				if (dist.MagnitudeSqr() < sq(0.2f)) {
					foundPed = m_nearPeds[i];
					break;
				}
			}
			if (foundPed &&
				(!foundPed->IsPlayer() || m_nPedType == PEDTYPE_COP || GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT ||
					GetObjective() == OBJECTIVE_KILL_CHAR_ANY_MEANS))
				if (animTime > 0.4f && foundPed->IsPedInControl())
					foundPed->SetFall(1000, ANIM_STD_HIGHIMPACT_FRONT, 1);
		}
	}
}

CVector
CPed::GetPositionToOpenCarDoor(CVehicle *veh, uint32 component, CPed *ped)
{
	CVector doorPos;
	CVector vehDoorOffset;
	CVector result;
	CVector vehPos;
	CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
	if (veh->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE || veh->m_vehType == VEHICLE_TYPE_JETSKI) {
		CBike *bike = (CBike *)veh;
		if (component == CAR_WINDSCREEN) {
			vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_BIKE_HARLEY, ANIM_BIKE_KICK);
			doorPos = vehModel->GetFrontSeatPosn();
			if (ped)
				ped->AdjustFrontSeatPosition(doorPos);
			result = doorPos + vehDoorOffset;
			result = bike->GetMatrix() * result;
		} else {
			vehDoorOffset = *PedAnimInfo->GetOffset(veh->GetAnimGroupId(), veh->GetJumpOnAnim(true));
			doorPos = vehModel->GetFrontSeatPosn();
			if (ped)
				ped->AdjustFrontSeatPosition(doorPos);
			if (component == CAR_DOOR_LR || component == CAR_DOOR_RR)
				doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			if (component == CAR_DOOR_LF || component == CAR_DOOR_LR)
				vehDoorOffset.x = -vehDoorOffset.x;
			bike->GetCorrectedWorldDoorPosition(result, vehDoorOffset, doorPos);
		}
	} else {
		float seatOffset;
		if (veh->bIsVan && (component == CAR_DOOR_LR || component == CAR_DOOR_RR)) {
			seatOffset = 0.0f;
			vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_VAN, ANIM_STD_VAN_GET_IN_REAR_LHS);
		} else {
			seatOffset = veh->pHandling->fSeatOffsetDistance;
			if (veh->bLowVehicle)
				vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS);
			else if (veh->UsesGetInAnim78())
				vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_78);
			else
				vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
		}
		switch (component) {
		case CAR_DOOR_LF:
			doorPos = vehModel->GetFrontSeatPosn();
			doorPos.x = -(doorPos.x + seatOffset);
			break;
		case CAR_DOOR_RF:
			doorPos = vehModel->GetFrontSeatPosn();
			doorPos.x += seatOffset;
			vehDoorOffset.x = -vehDoorOffset.x;
			break;
		case CAR_DOOR_LR:
			doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			doorPos.x = -(doorPos.x + seatOffset);
			break;
		case CAR_DOOR_RR:
			doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			doorPos.x += seatOffset;
			vehDoorOffset.x = -vehDoorOffset.x;
			break;
		default:
			doorPos = vehModel->GetFrontSeatPosn();
			vehDoorOffset = CVector(0.0f, 0.0f, 0.0f);
			break;
		}
		result = doorPos - vehDoorOffset;
		result = Multiply3x3(veh->GetMatrix(), result);
		vehPos = veh->GetPosition();
		result += vehPos;
		doorPos = Multiply3x3(veh->GetMatrix(), doorPos); // not used
		vehPos = veh->GetPosition();
		doorPos += vehPos;
	}
	return result;
}

// the nearest front door of a vehicle of another player (new in VCS, name ours)
int32
CPed::GetNearestDoor(CNetVehicle *veh, CVector *doorPos)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
	if (mi->m_pHandling->ModelFlags & HANDLING_IS_BIKE) {
		*doorPos = veh->GetPosition();
		return CAR_DOOR_LF;
	}
	cNetVehicleStates *states = (cNetVehicleStates *)veh->GetStates();
	CVector vehPos = ((cNetVehicleState *)states->Get())->m_matrix.GetPosition();
	CVector seat, pos;
	CVector offset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
	offset.x = -offset.x;
	seat = mi->GetFrontSeatPosn();
	seat.x = -seat.x;
	pos = seat + offset;
	pos = Multiply3x3(((cNetVehicleState *)states->Get())->m_matrix, pos);
	pos += vehPos;
	CVector lfPos = pos;
	seat = mi->GetFrontSeatPosn();
	offset.x = -offset.x;
	pos = seat + offset;
	pos = Multiply3x3(((cNetVehicleState *)states->Get())->m_matrix, pos);
	pos += vehPos;
	CVector rfPos = pos;
	if (doorPos)
		*doorPos = pos;
	if ((rfPos - GetPosition()).Magnitude2D() > (lfPos - GetPosition()).Magnitude2D())
		return CAR_DOOR_LF;
	return CAR_DOOR_RF;
}

// room to open the left front door of the vehicle of another player and to pull out the driver (new in VCS, name ours)
bool
CPed::IsRoomToEnterNetVehicle(CNetVehicle *veh, CVector *doorPos)
{
	CMatrix matrix;
	CVector seatPos, offset;
	if (veh->GetVehicleType() == VEHICLE_TYPE_BIKE) {
		CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
		cNetVehicleStates *states = (cNetVehicleStates *)veh->GetStates();
		CVector pos = mi->GetFrontSeatPosn();
		pos.x = -pos.x;
		seatPos = ((cNetVehicleState *)states->Get())->m_matrix * pos;
		offset = pos - *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
		offset += *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_BIKE_FALLOFF);
		matrix = ((cNetVehicleState *)states->Get())->m_matrix;
	} else if (veh->GetVehicleType() == VEHICLE_TYPE_BOAT) {
		CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
		cNetVehicleStates *states = (cNetVehicleStates *)veh->GetStates();
		CVector pos = mi->GetFrontSeatPosn();
		pos.x = -pos.x;
		seatPos = ((cNetVehicleState *)states->Get())->m_matrix * pos;
		offset = pos - *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
		offset += *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LHS);
		matrix = ((cNetVehicleState *)states->Get())->m_matrix;
	} else if (veh->GetVehicleType() == VEHICLE_TYPE_HELI) {
		CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
		cNetVehicleStates *states = (cNetVehicleStates *)veh->GetStates();
		CVector pos = mi->GetFrontSeatPosn();
		pos.x = -pos.x;
		seatPos = ((cNetVehicleState *)states->Get())->m_matrix * pos;
		offset = pos - *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
		offset += *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LHS);
		matrix = ((cNetVehicleState *)states->Get())->m_matrix;
	} else if (veh->GetVehicleType() == VEHICLE_TYPE_QUAD) {
		CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
		cNetVehicleStates *states = (cNetVehicleStates *)veh->GetStates();
		CVector pos = mi->GetFrontSeatPosn();
		pos.x = -pos.x;
		seatPos = ((cNetVehicleState *)states->Get())->m_matrix * pos;
		offset = pos - *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
		offset += *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_BIKE_FALLOFF);
		matrix = ((cNetVehicleState *)states->Get())->m_matrix;
	} else {
		CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
		cNetVehicleStates *states = (cNetVehicleStates *)veh->GetStates();
		CVector pos = mi->GetFrontSeatPosn();
		pos.x = -pos.x;
		seatPos = ((cNetVehicleState *)states->Get())->m_matrix * pos;
		offset = pos - *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
		bool not3 = ((uint8 *)states->Get())[0x382] != 3; // meaning unknown
		if (not3)
			offset += *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_QUICKJACKED);
		else {
			offset += *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LHS);
			offset.x -= 2.0f;
			offset.y += 0.2f;
		}
		matrix = ((cNetVehicleState *)states->Get())->m_matrix;
	}
	CVector pos = Multiply3x3(matrix, offset);
	pos.x += matrix.px;
	pos.y += matrix.py;
	pos.z += matrix.pz;
	CVector dir = pos - seatPos;
	pos.z += 0.5f;
	if (((CVehicle *)veh)->bLowVehicle)
		pos.z += 0.3f;
	float length = dir.Magnitude();
	CVector target = seatPos + (length + 0.6f) / length * dir;
	if (CWorld::GetIsLineOfSightClear(seatPos, target, true, false, false, true, false, false) == false)
		return false;
	if (CWorld::TestSphereAgainstWorld(pos, 0.6f, this, true, true, false, true, false, false))
		return false;
	return true;
}

void
CPed::GetNearestDoor(CVehicle *veh, CVector &posToOpen)
{
	CVector lfPos, rfPos;
	CVector2D lfDist, rfDist;
	CVector *enterOffset = NULL;
	if (veh->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE || veh->m_vehType == VEHICLE_TYPE_JETSKI) {
		if (GetObjective() != OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
			if (Abs(veh->GetRight().z) < 0.1f || veh->m_vehType == VEHICLE_TYPE_BICYCLE) {
				lfPos = GetPosition() - veh->GetPosition();
				float angleDiff = Atan2(-lfPos.x, lfPos.y);
				angleDiff -= Atan2(-veh->GetForward().x, veh->GetForward().y);
				if (angleDiff > PI)
					angleDiff -= TWOPI;
				else if (angleDiff < -PI)
					angleDiff += TWOPI;
				if (Abs(angleDiff) < DEGTORAD(30.0f) &&
					((IsPlayer() && ((CPlayerPed *)this)->m_fMoveSpeed > 1.5f && !m_vehDoor) ||
						(!IsPlayer() && m_nPedType != PEDTYPE_COP && GetMoveState() == PEDMOVE_RUN &&
							m_pedStats->m_temper > 65 && !m_vehDoor) ||
						m_vehDoor == CAR_WINDSCREEN)) {
					m_vehDoor = CAR_WINDSCREEN;
					posToOpen = GetPositionToOpenCarDoor(veh, CAR_WINDSCREEN, this);
					return;
				}
			}
		}
	} else if (m_vehDoor == CAR_DOOR_LF && veh->pDriver && !veh->bLowVehicle && !veh->bIsBus)
		enterOffset = PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_QUICKJACKED);
	lfPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_LF, this);
	rfPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_RF, this);
	lfDist.x = lfPos.x - GetPosition().x;
	lfDist.y = lfPos.y - GetPosition().y;
	rfDist.x = rfPos.x - GetPosition().x;
	rfDist.y = rfPos.y - GetPosition().y;
	if (lfDist.MagnitudeSqr() < rfDist.MagnitudeSqr()) {
		if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, enterOffset)) {
			m_vehDoor = CAR_DOOR_LF;
			posToOpen = lfPos;
		} else if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_RF, enterOffset)) {
			m_vehDoor = CAR_DOOR_RF;
			posToOpen = rfPos;
		}
	} else {
		if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_RF, enterOffset)) {
			if ((veh->GetPassenger(0) && veh->m_vehType != VEHICLE_TYPE_BIKE &&
					veh->m_vehType != VEHICLE_TYPE_BICYCLE && veh->m_vehType != VEHICLE_TYPE_JETSKI &&
					(veh->GetPassenger(0)->m_leader == this || veh->GetPassenger(0)->bDontDragMeOutCar ||
						(veh->VehicleCreatedBy == MISSION_VEHICLE &&
							GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER)) &&
					veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, enterOffset)) ||
				((veh->m_nGettingInFlags & CAR_DOOR_FLAG_RF) &&
					veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, enterOffset))) {
				m_vehDoor = CAR_DOOR_LF;
				posToOpen = lfPos;
			} else {
				m_vehDoor = CAR_DOOR_RF;
				posToOpen = rfPos;
			}
		} else if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, enterOffset)) {
			m_vehDoor = CAR_DOOR_LF;
			posToOpen = lfPos;
		}
	}
}

bool
CPed::GetNearestPassengerDoor(CVehicle *veh, CVector &posToOpen)
{
	CVector rfPos, lrPos, rrPos;
	CVector2D rfPosDist, lrPosDist, rrPosDist, nextToCompare;
	bool canEnter = false;
	CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
	switch (veh->GetModelIndex()) {
	case MI_BUS:
		m_vehDoor = CAR_DOOR_RF;
		posToOpen = GetPositionToOpenCarDoor(veh, CAR_DOOR_RF, this);
		return true;
	case 194:
		if (bOnlySitsInRear)
			return false;
		if (veh->GetPassenger(0))
			return false;
		if (veh->m_nGettingInFlags & CAR_DOOR_FLAG_RF)
			return false;
		if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_RF, NULL)) {
			m_vehDoor = CAR_DOOR_RF;
			posToOpen = GetPositionToOpenCarDoor(veh, CAR_DOOR_RF, this);
			return true;
		}
		return false;
	case MI_RHINO:
	default: break;
	}
	rfPosDist = CVector2D(999.0f, 999.0f);
	lrPosDist = CVector2D(999.0f, 999.0f);
	rrPosDist = CVector2D(999.0f, 999.0f);
	if (veh->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE) {
		if (!veh->GetPassenger(0) && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_LR) &&
			veh->IsRoomForPedToLeaveCar(CAR_DOOR_LR, NULL)) {
			lrPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_LR, this);
			lrPosDist.x = lrPos.x - GetPosition().x;
			lrPosDist.y = lrPos.y - GetPosition().y;
			canEnter = true;
		}
		if (!veh->GetPassenger(0) && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RR) &&
			veh->IsRoomForPedToLeaveCar(CAR_DOOR_RR, NULL)) {
			rrPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_RR, this);
			rrPosDist.x = rrPos.x - GetPosition().x;
			rrPosDist.y = rrPos.y - GetPosition().y;
			canEnter = true;
		}
	} else if (!bOnlySitsInRear && !veh->GetPassenger(0) && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RF) &&
		veh->IsRoomForPedToLeaveCar(CAR_DOOR_RF, NULL) && !(veh->pHandling->ModelFlags & 0x4000)) {
		rfPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_RF, this);
		rfPosDist.x = rfPos.x - GetPosition().x;
		rfPosDist.y = rfPos.y - GetPosition().y;
		canEnter = true;
	}
	if (!bOnlySitsInFront && vehModel->m_numDoors == 4) {
		if (!veh->GetPassenger(1) && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_LR) &&
			veh->IsRoomForPedToLeaveCar(CAR_DOOR_LR, NULL)) {
			lrPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_LR, this);
			lrPosDist.x = lrPos.x - GetPosition().x;
			lrPosDist.y = lrPos.y - GetPosition().y;
			canEnter = true;
		}
		if (!veh->GetPassenger(2) && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RR) &&
			veh->IsRoomForPedToLeaveCar(CAR_DOOR_RR, NULL)) {
			rrPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_RR, this);
			rrPosDist.x = rrPos.x - GetPosition().x;
			rrPosDist.y = rrPos.y - GetPosition().y;
			canEnter = true;
		}
		if (!canEnter)
			veh->ShufflePassengersToMakeSpace();
	}
	nextToCompare = rfPosDist;
	posToOpen = rfPos;
	m_vehDoor = CAR_DOOR_RF;
	if (lrPosDist.MagnitudeSqr() < nextToCompare.MagnitudeSqr()) {
		m_vehDoor = CAR_DOOR_LR;
		nextToCompare = lrPosDist;
		posToOpen = lrPos;
	}
	if (rrPosDist.MagnitudeSqr() < nextToCompare.MagnitudeSqr()) {
		m_vehDoor = CAR_DOOR_RR;
		nextToCompare = rrPosDist;
		posToOpen = rrPos;
	}
	return canEnter;
}

void
CPed::GoToNearestDoor(CVehicle *veh)
{
	CVector posToOpen = veh->GetPosition();
	GetNearestDoor(veh, posToOpen);
	SetSeek(posToOpen, 0.5f);
	SetMoveState(PEDMOVE_RUN);
}

void
CPed::PedSetQuickDraggedOutCarPositionCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CMatrix pedMat(ped->GetMatrix());
	CVector finalPos;
	CVector draggedOutOffset;
	ped->SetUsesCollision(true);
	ped->RestartNonPartialAnims();
	draggedOutOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_QUICKJACKED);
	if (ped->GetVehDoor() == CAR_DOOR_RF || ped->GetVehDoor() == CAR_DOOR_RR)
		draggedOutOffset.x = -draggedOutOffset.x;
	finalPos = Multiply3x3(pedMat, draggedOutOffset);
	finalPos += ped->GetPosition();
	CVehicle *veh = ped->m_carInObjective;
	CPedPlacement::FindZCoorForPed(&finalPos, false);
	ped->SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
	ped->SetPosition(finalPos);
	if (veh) {
		ped->m_fRotationDest = veh->GetForward().Heading() - HALFPI;
		ped->m_fRotationCur = ped->m_fRotationDest;
		ped->CalculateNewOrientation();
	}
	if (veh &&
		!veh->IsRoomForPedToLeaveCar(ped->GetVehDoor(), PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_QUICKJACKED)))
		ped->PositionPedOutOfCollision();
	if (ped->CanSetPedState()) {
		ped->SetIdle();
		if (!ped->IsPlayer()) {
			if (veh) {
				if (ped->bFleeAfterExitingCar) {
					ped->bFleeAfterExitingCar = false;
					ped->SetFlee(CVector2D(veh->GetPosition().x, veh->GetPosition().y), 14000);
				} else if (ped->bWanderPathAfterExitingCar) {
					ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
					ped->bWanderPathAfterExitingCar = false;
				} else if (ped->bGonnaKillTheCarJacker) {
					ped->bGonnaKillTheCarJacker = false;
					ped->bFleeAfterExitingCar = false;
					if (ped->IsGangMember() && ped->CharCreatedBy != MISSION_CHAR) {
						if ((ped->GetPosition() - FindPlayerPed()->GetPosition()).Magnitude() < 3.5f)
							ped->SetPedInObjective(FindPlayerPed());
					}
					if (ped->m_pedInObjective) {
						if (ped->GetObjective() != OBJECTIVE_KILL_CHAR_ON_FOOT)
							ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, ped->m_pedInObjective);
					} else {
						if (veh->pDriver && veh->pDriver != ped &&
							(!veh->pDriver->IsPlayer() || !CTheScripts::IsPlayerOnAMission())) {
							ped->ClearObjective();
							ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
						} else
							ped->SetFlee(CVector2D(veh->GetPosition().x, veh->GetPosition().y), 14000);
						ped->bUsePedNodeSeek = true;
						ped->ClearNextPathNode();
						ped->Say(SOUND_PED_FLEE_RUN);
					}
				} else if (ped->m_pedStats->m_temper > ped->m_pedStats->m_fear && ped->CharCreatedBy != MISSION_CHAR &&
					veh->VehicleCreatedBy != MISSION_VEHICLE && veh->pDriver && veh->pDriver->IsPlayer() &&
					!CTheScripts::IsPlayerOnAMission()) {
					ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
				} else {
					ped->SetFlee(CVector2D(veh->GetPosition().x, veh->GetPosition().y), 10000);
					ped->bUsePedNodeSeek = true;
					ped->m_pNextPathNode = NULL;
					if (CGeneral::GetRandomNumber() & 1 || ped->m_pedStats->m_fear > 70) {
						ped->SetMoveState(PEDMOVE_SPRINT);
						ped->Say(SOUND_PED_FLEE_SPRINT);
					} else
						ped->Say(SOUND_PED_FLEE_RUN);
				}
			}
			if (ped->m_nLastPedState == PED_IDLE)
				ped->SetLastPedState(PED_WANDER_PATH);
		}
	}
}

void
CPed::PedSetDraggedOutCarPositionCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CMatrix pedMat(ped->GetMatrix());
	CVector finalPos;
	CVector draggedOutOffset;
	ped->SetUsesCollision(true);
	int32 animId = animAssoc->animId;
	ped->HoldPosition();
	ped->RestartNonPartialAnims();
	CVehicle *veh = ped->m_carInObjective;
	if (veh &&
		(veh->m_vehType == VEHICLE_TYPE_BIKE || veh->m_vehType == VEHICLE_TYPE_BICYCLE ||
			veh->m_vehType == VEHICLE_TYPE_QUAD))
		draggedOutOffset = *PedAnimInfo->GetOffset(veh->GetAnimGroupId(), ANIM_BIKE_HIT);
	else {
		if (animId == ANIM_STD_JACKEDCAR_LO_LHS)
			draggedOutOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LO_LHS);
		else
			draggedOutOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LHS);
		draggedOutOffset.z = 0.0f;
	}
	if (ped->GetVehDoor() == CAR_DOOR_RF || ped->GetVehDoor() == CAR_DOOR_RR)
		draggedOutOffset.x = -draggedOutOffset.x;
	if (ped->bBodyPartJustCameOff) {
		draggedOutOffset.x += 1.0f;
		draggedOutOffset.y += 0.2f;
	}
	finalPos = Multiply3x3(pedMat, draggedOutOffset);
	finalPos += ped->GetPosition();
	CPedPlacement::FindZCoorForPed(&finalPos, false);
	ped->SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
	ped->SetPosition(finalPos);
	if (veh && veh->m_vehType != VEHICLE_TYPE_BIKE && veh->m_vehType != VEHICLE_TYPE_BICYCLE &&
		!veh->IsRoomForPedToLeaveCar(ped->GetVehDoor(), &draggedOutOffset))
		ped->PositionPedOutOfCollision();
	if (ped->CanSetPedState()) {
		ped->SetPedState(PED_NONE);
		if (!veh) {
			ped->SetIdle();
			ped->SetGetUp();
			return;
		}
		if (ped->IsPlayer())
			ped->SetIdle();
		else if (ped->bFleeAfterExitingCar) {
			ped->bFleeAfterExitingCar = false;
			ped->SetFlee(CVector2D(veh->GetPosition().x, veh->GetPosition().y), 4000);
		} else if (ped->bWanderPathAfterExitingCar) {
			ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
			ped->bWanderPathAfterExitingCar = false;
		} else if (ped->bGonnaKillTheCarJacker) {
			ped->bGonnaKillTheCarJacker = false;
			ped->bFleeAfterExitingCar = false;
			if (ped->IsGangMember() && ped->CharCreatedBy != MISSION_CHAR) {
				if ((ped->GetPosition() - FindPlayerPed()->GetPosition()).Magnitude() < 3.5f)
					ped->SetPedInObjective(FindPlayerPed());
			}
			if (ped->m_pedInObjective) {
				if (veh && veh->pDriver)
					ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, veh->pDriver);
			} else {
				if (veh->pDriver && veh->pDriver != ped &&
					(!veh->pDriver->IsPlayer() || !CTheScripts::IsPlayerOnAMission())) {
					ped->ClearObjective();
					ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
				} else {
					ped->SetPedState(PED_NONE);
					ped->SetLastPedState(PED_NONE);
					ped->SetFlee(CVector2D(veh->GetPosition().x, veh->GetPosition().y), 4000);
				}
			}
		} else if (ped->m_pedStats->m_temper > ped->m_pedStats->m_fear && ped->CharCreatedBy != MISSION_CHAR &&
			veh->VehicleCreatedBy != MISSION_VEHICLE && veh->pDriver && veh->pDriver->IsPlayer() &&
			!CTheScripts::IsPlayerOnAMission()) {
			ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
		} else if (ped->m_pedStats->m_temper > ped->m_pedStats->m_fear && ped->CharCreatedBy != MISSION_CHAR &&
			veh->VehicleCreatedBy != MISSION_VEHICLE && !veh->pDriver && FindPlayerPed()->m_carInObjective == veh &&
			!CTheScripts::IsPlayerOnAMission()) {
			ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
		} else {
			ped->SetPedState(PED_NONE);
			ped->SetLastPedState(PED_NONE);
			ped->SetFlee(CVector2D(veh->GetPosition().x, veh->GetPosition().y), 10000);
			ped->bUsePedNodeSeek = true;
			ped->ClearNextPathNode();
		}
		ped->SetGetUp();
	}
	if (animId == ANIM_STD_JACKEDCAR_RHS || ped->bBodyPartJustCameOff) {
		float heading = ped->GetForward().Heading() + PI;
		ped->SetHeading(heading);
		ped->m_fRotationCur = heading;
		ped->m_fRotationDest = heading;
	}
}

bool
CPed::GetNearestTrainDoor(CVehicle *train, CVector &doorPos)
{
	CVehicleModelInfo *trainModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(train->GetModelIndex());
	CVector doorPosition, enterStepOffset;
	CMatrix trainMat(train->GetMatrix());

	GetNearestTrainPedPosition(train, doorPos);
	enterStepOffset = CVector(1.5f, 0.0f, 0.0f);
	const CVector &pos = trainModel->m_positions[m_vehDoor];
	doorPosition = pos - enterStepOffset;
	doorPosition = Multiply3x3(trainMat, doorPosition);
	doorPosition += train->GetPosition(); // not used
	return true;
}

uint8
CPed::GetNearestTrainPedPosition(CVehicle *train, CVector &enterPos)
{
	CVector leftEntryPos, midEntryPos, rightEntryPos, nearestPos;
	CVector leftDist, midDist, rightDist;
	CVector enterStepOffset;
	float distLeftEntry, distMidEntry, distRightEntry;
	CVehicleModelInfo *trainModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(train->GetModelIndex());
	enterStepOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
	CMatrix trainMat(train->GetMatrix());
	enterStepOffset = CVector(1.5f, 0.0f, 0.0f);
	if (train->GetPassenger(2) == NULL) {
		leftEntryPos = trainModel->m_positions[2] - enterStepOffset;
		leftEntryPos = Multiply3x3(trainMat, leftEntryPos);
		leftEntryPos += train->GetPosition();
		leftDist = leftEntryPos - GetPosition();
		distLeftEntry = leftDist.Magnitude();
	} else
		distLeftEntry = 999.0f;
	if (train->GetPassenger(3) == NULL) {
		midEntryPos = trainModel->m_positions[3] - enterStepOffset;
		midEntryPos = Multiply3x3(trainMat, midEntryPos);
		midEntryPos += train->GetPosition();
		midDist = midEntryPos - GetPosition();
		distMidEntry = midDist.Magnitude();
	} else
		distMidEntry = 999.0f;
	if (train->GetPassenger(4) == NULL) {
		rightEntryPos = trainModel->m_positions[4] - enterStepOffset;
		rightEntryPos = Multiply3x3(trainMat, rightEntryPos);
		rightEntryPos += train->GetPosition();
		rightDist = rightEntryPos - GetPosition();
		distRightEntry = rightDist.Magnitude();
	} else
		distRightEntry = 999.0f;
	if (distLeftEntry < distMidEntry) {
		if (distLeftEntry < distRightEntry) {
			m_vehDoor = 2;
			nearestPos = leftEntryPos;
		} else {
			m_vehDoor = 4;
			nearestPos = rightEntryPos;
		}
	} else {
		if (distMidEntry < distRightEntry) {
			m_vehDoor = 3;
			nearestPos = midEntryPos;
		} else {
			m_vehDoor = 4;
			nearestPos = rightEntryPos;
		}
	}
	enterPos = nearestPos;
	return 1;
}

void
CPed::RegisterThreatWithGangPeds(CEntity *attacker)
{
	CPed *attackerPed = NULL;
	int i;
	if (CharCreatedBy == MISSION_CHAR && bIsPlayerFriend &&
		(attacker == FindPlayerPed() || attacker == FindPlayerVehicle()))
		return;
	if (attacker && m_leader == attacker)
		return;
	if (IsInPlayersGang() && attacker == FindPlayerPed())
		return;
	if (attacker && GetObjective() != OBJECTIVE_KILL_CHAR_ON_FOOT && GetObjective() != OBJECTIVE_KILL_CHAR_ANY_MEANS) {
		if (attacker->GetType() == ENTITY_TYPE_PED)
			attackerPed = (CPed *)attacker;
		else {
			if (attacker->GetType() != ENTITY_TYPE_VEHICLE)
				return;
			if (((CVehicle *)attacker)->pDriver == nil)
				return;
			attackerPed = ((CVehicle *)attacker)->pDriver;
		}
		if (attackerPed && (attackerPed->IsPlayer() || attackerPed->IsGangMember())) {
			m_fearFlags |= CPedType::GetFlag(attackerPed->m_nPedType);
			for (i = 0; i < m_numNearPeds; i++) {
				if (m_nearPeds[i]->IsPointerValid()) {
					CPed *nearPed = m_nearPeds[i];
					if (nearPed->CharCreatedBy == RANDOM_CHAR && nearPed != this && nearPed->m_nPedType == m_nPedType)
						nearPed->m_fearFlags |= CPedType::GetFlag(attackerPed->m_nPedType);
				}
			}
		}
	}
	if (attackerPed && attackerPed->IsPlayer() &&
		(attackerPed->GetPedState() == PED_CARJACK || attackerPed->InVehicle())) {
		if (attackerPed->m_pMyVehicle && attackerPed->m_pMyVehicle->GetModelIndex() == -957)
			return;
		int16 lastVehicle;
		CEntity *vehicles[8];
		CWorld::FindObjectsInRange(
			CVector(GetPosition()), 30.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
		if (lastVehicle > 8)
			lastVehicle = 8;
		for (i = 0; i < lastVehicle; i++) {
			CVehicle *nearVeh = (CVehicle *)vehicles[i];
			if (nearVeh->VehicleCreatedBy != MISSION_VEHICLE) {
				CPed *driver = nearVeh->pDriver;
				if (driver && driver != this && driver->m_nPedType == m_nPedType &&
					driver->CharCreatedBy == RANDOM_CHAR && nearVeh->IsVehicleNormal() &&
					nearVeh->m_vehType == VEHICLE_TYPE_CAR) {
					nearVeh->GetAutoPilot()->m_nCruiseSpeed =
						nearVeh->pHandling->Transmission.fMaxCruiseVelocity * 48.0f;
					nearVeh->GetAutoPilot()->m_nCarMission = MISSION_RAMPLAYER_FARAWAY;
					nearVeh->SetStatus(STATUS_PHYSICS);
					nearVeh->GetAutoPilot()->m_nTempAction = TEMPACT_NONE;
					nearVeh->GetAutoPilot()->m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
				}
			}
		}
	}
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline CVector
GetNodeOffset(const CVector &point, const CVector &origin)
{
	return point - origin;
}

bool
CPed::FindBestCoordsFromNodes(CVector unused, CVector *bestCoords)
{
	CVector2D posDiff, farDist, seekPosDist, nodeDist, closestDist, closeDist;
	if (HasNextPathNode() || !bUsePedNodeSeek)
		return false;
	bool skateable = ((CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_pedStatType == PEDSTAT_SKATER;
	int closestNodeId =
		gpThePaths->FindNodeClosestToCoors(GetPosition(), PATH_PED, 999999.9f, false, false, false, false, skateable);
	CVector seekObjPos;
	seekObjPos.x = GetSeekPos().x;
	seekObjPos.y = GetSeekPos().y;
	seekObjPos.z = GetSeekPos().z + 1.0f;
	if (CWorld::GetIsLineOfSightClear(GetPosition(), seekObjPos, true, false, false, true, false, false, false))
		return false;
	CPathNode *closestNode = &gpThePaths->m_pathNodes[closestNodeId];
	ClearNextPathNode();
	seekPosDist = CVector2D(GetSeekPos() - GetPosition());
	farDist = seekPosDist;
	closestDist = CVector2D(GetNodeOffset(closestNode->GetPosition(), GetPosition()));
	closeDist = CVector2D(GetSeekPos() - closestNode->GetPosition());
	int i, j, k, l;
	for (i = 0; i < closestNode->numLinks; i++) {
		CPathNode *node1 = &gpThePaths->m_pathNodes[gpThePaths->ConnectedNode(closestNode->firstLink + i)];
		if (node1 == NULL)
			continue;
		posDiff = CVector2D(GetSeekPos() - node1->GetPosition());
		if (posDiff.MagnitudeSqr() < farDist.MagnitudeSqr()) {
			nodeDist = CVector2D(GetNodeOffset(node1->GetPosition(), GetPosition()));
			if (posDiff.MagnitudeSqr() < closeDist.MagnitudeSqr()) {
				SetNextPathNode(node1);
				farDist = posDiff;
				closestDist = CVector2D(GetNodeOffset(node1->GetPosition(), GetPosition()));
			} else {
				SetNextPathNode(closestNode);
				closeDist = posDiff;
			}
		}
		for (j = 0; j < node1->numLinks; j++) {
			CPathNode *node2 = &gpThePaths->m_pathNodes[gpThePaths->ConnectedNode(node1->firstLink + j)];
			if (node2 == NULL || node2 == closestNode)
				continue;
			posDiff = CVector2D(GetSeekPos() - node2->GetPosition());
			if (posDiff.MagnitudeSqr() < farDist.MagnitudeSqr()) {
				nodeDist = CVector2D(GetNodeOffset(node2->GetPosition(), GetPosition()));
				if (posDiff.MagnitudeSqr() < closeDist.MagnitudeSqr()) {
					SetNextPathNode(node1);
					farDist = posDiff;
					closestDist = CVector2D(GetNodeOffset(node2->GetPosition(), GetPosition()));
				} else {
					SetNextPathNode(closestNode);
					closeDist = posDiff;
				}
			}
			for (k = 0; k < node2->numLinks; k++) {
				CPathNode *node3 = &gpThePaths->m_pathNodes[gpThePaths->ConnectedNode(node2->firstLink + k)];
				if (node3 == NULL || node3 == node1)
					continue;
				posDiff = CVector2D(GetSeekPos() - node3->GetPosition());
				if (posDiff.MagnitudeSqr() < farDist.MagnitudeSqr()) {
					nodeDist = CVector2D(GetNodeOffset(node3->GetPosition(), GetPosition()));
					if (posDiff.MagnitudeSqr() < closeDist.MagnitudeSqr()) {
						SetNextPathNode(node1);
						farDist = posDiff;
						closestDist = CVector2D(GetNodeOffset(node2->GetPosition(), GetPosition()));
					} else {
						SetNextPathNode(closestNode);
						closeDist = posDiff;
					}
				}
				for (l = 0; l < node3->numLinks; l++) {
					CPathNode *node4 = &gpThePaths->m_pathNodes[gpThePaths->ConnectedNode(node3->firstLink + l)];
					if (node4 == NULL || node4 == node2)
						continue;
					posDiff = CVector2D(GetSeekPos() - node4->GetPosition());
					if (posDiff.MagnitudeSqr() < farDist.MagnitudeSqr()) {
						nodeDist = CVector2D(GetNodeOffset(node4->GetPosition(), GetPosition()));
						if (posDiff.MagnitudeSqr() < closeDist.MagnitudeSqr()) {
							SetNextPathNode(node1);
							farDist = posDiff;
							closestDist = CVector2D(GetNodeOffset(node3->GetPosition(), GetPosition()));
						} else {
							SetNextPathNode(closestNode);
							closeDist = posDiff;
						}
					}
				}
			}
		}
	}
	if (HasNextPathNode()) {
		CVector2D dist;
		//! @bug the position itself, not the distance to it
		GetNextPathNodePos(dist);
		if (dist.MagnitudeSqr() < seekPosDist.MagnitudeSqr()) {
			GetNextPathNodePos(*bestCoords);
			return true;
		}
		ClearNextPathNode();
	}
	return false;
}

bool
CPed::DuckAndCover()
{
	if (m_pedInObjective && CTimer::GetTimeInMilliseconds() > m_duckAndCoverTimer) {
		if (!bKindaStayInSamePlace) {
			CVector dist, wheelsMid, duckPos;
			CEntity *vehicles[8];
			int16 i;
			int16 lastVehicle = 0;
			bool justDucked = false;
			float maxDist = 225.0f;
			CVehicle *foundVeh = NULL;
			if (bIsDucking)
				ClearDuck(true);
			bCrouchWhenShooting = false;
			bool duckingWithoutVeh = false;
			if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer) {
				for (i = 0; i < 6; i++) {
					if (((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].ped != this)
						continue;
					duckingWithoutVeh = true;
					if (GetSeekPos() != ((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].pos) {
						SetSeek(((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].pos, 1.0f);
						if (((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].unk_0)
							bCrouchWhenShooting = CGeneral::GetRandomNumberInRange(0, 100) < 15;
						else
							bCrouchWhenShooting = false;
						m_attackTimer = CTimer::GetTimeInMilliseconds() + 1000;
						bDuckAndCover = true;
						duckingWithoutVeh = true;
					}
					break;
				}
				if (!duckingWithoutVeh) {
					for (i = 0; i < 6; i++) {
						if (((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].ped == NULL &&
							((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].pos.x != 0.0f) {
							((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].ped = this;
							if (((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].unk_0)
								bCrouchWhenShooting = CGeneral::GetRandomNumberInRange(0, 100) < 25;
							else
								bCrouchWhenShooting = false;
							SetSeek(((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].pos, 1.0f);
							SetHeadingRate(15.0f);
							ClearPointGunAt();
							bIsRunning = true;
							bDuckAndCover = true;
							m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 500;
							justDucked = true;
							duckingWithoutVeh = true;
							break;
						}
					}
				}
				if (!duckingWithoutVeh)
					CWorld::FindObjectsInRange(CVector(GetPosition()), 15.0f, true, &lastVehicle, 6, vehicles, false,
						true, false, false, false);
				for (i = 0; i < lastVehicle; i++) {
					CVehicle *veh = (CVehicle *)vehicles[i];
					if (veh->m_vehType == VEHICLE_TYPE_CAR && veh->m_vecMoveSpeed.Magnitude() <= 0.02f &&
						!veh->bIsBus && !veh->bIsVan && !veh->bIsBig && veh->m_numPedsUseItAsCover < 3) {
						dist = GetPosition() - veh->GetPosition();
						if (dist.MagnitudeSqr() < maxDist) {
							maxDist = dist.MagnitudeSqr();
							foundVeh = veh;
						}
					}
				}
				if (foundVeh) {
					CVector rfWheelPos, lfWheelPos, rightSide, leftSide, duckAtRightSide, duckAtLeftSide,
						distWithPedRightSide, distWithPedLeftSide;
					foundVeh->GetComponentWorldPosition(CAR_WHEEL_RF, rfWheelPos);
					foundVeh->GetComponentWorldPosition(CAR_WHEEL_LF, lfWheelPos);
					wheelsMid = (rfWheelPos + lfWheelPos) * 0.5f; // not used
					if (foundVeh->m_numPedsUseItAsCover == 1) {
						rightSide = CVector(1.5f, 0.5f, 0.0f);
						leftSide = CVector(-1.5f, 0.5f, 0.0f);
					} else if (foundVeh->m_numPedsUseItAsCover == 2) {
						rightSide = CVector(1.5f, -0.5f, 0.0f);
						leftSide = CVector(-1.5f, -0.5f, 0.0f);
					} else {
						rightSide = CVector(1.5f, 0.0f, 0.0f);
						leftSide = CVector(-1.5f, 0.0f, 0.0f);
					}
					CMatrix vehMatrix(foundVeh->GetMatrix());
					duckAtRightSide = Multiply3x3(vehMatrix, rightSide) + foundVeh->GetPosition();
					duckAtLeftSide = Multiply3x3(vehMatrix, leftSide) + foundVeh->GetPosition();
					distWithPedRightSide = m_pedInObjective->GetPosition() - duckAtRightSide;
					distWithPedLeftSide = m_pedInObjective->GetPosition() - duckAtLeftSide;
					if (distWithPedLeftSide.MagnitudeSqr() < distWithPedRightSide.MagnitudeSqr())
						duckPos = duckAtRightSide;
					else
						duckPos = duckAtLeftSide;
					if (CWorld::TestSphereAgainstWorld(duckPos, 0.5f, NULL, true, true, true, false, false, false)) {
						SetSeek(duckPos, 1.0f);
						SetHeadingRate(15.0f);
						bIsRunning = true;
						bDuckAndCover = true;
						justDucked = true;
						m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 500;
						if (foundVeh->bIsLawEnforcer) {
							SetCarInObjective(foundVeh);
						}
						SetSeekTarget(foundVeh);
						ClearPointGunAt();
					} else {
						m_duckAndCoverTimer =
							CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(10000, 15000);
						bDuckAndCover = false;
					}
				} else if (!duckingWithoutVeh)
					bDuckAndCover = false;
			}
			if (!justDucked && !bDuckAndCover)
				return false;
			if (Seek()) {
				bKindaStayInSamePlace = true;
				bDuckAndCover = false;
				SetSeekPos(CVector(0.0f, 0.0f, 0.0f));
				if (GetSeekTarget() && GetSeekTarget()->GetType() == ENTITY_TYPE_VEHICLE)
					((CVehicle *)GetSeekTarget())->m_numPedsUseItAsCover++;
				SetIdle();
				SetMoveState(PEDMOVE_STILL);
				SetMoveAnim();
				if (m_pLookTarget == NULL || m_pLookTarget != m_pedInObjective) {
					m_pLookTarget = m_pedInObjective;
					if (m_pLookTarget)
						m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
				}
				m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(3000, 6000);
				bCrouchWhenShooting = true;
				SetDuck(CGeneral::GetRandomNumberInRange(2000, 5000), true);
				return false;
			}
			if (GetMoveState() == PEDMOVE_STILL) {
				bDuckAndCover = false;
				return false;
			}
			return true;
		} else {
			if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer) {
				if (bIsDucking)
					ClearDuck(true);
				bCrouchWhenShooting = false;
				bDuckAndCover = false;
				m_headingRate = 10.0f;
				m_duckAndCoverTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(9000, 13000);
				if (GetSeekTarget() && GetSeekTarget()->GetType() == ENTITY_TYPE_VEHICLE)
					((CVehicle *)GetSeekTarget())->m_numPedsUseItAsCover--;
			} else {
				if (m_pLookTarget == NULL || m_pLookTarget != m_pedInObjective) {
					m_pLookTarget = m_pedInObjective;
					m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
				}
				if (!bIsAimingGun)
					SetAimFlag(m_pedInObjective);
			}
		}
	}
	return false;
}

CVector
CPed::GetPositionToOpenCarDoor(CVehicle *veh, uint32 component, float seatPosMult, CPed *ped)
{
	CVector result;
	CVector vehPos;
	CMatrix vehMat(veh->GetMatrix());
	if (veh->IsBikeType()) {
		CBike *bike = (CBike *)veh;
		CVector doorPos;
		CVector vehDoorOffset;
		CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
		doorPos = vehModel->GetFrontSeatPosn();
		if (ped)
			ped->AdjustFrontSeatPosition(doorPos);
		if (component == CAR_WINDSCREEN) {
			vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_BIKE_HARLEY, ANIM_BIKE_KICK);
			result = doorPos + vehDoorOffset;
			result = bike->GetMatrix() * result;
		} else {
			AssocGroupId group = veh->GetAnimGroupId();
			if (group == ASSOCGRP_BIKE_HARLEY && ped && ped->GetVehicleAnim() &&
				ped->GetVehicleAnim()->animId == ANIM_BIKE_GETOFF_LHS)
				vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_BIKE_HARLEY, ANIM_BIKE_GETOFF_RHS);
			else
				vehDoorOffset = *PedAnimInfo->GetOffset(group, veh->GetJumpOnAnim(true));
			vehDoorOffset.x += seatPosMult * veh->pHandling->fSeatOffsetDistance;
			if (component == CAR_DOOR_LR || component == CAR_DOOR_RR)
				doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			if (component == CAR_DOOR_LF || component == CAR_DOOR_LR)
				vehDoorOffset.x = -vehDoorOffset.x;
			bike->GetCorrectedWorldDoorPosition(result, vehDoorOffset, doorPos);
		}
	} else {
		result = GetLocalPositionToOpenCarDoor(veh, component, seatPosMult, ped, 0);
		result = Multiply3x3(vehMat, result);
		vehPos = veh->GetPosition();
		result += vehPos;
	}
	return result;
}

CVector
CPed::GetLocalPositionToOpenCarDoor(CVehicle *veh, uint32 component, float seatPosMult, CPed *ped, uint32 local)
{
	CVector result;
	CVector doorPos;
	CVector vehDoorOffset;
	CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
	if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
		CBike *bike = (CBike *)veh;
		doorPos = vehModel->GetFrontSeatPosn();
		if (ped)
			ped->AdjustFrontSeatPosition(doorPos);
		if (component == CAR_WINDSCREEN) {
			vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_BIKE_HARLEY, ANIM_BIKE_KICK);
			result = doorPos + vehDoorOffset;
			if (!local)
				result = bike->GetMatrix() * result;
		} else {
			//! @bug vehDoorOffset is read without a value
			PedAnimInfo->GetOffset(veh->GetAnimGroupId(), veh->GetJumpOnAnim(true));
			vehDoorOffset.x += seatPosMult * veh->pHandling->fSeatOffsetDistance;
			if (component == CAR_DOOR_LR || component == CAR_DOOR_RR)
				doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			if (component == CAR_DOOR_LF || component == CAR_DOOR_LR)
				vehDoorOffset.x = -vehDoorOffset.x;
			result = doorPos + vehDoorOffset;
			if (!local)
				result = bike->GetMatrix() * result;
		}
	} else {
		float seatOffset;
		if (veh->bIsVan && (component == CAR_DOOR_LR || component == CAR_DOOR_RR)) {
			seatOffset = 0.0f;
			vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_VAN, ANIM_STD_VAN_GET_IN_REAR_LHS);
		} else {
			seatOffset = veh->pHandling->fSeatOffsetDistance * seatPosMult;
			if (veh->bLowVehicle)
				vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS);
			else if (veh->UsesGetInAnim78())
				vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_78);
			else
				vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
		}
		switch (component) {
		case CAR_DOOR_LF:
			doorPos = vehModel->GetFrontSeatPosn();
			doorPos.x = -(doorPos.x + seatOffset);
			break;
		case CAR_DOOR_RF:
			doorPos = vehModel->GetFrontSeatPosn();
			doorPos.x += seatOffset;
			vehDoorOffset.x = -vehDoorOffset.x;
			break;
		case CAR_DOOR_LR:
			doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			doorPos.x = -(doorPos.x + seatOffset);
			break;
		case CAR_DOOR_RR:
			doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			doorPos.x += seatOffset;
			vehDoorOffset.x = -vehDoorOffset.x;
			break;
		default:
			doorPos = vehModel->GetFrontSeatPosn();
			vehDoorOffset = CVector(0.0f, 0.0f, 0.0f);
			break;
		}
		result = doorPos - vehDoorOffset;
	}
	return result;
}

void
CPed::SetDuck(int32 time, bool force)
{
	CAnimBlendAssociation *animAssoc;
	if (time == -1) {
		animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_DUCK_DOWN);
		if (!animAssoc || animAssoc->blendDelta < 0.0f) {
			animAssoc = BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_DUCK_WEAPON, 4.0f);
			animAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
			m_duckTimer = time;
			bIsDucking = true;
		}
	} else if (!bIsDucking) {
		if (CTimer::GetTimeInMilliseconds() > m_duckTimer || force) {
			if (bCrouchWhenShooting) {
				animAssoc = BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_DUCK_WEAPON, 4.0f);
				animAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
				bIsDucking = true;
				m_duckTimer = CTimer::GetTimeInMilliseconds() + time;
			} else {
				animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_DUCK_DOWN);
				if (!animAssoc || animAssoc->blendDelta < 0.0f) {
					BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_DUCK_DOWN, 4.0f);
					bIsDucking = true;
					m_duckTimer = CTimer::GetTimeInMilliseconds() + time;
				}
			}
		}
	} else if (force && CTimer::GetTimeInMilliseconds() + time > m_duckTimer) {
		m_duckTimer = CTimer::GetTimeInMilliseconds() + time;
	}
}

void
CPed::Duck()
{
	if (m_duckTimer != -1 && CTimer::GetTimeInMilliseconds() > m_duckTimer) {
		ClearDuck(false);
		return;
	}
	if (bIsDucking && bCrouchWhenShooting) {
		CWeaponInfo *weapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
		CAnimBlendAssociation *crouchAnim = GetAnimAssociation(GetClump(), ANIM_STD_DUCK_WEAPON);
		if (crouchAnim)
			return;
		if (GetCrouchFireAnim(weapon)) {
			AnimationId anim = GetCrouchFireAnim(weapon);
			crouchAnim = GetAnimAssociation(GetClump(), anim);
		}
		if (crouchAnim)
			return;
		if (GetCrouchReloadAnim(weapon)) {
			AnimationId anim = GetCrouchReloadAnim(weapon);
			crouchAnim = GetAnimAssociation(GetClump(), anim);
		}
		if (crouchAnim)
			return;
		bIsDucking = false;
	}
}

void
CPed::ClearDuck(bool clearTimer)
{
	CAnimBlendAssociation *animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_DUCK_DOWN);
	if (!animAssoc) {
		animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_DUCK_LOW);
	}
	if (!animAssoc) {
		animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_DUCK_WEAPON);
	}
	if (animAssoc) {
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		animAssoc->blendDelta = -4.0f;
	}
	bIsDucking = false;
	if (clearTimer) {
		m_duckTimer = 0;
	}
}

void
CPed::InformMyGangOfAttack(CEntity *attacker)
{
	CPed *attackerPed;

	if (GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT || GetObjective() == OBJECTIVE_KILL_CHAR_ANY_MEANS)
		return;
	if (attacker->GetType() == ENTITY_TYPE_PED)
		attackerPed = (CPed *)attacker;
	else {
		if (attacker->GetType() != ENTITY_TYPE_VEHICLE)
			return;
		if (((CVehicle *)attacker)->pDriver == nil)
			return;
		attackerPed = ((CVehicle *)attacker)->pDriver;
	}
	if (attackerPed->m_nPedType == PEDTYPE_COP)
		return;
	for (int i = 0; i < m_numNearPeds; i++) {
		if (m_nearPeds[i] != this && m_nearPeds[i]->m_leader && m_nearPeds[i]->m_leader == this &&
			m_nearPeds[i]->m_pedStats->m_fear < m_nearPeds[i]->m_pedStats->m_temper) {
			m_nearPeds[i]->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, attackerPed);
			m_nearPeds[i]->SetObjectiveTimer(30000);
		}
	}
}

void
CPed::PedAnimDoorCloseRollingCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CAutomobile *veh = (CAutomobile *)ped->m_pMyVehicle;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	if (!veh)
		return;
	if (!veh->HasNoDoors()) {
		if (veh->bLowVehicle)
			veh->ProcessOpenDoor(CAR_DOOR_LF, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS, 1.0f);
		else
			veh->ProcessOpenDoor(CAR_DOOR_LF, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS, 1.0f);
	}
	veh->m_nGettingOutFlags &= ~CAR_DOOR_FLAG_LF;
	if (veh->Damage.GetDoorStatus(DOOR_FRONT_LEFT) == DOOR_STATUS_SWINGING)
		veh->SetDoorSwinging(DOOR_FRONT_LEFT);
}

void
CPed::SetSeekBoatPosition(CVehicle *boat)
{
	if (!IsPedInControl() || GetPedState() == PED_SEEK_IN_BOAT || boat->pDriver)
		return;
	SetStoredState();
	SetCarInObjective(boat);
	if (boat && boat->GetModelIndex() == MI_TROPIC)
		SetDistanceToCountSeekDone(
			m_pCurrentPhysSurface && m_pCurrentPhysSurface->GetModelIndex() == MI_TROPIC ? 7.0f : 3.0f);
	else
		SetDistanceToCountSeekDone(0.5f);
	SetPedState(PED_SEEK_IN_BOAT);
}

void
CPed::SeekBoatPosition()
{
	CVehicle *boat = m_carInObjective;
	if (boat == NULL || boat->pDriver || !boat->CanPedOpenLocks(this)) {
		RestorePreviousState();
		return;
	}
	CVehicleModelInfo *boatModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(boat->GetModelIndex());
	CVector enterOffset;
	CVector pos = GetPosition(); // not used
	enterOffset = boatModel->GetFrontSeatPosn();
	enterOffset.x = 0.0f;
	CMatrix boatMat(boat->GetMatrix());
	enterOffset = Multiply3x3(boatMat, enterOffset);
	enterOffset += boat->GetPosition();
	SetMoveState(PEDMOVE_WALK);
	SetSeekPos(enterOffset);
	if (Seek()) {
		SetEnterCar(boat, m_vehDoor);
	}
}

bool
CPed::IsRoomToBeCarJacked(CVehicle *veh)
{
	CVector offset;
	if (veh->m_vehType == VEHICLE_TYPE_BIKE || veh->m_vehType == VEHICLE_TYPE_BICYCLE)
		offset = *PedAnimInfo->GetOffset(ASSOCGRP_BIKE_STANDARD, veh->GetJumpOnAnim(true));
	else if (veh->bLowVehicle || m_nPedType == PEDTYPE_COP)
		offset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LHS);
	else
		offset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_QUICKJACKED);
	offset.z = 0.0f;
	if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, &offset))
		return true;
	return false;
}

void
CPed::AddInCarAnims(CVehicle *car, bool isDriver)
{
	HoldPosition();
	if (car->m_vehType != VEHICLE_TYPE_BOAT) {
		if (isDriver) {
			if (car->IsBikeType()) {
				AssocGroupId group = car->GetAnimGroupId();
				SetVehicleAnim(BlendAnimation(GetClump(), group, ANIM_BIKE_RIDE, 100.0f));
			} else if (car->bLowVehicle)
				SetVehicleAnim(BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT_LO, 100.0f));
			else
				SetVehicleAnim(BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT, 100.0f));
		} else {
			if (car->m_vehType == VEHICLE_TYPE_JETSKI) {
				AssocGroupId group = car->GetAnimGroupId();
				SetVehicleAnim(BlendAnimation(GetClump(), group, ANIM_BIKE_RIDE_P, 100.0f));
			} else if (car->m_vehType == VEHICLE_TYPE_BIKE || car->m_vehType == VEHICLE_TYPE_BICYCLE) {
				AssocGroupId group = car->GetAnimGroupId();
				SetVehicleAnim(BlendAnimation(GetClump(), group, ANIM_BIKE_RIDE_P, 100.0f));
			} else if (car->m_vehType == VEHICLE_TYPE_QUAD) {
				AssocGroupId group = car->GetAnimGroupId();
				SetVehicleAnim(BlendAnimation(GetClump(), group, ANIM_BIKE_RIDE_P, 100.0f));
			} else if (car->bLowVehicle)
				SetVehicleAnim(BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT_P_LO, 100.0f));
			else
				SetVehicleAnim(BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT_P, 100.0f));
		}
	} else {
		if (car->pHandling->ModelFlags & 0x400)
			SetVehicleAnim(BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT, 100.0f));
		else
			SetVehicleAnim(BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_BOAT_DRIVE, 100.0f));
	}
	StopNonPartialAnims();
}

void
CPed::RemoveDrivebyAnims()
{
	AnimationId left = ANIM_STD_CAR_DRIVEBY_LEFT, right = ANIM_STD_CAR_DRIVEBY_RIGHT;
	if (m_pMyVehicle->pHandling->ModelFlags & HANDLING_IS_BIKE) {
		left = ANIM_BIKE_DRIVEBY_LHS;
		right = ANIM_BIKE_DRIVEBY_RHS;
	} else if (m_pMyVehicle->bLowVehicle) {
		left = ANIM_STD_CAR_DRIVEBY_LEFT_LO;
		right = ANIM_STD_CAR_DRIVEBY_RIGHT_LO;
	}
	CAnimBlendAssociation *assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, left);
	if (assoc)
		assoc->blendDelta = -1000.0f;
	assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, right);
	if (assoc)
		assoc->blendDelta = -1000.0f;
	assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_BIKE_DRIVEBY_FORWARD);
	if (assoc)
		assoc->blendDelta = -1000.0f;
}

void
CPed::RemoveInCarAnims(bool unk)
{
	CAnimBlendAssociation *assoc;
	for (assoc = RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_DRIVING); assoc;
		assoc = RslAnimBlendGetNextAssociation(assoc, ASSOC_DRIVING)) {
		assoc->flags |= ASSOC_DELETEFADEDOUT;
		assoc->blendDelta = -1000.0f;
	}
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

int32
CPed::KillCharOnFootArmed(CVector &ourPos, CVector &targetPos, CVector &distWithTarget)
{
	bool killPlayerInNoPoliceZone = false;
	if (GetPedInObjective()->IsPlayer())
		killPlayerInNoPoliceZone = CCullZones::NoPolice() != 0;
	if (bNotAllowedToDuck && !killPlayerInNoPoliceZone) {
		if (!GetPedInObjective()->IsPlayer())
			bNotAllowedToDuck = false;
		else {
			((CPlayerPed *)GetPedInObjective())->FindNewAttackPoints();
			if (!GetPedInObjective()->InVehicle() && !unk_199bb8() &&
				!GetPedInObjective()->GetWeapon()->IsTypeMelee()) {
				if (DuckAndCover())
					return CANT_ATTACK;
			} else {
				bNotAllowedToDuck = false;
				bCrouchWhenShooting = false;
			}
		}
	} else
		unk_1009f8(false);

	if (m_leaveCarTimer > CTimer::GetTimeInMilliseconds() && !bKindaStayInSamePlace) {
		SetMoveState(PEDMOVE_STILL);
		return CANT_ATTACK;
	}
	if (GetPedInObjective()->IsPlayer()) {
		CPlayerPed *player = FindPlayerPed();
		if ((m_nPedType == PEDTYPE_COP && player->m_Wanted.m_bIgnoredByCops) || player->m_Wanted.m_bIgnoredByEveryone ||
			GetPedInObjective()->GetPedState() == PED_ARRESTED) {
			if (GetPedState() != PED_ARREST_PLAYER)
				SetIdle();
			return CANT_ATTACK;
		}
	}
	if (GetPedInObjective()->IsPlayer() && m_nPedType != PEDTYPE_COP && CharCreatedBy != MISSION_CHAR &&
		FindPlayerPed()->m_Wanted.m_CurrentCops != 0 && !bAttacksPlayerNearCops) {
		SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
		return CANT_ATTACK;
	}
	if (GetPedInObjective()->m_fHealth <= 0.0f) {
		bObjectiveCompleted = true;
		SetScriptObjectiveCompleted(true);
		return CANT_ATTACK;
	}
	float distWithTargetSc = distWithTarget.Magnitude();
	CWeaponInfo *wepInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	float wepRange = wepInfo->m_fRange;
	float wepRangeAdjusted;
	if (m_attachedTo)
		wepRangeAdjusted = wepRange;
	else
		wepRangeAdjusted = wepRange / 3.0f;
	if (!GetPedInObjective()->InVehicle() || GetPedInObjective()->GetPedState() == PED_DRAG_FROM_CAR) {
		if (GetMoveState() == PEDMOVE_STILL && IsPedInControl()) {
			SetLookFlag(GetPedInObjective(), false, false);
			TurnBody();
		}
		if (m_nPedType == PEDTYPE_COP && GetPedInObjective()->IsPlayer()) {
			float maxArrestDist = 2.0f;
			if (((CCopPed *)this)->m_bDragsPlayerFromCar) {
				if (GetPedInObjective()->GetPedState() == PED_FALL)
					maxArrestDist = 3.5f;
				else if (GetPedInObjective()->GetPedState() != PED_DRAG_FROM_CAR)
					((CCopPed *)this)->m_bDragsPlayerFromCar = false;
			}
			if (GetPedState() == PED_FIGHT)
				maxArrestDist = 5.0f;
			if (distWithTargetSc < maxArrestDist) {
				if (GetPedInObjective()->m_getUpTimer > CTimer::GetTimeInMilliseconds() ||
					GetPedInObjective()->GetPedState() == PED_DRAG_FROM_CAR) {
					((CCopPed *)this)->SetArrestPlayer(GetPedInObjective());
					return WATCH_UNTIL_HE_DISAPPEARS;
				}
			}
		}
		if (distWithTargetSc > 0.1f) {
			CVector dir = 1.0f / distWithTargetSc * distWithTarget;
			float dot = DotProduct(dir, GetForward());
			if (dot > 0.1f)
				Acos(dot); // not used
		}
		if (m_shotTime != 0 && m_ceaseAttackTimer != 0) {
			if (CTimer::GetTimeInMilliseconds() > m_shotTime + m_ceaseAttackTimer) {
				ClearLookFlag();
				bObjectiveCompleted = true;
				m_shotTime = 0;
				return CANT_ATTACK;
			}
		}
		if (!bKindaStayInSamePlace && !bStopAndShoot && GetPedState() != PED_ATTACK && !bDuckAndCover &&
			!killPlayerInNoPoliceZone) {
			if (distWithTargetSc > wepRange || GetPedInObjective()->m_getUpTimer > CTimer::GetTimeInMilliseconds() ||
				GetPedInObjective()->GetPedState() == PED_ARRESTED ||
				// the last one is never true
				((GetPedInObjective()->GetPedState() == PED_ENTER_CAR ||
					 GetPedInObjective()->GetPedState() == PED_CARJACK) &&
					distWithTargetSc < 3.0f) ||
				CGeneral::GetRandomNumber() < 0u) {
				if (GetPedInObjective()->GetPedState() == PED_ENTER_CAR ||
					GetPedInObjective()->GetPedState() == PED_CARJACK)
					wepRangeAdjusted = 2.0f;
				if (bUsePedNodeSeek) {
					CVector bestCoords(0.0f, 0.0f, 0.0f);
					SetSeekPos(GetPedInObjective()->GetPosition());
					if (!HasNextPathNode())
						FindBestCoordsFromNodes(GetSeekPos(), &bestCoords);
					if (HasNextPathNode())
						SetSeekPos(GetNextPathNodeOffsetPos());
					SetSeek(GetSeekPos(), m_distanceToCountSeekDone);
				} else
					SetSeek(GetPedInObjective(), wepRangeAdjusted);
				if (GetPedInObjective()->m_pCurrentPhysSurface && distWithTargetSc < 5.0f) {
					bStopAndShoot = true;
					b158_8 = true;
					SetMoveState(PEDMOVE_STILL);
				} else if (b158_8) {
					bStopAndShoot = false;
					b158_8 = false;
				}
				return ATTACK_IN_PROGRESS;
			}
		}
		bool stepsBack = GetPedState() == PED_UNK_39;
		if (m_attackTimer < CTimer::GetTimeInMilliseconds() && distWithTargetSc < wepRange &&
			GetPedInObjective()->GetPedState() != PED_GETUP &&
			GetPedInObjective()->GetPedState() != PED_DRAG_FROM_CAR) {
			if (bIsDucking && !bCrouchWhenShooting) {
				ClearDuck(false);
				return CANT_ATTACK;
			}
			bObstacleShowedUpDuringKillObjective = false;
			SetAttack(GetPedInObjective());
			SetWeaponLockOnTarget(GetPedInObjective());
			if (stepsBack) {
				SetShootTimer(CGeneral::GetRandomNumberInRange(500, 700));
				SetAttackTimer(CGeneral::GetRandomNumberInRange(1500, 3000));
			} else {
				SetShootTimer(CGeneral::GetRandomNumberInRange(600, 1500));
				if (distWithTargetSc > wepRangeAdjusted)
					SetAttackTimer(CGeneral::GetRandomNumberInRange(1500, 3000));
				else
					SetAttackTimer(CGeneral::GetRandomNumberInRange(100, 500));
			}
		} else {
			if (GetPedInObjective()->m_pCurrentPhysSurface == NULL && b158_8) {
				bStopAndShoot = false;
				b158_8 = false;
			}
			if (GetPedState() != PED_ATTACK && GetPedState() != PED_FIGHT) {
				if (bNotAllowedToDuck && bKindaStayInSamePlace) {
					if (!bIsDucking && bCrouchWhenShooting) {
						SetDuck(CGeneral::GetRandomNumberInRange(1000, 5000), false);
						return CANT_ATTACK;
					}
				}
				if (bObstacleShowedUpDuringKillObjective) {
					if (m_nPedType == PEDTYPE_COP) {
						if (GetWeapon()->m_eWeaponType > WEAPONTYPE_COLT45 ||
							(GetFleeFrom() && GetFleeFrom()->IsObject()))
							wepRangeAdjusted = 6.0f;
						else if (GetFleeFrom()) {
							wepRangeAdjusted = 4.0f;
							if (!GetFleeFrom()->IsVehicle())
								wepRangeAdjusted = 2.0f;
						} else
							wepRangeAdjusted = 2.0f;
					} else
						wepRangeAdjusted = 2.0f;
				}
				float factor;
				if (m_nPedType == PEDTYPE_COP)
					factor = 0.2f;
				else {
					if (GetWeapon()->m_eWeaponType > WEAPONTYPE_COLT45)
						wepRangeAdjusted = Max(wepRangeAdjusted, 6.0f);
					factor = 0.5f;
				}
				float minDist = wepRangeAdjusted * factor; // closer than this the ped steps back
				if (distWithTargetSc < minDist && CanStepBackFrom(GetPedInObjective()))
					SetStepBack(GetPedInObjective(), minDist * 1.5f);
				else if (distWithTargetSc > wepRangeAdjusted) {
					if (GetPedState() != PED_SEEK_ENTITY && GetPedState() != PED_SEEK_POS && !bStopAndShoot &&
						!killPlayerInNoPoliceZone && !bKindaStayInSamePlace) {
						Say(137);
						SetSeek(GetPedInObjective(), wepRangeAdjusted);
						bIsRunning = true;
						if (m_nPedType == PEDTYPE_COP && FindPlayerPed()->m_Wanted.m_CurrentCops > 1) {
							if (CGeneral::GetRandomNumber() & 1)
								Say(132);
							else
								Say(130);
						}
					}
				} else if (!bDuckAndCover) {
					SetMoveState(PEDMOVE_STILL);
					bIsPointingGunAt = true;
					if (GetPedState() != PED_AIM_GUN && !bDuckAndCover) {
						m_attackTimer = CTimer::GetTimeInMilliseconds();
						SetIdle();
					}
				}
			}
		}
		if (m_nPedStateTimer < CTimer::GetTimeInMilliseconds())
			m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(GetPedInObjective()->GetPosition().x,
				GetPedInObjective()->GetPosition().y, GetPosition().x, GetPosition().y);
	} else {
		if ((GetPedInObjective()->m_pMyVehicle->bIsInWater &&
				GetPedInObjective()->m_pMyVehicle->m_vehType != VEHICLE_TYPE_BOAT &&
				GetPedInObjective()->m_pMyVehicle->m_vehType != VEHICLE_TYPE_JETSKI &&
				GetPedInObjective()->m_pMyVehicle->GetModelIndex() != MI_170) ||
			GetPedInObjective()->m_pMyVehicle->GetStatus() == STATUS_PLAYER_DISABLED ||
			(GetPedInObjective()->IsPlayer() && CPad::GetPad(0)->ArePlayerControlsDisabled())) {
			SetIdle();
			return WATCH_UNTIL_HE_DISAPPEARS;
		}
		SetLookFlag(GetPedInObjective()->m_pMyVehicle, false, false);
		if (GetMoveState() == PEDMOVE_STILL && IsPedInControl())
			TurnBody();
		if (GetPedState() != PED_CARJACK && GetPedInObjective()->GetPedState() != PED_ARRESTED) {
			if (m_attackTimer < CTimer::GetTimeInMilliseconds() && distWithTargetSc < wepRange &&
				distWithTargetSc > 3.0f) {
				SetAttack(GetPedInObjective()->m_pMyVehicle);
				SetWeaponLockOnTarget(GetPedInObjective()->m_pMyVehicle);
				SetShootTimer(CGeneral::GetRandomNumberInRange(500, 2000));
				CVector2D dirVehGoing;
				dirVehGoing = CVector2D(GetPedInObjective()->m_pMyVehicle->m_vecMoveSpeed.x,
					GetPedInObjective()->m_pMyVehicle->m_vecMoveSpeed.y);
				if (dirVehGoing.Magnitude() > 0.2f) {
					CVector2D vehDist;
					vehDist = GetPosition() - GetPedInObjective()->m_pMyVehicle->GetPosition();
					vehDist.Normalise();
					dirVehGoing.Normalise();
					if (DotProduct2D(vehDist, dirVehGoing) > 0.8f) {
						SetAttackTimer(CGeneral::GetRandomNumberInRange(200, 500));
						SetMoveState(PEDMOVE_STILL);
					}
				} else if (distWithTargetSc > m_distanceToCountSeekDone)
					SetAttackTimer(CGeneral::GetRandomNumberInRange(2000, 5000));
				else {
					SetAttackTimer(CGeneral::GetRandomNumberInRange(200, 500));
					SetMoveState(PEDMOVE_STILL);
				}
			} else if (GetPedState() != PED_ATTACK && !bKindaStayInSamePlace && !killPlayerInNoPoliceZone) {
				if (GetPedInObjective()->m_pMyVehicle) {
					if (m_nPedType == PEDTYPE_COP || GetPedInObjective()->m_pMyVehicle->bIsBus) {
						if (CanReach(GetPedInObjective()))
							GoToNearestDoor(GetPedInObjective()->m_pMyVehicle);
					} else {
						CVector doorPos;
						m_vehDoor = 0;
						if (GetPedInObjective() == GetPedInObjective()->m_pMyVehicle->pDriver ||
							GetPedInObjective()->m_pMyVehicle->bIsBus)
							m_vehDoor = CAR_DOOR_LF;
						else if (IsPassengerNo(GetPedInObjective(), 0))
							m_vehDoor = CAR_DOOR_RF;
						else if (IsPassengerNo(GetPedInObjective(), 1))
							m_vehDoor = CAR_DOOR_LR;
						else if (IsPassengerNo(GetPedInObjective(), 2))
							m_vehDoor = CAR_DOOR_RR;
						// not used
						doorPos = GetPositionToOpenCarDoor(GetPedInObjective()->m_pMyVehicle, m_vehDoor, this);
						SetSeekCar(GetPedInObjective()->m_pMyVehicle, m_vehDoor);
						SetMoveState(PEDMOVE_RUN);
					}
				}
			}
		}
	}
	return ATTACK_IN_PROGRESS;
}

int32
CPed::KillCharOnFootMelee(CVector &ourPos, CVector &targetPos, CVector &distWithTarget)
{
	float playerDist = distWithTarget.Magnitude();
	CPlayerPed *victimPlayer = NULL;
	bool killPlayerInNoPoliceZone = false;
	if (GetPedInObjective()->IsPlayer())
		victimPlayer = (CPlayerPed *)GetPedInObjective();
	bool mayAttack = IsFreeToAttack(GetPedInObjective());
	if (victimPlayer) {
		if (CCullZones::NoPolice() ||
			(GetPedInObjective()->m_pCurrentPhysSurface &&
				GetPedInObjective()->m_pCurrentPhysSurface != m_pCurrentPhysSurface && playerDist < 5.0f)) {
			if (victimPlayer->m_bSpeedTimerFlag && (IsGangMember() || m_nPedType == PEDTYPE_COP) &&
				CharCreatedBy != MISSION_CHAR) {
				GiveWeapon(WEAPONTYPE_COLT45, 1000, true);
				SetCurrentWeapon(WEAPONTYPE_COLT45);
				SetMoveState(PEDMOVE_STILL);
				bStopAndShoot = true;
				b158_8 = true;
				return CANT_ATTACK;
			}
			killPlayerInNoPoliceZone = true;
		}
	}
	bNotAllowedToDuck = false;
	bStopAndShoot = false;
	b158_8 = false;
	if (m_leaveCarTimer > CTimer::GetTimeInMilliseconds() && !bKindaStayInSamePlace) {
		SetMoveState(PEDMOVE_STILL);
		return CANT_ATTACK;
	}
	if (victimPlayer) {
		if ((m_nPedType == PEDTYPE_COP && victimPlayer->m_Wanted.m_bIgnoredByCops) ||
			victimPlayer->m_Wanted.m_bIgnoredByEveryone || GetPedInObjective()->bIsInWater ||
			GetPedInObjective()->GetPedState() == PED_ARRESTED) {
			if (GetPedState() != PED_ARREST_PLAYER)
				SetIdle();
			return CANT_ATTACK;
		}
	}
	if (!mayAttack && victimPlayer) {
		// others have the player already: waits a few metres away and looks on
		float distSqr = (victimPlayer->GetPosition() - GetPosition()).MagnitudeSqr();
		if (distSqr > SQR(7.0f)) {
			if (distSqr > 2.0f * SQR(7.0f)) {
				SetSeek(victimPlayer, 7.0f);
				killPlayerInNoPoliceZone = false;
			} else {
				ClearSeek();
				ClearFlee();
				SetPedState(PED_IDLE);
				SetMoveState(PEDMOVE_STILL);
				BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_FIGHT_IDLE, 1000.0f);
				SetLookFlag(victimPlayer, true, true);
				SetAimFlag(victimPlayer);
				SetLookTimer(0x7FFFFFFF);
				killPlayerInNoPoliceZone = true;
			}
		} else if (distSqr < 0.5f * SQR(7.0f) && GetPedState() != PED_FLEE_POS) {
			m_nPedStateTimer = CTimer::GetTimeInMilliseconds();
			SetFlee(CVector2D(victimPlayer->GetPosition().x, victimPlayer->GetPosition().y), 3000);
			SetMoveState(PEDMOVE_SPRINT);
			bUsePedNodeSeek = false;
			ClearNextPathNode();
			return CANT_ATTACK;
		}
	}
	if (victimPlayer && m_nPedType != PEDTYPE_COP && CharCreatedBy != MISSION_CHAR &&
		victimPlayer->m_Wanted.m_CurrentCops != 0 && !bAttacksPlayerNearCops) {
		SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
		return CANT_ATTACK;
	}
	if (GetPedInObjective()->m_fHealth <= 0.0f) {
		bObjectiveCompleted = true;
		SetScriptObjectiveCompleted(true);
		return ATTACK_IN_PROGRESS;
	}
	CWeaponInfo *wepInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	float distWithTargetSc = 0.0f;
	float maxDistToKeep = 0.3f;
	float dist = distWithTarget.Magnitude();
	float wepRange = wepInfo->m_fRange * 0.2f;
	if ((GetPedInObjective()->GetPedState() == PED_ENTER_CAR || GetPedInObjective()->GetPedState() == PED_CARJACK) &&
		wepRange > 2.0f) {
		SetSeekPos(GetPedInObjective()->GetPosition());
		distWithTargetSc = dist;
		wepRange = 1.0f;
		maxDistToKeep = 0.5f;
	} else if (GetWeapon()->m_eWeaponType == 4 || GetWeapon()->m_eWeaponType == 3 || GetWeapon()->m_eWeaponType == 6 ||
		GetWeapon()->m_eWeaponType == 2 || GetWeapon()->m_eWeaponType == 5 || GetWeapon()->m_eWeaponType == 7 ||
		GetWeapon()->m_eWeaponType == 8 || GetWeapon()->m_eWeaponType == 9 || GetWeapon()->m_eWeaponType == 10 ||
		GetWeapon()->m_eWeaponType == 11) {
		SetSeekPos(GetPedInObjective()->GetPosition());
		distWithTargetSc = dist;
		maxDistToKeep = Max(0.8f, wepRange * 0.4f);
	} else if (dist > 2.0f || victimPlayer == NULL || victimPlayer->m_bNoPosForMeleeAttack) {
		SetSeekPos(GetPedInObjective()->GetPosition());
		distWithTargetSc = dist;
		maxDistToKeep = Max(0.8f, wepRange * 0.9f);
		wepRange *= 1.1f;
	}
	if (!GetPedInObjective()->InVehicle() || GetPedInObjective()->GetPedState() == PED_DRAG_FROM_CAR) {
		if ((GetMoveState() == PEDMOVE_STILL || GetMoveState() == PEDMOVE_NONE) && IsPedInControl()) {
			SetLookFlag(GetPedInObjective(), false, false);
			if (GetPedState() == PED_IDLE || GetPedState() == PED_ATTACK)
				TurnBody();
		}
		if (m_nPedType == PEDTYPE_COP && GetPedInObjective()->IsPlayer()) {
			float maxArrestDist = 1.5f;
			if (((CCopPed *)this)->m_bDragsPlayerFromCar) {
				if (GetPedInObjective()->GetPedState() == PED_FALL)
					maxArrestDist = 3.5f;
				else if (GetPedInObjective()->GetPedState() != PED_DRAG_FROM_CAR)
					((CCopPed *)this)->m_bDragsPlayerFromCar = false;
			}
			if (distWithTargetSc < maxArrestDist) {
				if (GetPedInObjective()->m_getUpTimer > CTimer::GetTimeInMilliseconds() ||
					GetPedInObjective()->GetPedState() == PED_DRAG_FROM_CAR) {
					((CCopPed *)this)->SetArrestPlayer(GetPedInObjective());
					return WATCH_UNTIL_HE_DISAPPEARS;
				}
			}
		}
		if (GetPedState() == PED_FIGHT)
			maxDistToKeep += 1.0f;
		if (distWithTargetSc > maxDistToKeep && mayAttack && !bKindaStayInSamePlace && !killPlayerInNoPoliceZone &&
			GetPedState() != PED_FLEE_POS) {
			if (bUsePedNodeSeek) {
				CVector bestCoords(0.0f, 0.0f, 0.0f);
				if (!HasNextPathNode())
					FindBestCoordsFromNodes(GetSeekPos(), &bestCoords);
				if (HasNextPathNode())
					SetSeekPos(GetNextPathNodeOffsetPos());
				SetSeek(GetSeekPos(), m_distanceToCountSeekDone);
			} else
				SetSeek(GetPedInObjective(), maxDistToKeep);
			return ATTACK_IN_PROGRESS;
		}
		bool stands = bHasMovementZone && bClampsSeekPosToZone && bStoppedByMovementZone; // may not leave its area
		if ((distWithTargetSc < wepRange || stands) && GetPedInObjective()->GetPedState() != PED_GETUP &&
			GetPedInObjective()->GetPedState() != PED_DRAG_FROM_CAR && GetPedState() != PED_FLEE_POS) {
			if (bIsDucking) {
				ClearDuck(false);
				return CANT_ATTACK;
			}
			if (GetPedState() == PED_FIGHT || GetPedState() == PED_AIM_GUN || GetPedState() == PED_IDLE) {
				if (GetFight(this)->bIsHeld || GetFight(this)->unk_125F78() ||
					GetFight(this)->GetFightMove().bCannotBeInterrupted)
					return ATTACK_IN_PROGRESS;
			}
			SetMoveState(PEDMOVE_STILL);
			SetMoveAnim();
			SetAttack(GetPedInObjective());
			m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(GetPedInObjective()->GetPosition().x,
				GetPedInObjective()->GetPosition().y, GetPosition().x, GetPosition().y);
			SetShootTimer(CGeneral::GetRandomNumberInRange(0, 500));
			SetAttackTimer(CGeneral::GetRandomNumberInRange(0, 1400) + 100);
			bObstacleShowedUpDuringKillObjective = false;
		} else {
			if (GetPedInObjective()->m_pCurrentPhysSurface == NULL && m_pCurrentPhysSurface && b158_8) {
				bStopAndShoot = false;
				b158_8 = false;
			}
			if (GetPedState() != PED_ATTACK && GetPedState() != PED_FIGHT && GetPedState() != PED_FLEE_POS) {
				SetMoveState(PEDMOVE_STILL);
				if (GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED && GetPedInObjective() && mayAttack)
					StartFight(GetPedInObjective());
			}
		}
	} else if (GetPedInObjective()->m_pMyVehicle) {
		if (GetPedInObjective()->m_pMyVehicle->bIsInWater ||
			GetPedInObjective()->m_pMyVehicle->GetStatus() == STATUS_PLAYER_DISABLED ||
			(GetPedInObjective()->IsPlayer() && CPad::GetPad(0)->ArePlayerControlsDisabled())) {
			if (m_nPedType == PEDTYPE_COP) {
				// a cop who stands on the boat that the player drives
				CVehicle *boat = NULL;
				if (m_pCurrentPhysSurface && m_pCurrentPhysSurface->GetType() == ENTITY_TYPE_VEHICLE &&
					(((CVehicle *)m_pCurrentPhysSurface)->GetVehicleType() == VEHICLE_TYPE_BOAT ||
						((CVehicle *)m_pCurrentPhysSurface)->GetVehicleType() == VEHICLE_TYPE_JETSKI))
					boat = (CVehicle *)m_pCurrentPhysSurface;
				if (boat && GetPedInObjective() && GetPedInObjective()->GetPedState() == PED_DRIVING &&
					GetPedInObjective()->m_pMyVehicle == boat && GetPedInObjective()->IsPlayer()) {
					((CCopPed *)this)->SetArrestPlayer(GetPedInObjective());
					return ATTACK_IN_PROGRESS;
				}
			}
			SetIdle();
			return WATCH_UNTIL_HE_DISAPPEARS;
		}
		SetLookFlag(GetPedInObjective()->m_pMyVehicle, false, false);
		if (GetPedState() != PED_CARJACK && GetPedInObjective()->GetPedState() != PED_ARRESTED &&
			GetPedState() != PED_ATTACK && !bKindaStayInSamePlace && !killPlayerInNoPoliceZone) {
			if (m_nPedType == PEDTYPE_COP || GetPedInObjective()->m_pMyVehicle->bIsBus) {
				if (CanReach(GetPedInObjective()))
					GoToNearestDoor(GetPedInObjective()->m_pMyVehicle);
			} else {
				CVector doorPos;
				m_vehDoor = 0;
				if (GetPedInObjective() == GetPedInObjective()->m_pMyVehicle->pDriver ||
					GetPedInObjective()->m_pMyVehicle->bIsBus)
					m_vehDoor = CAR_DOOR_LF;
				else if (IsPassengerNo(GetPedInObjective(), 0))
					m_vehDoor = CAR_DOOR_RF;
				else if (IsPassengerNo(GetPedInObjective(), 1))
					m_vehDoor = CAR_DOOR_LR;
				else if (IsPassengerNo(GetPedInObjective(), 2))
					m_vehDoor = CAR_DOOR_RR;
				doorPos = GetPositionToOpenCarDoor(GetPedInObjective()->m_pMyVehicle, m_vehDoor, this); // not used
				SetSeekCar(GetPedInObjective()->m_pMyVehicle, m_vehDoor);
				SetMoveState(PEDMOVE_RUN);
			}
		}
	}
	return ATTACK_IN_PROGRESS;
}

bool
CPed::CanBeDamagedByThisGangMember(CPed *who)
{
	uint16 gangFlag = 1 << (who->m_nPedType - PEDTYPE_GANG1);
	if (m_gangFlags & gangFlag)
		return true;
	return false;
}

void
CPed::PlaceBeingJacked()
{
	CMatrix matrix = m_jackedMatrix;
	CVector pos, offset;
	if (m_nJackedKind == 6) {
		pos = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(m_nJackedModel))->GetFrontSeatPosn();
		AdjustFrontSeatPosition(pos);
	} else
		pos = m_vecJackedOffset;
	pos.x += Max(0.0f, GetVehicleAnim()->GetCurrentTime() / GetVehicleAnim()->hierarchy->totalLength) * m_fJackedMove;
	offset = Multiply3x3(matrix, pos);
	matrix.Translate(offset);
	float ground = 1.0f;
	if (m_nJackedKind != 6) {
		if (GetVehicleAnim()->animId != ANIM_STD_JACKEDCAR_LO_LHS)
			ground =
				Max(0.0f,
					GetVehicleAnim()->GetCurrentTime() / GetVehicleAnim()->hierarchy->totalLength - fGetInBlendTime) /
				(1.0f - fGetInBlendTime);
		else
			ground =
				Max(0.0f,
					GetVehicleAnim()->GetCurrentTime() / GetVehicleAnim()->hierarchy->totalLength - fJackedBlendTime) /
				(1.0f - fJackedBlendTime);
	}
	CVector groundPos = matrix.GetPosition();
	CPedPlacement::FindZCoorForPed(&groundPos, false);
	matrix.pz += ground * (groundPos.z - matrix.pz);
	GetMatrix() = matrix;
}

bool
CPed::IsFollowingRoute(int16 route, int16 type)
{
	if (gbPathSeekForAll)
		return false;
	if (m_routeLastPoint == route && m_routeType == type)
		return true;
	return false;
}

// Is the ped nearer than dist to the point of its route? Then the next one becomes the current one if it still belongs
// to the route
bool
CPed::AdvanceOnRoute(float dist)
{
	CVector2D point = m_nextRoutePointPos;
	CVector2D pos = GetPosition();
	bool reached = (point - pos).Magnitude() < dist;
	if (reached) {
		int32 next = m_routePointsPassed + m_routePointsBeingPassed;
		if ((uint32)next < 200 && CRouteNode::GetRouteThisPointIsOn(next) == m_routeLastPoint)
			m_routePointsPassed += m_routePointsBeingPassed;
		return true;
	}
	return false;
}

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

// A ped of a mission gets a target or shoots: does it stand upright?
void
CPed::unk_1009f8(bool)
{
	if (CharCreatedBy == MISSION_CHAR && !bUnk1D8_36) {
		if (m_nPedType == PEDTYPE_COP ||
			((int32)GetPedType() >= PEDTYPE_GANG1 && (int32)GetPedType() <= PEDTYPE_GANG9 &&
				!(CPools::GetPedPool()->GetIndex(this) & 3) && m_pedInObjective->IsPlayer())) {
			if (!m_pedInObjective->GetWeapon()->IsTypeMelee())
				bNotAllowedToDuck = true;
		}
	} else if (!unk_199bb8()) {
		if (!m_pedInObjective->GetWeapon()->IsTypeMelee()) {
			switch (m_nPedType) {
			case PEDTYPE_COP: bNotAllowedToDuck = true; break;
			case PEDTYPE_CIVMALE:
			case PEDTYPE_CIVFEMALE:
			case PEDTYPE_UNUSED1: break;
			default:
				if (!bNotAllowedToDuck)
					CPools::GetPedPool()->GetIndex(this); // the result is not used
				break;
			}
		}
	} else {
		bNotAllowedToDuck = false;
		bCrouchWhenShooting = false;
	}
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
int16 nThreatReactionRangeMultiplier = 1; // 0x3D862A

CVector *
CPedAnimInfo::GetOffset(int32 groupId, int32 animId)
{
	for (int32 i = 0; i < numEntries; i++)
		if (entries[i].groupId == groupId && entries[i].animId == animId)
			return &entries[i].offset;
	return &entries[0].offset;
}

//! GUESS: a vector of the C++ library, of what is not known: nothing reads it, only the constructor is left
_STL::vector<CPed *> gUnk4FF880;
