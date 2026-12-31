// Quad.cpp: CQuad, the quad bike. The class is new in VCS; all names are ours. Functions in address order (0x401B58 ...
// 0x403797)
#include "newvehicles.h"
#include "ped.h"
#include "world.h"
#include "timer.h"
#include "general.h"
#include "handling.h"
#include "animation.h"
#include "pad.h"

bool gQuadResistance = true; // 0x48A4B4, name ours: the turning in the player's hands is damped
float gQuadAirLeanForce = 0.0015f; // 0x48A4B8, name ours
CVector vecQuadResistance(0.995f, 0.995f, 1.0f); // 0x7124B0, name ours

CQuad::CQuad(int32 id, uint8 CreatedBy) : CAutomobile(id, CreatedBy, false)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(id);

	m_rideAnim.m_animGroup = ASSOCGRP_QUAD;
	pBikeHandling = mi->m_pBikeHandling;
	m_vehType = VEHICLE_TYPE_QUAD;
	unk_840 = 0.0f;
	unk_844 = 0.0f;
	unk_848 = 0.0f;
	unk_84C = 0.0f;
	pBikeHandling = mi->m_pBikeHandling;
	SetupSuspension();
	m_fSteerAngle = 0.0f;
	unk_850_0 = false;
	Fix();
}

CQuad::~CQuad() {}

void
CQuad::SetupSuspension()
{
	unk_840 = 1.0f;
	SetupSuspensionLines();
}

void
CQuad::ResetQuadSuspension()
{
	ResetSuspension();
}

void
CQuad::ProcessControl()
{
	if (GetStatus() == STATUS_PLAYER && gQuadResistance) {
		float fDx = 0.5f;
		float fDy = 1.0f;
		CVector res = vecQuadResistance;
		CVector localTurnSpeed = Multiply3x3(m_vecTurnSpeed, GetMatrix());

		if (m_aSuspensionSpringRatio[CARWHEEL_FRONT_LEFT] == 1.0f &&
			m_aSuspensionSpringRatio[CARWHEEL_FRONT_RIGHT] == 1.0f) {
			fDx = 0.995f;
			if ((m_aSuspensionSpringRatio[CARWHEEL_REAR_LEFT] < 1.0f ||
					m_aSuspensionSpringRatio[CARWHEEL_REAR_RIGHT] < 1.0f) &&
				GetForward().z > 0.0f)
				res.x -= MinF(0.25f * Abs(pBikeHandling->fWheelieAng - GetForward().z), 0.07f);
			else {
				res.x = 0.995f;
				fDy = 1.0f;
			}
		} else if (m_aWheelTimer[CARWHEEL_REAR_LEFT] == 1.0f && m_aWheelTimer[CARWHEEL_REAR_RIGHT] == 1.0f) {
			fDx = 0.995f;
			if (GetForward().z < 0.0f)
				res.x *= MinF(0.3f * Abs(pBikeHandling->fStoppieAng - GetForward().z), 0.1f) + 0.9f;
		}

		res.x *= 1.0f / (fDx * localTurnSpeed.x * localTurnSpeed.x + 1.0f);
		res.y *= 1.0f / (fDy * localTurnSpeed.y * localTurnSpeed.y + 1.0f);
		res.x = Pow(res.x, CTimer::GetTimeStep());
		res.y = Pow(res.y, CTimer::GetTimeStep());
		float turnX = localTurnSpeed.x * res.x - localTurnSpeed.x;
		float turnY = localTurnSpeed.y * res.y - localTurnSpeed.y;

		res = -GetUp() * turnY * m_fTurnMass;
		CVector point = GetRight() + Multiply3x3(GetMatrix(), m_vecCentreOfMass);
		ApplyTurnForce(res, point);

		res = GetUp() * turnX * m_fTurnMass;
		point = GetForward() + Multiply3x3(GetMatrix(), m_vecCentreOfMass);
		ApplyTurnForce(res, point);
	}

	CAutomobile::ProcessControl();

	if (GetUp().z < 0.0f && pDriver)
		KnockOffRider(WEAPONTYPE_FALL, 0, pDriver, false);
}

