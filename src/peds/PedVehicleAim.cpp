// CPed: aiming and shooting out of a vehicle, and the point a ped holds on to (0x2161F8 to 0x2183F8), new in VCS. Names
// ours
#include "camera.h"
#include "ped.h"
#include "vehicle.h"
#include "weapon.h"
#include "animation.h"
#include "pedmisc.h"
#include "timer.h"
#include "general.h"

void
VehicleAimAnimCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPed *ped = (CPed *)arg;

	if (!ped->bAimsFromVehicle)
		return;
	if (ped->IsPlayer()) {
		ped->ClearLookFlag();
		ped->SetPointGunAt(((CPlayerPed *)ped)->GetFreeAimTarget());
	}
	CAnimBlendAssociation *next = NULL;
	if (assoc->animId == ANIM_VEHICLEAIM_RHS_START) {
		next = ped->BlendAnimation(ped->GetClump(), ASSOCGRP_VEHICLEAIM, ANIM_VEHICLEAIM_RHS_RIGHT, 4.0f);
		next->SetCurrentTime(next->hierarchy->totalLength * 0.5f);
		next->speed = 0.0f;
	} else if (assoc->animId == ANIM_VEHICLEAIM_LHS_START) {
		next = ped->BlendAnimation(ped->GetClump(), ASSOCGRP_VEHICLEAIM, ANIM_VEHICLEAIM_LHS_LEFT, 4.0f);
		next->SetCurrentTime(next->hierarchy->totalLength * 0.5f);
		next->speed = 0.0f;
	} else {
		if (assoc->animId == ANIM_VEHICLEAIM_RHS_TOLEFT_BACK || assoc->animId == ANIM_VEHICLEAIM_RHS_TOLEFT_FRONT)
			next = ped->AddAnimation(ped->GetClump(), ASSOCGRP_VEHICLEAIM, ANIM_VEHICLEAIM_RHS_LEFT);
		if (assoc->animId == ANIM_VEHICLEAIM_RHS_TORIGHT_BACK || assoc->animId == ANIM_VEHICLEAIM_RHS_TORIGHT_FRONT)
			next = ped->AddAnimation(ped->GetClump(), ASSOCGRP_VEHICLEAIM, ANIM_VEHICLEAIM_RHS_RIGHT);
		if (assoc->animId == ANIM_VEHICLEAIM_LHS_TORIGHT_BACK || assoc->animId == ANIM_VEHICLEAIM_LHS_TORIGHT_FRONT)
			next = ped->AddAnimation(ped->GetClump(), ASSOCGRP_VEHICLEAIM, ANIM_VEHICLEAIM_LHS_RIGHT);
		if (assoc->animId == ANIM_VEHICLEAIM_LHS_TOLEFT_BACK || assoc->animId == ANIM_VEHICLEAIM_LHS_TOLEFT_FRONT)
			next = ped->AddAnimation(ped->GetClump(), ASSOCGRP_VEHICLEAIM, ANIM_VEHICLEAIM_LHS_LEFT);
		if (next)
			next->speed = 0.0f;
		assoc->blendDelta = -1000.0f;
	}
}

static inline bool
HasDriveByWeapon(CPed *ped)
{
	CWeapon *weapon = ped->GetWeapon();
	// not used: the original reads the type before it tests the pointer (and compares four times, so through the
	// accessor)
	uint32 type = weapon->GetWeaponType();
	return weapon &&
		(weapon->GetWeaponType() == WEAPONTYPE_TEC9 || weapon->GetWeaponType() == WEAPONTYPE_UZI ||
			weapon->GetWeaponType() == WEAPONTYPE_SILENCED_INGRAM || weapon->GetWeaponType() == WEAPONTYPE_MP5);
}

