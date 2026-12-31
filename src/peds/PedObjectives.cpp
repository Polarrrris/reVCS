// The objectives of the peds. Follows Vice City
#include "world.h"
#include "camera.h"
#include "weather.h"
#include "pathfind.h"
#include "script.h"
#include "carctrl.h"
#include "carai.h"
#include "pedmisc.h"
#include "zones.h"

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

int16 nEnterCarRangeMultiplier = 1; // 0x4883AC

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
							if (Sqrt(vehDistVec.MagnitudeSqr()) < closestVehDist &&
								GetPedInObjective()->m_pMyVehicle != nearVeh && nearVeh->CanPedOpenLocks(this) &&
								nearVeh->m_fHealth > 250.0f && nearVeh->GetStatus() != STATUS_WRECKED) {
								foundVeh = nearVeh;
								closestVehDist = Sqrt(vehDistVec.MagnitudeSqr());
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
							if (reloadAssoc &&
								(!reloadAssoc->IsRunning() ||
									reloadAssoc->currentTime / reloadAssoc->hierarchy->totalLength > 0.8f)) {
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

bool
CPed::IsFollowingRoute(int16 route, int16 type)
{
	if (gbPathSeekForAll)
		return false;
	if (m_routeLastPoint == route && m_routeType == type)
		return true;
	return false;
}
