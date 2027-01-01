// PlayerPed.cpp. Follows Vice City, adapted to the LCS code
#include "formats.h"
#include "netped.h"
#include "ped.h"
#include "pedfight.h"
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
#ifdef LCS_LIBRW
#include "../extras/mouselook.h"
#endif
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
#include "game.h"
#include "inifile.h"
#include "fluff.h"

int32 idleAnimBlockIndex = 0; // 0x3D902C
int32 unk_486F74 = 0; // not used
bool CPlayerPed::bDontAllowWeaponChange = false; // 0x3D9034
static uint8 playerWeaponAccuracy = 95; // 0x3D904C, name ours
static float attackButtonDecay = 0.94f; // 0x3D9050, name ours
void AnimBlockRemoved(int32 animBlock); // 0x18A0F8, empty
CPad *GetPadFromPlayer(CPlayerPed *);
inline bool
CPlayerPed::HasTarget()
{
	//! MAYBE: the variable is inferred, the compiler removes it
	bool hasTarget = m_pPointGunAt != nil;
	return hasTarget || !CGame::nastyGame && m_pLastTarget;
}

static inline bool
HasDriveByWeapon(CPed *ped) // name ours
{
	CWeapon *weapon = ped->GetWeapon();
	// not used: the original reads the type before it tests the pointer (and compares four times, so through the
	// accessor)
	uint32 type = weapon->GetWeaponType();
	return weapon &&
		(weapon->GetWeaponType() == WEAPONTYPE_TEC9 || weapon->GetWeaponType() == WEAPONTYPE_UZI ||
			weapon->GetWeaponType() == WEAPONTYPE_SILENCED_INGRAM || weapon->GetWeaponType() == WEAPONTYPE_MP5);
}

CPlayerPed::CPlayerPed(int32 model)
	: CPed(PEDTYPE_PLAYER1), m_fMoveSpeed(0.0f), m_fAttachedCamMaxAlpha(0.0f), m_fAttachedCamMinAlpha(0.0f),
	  bUnkCCD_6(true), bCannotSprint(false), bUnkCCE_2(false), bDriveByAimsAhead(false), bForcedFreeAim(false),
	  bIsDeactivated(false), m_vecLastVehiclePos(0.0f, 0.0f, 0.0f), m_pLastTarget(NULL), m_bCentreBlipVisible(1),
	  unk_D1C(0)
{
	m_pFight = new CPlayerFight;
	m_pFight->m_targets.SetOwner(this);
	SetModelIndex(model);
	m_pFreeAimTarget = NULL;
	m_bFreeAim = false;
	SetInitialState();
	m_Wanted.Initialise();
	m_nSelectedWepSlot = 0;
	m_pArrestingCop = NULL;
	m_currentWeapon = 0;
	m_bSpeedTimerFlag = false;
	m_nSpeedTimer = 0;
	SetWeaponLockOnTarget(NULL);
	SetPedState(PED_IDLE);
	m_nEvadeAmount = 0;
	m_bHaveTargetSelected = false;
	m_bHasLockOnTarget = false;
	m_bCanBeDamaged = true;
	m_bNoPosForMeleeAttack = false;
	m_fStaminaProgress = 0.0f;
	m_fMaxStamina = 150.0f;
	m_fCurrentStamina = 150.0f;
	bMayShootFromVehicle = false;
	m_pEvadingFrom = NULL;
	m_nHitAnimDelayTimer = 0;
	m_fAttackButtonCounter = 0.0f;
	m_fWalkAngle = 0.0f;
	m_fFPSMoveHeading = 0.0f;
	m_pMinigunTopAtomic = NULL;
	m_fGunSpinSpeed = 0.0f;
	m_fGunSpinAngle = 0.0f;
	m_nPadDownPressedInMilliseconds = 0;
	for (int i = 0; i < 4; i++)
		m_nTargettableObjects[i] = -1;
	for (int i = 0; i < 6; i++) {
		m_pFight->m_safePositions[i].pos = CVector(0.0f, 0.0f, 0.0f);
		m_pFight->m_safePositions[i].ped = NULL;
		m_pFight->m_safePositions[i].bBehindObject = false;
	}
	for (int i = 0; i < 6; i++)
		m_pFight->m_pMeleeList[i] = NULL;
	m_nAttackDirToCheck = 0;
	m_nLastBusFareCollected = 0;
	idleAnimBlockIndex = CAnimManager::Instance()->GetAnimationBlockIndex("playidles");
	m_vecTargetMarkPos = CVector(0.0f, 0.0f, 0.0f);
	unk_CF0 = 0;
	m_multiplayerFlags = 0;
	unk_CF4 = 0;
	m_nAimAgainFrames = 0;
	//! @bug bAttackPointsSearched is set only in FindNewAttackPoints: the first time it is what the memory held
	PC_ONLY(bAttackPointsSearched = false;)
	GetFightAttackers()->SetOwner(this);
	SetFightStyles();
	InitAimPriorities(this);
}

static inline cPedFightPlayer *
GetPlayerFight(CPlayerPed *ped)
{
	return &ped->m_pFight->m_fight;
}

// The two fight objects take over the moves that fit to the ped stats
void
CPlayerPed::SetFightStyles()
{
	GetPlayerFight(this)->SetStyle(this);
	m_fight.SetStyle(this);
}

CPlayerPed::~CPlayerPed()
{
	m_Wanted.ClearCops();
	delete m_pFight;
	m_pFight = NULL;
	if (m_pFreeAimTarget) {
		CWorld::Remove(m_pFreeAimTarget);
		gbDeletingObject = true;
		delete m_pFreeAimTarget;
		gbDeletingObject = false;
		m_pFreeAimTarget = NULL;
	}
}

void
CPlayerPed::SetupPlayerPed(int32 index, int32 model)
{
	CWorld::Players[index].m_pPed = new CPlayerPed(model);
	CPlayerPed *ped = CWorld::Players[index].m_pPed;
	CVector pos = ped->GetPosition();
	ped->SetRotate(0.0f, 0.0f, 0.0f);
	ped->SetPosition(pos.x, pos.y, pos.z);
	CWorld::Add(CWorld::Players[index].m_pPed);
	CWorld::Players[index].m_pPed->m_wepAccuracy = 100;
	CWorld::Players[index].m_pPed->SetFightStyles();
}

void
CPlayerPed::DeactivatePlayerPed(int32 index)
{
	CWorld::Players[index].m_pPed->bIsDeactivated = true;
	CWorld::Remove(CWorld::Players[index].m_pPed, false);
}

void
CPlayerPed::ReactivatePlayerPed(int32 index)
{
	CWorld::Add(CWorld::Players[index].m_pPed);
	CWorld::Players[index].m_pPed->bIsDeactivated = false;
}

void
CPlayerPed::SetFightStyle()
{
	if (m_pFight)
		GetPlayerFight(this)->SetStyle(this);
}

void
CPlayerPed::SetInitialState()
{
	SetFightStyles();
	m_nDrunkenness = 0;
	m_nFadeDrunkenness = 0;
	CCamera &camera = TheCamera;
	camera.m_mblur.ClearDrunkBlur();
	m_nDrunkCountdown = 0;
	m_bAdrenalineActive = false;
	m_nAdrenalineTime = 0;
	CTimer::SetTimeScale(1.0f);
	SetSeekTarget(nil);
	SetSeekPos(CVector(0.0f, 0.0f, 0.0f));
	SetFleeFrom(nil);
	SetFleeFromPos(CVector(0.0f, 0.0f, 0.0f));
	m_fleeTimer = 0;
	m_objective = OBJECTIVE_NONE;
	m_prevObjective = OBJECTIVE_NONE;
	bCollidesWithEntities = 1;
	SetUsesCollision(true);
	ClearAimFlag();
	ClearLookFlag();
	bIsPointingGunAt = false;
	bFallenDown = false;
	bRenderPedInCar = true;
	if (m_pFire)
		m_pFire->Extinguish();
	RslAnimBlendElementGroupRemoveAllAssociations(GetClump());
	SetPedState(PED_IDLE);
	SetMoveState(PEDMOVE_STILL);
	SetLastPedState(PED_NONE);
	m_animGroup = ASSOCGRP_PLAYER;
	m_fMoveSpeed = 0.0f;
	m_nSelectedWepSlot = 0;
	m_nEvadeAmount = 0;
	m_pEvadingFrom = nil;
	bIsPedDieAnimPlaying = false;
	SetRealMoveAnim();
	m_bCanBeDamaged = true;
	m_pedStats->m_temper = 50;
	m_fWalkAngle = 0.0f;
	if (m_attachedTo && bUsesCollision == false)
		bUsesCollision = true;
	m_attachedTo = nil;
	m_attachWepAmmo = 0;
	m_bFreeAim = 0;
	if (m_pFreeAimTarget == nil) { // an invisible object that is aimed at while no target is locked
		m_pFreeAimTarget = new CObject(gpModelIndices->MI_FREEAIMTARGET, false);
		((CObject *)m_pFreeAimTarget)->ObjectCreatedBy = 5;
		CWorld::Add(m_pFreeAimTarget);
	}
	m_vecLastVehiclePos = CVector(0.0f, 0.0f, 0.0f);
	CMatrix matrix(*this);
	*(CMatrix *)m_pFreeAimTarget = matrix;
	m_pFreeAimTarget->bIsVisible = false;
	m_pFreeAimTarget->bUsesCollision = false;
	m_pFreeAimTarget->bHasPreRenderEffects = false;
	bIsHidden = false;
}

CPad *
GetPadFromPlayer(CPlayerPed *)
{
	return CPad::GetPad(0);
}

// The player kicks a dead ped that lies in front, and stops with it
void
CPlayerPed::SetDeadPedAsOpponent()
{
	if (m_pPointGunAt || !CGame::nastyGame || GetPedState() == PED_DRIVING || InVehicle())
		return;
	if (GetWeaponBit() &
		(WEAPONBIT(GRENADE) | WEAPONBIT(DETONATOR_GRENADE) | WEAPONBIT(TEARGAS) | WEAPONBIT(MOLOTOV) |
			WEAPONBIT(ROCKET)))
		return;
	const CVector &pos = GetPosition();
	float bestDot = 0.0f;
	CPed *nearest = nil;
	float range = SQR(1.5f);
	for (int i = 0; i < m_numNearPeds; i++) {
		CPed *ped = m_nearPeds[i];
		CVector dist;
		dist = ped->GetPosition() - pos;
		float distSq = dist.MagnitudeSqr();
		if (distSq < range) {
			if (!ped->IsDead())
				return;
			dist *= RecipSqrt(distSq);
			float dot = DotProduct(dist, GetForward());
			if (dot > bestDot) {
				bestDot = dot;
				nearest = ped;
			}
		}
	}
	if (GetFight(this)->m_opponent == nil) {
		if (nearest) {
			GetFight(this)->SetOpponent(this, nearest, false);
			GetFight(nearest)->SetOpponent(nearest, this, false);
		}
	} else if (GetFight(this)->m_opponent->IsPed()) {
		CPed *opponent = (CPed *)GetFight(this)->m_opponent;
		if (opponent->IsDead() && GetFight(opponent)->m_opponent == this) {
			GetFight(opponent)->SetOpponent(opponent, nil, false);
			GetFight(this)->SetOpponent(this, nil, false);
		}
	}
}