void
CPed::ProcessVehicleAim()
{
	if (m_pMyVehicle && m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_BOAT)
		return;

	bool shoot = false;
	if (bMayShootFromVehicle)
		shoot = true;
	if (m_pMyVehicle) {
		if (m_pMyVehicle->bIsVan)
			shoot = false;
		if (m_pMyVehicle->IsDriver(this))
			shoot = false;
	}
	if (!HasDriveByWeapon(this))
		shoot = false;
	ScanForThreats();
	if (!GetThreatEntity())
		shoot = false;

	if (shoot) {
		GetThreatEntity();
		GetThreatEntity();
		GetThreatEntity();
		if (!bAimsFromVehicle)
			StartVehicleAim();
		if (m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_BIKE)
			AimFromBike(GetThreatEntity()->GetPosition());
		else if (m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_QUAD)
			AimFromQuad(GetThreatEntity()->GetPosition());
		else
			AimFromCar(GetThreatEntity()->GetPosition());
		if (!IsPlayer())
			ShootFromVehicle();
	} else if (bAimsFromVehicle)
		StopVehicleAim();
}

void
CPed::RemoveVehicleAimAnims()
{
	int32 anims[] = { ANIM_VEHICLEAIM_RHS_START, ANIM_VEHICLEAIM_RHS_RIGHT, ANIM_VEHICLEAIM_RHS_LEFT,
		ANIM_VEHICLEAIM_RHS_TOLEFT_BACK, ANIM_VEHICLEAIM_RHS_TORIGHT_BACK, ANIM_VEHICLEAIM_RHS_TOLEFT_FRONT,
		ANIM_VEHICLEAIM_RHS_TORIGHT_FRONT, ANIM_VEHICLEAIM_LHS_START, ANIM_VEHICLEAIM_LHS_LEFT,
		ANIM_VEHICLEAIM_LHS_RIGHT, ANIM_VEHICLEAIM_LHS_TORIGHT_BACK, ANIM_VEHICLEAIM_LHS_TOLEFT_BACK,
		ANIM_VEHICLEAIM_LHS_TORIGHT_FRONT, ANIM_VEHICLEAIM_LHS_TOLEFT_FRONT, ANIM_VEHICLEAIM_QUAD,
		ANIM_BIKE_DRIVEBY_LHS, ANIM_BIKE_DRIVEBY_RHS, ANIM_BIKE_DRIVEBY_FORWARD, ANIM_STD_NUM };
	for (int32 i = 0; anims[i] != ANIM_STD_NUM; i++) {
		CAnimBlendAssociation *assoc = GetAnimAssociation(GetClump(), anims[i]);
		if (assoc)
			assoc->Remove();
	}
}

bool
CPed::IsVehicleShootTime()
{
	if (m_shootTimer == 0) {
		if (m_attackTimer == 0) {
			if (!CGeneral::GetRandomOneInTwo())
				m_attackTimer = 1;
			else
				m_shootTimer = 1;
		} else if (CTimer::GetTimeInMilliseconds() > m_attackTimer) {
			SetShootTimer(CGeneral::GetRandomNumberInRange(500, 1000));
			m_attackTimer = 0;
		}
		return false;
	}
	if (CTimer::GetTimeInMilliseconds() > m_shootTimer) {
		SetAttackTimer(500);
		m_shootTimer = 0;
	}
	return true;
}

void
CPed::ShootFromVehicle()
{
	CAnimBlendAssociation *assoc = GetAnimAssociation(GetClump(), ANIM_VEHICLEAIM_RHS_START);
	if (assoc && assoc->flags & ASSOC_RUNNING)
		return;
	assoc = GetAnimAssociation(GetClump(), ANIM_VEHICLEAIM_LHS_START);
	if (assoc && assoc->flags & ASSOC_RUNNING)
		return;

	bool shoot = IsVehicleShootTime();
	CWeaponInfo *info = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	if (info && GetThreatEntity()) {
		CVector pos = info->m_vecFireOffset;
		RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(GetClump());
		int32 idx = RslTAnimIDGetIndex(tree, m_pFrames[PED_HANDR]->nodeID);
		RslMatrix *matrix = &RslTAnimTreeGetMatrixArray(tree)[idx];
		SetWeaponLockOnTarget(GetThreatEntity());
		if (shoot) {
			RslV3TransformPoints(&pos, &pos, 1, matrix);
			GetWeapon()->Fire(this, &pos);
		}
		SetWeaponLockOnTarget(NULL);
	}
}

