// Bicycle.cpp: CBicycle, the BMX. The class is new in VCS; all names are ours. Functions in address order (0x24EBC8 ...
// 0x25397F)
#include "formats.h"
#include "notext.h"
#include "newvehicles.h"
#include "ped.h"
#include "world.h"
#include "timer.h"
#include "general.h"
#include "modelindices.h"
#include "carctrl.h"
#include "handling.h"
#include "camera.h"
#include "animation.h"
#include "pad.h"
#include "carai.h"
#include "shadows.h"
#include "specialfx.h"

bool gBicycleSuspension = true; // 0x487410, name ours

CBicycle::CBicycle(int32 id, uint8 CreatedBy) : CBike(id, CreatedBy)
{
	m_vehType = VEHICLE_TYPE_BICYCLE;
	m_rideAnim.m_animGroup = ASSOCGRP_BMX;
	m_fJumpTimer = 0.0f;
	m_fPedalSpeed = 0.0f;
	m_fChassisLeanOffset = 0.0f;
	m_fCrankAngle = 0.0f;
	m_fRightPedalAngle = 0.0f;
	m_fLeftPedalAngle = 0.0f;
	unk_5E8[0] = 0;
	unk_5E8[1] = 0;
	m_bFootDown = false;

	CVector frontPos, rearPos;
	RslMatrix mat;
	GetRelativeMatrix(&mat, m_aBikeNodes[BIKE_WHEEL_FRONT], m_aBikeNodes[BIKE_WHEEL_FRONT]);
	frontPos = CVector(mat.pos);
	GetRelativeMatrix(&mat, m_aBikeNodes[BIKE_WHEEL_REAR], m_aBikeNodes[BIKE_WHEEL_REAR]);
	rearPos = CVector(mat.pos);
	m_fWheelBase = frontPos.y - rearPos.y;
	m_fWheelRatio = frontPos.y / m_fWheelBase;
}

CBicycle::~CBicycle() {}

void
CBicycle::ProcessControl()
{
	CBike::ProcessControl();
	if (pDriver && pDriver->m_objective != OBJECTIVE_LEAVE_CAR)
		ProcessRiderAnimation(pDriver, 0);
}