void
CPlayerPed::ProcessControl()
{
	m_pFight->m_targets.Process();
	if (bIsHidden)
		return;
	if (m_nEvadeAmount != 0)
		--m_nEvadeAmount;
	if (m_nEvadeAmount == 0)
		m_pEvadingFrom = NULL;
	if (m_Wanted.GetWantedLevel() > 0)
		FindNewAttackPoints();
	UpdateMeleeAttackers();
	if (m_pCurrentPhysSurface && m_pCurrentPhysSurface->IsVehicle() &&
		((CVehicle *)m_pCurrentPhysSurface)->GetVehicleType() == VEHICLE_TYPE_BOAT) {
		bTryingToReachDryLand = true;
	} else if (((CTimer::GetFrameCounter() + m_randomSeed) & 0xF) == 0) {
		CVehicle *nearVeh = (CVehicle *)CWorld::TestSphereAgainstWorld(
			GetPosition(), 7.0f, NULL, false, true, false, false, false, false);
		if (nearVeh && nearVeh->GetVehicleType() == VEHICLE_TYPE_BOAT)
			bTryingToReachDryLand = true;
		else
			bTryingToReachDryLand = false;
	}
	if (m_nFadeDrunkenness) {
		if (m_nDrunkenness - 1 <= 0) {
			m_nDrunkenness = 0;
			TheCamera.ClearDrunkBlur();
			m_nFadeDrunkenness = 0;
		} else {
			--m_nDrunkenness;
		}
	}
	if (m_nDrunkenness != 0) {
		TheCamera.SetDrunkBlur(m_nDrunkenness / 255.f);
	}
	CPed::ProcessControl();
	SetNearbyPedsToInteractWithPlayer();
	SetDeadPedAsOpponent();
	if (GetWasPostponed())
		return;
	CPad *padUsed = GetPadFromPlayer(this);
	m_Wanted.Update();
	PruneReferences();
	if (GetWeapon()->m_eWeaponType == WEAPONTYPE_MINIGUN) {
		CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
		AnimationId anim = GetPrimaryFireAnim(weaponInfo);
		CAnimBlendAssociation *fireAnim = GetAnimAssociation(GetClump(), anim);
		if (fireAnim && fireAnim->currentTime - fireAnim->timeStep < weaponInfo->m_fAnimLoopEnd &&
			GetPedState() == PED_ATTACK) {
			if (m_fGunSpinSpeed < 0.45f) {
				m_fGunSpinSpeed += CTimer::GetTimeStep() * 0.013f;
				if (m_fGunSpinSpeed > 0.45f)
					m_fGunSpinSpeed = 0.45f;
			}
			if (padUsed->GetWeapon() && GetWeapon()->m_nAmmoTotal > 0 &&
				fireAnim->currentTime >= weaponInfo->m_fAnimLoopStart) {
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_MINIGUN_ATTACK, 0.0f);
			} else {
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_MINIGUN_2, m_fGunSpinSpeed * (20.f / 9));
			}
		} else {
			if (m_fGunSpinSpeed > 0.0f) {
				if (m_fGunSpinSpeed >= 0.45f) {
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_MINIGUN_3, 0.0f);
				}
				m_fGunSpinSpeed -= CTimer::GetTimeStep() * 0.003f;
				if (m_fGunSpinSpeed < 0.0f)
					m_fGunSpinSpeed = 0.0f;
			}
		}
	}
	if (GetWeapon()->m_eWeaponType == WEAPONTYPE_CHAINSAW && GetPedState() != PED_ATTACK && !InVehicle()) {
		// the sound of the chainsaw depends on the move and on whether the opponent is hit
		if (GetFight(this)->GetFightMove().GetWeapon(this)->m_damage > 0.0f) {
			if (GetFight(this)->m_opponent && GetFight(this)->HasHit(GetFight(this)->m_opponent))
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_CHAINSAW_MADECONTACT, 0.0f);
			else
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_CHAINSAW_ATTACK, 0.0f);
		} else
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_CHAINSAW_IDLE, 0.0f);
	}
	if (!(InVehicle() && m_pMyVehicle && m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_BICYCLE)) {
		if (GetMoveState() != PEDMOVE_RUN && GetMoveState() != PEDMOVE_SPRINT)
			RestoreSprintEnergy(1.0f);
		else if (GetMoveState() == PEDMOVE_RUN)
			RestoreSprintEnergy(0.3f);
	}
	if (GetPedState() == PED_DEAD) {
		ClearWeaponTarget();
		return;
	}
	if (GetPedState() == PED_DIE) {
		ClearWeaponTarget();
		if (CTimer::GetTimeInMilliseconds() > m_bloodyFootprintCountOrDeathTime + 4000)
			SetDead();
		return;
	}
	if (GetPedState() == PED_DRIVING && GetObjective() != OBJECTIVE_LEAVE_CAR) {
		if ((m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_CAR ||
				m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_HELI) &&
			m_pMyVehicle &&
			((CAutomobile *)m_pMyVehicle)->Damage.GetDoorStatus(DOOR_FRONT_LEFT) == DOOR_STATUS_SWINGING) {
			CAnimBlendAssociation *rollDoorAssoc = GetAnimAssociation(GetClump(), ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS);
			if (!(m_pMyVehicle->m_nGettingOutFlags & CAR_DOOR_FLAG_LF) && !rollDoorAssoc &&
				!(rollDoorAssoc = GetAnimAssociation(GetClump(), ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS))
				// These comparisons are wrong, they return int16
				&& (!padUsed ||
					   (padUsed->GetAccelerate() == 0.0f && padUsed->GetSteeringLeftRight() == 0.0f &&
						   padUsed->GetBrake() == 0.0f))) {
				m_pMyVehicle->m_nGettingOutFlags |= CAR_DOOR_FLAG_LF;
				if (m_pMyVehicle->bLowVehicle)
					rollDoorAssoc = AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS);
				else
					rollDoorAssoc = AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS);
				rollDoorAssoc->SetFinishCallback(PedAnimDoorCloseRollingCB, this);
			} else if (rollDoorAssoc && m_pMyVehicle && !m_pMyVehicle->HasNoDoors())
				m_pMyVehicle->ProcessOpenDoor(
					CAR_DOOR_LF, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS, rollDoorAssoc->currentTime);
		}
		return;
	}
	if (GetObjective() == OBJECTIVE_NONE)
		SetMoveState(PEDMOVE_STILL);
	MarkVisiblePeds();
	if (bIsLanding)
		RunningLand(padUsed);
	if (padUsed && padUsed->WeaponJustDown()) {
		eWeaponType playerWeapon = GetWeapon()->m_eWeaponType;
		if (!TheCamera.Using1stPersonWeaponMode() && !GetIsInWater()) {
			if (playerWeapon == WEAPONTYPE_SNIPERRIFLE || playerWeapon == WEAPONTYPE_LASERSCOPE) {
				DMAudio.PlayFrontEndSound(SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM, 0);
			} else if (playerWeapon == WEAPONTYPE_ROCKETLAUNCHER) {
				DMAudio.PlayFrontEndSound(SOUND_WEAPON_ROCKET_SHOT_NO_ZOOM, 0);
			}
		}
	}

	switch (GetPedState()) {
	case PED_ARRESTED:
		if (m_nLastPedState == PED_DRAG_FROM_CAR && GetVehicleAnim())
			BeingDraggedFromCar();
		break;
	case PED_SNIPER_MODE:
		if (m_weapons[m_currentWeapon].m_eWeaponType != WEAPONTYPE_SNIPERRIFLE &&
			m_weapons[m_currentWeapon].m_eWeaponType != WEAPONTYPE_LASERSCOPE) {
			if (padUsed)
				PlayerControlM16(padUsed);
		} else {
			if (padUsed)
				PlayerControlSniper(padUsed);
		}
		if (IsPedInControl() && padUsed)
			ProcessPlayerWeapon(padUsed);
		break;
	case PED_SEEK_ENTITY:
		GetSeekTarget(); // not used
		SetSeekPos(GetSeekTarget()->GetPosition());
		// fall through
	case PED_SEEK_POS:
	case PED_FOLLOW_PATH:
		switch (GetMoveState()) {
		case PEDMOVE_SPRINT: m_fMoveSpeed = 2.5f; break;
		case PEDMOVE_RUN: m_fMoveSpeed = 1.8f; break;
		case PEDMOVE_WALK:
		case PEDMOVE_THROWN: m_fMoveSpeed = 1.0f; break;
		default: m_fMoveSpeed = 0.0f; break;
		}
		SetRealMoveAnim();
		if (Seek()) {
			RestorePreviousState();
			SetMoveState(PEDMOVE_STILL);
		}
		break;
	case PED_SEEK_CAR:
	case PED_SEEK_IN_BOAT: {
		CVector2D dist(GetSeekPos().x - GetPosition().x, GetSeekPos().y - GetPosition().y);
		if (bVehEnterDoorIsBlocked || bKindaStayInSamePlace) {
			m_fMoveSpeed = 0.0f;
		} else {
			m_fMoveSpeed = 2.0f * dist.Magnitude();
			if (m_fMoveSpeed > 2.0f)
				m_fMoveSpeed = 2.0f;
		}
		if (padUsed && !padUsed->ArePlayerControlsDisabled()) {
			if (padUsed->GetTarget() || padUsed->GetLeftStickXJustDown() || padUsed->GetLeftStickYJustDown()) {
				RestorePreviousState();
				if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER ||
					GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
					RestorePreviousObjective();
				}
			}
		}
		ProcessSprint(padUsed);
		SetRealMoveAnim();
		break;
	}
	case PED_FALL:
	case PED_GETUP:
	case PED_ENTER_TRAIN:
	case PED_EXIT_TRAIN:
	case PED_CARJACK:
	case PED_DRAG_FROM_CAR:
	case PED_ENTER_CAR:
	case PED_STEAL_CAR:
	case PED_EXIT_CAR: ClearWeaponTarget(); break;
	case PED_NONE:
	case PED_IDLE:
	case PED_FLEE_POS:
	case PED_FLEE_ENTITY:
	case PED_ATTACK:
	case PED_FIGHT:
	case PED_AIM_GUN:
	case PED_ANSWER_MOBILE:
	case PED_UNK_50:
	case PED_PASSENGER:
		// a passenger with a small machine gun aims out of the vehicle
		if (!m_bFreeAim && GetPedState() == PED_PASSENGER && HasDriveByWeapon(this) && bMayShootFromVehicle) {
			SetPedState(PED_UNK_50);
			StartFreeAim();
			bDriveByAimsAhead = false;
		}
		if (m_bFreeAim && bDriveByAimsAhead) {
			m_pFreeAimTarget->SetPosition(GetInitialFreeAimPosition());
			bDriveByAimsAhead = false;
		}
		if (!m_attachedTo || bForcedFreeAim) {
			if (TheCamera.Using1stPersonWeaponMode()) {
				if (padUsed)
					PlayerControlSniper(padUsed);
			} else if (TheCamera.Cams[0].Using3rdPersonMouseCam()) {
				if (padUsed)
					PlayerControl1stPersonRunAround(padUsed);
			} else if (GetPedState() == PED_FIGHT) {
				if (padUsed) {
					if (unk_23ad18() || GetFight(this)->bIsHolding)
						PlayerControlFighter(padUsed);
					else
						PlayerControlZelda(padUsed);
				}
			} else if (m_bFreeAim &&
				(GetPedState() == PED_AIM_GUN || GetPedState() == PED_ATTACK || GetPedState() == PED_PASSENGER ||
					GetPedState() == PED_UNK_50 ||
					REPLAY(WalksWhileAiming(this) ||) GetPedState() == PED_IDLE && bForcedFreeAim && m_attachedTo &&
						(GetWeapon()->m_eWeaponState == WEAPONSTATE_RELOADING ||
							GetWeapon()->m_eWeaponState == WEAPONSTATE_READY))) {
				if (padUsed)
					PlayerControlFreeAim(padUsed);
			} else if (padUsed && GetPedState() != PED_PASSENGER) {
				PlayerControlZelda(padUsed);
			}
		}
		if ((GetPedState() == PED_UNK_50 || IsPedInControl() && GetPedState() != PED_ANSWER_MOBILE) && padUsed)
			ProcessPlayerWeapon(padUsed);
		break;
	case PED_UNK_44:
		if (padUsed)
			PlayerControlZelda(padUsed);
		break;
	case PED_JUMP:
		if (padUsed)
			PlayerControlZelda(padUsed);
		if (bIsInTheAir) {
			CAnimBlendAssociation *assoc = GetAnimAssociation(GetClump(), 136);
			if (assoc && assoc->currentTime >= assoc->hierarchy->totalLength)
				BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_FALL_GLIDE, 1.0f);
		}
		if (bIsLanding)
			break;
		return;
	default: break;
	}
	if (padUsed && (IsPedShootable() || GetPedState() == PED_UNK_50) && GetPedState() != PED_ANSWER_MOBILE) {
		ProcessWeaponSwitch(padUsed);
		GetWeapon()->Update(m_audioEntityId, this);
	}
	ProcessAnimGroups();
	if (padUsed) {
		if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FOLLOWPED &&
			TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking == LOOKING_BEHIND) {
			m_lookTimer = 0;
			float camAngle =
				Atan2(-TheCamera.Cams[TheCamera.ActiveCam].Front.x, TheCamera.Cams[TheCamera.ActiveCam].Front.y);
			camAngle = CGeneral::LimitRadianAngle(camAngle);
			float angleBetweenPlayerAndCam = Abs(camAngle - m_fRotationCur);
			if (GetPedState() == PED_ATTACK || GetPedState() == PED_FIGHT || GetPedState() == PED_ENTER_CAR ||
				GetPedState() == PED_EXIT_CAR) {
				ClearLookFlag();
			} else if (angleBetweenPlayerAndCam > DEGTORAD(30.0f) && angleBetweenPlayerAndCam < DEGTORAD(330.0f)) {
				if (angleBetweenPlayerAndCam > DEGTORAD(150.0f) && angleBetweenPlayerAndCam < DEGTORAD(210.0f)) {
					float rightTurnAngle = CGeneral::LimitRadianAngle(m_fRotationCur - DEGTORAD(150.0f));
					float leftTurnAngle = CGeneral::LimitRadianAngle(m_fRotationCur + DEGTORAD(150.0f));
					if (m_fLookDirection == 999999.0f)
						camAngle = rightTurnAngle;
					else if (Abs(rightTurnAngle - m_fLookDirection) < Abs(leftTurnAngle - m_fLookDirection))
						camAngle = rightTurnAngle;
					else
						camAngle = leftTurnAngle;
				}
				SetLookFlag(camAngle, true, false);
				SetLookTimer(CTimer::GetTimeStepInMilliseconds() * 5.0f);
			} else {
				ClearLookFlag();
			}
		}
	}
	if (GetMoveState() == PEDMOVE_SPRINT && bIsLooking) {
		ClearLookFlag();
		SetLookTimer(250);
	}
	CVector2D speed;
	speed = CVector2D(m_vecMoveSpeed);
	if (speed.Magnitude() < 0.1f) {
		if (m_nSpeedTimer == 0) {
			m_nSpeedTimer = CTimer::GetTimeInMilliseconds() + 500;
		} else if (m_nSpeedTimer < CTimer::GetTimeInMilliseconds()) {
			m_bSpeedTimerFlag = true;
		}
	} else {
		m_nSpeedTimer = 0;
		m_bSpeedTimerFlag = false;
	}
	if (bDontAllowWeaponChange && this == FindPlayerPed()) {
		if (!CPad::GetPad(0)->GetTarget())
			bDontAllowWeaponChange = false;
	}
	if (GetPedState() != PED_SNIPER_MODE &&
		(GetWeapon()->m_eWeaponState == WEAPONSTATE_FIRING || GetPedState() == PED_ATTACK))
		m_nPadDownPressedInMilliseconds = CTimer::GetTimeInMilliseconds();
	if (bIsVisible == 0)
		UpdateRslTAnim();
}

