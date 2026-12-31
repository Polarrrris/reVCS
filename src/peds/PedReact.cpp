// What peds do when somebody aims at them or attacks them
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "world.h"
#include "camera.h"
#include "pickups.h"
#include "carctrl.h"
#include "pedmisc.h"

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
		Say(SOUND_PED_HANDS_COWER, 1500);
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
		Say(SOUND_PED_HANDS_COWER);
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

//! GUESS: a vector of the C++ library, of what is not known: nothing reads it, only the constructor is left
_STL::vector<CPed *> gUnk4FF880;