void
CPed::ShootFromVehicleAt(CEntity *target)
{
	bool shoot = IsVehicleShootTime();
	CWeaponInfo *info = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	if (info) {
		CVector pos = info->m_vecFireOffset;
		RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(GetClump());
		int32 idx = RslTAnimIDGetIndex(tree, m_pFrames[PED_HANDR]->nodeID);
		RslMatrix *matrix = &RslTAnimTreeGetMatrixArray(tree)[idx];
		SetWeaponLockOnTarget(target);
		if (shoot) {
			RslV3TransformPoints(&pos, &pos, 1, matrix);
			GetWeapon()->Fire(this, &pos);
		}
		SetWeaponLockOnTarget(NULL);
	}
}

void
CPed::StartVehicleAim()
{
	SetVehicleAnim(NULL);
	if (m_pMyVehicle->GetVehicleType() != VEHICLE_TYPE_BIKE) {
		if (m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_QUAD) {
			RslAnimBlendElementGroupRemoveAssociations(GetClump(), 0);
			CAnimBlendAssociation *assoc = AddAnimation(GetClump(), ASSOCGRP_VEHICLEAIM, ANIM_VEHICLEAIM_QUAD);
			if (assoc)
				assoc->flags &= ~ASSOC_RUNNING;
		} else {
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
	}
	bAimsFromVehicle = true;
	if (bSitsLeft)
		bAimsLeft = true;
	else
		bAimsLeft = false;
	bAimsForward = true;
	m_attackTimer = 0;
	m_shootTimer = 0;
}

void
CPed::AimFromCar(const CVector &target)
{
	CVector dir = target;
	CAnimBlendAssociation *start = GetAnimAssociation(GetClump(), ANIM_VEHICLEAIM_RHS_START);
	if (start && start->flags & ASSOC_RUNNING)
		return;

	CMatrix inverse;
	Invert(m_pMyVehicle->GetMatrix(), inverse);
	CVector forward(0.0f, 1.0f, 0.0f);
	dir = inverse * dir;
	dir.Normalise();
	float dot = DotProduct(forward, dir);
	CVector right(1.0f, 0.0f, 0.0f);
	bool toLeft = dir.x < 0.0f;
	bool toFront = dot >= 0.0f;
	int32 anim = ANIM_STD_WALK;

	if (!bSitsLeft) {
		if (bAimsLeft && !toLeft)
			anim = toFront ? ANIM_VEHICLEAIM_RHS_TORIGHT_FRONT : ANIM_VEHICLEAIM_RHS_TORIGHT_BACK;
		else if (!bAimsLeft && toLeft == true)
			anim = toFront ? ANIM_VEHICLEAIM_RHS_TOLEFT_FRONT : ANIM_VEHICLEAIM_RHS_TOLEFT_BACK;
		else {
			CAnimBlendAssociation *assoc = NULL;
			if (bAimsLeft)
				assoc = GetAnimAssociation(GetClump(), ANIM_VEHICLEAIM_RHS_LEFT);
			else
				assoc = GetAnimAssociation(GetClump(), ANIM_VEHICLEAIM_RHS_RIGHT);
			if (assoc) {
				float low = -1.2f;
				float high = 1.2f;
				if (!bAimsLeft) {
					low = -1.4f;
					high = 1.1f;
				}
				dot = Clamp(dot, low, high);
				dot = 1.0f - (dot - low) / (high - low);
				assoc->SetCurrentTime(assoc->hierarchy->totalLength * dot);
			}
		}
	} else {
		if (!bAimsLeft && toLeft == true)
			anim = toFront ? ANIM_VEHICLEAIM_LHS_TOLEFT_FRONT : ANIM_VEHICLEAIM_LHS_TOLEFT_BACK;
		else if (bAimsLeft && !toLeft)
			anim = toFront ? ANIM_VEHICLEAIM_LHS_TORIGHT_FRONT : ANIM_VEHICLEAIM_LHS_TORIGHT_BACK;
		else {
			CAnimBlendAssociation *assoc = NULL;
			if (bAimsLeft)
				assoc = GetAnimAssociation(GetClump(), ANIM_VEHICLEAIM_LHS_LEFT);
			else
				assoc = GetAnimAssociation(GetClump(), ANIM_VEHICLEAIM_LHS_RIGHT);
			if (assoc) {
				float low = -1.2f;
				float high = 1.2f;
				if (!bAimsLeft) {
					low = -1.4f;
					high = 1.1f;
				}
				dot = Clamp(dot, low, high);
				dot = 1.0f - (dot - low) / (high - low);
				assoc->SetCurrentTime(assoc->hierarchy->totalLength * dot);
			}
		}
	}
	if (anim != ANIM_STD_WALK && !GetAnimAssociation(GetClump(), anim)) {
		m_pedIK.ClearFlag(4);
		ClearLookFlag();
		ClearAimFlag();
		RslAnimBlendElementGroupRemoveAssociations(GetClump(), 0);
		CAnimBlendAssociation *assoc = AddAnimation(GetClump(), ASSOCGRP_VEHICLEAIM, (AnimationId)anim);
		assoc->speed = 0.6f;
		assoc->SetFinishCallback(VehicleAimAnimCB, this);
	}
	bIsAimingGun = false;
	bAimsLeft = toLeft;
	bAimsForward = toFront;
}

void
CPed::AimFromBike(const CVector &target)
{
	CVector dir = target;
	CMatrix inverse;
	Invert(m_pMyVehicle->GetMatrix(), inverse);
	CVector forward(0.0f, 1.0f, 0.0f);
	dir = inverse * dir;
	dir.Normalise();
	float dot = DotProduct(forward, dir);
	CVector right(1.0f, 0.0f, 0.0f);
	bool toRight = dir.x >= 0.0f;
	bool toFront = dot >= 0.5f;

	if (toFront) {
		CAnimBlendAssociation *assoc = GetAnimAssociation(GetClump(), ANIM_BIKE_DRIVEBY_FORWARD);
		if (!assoc || assoc->blendDelta < 0.0f) {
			AssocGroupId group = m_pMyVehicle->GetAnimGroupId();
			BlendAnimation(GetClump(), group, ANIM_BIKE_DRIVEBY_FORWARD, 8.0f);
		}
	} else if (toRight) {
		CAnimBlendAssociation *assoc = GetAnimAssociation(GetClump(), ANIM_BIKE_DRIVEBY_RHS);
		if (!assoc || assoc->blendDelta < 0.0f) {
			AssocGroupId group = m_pMyVehicle->GetAnimGroupId();
			BlendAnimation(GetClump(), group, ANIM_BIKE_DRIVEBY_RHS, 8.0f);
		}
	} else {
		CAnimBlendAssociation *assoc = GetAnimAssociation(GetClump(), ANIM_BIKE_DRIVEBY_LHS);
		if (!assoc || assoc->blendDelta < 0.0f) {
			AssocGroupId group = m_pMyVehicle->GetAnimGroupId();
			BlendAnimation(GetClump(), group, ANIM_BIKE_DRIVEBY_LHS, 8.0f);
		}
	}
	bIsAimingGun = true;
}

void
CPed::AimFromQuad(const CVector &target)
{
	CVector dir = target;
	CMatrix inverse;
	Invert(m_pMyVehicle->GetMatrix(), inverse);
	CVector forward(0.0f, 1.0f, 0.0f);
	dir = inverse * dir;
	dir.Normalise();
	float dot = DotProduct(forward, dir);
	float side = dir.x;
	CVector right(1.0f, 0.0f, 0.0f);
	bool toFront = dot > 0.0f;

	CAnimBlendAssociation *assoc = GetAnimAssociation(GetClump(), ANIM_VEHICLEAIM_QUAD);
	if (assoc && !assoc->IsRunning() && !toFront) {
		float time = (side + 1.0f) * 0.5f;
		assoc->SetCurrentTime(time * assoc->hierarchy->totalLength);
	}
}

void
CPed::StopVehicleAim()
{
	if (m_pMyVehicle->GetVehicleType() != VEHICLE_TYPE_QUAD) {
		if (m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_BIKE) {
			CAnimBlendAssociation *front = GetAnimAssociation(GetClump(), ANIM_BIKE_DRIVEBY_FORWARD);
			CAnimBlendAssociation *left = GetAnimAssociation(GetClump(), ANIM_BIKE_DRIVEBY_LHS);
			CAnimBlendAssociation *right = GetAnimAssociation(GetClump(), ANIM_BIKE_DRIVEBY_RHS);
			if (front)
				front->blendDelta = -1000.0f;
			if (left)
				left->blendDelta = -1000.0f;
			if (right)
				right->blendDelta = -1000.0f;
			BlendAnimation(GetClump(), m_pMyVehicle->GetAnimGroupId(), ANIM_BIKE_RIDE_P, 1.0f);
		} else
			BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT_P, 4.0f);
	}
	bAimsFromVehicle = false;
	bIsAimingGun = false;
}