void
CPlayerPed::ReApplyMoveAnims()
{
	AnimationId moveAnims[] = { ANIM_STD_WALK, ANIM_STD_RUN, ANIM_STD_RUNFAST, ANIM_STD_FIGHT_IDLE, ANIM_STD_IDLE,
		ANIM_STD_STARTWALK };
	for (int i = 0; i < 6; i++) {
		CAnimBlendAssociation *curMoveAssoc = GetAnimAssociation(GetClump(), moveAnims[i]);
		if (curMoveAssoc) {
			if (m_animGroup != ASSOCGRP_STD && moveAnims[i] == ANIM_STD_FIGHT_IDLE)
				continue;
			CAnimBlendAssociation *groupAssoc = CAnimManager::Instance()->GetAnimAssociation(m_animGroup, moveAnims[i]);
			if (CGeneral::faststrcmp(curMoveAssoc->hierarchy->name, groupAssoc->hierarchy->name)) {
				CAnimBlendAssociation *newMoveAssoc = AddAnimation(GetClump(), m_animGroup, moveAnims[i]);
				newMoveAssoc->blendDelta = curMoveAssoc->blendDelta;
				newMoveAssoc->blendAmount = curMoveAssoc->blendAmount;
				curMoveAssoc->blendDelta = -1000.0f;
				curMoveAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
		}
	}
}

void
CPlayerPed::SetRealMoveAnim()
{
	if (IsPlayingFullSwimAnim())
		return;
	if (m_nStandStillFrames) {
		m_fMoveSpeed = 0.0f;
		m_nStandStillFrames--;
	}
	bool walkStartDone = false;
	CAnimBlendAssociation *curWalkAssoc = GetAnimAssociation(GetClump(), ANIM_STD_WALK);
	CAnimBlendAssociation *curRunAssoc = GetAnimAssociation(GetClump(), ANIM_STD_RUN);
	CAnimBlendAssociation *curSprintAssoc = GetAnimAssociation(GetClump(), ANIM_STD_RUNFAST);
	CAnimBlendAssociation *curWalkStartAssoc = GetAnimAssociation(GetClump(), ANIM_STD_STARTWALK);
	CAnimBlendAssociation *curIdleAssoc = GetAnimAssociation(GetClump(), ANIM_STD_IDLE);
	if (curWalkStartAssoc)
		walkStartDone = !curWalkStartAssoc->IsRunning();
	if (!curIdleAssoc)
		curIdleAssoc = GetAnimAssociation(GetClump(), ANIM_STD_FIGHT_IDLE);
	CAnimBlendAssociation *curRunStopAssoc = GetAnimAssociation(GetClump(), ANIM_STD_RUNSTOP1);
	CAnimBlendAssociation *curRunStopRAssoc = GetAnimAssociation(GetClump(), ANIM_STD_RUNSTOP2);
	if (bResetWalkAnims) {
		if (curWalkAssoc)
			curWalkAssoc->SetCurrentTime(0.0f);
		if (curRunAssoc)
			curRunAssoc->SetCurrentTime(0.0f);
		if (curSprintAssoc)
			curSprintAssoc->SetCurrentTime(0.0f);
		bResetWalkAnims = false;
	}
	if (!curIdleAssoc)
		curIdleAssoc = GetAnimAssociation(GetClump(), ANIM_STD_IDLE_TIRED);
	if (!curIdleAssoc)
		curIdleAssoc = GetAnimAssociation(GetClump(), ANIM_MELEE_IDLE_FIGHTMODE);

	bool moving = false;
	if (!((curRunStopAssoc && curRunStopAssoc->IsRunning()) || (curRunStopRAssoc && curRunStopRAssoc->IsRunning()))) {
		if (curRunStopAssoc && curRunStopAssoc->blendDelta >= 0.0f ||
			curRunStopRAssoc && curRunStopRAssoc->blendDelta >= 0.0f) {
			if (curRunStopAssoc) {
				curRunStopAssoc->flags |= ASSOC_DELETEFADEDOUT;
				curRunStopAssoc->blendAmount = 1.0f;
				curRunStopAssoc->blendDelta = -8.0f;
			} else if (curRunStopRAssoc) {
				curRunStopRAssoc->flags |= ASSOC_DELETEFADEDOUT;
				curRunStopRAssoc->blendAmount = 1.0f;
				curRunStopRAssoc->blendDelta = -8.0f;
			}
			RestoreHeadingRate();
			if (!curIdleAssoc) {
				bool tired = m_fCurrentStamina < 0.0f && !bIsAimingGun &&
					!CWorld::TestSphereAgainstWorld(
						GetPosition(), 0.5f, nil, true, false, false, false, false, false) &&
					!bIsInWater;
				if (tired)
					curIdleAssoc = BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_TIRED, 8.0f);
				else
					curIdleAssoc = BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 8.0f);
				m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(2500, 4000);
			}
			curIdleAssoc->blendAmount = 0.0f;
			curIdleAssoc->blendDelta = 8.0f;
		} else if (m_fMoveSpeed == 0.0f && !curSprintAssoc) {
			if (!curIdleAssoc) {
				bool tired = m_fCurrentStamina < 0.0f && !bIsAimingGun &&
					!CWorld::TestSphereAgainstWorld(
						GetPosition(), 0.5f, nil, true, false, false, false, false, false) &&
					!bIsInWater && GetPedState() != PED_FIGHT;
				if (tired)
					curIdleAssoc = BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_TIRED, 4.0f);
				else
					curIdleAssoc = BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 4.0f);
				m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(2500, 4000);
			}
			if ((m_fCurrentStamina > 0.0f || bIsAimingGun) && curIdleAssoc->animId == ANIM_STD_IDLE_TIRED) {
				curIdleAssoc = BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 4.0f);
			} else if (GetPedState() != PED_FIGHT) {
				bool tired = m_fCurrentStamina < 0.0f && !bIsAimingGun && curIdleAssoc->animId != ANIM_STD_IDLE_TIRED &&
					!CWorld::TestSphereAgainstWorld(
						GetPosition(), 0.5f, nil, true, false, false, false, false, false) &&
					!bIsInWater;
				if (tired)
					curIdleAssoc = BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_TIRED, 4.0f);
				else if ((GetIsInWater() ? curIdleAssoc->animId != ANIM_SWIM_IDLE
										 : curIdleAssoc->animId != ANIM_STD_IDLE) ||
					GetPedState() == PED_FIGHT && curIdleAssoc->animId != ANIM_STD_FIGHT_IDLE)
					curIdleAssoc = BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 4.0f);
			}
			SetMoveState(PEDMOVE_STILL);
			// a start of a walk that has not begun to fade is followed by the walk at once
			if (curWalkStartAssoc && curWalkStartAssoc->blendDelta == 0.0f && curWalkStartAssoc->blendAmount == 1.0f &&
				curIdleAssoc && curIdleAssoc->blendAmount == 0.0f && curIdleAssoc->blendDelta == 0.0f)
				moving = true;
		} else
			moving = true;
	}

	if (moving) {
		if (curIdleAssoc) {
			if (!curWalkStartAssoc) {
				curWalkStartAssoc = AddAnimation(GetClump(), m_animGroup, ANIM_STD_STARTWALK);
			} else {
				curWalkStartAssoc->blendAmount = 1.0f;
				curWalkStartAssoc->blendDelta = 0.0f;
			}
			if (curWalkAssoc)
				curWalkAssoc->SetCurrentTime(0.0f);
			if (curRunAssoc)
				curRunAssoc->SetCurrentTime(0.0f);
			curIdleAssoc->Remove();
			curIdleAssoc = GetAnimAssociation(GetClump(), ANIM_STD_IDLE_TIRED);
			if (!curIdleAssoc)
				curIdleAssoc = GetAnimAssociation(GetClump(), ANIM_MELEE_IDLE_FIGHTMODE);
			if (curIdleAssoc)
				curIdleAssoc->Remove();
			delete curSprintAssoc;
			curSprintAssoc = nil;
			SetMoveState(PEDMOVE_WALK);
		}
		if (curRunStopAssoc) {
			delete curRunStopAssoc;
			RestoreHeadingRate();
		}
		if (curRunStopRAssoc) {
			delete curRunStopRAssoc;
			RestoreHeadingRate();
		}
		if (!curWalkAssoc) {
			curWalkAssoc = AddAnimation(GetClump(), m_animGroup, ANIM_STD_WALK);
			curWalkAssoc->blendAmount = 0.0f;
		}
		if (!curRunAssoc) {
			curRunAssoc = AddAnimation(GetClump(), m_animGroup, ANIM_STD_RUN);
			curRunAssoc->blendAmount = 0.0f;
		}
		if (walkStartDone) {
			delete curWalkStartAssoc;
			curWalkStartAssoc = nil;
			curWalkAssoc->SetRun();
			curRunAssoc->SetRun();
		}
		if (GetMoveState() == PEDMOVE_SPRINT) {
			if (m_fCurrentStamina < 0.0f &&
				(m_fCurrentStamina <= -100.0f || !curSprintAssoc || curSprintAssoc->blendDelta < 0.0f))
				SetMoveState(PEDMOVE_STILL);
			if (curWalkStartAssoc)
				SetMoveState(PEDMOVE_STILL);
		}
		if (curSprintAssoc && (GetMoveState() != PEDMOVE_SPRINT || m_fMoveSpeed < 0.4f)) {
			// Stop sprinting in various conditions
			if (curSprintAssoc->blendAmount == 0.0f) {
				curSprintAssoc->blendDelta = -1000.0f;
				curSprintAssoc->flags |= ASSOC_DELETEFADEDOUT;
			} else if (curSprintAssoc->blendDelta < 0.0f && curSprintAssoc->blendAmount < 0.8f) {
				if (m_fMoveSpeed < 1.0f) {
					curSprintAssoc->blendDelta = -8.0f;
					curRunAssoc->blendDelta = 8.0f;
				}
			} else if (m_fMoveSpeed < 0.4f) {
				if (curSprintAssoc->currentTime / curSprintAssoc->hierarchy->totalLength < 0.5f) {
					curRunStopAssoc = AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_RUNSTOP1);
					curRunStopAssoc->blendAmount = 1.0f;
					curRunStopAssoc->SetDeleteCallback(RestoreHeadingRateCB, this);
				} else {
					curRunStopRAssoc = AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_RUNSTOP2);
					curRunStopRAssoc->blendAmount = 1.0f;
					curRunStopRAssoc->SetDeleteCallback(RestoreHeadingRateCB, this);
				}
				m_headingRate = 0.0f;
				curSprintAssoc->blendDelta = -1000.0f;
				curSprintAssoc->flags |= ASSOC_DELETEFADEDOUT;
				curWalkAssoc->ClearFlags(ASSOC_RUNNING);
				curRunAssoc->ClearFlags(ASSOC_RUNNING);
				curWalkAssoc->blendAmount = 0.0f;
				curRunAssoc->blendAmount = 0.0f;
				curWalkAssoc->blendDelta = 0.0f;
				curRunAssoc->blendDelta = 0.0f;
			} else if (curSprintAssoc->blendDelta >= 0.0f) {
				// Stop sprinting when tired
				curSprintAssoc->flags |= ASSOC_DELETEFADEDOUT;
				curSprintAssoc->blendDelta = -1.0f;
				curRunAssoc->blendDelta = 1.0f;
			}
		} else if (curWalkStartAssoc) {
			// Walk start and walk/run shouldn't run at the same time
			curWalkAssoc->ClearFlags(ASSOC_RUNNING);
			curRunAssoc->ClearFlags(ASSOC_RUNNING);
			curWalkAssoc->blendAmount = 0.0f;
			curRunAssoc->blendAmount = 0.0f;
		} else if (GetMoveState() == PEDMOVE_SPRINT) {
			if (!curSprintAssoc) {
				// Transition between run-sprint
				curWalkAssoc->blendAmount = 0.0f;
				curRunAssoc->blendAmount = 1.0f;
				curSprintAssoc = BlendAnimation(GetClump(), m_animGroup, ANIM_STD_RUNFAST, 2.0f);
			} else if (curSprintAssoc->blendDelta < 0.0f) {
				curSprintAssoc->blendDelta = 2.0f;
				curRunAssoc->blendDelta = -2.0f;
			}
			UseSprintEnergy();
		} else {
			if (m_fMoveSpeed < 1.0f) {
				curWalkAssoc->blendAmount = 1.0f;
				curRunAssoc->blendAmount = 0.0f;
				curWalkAssoc->blendDelta = 0.0f;
				curRunAssoc->blendDelta = 0.0f;
				SetMoveState(PEDMOVE_WALK);
			} else if (m_fMoveSpeed < 2.0f) {
				curWalkAssoc->blendAmount = 2.0f - m_fMoveSpeed;
				curRunAssoc->blendAmount = m_fMoveSpeed - 1.0f;
				curWalkAssoc->blendDelta = 0.0f;
				curRunAssoc->blendDelta = 0.0f;
				SetMoveState(PEDMOVE_RUN);
			} else {
				curWalkAssoc->blendAmount = 0.0f;
				curRunAssoc->blendAmount = 1.0f;
				curWalkAssoc->blendDelta = 0.0f;
				curRunAssoc->blendDelta = 0.0f;
				SetMoveState(PEDMOVE_RUN);
			}
		}
	}
	if (m_bAdrenalineActive) {
		if (m_nAdrenalineTime < CTimer::GetTimeInMilliseconds()) {
			m_bAdrenalineActive = false;
			CTimer::SetTimeScale(1.0f);
			if (curWalkStartAssoc)
				curWalkStartAssoc->speed = 1.0f;
			if (curWalkAssoc)
				curWalkAssoc->speed = 1.0f;
			if (curRunAssoc)
				curRunAssoc->speed = 1.0f;
			if (curSprintAssoc)
				curSprintAssoc->speed = 1.0f;
		} else {
			CTimer::SetTimeScale(1.0f / 3);
			if (curWalkStartAssoc)
				curWalkStartAssoc->speed = 2.0f;
			if (curWalkAssoc)
				curWalkAssoc->speed = 2.0f;
			if (curRunAssoc)
				curRunAssoc->speed = 2.0f;
			if (curSprintAssoc)
				curSprintAssoc->speed = 2.0f;
		}
	} else if (curSprintAssoc) {
		if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FIXED) {
			curSprintAssoc->speed = 0.7f;
		} else
			curSprintAssoc->speed = 1.0f;
	}
}

void
CPlayerPed::UseSprintEnergy()
{
	if (m_fCurrentStamina > -100.0f && !CWorld::Players[CWorld::PlayerInFocus].m_bInfiniteSprint &&
		!m_bAdrenalineActive) {
		m_fCurrentStamina = m_fCurrentStamina - CTimer::GetTimeStep() * 0.5f;
		m_fStaminaProgress = m_fStaminaProgress + CTimer::GetTimeStep() * 0.5f;
	}
	if (m_fStaminaProgress >= 500.0f) {
		m_fStaminaProgress = 0.0f;
		if (m_fMaxStamina < 2000.0f)
			m_fMaxStamina += 10.0f;
	}
}

void
CPlayerPed::RestoreSprintEnergy(float restoreSpeed)
{
	int32 drunk = CSpecialFX::DrunkLevel;
	if (drunk) // drunk: the energy comes back more slowly
		restoreSpeed /= drunk * 5.0f;
	if (m_fCurrentStamina < m_fMaxStamina)
		m_fCurrentStamina += restoreSpeed * CTimer::GetTimeStep() * 0.5f;
}

float
CPlayerPed::DoWeaponSmoothSpray()
{
	if (GetPedState() == PED_ATTACK && !m_pPointGunAt) {
		CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
		switch (GetWeapon()->m_eWeaponType) {
		case WEAPONTYPE_PYTHON:
		case WEAPONTYPE_SHOTGUN:
		case WEAPONTYPE_SPAS12_SHOTGUN:
		case WEAPONTYPE_STUBBY_SHOTGUN:
		case WEAPONTYPE_UZI:
		case WEAPONTYPE_MP5:
		case WEAPONTYPE_M4:
		case WEAPONTYPE_RUGER: return Quotient(PI, 112.0f);
		case WEAPONTYPE_M60:
		case WEAPONTYPE_MINIGUN:
		case WEAPONTYPE_HELICANNON: return PI / 176.0f;
		case WEAPONTYPE_CHAINSAW:
			if (GetMeleeStartAnim(weaponInfo) &&
				GetAnimAssociation((RslElementGroup *)m_rslObject, GetMeleeStartAnim(weaponInfo)))
				return PI / 128.0f;
			if (GetFireAnimGround(weaponInfo, false) &&
				GetAnimAssociation((RslElementGroup *)m_rslObject, GetFireAnimGround(weaponInfo, false)))
				return PI / 176.0f;
			// fall through
		case WEAPONTYPE_FLAMETHROWER: return PI / 80.0f;
		case WEAPONTYPE_GOLFCLUB:
		case WEAPONTYPE_NIGHTSTICK:
		case WEAPONTYPE_BASEBALLBAT:
			if (GetFireAnimGround(weaponInfo, false) &&
				GetAnimAssociation((RslElementGroup *)m_rslObject, GetFireAnimGround(weaponInfo, false)))
				return PI / 176.0f;
			return -1.0f;
		default: return -1.0f;
		}
	} else if (bIsDucking)
		return Quotient(PI, 112.0f);
	else
		return -1.0f;
}

void
CPlayerPed::PlayerControlZelda(CPad *padUsed)
{
	float smoothSprayRate = DoWeaponSmoothSpray();
	float camOrientation = TheCamera.Orientation;
	float leftRight = padUsed->GetPedWalkLeftRight();
	float upDown = padUsed->GetPedWalkUpDown();
	float padMoveInGameUnit;
	bool smoothSprayWithoutMove = false;

	if (MovementDisabledBecauseOfTargeting()) {
		upDown = 0.0f;
		leftRight = 0.0f;
	}

	CVector2D padMove(leftRight, upDown);
	if (smoothSprayRate > 0.0f && upDown > 0.0f) {
		padMove.x = 0.0f;
		padMove.y = 0.0f;
		padMoveInGameUnit = 0.0f;
		smoothSprayWithoutMove = true;
	} else {
		padMoveInGameUnit = padMove.Magnitude() / PAD_MOVE_TO_GAME_WORLD_MOVE;
	}

	if (padMoveInGameUnit > 0.0f || smoothSprayWithoutMove) {
		if (bSkipsOnePadMove) {
			bSkipsOnePadMove = false;
			return;
		}
		float padHeading = CGeneral::GetRadianAngleBetweenPoints(0.0f, 0.0f, -leftRight, upDown);
		float neededTurn = CGeneral::LimitRadianAngle(padHeading - camOrientation);
		if (smoothSprayRate > 0.0f) {
			float turnRate = smoothSprayRate / 128.0f;
			m_fRotationDest = m_fRotationCur - leftRight * turnRate * CTimer::GetTimeStep();
		} else
			m_fRotationDest = neededTurn;

		float maxAcc = 0.07f * CTimer::GetTimeStep();
		if (padMoveInGameUnit - m_fMoveSpeed > maxAcc)
			m_fMoveSpeed += maxAcc;
		else
			m_fMoveSpeed = padMoveInGameUnit;
	} else {
		m_fMoveSpeed = 0.0f;
	}

	if (Jumping()) {
		if (bIsInTheAir) {
			if (bUsesCollision && !bHitSteepSlope && (!bHitSomethingLastFrame || m_vecDamageNormal.z > 0.6f) &&
				m_fDistanceTravelled < CTimer::GetTimeStep() * 0.02f && m_vecMoveSpeed.MagnitudeSqr() < SQR(0.1f)) {
				// 0.9999956: to degrees and back with rounded constants (Vice City has RADTODEG and DEGTORAD here)
				CVector force;
				force.x = -sinf(m_fRotationCur * 0.9999956f) * 3.0f;
				force.y = cosf(m_fRotationCur * 0.9999956f) * 3.0f;
				force.z = 0.05f;
				ApplyMoveForce(force.x, force.y, force.z);
			}
		} else if (bIsLanding) {
			m_fMoveSpeed = 0.0f;
		}
	}

	if (GetPedState() == PED_ANSWER_MOBILE) {
		SetRealMoveAnim();
		return;
	}

	ProcessSprint(padUsed);
	if (!unk_23ad18() && gpFightMoves->IsIdle(this))
		SetRealMoveAnim();
	DoJumpingStuff(padUsed);

	// the player does not leave the map
	CVector speed = GetMoveSpeed();
	float distance;
	speed.x = MinF(speed.x, (1550.0f - GetPosition().x) * 0.01f);
	distance = (-2100.0f - GetPosition().x);
	speed.x = MaxF(speed.x, distance * 0.01f);
	speed.y = MinF(speed.y, (1900.0f - GetPosition().y) * 0.01f);
	distance = (-1900.0f - GetPosition().y);
	speed.y = MaxF(speed.y, distance * 0.01f);
	SetMoveSpeed(speed);
	if (GetPedState() == PED_IDLE)
		PlayIdleAnimations(padUsed);
}