bool
CQuad::ProcessStatus(int32 *, bool)
{
	GetAutoPilot()->SetSlowedDownBecauseOfCars(false);
	GetAutoPilot()->SetSlowedDownBecauseOfPeds(false);
	m_vecCentreOfMass = pHandling->CentreOfMass;

	if (pDriver && pDriver->IsPlayer()) {
		PruneReferences();
		if (pDriver && pDriver->IsPlayer()) {
			ProcessControlInputs(pDriver->m_nPedType);
			CPad::GetPad(0);
		}

		float turnSpeed = DotProduct(m_vecTurnSpeed, GetRight());
		float force = 0.0f;
		tBikeHandlingData *bike = pBikeHandling;
		if (m_rideAnim.m_fLeanInput < 0.0f && turnSpeed < bike->fLeanBakCOM) {
			if (m_nWheelsOnGround == 0)
				force = m_rideAnim.m_fLeanInput * m_fTurnMass * gQuadAirLeanForce;
			else if (m_fBrakePedal == 0.0f && !bIsHandbrakeOn)
				force = m_rideAnim.m_fLeanInput * m_fTurnMass * pBikeHandling->fLeanBackForce *
					MinF(GetMoveSpeed().Magnitude(), 0.1f);
			ApplyTurnForce(-force * CTimer::GetTimeStep() * GetUp(), m_vecCentreOfMass + GetForward());
		} else if (m_rideAnim.m_fLeanInput > 0.0f && turnSpeed > -bike->fLeanFwdCOM) {
			if (m_nWheelsOnGround == 0)
				force = m_rideAnim.m_fLeanInput * m_fTurnMass * gQuadAirLeanForce;
			else if (m_fBrakePedal > 0.0f)
				force = m_rideAnim.m_fLeanInput * m_fTurnMass * pBikeHandling->fLeanFwdForce *
					MinF(GetMoveSpeed().Magnitude(), 0.1f);
			ApplyTurnForce(-force * CTimer::GetTimeStep() * GetUp(), m_vecCentreOfMass + GetForward());
		}

		float f = Pow(pBikeHandling->fDesLean, CTimer::GetTimeStep());
		float lock = pHandling->fSteeringLock;
		m_rideAnim.m_fLeanLRAngle = f * m_rideAnim.m_fLeanLRAngle -
			(1.0f - f) * (pBikeHandling->fFullAnimLean * m_fSteerAngle / DEGTORAD(lock));
		DoDriveByShootings();
	}
	return false;
}

void
CQuad::ProcessControlInputs(uint8 pad)
{
	CAutomobile::ProcessControlInputs(pad);

	// Lean forward/backward
	m_rideAnim.m_fLeanInput +=
		(-CPad::GetPad(pad)->GetSteeringUpDown() / 128.0f - m_rideAnim.m_fLeanInput) * 0.2f * CTimer::GetTimeStep();
	m_rideAnim.m_fLeanInput = MinF(1.0f, MaxF(-1.0f, m_rideAnim.m_fLeanInput));
	if (CPad::GetPad(pad)->DisablePlayerControls)
		m_rideAnim.m_fLeanInput = 0.0f;
}

void
CQuad::ProcessRider(CPed *rider, int32 unk)
{
	if (bOffscreen == false)
		ProcessRiderAnims(rider, this, &m_rideAnim, pBikeHandling, 0);
}