bool
CPed::IsShootingPassenger()
{
	if (m_pMyVehicle && m_pMyVehicle->bIsVan)
		return false;
	if (bMayShootFromVehicle && m_pMyVehicle && m_pMyVehicle->IsPassenger(this))
		return true;
	return false;
}

void
CPed::AttackUsingFlyby(CEntity *target, int32 aim)
{
	if (!bPlaysAnim414) {
		RslAnimBlendElementGroupRemoveAllAssociations(GetClump());
		SetVehicleAnim(CAnimManager::Instance()->AddAnimation(GetClump(), (AssocGroupId)89, (AnimationId)414));
		bPlaysAnim414 = true;
	}
	if (!aim) {
		if (GetVehicleAnim() && GetVehicleAnim()->animId == 413) {
			GetVehicleAnim()->blendDelta = -1000.0f;
			SetVehicleAnim(
				CAnimManager::Instance()->BlendAnimation(GetClump(), (AssocGroupId)89, (AnimationId)414, 1.0f));
		}
	} else if (target) {
		CVector dir = target->GetPosition() - GetPosition();
		dir.Normalise();
		dir.z = 0.0f;
		if (GetVehicleAnim() && GetVehicleAnim()->animId == 414)
			GetVehicleAnim()->blendDelta = -1000.0f;
		SetVehicleAnim(CAnimManager::Instance()->BlendAnimation(GetClump(), (AssocGroupId)89, (AnimationId)413, 1.0f));
		if (GetVehicleAnim()) {
			float time = (DotProduct(dir, GetRight()) + 1.0f) * 0.5f;
			time *= GetVehicleAnim()->hierarchy->totalLength;
			float currentTime = GetVehicleAnim()->currentTime;
			GetVehicleAnim()->SetCurrentTime(currentTime + (time - currentTime) * 0.1f);
			GetVehicleAnim()->flags &= ~ASSOC_RUNNING;
		}
		if (DotProduct(dir, GetForward()) > 0.0f)
			ShootFromVehicleAt(target);
	}
}