void
CPlayerPed::DoJumpingStuff(CPad *padUsed)
{
	if (GetFreeAim() || GetPedState() == PED_FIGHT)
		return;
	bool inWater = GetIsInWater();
	if (!bIsInTheAir &&
		(!CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_HEAVY) || GetIsInWater()) &&
		padUsed->JumpJustDown() && !Jumping()) {
		ClearAttack();
		ClearWeaponTarget();
		if (m_nEvadeAmount != 0 && m_pEvadingFrom) {
			SetEvasiveDive((CPhysical *)m_pEvadingFrom, 1);
			m_nEvadeAmount = 0;
			m_pEvadingFrom = NULL;
		} else {
			bool canJump = true;
			if (inWater) {
				sLedge ledge;
				FindLedge(&ledge);
				if (!ledge.found)
					canJump = false;
			}
			if (canJump)
				SetJump();
		}
	}
}

void
CPlayerPed::PlayIdleAnimations(CPad *padUsed)
{
	CAnimBlendAssociation *assoc;

	if (TheCamera.m_WideScreenOn || bIsDucking) {
		padUsed->LastTimeTouched = CTimer::GetTimeInMilliseconds();
		return;
	}

	struct animAndGroup {
		AnimationId animId;
		AssocGroupId groupId;
	};
	const animAndGroup idleAnims[] = {
		{ ANIM_PLAYER_IDLE1, ASSOCGRP_PLAYER_IDLE },
		{ ANIM_PLAYER_IDLE2, ASSOCGRP_PLAYER_IDLE },
		{ ANIM_PLAYER_IDLE3, ASSOCGRP_PLAYER_IDLE },
		{ ANIM_PLAYER_IDLE4, ASSOCGRP_PLAYER_IDLE },
		{ ANIM_STD_XPRESS_SCRATCH, ASSOCGRP_STD },
	};
	static int32 lastTime = 0;
	static int32 lastAnim = -1;

	CAnimBlock *idleAnimBlock = &CAnimManager::Instance()->data->animBlocks[idleAnimBlockIndex];
	int32 sinceLastInput = padUsed->InputHowLongAgo();
	bool hasIdleAnim = false;
	int32 weaponType = WEAPONTYPE_UNARMED;
	if (GetWeapon())
		weaponType = GetWeapon()->m_eWeaponType;
	if (sinceLastInput > 30000 &&
		(weaponType == WEAPONTYPE_UNARMED || weaponType == WEAPONTYPE_BRASSKNUCKLE ||
			weaponType == WEAPONTYPE_GRENADE || weaponType == WEAPONTYPE_DETONATOR_GRENADE ||
			weaponType == WEAPONTYPE_LANDMINE)) {
		CStreaming::RequestAnim(idleAnimBlockIndex, STREAMFLAGS_DONT_REMOVE);
		if (idleAnimBlock->isLoaded) {
			for (assoc = RslAnimBlendElementGroupGetFirstAssociation(GetClump()); assoc; assoc = assoc->next) {
				CAnimBlendTree *hierarchy = assoc->hierarchy;
				int index = hierarchy - CAnimManager::Instance()->data->trees;
				int firstIdle = idleAnimBlock->firstIndex;
				if (index < firstIdle || index >= firstIdle + idleAnimBlock->numAnims)
					continue;
				hasIdleAnim = true;
				break;
			}
			if (!hasIdleAnim && !bIsLooking && !bIsRestoringLook && sinceLastInput - lastTime > 25000) {
				if (!bIsInWater) {
					int anim;
					int i = 0;
					do
						anim = CGeneral::GetRandomNumberInRange(0, 5);
					while (lastAnim == anim && i++ < 10);
					assoc = BlendAnimation(GetClump(), idleAnims[anim].groupId, idleAnims[anim].animId, 8.0f);
					assoc->flags |= ASSOC_IDLE;
					lastAnim = anim;
				}
				lastTime = sinceLastInput;
			}
		}
	} else {
		if (idleAnimBlock->isLoaded) {
			for (assoc = RslAnimBlendElementGroupGetFirstAssociation(GetClump()); assoc; assoc = assoc->next) {
				if (assoc->flags & ASSOC_IDLE) {
					hasIdleAnim = true;
					assoc->blendDelta = -8.0f;
				}
			}
			if (!hasIdleAnim) {
				CStreaming::RemoveAnim(idleAnimBlockIndex);
			}
		} else
			lastTime = 0;
	}
}

void
CPlayerPed::PlayerControlFighter(CPad *padUsed)
{
	float leftRight = padUsed->GetPedWalkLeftRight();
	float upDown = padUsed->GetPedWalkUpDown();
	float padHeading = CGeneral::GetAngleBetweenPoints(0.0f, 0.0f, -leftRight, upDown);
	float padMove = CVector2D(leftRight, upDown).Magnitude();
	if (padMove > 0.0f) {
		m_fRotationDest = DEGTORAD(padHeading) - TheCamera.Orientation;
		if (padUsed->GetSprint() && padMove > (1 * PAD_MOVE_TO_GAME_WORLD_MOVE))
			bIsAttacking = false;
	}
	if (GetFight(this)->GetMove() == gpFightMoves->m_special[SPECIALMOVE_IDLE]) {
		if ((!CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_HEAVY) || GetIsInWater()) &&
			padUsed->JumpJustDown()) {
			if (m_nEvadeAmount != 0 && m_pEvadingFrom) {
				SetEvasiveDive((CPhysical *)m_pEvadingFrom, 1);
				m_nEvadeAmount = 0;
				m_pEvadingFrom = nil;
			} else {
				bool canJump = true;
				if (bIsInWater) {
					sLedge ledge;
					FindLedge(&ledge);
					if (!ledge.found)
						canJump = false;
				}
				if (canJump)
					SetJump();
			}
		}
	}
}

void
CPlayerPed::ProcessSprint(CPad *padUsed)
{
	if (!CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_HEAVY) && padUsed->GetSprint() &&
		!(m_pCurrentPhysSurface && ((CPhysical *)m_pCurrentPhysSurface)->bInfiniteMass &&
			!((CPhysical *)m_pCurrentPhysSurface)->m_phy_flagA08) &&
		!bIsDrowning)
		SetMoveState(PEDMOVE_SPRINT);
}

void
CPlayerPed::PlayerControl1stPersonRunAround(CPad *padUsed)
{
	float camOrientation = TheCamera.Orientation;
	float leftRight = padUsed->GetPedWalkLeftRight();
	float moveSpeed = 0.0f;
	float upDown = padUsed->GetPedWalkUpDown();
	float padMoveInGameUnit = CVector2D(leftRight, upDown).Magnitude() / PAD_MOVE_TO_GAME_WORLD_MOVE;
	if (padMoveInGameUnit > moveSpeed) {
		m_fRotationDest = CGeneral::LimitRadianAngle(-camOrientation);
		float maxAcc = 0.07f * CTimer::GetTimeStep();
		if (padMoveInGameUnit - m_fMoveSpeed > maxAcc)
			m_fMoveSpeed += maxAcc;
		else
			m_fMoveSpeed = padMoveInGameUnit;
	} else {
		m_fMoveSpeed = moveSpeed;
	}
	if (Jumping()) {
		if (bIsInTheAir) {
			if (bUsesCollision && !bHitSteepSlope && (!bHitSomethingLastFrame || m_vecDamageNormal.z > 0.6f) &&
				m_fDistanceTravelled < CTimer::GetTimeStep() * 0.02f && m_vecMoveSpeed.MagnitudeSqr() < SQR(0.1f)) {
				// 0.9999956: to degrees and back with rounded constants (Vice City has RADTODEG and DEGTORAD here)
				CVector force;
				force.x = -sinf(m_fRotationCur * 0.9999956f) * 3.0f;
				force.y = cosf(m_fRotationCur * 0.9999956f) * 3.0f;
				force.z = 0.05f;
				ApplyMoveForce(force.x, force.y, force.z);
			}
		} else if (bIsLanding) {
			m_fMoveSpeed = 0.0f;
		}
	}
	ProcessSprint(padUsed);
	if (GetPedState() != PED_FIGHT && gpFightMoves->IsIdle(this))
		SetRealMoveAnim();
	DoJumpingStuff(padUsed);
}

void
CPlayerPed::PlayerControlSniper(CPad *padUsed)
{
	ProcessWeaponSwitch(padUsed);

	if (padUsed->DuckJustDown() && !bIsDucking && GetMoveState() != PEDMOVE_SPRINT) {
		bCrouchWhenShooting = true;
		SetDuck(60000, true);
	} else if (bIsDucking && (padUsed->DuckJustDown() || GetMoveState() == PEDMOVE_SPRINT)) {
		ClearDuck(true);
		bCrouchWhenShooting = false;
	}

	if (!padUsed->GetTarget() && !m_attachedTo && !bForcedFreeAim) {
		RestorePreviousState();
		TheCamera.ClearPlayerWeaponMode();
		return;
	}

	if (GetWeapon()->m_eWeaponType != WEAPONTYPE_CAMERA) {
		int firingRate = GetWeapon()->m_eWeaponType == WEAPONTYPE_LASERSCOPE ? 333 : 266;
		if (padUsed->WeaponJustDown() && CTimer::GetTimeInMilliseconds() > GetWeapon()->m_nTimer &&
			GetWeapon()->HasWeaponAmmoToBeUsed()) {
			CVector firePos(0.0f, 0.0f, 0.6f);
			firePos = GetMatrix() * firePos;
			GetWeapon()->Fire(this, &firePos);
			m_nPadDownPressedInMilliseconds = CTimer::GetTimeInMilliseconds();
		} else if (CTimer::GetTimeInMilliseconds() > m_nPadDownPressedInMilliseconds + firingRate &&
			CTimer::GetTimeInMilliseconds() - fptoui(CTimer::GetTimeStepInMillisecondsF()) <
				m_nPadDownPressedInMilliseconds + firingRate)
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_AK47_BULLET_ECHO, GetWeapon()->m_eWeaponType);
		else if (padUsed->WeaponJustDown() && CTimer::GetTimeInMilliseconds() > GetWeapon()->m_nTimer &&
			!GetWeapon()->HasWeaponAmmoToBeUsed())
			DMAudio.PlayFrontEndSound(SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM, 0);
		GetWeapon()->Update(m_audioEntityId, NULL);
	}
}

void
CPlayerPed::PlayerControlM16(CPad *padUsed)
{
	ProcessWeaponSwitch(padUsed);

	if (padUsed->DuckJustDown() && !bIsDucking && GetMoveState() != PEDMOVE_SPRINT) {
		bCrouchWhenShooting = true;
		SetDuck(60000, true);
	} else if (bIsDucking && (padUsed->DuckJustDown() || GetMoveState() == PEDMOVE_SPRINT)) {
		ClearDuck(true);
		bCrouchWhenShooting = false;
	}

	if (!padUsed->GetTarget() && !m_attachedTo && !bForcedFreeAim) {
		RestorePreviousState();
		TheCamera.ClearPlayerWeaponMode();
	}

	if (GetWeapon()->m_eWeaponType != WEAPONTYPE_CAMERA) {
		if (padUsed->GetWeapon() && CTimer::GetTimeInMilliseconds() > GetWeapon()->m_nTimer) {
			if (GetWeapon()->m_eWeaponState == WEAPONSTATE_OUT_OF_AMMO || GetFight(this)->bIsHeld ||
				GetFight(this)->IsInShovedFall() || GetFight(this)->GetFightMove().CannotBeInterrupted() ||
				GetPedState() == PED_FALL || GetPedState() == PED_GETUP) {
				DMAudio.PlayFrontEndSound(SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM, 0);
				GetWeapon()->m_nTimer = CTimer::GetTimeInMilliseconds() +
					CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nFiringRate;
			} else {
				CVector firePos(0.0f, 0.0f, 0.6f);
				firePos = GetMatrix() * firePos;
				GetWeapon()->Fire(this, &firePos);
				m_nPadDownPressedInMilliseconds = CTimer::GetTimeInMilliseconds();
			}
		} else if (CTimer::GetTimeInMilliseconds() > GetWeapon()->m_nTimer &&
			CTimer::GetTimeInMilliseconds() - fptoui(CTimer::GetTimeStepInMillisecondsF()) < GetWeapon()->m_nTimer &&
			GetWeapon()->m_eWeaponState != WEAPONSTATE_OUT_OF_AMMO)
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_AK47_BULLET_ECHO, GetWeapon()->m_eWeaponType);
		GetWeapon()->Update(m_audioEntityId, NULL);
	}
}

