// CivilianPed.cpp. Follows Vice City, adapted to the LCS code; state of every function: notes/progress.md
#include "formats.h"
#include "ped.h"
#include "pedfight.h"
#include "modelindices.h"
#include "animation.h"
#include "modelinfo.h"
#include "world.h"
#include "vehicle.h"
#include "object.h"
#include "general.h"
#include "timer.h"
#include "pools.h"
#include "streaming.h"
#include "camera.h"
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

CCivilianPed::CCivilianPed(ePedType pedtype, uint32 mi) : CPed(pedtype)
{
	if (mi == 0)
		mi = FindPlayerPed()->GetModelIndex();
	SetModelIndex(mi);
	for (int i = 0; i < 10; i++) {
		m_nearPeds[i] = NULL;
	}
	m_bLookForVacantCars = false;
	if (pedtype == PEDTYPE_CRIMINAL)
		m_bLookForVacantCars = true;
	m_nLookForVacantCarsCounter = 0;
	m_bJustStoleACar = false;
	m_bStealCarEvenIfThereIsSomeoneInIt = false;
	for (int i = 0; i < 16; i++) {
		uint32 randomCarModel = CGeneral::GetRandomNumberInRange(170, gpModelIndices->MI_LAST_MULTIPLAYER_CAR + 1);
		if (CModelInfo::IsCarModel(randomCarModel) || CModelInfo::IsBikeModel(randomCarModel))
			m_nStealWishList[i] = randomCarModel;
		else
			m_nStealWishList[i] = -960;
	}
	if (base::RandomReal() < CPedAttractorManager::ms_fAttractorPopulation)
		m_bLikesAttractors = true;
	else
		m_bLikesAttractors = false;
	m_nAttractorCycleState = 0;
}

// written out in the original: no trace of an inline function
#define IS_USE_ATTRACTOR_OBJECTIVE(o) \
	(GetObjective() == OBJECTIVE_GOTO_SEAT_ON_FOOT || GetObjective() == OBJECTIVE_GOTO_ATM_ON_FOOT || \
		GetObjective() == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT || GetObjective() == OBJECTIVE_GOTO_PIZZA_ON_FOOT || \
		GetObjective() == OBJECTIVE_GOTO_SHELTER_ON_FOOT || GetObjective() == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT)
CCivilianPed::~CCivilianPed() { LeaveVehicleAtOnce(); }