// The part of the vehicle that depends on its status
bool
CBicycle::ProcessStatus(int32 *flags, bool unkFlag)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex());

	GetAutoPilot()->SetSlowedDownBecauseOfCars(false);
	GetAutoPilot()->SetSlowedDownBecauseOfPeds(false);
	m_bFootDown = false;

	switch (GetStatus()) {
	case STATUS_PLAYER:
		*flags += 2;
		bIsBeingPickedUp = false;
		if (pDriver && pDriver->IsPlayer()) {
			ProcessControlInputs(pDriver->m_nPedType);

			CPad *pad = CPad::GetPad(0);
			CPlayerPed *player = (CPlayerPed *)pDriver;

			float force = 0.0f;
			if (m_rideAnim.m_fLeanInput < 0.0f) {
				m_vecCentreOfMass.y = pHandling->CentreOfMass.y + m_rideAnim.m_fLeanInput * pBikeHandling->fLeanBakCOM;
				if (m_fBrakePedal == 0.0f && !bIsHandbrakeOn || m_nWheelsOnGround == 0) {
					force = (0.5f * m_fGasPedal + 0.5f) * m_rideAnim.m_fLeanInput * m_fTurnMass *
						pBikeHandling->fLeanBackForce * MinF(GetMoveSpeed().Magnitude(), 0.1f);
					ApplyTurnForce(-force * CTimer::GetTimeStep() * GetUp(), m_vecCentreOfMass + GetForward());
				}
			} else {
				m_vecCentreOfMass.y = pHandling->CentreOfMass.y + m_rideAnim.m_fLeanInput * pBikeHandling->fLeanFwdCOM;
				if (m_fBrakePedal < 0.0f || m_nWheelsOnGround == 0) {
					force = m_rideAnim.m_fLeanInput * m_fTurnMass * pBikeHandling->fLeanFwdForce *
						MinF(GetMoveSpeed().Magnitude(), 0.1f);
					ApplyTurnForce(-force * CTimer::GetTimeStep() * GetUp(), m_vecCentreOfMass + GetForward());
				}
			}

			PruneReferences();
			if (GetStatus() == STATUS_PLAYER)
				DoDriveByShootings();
			unk_345078(flags);

			// turning in the air
			if (m_aSuspensionSpringRatio[0] == 1.0f && m_aSuspensionSpringRatio[1] == 1.0f &&
				m_aSuspensionSpringRatio[2] == 1.0f && m_aSuspensionSpringRatio[3] == 1.0f) {
				float turn = DotProduct(m_vecTurnSpeed, GetUp());
				if (turn < 0.04f && pad->GetSteeringLeftRight() < 0.0f ||
					turn > -0.04f && pad->GetSteeringLeftRight() > 0.0f) {
					float force = pad->GetSteeringLeftRight() / 128.0f * CTimer::GetTimeStep();
					float turnMass = 0.002f * m_fTurnMass;
					ApplyTurnForce(force * turnMass * GetRight(), GetForward());
				}
			}

			ProcessJump();

			CAnimBlendAssociation *sprintAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)pDriver->m_rslObject, ANIM_BMX_SPRINT);
			if (player->ControlButtonSprint(1) > 1.2f ||
				player->GetButtonSprintResults(1) > 1.0f && sprintAssoc && sprintAssoc->blendAmount > 0.5f) {
				bExtraSpeed = true;
				m_fPedalSpeed = player->m_fSprintCounter;
			} else {
				player->HandleSprintEnergy(false, 0.3f * MaxF(1.0f - pad->GetAccelerate() / 510.0f, 0.5f));
				if (player->GetButtonSprintResults(1) > 0.0f) {
					m_fPedalSpeed = 4.9f;
					if (m_fGasPedal == 0.0f && m_fBrakePedal == 0.0f)
						m_fGasPedal = 1.0f;
				} else if (player->m_fCurrentStamina < 0.0f) {
					if (pad->AccelerateJustDown())
						m_fPedalSpeed = 4.9f;
					else
						m_fPedalSpeed = MaxF(m_fPedalSpeed - 0.4f, 0.0f);
				} else
					m_fPedalSpeed = 0.0f;
			}
		}
		break;

	case STATUS_PLAYER_PLAYBACKFROMBUFFER: *flags += 2; break;

	case STATUS_SIMPLE:
		CCarAI::UpdateCarAI(this);
		CPhysical::ProcessControl();
		CCarCtrl::UpdateCarOnRails(this, unkFlag);

		m_nWheelsOnGround = 2;
		m_nDriveWheelsOnGroundPrev = m_nDriveWheelsOnGround;
		m_nDriveWheelsOnGround = 2;

		pHandling->Transmission.CalculateGearForSimpleCar(GetAutoPilot()->m_fMaxTrafficSpeed / 50.0f, m_nCurrentGear);

		m_aWheelRotation[BIKEWHEEL_FRONT] +=
			ProcessWheelRotation(WHEEL_STATE_NORMAL, GetForward(), GetMoveSpeed(), 0.5f * mi->m_wheelScale);
		m_aWheelRotation[BIKEWHEEL_REAR] +=
			ProcessWheelRotation(WHEEL_STATE_NORMAL, GetForward(), GetMoveSpeed(), 0.5f * mi->m_rearWheelScale);

		PlayHornIfNecessary();
		ReduceHornCounter();
		bVehicleColProcessed = false;
		bAudioChangingGear = false;
		bWheelieCam = false;
		m_fPedalSpeed = 0.0f;
		break;

	case STATUS_PHYSICS:
		CCarAI::UpdateCarAI(this);
		CCarCtrl::SteerAICarWithPhysics(this);
		PlayHornIfNecessary();

		*flags += 2;
		bWheelieCam = false;

		if (bIsBeingCarJacked) {
			m_fGasPedal = 0.0f;
			m_fBrakePedal = 1.0f;
			SetHandbrake(true);
		} else
			bIsBeingPickedUp = false;
		if (m_fPedalSpeed > 0.0f) {
			if (m_fPedalSpeed > 5.0f)
				m_fPedalSpeed -= 0.02f * CTimer::GetTimeStep();
			else
				m_fPedalSpeed -= 0.01f * CTimer::GetTimeStep();
			if (m_fPedalSpeed < 0.0f)
				m_fPedalSpeed = 0.0f;
		}
		break;

	case STATUS_ABANDONED:
		m_fBrakePedal = 0.0f;
		if (GetMoveSpeed().MagnitudeSqr() < 0.01f || bIsStanding)
			SetHandbrake(true);
		else
			SetHandbrake(false);

		m_fGasPedal = 0.0f;
		m_nCarHornTimer = 0;

		if ((pDriver || m_nNumMaxPassengers != 0 && GetPassenger(0) || bIsBeingCarJacked) && !bIsStanding)
			*flags += 2;
		m_rideAnim.m_fPedLeanAmountLR = 0.0f;
		m_rideAnim.m_fPedLeanAmountUD = 0.0f;
		bWheelieCam = false;
		m_fPedalSpeed = 0.0f;

		if (bIsBeingCarJacked) {
			m_fGasPedal = 0.0f;
			m_fBrakePedal = 1.0f;
			SetHandbrake(true);
		}
		break;

	case STATUS_PLAYER_DISABLED:
		if (GetMoveSpeed().MagnitudeSqr() < 0.01f) {
			m_fBrakePedal = 1.0f;
			SetHandbrake(true);
		} else {
			m_fBrakePedal = 0.0f;
			SetHandbrake(false);
		}

		m_fSteerAngle = 0.0f;
		m_fGasPedal = 0.0f;
		m_nCarHornTimer = 0;

		*flags += 2;
		bWheelieCam = false;
		m_fPedalSpeed = 0.0f;
		break;

	case STATUS_WRECKED:
		m_fBrakePedal = 0.05f;
		SetHandbrake(true);

		m_fSteerAngle = 0.0f;
		m_fGasPedal = 0.0f;
		m_nCarHornTimer = 0;

		bIsStanding = false;
		bWheelieCam = false;
		m_fPedalSpeed = 0.0f;
		m_rideAnim.m_fPedLeanAmountLR = 0.0f;
		m_rideAnim.m_fPedLeanAmountUD = 0.0f;
		break;
	}

	CAnimBlendAssociation *leanAssoc = nil;
	CAnimBlendAssociation *drivebyAssoc = nil;
	if (pDriver) {
		leanAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)pDriver->m_rslObject, ANIM_BIKE_LEANF);
		if (!leanAssoc || leanAssoc->blendAmount < 0.5f)
			leanAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)pDriver->m_rslObject, ANIM_BIKE_LEANB);
		drivebyAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)pDriver->m_rslObject, ANIM_BIKE_DRIVEBY_LHS);
		if (!drivebyAssoc || drivebyAssoc->blendAmount < 0.5f)
			drivebyAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)pDriver->m_rslObject, ANIM_BIKE_DRIVEBY_RHS);
		if (!drivebyAssoc || drivebyAssoc->blendAmount < 0.5f)
			drivebyAssoc = RslAnimBlendElementGroupGetAssociation(
				(RslElementGroup *)pDriver->m_rslObject, ANIM_BIKE_DRIVEBY_FORWARD);
	}
	if (leanAssoc && leanAssoc->blendAmount > 0.5f || drivebyAssoc && drivebyAssoc->blendAmount > 0.5f) {
		// nobody pedals
		m_fGasPedal = 0.0f;
		if (!bIsHandbrakeOn &&
			(m_aSuspensionSpringRatio[0] < 1.0f || m_aSuspensionSpringRatio[1] < 1.0f ||
				m_aSuspensionSpringRatio[2] < 1.0f || m_aSuspensionSpringRatio[3] < 1.0f))
			m_bFootDown = true;
	} else if (m_fPedalSpeed > 5.0f && (m_aSuspensionSpringRatio[2] < 1.0f || m_aSuspensionSpringRatio[3] < 1.0f)) {
		float push = DotProduct(GetMoveSpeed(), GetForward());
		push = 2.4f - push / pHandling->Transmission.fMaxCruiseVelocity * 1.5f;
		if (push > 2.0f)
			push = 2.0f;
		else if (push < 0.0f)
			push = 0.0f;
		float force = 0.3f * m_fMass;
		float time = 0.008f * CTimer::GetTimeStep();
		ApplyMoveForce(push * force * time * GetForward());
	}
	return true;
}

