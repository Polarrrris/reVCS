// 0x3E0D98 to 0x3E15B8, between Sprite2d and Weather: new in VCS, see pedvehicleanims.h
#include "formats.h"
#include "camera.h"
#include "pedvehicleanims.h"
#include "pedmisc.h"
#include "modelinfo.h"

int32 CPedVehicleAnim::ms_animations[NUM_VEHICLEACTIONS][NUM_VEHICLEKINDS];
bool CPedVehicleAnim::ms_initialised;

void
CPedVehicleAnim::Initialise()
{
	SetAnimations(VEHICLEACTION_PULL_OUT_PED, ANIM_STD_CAR_PULL_OUT_PED_LHS, ANIM_STD_CAR_PULL_OUT_PED_RHS);
	SetLowAnimations(VEHICLEACTION_PULL_OUT_PED, ANIM_STD_CAR_PULL_OUT_PED_LO_LHS, ANIM_STD_CAR_PULL_OUT_PED_LO_RHS);
	SetAnimations(VEHICLEACTION_GET_IN, ANIM_STD_CAR_GET_IN_LHS, ANIM_STD_CAR_GET_IN_RHS);
	SetLowAnimations(VEHICLEACTION_GET_IN, ANIM_STD_CAR_GET_IN_LO_LHS, ANIM_STD_CAR_GET_IN_LO_RHS);
	SetAnimations(VEHICLEACTION_CLOSE_DOOR, ANIM_STD_CAR_CLOSE_DOOR_LHS, ANIM_STD_CAR_CLOSE_DOOR_RHS);
	SetLowAnimations(VEHICLEACTION_CLOSE_DOOR, ANIM_STD_CAR_CLOSE_DOOR_LO_LHS, ANIM_STD_CAR_CLOSE_DOOR_LO_RHS);
	SetVanAnimations(VEHICLEACTION_CLOSE_DOOR, ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS, ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS);
	SetAnimations(VEHICLEACTION_CLOSE, ANIM_STD_CAR_CLOSE_LHS, ANIM_STD_CAR_CLOSE_RHS);
	SetAnimation(VEHICLEACTION_SHUFFLE, ANIM_STD_CAR_SHUFFLE_RHS);
	SetLowAnimations(VEHICLEACTION_SHUFFLE, ANIM_STD_CAR_SHUFFLE_LO_RHS, ANIM_STD_CAR_SHUFFLE_LO_RHS);
	SetAnimations(VEHICLEACTION_JACKED, ANIM_STD_JACKEDCAR_LHS, ANIM_STD_JACKEDCAR_RHS);
	SetLowAnimations(VEHICLEACTION_JACKED, ANIM_STD_JACKEDCAR_LO_LHS, ANIM_STD_JACKEDCAR_LO_RHS);
	SetAnimations(VEHICLEACTION_ALIGN, ANIM_STD_CAR_ALIGN_DOOR_LHS, ANIM_STD_CAR_ALIGN_DOOR_RHS);
	SetAnimations(VEHICLEACTION_CRAWL_OUT, ANIM_STD_CRAWLOUT_LHS, ANIM_STD_CRAWLOUT_RHS);
	SetAnimations(VEHICLEACTION_GET_OUT, ANIM_STD_GETOUT_LHS, ANIM_STD_GETOUT_RHS);
	SetLowAnimations(VEHICLEACTION_GET_OUT, ANIM_STD_GETOUT_LO_LHS, ANIM_STD_GETOUT_LO_RHS);
	SetVanAnimations(VEHICLEACTION_GET_OUT, ANIM_STD_VAN_GET_OUT_REAR_LHS, ANIM_STD_VAN_GET_OUT_REAR_RHS);
	SetAnimations(VEHICLEACTION_GET_OFF, ANIM_BIKE_GETOFF_LHS, ANIM_BIKE_GETOFF_RHS);
	SetJetskiAnimations(VEHICLEACTION_GET_OFF, ANIM_JETSKI_GETOFF_LHS, ANIM_JETSKI_GETOFF_RHS);
	SetAnimation(VEHICLEACTION_QUICK_JACKED, ANIM_STD_QUICKJACKED);
	SetAnimations(VEHICLEACTION_ALIGN_HIGH, ANIM_STD_CAR_ALIGNHI_DOOR_LHS, ANIM_STD_CAR_ALIGNHI_DOOR_RHS);
	SetAnimation(VEHICLEACTION_COACH_GET_OUT, ANIM_STD_COACH_GET_OUT_LHS);
	SetAnimations(VEHICLEACTION_ROLL_OUT, ANIM_STD_ROLLOUT_LHS, ANIM_STD_ROLLOUT_RHS);
	SetAnimations(VEHICLEACTION_JUMP_OUT, ANIM_STD_ATV_JUMP_OUT_LHS, ANIM_STD_ATV_JUMP_OUT_RHS);
	SetAnimations(VEHICLEACTION_JUMP_OUT_HELI, 412, 412);
	SetAnimation(VEHICLEACTION_JUMP_OFF, ANIM_BIKE_GETOFF_BACK);
	ms_initialised = true;
}

void
CPedVehicleAnim::SetAnimation(int32 action, int32 anim)
{
	for (int32 i = 0; i < NUM_VEHICLEKINDS; i++)
		ms_animations[action][i] = anim;
}

void
CPedVehicleAnim::SetAnimations(int32 action, int32 left, int32 right)
{
	for (int32 i = 0; i < VEHICLEKIND_RIGHT_SIDE; i++)
		ms_animations[action][i] = left;
	for (int32 i = VEHICLEKIND_RIGHT_SIDE; i < NUM_VEHICLEKINDS; i++)
		ms_animations[action][i] = right;
}