void
CCivilianPed::ProcessControl()
{
	CPed::ProcessControl();
	if (bWasPostponed)
		return;
	if (GetPedState() == PED_DEAD || GetPedState() == PED_DIE)
		return;
	GetWeapon()->Update(m_audioEntityId, NULL);
	switch (GetPedState()) {
	case PED_DRIVING:
		ProcessVehicleAim();
		if (m_nPedType != PEDTYPE_PROSTITUTE)
			break;
		if (CWorld::Players[CWorld::PlayerInFocus].m_pHooker != this)
			break;
		if (CTimer::GetTimeInMilliseconds() > CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime) {
			if (GetPedState() == PED_DRIVING && m_pMyVehicle->pDriver && m_pMyVehicle->pDriver->IsPlayer() &&
				m_pMyVehicle->pDriver->GetPedState() == PED_DRIVING) {
				CColPoint foundCol;
				CEntity *foundEnt;
				CWorld::ProcessVerticalLine(m_pMyVehicle->GetPosition(), -100.0f, foundCol, foundEnt, true, false,
					false, false, false, false, NULL);
				if (m_pMyVehicle->m_vecMoveSpeed.MagnitudeSqr() < sq(0.01f) &&
					foundCol.GetSurfaceB() != SURFACE_DEFAULT && foundCol.GetSurfaceB() != SURFACE_TARMAC &&
					foundCol.GetSurfaceB() != SURFACE_PAVEMENT) {
					if (m_pMyVehicle->CarHasRoof()) {
						m_pMyVehicle->ApplyTurnForce(0.0f, 0.0f,
							CGeneral::GetRandomNumberInRange(-0.8f, -1.2f) * m_fMass,
							GetPosition().x - m_pMyVehicle->GetPosition().x,
							GetPosition().y - m_pMyVehicle->GetPosition().y, 0.0f);
						DMAudio.PlayOneShot(m_pMyVehicle->m_audioEntityId, SOUND_CAR_JERK, 0.0f);
						m_pMyVehicle->pDriver->Say(SOUND_PED_PLAYER_BEFORESEX);
						Say(SOUND_PED_PLAYER_BEFORESEX);
						if (CWorld::Players[CWorld::PlayerInFocus].m_nMoney >= 10 &&
							CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency > 250) {
							CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime =
								CTimer::GetTimeInMilliseconds() +
								CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency;
							if (CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency >= 350)
								CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency =
									Max((uint32)250, CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency - 30);
							else
								CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency =
									Max((uint32)250, CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency - 10);
							m_pMyVehicle->pDriver->m_fHealth =
								(int32)Min(125.0f, m_pMyVehicle->pDriver->m_fHealth + 1.0f);
							if (CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency == 250)
								CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime =
									CTimer::GetTimeInMilliseconds() + 3000;
						} else {
							bWanderPathAfterExitingCar = true;
							CWorld::Players[CWorld::PlayerInFocus].m_pHooker = NULL;
							ClearLeader();
							SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
							m_pMyVehicle->pDriver->Say(SOUND_PED_PLAYER_AFTERSEX);
						}
					} else {
						bWanderPathAfterExitingCar = true;
						CWorld::Players[CWorld::PlayerInFocus].m_pHooker = NULL;
						m_pMyVehicle->pDriver->m_fHealth = 125.0f;
						ClearLeader();
						SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
						m_pMyVehicle->pDriver->Say(SOUND_PED_PLAYER_AFTERSEX);
					}
				} else {
					CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime =
						CTimer::GetTimeInMilliseconds() + 3000;
					if (CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency > 250 &&
						CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency < 1000)
						CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency = 250;
					else
						CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency = 1200;
				}
			} else {
				bWanderPathAfterExitingCar = true;
				CWorld::Players[CWorld::PlayerInFocus].m_pHooker = NULL;
				ClearLeader();
				SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
			}
		}
		if (CTimer::GetTimeInMilliseconds() > CWorld::Players[CWorld::PlayerInFocus].m_nNextSexMoneyUpdateTime) {
			if (CWorld::Players[CWorld::PlayerInFocus].m_nMoney > 1) {
				CWorld::Players[CWorld::PlayerInFocus].m_nMoney =
					Max(0, CWorld::Players[CWorld::PlayerInFocus].m_nMoney - 1);
				if (CWorld::Players[CWorld::PlayerInFocus].m_pHooker)
					CWorld::Players[CWorld::PlayerInFocus].m_pHooker->m_nPedMoney++;
			} else {
				CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency = 250;
			}
			CWorld::Players[CWorld::PlayerInFocus].m_nNextSexMoneyUpdateTime = CTimer::GetTimeInMilliseconds() + 1000;
		}
		break;
	case PED_SEEK_ENTITY:
		if (!GetSeekTarget()) {
			RestorePreviousState();
			break;
		}
		GetSeekTarget();
		SetSeekPos(GetSeekTarget()->GetPosition());
		// fall through
	case PED_SEEK_POS:
		if (Seek()) {
			if ((GetObjective() == OBJECTIVE_GOTO_AREA_ON_FOOT || GetObjective() == OBJECTIVE_RUN_TO_AREA ||
					GetObjective() == OBJECTIVE_SPRINT_TO_AREA || IS_USE_ATTRACTOR_OBJECTIVE(GetObjective())) &&
				HasNextPathNode()) {
				ClearNextPathNode();
			} else if (bRunningToPhone == true) {
				if (gPhoneInfo.m_aPhones[m_phoneId].m_nState == PHONE_STATE_FREE) {
					gPhoneInfo.m_aPhones[m_phoneId].m_nState = PHONE_STATE_REPORTING_CRIME;
					SetPedState(PED_FACE_PHONE);
				} else {
					RestorePreviousState();
					m_phoneId = -1;
				}
			} else if (GetObjective() != OBJECTIVE_KILL_CHAR_ANY_MEANS &&
				GetObjective() != OBJECTIVE_KILL_CHAR_ON_FOOT) {
				if (m_pedInObjective && GetObjective() == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION) {
					if (m_moved.Magnitude() == 0.0f) {
						if (m_pedInObjective->GetMoveState() == PEDMOVE_STILL)
							m_fRotationDest = m_pedInObjective->m_fRotationCur;
					}
				} else if (GetObjective() == OBJECTIVE_GOTO_CHAR_ON_FOOT && m_pedInObjective &&
					m_pedInObjective->GetMoveState() != PEDMOVE_STILL) {
					SetMoveState(m_pedInObjective->GetMoveState());
				} else if (GetObjective() == OBJECTIVE_GOTO_AREA_ON_FOOT || GetObjective() == OBJECTIVE_RUN_TO_AREA ||
					GetObjective() == OBJECTIVE_SPRINT_TO_AREA || IS_USE_ATTRACTOR_OBJECTIVE(GetObjective())) {
					SetIdle();
				} else {
					RestorePreviousState();
				}
			}
		}
		break;
	case PED_WANDER_RANGE:
	case PED_WANDER_PATH:
		if (IsVisible())
			ScanForInterestingStuff();
		break;
	case PED_MUG: Mug(); break;
	case PED_FACE_PHONE:
		if (FacePhone())
			SetPedState(PED_MAKE_CALL);
		break;
	case PED_MAKE_CALL:
		if (MakePhonecall())
			SetWanderPath(CGeneral::GetRandomNumber() & 7);
		break;
	case PED_SOLICIT: Solicit(); break;
	case PED_UNKNOWN: {
		int pedsInSameState = 0;
		Idle();
		if (m_nPedType < PEDTYPE_GANG1)
			break;
		if (m_nPedType > PEDTYPE_GANG9)
			break;
		int i;
		for (i = 0; i < m_numNearPeds; ++i) {
			CPed *nearPed = m_nearPeds[i];
			if (nearPed->m_nPedType == m_nPedType && nearPed->GetPedState() == PED_UNKNOWN) {
				++pedsInSameState;
			}
		}
		if (pedsInSameState < 5) {
			for (i = 0; i < m_numNearPeds; ++i) {
				CPed *nearPed = m_nearPeds[i];
				if (nearPed->m_nPedType == m_nPedType && nearPed->GetPedState() == PED_WANDER_PATH) {
					nearPed->SetPedState(PED_UNKNOWN);
					int32 type = m_nearPeds[i]->m_nPedType;
					if (type >= PEDTYPE_GANG1)
						if (type <= PEDTYPE_GANG9)
							continue;
					m_nearPeds[i]->SetObjectiveTimer(CGeneral::GetRandomNumberInRange(6000, 9000));
				}
			}
		}
		break;
	}
	default: break;
	}
	if (IsPedInControl() && !GetFight(this)->GetFightMove().CannotBeInterrupted())
		CivilianAI();
	if (CharCreatedBy == RANDOM_CHAR) {
		EnterVacantNearbyCars();
		UseNearbyAttractors();
	}
	if (CTimer::GetTimeInMilliseconds() > m_timerUnused) {
		m_stateUnused = 0;
		m_timerUnused = 0;
	}
	if (m_moved.Magnitude() > 0.0f)
		Avoid();
}