void
CBicycle::ProcessRiderAnimation(CPed *rider, int32)
{
	if (bOffscreen == true && (!rider || !rider->IsPlayer()))
		return;

	unk_5E8[0] = 1;
	unk_5E8[1] = 1;

	CAnimBlendAssociation *jumpAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)rider->m_rslObject, ANIM_BMX_BUNNYHOP);
	if (jumpAssoc) {
		m_fCrankAngle = (1.0f - jumpAssoc->blendAmount) * m_fCrankAngle + jumpAssoc->blendAmount * HALFPI;
		m_fLeftPedalAngle = m_fRightPedalAngle = -m_fCrankAngle;
		return;
	}

	if (rider->IsPlayer())
		rider->SetMoveState(PEDMOVE_NONE);

	float speed = DotProduct(GetMoveSpeed(), GetForward());
	CAnimBlendAssociation *rideAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)rider->m_rslObject, ANIM_BMX_PEDAL);
	CAnimBlendAssociation *sprintAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)rider->m_rslObject, ANIM_BMX_SPRINT);
	CAnimBlendAssociation *leftAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)rider->m_rslObject, ANIM_BIKE_LEFT);
	CAnimBlendAssociation *rightAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)rider->m_rslObject, ANIM_BIKE_RIGHT);
	CAnimBlendAssociation *leanAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)rider->m_rslObject, ANIM_BIKE_LEANF);
	CAnimBlendAssociation *drivebyAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)rider->m_rslObject, ANIM_BIKE_DRIVEBY_LHS);
	if (!drivebyAssoc)
		drivebyAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)rider->m_rslObject, ANIM_BIKE_DRIVEBY_RHS);
	if (!drivebyAssoc)
		drivebyAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)rider->m_rslObject, ANIM_BIKE_DRIVEBY_FORWARD);

	float maxLean = 0.4f;
	if (m_fPedalSpeed > 5.0f)
		maxLean = 0.7f;
	if (Abs(m_rideAnim.m_fLeanLRAngle) < maxLean && m_rideAnim.m_fLeanInput < maxLean && speed > 0.01f &&
		!drivebyAssoc) {
		// pedalling
		bool started = false;
		speed *= 3.0f;
		if (m_fPedalSpeed > 5.0f && speed < 2.5f) {
			if (!sprintAssoc || sprintAssoc->blendAmount < 1.0f && sprintAssoc->blendDelta <= 0.0f) {
				sprintAssoc = CAnimManager::Instance()->BlendAnimation(
					(RslElementGroup *)rider->m_rslObject, m_rideAnim.m_animGroup, ANIM_BMX_SPRINT, 4.0f);
				started = true;
			}
			sprintAssoc->flags |= ASSOC_RUNNING;
			if (rideAssoc) {
				rideAssoc->flags |= ASSOC_RUNNING;
				rideAssoc->speed = speed;
			} else {
				sprintAssoc->speed = speed * 0.5f;
				rideAssoc = sprintAssoc;
			}
		} else if (m_fGasPedal != 0.0f || m_fPedalSpeed > 0.0f || GetStatus() == STATUS_SIMPLE) {
			if (!rideAssoc || rideAssoc->blendAmount < 1.0f && rideAssoc->blendDelta <= 0.0f) {
				rideAssoc = CAnimManager::Instance()->BlendAnimation(
					(RslElementGroup *)rider->m_rslObject, m_rideAnim.m_animGroup, ANIM_BMX_PEDAL, 4.0f);
				started = true;
			}
			rideAssoc->flags |= ASSOC_RUNNING;
			rideAssoc->speed = speed;
		} else {
			// rolling
			if (!rideAssoc || rideAssoc->blendAmount < 1.0f && rideAssoc->blendDelta <= 0.0f) {
				rideAssoc = CAnimManager::Instance()->BlendAnimation(
					(RslElementGroup *)rider->m_rslObject, m_rideAnim.m_animGroup, ANIM_BMX_PEDAL, 4.0f);
				started = true;
			}
			rideAssoc->flags &= ~ASSOC_RUNNING;
			if (!bIsHandbrakeOn &&
				(m_aSuspensionSpringRatioPrev[0] < 1.0f || m_aSuspensionSpringRatioPrev[1] < 1.0f ||
					m_aSuspensionSpringRatioPrev[2] < 1.0f || m_aSuspensionSpringRatioPrev[3] < 1.0f))
				m_bFootDown = true;
		}

		if (rideAssoc) {
			float angle = -1000.0f;
			if (started) {
				if (leftAssoc && leftAssoc->blendAmount > 0.5f)
					angle = PI;
				else if (rightAssoc && rightAssoc->blendAmount > 0.5f)
					angle = 0.0f;
				else if (leanAssoc && leanAssoc->blendAmount > 0.5f)
					angle = HALFPI;
			}
			if (angle > -1000.0f) {
				angle = -angle / TWOPI;
				if (angle < 0.0f)
					angle += 1.0f;
				rideAssoc->SetCurrentTime(angle * rideAssoc->hierarchy->totalLength);
				m_fCrankAngle = angle;
			} else
				m_fCrankAngle = -(rideAssoc->currentTime * TWOPI / rideAssoc->GetTotalLength());
		} else
			m_fCrankAngle *= Pow(0.97f, CTimer::GetTimeStep());

		if (Abs(m_rideAnim.m_fPedLeanAmountLR) > 0.05f || Abs(m_rideAnim.m_fPedLeanAmountUD) > 0.05f) {
			m_rideAnim.m_fPedLeanAmountLR *= 0.95f;
			m_rideAnim.m_fPedLeanAmountUD *= 0.95f;
		}
	} else {
		if (rideAssoc && rideAssoc->blendDelta >= 0.0f && rideAssoc->blendAmount > 0.0f ||
			sprintAssoc && sprintAssoc->blendDelta >= 0.0f && sprintAssoc->blendAmount > 0.0f) {
			// fade the pedalling out first
			if (rideAssoc) {
				rideAssoc->blendDelta = -8.0f;
				rideAssoc->flags &= ~ASSOC_RUNNING;
			}
			if (sprintAssoc) {
				sprintAssoc->blendDelta = -8.0f;
				sprintAssoc->flags &= ~ASSOC_RUNNING;
			}
			m_rideAnim.m_fPedLeanAmountLR *= 0.95f;
			m_rideAnim.m_fPedLeanAmountUD *= 0.95f;
		} else
			ProcessRiderAnims(rider, this, &m_rideAnim, pBikeHandling, 0);

		if (rideAssoc || sprintAssoc) {
			if (!rideAssoc)
				rideAssoc = sprintAssoc;
			m_fCrankAngle = -(rideAssoc->currentTime * TWOPI / rideAssoc->GetTotalLength());
		} else
			m_fCrankAngle = 0.0f;

		if (leftAssoc && leftAssoc->blendAmount > 0.1f) {
			m_fCrankAngle = leftAssoc->blendAmount * PI + (1.0f - leftAssoc->blendAmount) * m_fCrankAngle;
			m_bFootDown = true;
		} else if (rightAssoc && rightAssoc->blendAmount > 0.1f) {
			m_fCrankAngle = (1.0f - rightAssoc->blendAmount) * m_fCrankAngle;
			m_bFootDown = true;
		} else if (leanAssoc && leanAssoc->blendAmount > 0.1f)
			m_fCrankAngle = leanAssoc->blendAmount * HALFPI + (1.0f - leanAssoc->blendAmount) * m_fCrankAngle;
		else
			m_fCrankAngle *= Pow(0.97f, CTimer::GetTimeStep());

		if (drivebyAssoc) {
			unk_5E8[1] = 0;
			m_bFootDown = true;
		}
	}

	if (rider->IsPlayer()) {
		bWheelieCam = false;
		if (m_aWheelTimer[BIKESUSP_F1] <= 0.0f && m_aWheelTimer[BIKESUSP_F2] <= 0.0f && GetForward().z > 0.0f &&
			(m_aWheelTimer[BIKESUSP_R1] > 0.0f || m_aWheelTimer[BIKESUSP_R2] > 0.0f)) {
			if (pBikeHandling->fWheelieAng - GetForward().z < 0.5f * pBikeHandling->fWheelieAng)
				bWheelieCam = true;
		} else if (m_aWheelTimer[BIKESUSP_R1] <= 0.0f && m_aWheelTimer[BIKESUSP_R2] <= 0.0f && GetForward().z < 0.0f &&
			(m_aWheelTimer[BIKESUSP_F1] > 0.0f || m_aWheelTimer[BIKESUSP_F2] > 0.0f)) {
			if (pBikeHandling->fStoppieAng - GetForward().z > 0.6f * pBikeHandling->fStoppieAng)
				bWheelieCam = true;
		}
	}
	m_fLeftPedalAngle = m_fRightPedalAngle = -m_fCrankAngle;
}