void
CPlayerPed::PlayerControlFreeAim(CPad *padUsed)
{
	static float fPrevHeadingDiff = 180.0f; // 0x486F8C, name ours
	float leftRight = padUsed->SniperModeLookLeftRight();
	float upDown = padUsed->SniperModeLookUpDown();
	float minAngle = 50.0f;
	float maxAngle = 110.0f;
	CVector aimPos;
	REPLAY(if (WalksWhileAiming(this)) StickMovesTarget(padUsed, &leftRight, &upDown);)

	// the target moves along with the vehicle or the entity to which the player is attached
	if (AimsFreelyFromVehicle()) {
		aimPos = m_pFreeAimTarget->GetPosition();
		CVector vehiclePos = m_pMyVehicle->GetPosition();
		CVector moved = vehiclePos - m_vecLastVehiclePos;
		leftRight *= 1.5f;
		if ((float)DoubleAbs(moved.x) >= 0.1f || (float)DoubleAbs(moved.y) >= 0.1f ||
			(float)DoubleAbs(moved.z) >= 0.1f) {
			aimPos += moved;
			m_pFreeAimTarget->GetMatrix().SetTranslateOnly(aimPos);
		}
		minAngle = 70.0f;
		maxAngle = 95.0f;
	} else
		REPLAY(if (!WalkWhileAiming(this, padUsed)))
		{
			m_fMoveSpeed = 0.0f;
			SetMoveState(PEDMOVE_STILL);
			SetRealMoveAnim();
		}
	if (m_attachedTo && bForcedFreeAim) {
		aimPos = m_pFreeAimTarget->GetPosition();
		CVector attachedPos = m_attachedTo->GetPosition();
		CVector moved = attachedPos - m_vecLastVehiclePos;
		aimPos += moved;
		m_pFreeAimTarget->GetMatrix().SetTranslateOnly(aimPos);
		minAngle = 50.0f;
		maxAngle = 110.0f;
	}

	CMatrix invCamera;
	CMatrix rotation;
	CVector camPos = TheCamera.Cams[TheCamera.ActiveCam].GetFreeAimPositionAbovePlayer(this);
	CVector camOffset = camPos - TheCamera.Cams[TheCamera.ActiveCam].Source;
	CMatrix cameraMat = TheCamera.GetMatrix();
	cameraMat.Translate(camOffset);
	Invert(cameraMat, invCamera);

	REPLAY(MouseMovesTarget(this, camPos, minAngle, maxAngle);)
	aimPos = m_pFreeAimTarget->GetPosition();

	// up and down: the height changes with the distance, the angle against the axis of the player stays between the two
	// limits
	CMatrix invPlayer;
	Invert(GetMatrix(), invPlayer);
	CVector dir = m_pFreeAimTarget->GetPosition();
	dir = invPlayer * dir;
	dir.Normalise();
	float newAngle;
	float oldAngle = RADTODEG(acosf(DotProduct(dir, CVector(0.0f, 0.0f, 1.0f))));

	float dist = Sqrt(SQR(aimPos.x - camPos.x) + SQR(aimPos.y - camPos.y) + SQR(aimPos.z - camPos.z));
	if (upDown != 0.0f) {
		CVector newPos = aimPos;
		float scale = dist * (1.0f / 3000.0f);
		newPos.z += upDown * scale;
		dir = newPos;
		dir = invPlayer * dir;
		dir.Normalise();
		newAngle = RADTODEG(acosf(DotProduct(dir, CVector(0.0f, 0.0f, 1.0f))));

		if ((newAngle >= minAngle || newAngle < minAngle && newAngle > oldAngle) &&
			(newAngle <= maxAngle || (newAngle > maxAngle && newAngle < oldAngle))) {
			aimPos = newPos;
			m_pFreeAimTarget->GetMatrix().SetTranslateOnly(aimPos);
		}
	}

	// left and right: rotation in camera space, at most 110 degrees from the heading of the player
	if (leftRight != 0.0f) {
		aimPos = invCamera * aimPos;
		aimPos.Normalise();
		aimPos = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_fRange * aimPos;
		float depth = aimPos.z;
		rotation.SetTranslate(0.0f, 0.0f, 0.0f);
		CVector angles(0.0f, 0.0f, leftRight * 0.0003f);
		rotation.SetRotate(angles.x, angles.y, angles.z);
		aimPos = rotation * aimPos;
		aimPos.z = depth;
		CVector forward = GetForward();
		aimPos = cameraMat * aimPos;
		CVector aimDir = aimPos - camPos;
		aimDir.Normalise();
		float aimHeading = CGeneral::GetAngleBetweenPoints(aimDir.x, aimDir.y, 0.0f, 0.0f);
		float headingDiff =
			CGeneral::LimitAngle(aimHeading - CGeneral::GetAngleBetweenPoints(forward.x, forward.y, 0.0f, 0.0f));

		if (AimsFreelyFromVehicle() ||
			(headingDiff <= 110.0f || (headingDiff > 110.0f && headingDiff < fPrevHeadingDiff)) &&
				(headingDiff >= -110.0f || (headingDiff < -110.0f && headingDiff > fPrevHeadingDiff))) {
			m_pFreeAimTarget->GetMatrix().SetTranslateOnly(aimPos);
			fPrevHeadingDiff = headingDiff;
		}
	}

	CColPoint point;
	CEntity *entity;
	if (CWorld::ProcessLineOfSight(camPos, m_pFreeAimTarget->GetPosition(), point, entity, true, true, true, true,
			false, false, false, false, false) &&
		entity != this && entity != m_pMyVehicle) {
		dir = invPlayer * m_pFreeAimTarget->GetPosition();
		dir.Normalise();
		newAngle = RADTODEG(acosf(DotProduct(dir, CVector(0.0f, 0.0f, 1.0f))));
		if (newAngle >= 45.0f && newAngle <= 124.0f)
			m_pFreeAimTarget->GetMatrix().SetTranslateOnly(point.GetPoint());
	}

	if (AimsFreelyFromVehicle()) {
		m_vecLastVehiclePos = m_pMyVehicle->GetPosition();
		ProcessVehicleAim();
	} else if (bForcedFreeAim) {
		if (m_attachedTo)
			m_vecLastVehiclePos = m_attachedTo->GetPosition();
	}
}
// 0x486F90, name after San Andreas; the kinds are walking, a bicycle and two more
static struct {
	float pressEnergy; // added by a press of the button
	float holdLoss, freeLoss; // lost while the button is held, or not
	float threshold; // for a sprint
	float max;
	float holdUse, pressUse; // of the stamina
	float speed;
} aSprintTypes[4] = { { 4.0f, 0.7f, 0.2f, 5.0f, 10.0f, 1.0f, 0.5f, 0.3f },
	{ 4.0f, 0.7f, 0.2f, 5.0f, 10.0f, 0.0f, 0.3f, 1.0f }, { 4.0f, 0.7f, 0.2f, 5.0f, 10.0f, 1.0f, 0.3f, 0.3f },
	{ 4.0f, 0.7f, 0.2f, 5.0f, 10.0f, 0.0f, 0.0f, 1.0f } };

bool
CPlayerPed::DoesPlayerWantNewWeapon(eWeaponType weapon, bool onlyIfSlotIsEmpty)
{
	GetPadFromPlayer(this);
	int32 slot = CWeaponInfo::GetWeaponInfo(weapon)->m_nWeaponSlot;
	if (m_weapons[slot].m_eWeaponType == weapon || m_weapons[slot].m_eWeaponType == WEAPONTYPE_UNARMED)
		return true;
	if (onlyIfSlotIsEmpty)
		return false;
	if ((GetPedState() == PED_ATTACK || GetPedState() == PED_AIM_GUN) && slot == m_currentWeapon)
		return false;
	return true;
}

// The opponent of the fight system follows the target of the player; then the pad moves the fight on
void
CPlayerPed::ProcessFight(CPad *padUsed)
{
	sFightKeys unused(0, 0, 0);
	cPedFight *fight = GetFight(this);
	bool setOpponent = true;
	int32 oldMove = fight->GetMove();
	if (m_pPointGunAt) {
		if (m_nPedState == PED_FIGHT && GetWeapon()->IsTypeGun() && fight->m_opponent == m_pPointGunAt &&
			fight->m_opponent->IsPed() && !fight->GetFightMove().CannotBeInterrupted() &&
			!IsPointBlankRange((CPed *)m_pPointGunAt)) {
			fight->SetOpponent(this, nil, true);
			setOpponent = false;
			SetPedState(PED_AIM_GUN);
		}
		if (setOpponent) {
			fight->SetOpponent(this, m_pPointGunAt, false);
			if (fight->m_opponent && gpFightMoves->IsMelee(GetWeapon()))
				SetPedState(PED_FIGHT);
		}
	} else if (!fight->bIsHeld && !fight->GetFightMove().CannotBeInterrupted()) {
		if (fight->m_opponent == nil || fight->GetMove() == gpFightMoves->GetSpecial(SPECIALMOVE_IDLE)) {
			if (m_nPedState == PED_FIGHT) {
				fight->SetOpponent(this, nil, true);
				SetIdle();
			} else if (fight->m_opponent && fight->m_opponent->IsPed()) {
				if (((CPed *)fight->m_opponent)->m_nPedState == PED_DEAD)
					setOpponent = false;
			}
		} else if (fight->GetMove() == gpFightMoves->GetSpecial(SPECIALMOVE_IDLE2))
			fight->SetOpponent(this, nil, true);
		else
			fight->SetOpponent(this, nil, false);
	} else
		setOpponent = false;

	if (gbOldFightSystem) {
		cPedFightAI *fightAI = &m_fight;
		sFightKeys keys(0, 0, 0);
		fightAI->GetKeys(this, &keys);
		if (fightAI->UpdateKeys(this, &keys))
			fightAI->m_nextMove = 0xFF;
		fightAI->Process(&keys, this);
		fightAI->ProcessWalk(this, &keys);
	} else {
		sFightKeys keys(0, 0, 0);
		if (setOpponent)
			GetPlayerFight(this)->cPedFight::SetOpponent(this, m_pPointGunAt, false);
		GetPlayerFight(this)->GetKeys(this, padUsed, &keys);
		GetPlayerFight(this)->UpdateKeys(this, &keys);
		GetPlayerFight(this)->Process(&keys, this, false);
		GetPlayerFight(this)->ProcessWalk(this, &keys);
	}
	if (GetPlayerFight(this)->cPedFightPlayer::GetMove() == gpFightMoves->GetSpecial(SPECIALMOVE_IDLE) &&
		oldMove != gpFightMoves->GetSpecial(SPECIALMOVE_IDLE) && unk_23ad18() && !InVehicle() &&
		m_nPedState != PED_DRIVING && m_pMyVehicle == nil)
		SetIdleAndResetAnim();
}

bool
CPlayerPed::SetFirstPersonWeaponMode()
{
	bool isSpecial = false;
	if (GetWeapon()->GetWeaponType() == WEAPONTYPE_ROCKETLAUNCHER) {
		TheCamera.SetNewPlayerWeaponMode(CCam::MODE_ROCKETLAUNCHER, 0, 0);
		isSpecial = true;
	} else if (GetWeapon()->GetWeaponType() == WEAPONTYPE_SNIPERRIFLE ||
		GetWeapon()->GetWeaponType() == WEAPONTYPE_LASERSCOPE) {
		TheCamera.SetNewPlayerWeaponMode(CCam::MODE_SNIPER, 0, 0);
		isSpecial = true;
	} else if (GetWeapon()->GetWeaponType() == WEAPONTYPE_BINOCULARS) {
		TheCamera.SetNewPlayerWeaponMode(46, 0, 0);
		isSpecial = true;
	} else if (GetWeapon()->GetWeaponType() == WEAPONTYPE_CAMERA) {
		TheCamera.SetNewPlayerWeaponMode(47, 0, 0);
		isSpecial = true;
	} else
		TheCamera.SetNewPlayerWeaponMode(CCam::MODE_M16_1STPERSON, 0, 0);
	return isSpecial;
}

// The PS2 game has no multiplayer vehicle lookup.
//! MAYBE: a helper of ours, whether the original had one is not known
static inline CNetVehicle *
FindNetVehicle(uint16 number)
{
	return nil;
}

void
CPlayerPed::ProcessPlayerWeapon(CPad *padUsed)
{
	bool targetJustDown = padUsed->TargetJustDown();

	if (m_nAimAgainFrames) {
		m_nAimAgainFrames--;
		if (m_nAimAgainFrames == 0 && padUsed->GetTarget())
			targetJustDown = true;
	}
	bool inWater = GetIsInWater();
	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	if (m_bHasLockOnTarget && (!m_pPointGunAt || inWater) && !bForcedFreeAim) {
		TheCamera.ClearPlayerWeaponMode();
		CWeaponEffects::ClearCrossHair();
		ClearPointGunAt();
	}

	if (padUsed->DuckJustDown() && !bIsDucking && GetMoveState() != PEDMOVE_SPRINT) {
		bCrouchWhenShooting = true;
		SetDuck(60000, true);
	} else if (bIsDucking &&
		(padUsed->DuckJustDown() || GetMoveState() == PEDMOVE_SPRINT || padUsed->GetSprint() ||
			padUsed->JumpJustDown() || padUsed->ExitVehicleJustDown())) {
		ClearDuck(true);
		bCrouchWhenShooting = false;
	}

	ProcessFight(padUsed);

	if (inWater || GetFreeAim() && !padUsed->GetTarget() && !bForcedFreeAim && !AimsFreelyFromVehicle()) {
		m_bFreeAim = false;
		bAimsLeft = false;
		bAimsForward = true;
		ClearWeaponTarget();
		return;
	}

	if (weaponInfo->IsFlagSet(WEAPONFLAG_CANAIM))
		m_wepAccuracy = MinOp(playerWeaponAccuracy * 1.25f, 100.0f);
	else
		m_wepAccuracy = 100;

	padUsed->GetTarget();
	if (CCamera::m_bUseMouse3rdPerson)
		CCamera::m_bUseMouse3rdPerson = false;

	if (!m_pFire) {
		if (GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER ||
			GetWeapon()->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE ||
			GetWeapon()->m_eWeaponType == WEAPONTYPE_LASERSCOPE ||
			GetWeapon()->m_eWeaponType == WEAPONTYPE_BINOCULARS || GetWeapon()->m_eWeaponType == WEAPONTYPE_CAMERA) {
			if (padUsed->TargetJustDown() && !padUsed->NewState.LeftShoulder1 ||
				TheCamera.m_bJustJumpedOutOf1stPersonBecauseOfTarget) {
				SetFirstPersonWeaponMode();
				m_fMoveSpeed = 0.0f;
				BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 1000.0f);
				SetPedState(PED_SNIPER_MODE);
				return;
			}
			if (!TheCamera.Using1stPersonWeaponMode())
				if (GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER ||
					GetWeapon()->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE ||
					GetWeapon()->m_eWeaponType == WEAPONTYPE_LASERSCOPE ||
					GetWeapon()->m_eWeaponType == WEAPONTYPE_BINOCULARS)
					return;
		}
	}

	if (GetPedState() == PED_PASSENGER || GetPedState() == PED_UNK_50) {
		CWeapon *weapon = GetWeapon();
		if (weapon && weapon->m_eWeaponType != WEAPONTYPE_TEC9 && weapon->m_eWeaponType != WEAPONTYPE_UZI)
			return;
	}

	if (padUsed->GetWeapon() && !GetIsInWater() && GetMoveState() != PEDMOVE_SPRINT &&
		!(GetWeapon()->m_eWeaponType == WEAPONTYPE_CAMERA && TheCamera.PlayerWeaponMode.Mode == CCam::MODE_47)) {
		if (GetFreeAim()) {
			if (GetPedState() == PED_UNK_50)
				SetStoredState();
			bIsAttacking = true;
		}
		if (m_nSelectedWepSlot == m_currentWeapon) {
			if (m_pPointGunAt && weaponInfo->m_eWeaponFire != WEAPON_FIRE_MELEE) {
				if (GetPedState() != PED_ATTACK)
					m_fAttackButtonCounter = 0.0f;
				else {
					float timeStep = CTimer::GetTimeStep();
					m_fAttackButtonCounter *= powf(attackButtonDecay, timeStep);
				}
				SetAttack(m_pPointGunAt);
			} else {
				if (GetPedState() == PED_ATTACK) {
					if (padUsed->WeaponJustDown())
						m_bHaveTargetSelected = true;
					else if (!m_bHaveTargetSelected)
						m_fAttackButtonCounter += CTimer::GetTimeStepNonClipped();
				} else {
					m_fAttackButtonCounter = 0.0f;
					m_bHaveTargetSelected = false;
				}

				// the fists belong to the fight system: ProcessFight
				if (GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED ||
					GetWeapon()->m_eWeaponType == WEAPONTYPE_BRASSKNUCKLE ||
					weaponInfo->IsFlagSet(WEAPONFLAG_FIGHTMODE)) {
				} else if ((weaponInfo->m_eWeaponFire != WEAPON_FIRE_MELEE &&
							   GetWeapon()->m_eWeaponType != WEAPONTYPE_DETONATOR &&
							   GetWeapon()->m_eWeaponType != WEAPONTYPE_DETONATOR_GRENADE) ||
					padUsed->WeaponJustDown())
					SetAttack(nil);
			}
		}
	} else {
		m_pedIK.ClearFlag(CPedIK::LOOKAROUND_HEAD_ONLY);
		if (GetPedState() == PED_ATTACK) {
			m_bHaveTargetSelected = true;
			bIsAttacking = false;
			if (m_attachedTo && TheCamera.Using1stPersonWeaponMode())
				SetPointGunAt(nil);
		}
	}

	if (m_pPointGunAt && GetWeapon()->m_eWeaponType == WEAPONTYPE_CHAINSAW && m_pPointGunAt->IsPed() &&
		((CPed *)m_pPointGunAt)->m_fHealth <= 0.0f && !bForcedFreeAim)
		ClearWeaponTarget();

	if ((padUsed->GetTarget() || GetPedState() == PED_UNK_50 || bForcedFreeAim && m_attachedTo) &&
		m_nSelectedWepSlot == m_currentWeapon &&
		(GetMoveState() != PEDMOVE_SPRINT || weaponInfo->m_eWeaponFire == WEAPON_FIRE_MELEE) &&
		!TheCamera.Using1stPersonWeaponMode() && weaponInfo->IsFlagSet(WEAPONFLAG_CANAIM)) {
		if (bForcedFreeAim && !m_attachedTo)
			return;
		if (m_nAimAgainFrames)
			return;

		if (padUsed->EnterFreeAim() && !m_bFreeAim && !IsOffBalance() &&
			weaponInfo->m_eWeaponFire != WEAPON_FIRE_MELEE &&
			TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_FIXED && !GetIsInWater()) {
			StartFreeAim();
		} else if (!HasTarget() && !GetIsInWater()) {
			bool found = false;
			if (!CCamera::m_bUseMouse3rdPerson) {
				if (targetJustDown && !padUsed->NewState.LeftShoulder1 ||
					TheCamera.m_bJustJumpedOutOf1stPersonBecauseOfTarget) {
					if (CollectAimTargets(this)) {
						found = FindAimTarget(this);
						if (GetWeaponBit() & 0xFFF) // weapons of the fight system
							TurnToTarget();
					}
					if (found && bCanPointGunAtTarget && !m_bFreeAim)
						CWeaponEffects::MarkTarget(CVector(), 255, 0, 0, 255, 0.8f, m_pPointGunAt);
				}
			} else {
				if (CollectAimTargets(this)) {
					FindAimTarget(this);
					if (GetWeaponBit() & 0xFFF)
						TurnToTarget();
				}
			}
		} else {
			if (!HasTarget()) {
				ClearWeaponTarget();
				return;
			}
			if (m_pPointGunAt && m_pPointGunAt->IsPed()) {
				if (((CPed *)m_pPointGunAt)->InVehicle() &&
						(!((CPed *)m_pPointGunAt)->m_pMyVehicle ||
							((CPed *)m_pPointGunAt)->m_pMyVehicle->m_vehType != VEHICLE_TYPE_BIKE) ||
					!CGame::nastyGame &&
						(((CPed *)m_pPointGunAt)->GetPedState() == PED_DIE ||
							((CPed *)m_pPointGunAt)->GetPedState() == PED_DEAD)) {
					ClearWeaponTarget(true);
					return;
				}
			}
			if (m_pPointGunAt && DoesTargetHaveToBeBroken(m_pPointGunAt->GetPosition(), GetWeapon())) {
				ClearWeaponTarget();
				return;
			}
			if (!GetFight(this)->GetFightMove().GetHold()) {
				if (m_pPointGunAt)
					RotatePlayerToTrackTarget();
				if (HasTarget() && !m_bFreeAim) {
					if (padUsed->ShiftTargetLeftJustDown()) {
						FindNextAimTarget(this, true);
						if (GetWeaponBit() & 0xFFF)
							TurnToTarget();
					}
					if (padUsed->ShiftTargetRightJustDown()) {
						FindNextAimTarget(this, false);
						if (GetWeaponBit() & 0xFFF)
							TurnToTarget();
					}
				}
			}
			if (!CCamera::m_bUseMouse3rdPerson) {
				TheCamera.SetNewPlayerWeaponMode(CCam::MODE_SYPHON, 0, 0);
				if (m_pPointGunAt && TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_FIXED &&
					!GetFight(this)->GetFightMove().GetHold())
					TheCamera.UpdateAimingCoors(m_pPointGunAt->GetPosition());
			}
		}
	} else if (HasTarget() && !GetFreeAim()) {
		ClearWeaponTarget();
		m_nAimAgainFrames = 6;
	}

	CEntity *target = m_pPointGunAt;
	if (target) {
		CVector markPos(0.0f, 0.0f, 0.0f);
		CVector targetSpeed(0.0f, 0.0f, 0.0f);
		if (m_pPointGunAt->IsPed()) {
			((CPed *)m_pPointGunAt)->m_pedIK.GetComponentPosition(markPos, PED_MID);
			targetSpeed = ((CPed *)m_pPointGunAt)->m_vecMoveSpeed;
		} else if (m_pPointGunAt->Is7()) {
			markPos = m_pPointGunAt->GetPosition();
			CNetPed *netPed = (CNetPed *)m_pPointGunAt;
			//! FAKE: `states` and `pedStates` are the same pointer
			if (netPed->GetStates()->IsA(PedType)) {
				cNetPedStates *states = netPed->GetStates();
				cNetPedStates *pedStates = states;
				CNetVehicle *vehicle = nil;
				if (((cNetPedState *)states->Get())->InVehicle())
					vehicle = FindNetVehicle(((cNetPedState *)states->Get())->m_nVehicle);
				if (vehicle) {
					markPos = vehicle->GetState()->m_matrix.GetPosition();
					targetSpeed = vehicle->GetState()->m_vecMoveSpeed;
				} else
					targetSpeed = ((cNetPedState *)pedStates->Get())->m_vecMoveSpeed;
			} else
				targetSpeed = netPed->GetState()->m_vecMoveSpeed;
		} else
			markPos = m_pPointGunAt->GetPosition();

		CVector targetPos = markPos;
		if (!m_bFreeAim) {
			if (bCanPointGunAtTarget)
				CWeaponEffects::MarkTarget(targetPos, 255, 0, 0, 225, 0.8f, m_pPointGunAt);
			else
				CWeaponEffects::MarkTarget(targetPos, 255, 0, 0, 225, 0.8f, m_pPointGunAt);
		}
		m_vecTargetMarkPos = targetPos;
		if (m_pPointGunAt->Is7() && m_pPointGunAt) {
			cNetPedStates *states = ((CNetPed *)m_pPointGunAt)->GetStates();
			cNetPedStates *pedStates = states;
			if (states && Jumping() || ((cNetPedState *)pedStates->Get())->m_nPedState == PED_DIVE_AWAY)
				ClearWeaponTarget();
		}
		if (!weaponInfo->CanAimWithArm() ||
			weaponInfo->m_eWeaponFire == WEAPON_FIRE_MELEE &&
				(GetPedState() == PED_FIGHT || GetPedState() == PED_ATTACK)) {
			CVector dist;
			dist = m_pPointGunAt->GetPosition() - GetPosition();
			//! GUESS: unused, inferred from the size of the frame
			CVector unused1, unused2, unused3, unused4;
			if (!GetFight(this)->GetFightMove().GetHold() && unk_23ad18())
				m_fRotationDest = dist.Heading();
		}
	}
	m_bHasLockOnTarget = m_pPointGunAt != nil;
}