bool
CCivilianPed::IsAttractedTo(int32 type) const
{
	switch (type) {
	case ATTRACTOR_ATM:
	case ATTRACTOR_SEAT:
	case ATTRACTOR_STOP:
	case ATTRACTOR_PIZZA: return true;
	case ATTRACTOR_SHELTER: return CWeather::Rain >= 0.2f;
	default: return false;
	}
}

// name ours; an object that has moved or is damaged has no attractor. The game has the loop below twice, so this one
// was inlined
inline bool
CanHaveAttractor(CEntity *entity)
{
	bool result = true;
	if (entity->IsObject()) {
		bool isStatic = entity->GetIsStatic();
		bool isDamaged = ((CObject *)entity)->bHasBeenDamaged;
		if (!isStatic || isDamaged)
			result = false;
	}
	return result;
}

void
CCivilianPed::UseNearbyAttractors()
{
	if (CWeather::Rain < 0.2f && !m_bLikesAttractors)
		return;
	if (HasAttractor())
		return;
	if (gFrequencyOfAttractorAttempt != m_nAttractorCycleState) {
		m_nAttractorCycleState++;
		return;
	}
	m_nAttractorCycleState = 0;
	if (bHasAlreadyUsedAttractor)
		return;
	if (!IsPedInControl())
		return;
	if (GetObjective() != OBJECTIVE_NONE)
		return;
	if (m_leader)
		return;
	if (bIsLeader)
		return;
	if (GetPedState() == PED_FLEE_ENTITY)
		return;
	const CVector &ourPos = GetPosition(); // not used; the order of three stack slots shows it
	float left = GetPosition().x - gDistanceToSeekAttractors;
	float right = GetPosition().x + gDistanceToSeekAttractors;
	float top = GetPosition().y - gDistanceToSeekAttractors;
	float bottom = GetPosition().y + gDistanceToSeekAttractors;
	int xstart = Max(GetSectorIndexX(left), 0);
	int xend = Min(GetSectorIndexX(right), NUMSECTORS_X - 1);
	int ystart = Max(GetSectorIndexY(top), 0);
	int yend = Min(GetSectorIndexY(bottom), NUMSECTORS_Y - 1);
	float minDistance = SQR(gMaxDistanceToAttract);
	CEntity *attractorEntity = NULL;
	C2dEffect *closestAttractor = NULL;
	for (int y = ystart; y <= yend; y++) {
		for (int x = xstart; x <= xend; x++) {
			CSector *s = CWorld::GetSector(x, y);
			for (CPtrNode *node = s->m_lists[ENTITYLIST_BUILDINGS].first; node;) {
				CEntity *entity = (CEntity *)node->item;
				node = node->next;
				if (!CanHaveAttractor(entity))
					continue;
				CBaseModelInfo *mi = CModelInfo::GetModelInfo(entity->GetModelIndex());
				for (int32 i = 0; i < mi->GetNum2dEffects(); i++) {
					C2dEffect *effect = mi->Get2dEffect(i);
					if (effect->type != EFFECT_PED_ATTRACTOR)
						continue;
					if (!IsAttractedTo(effect->pedattr.type))
						continue;
					CVector pos;
					CPedAttractorManager::ComputeEffectPos(effect, entity->GetMatrix(), pos);
					float distance = (GetPosition() - pos).MagnitudeSqr();
					if (distance < minDistance) {
						if (GetPedAttractorManager()->HasEmptySlot(effect) &&
							CPedAttractorManager::IsApproachable(effect, entity->GetMatrix(), 0, this)) {
							closestAttractor = effect;
							attractorEntity = entity;
							minDistance = distance;
						}
					}
				}
			}
			for (CPtrNode *node = s->m_lists[ENTITYLIST_OBJECTS].first; node;) {
				CEntity *entity = (CEntity *)node->item;
				node = node->next;
				if (!CanHaveAttractor(entity))
					continue;
				CBaseModelInfo *mi = CModelInfo::GetModelInfo(entity->GetModelIndex());
				for (int32 i = 0; i < mi->GetNum2dEffects(); i++) {
					C2dEffect *effect = mi->Get2dEffect(i);
					if (effect->type != EFFECT_PED_ATTRACTOR)
						continue;
					if (!IsAttractedTo(effect->pedattr.type))
						continue;
					CVector pos;
					CPedAttractorManager::ComputeEffectPos(effect, entity->GetMatrix(), pos);
					float distance = (GetPosition() - pos).MagnitudeSqr();
					if (distance < minDistance) {
						if (GetPedAttractorManager()->HasEmptySlot(effect) &&
							CPedAttractorManager::IsApproachable(effect, entity->GetMatrix(), 0, this)) {
							closestAttractor = effect;
							attractorEntity = entity;
							minDistance = distance;
						}
					}
				}
			}
		}
	}
	if (closestAttractor)
		GetPedAttractorManager()->RegisterPedWithAttractor(this, closestAttractor, attractorEntity->GetMatrix());
}