void
CBicycle::ProcessJump()
{
	CAnimBlendAssociation *assoc = nil;
	if (pDriver)
		assoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)pDriver->m_rslObject, ANIM_BMX_BUNNYHOP);

	if (GetStatus() == STATUS_PLAYER && pDriver && pDriver->IsPlayer()) {
		CPad *pad = CPad::GetPad(0);
		bool pressed = false;
		if (pad->GetLeftShoulder1JustDown())
			pressed = true;
		if (pressed && !pad->ArePlayerControlsDisabled() && m_fJumpTimer == 0.0f) {
			m_fJumpTimer += CTimer::GetTimeStep();
			assoc = CAnimManager::Instance()->BlendAnimation(
				(RslElementGroup *)pDriver->m_rslObject, m_rideAnim.m_animGroup, ANIM_BMX_BUNNYHOP, 8.0f);
			assoc->SetCurrentTime(0.0f);
			assoc->flags &= ~ASSOC_RUNNING;
		}

		if (m_fJumpTimer > 0.0f) {
			bool held = pad->NewState.LeftShoulder1 != 0;
			if (pad->ArePlayerControlsDisabled()) {
				m_fJumpTimer = 0.0f;
				if (assoc) {
					assoc->blendDelta = -8.0f;
					assoc->flags |= ASSOC_RUNNING | ASSOC_DELETEFADEDOUT;
				}
			} else if (!assoc)
				m_fJumpTimer = 0.0f;
			else if (held) {
				m_fJumpTimer += CTimer::GetTimeStep();
				if (m_fJumpTimer > 25.0f)
					m_fJumpTimer = 25.0f;
				assoc->SetCurrentTime(0.06f);
			} else {
				assoc->flags |= ASSOC_RUNNING;
				assoc->SetFinishCallback(FinishJumpCB, this);
			}
		} else if (assoc) {
			assoc->blendDelta = -8.0f;
			assoc->flags |= ASSOC_RUNNING | ASSOC_DELETEFADEDOUT;
		}

		if (assoc && assoc->blendAmount > 0.5f) {
			m_fGasPedal = 0.0f;
			FindPlayerPed()->m_fSprintCounter = 0.0f;
			if (!bIsHandbrakeOn &&
				(m_aSuspensionSpringRatio[0] < 1.0f || m_aSuspensionSpringRatio[1] < 1.0f ||
					m_aSuspensionSpringRatio[2] < 1.0f || m_aSuspensionSpringRatio[3] < 1.0f))
				m_bFootDown = true;
		}
	} else if (assoc) {
		assoc->blendDelta = -8.0f;
		assoc->flags |= ASSOC_RUNNING | ASSOC_DELETEFADEDOUT;
	}
}