void
CPlayerPed::TurnToTarget()
{
	if (m_pPointGunAt == nil)
		return;
	CVector dist = GetPosition() - m_pPointGunAt->GetPosition();
	float angle = atan2f(dist.y, dist.x);
	if (angle < 0.0f)
		angle += TWOPI;
	float heading = angle + HALFPI;
	if (heading > TWOPI)
		heading -= TWOPI;
	m_fRotationDest = heading;
}

void
CPlayerPed::ProcessWeaponSwitch(CPad *padUsed)
{
	// a kill frenzy with the detonator grenades lets the player switch to the detonator
	if (CDarkel::FrenzyOnGoing() &&
			!(CDarkel::FrenzyOnGoing() && CDarkel::WeaponType == WEAPONTYPE_DETONATOR_GRENADE) ||
		m_attachedTo)
		goto switchDetectDone;

	if (!m_pPointGunAt && !bDontAllowWeaponChange && GetWeapon()->GetWeaponType() != WEAPONTYPE_DETONATOR &&
		GetPedState() != PED_DRIVING) {
		if (padUsed->CycleWeaponRightJustDown() && !CDarkel::FrenzyOnGoing()) {
			if (TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON_RUNABOUT &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER_RUNABOUT &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_ROCKETLAUNCHER &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_ROCKETLAUNCHER_RUNABOUT &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_47 &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_CAMERA) {
				m_nSelectedWepSlot = m_currentWeapon + 1;
				for (;;) {
					if (m_nSelectedWepSlot >= TOTAL_WEAPON_SLOTS) {
						m_nSelectedWepSlot = 0;
						break;
					}
					if ((*(m_weapons + m_nSelectedWepSlot)).GetWeaponType() != WEAPONTYPE_UNARMED &&
						m_weapons[m_nSelectedWepSlot].HasWeaponAmmoToBeUsed())
						goto spentAmmoCheck;
					++m_nSelectedWepSlot;
				}
			}
		} else if (padUsed->CycleWeaponLeftJustDown() && !CDarkel::FrenzyOnGoing()) {
			if (TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_ROCKETLAUNCHER &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_47 &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_CAMERA) {
				for (m_nSelectedWepSlot = m_currentWeapon - 1;;) {
					if (m_nSelectedWepSlot < 0)
						m_nSelectedWepSlot = 9;
					if (m_nSelectedWepSlot == 0)
						break;
					if ((*(m_weapons + m_nSelectedWepSlot)).GetWeaponType() != WEAPONTYPE_UNARMED &&
						m_weapons[m_nSelectedWepSlot].HasWeaponAmmoToBeUsed())
						break;
					--m_nSelectedWepSlot;
					if (m_nSelectedWepSlot == 0)
						break;
				}
			}
		}
	}

spentAmmoCheck:
	if ((CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_eWeaponFire != WEAPON_FIRE_MELEE &&
			(!padUsed->GetWeapon() || GetWeapon()->GetWeaponType() != WEAPONTYPE_MINIGUN) &&
			GetWeapon()->m_nAmmoTotal <= 0) ||
		(GetWeapon()->GetWeaponType() == WEAPONTYPE_DETONATOR && GetWeapon()->m_nAmmoTotal > 0)) {
		if (TheCamera.PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON ||
			TheCamera.PlayerWeaponMode.Mode == CCam::MODE_SNIPER ||
			TheCamera.PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER)
			return;

		if (GetWeapon()->GetWeaponType() == WEAPONTYPE_DETONATOR) {
			// the detonator stays as long as a car with a bomb of the player exists
			CVehiclePool *pool = CPools::GetVehiclePool();
			int32 i = pool->GetSize();
			CPed *player = FindPlayerPed();
			bool hasBomb = false;
			while (i--) {
				CVehicle *veh = pool->GetSlot(i);
				if (veh && veh->IsCar() && ((CAutomobile *)veh)->m_pBombRigger == player) {
					hasBomb = true;
					GetWeapon()->m_nAmmoTotal = Min(GetWeapon()->m_nAmmoTotal + 1, 1);
					if (veh->m_pBlowUpEntity == player && veh->m_nBombTimer == 0 && veh->bCanBeDamaged &&
						veh->GetStatus() == STATUS_WRECKED) {
						GetWeapon()->m_nAmmoTotal = 0;
						m_nSelectedWepSlot = 2;
						((CAutomobile *)veh)->m_pBombRigger = nil;
						veh->m_pBlowUpEntity = nil;
						((CAutomobile *)veh)->m_bombType = 0;
					}
				}
			}
			if (!hasBomb && GetWeapon()->m_nAmmoTotal <= 0)
				m_nSelectedWepSlot = 2;
		} else {
			m_nSelectedWepSlot = m_currentWeapon - 1;
		}

		//! @bug the slot is compared with weapon numbers
		for (;; --m_nSelectedWepSlot) {
			if (m_nSelectedWepSlot < 0) {
				m_nSelectedWepSlot = 0;
				break;
			}
			if (m_nSelectedWepSlot == WEAPONTYPE_BASEBALLBAT && GetWeapon(6).GetWeaponType() == WEAPONTYPE_BASEBALLBAT)
				break;
			if ((*(m_weapons + m_nSelectedWepSlot)).m_nAmmoTotal > 0 && m_nSelectedWepSlot != WEAPONTYPE_MOLOTOV &&
				m_nSelectedWepSlot != WEAPONTYPE_TEARGAS && m_nSelectedWepSlot != WEAPONTYPE_GRENADE)
				break;
		}
	}

switchDetectDone:
	if (m_attachedTo == nil && m_nSelectedWepSlot != m_currentWeapon && GetPedState() != PED_ATTACK &&
		GetPedState() != PED_AIM_GUN && GetPedState() != PED_FIGHT && !CSpecialFX::bSnapShotActive) {
		RemoveWeaponAnims(m_currentWeapon, -1000.0f);
		MakeChangesForNewWeapon(m_nSelectedWepSlot);
	}
}

void
CPlayerPed::UpdateCameraWeaponModes(CPad *padUsed)
{
	switch (GetWeapon()->m_eWeaponType) {
	case WEAPONTYPE_ROCKETLAUNCHER: TheCamera.SetNewPlayerWeaponMode(CCam::MODE_ROCKETLAUNCHER, 0, 0); break;
	case WEAPONTYPE_SNIPERRIFLE:
	case WEAPONTYPE_LASERSCOPE: TheCamera.SetNewPlayerWeaponMode(CCam::MODE_SNIPER, 0, 0); break;
	case WEAPONTYPE_M4: TheCamera.SetNewPlayerWeaponMode(CCam::MODE_M16_1STPERSON, 0, 0); break;
	case WEAPONTYPE_BINOCULARS: TheCamera.SetNewPlayerWeaponMode(46, 0, 0); break;
	case WEAPONTYPE_CAMERA: TheCamera.SetNewPlayerWeaponMode(47, 0, 0); break;
	case WEAPONTYPE_HELICANNON: TheCamera.SetNewPlayerWeaponMode(45, 0, 0); break;
	default:
		if (!bForcedFreeAim)
			TheCamera.ClearPlayerWeaponMode();
		break;
	}
}

void
CPlayerPed::MakeChangesForNewWeapon(int32 slot)
{
	if (slot != -1)
		MakeChangesForNewWeapon(m_weapons[slot].m_eWeaponType);
}

void
CPlayerPed::MakeChangesForNewWeapon(eWeaponType weapon)
{
	if (GetPedState() == PED_SNIPER_MODE || GetPedState() == PED_ROCKET_MODE) {
		RestorePreviousState();
		TheCamera.ClearPlayerWeaponMode();
	}
	SetCurrentWeapon(weapon);
	m_nSelectedWepSlot = m_currentWeapon;
	CWeapon *curWeapon = GetWeapon();
	int32 ammo = curWeapon->m_nAmmoTotal;
	curWeapon->m_nAmmoInClip =
		MinV<int32>(ammo, CWeaponInfo::GetWeaponInfo(curWeapon->m_eWeaponType)->m_nAmountofAmmunition);
	if (!CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM))
		ClearWeaponTarget();
	// WEAPONTYPE_SNIPERRIFLE? Wut?
	CAnimBlendAssociation *weaponAnim = GetAnimAssociation(
		(RslElementGroup *)m_rslObject, GetPrimaryFireAnim(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_SNIPERRIFLE)));
	if (weaponAnim) {
		weaponAnim->SetRun();
		weaponAnim->flags |= ASSOC_FADEOUTWHENDONE;
	}
	TheCamera.ClearPlayerWeaponMode();
}

void
CPlayerPed::ProcessAnimGroups()
{
	REPLAY(if (SetAimWalkGroup(this)) return;)
	atan2f(-TheCamera.GetForward().x, TheCamera.GetForward().y);
	float padHeading = atan2f(-CPad::GetPad(0)->GetAnalogueLeftRight(), -(float)CPad::GetPad(0)->GetAnalogueUpDown());
	if (GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER) {
		if (m_animGroup != ASSOCGRP_PLAYERROCKET) {
			m_animGroup = ASSOCGRP_PLAYERROCKET;
			ReApplyMoveAnims();
		}
	} else if (GetWeapon()->m_eWeaponType == WEAPONTYPE_COLT45 || GetWeapon()->m_eWeaponType == WEAPONTYPE_PYTHON ||
		GetWeapon()->m_eWeaponType == WEAPONTYPE_TEC9 || GetWeapon()->m_eWeaponType == WEAPONTYPE_UZI ||
		GetWeapon()->m_eWeaponType == WEAPONTYPE_SILENCED_INGRAM || GetWeapon()->m_eWeaponType == WEAPONTYPE_MP5 ||
		GetWeapon()->m_eWeaponType == WEAPONTYPE_GOLFCLUB || GetWeapon()->m_eWeaponType == WEAPONTYPE_KATANA ||
		GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT || GetWeapon()->m_eWeaponType == WEAPONTYPE_MACHETE) {
		if (m_animGroup != ASSOCGRP_PLAYER1ARMED) {
			m_animGroup = ASSOCGRP_PLAYER1ARMED;
			ReApplyMoveAnims();
		}
	} else if (GetWeapon()->m_eWeaponType == WEAPONTYPE_CHAINSAW ||
		GetWeapon()->m_eWeaponType == WEAPONTYPE_FLAMETHROWER || GetWeapon()->m_eWeaponType == WEAPONTYPE_MINIGUN) {
		if (m_animGroup != ASSOCGRP_PLAYERCHAINSAW) {
			m_animGroup = ASSOCGRP_PLAYERCHAINSAW;
			ReApplyMoveAnims();
		}
	} else if (GetWeapon()->IsType2Handed()) {
		if (m_animGroup != ASSOCGRP_PLAYER2ARMED) {
			m_animGroup = ASSOCGRP_PLAYER2ARMED;
			ReApplyMoveAnims();
		}
	} else {
		if (m_animGroup != ASSOCGRP_PLAYER) {
			m_animGroup = ASSOCGRP_PLAYER;
			ReApplyMoveAnims();
		}
	}
}

