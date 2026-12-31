// Routes of the script, and the state that a ped goes back to
#include "camera.h"
#include "pedmisc.h"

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

void
CPed::SetStoredState()
{
	if (m_nLastPedState != PED_NONE || !CanPedReturnToState())
		return;
	if (GetPedState() == PED_WANDER_PATH) {
		bFindNewNodeAfterStateRestore = true;
		if (GetMoveState() <= PEDMOVE_STILL)
			SetMoveState(PEDMOVE_WALK);
	}
	if (GetPedState() != PED_IDLE) {
		SetLastPedState(GetPedState());
		if (GetMoveState() >= m_nPrevMoveState)
			SetPrevMoveState(GetMoveState());
	}
}

void
CPed::RestorePreviousState()
{
	if (!CanSetPedState() || GetPedState() == PED_FALL)
		return;
	if (GetPedState() == PED_GETUP && !bGetUpAnimStarted)
		return;
	if (m_nLastPedState == PED_NONE) {
		if (!IsPlayer() && GetPedState() == PED_FIGHT && GetFight(this)->m_opponent) {
			GetFight(this)->SetOpponent(this, NULL, false);
			return;
		}
		if (!IsPlayer() && CharCreatedBy != MISSION_CHAR && GetObjective() == OBJECTIVE_NONE) {
			if (SetWanderPath(CGeneral::GetRandomNumber() & 7))
				return;
		}
		SetIdle();
		return;
	}
	if (IsPlayer() && m_nLastPedState == PED_WANDER_PATH)
		SetLastPedState(PED_IDLE);
	PedState lastState = m_nLastPedState;
	switch (lastState) {
	case PED_IDLE: SetIdle(); break;
	case PED_WANDER_PATH: {
		PedState oldState = m_nPedState;
		SetPedState(PED_WANDER_PATH);
		bIsRunning = false;
		if (bFindNewNodeAfterStateRestore) {
			if (HasNextPathNode()) {
				CVector diff = GetNextPathNodeOffsetPos() - GetPosition();
				if (diff.MagnitudeSqr() < sq(7.0f)) {
					SetMoveState(PEDMOVE_WALK);
					break;
				}
			}
		}
		if (!SetWanderPath(oldState == PED_FOLLOW_PATH ? m_nPathDir : CGeneral::GetRandomNumber() & 7))
			return;
		break;
	}
	case PED_FIGHT: SetPedState(PED_FIGHT); break;
	default:
		SetPedState(lastState);
		SetMoveState((eMoveState)m_nPrevMoveState);
		break;
	}
	SetLastPedState(PED_NONE);
}