void
CCivilianPed::EnterVacantNearbyCars()
{
	if (!m_bLookForVacantCars)
		return;
	if (m_bJustStoleACar && InVehicle() && m_carInObjective == m_pMyVehicle) {
		m_bJustStoleACar = false;
		m_pMyVehicle->SetStatus(STATUS_PHYSICS);
		m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
		m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 10;
		m_pMyVehicle->bEngineOn = true;
	} else if (!bHasAlreadyStoleACar) {
		if (m_nLookForVacantCarsCounter != 8) {
			++m_nLookForVacantCarsCounter;
		} else {
			m_nLookForVacantCarsCounter = 0;
			if (IsPedInControl() && GetObjective() == OBJECTIVE_NONE) {
				CVehicle *foundCar = NULL;
				float closestDist = FLT_MAX;
				float left = GetPosition().x - 10.0f;
				float right = GetPosition().x + 10.0f;
				float top = GetPosition().y - 10.0f;
				float bottom = GetPosition().y + 10.0f;
				int xstart = Max(GetSectorIndexX(left), 0);
				int xend = Min(GetSectorIndexX(right), NUMSECTORS_X - 1);
				int ystart = Max(GetSectorIndexY(top), 0);
				int yend = Min(GetSectorIndexY(bottom), NUMSECTORS_Y - 1);

				for (int y = ystart; y <= yend; y++) {
					for (int x = xstart; x <= xend; x++) {
						CSector *s = CWorld::GetSector(x, y);
						for (CPtrNode *node = s->m_lists[ENTITYLIST_VEHICLES].first; node;) {
							CVehicle *veh = (CVehicle *)node->item;
							node = node->next;
							if (!veh || veh->m_vehType != VEHICLE_TYPE_CAR)
								continue;
							if (veh->VehicleCreatedBy != RANDOM_VEHICLE && veh->VehicleCreatedBy != PARKED_VEHICLE)
								continue;
							if (IsOnStealWishList(veh->GetModelIndex()) && !veh->IsLawEnforcementVehicle() &&
								(m_bStealCarEvenIfThereIsSomeoneInIt || !veh->pDriver && !veh->GetNumPassengers()) &&
								!veh->m_nNumGettingIn && !veh->m_nGettingInFlags && !veh->m_nGettingOutFlags &&
								!veh->m_pCarFire && veh->m_fHealth > 800.0f && !veh->IsUpsideDown() &&
								!veh->IsOnItsSide() && veh->CanPedEnterCar()) {
								float dist = (GetPosition() - veh->GetPosition()).MagnitudeSqr();
								if (dist < 100.0f && dist < closestDist && veh->IsClearToDriveAway()) {
									closestDist = dist;
									foundCar = veh;
								}
							}
						}
					}
				}
				if (foundCar) {
					m_bJustStoleACar = true;
					bHasAlreadyStoleACar = true;
					CCarCtrl::JoinCarWithRoadSystem(foundCar);
					SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, foundCar);
					SetObjectiveTimer(10000);
				}
			}
		}
	}
}