void
CPlayerPed::SetWantedLevel(int32 level)
{
	m_Wanted.SetWantedLevel(level);
}

void
CPlayerPed::SetWantedLevelNoDrop(int32 level)
{
	m_Wanted.SetWantedLevelNoDrop(level);
}

void
CPlayerPed::MarkVisiblePeds()
{
	for (int i = 0; i < m_numNearPeds; i++)
		if (OurPedCanSeeThisOne(m_nearPeds[i], false))
			CWeaponEffects::MarkTarget(m_nearPeds[i]->GetPosition(), 56, 0, 16, 255, 1.0f, nil);
}

void
CPlayerPed::RunningLand(CPad *padUsed)
{
	CAnimBlendAssociation *landAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL_LAND);
	if (landAssoc && landAssoc->currentTime == 0.0f && m_fMoveSpeed > 1.5f && padUsed &&
		(padUsed->GetPedWalkLeftRight() != 0.0f || padUsed->GetPedWalkUpDown() != 0.0f)) {
		CAnimBlendAssociation *newAssoc = AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_JUMP_LAND);
		newAssoc->blendAmount = landAssoc->blendAmount;
		newAssoc->blendDelta = landAssoc->blendDelta;
		newAssoc->flags = landAssoc->flags;
		newAssoc->SyncAnimation(landAssoc);
		newAssoc->SetFinishCallback(FinishJumpCB, this);
		landAssoc->blendDelta = -1000.0f;
		landAssoc->flags |= ASSOC_DELETEFADEDOUT;
		if (Jumping())
			RestorePreviousState();
	}
}

void
CPlayerPed::KeepAreaAroundPlayerClear()
{
	int i;

	BuildPedLists();
	for (i = 0; i < m_numNearPeds; ++i) {
		if (m_nearPeds[i]->CharCreatedBy == RANDOM_CHAR && m_nearPeds[i]->GetPedState() != PED_DRIVING &&
			m_nearPeds[i]->GetPedState() != PED_DEAD && m_nearPeds[i]->GetPedState() != PED_DIE) {
			if (m_nearPeds[i]->GetIsOnScreen()) {
				if (m_nearPeds[i]->GetObjective() != OBJECTIVE_NONE) {
					if (m_nearPeds[i]->GetPedState() == PED_CARJACK || m_nearPeds[i]->GetPedState() == PED_ENTER_CAR)
						m_nearPeds[i]->QuitEnteringCar();
					m_nearPeds[i]->ClearObjective();
				} else {
					m_nearPeds[i]->SetFlee(this, 5000);
					m_nearPeds[i]->bUsePedNodeSeek = true;
					m_nearPeds[i]->ClearNextPathNode();
					m_nearPeds[i]->SetMoveState(PEDMOVE_WALK);
				}
			} else {
				m_nearPeds[i]->FlagToDestroyWhenNextProcessed();
			}
		}
	}
	CVector distVec;
	CVector playerPos;
	CEntity *vehicles[8];
	int16 lastVehicle;
	if (InVehicle() && m_pMyVehicle)
		playerPos = m_pMyVehicle->GetPosition();
	else
		playerPos = GetPosition();
	CWorld::FindObjectsInRange(CVector(GetPosition()), CHECK_NEARBY_THINGS_MAX_DIST, true, &lastVehicle, 6, vehicles,
		false, true, false, false, false);
	for (i = 0; i < lastVehicle; i++) {
		CVehicle *veh = (CVehicle *)vehicles[i];
		if (veh->VehicleCreatedBy != MISSION_VEHICLE && veh->GetStatus() != STATUS_PLAYER &&
			veh->GetStatus() != STATUS_PLAYER_DISABLED) {
			distVec = veh->GetPosition() - playerPos;
			if (distVec.MagnitudeSqr() > 25.0f) {
				veh->GetAutoPilot()->SetTempAction(TEMPACT_WAIT, 5000);
			} else {
				if (veh->GetForward().x * (playerPos.x - veh->GetPosition().x) +
						veh->GetForward().y * (playerPos.y - veh->GetPosition().y) >
					0.0f)
					veh->GetAutoPilot()->SetTempAction(TEMPACT_REVERSE, 2000);
				else
					veh->GetAutoPilot()->SetTempAction(TEMPACT_GOFORWARD, 2000);
			}
			CCarCtrl::PossiblyRemoveVehicle(veh);
		}
	}
}

CPlayerInfo *
CPlayerPed::GetPlayerInfoForThisPlayerPed()
{
	if (CWorld::Players[0].m_pPed == this)
		return &CWorld::Players[0];
	return NULL;
}

void
CPlayerPed::DoStuffToGoOnFire()
{
	if (GetPedState() == PED_SNIPER_MODE)
		TheCamera.ClearPlayerWeaponMode();
}

void
CPlayerPed::AnnoyPlayerPed(bool annoyedByPassingEntity)
{
	if (m_pedStats->m_temper < 52) {
		m_pedStats->m_temper++;
	} else if (annoyedByPassingEntity && m_pedStats->m_temper < 55) {
		m_pedStats->m_temper++;
	} else if (annoyedByPassingEntity) {
		m_pedStats->m_temper = 46;
	}
}

void
CPlayerPed::ClearAdrenaline()
{
	if (m_bAdrenalineActive && m_nAdrenalineTime != 0) {
		m_nAdrenalineTime = 0;
		CTimer::SetTimeScale(1.0f);
	}
}

void
CPlayerPed::FindNewAttackPoints()
{
	// once in 16 frames: the other frames only allow the next search
	if (((CTimer::GetFrameCounter() + 2) & 0xF) == 0) {
		bAttackPointsSearched = false;
		return;
	}
	if (bAttackPointsSearched)
		return;
	bAttackPointsSearched = true;

	CEntity *entities[6];
	CVector attackerPos, dirTowardsUs, entAttackPoint;
	CRect rect; // unused
	int16 numEnts;
	int16 i;

	for (i = 0; i < 6; i++) {
		CPed *safeNeighbour = m_pFight->m_safePositions[i].ped;
		if (safeNeighbour) {
			if (safeNeighbour->GetPedState() == PED_DEAD || safeNeighbour->m_pedInObjective != this) {
				m_pFight->m_safePositions[i].pos.x = 0.0f;
				m_pFight->m_safePositions[i].pos.y = 0.0f;
				m_pFight->m_safePositions[i].pos.z = 0.0f;
				m_pFight->m_safePositions[i].ped = nil;
				m_pFight->m_safePositions[i].bBehindObject = false;
			}
		} else {
			m_pFight->m_safePositions[i].pos.x = 0.0f;
			m_pFight->m_safePositions[i].pos.y = 0.0f;
			m_pFight->m_safePositions[i].pos.z = 0.0f;
			m_pFight->m_safePositions[i].bBehindObject = false;
		}
	}
	int32 numFound = 0;
	CWorld::FindObjectsInRange(
		CVector(GetPosition()), 18.0f, true, &numEnts, 6, entities, true, false, false, true, false);
	for (i = 0; i < numEnts; ++i) {
		CEntity *ent = entities[i];
		if ((!ent->IsObject() || ((CObject *)ent)->m_nSpecialCollisionResponseCases == COLLRESPONSE_FENCEPART) &&
			!IsTreeModel(ent->GetModelIndex()))
			continue;
		int16 mi = ent->GetModelIndex();
		CVector2D attackMult; // x: right, y: forward
		if (mi == gpModelIndices->MI_TRAFFICLIGHTS) {
			attackMult.x = 2.957f;
			attackMult.y = 0.147f;
		} else if (mi == gpModelIndices->MI_SINGLESTREETLIGHTS1) {
			attackMult.x = 0.744f;
			attackMult.y = 0.0f;
		} else if (mi == gpModelIndices->MI_SINGLESTREETLIGHTS2) {
			attackMult.x = 0.043f;
			attackMult.y = 0.0f;
		} else if (mi == gpModelIndices->MI_SINGLESTREETLIGHTS3) {
			attackMult.x = 1.143f;
			attackMult.y = 0.145f;
		} else if (mi == gpModelIndices->MI_DOUBLESTREETLIGHTS) {
			attackMult.x = 0.744f;
			attackMult.y = 0.0f;
		} else if (mi == gpModelIndices->MI_LAMPPOST1) {
			attackMult.x = 0.744f;
			attackMult.y = 0.0f;
		} else if (mi == gpModelIndices->MI_TRAFFICLIGHT01) {
			attackMult.x = 2.957f;
			attackMult.y = 0.147f;
		} else if (mi == gpModelIndices->MI_LITTLEHA_POLICE) {
			attackMult.x = 0.0f;
			attackMult.y = 0.0f;
		} else if (mi == gpModelIndices->MI_PARKBENCH) {
			attackMult.x = 0.0f;
			attackMult.y = 0.0f;
		} else if (IsTreeModel(mi)) {
			attackMult.x = 0.0f;
			attackMult.y = 0.0f;
		} else
			continue;

		entAttackPoint = ent->GetPosition();
		entAttackPoint.x += attackMult.y * ent->GetForward().x + attackMult.x * ent->GetRight().x;
		entAttackPoint.y += attackMult.y * ent->GetForward().y + attackMult.x * ent->GetRight().y;
		attackerPos = GetPosition() - entAttackPoint; // for now it's dist, not attackerPos
		dirTowardsUs = attackerPos;
		dirTowardsUs.Normalise();
		dirTowardsUs *= 2.0f;
		attackerPos = entAttackPoint - dirTowardsUs; // to make cop farther from us
		CPedPlacement::FindZCoorForPed(&attackerPos, false);
		if (CPedPlacement::IsPositionClearForPed(attackerPos)) {
			m_pFight->m_safePositions[numFound].bBehindObject = true; // behind an object
			m_pFight->m_safePositions[numFound].pos = attackerPos;
			numFound++;
		}
	}

	//! GUESS: unused, inferred from the size of the frame
	CVector unused;
	CPathNode *nodes[32];
	// the rest beside path nodes, up to three tries at each: first those for peds, then those for cars
	int32 numTries = 0;
	int32 node = gpThePaths->RecordNodesInCircle(GetPosition(), 25.0f, 1, 30, nodes, true, false, false, 0) - 1;
	i = numFound;
	while (i < 6 && node >= 0) {
		attackerPos = nodes[node]->GetPosition();
		attackerPos.x += CGeneral::GetRandomNumberInRange(-1.0f, 1.0f);
		attackerPos.y += CGeneral::GetRandomNumberInRange(-1.0f, 1.0f);
		if ((attackerPos - GetPosition()).Magnitude2D() > 3.5f) {
			CPedPlacement::FindZCoorForPed(&attackerPos, false);
			numTries++;
			if (CPedPlacement::IsPositionClearForPed(attackerPos)) {
				m_pFight->m_safePositions[i].pos = attackerPos;
				m_pFight->m_safePositions[i].bBehindObject = false;
				i++;
				numTries = 0;
			}
		}
		if (numTries >= 3 || numTries == 0)
			node--;
	}
	node = gpThePaths->RecordNodesInCircle(GetPosition(), 30.0f, 0, 30, nodes, true, false, false, 0) - 1;
	while (i < 6 && node >= 0) {
		attackerPos = nodes[node]->GetPosition();
		attackerPos.x += CGeneral::GetRandomNumberInRange(-2.0f, 2.0f);
		attackerPos.y += CGeneral::GetRandomNumberInRange(-2.0f, 2.0f);
		numTries++;
		if ((attackerPos - GetPosition()).Magnitude2D() > 3.5f) {
			CPedPlacement::FindZCoorForPed(&attackerPos, false);
			if (CPedPlacement::IsPositionClearForPed(attackerPos)) {
				m_pFight->m_safePositions[i].pos = attackerPos;
				m_pFight->m_safePositions[i].bBehindObject = false;
				i++;
				numTries = 0;
			}
		}
		if (numTries >= 3 || numTries == 0)
			node--;
	}
}

void
CPlayerPed::UpdateMeleeAttackers()
{
	CVector attackCoord;
	if (((CTimer::GetFrameCounter() + m_randomSeed + 7) & 3) == 0) {
		GetMeleeAttackCoords(attackCoord, m_nAttackDirToCheck, 2.0f);
		// Check if there is any vehicle/building inbetween us and m_nAttackDirToCheck. Peds will be able to attack us
		// from those available directions.
		if (!CWorld::GetIsLineOfSightClear(GetPosition(), attackCoord, true, true, false, true, false, false, false) ||
			CWorld::TestSphereAgainstWorld(attackCoord, 0.4f, m_pFight->m_pMeleeList[m_nAttackDirToCheck], true, true,
				false, true, false, false)) {
			m_pFight->m_pMeleeList[m_nAttackDirToCheck] = this; // slot not available. useful for m_bNoPosForMeleeAttack
		} else {
			if (m_pFight->m_pMeleeList[m_nAttackDirToCheck] == this)
				m_pFight->m_pMeleeList[m_nAttackDirToCheck] = nil; // mark it as available
		}
		m_nAttackDirToCheck++;
		if (m_nAttackDirToCheck >= 6)
			m_nAttackDirToCheck = 0;
	}
	// 6 directions
	for (int16 i = 0; i < 6; i++) {
		//! MAYBE: list and the reference victim are needed for the match
		CPed **list = m_pFight->m_pMeleeList;
		CPed *&victim = list[i];
		if (victim && victim != this) {
			if (victim->GetPedState() == PED_DEAD || victim->m_pedInObjective != this ||
				victim->GetObjective() != OBJECTIVE_KILL_CHAR_ON_FOOT &&
					victim->GetObjective() != OBJECTIVE_KILL_CHAR_ANY_MEANS &&
					victim->GetObjective() != OBJECTIVE_KILL_CHAR_ON_BOAT) {
				victim = nil;
			} else {
				GetMeleeAttackCoords(attackCoord, i, 2.0f);
				if ((attackCoord - GetPosition()).MagnitudeSqr() > 12.25f)
					m_pFight->m_pMeleeList[i] = nil;
			}
		}
	}
	if (m_pFight->m_pMeleeList[0] == this && m_pFight->m_pMeleeList[1] == this && m_pFight->m_pMeleeList[2] == this &&
		m_pFight->m_pMeleeList[4] == this && m_pFight->m_pMeleeList[5] == this)
		m_bNoPosForMeleeAttack = true;
	else
		m_bNoPosForMeleeAttack = false;
}

void
CPlayerPed::GetMeleeAttackCoords(CVector &coords, int8 dir, float dist)
{
	coords = GetPosition();
	switch (dir) {
	case 0: coords.y += dist; break;
	case 1:
		coords.x += dist * 0.8660254f;
		coords.y += dist * 0.5f;
		break;
	case 2:
		coords.x += dist * 0.8660254f;
		coords.y -= dist * 0.5f;
		break;
	case 3: coords.y -= dist; break;
	case 4:
		coords.x -= dist * 0.8660254f;
		coords.y -= dist * 0.5f;
		break;
	case 5:
		coords.x -= dist * 0.8660254f;
		coords.y += dist * 0.5f;
		break;
	default: break;
	}
}

void
CPlayerPed::RemovePedFromMeleeList(CPed *ped)
{
	for (int16 i = 0; i < 6; i++) {
		if (m_pFight->m_pMeleeList[i] == ped) {
			m_pFight->m_pMeleeList[i] = NULL;
			ped->m_attackTimer = 0;
			return;
		}
	}
}

