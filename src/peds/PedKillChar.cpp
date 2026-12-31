// The objectives that kill somebody on foot
#include "camera.h"
#include "script.h"
#include "pedmisc.h"

bool unk_199bb8(); // 0x199BB8: TheCamera.m_WideScreenOn, a function without this

// A ped of a mission gets a target or shoots: does it stand upright?
void
CPed::unk_1009f8(bool)
{
	if (CharCreatedBy == MISSION_CHAR && !bDucksLikeRandomChar) {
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

// whether the ped sits on passenger seat n of the vehicle
static inline bool
IsPassengerNo(CPed *ped, int32 n)
{
	return ped == ped->m_pMyVehicle->GetPassenger(n);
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
						Say(SOUND_PED_ATTACK);
						SetSeek(GetPedInObjective(), wepRangeAdjusted);
						bIsRunning = true;
						if (m_nPedType == PEDTYPE_COP && FindPlayerPed()->m_Wanted.m_CurrentCops > 1) {
							if (CGeneral::GetRandomNumber() & 1)
								Say(SOUND_PED_GUNAIMEDAT3);
							else
								Say(SOUND_PED_GUNAIMEDAT2);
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
				GetPedInObjective()->m_pMyVehicle->GetModelIndex() != MI_6ATV) ||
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
	} else if (GetWeapon()->m_eWeaponType == WEAPONTYPE_NIGHTSTICK ||
		GetWeapon()->m_eWeaponType == WEAPONTYPE_GOLFCLUB || GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT ||
		GetWeapon()->m_eWeaponType == WEAPONTYPE_SCREWDRIVER || GetWeapon()->m_eWeaponType == WEAPONTYPE_KNIFE ||
		GetWeapon()->m_eWeaponType == WEAPONTYPE_HAMMER || GetWeapon()->m_eWeaponType == WEAPONTYPE_CLEAVER ||
		GetWeapon()->m_eWeaponType == WEAPONTYPE_MACHETE || GetWeapon()->m_eWeaponType == WEAPONTYPE_KATANA ||
		GetWeapon()->m_eWeaponType == WEAPONTYPE_CHAINSAW) {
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
				if (GetFight(this)->bIsHeld || GetFight(this)->IsInShovedFall() ||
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
