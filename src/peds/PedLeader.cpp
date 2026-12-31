// Peds that follow a leader
#include "tostring.h"
#include "ped.h"
#include "general.h"
#include "pools.h"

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