// The end of the animation: the bicycle leaves the ground, the longer the button was held the higher
void
CBicycle::FinishJumpCB(CAnimBlendAssociation *assoc, void *arg)
{
	CBicycle *bicycle = (CBicycle *)arg;

	if ((bicycle->m_aWheelTimer[BIKESUSP_F1] > 0.0f || bicycle->m_aWheelTimer[BIKESUSP_F2] > 0.0f) &&
		(bicycle->m_aWheelTimer[BIKESUSP_R1] > 0.0f || bicycle->m_aWheelTimer[BIKESUSP_R2] > 0.0f)) {
		float force = 0.06f * bicycle->m_fMass;
		bicycle->ApplyMoveForce((MinF(bicycle->m_fJumpTimer / 25.0f, 1.0f) + 1.0f) * force * bicycle->GetUp());
	}
}

// How the chassis moves with the two wheels
void
CBicycle::GetChassisOffset(float *height, float *angle)
{
	float front = m_aWheelPosition[BIKEWHEEL_FRONT] - m_aWheelBasePosition[BIKEWHEEL_FRONT];
	float rear = m_aWheelPosition[BIKEWHEEL_REAR] - m_aWheelBasePosition[BIKEWHEEL_REAR];
	*height = m_fWheelRatio * rear + (1.0f - m_fWheelRatio) * front;
	*angle = Atan2(front - rear, m_fWheelBase);
}