CVector
CPed::GetGripPosition()
{
	if (m_pGripEntity == NULL)
		return m_gripPos;
	return Multiply3x3(m_pGripEntity->GetMatrix(), m_gripPos) + m_pGripEntity->GetPosition();
}

void
CPed::SetGripPosition(CEntity *entity, const CVector &pos)
{
	if (m_pGripEntity)
		m_pGripEntity->CleanUpOldReference(&m_pGripEntity);
	m_pGripEntity = entity;
	if (entity) {
		entity->RegisterReference(&m_pGripEntity);
		m_gripPos = pos - m_pGripEntity->GetPosition();
		m_gripPos = Multiply3x3(m_gripPos, m_pGripEntity->GetMatrix());
	} else {
		m_gripPos = pos;
		m_pGripEntity = NULL;
	}
}

void
CPed::MoveNodeToGrip(int32 node)
{
	CVector pos;
	if (m_pGripEntity) {
		pos = Multiply3x3(m_pGripEntity->GetMatrix(), m_gripPos);
		pos += m_pGripEntity->GetPosition();
	} else
		pos = m_gripPos;
	CVector bone;
	GetPedBoneWorldPosition(bone, node);
	CVector newPos = GetPosition();
	newPos -= bone - pos;
	SetTranslateOnly(newPos);
}

void
CPed::MoveToGrip()
{
	CVector pos;
	if (m_pGripEntity) {
		pos = Multiply3x3(m_pGripEntity->GetMatrix(), m_gripPos);
		pos += m_pGripEntity->GetPosition();
	} else
		pos = m_gripPos;
	SetTranslateOnly(pos);
}

void
CPed::SetGripFromNode(int32 node)
{
	CVector bone;
	GetPedBoneWorldPosition(bone, node);
	SetGripPosition(m_pGripEntity, bone);
}