void
CPedVehicleAnim::SetVanAnimations(int32 action, int32 left, int32 right)
{
	ms_animations[action][VEHICLEKIND_VAN_REAR] = left;
	ms_animations[action][VEHICLEKIND_VAN_REAR + VEHICLEKIND_RIGHT_SIDE] = right;
}

void
CPedVehicleAnim::SetLowAnimations(int32 action, int32 left, int32 right)
{
	ms_animations[action][VEHICLEKIND_LOW] = left;
	ms_animations[action][VEHICLEKIND_LOW + VEHICLEKIND_RIGHT_SIDE] = right;
}

void
CPedVehicleAnim::SetJetskiAnimations(int32 action, int32 left, int32 right)
{
	ms_animations[action][VEHICLEKIND_JETSKI_IN_WATER] = left;
	ms_animations[action][VEHICLEKIND_JETSKI_IN_WATER + VEHICLEKIND_RIGHT_SIDE] = right;
}

CPedVehicleAnim::CPedVehicleAnim(CPed *ped, CVehicle *vehicle, eDoors door)
	: m_vehicle(vehicle), m_ped(ped), m_door(door)
{
	if (!ms_initialised)
		Initialise();
	FindKind();
}

void
CPedVehicleAnim::FindKind()
{
	if (m_vehicle->bIsVan && (m_door == DOOR_REAR_LEFT || m_door == DOOR_REAR_RIGHT))
		m_kind = VEHICLEKIND_VAN_REAR;
	else if (m_vehicle->bLowVehicle)
		m_kind = VEHICLEKIND_LOW;
	else if (m_vehicle->m_vehType == VEHICLE_TYPE_JETSKI && m_vehicle->bIsInWater)
		m_kind = VEHICLEKIND_JETSKI_IN_WATER;
	else
		m_kind = VEHICLEKIND_NORMAL;
	if (m_door == DOOR_FRONT_RIGHT || m_door == DOOR_REAR_RIGHT)
		m_kind += VEHICLEKIND_RIGHT_SIDE;
}

AssocGroupId
CPedVehicleAnim::GetGroup(int32 anim)
{
	switch (anim) {
	case ANIM_STD_VAN_OPEN_DOOR_REAR_LHS ... ANIM_STD_VAN_GET_OUT_REAR_RHS: return ASSOCGRP_VAN;
	case ANIM_STD_VAN_GET_OUT_REAR_RHS + 1 ... ANIM_STD_COACH_GET_OUT_LHS: return ASSOCGRP_COACH;
	case ANIM_HELI_BAIL: return ASSOCGRP_HELI;
	case ANIM_STD_COACH_GET_OUT_LHS + 1 ... ANIM_BIKE_RIDE_P:
	case ANIM_JETSKI_ON_LHS ... ANIM_JETSKI_GETOFF_RHS: return m_vehicle->GetAnimGroupId();
	default: return ASSOCGRP_STD;
	}
}

void
CPedVehicleAnim::Add(int32 action)
{
	int32 anim = GetAnimation(ChooseAction(action), m_kind);
	m_ped->SetVehicleAnim(CAnimManager::Instance()->AddAnimation(
		(RslElementGroup *)m_ped->m_rslObject, GetGroup(anim), (AnimationId)anim));
}

void
CPedVehicleAnim::Blend(int32 action, float delta)
{
	int32 anim = GetAnimation(ChooseAction(action), m_kind);
	m_ped->SetVehicleAnim(CAnimManager::Instance()->BlendAnimation(
		(RslElementGroup *)m_ped->m_rslObject, GetGroup(anim), (AnimationId)anim, delta));
}

int32
CPedVehicleAnim::ChooseAction(int32 action)
{
	switch (action) {
	case VEHICLEACTION_JACKED:
		if (m_ped->bWillBeQuickJacked && m_door == DOOR_FRONT_LEFT)
			return VEHICLEACTION_QUICK_JACKED;
		break;
	case VEHICLEACTION_ALIGN: {
		CVector doorPos;
		doorPos = m_ped->GetPositionToOpenCarDoor(m_vehicle, m_ped->m_vehDoor, m_ped);
		if (doorPos.z - m_ped->GetPosition().z > 4.4f)
			return VEHICLEACTION_ALIGN_HIGH;
		break;
	}
	case VEHICLEACTION_GET_OUT: {
		bool isBike = m_vehicle->IsBikeType();
		if (!m_vehicle->CanPedExitCar(false) && m_ped->IsPlayer()) {
			if (isBike) {
				if (m_vehicle->CanPedJumpOutCar())
					return VEHICLEACTION_JUMP_OFF;
			} else if (m_vehicle->CanPedJumpOutCar()) {
				if (m_vehicle->m_vehType == VEHICLE_TYPE_HELI)
					return VEHICLEACTION_JUMP_OUT_HELI;
				if (m_vehicle->m_vehType == VEHICLE_TYPE_PLANE && !m_vehicle->IsHovercraft())
					return VEHICLEACTION_GET_OUT;
				if (m_vehicle->m_vehType == VEHICLE_TYPE_CAR)
					((CAutomobile *)m_vehicle)->SetDoorSwinging(DOOR_FRONT_LEFT);
				return VEHICLEACTION_ROLL_OUT;
			}
		}
		if (isBike)
			return VEHICLEACTION_GET_OFF;
		if (m_vehicle->bIsBus && (m_door == DOOR_FRONT_LEFT || m_door == DOOR_FRONT_RIGHT))
			return VEHICLEACTION_COACH_GET_OUT;
		break;
	}
	}
	return action;
}