void
CBicycle::PreRender()
{
	CVehicle::PreRender();

	CColModel *colModel = GetColModel();

	// Height of the wheels
	if (bVehicleColProcessed) {
		float ratio = 1.0f - m_aSuspensionSpringLength[BIKESUSP_F1] / m_aSuspensionLineLength[BIKESUSP_F1];
		if (m_aSuspensionSpringRatio[BIKESUSP_F2] < m_aSuspensionSpringRatio[BIKESUSP_F1])
			ratio = (m_aSuspensionSpringRatio[BIKESUSP_F2] - ratio) / (1.0f - ratio);
		else
			ratio = (m_aSuspensionSpringRatio[BIKESUSP_F1] - ratio) / (1.0f - ratio);
		float height = colModel->lines[BIKESUSP_F1].p0.z;
		if (ratio > 0.0f)
			height -= ratio * m_aSuspensionSpringLength[BIKESUSP_F1];
		m_aWheelPosition[BIKEWHEEL_FRONT] += (height - m_aWheelPosition[BIKEWHEEL_FRONT]) * 0.75f;

		ratio = 1.0f - m_aSuspensionSpringLength[BIKESUSP_R1] / m_aSuspensionLineLength[BIKESUSP_R1];
		if (m_aSuspensionSpringRatio[BIKESUSP_R2] < m_aSuspensionSpringRatio[BIKESUSP_R1])
			ratio = (m_aSuspensionSpringRatio[BIKESUSP_R2] - ratio) / (1.0f - ratio);
		else
			ratio = (m_aSuspensionSpringRatio[BIKESUSP_R1] - ratio) / (1.0f - ratio);
		height = colModel->lines[BIKESUSP_R1].p0.z;
		if (ratio > 0.0f)
			height -= ratio * m_aSuspensionSpringLength[BIKESUSP_R1];
		m_aWheelPosition[BIKEWHEEL_REAR] += (height - m_aWheelPosition[BIKEWHEEL_REAR]) * 0.75f;
	}

	// Nothing is left of the wheel particles but the test
	if (GetStatus() == STATUS_PHYSICS || GetStatus() == STATUS_PLAYER ||
		GetStatus() == STATUS_PLAYER_PLAYBACKFROMBUFFER || GetStatus() == STATUS_SIMPLE) {
		for (int32 i = 0; i < 2; i++) {
			int32 contact;
			if (i == BIKEWHEEL_FRONT) {
				float ratio1, ratio2;
				ratio1 = m_aSuspensionSpringRatioPrev[BIKESUSP_F1];
				ratio2 = m_aSuspensionSpringRatioPrev[BIKESUSP_F2];
				if (ratio1 >= 1.0f) {
					if (ratio2 < 1.0f)
						contact = BIKESUSP_F2;
					else
						continue;
				} else
					contact = BIKESUSP_F1;
			} else {
				float ratio1, ratio2;
				ratio1 = m_aSuspensionSpringRatioPrev[BIKESUSP_R2];
				ratio2 = m_aSuspensionSpringRatioPrev[BIKESUSP_R1];
				if (ratio1 >= 1.0f) {
					if (ratio2 < 1.0f)
						contact = BIKESUSP_R1;
					else
						continue;
				} else
					contact = BIKESUSP_R2;
			}
			CColPoint &point = m_aWheelColPoints[contact];
			uint8 surface = point.GetSurfaceB();
		}
	}

	bLeanMatrixClean = false;
	CalculateLeanMatrix();
	CShadows::StoreShadowForVehicle(this, VEH_SHD_TYPE_BIKE);

	CVector pos;
	CMatrix mat;
	CVector contactSpeed, contactPoint;
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex());

	// Wheel rotation
	float s = Sin(m_fSteerAngle);
	float c = Cos(m_fSteerAngle);
	CVector frontWheelFwd = Multiply3x3(GetMatrix(), CVector(-s, c, 0.0f));
	CVector rearWheelFwd = GetForward();
	if (m_aWheelTimer[BIKESUSP_F1] > 0.0f || m_aWheelTimer[BIKESUSP_F2] > 0.0f) {
		float springRatio = MinF(m_aSuspensionSpringRatioPrev[BIKESUSP_F2], m_aSuspensionSpringRatioPrev[BIKESUSP_F1]);
		contactPoint.x = 0.0f;
		contactPoint.y = (colModel->lines[BIKESUSP_F1].p0.y + colModel->lines[BIKESUSP_F2].p0.y) * 0.5f;
		contactPoint.z = colModel->lines[BIKESUSP_F1].p0.z - springRatio * m_aSuspensionSpringLength[BIKESUSP_F1] -
			0.5f * mi->m_wheelScale;
		contactSpeed = GetSpeed(contactPoint);
		// Why is wheel state always normal?
		m_aWheelSpeed[BIKEWHEEL_FRONT] =
			ProcessWheelRotation(WHEEL_STATE_NORMAL, frontWheelFwd, contactSpeed, 0.5f * mi->m_wheelScale);
		m_aWheelRotation[BIKEWHEEL_FRONT] += m_aWheelSpeed[BIKEWHEEL_FRONT] * CTimer::GetTimeStep();
	}
	if (m_aWheelTimer[BIKESUSP_R1] > 0.0f || m_aWheelTimer[BIKESUSP_R2] > 0.0f) {
		float springRatio = MinF(m_aSuspensionSpringRatioPrev[BIKESUSP_R2], m_aSuspensionSpringRatioPrev[BIKESUSP_R1]);
		contactPoint.x = 0.0f;
		contactPoint.y = (colModel->lines[BIKESUSP_R1].p0.y + colModel->lines[BIKESUSP_R2].p0.y) * 0.5f;
		contactPoint.z = colModel->lines[BIKESUSP_R1].p0.z - springRatio * m_aSuspensionSpringLength[BIKESUSP_R1] -
			0.5f * mi->m_wheelScale;
		contactSpeed = GetSpeed(contactPoint);
		m_aWheelSpeed[BIKEWHEEL_REAR] = ProcessWheelRotation(
			m_aWheelState[BIKEWHEEL_REAR], rearWheelFwd, contactSpeed, 0.5f * mi->m_rearWheelScale);
		m_aWheelRotation[BIKEWHEEL_REAR] += m_aWheelSpeed[BIKEWHEEL_REAR] * CTimer::GetTimeStep();
	}

	// Front fork
	if (m_aBikeNodes[BIKE_FORKS_FRONT]) {
		mat.Attach(RslNodeGetMatrix(m_aBikeNodes[BIKE_FORKS_FRONT]));
		pos = mat.GetPosition();

		CMatrix rot;
		RslMatrix rslRot;
		CQuaternion quat;
		CVector forkAxis;
		rot.m_attachment = &rslRot;
		rot.SetUnity();
		rot.UpdateRW();

		// Make rotation matrix with front fork as axis
		float s = Sin(DEGTORAD(mi->m_bikeSteerAngle));
		float c = Cos(DEGTORAD(mi->m_bikeSteerAngle));
		forkAxis.x = 0.0f;
		forkAxis.y = s;
		forkAxis.z = -c;
		forkAxis.Normalise();
		quat.Set(&forkAxis, -m_rideAnim.m_fWheelAngle);
		quat.Get(rot.m_attachment);
		rot.Update();

		// Transform fork
		mat.SetUnity();
		mat *= rot;
		mat.Translate(pos);
		mat.UpdateRW();

		if (m_aBikeNodes[BICYCLE_HANDLEBARS]) {
			// Transform handle
			mat.Attach(RslNodeGetMatrix(m_aBikeNodes[BICYCLE_HANDLEBARS]));
			pos = mat.GetPosition();
			if (GetStatus() == STATUS_ABANDONED || GetStatus() == STATUS_WRECKED) {
				mat.SetUnity();
				mat *= rot;
				mat.Translate(pos);
			} else
				mat.SetTranslate(pos.x, pos.y, pos.z);
			mat.UpdateRW();
		}
	}

	// Rear fork
	if (m_aBikeNodes[BIKE_FORKS_REAR]) {
		float angle =
			-asinf(Clamp((m_aWheelPosition[BIKEWHEEL_REAR] - m_aWheelBasePosition[BIKEWHEEL_REAR]) / m_fRearForkLength,
				-1.0f, 1.0f));
		mat.Attach(RslNodeGetMatrix(m_aBikeNodes[BIKE_FORKS_REAR]));
		pos = mat.GetPosition();
		mat.SetRotate(angle, 0.0f, 0.0f);
		mat.Translate(pos);
		mat.UpdateRW();
	}

	// Front wheel
	mat.Attach(RslNodeGetMatrix(m_aBikeNodes[BIKE_WHEEL_FRONT]));
	pos = mat.GetPosition();
	if (gBicycleSuspension) {
		pos.z = m_aWheelPosition[BIKEWHEEL_FRONT] - m_fFrontForkZ;
		pos.y = (colModel->lines[BIKESUSP_F1].p0.y + colModel->lines[BIKESUSP_F2].p0.y) * 0.5f - m_fFrontForkY -
			(m_aWheelPosition[BIKEWHEEL_FRONT] - m_aWheelBasePosition[BIKEWHEEL_FRONT]) * m_fFrontForkSlope;
	}
	if (m_wheelStatus[BIKEWHEEL_FRONT] == WHEEL_STATUS_BURST)
		mat.SetRotate(m_aWheelRotation[BIKEWHEEL_FRONT], 0.0f, 0.02f * Sin(m_aWheelRotation[BIKEWHEEL_FRONT]));
	else
		mat.SetRotateX(m_aWheelRotation[BIKEWHEEL_FRONT]);
	mat.Translate(pos);
	mat.UpdateRW();

	// Rear wheel
	mat.Attach(RslNodeGetMatrix(m_aBikeNodes[BIKE_WHEEL_REAR]));
	pos = mat.GetPosition();
	if (gBicycleSuspension && !m_aBikeNodes[BIKE_FORKS_REAR])
		pos.z = m_aWheelPosition[BIKEWHEEL_REAR];
	if (m_wheelStatus[BIKEWHEEL_REAR] == WHEEL_STATUS_BURST)
		mat.SetRotate(m_aWheelRotation[BIKEWHEEL_REAR], 0.0f, 0.04f * Sin(m_aWheelRotation[BIKEWHEEL_REAR]));
	else
		mat.SetRotateX(m_aWheelRotation[BIKEWHEEL_REAR]);
	mat.Translate(pos);
	mat.UpdateRW();

	// Chassis
	if (m_aBikeNodes[BIKE_CHASSIS]) {
		float height = 0.0f;
		float angle = 0.0f;
		if (!gBicycleSuspension)
			GetChassisOffset(&height, &angle);
		mat.Attach(RslNodeGetMatrix(m_aBikeNodes[BIKE_CHASSIS]));
		pos = mat.GetPosition();
		const CVector &boxMin = colModel->boundingBox.min;
		float lift = 0.9f * (1.0f - Cos(m_rideAnim.m_fLeanLRAngle));
		pos.z = height + boxMin.z * lift;
		mat.SetRotateX(0.0f);
		mat.RotateY(m_rideAnim.m_fLeanLRAngle + m_fChassisLeanOffset);
		mat.Translate(pos);
		mat.UpdateRW();
	}

	// Crank and pedals
	if (m_aBikeNodes[BICYCLE_CRANK]) {
		mat.Attach(RslNodeGetMatrix(m_aBikeNodes[BICYCLE_CRANK]));
		pos = mat.GetPosition();
		mat.SetRotate(m_fCrankAngle, 0.0f, 0.0f);
		mat.Translate(pos);
		mat.UpdateRW();
	}
	if (m_aBikeNodes[BICYCLE_PEDAL_RIGHT]) {
		mat.Attach(RslNodeGetMatrix(m_aBikeNodes[BICYCLE_PEDAL_RIGHT]));
		pos = mat.GetPosition();
		mat.SetRotate(m_fRightPedalAngle, 0.0f, 0.0f);
		mat.Translate(pos);
		mat.UpdateRW();
	}
	if (m_aBikeNodes[BICYCLE_PEDAL_LEFT]) {
		mat.Attach(RslNodeGetMatrix(m_aBikeNodes[BICYCLE_PEDAL_LEFT]));
		pos = mat.GetPosition();
		mat.SetRotate(m_fLeftPedalAngle, 0.0f, 0.0f);
		mat.Translate(pos);
		mat.UpdateRW();
	}
}