void
CQuad::PreRender()
{
	CAutomobile::PreRender();

	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex());
	CMatrix mat;
	CVector pos;
	CVector wheelPos;
	float angle;

	mi->GetWheelPosn(CARWHEEL_REAR_LEFT, wheelPos, false);
	SetAxleRotation(m_aCarNodes[QUAD_REAR_AXLE], wheelPos, false, m_aWheelPosition[CARWHEEL_REAR_LEFT],
		m_aWheelPosition[CARWHEEL_REAR_RIGHT]);

	mi->GetWheelPosn(CARWHEEL_FRONT_LEFT, wheelPos, false);
	if (m_aCarNodes[QUAD_SUSPENSION_LF]) {
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[QUAD_SUSPENSION_LF]));
		pos = mat.GetPosition();
		angle = Atan2(m_aWheelPosition[CARWHEEL_FRONT_LEFT] - wheelPos.z, Abs(wheelPos.x));
		mat.SetRotateY(angle);
		mat.Translate(pos);
		mat.UpdateRW();
	}
	if (m_aCarNodes[QUAD_SUSPENSION_RF]) {
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[QUAD_SUSPENSION_RF]));
		pos = mat.GetPosition();
		angle = Atan2(m_aWheelPosition[CARWHEEL_FRONT_RIGHT] - wheelPos.z, Abs(wheelPos.x));
		mat.SetRotateY(-angle);
		mat.Translate(pos);
		mat.UpdateRW();
	}
}

void
CQuad::Fix()
{
	Damage.ResetDamageStatus();
	Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_MISSING);
	Damage.SetDoorStatus(DOOR_FRONT_RIGHT, DOOR_STATUS_MISSING);
	Damage.SetDoorStatus(DOOR_REAR_LEFT, DOOR_STATUS_MISSING);
	Damage.SetDoorStatus(DOOR_REAR_RIGHT, DOOR_STATUS_MISSING);
	bIsDamaged = false;
	RslElementGroupForAllElements(
		(RslElementGroup *)m_rslObject, CVehicleModelInfo::HideAllComponentsElementCB, (void *)ELEMENT_FLAG_DAM);
	Damage.SetWheelStatus(CARWHEEL_FRONT_LEFT, WHEEL_STATUS_OK);
	Damage.SetWheelStatus(CARWHEEL_REAR_LEFT, WHEEL_STATUS_OK);
	Damage.SetWheelStatus(CARWHEEL_FRONT_RIGHT, WHEEL_STATUS_OK);
	Damage.SetWheelStatus(CARWHEEL_REAR_RIGHT, WHEEL_STATUS_OK);
}

void
CQuad::LoseBody()
{
	if (m_aCarNodes[QUAD_BODY_FRONT])
		SetBumperDamage(QUAD_BODY_FRONT, VEHBUMPER_FRONT);
	if (m_aCarNodes[QUAD_BODY_REAR])
		SetDoorDamage(QUAD_BODY_REAR, DOOR_BONNET);
}

void
CQuad::PedStartOpeningDoor(CPed *ped, eDoors door)
{
	CPed *victim = nil;

	if (GetStatus() == STATUS_ABANDONED) {
		if (ped->GetVehDoor() == CAR_WINDSCREEN) {
			ped->SetVehicleAnim(CAnimManager::Instance()->BlendAnimation(
				(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, ANIM_BIKE_KICK, 6.0f));
			ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
		} else if (GetRight().z < 0.5f && GetRight().z > -0.5f && GetUp().z > 0.0f) {
			if (door == DOOR_FRONT_LEFT || door == DOOR_REAR_LEFT)
				ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
					(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, ANIM_BIKE_JUMPON_LHS));
			else
				ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
					(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, ANIM_BIKE_JUMPON_RHS));
			ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
		} else {
			// the quad lies on its side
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
						(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, ANIM_BIKE_JUMPON_LHS));
				else
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, ANIM_BIKE_JUMPON_RHS));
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
						(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, ANIM_BIKE_JUMPON_LHS));
				else
					ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
						(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, ANIM_BIKE_JUMPON_RHS));
				ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
			}
		}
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

void
CQuad::PedStartGettingInAfterPullOut(CPed *ped)
{
	if (ped->GetVehDoor() == CAR_DOOR_LF || ped->GetVehDoor() == CAR_DOOR_LR)
		ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
			(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, ANIM_BIKE_JUMPON_LHS));
	else
		ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
			(RslElementGroup *)ped->m_rslObject, m_rideAnim.m_animGroup, ANIM_BIKE_JUMPON_RHS));
	ped->GetVehicleAnim()->SetFinishCallback(CPed::PedAnimGetInCB, ped);
	bIsBeingCarJacked = true;
	m_nNetDriver = -1;
}