void
CPlayerPed::SetNearbyPedsToInteractWithPlayer()
{
	if (CGame::noProstitutes)
		return;
	for (int i = 0; i < m_numNearPeds; i++) {
		CPed *nearPed = m_nearPeds[i];
		if (nearPed && nearPed->m_objectiveTimer < CTimer::GetTimeInMilliseconds() &&
			!CTheScripts::IsPlayerOnAMission()) {
			int mi = nearPed->GetModelIndex();
			if (CPopulation::CanSolicitPlayerOnFoot(mi)) {
				CVector distToMe = nearPed->GetPosition() - GetPosition();
				CVector dirToMe = GetPosition() - nearPed->GetPosition();
				const CVector &nearForward = nearPed->GetForward();
				const CVector &ourForward = GetForward();
				dirToMe.Normalise();
				float facing = DotProduct(nearForward, ourForward);
				if (DotProduct(dirToMe, nearForward) > 0.707f && facing < -0.707f && distToMe.MagnitudeSqr() < 9.0f &&
					nearPed->GetObjective() == OBJECTIVE_NONE) {
					nearPed->SetObjective(OBJECTIVE_SOLICIT_FOOT, this);
					nearPed->m_objectiveTimer = CTimer::GetTimeInMilliseconds() + 10000;
					nearPed->Say(SOUND_PED_SOLICIT);
				}
			} else if (CPopulation::CanSolicitPlayerInCar(mi)) {
				if (InVehicle() && m_pMyVehicle && m_pMyVehicle->IsVehicleNormal() &&
					m_pMyVehicle->m_vehType == VEHICLE_TYPE_CAR) {
					CVector distToVeh = nearPed->GetPosition() - m_pMyVehicle->GetPosition();
					if (distToVeh.MagnitudeSqr() < 25.0f && m_pMyVehicle->IsRoomForPedToLeaveCar(CAR_DOOR_LF, NULL) &&
						nearPed->GetObjective() == OBJECTIVE_NONE)
						nearPed->SetObjective(OBJECTIVE_SOLICIT_VEHICLE, m_pMyVehicle);
				}
			}
		}
	}
}

uint8 *
CPlayerPed::GetMultiplayerFlags()
{
	return &m_multiplayerFlags;
}

bool
CPlayerPed::HasBonus() const
{
	if (HasQuadDamage() || HasBonus2() || HasBonus4() || CDarkel::FrenzyOnGoing() || (m_multiplayerFlags >> 4 & 1))
		return true;
	return false;
}

bool
CPlayerPed::HasQuadDamage() const
{
	return m_multiplayerFlags & 1;
}

bool
CPlayerPed::HasBonus2() const
{
	return m_multiplayerFlags >> 1 & 1;
}

bool
CPlayerPed::HasBonus4() const
{
	return m_multiplayerFlags >> 2 & 1;
}

void
CPlayerPed::RestoreCarHandling()
{
	if ((m_multiplayerFlags >> 4 & 1) && m_pMyVehicle) {
		if (m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_CAR)
			((CAutomobile *)m_pMyVehicle)->m_fTraction = 1.0f;
		else
			((CBike *)m_pMyVehicle)->m_fTraction = 1.0f;
	}
	m_multiplayerFlags = 0;
	unk_CF0 = 0;
}

void
CPlayerPed::unk_2394a8(int32 time)
{
}
void
CPlayerPed::unk_2394b0(int32 time)
{
}
void
CPlayerPed::unk_2394b8(int32 time)
{
}

void
CPlayerPed::GiveCarHandling(uint32 type)
{
}

void
CPlayerPed::StartFreeAim()
{
	unk_788 = -1;
	m_bFreeAim = true;
	m_pFreeAimTarget->SetPosition(GetInitialFreeAimPosition());
	REPLAY(MouseBeginsAiming(this);)
	CVector dist =
		m_pFreeAimTarget->GetPosition() - TheCamera.Cams[TheCamera.ActiveCam].GetFreeAimPositionAbovePlayer(this);
	float targetAngle = CGeneral::GetAngleBetweenPoints(dist.x, dist.y, 0.0f, 0.0f);
	float angle =
		CGeneral::LimitAngle(targetAngle - CGeneral::GetAngleBetweenPoints(GetForward().x, GetForward().y, 0.0f, 0.0f));
	if (angle <= -110.0f || angle >= 110.0f) {
		dist.Normalise();
		m_fRotationDest = m_fRotationCur = atan2f(-dist.x, dist.y);
	}
	bCanPointGunAtTarget = true;
	CWeaponEffects::MarkTarget(m_pFreeAimTarget->GetPosition(), 255, 255, 255, 255, 0.8f, m_pFreeAimTarget);
	SetWeaponLockOnTarget(m_pFreeAimTarget);
	bDontAllowWeaponChange = true;
	SetPointGunAt(m_pFreeAimTarget);
	bool inVehicle = m_bFreeAim && m_pMyVehicle && InVehicle();
	if (inVehicle) {
		m_vecLastVehiclePos = m_pMyVehicle->GetPosition();
		SetVehicleAnim(nil);
		RslAnimBlendElementGroupRemoveAssociations(GetClump(), 0);
		if (m_pMyVehicle->GetVehicleType() != VEHICLE_TYPE_BIKE) {
			CAnimBlendAssociation *assoc;
			if (m_pMyVehicle->GetPassenger(1) == this || m_pMyVehicle->GetPassenger(3) == this) {
				bSitsLeft = true;
				assoc = AddAnimation(GetClump(), ASSOCGRP_VEHICLEAIM, ANIM_VEHICLEAIM_LHS_START);
			} else {
				bSitsLeft = false;
				assoc = AddAnimation(GetClump(), ASSOCGRP_VEHICLEAIM, ANIM_VEHICLEAIM_RHS_START);
			}
			assoc->SetFinishCallback(VehicleAimAnimCB, this);
		}
		m_pFreeAimTarget->SetPosition(GetInitialFreeAimPosition());
		bAimsFromVehicle = true;
	}
}

CVector
CPlayerPed::GetInitialFreeAimPosition() const
{
	CPlayerPed *ped = (CPlayerPed *)this; // CPlaceable has no const accessors yet
	CVector pos;
	CWeaponInfo *info = CWeaponInfo::GetWeaponInfo(m_weapons[m_currentWeapon].m_eWeaponType);

	bool free = ped->m_bFreeAim && m_pMyVehicle && ped->InVehicle();
	if (free || ped->GetPedState() == PED_PASSENGER) {
		pos = m_pMyVehicle->GetPosition();
		if (ped->bDriveByAimsAhead)
			pos = pos + info->m_fRange * m_pMyVehicle->GetForward();
		else if (ped->bSitsLeft)
			pos = pos - info->m_fRange * m_pMyVehicle->GetRight();
		else
			pos = pos + info->m_fRange * m_pMyVehicle->GetRight();
		return pos;
	}
	if (m_pPointGunAt == NULL) {
		ped->GetPedBoneWorldPosition(pos, PED_HANDR);
		pos = pos + info->m_fRange * ped->GetForward();
		return pos;
	}

	CVector forward = ped->GetForward();
	CVector dir = m_pPointGunAt->GetPosition() - ped->GetPosition();
	forward.Normalise();
	dir.Normalise();
	float dot = DotProduct(forward, dir);
	acosf(dot); // not used

	CMatrix invPlayer;
	Invert(ped->GetMatrix(), invPlayer);

	if (dot >= Cos(DEGTORAD(110.0f))) {
		CMatrix unused;
		pos = invPlayer * m_pPointGunAt->GetPosition();
		pos.Normalise();
		pos = pos * 15.0f;
		pos = ped->GetMatrix() * pos;
	} else {
		dir = ped->GetForward() * 15.0f;
		CMatrix rotation;
		rotation.SetTranslate(0.0f, 0.0f, 0.0f);
		CVector local = invPlayer * m_pPointGunAt->GetPosition();
		float angle;
		if (local.x < 0.0f)
			angle = 105.0f;
		else
			angle = -105.0f;
		rotation.SetRotateZ(DEGTORAD(angle));
		dir = rotation * dir;
		dir += ped->GetPosition();
		dir.z = m_pPointGunAt->GetPosition().z;
		pos = dir;
	}
	return pos;
}

void
CPlayerPed::Render()
{
	if (!bIsHidden)
		CPed::Render();
}

void
CPlayerPed::CheatWantedLevel(int32 level)
{
	m_Wanted.CheatWantedLevel(level);
}

void
CPlayerPed::ClearWeaponTarget(bool unk)
{
	if (m_nPedType == PEDTYPE_PLAYER1) {
		SetWeaponLockOnTarget(NULL);
		if (!GetFight(this)->bIsHeld)
			GetFight(this)->SetOpponent(this, nil, false);
		TheCamera.ClearPlayerWeaponMode();
		CWeaponEffects::ClearCrossHair();
	}
	ClearPointGunAt();
	m_bFreeAim = 0;
	if (!unk)
		m_pLastTarget = 0;
	if (bAimsFromVehicle) {
		m_pLookTarget = NULL;
		bAimsFromVehicle = false;
	}
}

void
CPlayerPed::RotatePlayerToTrackTarget()
{
	if (CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM))
		return;
	if (GetPedState() == PED_FIGHT)
		return;
	if (GetFight(this)->GetLookMode(this) != 5)
		return;
	float maxAngle = DEGTORAD(25.0f);
	float angleDiff = CGeneral::LimitRadianAngle(m_fRotationCur -
		atan2f(GetPosition().x - m_pPointGunAt->GetPosition().x, m_pPointGunAt->GetPosition().y - GetPosition().y));
	if (angleDiff < -maxAngle) {
		float correction = angleDiff + maxAngle;
		m_fRotationCur -= correction;
		m_fRotationDest -= correction;
	} else if (angleDiff > maxAngle) {
		float correction = angleDiff - maxAngle;
		m_fRotationCur -= correction;
		m_fRotationDest -= correction;
	}
}

bool
CPlayerPed::MovementDisabledBecauseOfTargeting()
{
	if (!CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM) && m_pPointGunAt)
		return true;
	if (m_bFreeAim)
		return true;
	return false;
}

bool
CPlayerPed::CanIKReachThisTarget(CVector target, CWeapon *weapon, bool zRotImportant)
{
	if (zRotImportant) {
		float angle = CGeneral::LimitRadianAngle(
			CGeneral::GetRadianAngleBetweenPoints(target.x, target.y, GetPosition().x, GetPosition().y) -
			m_fRotationCur);
		if (!CWeaponInfo::GetWeaponInfo(weapon->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM) &&
			Abs(angle) > HALFPI)
			return false;
	}
	if (!CWeaponInfo::GetWeaponInfo(weapon->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM)) {
		float dist = Sqrt(SQR(target.x - GetMatrix().px) + SQR(target.y - GetMatrix().py));
		bool tooHigh = Abs(target.z - GetMatrix().pz) > dist;
		if (tooHigh)
			return false;
	}
	return true;
}

void
CPlayerPed::MakeObjectTargettable(int32 handle)
{
	for (int32 i = 0; i < 4; i++)
		if (m_nTargettableObjects[i] == handle)
			return;
	for (int32 i = 0; i < 4; i++)
		if (!CPools::GetObjectPool()->GetAt(m_nTargettableObjects[i])) {
			m_nTargettableObjects[i] = handle;
			return;
		}
}

bool
CPlayerPed::DoesTargetHaveToBeBroken(CVector target, CWeapon *weaponUsed)
{
	if (m_bFreeAim)
		return false;
	CVector distVec = target - GetPosition();
	if (distVec.Magnitude() > CWeaponInfo::GetWeaponInfo(weaponUsed->m_eWeaponType)->m_fRange)
		return true;
	return false;
}

cPedFight *
CPlayerPed::GetFightObject()
{
	if (gbOldFightSystem)
		return &m_fight;
	return &m_pFight->m_fight;
}

cPedFight *
CPlayerPed::unk_vt74()
{
	if (gbOldFightSystem)
		return &m_fight;
	return &m_pFight->m_fight;
}

cFightAttackers *
CPlayerPed::GetFightAttackers()
{
	return &m_pFight->m_attackers;
}

bool
CPlayerPed::HandleSprintEnergy(bool sprint, float use)
{
	float energy = CTimer::GetTimeStep() * use;
	if (sprint) {
		if (CWorld::Players[CWorld::PlayerInFocus].m_bInfiniteSprint || m_bAdrenalineActive || use == 0.0f)
			return true;
		if (m_fCurrentStamina > -100.0f) {
			m_fCurrentStamina = Max(-100.0f, m_fCurrentStamina - energy);
			return true;
		}
	} else {
		m_fCurrentStamina += energy * 0.5f;
		if (m_fMaxStamina < m_fCurrentStamina)
			m_fCurrentStamina = m_fMaxStamina;
	}
	return false;
}

float
CPlayerPed::ControlButtonSprint(int32 type)
{
	bool canSprint = false;
	CPad *pad = GetPadFromPlayer(nil);
	if (!bCannotSprint && (m_fSprintCounter > 0.0f || m_fCurrentStamina > 0.0f))
		canSprint = true;
	if (pad->AccelerateJustDown() && canSprint)
		m_fSprintCounter = Min(aSprintTypes[type].max, m_fSprintCounter + aSprintTypes[type].pressEnergy);
	else if (pad->GetSprint() && canSprint)
		m_fSprintCounter = Max(1.0f, m_fSprintCounter - aSprintTypes[type].holdLoss * CTimer::GetTimeStep());
	else if (m_fSprintCounter > 0.0f)
		m_fSprintCounter = Max(0.0f, m_fSprintCounter - aSprintTypes[type].freeLoss * CTimer::GetTimeStep());

	float result = 0.0f;
	float use = 1.0f;
	if (m_fSprintCounter > aSprintTypes[type].threshold) {
		result = m_fSprintCounter / aSprintTypes[type].threshold;
		use = aSprintTypes[type].pressUse;
	} else if (m_fSprintCounter > 0.0f && canSprint) {
		result = 1.0f;
		use = aSprintTypes[type].holdUse;
	}
	if (result > 0.0f) {
		if (HandleSprintEnergy(true, use))
			return aSprintTypes[type].speed * Max(0.0f, result - 1.0f) + 1.0f;
		m_fSprintCounter = 0.0f;
	}
	return 0.0f;
}

float
CPlayerPed::GetButtonSprintResults(int32 type)
{
	if (m_fSprintCounter > 5.0f)
		return aSprintTypes[type].speed * Max(0.0f, m_fSprintCounter / 5.0f - 1.0f) + 1.0f;
	if (m_fSprintCounter > 0.0f)
		return 1.0f;
	return 0.0f;
}

CEntity *
CPlayerPed::GetFreeAimTarget()
{
	return m_pFreeAimTarget;
}

void
CPlayerPed::ProcessVehicleAim()
{
	if (!HasDriveByWeapon(this)) {
		if (bAimsFromVehicle) {
			StopVehicleAim();
			ClearWeaponTarget();
			ClearLookFlag();
			SetPedState(PED_PASSENGER);
			SetLastPedState(PED_PASSENGER);
			TheCamera.Restore();
		}
	} else if (m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_BIKE) {
		AimFromBike(GetFreeAimTarget()->GetPosition());
	} else {
		AimFromCar(GetFreeAimTarget()->GetPosition());
	}
}

bool
CPlayerPed::unk_23ad18()
{
	CVector unused; // 16 bytes on the stack that nothing uses
	return false;
}

void
CPlayerPed::SetWeaponLockOnTarget(CEntity *target)
{
	CPed::SetWeaponLockOnTarget(target);
	if (!CGame::nastyGame && target) {
		if (m_pLastTarget)
			m_pLastTarget->CleanUpOldReference(&m_pLastTarget);
		m_pLastTarget = target;
		target->RegisterReference(&m_pLastTarget);
	}
}

bool
CPlayerPed::HasBonus20() const
{
	return m_multiplayerFlags >> 5 & 1;
}

void
CPlayerPed::unk_23adb0()
{
}
void
CPlayerPed::unk_23adb8()
{
}

void
CPlayerPed::StopFreeAim()
{
	m_bFreeAim = false;
}

CPlayerTargets *
CPlayerPed::GetTargets()
{
	return &m_pFight->m_targets;
}

bool
CPlayerPed::IsPlayingFullSwimAnim()
{
	for (CAnimBlendLink *link = RslElementGroupGetAnimBlend(GetClump())->link.next; link; link = link->next)
		if (((CAnimBlendAssociation *)link)->flags & ASSOC_SWIM)
			if (!(((CAnimBlendAssociation *)link)->flags & ASSOC_PARTIAL))
				return true;
	return false;
}

inline CPlayerFight::~CPlayerFight() {}