bool
CCivilianPed::IsOnStealWishList(int32 model) // 0x266198
{
	for (int32 i = 0; i < 16; i++)
		if (model == m_nStealWishList[i])
			return true;
	return false;
}

static inline bool
IsDrowning(CPed *ped)
{
	return ped->GetPedState() == PED_DROWNING;
}

// 0x79C of a ped: one bit for each gang, in the order of the ped types
static inline bool
IsNotAlliedWithGang(CPed *ped, int32 pedType)
{
	return !((ped->m_nGangsThatDoNotAttack >> (pedType - PEDTYPE_GANG1)) & 1);
}

void
CCivilianPed::CivilianAI()
{
	if (CTimer::GetTimeInMilliseconds() > m_fleeTimer && (GetObjective() == OBJECTIVE_NONE || bRespondsToThreats)) {
		ScanForDelayedResponseThreats();
		CheckThreatValidity();
		int32 closestThreatFlag = m_threatFlags;
		if (closestThreatFlag == 0 || CTimer::GetTimeInMilliseconds() <= m_threatCheckTimer)
			return;
		CPed *threatPed;
		float distSqr;
		m_threatFlags = 0;
		m_threatCheckTimer = 0;
		switch (closestThreatFlag) {
		case PED_FLAG_GUN: {
			if (!GetThreatEntity() || !GetThreatEntity() || GetThreatEntity()->GetType() != ENTITY_TYPE_PED)
				return;
			threatPed = (CPed *)GetThreatEntity();
			distSqr =
				SQR(threatPed->GetPosition().x - GetPosition().x) + SQR(threatPed->GetPosition().y - GetPosition().y);
			if (CharCreatedBy == MISSION_CHAR && bCrouchWhenScared) {
				SetDuck(10000, true);
			} else if (m_pedStats->m_fear > m_pedStats->m_lawfulness) {
				if (distSqr < sq(30.0f)) {
					SetFlee(GetThreatEntity(), 10000);
					bUsePedNodeSeek = true;
					bMakeFleeScream = true;
					ClearNextPathNode();
					SetMoveState(PEDMOVE_SPRINT);
				} else {
					SetFlee(GetThreatEntity(), 5000);
					bUsePedNodeSeek = true;
					bMakeFleeScream = false;
					ClearNextPathNode();
					SetMoveState(PEDMOVE_RUN);
				}
			} else if (m_pedStats->m_temper > m_pedStats->m_fear) {
				if (GetObjective() == OBJECTIVE_NONE && !GetWeapon()->IsTypeMelee()) {
					if (threatPed->IsPlayer() && IsGangMember() && bCanAttackPlayerWithCops) {
						SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, GetThreatEntity());
					} else if (threatPed->IsPlayer() && FindPlayerPed()->m_Wanted.m_CurrentCops != 0) {
						SetFindPathAndFlee(GetThreatEntity(), 5000);
						if (distSqr < sq(30.0f))
							SetMoveState(PEDMOVE_RUN);
						else
							SetMoveState(PEDMOVE_WALK);
					} else {
						SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, GetThreatEntity());
					}
				} else {
					SetFindPathAndFlee(GetThreatEntity(), 5000);
					if (distSqr < sq(20.0f)) {
						SetMoveState(PEDMOVE_RUN);
						bMakeFleeScream = true;
					} else {
						SetMoveState(PEDMOVE_WALK);
					}
				}
			} else if (!threatPed->IsPlayer() || !RunToReportCrime(CRIME_POSSESSION_GUN)) {
				if (distSqr < sq(30.0f)) {
					SetFlee(GetThreatEntity(), 10000);
					bUsePedNodeSeek = true;
					bMakeFleeScream = true;
					ClearNextPathNode();
				} else {
					SetFindPathAndFlee(
						CVector2D(GetThreatEntity()->GetPosition().x, GetThreatEntity()->GetPosition().y), 5000, true);
				}
			}
			SetLookFlag(GetThreatEntity(), false);
			SetLookTimer(500);
			break;
		}
		case PED_FLAG_EXPLOSION: {
			CVector2D eventDistVec;
			eventDistVec.x = GetEventOrThreat().x - GetPosition().x;
			eventDistVec.y = GetEventOrThreat().y - GetPosition().y;
			distSqr = eventDistVec.MagnitudeSqr();
			if (CharCreatedBy == MISSION_CHAR && bCrouchWhenScared && distSqr < sq(20.0f)) {
				SetDuck(10000, true);
			} else if (distSqr < sq(20.0f)) {
				bMakeFleeScream = true;
				SetFlee(GetEventOrThreat(), 2000);
				SetLookFlag(CGeneral::GetRadianAngleBetweenPoints(
								GetEventOrThreat().x, GetEventOrThreat().y, GetPosition().x, GetPosition().y),
					true);
				SetLookTimer(500);
			} else if (bGonnaInvestigateEvent && distSqr < sq(40.0f)) {
				if (CharCreatedBy != MISSION_CHAR && !IsGangMember())
					SetInvestigateEvent(EVENT_EXPLOSION, GetEventOrThreat(), 6.0f, 30000, 0.0f);
			} else if (distSqr < sq(40.0f)) {
				float eventHeading = CGeneral::LimitRadianAngle(atan2f(-eventDistVec.x, eventDistVec.y));
				if (eventHeading < 0.0f)
					eventHeading += TWOPI;
				SetWanderPath((int8)eventHeading / 8.0f);
			}
			break;
		}
		case PED_FLAG_DEADPEDS: {
			if (!m_pEventEntity)
				return;
			CVector2D eventPos = m_pEventEntity->GetPosition();
			distSqr = SQR(eventPos.x - GetPosition().x) + SQR(eventPos.y - GetPosition().y);
			if (CharCreatedBy == MISSION_CHAR && bCrouchWhenScared && distSqr < sq(5.0f)) {
				SetDuck(10000, true);
			} else if (!IsDrowning((CPed *)m_pEventEntity) &&
				!(IsGangMember() && m_nPedType == ((CPed *)m_pEventEntity)->m_nPedType)) {
				if (IsGangMember() || distSqr > sq(5.0f)) {
					bool investigateDeadPed = true;
					if (((CPed *)m_pEventEntity)->GetThreatEntity() &&
						((CPed *)m_pEventEntity)->GetThreatEntity()->GetType() == ENTITY_TYPE_PED) {
						CVector2D killerPos;
						const CVector &pos = ((CPed *)m_pEventEntity)->GetThreatEntity()->GetPosition();
						killerPos = CVector2D(pos.x, pos.y);
						killerPos -= CVector2D(m_pEventEntity->GetPosition().x, m_pEventEntity->GetPosition().y);
						if (killerPos.MagnitudeSqr() < sq(10.0f))
							investigateDeadPed = false;
					}
					if (investigateDeadPed)
						SetInvestigateEvent(EVENT_DEAD_PED, eventPos, 1.0f, 20000, 0.0f);
				} else {
					SetFindPathAndFlee(m_pEventEntity, 5000);
					SetMoveState(PEDMOVE_RUN);
				}
			} else if (distSqr < sq(5.0f)) {
				SetFlee(m_pEventEntity, 2000);
				bUsePedNodeSeek = true;
				ClearNextPathNode();
				SetMoveState(PEDMOVE_RUN);
			}
			break;
		}
		default:
			if (!GetThreatEntity())
				return;
			if (GetThreatEntity()->GetType() == ENTITY_TYPE_PED) {
				threatPed = (CPed *)GetThreatEntity();
				if ((m_pedStats->m_fear > 100 - threatPed->m_pedStats->m_temper ||
						threatPed->m_nPedType == PEDTYPE_COP) &&
					!bKindaStayInSamePlace && !m_attachedTo) {
					SetFindPathAndFlee(GetThreatEntity(), 10000, true);
				} else if (CDarkel::FrenzyOnGoing() && bIsFreeToAttack || threatPed->GetWeapon()->IsTypeMelee() ||
					!GetWeapon()->IsTypeMelee()) {
					if (IsNotAlliedWithGang(threatPed, m_nPedType)) {
						if (threatPed->IsPlayer() && IsGangMember() && bCanAttackPlayerWithCops) {
							SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, GetThreatEntity());
						} else if (threatPed->IsPlayer() && FindPlayerPed()->m_Wanted.m_CurrentCops != 0) {
							if (GetObjective() == OBJECTIVE_KILL_CHAR_ANY_MEANS ||
								GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT)
								SetFindPathAndFlee(GetThreatEntity(), 10000);
						} else {
							SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, GetThreatEntity());
						}
					}
				}
			} else {
				SetObjective(OBJECTIVE_DESTROY_CAR, GetThreatEntity());
			}
			break;
		}
	} else {
		if (GetObjective() == OBJECTIVE_GUARD_SPOT)
			return;
		if (GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT || GetObjective() == OBJECTIVE_KILL_CHAR_ANY_MEANS) {
			if (m_pedInObjective && m_pedInObjective->IsPlayer())
				return;
		}
		if (CTimer::GetTimeInMilliseconds() <= m_lookTimer)
			return;
		ScanForDelayedResponseThreats();
		CheckThreatValidity();
		int32 closestThreatFlag = m_threatFlags;
		if (closestThreatFlag == 0 || CTimer::GetTimeInMilliseconds() <= m_threatCheckTimer)
			return;
		m_threatFlags = 0;
		m_threatCheckTimer = 0;
		switch (closestThreatFlag) {
		case PED_FLAG_GUN:
			if (GetThreatEntity()) {
				SetLookFlag(GetThreatEntity(), true);
				SetLookTimer(500);
			}
			break;
		case PED_FLAG_EXPLOSION:
			SetLookFlag(CGeneral::GetRadianAngleBetweenPoints(
							GetEventOrThreat().x, GetEventOrThreat().y, GetPosition().x, GetPosition().y),
				true);
			SetLookTimer(500);
			break;
		}
	}
}

bool
CPed::RunToReportCrime(eCrimeType crimeToReport)
{
	if (m_nPedState != PED_SEEK_POS) {
		CVector pos = GetPosition();
		int32 phoneId = gPhoneInfo.FindNearestFreePhone(&pos);
		if (phoneId != -1 && gPhoneInfo.m_aPhones[phoneId].m_nState == PHONE_STATE_FREE) {
			bRunningToPhone = true;
			SetMoveState(PEDMOVE_RUN);
			SetSeek(CVector(gPhoneInfo.m_aPhones[phoneId].m_vecPos), 0.3f);
			m_phoneId = phoneId;
			m_crimeToReportOnPhone = crimeToReport;
			return true;
		}
	}
	return false;
}