float
CBicycle::unk_vtE4()
{
	return 0.07f;
}

// Nothing explodes: the bicycle falls over
void
CBicycle::BlowUpCar(CEntity *culprit, bool unk)
{
	if (!bCanBeDamaged || GetStatus() == STATUS_WRECKED)
		return;

	SetMoveSpeed(GetMoveSpeed() + CVector(0.0f, 0.0f, 0.1f));
	bIsStanding = false;
	m_fHealth = 0.0f;
	ApplyTurnForce(0.1f * m_fTurnMass * GetUp(), 0.01f * m_fTurnMass * GetRight());
	KillPedsInVehicle(culprit);
	SetStatus(STATUS_WRECKED);
}

void
CBicycle::PedStartOpeningDoor(CPed *ped, eDoors door)
{
	CPed *victim = nil;

	if (GetStatus() == STATUS_ABANDONED) {
		if (ped->GetVehDoor() == CAR_WINDSCREEN) {
			ped->SetVehicleAnim(CAnimManager::Instance()->BlendAnimation(
				(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, ANIM_BIKE_KICK, 6.0f));
			ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
			bIsBeingPickedUp = true;
		} else if (GetRight().z < 0.5f && GetRight().z > -0.5f && GetUp().z > 0.0f) {
			if (door == DOOR_FRONT_LEFT || door == DOOR_REAR_LEFT)
				ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
					(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, GetJumpOnAnim(true)));
			else
				ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
					(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, GetJumpOnAnim(false)));
			ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
			bIsBeingPickedUp = true;
		} else {
			// the bike lies on its side
			if (door == DOOR_FRONT_LEFT || door == DOOR_REAR_LEFT) {
				if (GetRight().z > 0.0f)
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_BIKE_PICKUP_LHS));
				else
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_BIKE_PULLUP_LHS));
			} else {
				if (GetRight().z < 0.0f)
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_BIKE_PICKUP_RHS));
				else
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_BIKE_PULLUP_RHS));
			}
			ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimDoorOpenCB, ped);
		}
	} else {
		if (ped->GetVehDoor() == CAR_WINDSCREEN) {
			if (pDriver) {
				if (pDriver->GetPedState() == PED_DRIVING && !pDriver->bDontDragMeOutCar) {
					ped->m_pVehicleAnim = CAnimManager::Instance()->BlendAnimation(
						(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, ANIM_BIKE_KICK, 6.0f);
					ped->m_pVehicleAnim->SetFinishCallback(CPed::PedAnimGetInCB, ped);
					victim = pDriver;
				} else
					ped->QuitEnteringCar();
			} else {
				ped->SetVehicleAnim(CAnimManager::Instance()->BlendAnimation(
					(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, ANIM_BIKE_KICK, 6.0f));
				ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
				bIsBeingPickedUp = true;
			}
		} else if (door == DOOR_FRONT_LEFT || door == DOOR_FRONT_RIGHT) {
			if (pDriver) {
				if (GetMoveSpeed().Magnitude() > 0.2f) {
					ped->QuitEnteringCar();
					if (ped->GetVehDoor() == CAR_DOOR_LF || ped->GetVehDoor() == CAR_DOOR_LR)
						ped->SetFall(1000, ANIM_STD_HIGHIMPACT_RIGHT, 0);
					else
						ped->SetFall(1000, ANIM_STD_HIGHIMPACT_LEFT, 0);
					return;
				}
				if (pDriver->GetPedState() == PED_DRIVING && !pDriver->bDontDragMeOutCar) {
					if (door == DOOR_FRONT_LEFT)
						ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
							(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_BIKE_ELBOW_LHS));
					else
						ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
							(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_BIKE_ELBOW_RHS));
					ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimPullPedOutCB, ped);
					victim = pDriver;
					m_nNetDriver = -1;
				} else
					ped->QuitEnteringCar();
			} else {
				if (door == DOOR_FRONT_LEFT)
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, GetJumpOnAnim(true)));
				else
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, GetJumpOnAnim(false)));
				ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
			}
		} else {
			if (GetPassenger(0)) {
				if (GetMoveSpeed().Magnitude() > 0.2f) {
					ped->QuitEnteringCar();
					if (ped->GetVehDoor() == CAR_DOOR_LF || ped->GetVehDoor() == CAR_DOOR_LR)
						ped->SetFall(1000, ANIM_STD_HIGHIMPACT_RIGHT, 0);
					else
						ped->SetFall(1000, ANIM_STD_HIGHIMPACT_LEFT, 0);
					return;
				}
				if (GetPassenger(0)->GetPedState() == PED_DRIVING && !GetPassenger(0)->bDontDragMeOutCar) {
					if (door == DOOR_REAR_LEFT)
						ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
							(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_BIKE_ELBOW_LHS));
					else
						ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
							(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_BIKE_ELBOW_RHS));
					ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimPullPedOutCB, ped);
					victim = GetPassenger(0);
					m_nNetDriver = -1;
				} else
					ped->QuitEnteringCar();
			} else {
				if (door == DOOR_REAR_LEFT)
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, GetJumpOnAnim(true)));
				else
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, GetJumpOnAnim(false)));
				ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
			}
		}
		bIsBeingPickedUp = true;
	}

	if (victim) {
		victim->SetBeingDraggedFromCar(this, ped->GetVehDoor(), false);
		if (victim->IsGangMember())
			victim->RegisterThreatWithGangPeds(ped);
		if (ped->m_nPedType == PEDTYPE_COP && victim == FindPlayerPed() && m_vehType == VEHICLE_TYPE_BIKE)
			((CCopPed *)ped)->m_bDragsPlayerFromCar = true;
		if (victim == pDriver && GetPassenger(0))
			GetPassenger(0)->SetBeingDraggedFromCar(this, CAR_DOOR_LR, false);
	}
}
