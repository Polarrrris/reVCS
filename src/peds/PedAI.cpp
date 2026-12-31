// PedAI.cpp. Follows Vice City, adapted to the LCS code
#include "formats.h"
#include "tinyxml.h"
#include "ped.h"
#include "pedfight.h"
#include "animation.h"
#include "modelinfo.h"
#include "world.h"
#include "routenode.h"
#include "vehicle.h"
#include "object.h"
#include "general.h"
#include "netped.h"
#include "timer.h"
#include "pools.h"
#include "streaming.h"
#include "camera.h"
#include "pedvehicleanims.h"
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
#include "garages.h"

// variables of this file (read through $gp)
CPedAnimInfo *PedAnimInfo = NULL; // 0x4883A8
int16 nEnterCarRangeMultiplier = 1; // 0x4883AC
int16 nThreatReactionRangeMultiplier = 1; // 0x3D862A

float fGetInBlendTime = 0.5f; // 0x4883B0, name ours
float fJackedBlendTime = 0.3f; // 0x4883B4, name ours

CVehicleDoorInfo::CVehicleDoorInfo(CVehicle *vehicle, uint32 component)
{
	bool isBike;
	if (vehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE || vehicle->m_vehType == VEHICLE_TYPE_JETSKI)
		isBike = true;
	else
		isBike = false;
	switch (component) {
	case CAR_DOOR_LF:
	case CAR_WINDSCREEN:
		m_door = DOOR_FRONT_LEFT;
		m_occupant = vehicle->pDriver;
		if (isBike)
			m_flag = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
		else
			m_flag = CAR_DOOR_FLAG_LF;
		break;
	case CAR_DOOR_LR:
		m_door = DOOR_REAR_LEFT;
		if (isBike) {
			m_occupant = vehicle->GetPassenger(0);
			m_flag = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
		} else {
			m_occupant = vehicle->GetPassenger(1);
			m_flag = CAR_DOOR_FLAG_LR;
		}
		break;
	case CAR_DOOR_RF:
		m_door = DOOR_FRONT_RIGHT;
		if (isBike) {
			m_occupant = vehicle->pDriver;
			m_flag = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
		} else {
			m_occupant = vehicle->GetPassenger(0);
			m_flag = CAR_DOOR_FLAG_RF;
		}
		break;
	case CAR_DOOR_RR:
		m_door = DOOR_REAR_RIGHT;
		if (isBike) {
			m_occupant = vehicle->GetPassenger(0);
			m_flag = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
		} else {
			m_occupant = vehicle->GetPassenger(2);
			m_flag = CAR_DOOR_FLAG_RR;
		}
		break;
	default:
		m_occupant = NULL;
		m_door = DOOR_FRONT_LEFT;
		m_flag = 0;
		break;
	}
	if (vehicle->m_nNumMaxPassengers == 0)
		m_flag = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RF | CAR_DOOR_FLAG_RR;
	m_vehicle = vehicle;
}

bool
CPed::CanSeeEntity(CEntity *entity, float threshold)
{
	float neededAngle = DEGTORAD(CGeneral::GetAngleBetweenPoints(
		entity->GetPosition().x, entity->GetPosition().y, GetPosition().x, GetPosition().y));
	if (neededAngle > TWOPI)
		neededAngle -= TWOPI;
	else if (neededAngle < 0.0f)
		neededAngle += TWOPI;
	float ourAngle = m_fRotationCur;
	if (ourAngle > TWOPI)
		ourAngle -= TWOPI;
	else if (ourAngle < 0.0f)
		ourAngle += TWOPI;
	float neededTurn = Abs(neededAngle - ourAngle);
	if (neededTurn < threshold || TWOPI - threshold < neededTurn)
		return true;
	return false;
}

bool
CPed::SelectGunIfArmed()
{
	for (int i = 0; i < TOTAL_WEAPON_SLOTS; i++) {
		CWeapon &weapon = m_weapons[i];
		if (weapon.m_nAmmoTotal > 0 && weapon.IsTypeGun()) {
			SetCurrentWeapon(i);
			return true;
		}
	}
	SetCurrentWeapon(WEAPONTYPE_UNARMED);
	return false;
}

void
CPed::PedAnimAlignCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	if (animAssoc) {
		if (animAssoc == ped->GetVehicleAnim())
			ped->SetVehicleAnim(NULL);
		animAssoc->blendDelta = -1000.0f;
	}
	if (veh == NULL || veh->GetStatus() == STATUS_WRECKED)
		return;
	if (!(ped->GetPedState() == PED_ENTER_CAR || ped->GetPedState() == PED_CARJACK)) {
		if (ped->GetPedState() != PED_DRIVING)
			ped->QuitEnteringCar();
		return;
	}
	uint32 door = ped->m_vehDoor;
	if (door == 0 || ped->m_fHealth == 0.0f) {
		ped->QuitEnteringCar();
		return;
	}
	CVehicleDoorInfo info(veh, door);
	veh->PedStartOpeningDoor(ped, info.m_door);
}

void
CPed::PedAnimDoorOpenCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	if (veh == NULL || veh->GetStatus() == STATUS_WRECKED)
		return;
	if (ped->m_nPedState != PED_ENTER_CAR && ped->m_nPedState != PED_CARJACK) {
		if (ped->m_nPedState != PED_DRIVING)
			ped->QuitEnteringCar();
		return;
	}
	CVehicleDoorInfo info(veh, ped->GetVehDoor());
	CPedVehicleAnim anim(ped, veh, info.m_door);
	if (info.IsDoor(DOOR_FRONT_RIGHT) && info.m_occupant == NULL && ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER)
		info.m_occupant = veh->pDriver;
	if (ped->m_fHealth == 0.0f ||
		(CPad::GetPad(0)->ArePlayerControlsDisabled() && info.m_occupant && info.m_occupant->IsPlayer())) {
		ped->QuitEnteringCar();
		return;
	}
	bool vehUpsideDown = false;
	if (veh->IsUpsideDown())
		vehUpsideDown = true;
	if (ped->bCancelEnteringCar) {
		if (ped->IsPlayer() && veh->pDriver && veh->pDriver->m_nPedType == PEDTYPE_COP)
			FindPlayerPed()->SetWantedLevelNoDrop(1);
		ped->QuitEnteringCar();
		ped->RestorePreviousObjective();
		ped->bCancelEnteringCar = false;
		return;
	}
	if (!veh->IsDoorMissing(info.m_door) && veh->m_vehType == VEHICLE_TYPE_CAR)
		((CAutomobile *)veh)->SetDoorSwinging(info.m_door);
	if (veh->m_vecMoveSpeed.Magnitude() > 0.2f) {
		ped->QuitEnteringCar();
		if (ped->GetVehDoor() == CAR_DOOR_LF || ped->GetVehDoor() == CAR_DOOR_LR)
			ped->SetFall(1000, ANIM_STD_HIGHIMPACT_RIGHT, false);
		else
			ped->SetFall(1000, ANIM_STD_HIGHIMPACT_LEFT, false);
		return;
	}
	veh->ProcessOpenDoor(ped->GetVehDoor(), ANIM_STD_CAR_OPEN_DOOR_LHS, 1.0f);
	if (ped->m_nPedState == PED_CARJACK && !veh->bIsBus) {
		if (vehUpsideDown) {
			ped->QuitEnteringCar();
			if (ped->m_nPedType == PEDTYPE_COP)
				((CCopPed *)ped)->SetArrestPlayer(ped->m_pedInObjective);
		}
		if (info.IsLeft()) {
			if (info.m_occupant) {
				if (info.m_occupant->m_nPedState == PED_DRIVING && !info.m_occupant->bDontDragMeOutCar) {
					anim.Add(VEHICLEACTION_PULL_OUT_PED);
					ped->GetVehicleAnim()->SetFinishCallback(PedAnimPullPedOutCB, ped);
				} else {
					ped->QuitEnteringCar();
					info.m_occupant = NULL;
				}
			} else {
				anim.Add(VEHICLEACTION_GET_IN);
				ped->GetVehicleAnim()->SetFinishCallback(PedAnimGetInCB, ped);
			}
		} else {
			if (info.m_occupant && !info.m_occupant->bDontDragMeOutCar) {
				if (info.m_occupant->m_nPedState == PED_DRIVING) {
					anim.Add(VEHICLEACTION_PULL_OUT_PED);
					ped->GetVehicleAnim()->SetFinishCallback(PedAnimPullPedOutCB, ped);
				} else {
					ped->QuitEnteringCar();
					info.m_occupant = NULL;
				}
			} else if (ped->m_nPedType == PEDTYPE_COP) {
				CPed *victim = ped->m_pedInObjective;
				ped->QuitEnteringCar();
				if (victim && victim->m_nPedState == PED_DRIVING) {
					veh->SetStatus(STATUS_PLAYER_DISABLED);
					if (victim->IsPlayer())
						((CCopPed *)ped)->SetArrestPlayer(victim);
					else {
						ped->ClearObjective();
						ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
					}
				} else if (!veh->IsDoorMissing(DOOR_FRONT_RIGHT))
					((CAutomobile *)veh)->SetDoorSwinging(DOOR_FRONT_RIGHT);
			} else {
				anim.Add(VEHICLEACTION_GET_IN);
				ped->GetVehicleAnim()->SetFinishCallback(PedAnimGetInCB, ped);
			}
		}
		if (info.m_occupant) {
			CPlayerPed *player = NULL;
			CCopPed *cop = NULL;
			veh->MakeNonDraggedPedsLeaveVehicle(info.m_occupant, ped, player, cop);
			if (player && cop) {
				cop->QuitEnteringCar();
				veh->SetStatus(STATUS_PLAYER_DISABLED);
				cop->SetArrestPlayer(player);
			}
			if (player != info.m_occupant) {
				if (!info.m_occupant->bDontDragMeOutCar)
					info.m_occupant->SetBeingDraggedFromCar(veh, ped->GetVehDoor(), false);
				if (info.m_occupant->IsGangMember())
					info.m_occupant->RegisterThreatWithGangPeds(ped);
			}
		}
	} else
		veh->PedStartGettingIn(ped);
}

void
CPed::PedAnimPullPedOutCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	CPad *pad;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	if (ped->m_nPedState != PED_ENTER_CAR && ped->m_nPedState != PED_CARJACK) {
		if (ped->m_nPedState != PED_DRIVING)
			ped->QuitEnteringCar();
		return;
	}
	if (veh == NULL || veh->GetStatus() == STATUS_WRECKED)
		return;
	if (ped->IsPlayer()) {
		switch (ped->m_nPedType) {
		case PEDTYPE_PLAYER1: pad = CPad::GetPad(0); break;
		case PEDTYPE_PLAYER2: pad = CPad::GetPad(1); break;
		case PEDTYPE_PLAYER3: pad = CPad::GetPad(2); break;
		case PEDTYPE_PLAYER4: pad = CPad::GetPad(3); break;
		default: pad = NULL; break;
		}
		if (!pad->ArePlayerControlsDisabled()) {
			if (pad->GetTarget() || pad->GetLeftStickX() || pad->GetLeftStickY() || pad->GetDPadUp() ||
				pad->GetDPadDown() || pad->GetDPadLeft() || pad->GetDPadRight()) {
				ped->QuitEnteringCar();
				ped->RestorePreviousObjective();
				return;
			}
		}
	}
	if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER)
		veh->PedStartGettingInAfterPullOut(ped);
	else
		ped->QuitEnteringCar();
}

void
CPed::PedAnimGetInCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	if (veh == NULL || veh->GetStatus() == STATUS_WRECKED || ped->m_nPedState == PED_DIE ||
		ped->m_nPedState == PED_DEAD)
		return;
	if (ped->m_nPedState != PED_ENTER_CAR && ped->m_nPedState != PED_CARJACK) {
		if (ped->m_nPedState != PED_DRIVING)
			ped->QuitEnteringCar();
		return;
	}
	ped->RemoveWeaponWhenEnteringVehicle();
	if (ped->IsPlayer() && ped->bGonnaKillTheCarJacker && ((CPlayerPed *)ped)->m_pArrestingCop) {
		PedSetInCarCB(NULL, ped);
		ped->SetLastPedState(ped->m_nPedState);
		ped->SetPedState(PED_ARRESTED);
		ped->bGonnaKillTheCarJacker = false;
		if (ped->m_pMyVehicle) {
			ped->m_pMyVehicle->m_nNumGettingIn = 0;
			ped->m_pMyVehicle->m_nGettingInFlags = 0;
			ped->m_pMyVehicle->SetHandbrake(true);
			ped->m_pMyVehicle->SetStatus(STATUS_PLAYER_DISABLED);
		}
		return;
	}
	if (ped->IsPlayer() && ped->m_vehDoor == CAR_DOOR_LF &&
		(Pads[0].GetAccelerate() >= 255.0f || Pads[0].GetBrake() >= 255.0f) && veh->m_vehType == VEHICLE_TYPE_CAR &&
		!veh->GetDriver()) {
		if (!animAssoc || animAssoc->GetAnimId() != ANIM_STD_CAR_JUMP_IN_LO_LHS)
			if (((CAutomobile *)veh)->Damage.GetDoorStatus(DOOR_FRONT_LEFT) != DOOR_STATUS_MISSING)
				((CAutomobile *)veh)->SetDoorSwinging(DOOR_FRONT_LEFT);
		PedSetInCarCB(NULL, ped);
		return;
	}
	if (veh->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE || veh->m_vehType == VEHICLE_TYPE_JETSKI) {
		PedSetInCarCB(NULL, ped);
		return;
	}
	CVehicleDoorInfo info(veh, ped->m_vehDoor);
	CPedVehicleAnim anim(ped, veh, info.m_door);
	bool closeDoor = true;
	if (veh->IsOpenTopCar() && info.m_door == DOOR_FRONT_LEFT && veh->IsDoorClosed(DOOR_FRONT_LEFT))
		closeDoor = false;
	else if (!ped->m_pMyVehicle->IsDoorMissing(info.m_door) && ped->m_pMyVehicle->m_vehType == VEHICLE_TYPE_CAR)
		((CAutomobile *)ped->m_pMyVehicle)->SetDoorSwinging(info.m_door);
	if (veh->GetDriver() && (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->m_nPedState == PED_CARJACK)) {
		if (veh->bIsBus) {
			veh->GetDriver()->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
			if (veh->GetDriver()->IsPlayer()) {
				veh->SetHandbrake(true);
				veh->SetStatus(STATUS_PLAYER_DISABLED);
			}
			veh->GetDriver()->bBusJacked = true;
			veh->bIsBeingCarJacked = false;
			CPed *driver = veh->GetDriver();
			driver->SetPedState(PED_IDLE);
			veh->SetDriver(NULL);
			driver->SetPedState(PED_DRIVING);
			PedSetInCarCB(NULL, ped);
			if (ped->m_nPedType == PEDTYPE_COP || ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT ||
				ped->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS)
				ped->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
			ped->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 400;
			return;
		}
		if (veh->GetDriver() != ped && ped->m_vehDoor != CAR_DOOR_LF) {
			if (!veh->GetDriver()->IsPlayer()) {
				veh->GetDriver()->bUsePedNodeSeek = true;
				veh->GetDriver()->ClearNextPathNode();
				if (veh->GetDriver()->m_pedStats->m_temper > veh->GetDriver()->m_pedStats->m_fear &&
					veh->GetDriver()->CharCreatedBy != MISSION_CHAR && veh->VehicleCreatedBy != MISSION_VEHICLE) {
					veh->GetDriver()->bGonnaKillTheCarJacker = true;
					veh->GetDriver()->bFleeAfterExitingCar = false;
					veh->GetDriver()->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, ped);
					if (veh->GetDriver()->m_nPedType == PEDTYPE_COP && ped->IsPlayer())
						FindPlayerPed()->SetWantedLevelNoDrop(1);
				} else
					veh->GetDriver()->bFleeAfterExitingCar = true;
			}
			if ((ped->m_nPedType == PEDTYPE_EMERGENCY && ped->m_nPedType == veh->GetDriver()->m_nPedType) ||
				(ped->m_nPedType == PEDTYPE_COP && ped->m_nPedType == veh->GetDriver()->m_nPedType)) {
				ped->m_objective = OBJECTIVE_ENTER_CAR_AS_PASSENGER;
			} else {
				veh->GetDriver()->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
				if (veh->m_vehType == VEHICLE_TYPE_CAR)
					veh->GetDriver()->Say(SOUND_PED_CAR_JACKED);
				veh->GetDriver()->SetRadioStation();
				if (veh->m_nDoorLock == CARLOCK_UNLOCKED && veh->m_vehType == VEHICLE_TYPE_CAR)
					ped->Say(SOUND_PED_CAR_JACKING);
			}
		}
	}
	if (!veh->IsDoorMissing(info.m_door) && closeDoor && !veh->bIsBus) {
		anim.Add(VEHICLEACTION_CLOSE_DOOR);
		ped->GetVehicleAnim()->SetFinishCallback(PedAnimDoorCloseCB, ped);
	} else
		PedAnimDoorCloseCB(NULL, ped);
}

void
CPed::PedShuffle()
{
	CVehicleDoorInfo info(m_pMyVehicle, m_vehDoor);
	CPedVehicleAnim anim(this, m_pMyVehicle, info.m_door);
	if (m_pMyVehicle->GetPassenger(0) != this)
		return;
	if (m_pMyVehicle->pDriver && m_pMyVehicle->pDriver->m_objective != OBJECTIVE_LEAVE_CAR)
		return;
	m_pMyVehicle->RemovePassenger(this);
	anim.Add(VEHICLEACTION_SHUFFLE);
	m_objective = OBJECTIVE_ENTER_CAR_AS_DRIVER;
	SetInVehicle(false);
	GetVehicleAnim()->SetFinishCallback(PedSetInCarCB, this);
}

void
CPed::PedAnimDoorCloseCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CAutomobile *veh = (CAutomobile *)(ped->m_pMyVehicle);
	if (veh == NULL || veh->GetStatus() == STATUS_WRECKED || ped->m_nPedState == PED_DIE ||
		ped->m_nPedState == PED_DEAD)
		return;
	if (ped->m_nPedState != PED_ENTER_CAR && ped->m_nPedState != PED_CARJACK) {
		if (ped->m_nPedState != PED_DRIVING)
			ped->QuitEnteringCar();
		return;
	}
	CVehicleDoorInfo info(veh, ped->m_vehDoor);
	CPedVehicleAnim anim(ped, veh, info.m_door);
	bool swingDoor = !veh->bIsBus && !veh->UsesJumpInAnims();
	if (swingDoor)
		veh->ProcessOpenDoor(ped->m_vehDoor, ANIM_STD_CAR_CLOSE_DOOR_LHS, 1.0f);
	if (veh->Damage.GetDoorStatus(info.m_door) == DOOR_STATUS_SWINGING)
		veh->Damage.SetDoorStatus(info.m_door, DOOR_STATUS_OK);
	bool noShuffle = false;
	uint32 rolling = veh->pHandling->ModelFlags & HANDLING_MIDDLE_SEAT;
	if (rolling || veh->pHandling->ModelFlags & HANDLING_TANDEM_SEATS)
		noShuffle = true;
	if (info.m_door == DOOR_FRONT_LEFT || ped->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER || noShuffle ||
		veh->bIsBus || veh->m_nNumMaxPassengers == 0) {
		PedSetInCarCB(NULL, ped);
	} else if (ped->m_vehDoor == CAR_DOOR_RF &&
		(veh->m_nGettingInFlags & CAR_DOOR_FLAG_LF ||
			(veh->pDriver != NULL && veh->pDriver->m_objective != OBJECTIVE_LEAVE_CAR &&
				veh->pDriver->m_objective != OBJECTIVE_LEAVE_CAR_AND_DIE))) {
		if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->m_nPedState == PED_CARJACK)
			veh->bIsBeingCarJacked = false;
		ped->m_objective = OBJECTIVE_ENTER_CAR_AS_PASSENGER;
		PedSetInCarCB(NULL, ped);
		if (veh->pDriver) {
			veh->pDriver->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
			if (!veh->pDriver->IsPlayer())
				veh->pDriver->bFleeAfterExitingCar = true;
			veh->pDriver->bUsePedNodeSeek = true;
			veh->pDriver->ClearNextPathNode();
		}
	} else {
		if (animAssoc)
			animAssoc->blendDelta = -1000.0f;
		if (veh->pHandling->ModelFlags & HANDLING_TANDEM_SEATS) {
			PedSetInCarCB(animAssoc, ped);
			return;
		}
		anim.Add(VEHICLEACTION_SHUFFLE);
		ped->GetVehicleAnim()->SetFinishCallback(PedSetInCarCB, ped);
	}
}

void
CPed::PedAnimStepOutCarCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	if (animAssoc) {
		if ((animAssoc->GetAnimId() == ANIM_STD_ROLLOUT_LHS || animAssoc->GetAnimId() == ANIM_STD_ROLLOUT_RHS) && ped &&
			ped->m_nPedState == PED_FALL) {
			ped->RestoreHeadingRate();
			return;
		}
		animAssoc->blendDelta = -1000.0f;
		if (animAssoc->GetAnimId() == ANIM_BIKE_GETOFF_BACK)
			ped->RestoreHeadingRate();
	}
	if (veh == NULL) {
		PedSetOutCarCB(NULL, ped);
		return;
	}
	CVector posForZ = ped->GetPosition();
	bool foundGround = CPedPlacement::FindZCoorForPed(&posForZ, true);
	if (veh->m_vehType == VEHICLE_TYPE_HELI) {
		float waterLevel;
		if (CWaterLevel::GetWaterLevel(posForZ.x, posForZ.y, posForZ.z, &waterLevel, true) && !foundGround &&
			ped->GetPosition().z < waterLevel) {
			posForZ.z = waterLevel - 1.0f;
			ped->SetPosition(posForZ);
		}
		CVehicleDoorInfo info(veh, ped->m_vehDoor);
		((CAutomobile *)veh)->SetDoorSwinging(info.m_door);
		ped->MoveToRootBone();
		CWorld::pIgnoreEntity = NULL;
		ped->PositionPedOutOfCollision();
		PedSetOutCarCB(NULL, ped);
		return;
	}
	if (posForZ.z < veh->GetPosition().z - 0.5f) {
		CVehicleDoorInfo info(veh, ped->m_vehDoor);
		((CAutomobile *)veh)->SetDoorSwinging(info.m_door);
		PedSetOutCarCB(NULL, ped);
		return;
	}
	veh->m_nStaticFrames = 0;
	veh->SetMoveSpeed(veh->m_vecMoveSpeed + CVector(0.001f, 0.001f, 0.001f));
	veh->m_vecTurnSpeed += CVector(0.001f, 0.001f, 0.001f);
	if (!veh->bIsBus && !veh->UsesJumpInAnims())
		veh->ProcessOpenDoor(ped->m_vehDoor, ANIM_STD_GETOUT_LHS, 1.0f);
	if (veh) {
		CVehicleDoorInfo info(veh, ped->m_vehDoor);
		CPedVehicleAnim anim(ped, veh, info.m_door);
		bool closeDoor = !veh->IsDoorMissing(info.m_door);
		if (ped->IsPlayer()) {
			CPad *pad;
			switch (ped->m_nPedType) {
			case PEDTYPE_PLAYER1: pad = CPad::GetPad(0); break;
			case PEDTYPE_PLAYER2: pad = CPad::GetPad(1); break;
			case PEDTYPE_PLAYER3: pad = CPad::GetPad(2); break;
			case PEDTYPE_PLAYER4: pad = CPad::GetPad(3); break;
			default: pad = NULL; break;
			}
			bool engineIsIntact = veh->m_vehType == VEHICLE_TYPE_CAR &&
				((CAutomobile *)veh)->Damage.GetEngineStatus() >= ENGINE_STATUS_ON_FIRE;
			if ((!pad->ArePlayerControlsDisabled() && veh->m_nDoorLock != CARLOCK_FORCE_SHUT_DOORS &&
					(pad->GetTarget() || pad->GetLeftStickX() || pad->GetLeftStickY() || pad->GetDPadUp() ||
						pad->GetDPadDown() || pad->GetDPadLeft() || pad->GetDPadRight())) ||
				veh->bIsBus || veh->m_pCarFire || engineIsIntact)
				closeDoor = false;
		}
		if (ped->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE)
			closeDoor = false;
		if (closeDoor) {
			if (!(ped->bFleeAfterExitingCar || ped->bGonnaKillTheCarJacker))
				anim.Add(VEHICLEACTION_CLOSE);
			else if (!veh->IsDoorMissing(info.m_door))
				((CAutomobile *)veh)->SetDoorSwinging(info.m_door);
			if (ped->GetVehicleAnim())
				ped->GetVehicleAnim()->SetFinishCallback(PedSetOutCarCB, ped);
		} else {
			if (!veh->IsDoorMissing(info.m_door) && !veh->bIsBus)
				((CAutomobile *)veh)->SetDoorSwinging(info.m_door);
			PedSetOutCarCB(NULL, ped);
		}
	} else
		PedSetOutCarCB(NULL, ped);
}

void
CPed::LineUpPedWithCar(uint32 phase)
{
	CVector neededPos;
	CVector autoZPos;
	bool multExtractedFromAnim = false;
	bool vehIsUpsideDown = false;
	bool multExtractedFromAnimBus = false;
	bool stillGettingInOut = false;
	float zBlend = 0.0f;
	float seatPosMult;
	float animTime, animLength, animFraction; // used for several things

	if (GetVehicleAnim() && GetVehicleAnim()->GetAnimId() == ANIM_HELI_BAIL) { // sits on the other side
		CVector pos =
			((CVehicleModelInfo *)CModelInfo::GetModelInfo(m_pMyVehicle->GetModelIndex()))->GetFrontSeatPosn();
		pos.x = -pos.x;
		pos = m_pMyVehicle->GetMatrix() * pos;
		SetPosition(pos);
		m_fRotationCur = m_pMyVehicle->GetForward().Heading();
		return;
	}
	if (!bChangedSeat && phase != LINE_UP_TO_CAR_2) {
		if (m_pMyVehicle->IsBikeType()) {
			if (GetAnimAssociation(GetClump(), ANIM_BIKE_RIDE) || GetAnimAssociation(GetClump(), ANIM_BIKE_RIDE_P)) {
				SetPedPositionInCar();
				return;
			}
		} else {
			if (GetAnimAssociation(GetClump(), ANIM_STD_CAR_SIT) ||
				GetAnimAssociation(GetClump(), ANIM_STD_CAR_SIT_LO) ||
				GetAnimAssociation(GetClump(), ANIM_STD_CAR_SIT_P) ||
				GetAnimAssociation(GetClump(), ANIM_STD_CAR_SIT_P_LO)) {
				SetPedPositionInCar();
				return;
			}
		}
		bChangedSeat = true;
	}
	if (phase == LINE_UP_TO_CAR_FALL) {
		SetPedPositionInCar();
		autoZPos = GetPosition();
		CPedPlacement::FindZCoorForPed(&autoZPos, true);
		if (GetVehicleAnim() &&
			(GetVehicleAnim()->GetAnimId() == ANIM_STD_ROLLOUT_LHS ||
				GetVehicleAnim()->GetAnimId() == ANIM_STD_ROLLOUT_RHS)) {
			if (autoZPos.z > GetPosition().z)
				GetMatrix().pz = autoZPos.z;
		}
		if (GetVehicleAnim() && GetVehicleAnim()->GetAnimId() == ANIM_BIKE_HIT) {
			if (autoZPos.z > GetPosition().z) {
				GetMatrix().pz += (autoZPos.z - GetMatrix().pz) *
					(GetVehicleAnim()->GetCurrentTime() / GetVehicleAnim()->GetTotalLength());
			}
		} else if (GetVehicleAnim() && GetVehicleAnim()->GetAnimId() == ANIM_BIKE_GETOFF_BACK) {
			float blendTime = 0.35f;
			if (m_pMyVehicle->GetModelIndex() == MI_FAGGIO || m_pMyVehicle->GetModelIndex() == MI_FREEWAY ||
				m_pMyVehicle->GetModelIndex() == MI_ANGEL)
				blendTime = 0.55f;
			if (autoZPos.z > GetPosition().z)
				GetMatrix().pz += (autoZPos.z - GetMatrix().pz) * (GetVehicleAnim()->GetCurrentTime() / blendTime);
		}
		return;
	}
	if (phase == LINE_UP_TO_CAR_START)
		SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
	CVehicle *veh = m_pMyVehicle;
	if (veh->GetUp().z <= -0.8f)
		vehIsUpsideDown = true;

	if (vehIsUpsideDown) {
		if (GetVehDoor() == CAR_DOOR_RF || GetVehDoor() == CAR_DOOR_RR)
			m_fRotationDest = veh->GetForward().Heading() - PI;
		else
			m_fRotationDest = veh->GetForward().Heading();
	} else if (veh->bIsBus) {
		if (GetAnimAssociation(GetClump(), ANIM_STD_ROLLOUT_LHS))
			m_fRotationDest = veh->GetForward().Heading();
		else if (GetVehDoor() == CAR_DOOR_LF || GetVehDoor() == CAR_DOOR_LR)
			m_fRotationDest = veh->GetForward().Heading() - HALFPI;
		else
			m_fRotationDest = veh->GetForward().Heading() + HALFPI;
	} else if (m_vehDoor == CAR_WINDSCREEN)
		m_fRotationDest = veh->GetForward().Heading() + PI;
	else
		m_fRotationDest = veh->GetForward().Heading();

	if (GetVehicleAnim()) {
		int32 animId = GetVehicleAnim()->GetAnimId();
		switch (animId) {
		case ANIM_STD_CAR_CLOSE_LHS:
		case ANIM_STD_CAR_CLOSE_RHS:
		case ANIM_STD_COACH_OPEN_LHS:
		case ANIM_STD_COACH_OPEN_RHS:
		case ANIM_STD_COACH_GET_IN_LHS:
		case ANIM_STD_COACH_GET_IN_RHS:
		case ANIM_STD_COACH_GET_OUT_LHS: seatPosMult = 1.0f; break;
		case ANIM_STD_CAR_GET_IN_LHS:
		case ANIM_STD_CAR_GET_IN_RHS:
			if (veh && veh->GetVehicleType() == VEHICLE_TYPE_CAR && veh->bIsBig) {
				multExtractedFromAnimBus = true;
				zBlend = GetVehicleAnim()->currentTime;
				zBlend /= GetVehicleAnim()->GetTotalLength();
				zBlend = Min(fGetInBlendTime, zBlend);
				zBlend /= fGetInBlendTime;
			}
			// fall through
		case ANIM_STD_QUICKJACK:
		case ANIM_STD_CAR_GET_IN_LO_LHS:
		case ANIM_STD_CAR_GET_IN_LO_RHS:
		case ANIM_STD_BOAT_DRIVE:
			animTime = GetVehicleAnim()->currentTime;
			animLength = GetVehicleAnim()->GetTotalLength();
			animTime = animLength - animTime;
			seatPosMult = animTime / animLength;
			break;
		case ANIM_STD_CAR_JUMP_IN_LO_LHS:
			animTime = GetVehicleAnim()->currentTime;
			animLength = GetVehicleAnim()->GetTotalLength();
			animTime = Max(0.0f, animLength * 0.5f - animTime);
			seatPosMult = animTime / animLength;
			break;
		case ANIM_STD_ATV_JUMP_OUT_LHS:
		case ANIM_STD_ATV_JUMP_OUT_RHS:
			animTime = GetVehicleAnim()->currentTime;
			animLength = GetVehicleAnim()->GetTotalLength();
			animTime = Max(0.0f, animLength * 0.5f - animTime);
			seatPosMult = 1.0f - animTime / animLength;
			break;
		case ANIM_STD_CAR_JUMP_IN_LHS:
		case ANIM_STD_CAR_JUMP_IN_RHS:
		case ANIM_STD_VAN_GET_IN_REAR_LHS:
		case ANIM_STD_VAN_GET_IN_REAR_RHS:
			animTime = GetVehicleAnim()->currentTime;
			animLength = GetVehicleAnim()->GetTotalLength();
			seatPosMult = 1.0f - animTime / animLength;
			break;
		case ANIM_STD_JACKEDCAR_RHS:
		case ANIM_STD_JACKEDCAR_LO_RHS:
		case ANIM_STD_JACKEDCAR_LHS:
		case ANIM_STD_JACKEDCAR_LO_LHS:
			multExtractedFromAnim = true;
			zBlend =
				Max(0.0f, GetVehicleAnim()->GetCurrentTime() / GetVehicleAnim()->GetTotalLength() - fJackedBlendTime) /
				(1.0f - fJackedBlendTime);
			// fall through
		case ANIM_STD_QUICKJACKED:
		case ANIM_STD_GETOUT_LHS:
		case ANIM_STD_GETOUT_LO_LHS:
		case ANIM_STD_GETOUT_RHS:
		case ANIM_STD_GETOUT_LO_RHS:
			if (!multExtractedFromAnim) {
				multExtractedFromAnim = true;
				zBlend =
					Max(0.0f,
						GetVehicleAnim()->GetCurrentTime() / GetVehicleAnim()->GetTotalLength() - fGetInBlendTime) /
					(1.0f - fGetInBlendTime);
			}
			// fall through
		case ANIM_STD_CRAWLOUT_LHS:
		case ANIM_STD_CRAWLOUT_RHS:
		case ANIM_STD_VAN_GET_OUT_REAR_LHS:
		case ANIM_STD_VAN_GET_OUT_REAR_RHS:
		case ANIM_BIKE_GETOFF_LHS:
		case ANIM_BIKE_GETOFF_RHS:
		case ANIM_JETSKI_GETOFF_LHS:
		case ANIM_JETSKI_GETOFF_RHS:
			animTime = GetVehicleAnim()->currentTime;
			animLength = GetVehicleAnim()->GetTotalLength();
			seatPosMult = animTime / animLength;
			break;
		case ANIM_STD_CAR_CLOSE_DOOR_LHS:
		case ANIM_STD_CAR_CLOSE_DOOR_LO_LHS:
		case ANIM_STD_CAR_CLOSE_DOOR_RHS:
		case ANIM_STD_CAR_CLOSE_DOOR_LO_RHS:
		case ANIM_STD_CAR_SHUFFLE_RHS:
		case ANIM_STD_CAR_SHUFFLE_LO_RHS: seatPosMult = 0.0f; break;
		default:
			if (veh->IsBikeType())
				seatPosMult = 0.0f;
			else if (InVehicle())
				seatPosMult = 0.0f;
			else
				seatPosMult = 1.0f;
			break;
		}
	} else {
		if (veh->IsBikeType())
			seatPosMult = 0.0f;
		else if (InVehicle())
			seatPosMult = 0.0f;
		else
			seatPosMult = 1.0f;
	}

	if (phase == LINE_UP_TO_CAR_2)
		neededPos = GetPosition();
	else
		neededPos = GetPositionToOpenCarDoor(veh, m_vehDoor, seatPosMult, this);
	autoZPos = neededPos;
	if (!veh->bIsInWater)
		CPedPlacement::FindZCoorForPed(&autoZPos, true);
	else if (veh->GetVehicleType() == VEHICLE_TYPE_BOAT && veh->IsUpsideDown())
		autoZPos.z += 1.0f;
	if (veh->GetVehicleType() == VEHICLE_TYPE_JETSKI && veh->IsUpsideDown())
		autoZPos.z += 1.0f;

	if (phase == LINE_UP_TO_CAR_END || phase == LINE_UP_TO_CAR_2) {
		neededPos.z = GetPosition().z;
		if (!veh->bIsBus || vehIsUpsideDown) {
			float nextZSpeed = GetMoveSpeed().z - 0.008f * CTimer::GetTimeStep();
			if (neededPos.z + nextZSpeed < autoZPos.z) {
				neededPos.z = autoZPos.z;
				SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
			} else {
				CVector speed = m_vecMoveSpeed;
				speed.z = nextZSpeed;
				SetMoveSpeed(speed);
				ApplyMoveSpeed();
				neededPos.z = GetPosition().z;
			}
		}
	}

	if (autoZPos.z > neededPos.z || veh->IsBikeType()) {
		if (veh->IsBikeType() && GetVehicleAnim()) {
			float bikeBlend;
			if (GetVehicleAnim()->GetAnimId() == ANIM_BIKE_GETOFF_LHS ||
				GetVehicleAnim()->GetAnimId() == ANIM_BIKE_GETOFF_RHS)
				bikeBlend = 1.0f - seatPosMult;
			else if (GetVehicleAnim()->GetAnimId() == ANIM_JETSKI_ON_LHS ||
				GetVehicleAnim()->GetAnimId() == ANIM_JETSKI_ON_RHS ||
				GetVehicleAnim()->GetAnimId() == ANIM_JETSKI_GETOFF_LHS ||
				GetVehicleAnim()->GetAnimId() == ANIM_JETSKI_GETOFF_RHS)
				bikeBlend = 0.0f;
			else if (GetVehicleAnim()->GetAnimId() == ANIM_BIKE_JUMPON_LHS ||
				GetVehicleAnim()->GetAnimId() == ANIM_BIKE_JUMPON_RHS)
				bikeBlend = Min(1.0f, 2.0f * GetVehicleAnim()->GetCurrentTime() / GetVehicleAnim()->GetTotalLength());
			else if (GetVehicleAnim()->GetAnimId() == ANIM_BIKE_KICK)
				bikeBlend = GetVehicleAnim()->GetCurrentTime() / GetVehicleAnim()->GetTotalLength();
			else {
				bikeBlend = 0.0f;
				if (GetVehicleAnim()->GetAnimId() == ANIM_BIKE_RIDE && veh->GetVehicleType() != VEHICLE_TYPE_JETSKI)
					bikeBlend = 1.0f;
			}
			neededPos.z =
				autoZPos.z + bikeBlend * (veh->GetPosition().z - veh->GetHeightAboveRoad() + FEET_OFFSET - autoZPos.z);
		} else if (multExtractedFromAnim)
			neededPos.z += zBlend * (autoZPos.z - neededPos.z);
		else if (GetVehicleAnim() && GetVehicleAnim()->GetAnimId() != ANIM_STD_VAN_GET_IN_REAR_LHS &&
			GetVehicleAnim()->GetAnimId() != ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS &&
			GetVehicleAnim()->GetAnimId() != ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS &&
			GetVehicleAnim()->GetAnimId() != ANIM_STD_VAN_GET_IN_REAR_RHS) {
			neededPos.z = autoZPos.z;
			SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
		} else if (GetVehicleAnim() && GetVehicleAnim()->GetAnimId() != ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS &&
			GetVehicleAnim()->GetAnimId() != ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS) {
			animTime = GetVehicleAnim()->currentTime;
			animLength = GetVehicleAnim()->GetTotalLength();
			animTime = animLength - animTime;
			animFraction = animTime / animLength;
			neededPos.z += animFraction * (autoZPos.z - neededPos.z);
		}
	} else if (phase == LINE_UP_TO_CAR_START) {
		if (neededPos.z > GetPosition().z) {
			if (multExtractedFromAnimBus)
				neededPos.z = GetPosition().z + zBlend * (neededPos.z - GetPosition().z);
			else if (GetVehicleAnim() &&
				(GetVehicleAnim()->GetAnimId() == ANIM_STD_CAR_GET_IN_RHS ||
					GetVehicleAnim()->GetAnimId() == ANIM_STD_CAR_GET_IN_LHS ||
					GetVehicleAnim()->GetAnimId() == ANIM_STD_CAR_GET_IN_LO_RHS ||
					GetVehicleAnim()->GetAnimId() == ANIM_STD_CAR_GET_IN_LO_LHS ||
					GetVehicleAnim()->GetAnimId() == ANIM_STD_QUICKJACK ||
					GetVehicleAnim()->GetAnimId() == ANIM_STD_VAN_GET_IN_REAR_LHS ||
					GetVehicleAnim()->GetAnimId() == ANIM_STD_VAN_GET_IN_REAR_RHS)) {
				animTime = GetVehicleAnim()->currentTime;
				animLength = GetVehicleAnim()->GetTotalLength();
				animTime = animLength - animTime;
				animFraction = animTime / Max(0.1f, GetVehicleAnim()->timeStep);
				neededPos.z = GetPosition().z + (neededPos.z - GetPosition().z) / animFraction;
			} else if (GetPedState() == PED_ENTER_CAR || GetPedState() == PED_CARJACK ||
				(GetPedState() == PED_DRIVING && m_pMyVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE)) {
				if (GetPosition().z < autoZPos.z)
					neededPos.z = autoZPos.z;
				else
					neededPos.z = GetPosition().z;
			}
		}
	}

	if (CTimer::GetTimeInMilliseconds() < m_nPedStateTimer) {
		if ((veh->GetVehicleType() == VEHICLE_TYPE_BOAT || veh->GetVehicleType() == VEHICLE_TYPE_JETSKI) && !bOnBoat)
			stillGettingInOut = false;
		else
			stillGettingInOut = true;
	}
	if (stillGettingInOut) {
		float limitedDest = CGeneral::LimitRadianAngle(m_fRotationDest);
		float currentRot = m_fRotationCur;
		uint32 timeLeft = m_nPedStateTimer - CTimer::GetTimeInMilliseconds();
		animLength = 600.0f;
		animTime = timeLeft;
		if (animLength > 0.0f)
			animFraction = animTime / animLength;
		else
			animFraction = 0.0f;
		if (animFraction <= 0.0f) {
			m_vecOffsetSeek.x = 0.0f;
			m_vecOffsetSeek.y = 0.0f;
		}
		m_vecOffsetSeek.z = 0.0f;
		neededPos = neededPos - animFraction * m_vecOffsetSeek;
		if (currentRot + PI < limitedDest)
			limitedDest -= 2 * PI;
		else if (currentRot - PI > limitedDest)
			limitedDest += 2 * PI;
		currentRot -= (currentRot - limitedDest) * (1.0f - animFraction);
		m_fRotationCur = currentRot;
	} else
		m_fRotationCur = m_fRotationDest;

	if (seatPosMult <= 0.2f && !vehIsUpsideDown && veh->GetVehicleAppearance() != VEHICLE_APPEARANCE_BIKE &&
		veh->GetVehicleType() != VEHICLE_TYPE_JETSKI) {
		CMatrix vehDoorMat(veh->GetMatrix());
		CVector offset;
		CVector pos;
		offset = GetLocalPositionToOpenCarDoor(veh, m_vehDoor, 0.0f, this, 0);
		pos = Multiply3x3(vehDoorMat, offset);
		vehDoorMat.px += pos.x;
		vehDoorMat.py += pos.y;
		vehDoorMat.pz += pos.z;
		if (m_vehDoor == CAR_WINDSCREEN || veh->bIsBus) {
			CMatrix correctionMat;
			if (veh->bIsBus && (GetVehDoor() == CAR_DOOR_LF || GetVehDoor() == CAR_DOOR_LR))
				correctionMat.SetRotateZ(-HALFPI);
			else if (veh->bIsBus && (GetVehDoor() == CAR_DOOR_RF || GetVehDoor() == CAR_DOOR_RR))
				correctionMat.SetRotateZ(HALFPI);
			else
				correctionMat.SetRotateZ(PI);
			vehDoorMat *= correctionMat;
		}
		GetMatrix() = vehDoorMat;
	} else {
		SetPosition(neededPos);
		SetOrientation(0.0f, 0.0f, m_fRotationCur);
	}
}

void
CPed::SetCarJack(CVehicle *car)
{
	if (car->GetVehicleType() == VEHICLE_TYPE_BOAT || car->GetVehicleType() == VEHICLE_TYPE_JETSKI || m_fHealth <= 0.0f)
		return;
	CVehicleDoorInfo info(car, m_vehDoor);
	if (info.IsDoor(DOOR_FRONT_RIGHT) && info.m_occupant == NULL &&
		(m_nPedType == PEDTYPE_COP || car->pHandling->ModelFlags & HANDLING_MIDDLE_SEAT))
		info.m_occupant = car->pDriver;
	if (car->bIsBus)
		info.m_occupant = car->pDriver;
	if (!(IsPlayer() || GetObjective() == OBJECTIVE_KILL_CHAR_ANY_MEANS ||
			GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT || CharCreatedBy == MISSION_CHAR ||
			(car->VehicleCreatedBy != MISSION_VEHICLE && car->GetModelIndex() != MI_DODO)))
		return;
	if (info.m_occupant->IsPedDoingDriveByShooting())
		return;
	if (info.m_occupant->IsPlayer() && !IsPlayer() && (CTimer::GetFrameCounter() & 7) != (m_randomSeed & 7))
		return;
	if (GetPedState() != PED_CARJACK && !(car->m_nGettingInFlags & info.m_flag) &&
		!(car->m_nGettingOutFlags & info.m_flag) && !car->bIsBeingCarJacked && info.m_occupant &&
		(info.m_occupant->GetPedState() == PED_DRIVING || info.m_occupant->GetPedState() == PED_PASSENGER) &&
		car->IsDoorReadyOrFullyOpen(info.m_door) && !GetVehicleAnim())
		SetCarJack_AllClear(car, m_vehDoor, info.m_flag);
}

void
CPed::SetCarJack_AllClear(CVehicle *car, uint32 doorNode, uint32 doorFlag)
{
	if (GetPedState() != PED_SEEK_CAR)
		SetStoredState();
	SetSeekTarget(car);
	SetPedState(PED_CARJACK);
	car->bIsBeingCarJacked = true;
	SetMyVehicle((CVehicle *)GetSeekTarget());
	((CVehicle *)GetSeekTarget())->m_nNumGettingIn++;
	if (m_nPedType == PEDTYPE_COP)
		Say(SOUND_PED_ARREST_COP);
	else if (car->m_nDoorLock == CARLOCK_UNLOCKED && car->m_vehType == VEHICLE_TYPE_CAR)
		Say(SOUND_PED_CAR_JACKING, 1000);
	CVector carEnterPos;
	carEnterPos = GetPositionToOpenCarDoor(car, m_vehDoor, this);
	car->m_nGettingInFlags |= doorFlag;
	m_vecOffsetSeek = carEnterPos - GetPosition();
	m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 600;
	if (car->m_vehType == VEHICLE_TYPE_BIKE || car->m_vehType == VEHICLE_TYPE_BICYCLE || car->bIsBus) {
		bUsesCollision = false;
		PedAnimAlignCB(NULL, this);
	} else {
		// LCS alignment height; CPedVehicleAnim::ChooseAction now does the height test
		float zDiff = carEnterPos.z - GetPosition().z;
		if (zDiff < 0.0f)
			zDiff = 0.0f;
		bUsesCollision = false;
		CVehicleDoorInfo info(car, m_vehDoor);
		CPedVehicleAnim anim(this, car, info.m_door);
		anim.Blend(VEHICLEACTION_ALIGN, 4.0f);
		GetVehicleAnim()->SetFinishCallback(PedAnimAlignCB, this);
	}
}

void
CPed::SetBeingDraggedFromCar(CVehicle *veh, uint32 vehEnterType, bool quickJack)
{
	if (m_nPedState == PED_DRAG_FROM_CAR)
		return;
	HoldPosition();
	bUsesCollision = false;
	SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
	SetLastPedState(PED_IDLE);
	SetMoveState(PEDMOVE_STILL);
	SetSeekTarget(veh);
	if (veh->m_vehType == VEHICLE_TYPE_BIKE || veh->m_vehType == VEHICLE_TYPE_BICYCLE) {
		((CBike *)veh)->bIsBeingPickedUp = true;
		if (this == veh->GetPassenger(0) || (vehEnterType == CAR_WINDSCREEN && veh->GetPassenger(0) == NULL))
			m_vehDoor = CAR_DOOR_LR;
		else
			m_vehDoor = CAR_DOOR_LF;
	} else
		m_vehDoor = vehEnterType;
	if (m_vehDoor == CAR_DOOR_LF) {
		if (veh->pDriver && veh->pDriver->IsPlayer())
			veh->SetStatus(STATUS_PLAYER_DISABLED);
		else
			veh->SetStatus(STATUS_ABANDONED);
	}
	RemoveInCarAnims(false);
	SetMoveState(PEDMOVE_NONE);
	if (veh->m_vehType == VEHICLE_TYPE_BIKE || veh->m_vehType == VEHICLE_TYPE_BICYCLE ||
		veh->m_vehType == VEHICLE_TYPE_QUAD)
		LineUpPedWithCar(LINE_UP_TO_CAR_FALL);
	else
		LineUpPedWithCar(LINE_UP_TO_CAR_START);
	SetVehicleAnim(NULL);
	SetPedState(PED_DRAG_FROM_CAR);
	bChangedSeat = false;
	bWillBeQuickJacked = quickJack;
	SetOrientation(0.0f, 0.0f, m_fRotationCur);
	if (veh->m_vehType == VEHICLE_TYPE_CAR)
		Say(SOUND_PED_CAR_JACKED);
	SetRadioStation();
	CVehicleDoorInfo info(veh, m_vehDoor);
	veh->m_nGettingOutFlags |= info.m_flag;
}

// size 0x18
struct tNetPedAnim {
	uint8 unk_0[8];
	float m_fTime;
	uint8 unk_C[6];
	int16 m_nAnimId;
	uint8 unk_14[4];
	int16 GetAnimId() const { return m_nAnimId; }
};
// the animations in a cNetPedState
struct tNetPedAnims {
	uint8 unk_0[0xD6];
	uint8 m_num;
	tNetPedAnim m_anims[5];
	tNetPedAnim *GetAnim(int32 i) { return &m_anims[i]; }
};
struct tJackedAnims {
	uint16 anim, group, jackedAnim;
}; // the animation of the one who pulls, and that of the driver

// What is left of the pulling out of a driver in the net game: the states are never set any more, so that the second
// part does not work
void
CPed::ProcessBeingJacked()
{
	if (bIgnoresBeingJacked)
		return;
	tJackedAnims anims[5] = {
		{ ANIM_STD_QUICKJACK, ASSOCGRP_STD, ANIM_STD_QUICKJACKED },
		{ ANIM_STD_CAR_PULL_OUT_PED_LHS, ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LHS },
		{ ANIM_STD_CAR_PULL_OUT_PED_LO_LHS, ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LO_LHS },
		{ ANIM_STD_BIKE_ELBOW_LHS, ASSOCGRP_BIKE_STANDARD, ANIM_BIKE_HIT },
		{ ANIM_STD_BIKE_ELBOW_RHS, ASSOCGRP_BIKE_STANDARD, ANIM_BIKE_HIT },
	};
	int32 animId = -1;
	cNetPedStates *states = nil;
	if (GetVehicleAnim())
		animId = GetVehicleAnim()->animId;
	if (animId != ANIM_STD_QUICKJACKED && animId != ANIM_STD_JACKEDCAR_LHS && animId != ANIM_STD_JACKEDCAR_LO_LHS &&
		animId != ANIM_BIKE_HIT && animId != ANIM_STD_BIKE_FALLOFF) {
		CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(m_nJackedModel);
		CVector pos, offset;
		CMatrix matrix = m_jackedMatrix;
		CMatrix unused;
		pos = mi->GetFrontSeatPosn();
		AdjustFrontSeatPosition(pos);
		pos.x = -pos.x;
		offset = Multiply3x3(matrix, pos);
		//! GUESS: unused, inferred from the size of the frame; number and place found by trying
		CVector unused1, unused2, unused3;
		matrix.Translate(offset);
		unused.SetUnity();
		m_fRotationCur = m_fJackedHeading;
		GetMatrix() = matrix;
		unk_301280();
	} else if (GetVehicleAnim()->animId != ANIM_BIKE_HIT && GetVehicleAnim()->animId != ANIM_STD_BIKE_FALLOFF) {
		bool found = false;
		for (int32 i = 0; i < ((tNetPedAnims *)states->Get())->m_num; i++) {
			if (((tNetPedAnims *)states->Get())->GetAnim(i)->GetAnimId() == anims[m_nJackedAnimPair].anim) {
				float time = ((tNetPedAnims *)states->Get())->GetAnim(i)->m_fTime;
				found = true;
				GetVehicleAnim()->SetCurrentTime(time);
				PlaceBeingJacked();
				break;
			}
		}
		if (!found)
			GetVehicleAnim()->flags |= ASSOC_RUNNING;
	} else {
		CVector delta(m_vecAnimMoveDelta.x, m_vecAnimMoveDelta.y, 0.0f);
		CMatrix matrix;
		float heading = GetForward().Heading();
		matrix.SetRotateZ(heading);
		delta = matrix * delta;
		CVector pos = GetPosition() + delta;
		SetTranslateOnly(pos);
	}
}

void
CPed::unk_301280()
{
}

void
CPed::DoBumpNoiseWhenPassengerPulledOut()
{
	if (!GetVehicleAnim() || m_bBumpNoiseDone || bBodyPartJustCameOff)
		return;
	int32 animId = GetVehicleAnim()->animId; // not used
	float animTime = GetVehicleAnim()->currentTime; // not used
	if (GetVehicleAnim()->animId == ANIM_STD_JACKEDCAR_RHS && GetVehicleAnim()->currentTime > 0.6f) {
		m_bBumpNoiseDone = 1;
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_187, 3.0f);
	} else if (GetVehicleAnim()->animId == ANIM_STD_JACKEDCAR_LO_RHS && GetVehicleAnim()->currentTime > 1.2f) {
		m_bBumpNoiseDone = 1;
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_188, 3.0f);
	} else if (GetVehicleAnim()->animId == ANIM_STD_JACKEDCAR_LHS && GetVehicleAnim()->currentTime > 0.4f) {
		m_bBumpNoiseDone = 1;
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_188, 3.0f);
	} else if (GetVehicleAnim()->animId == ANIM_STD_JACKEDCAR_LO_LHS && GetVehicleAnim()->currentTime > 1.2f) {
		m_bBumpNoiseDone = 1;
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_188, 3.0f);
	} else if (GetVehicleAnim()->animId == ANIM_STD_QUICKJACKED && GetVehicleAnim()->currentTime > 1.6f) {
		m_bBumpNoiseDone = 1;
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_GOLF_CLUB_SWING, 3.0f);
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_STEP_START, 1.0f);
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_STEP_END, 1.0f);
		Say(SOUND_PED_DEFEND);
	}
}

void
CPed::BeingDraggedFromCar()
{
	static float mult = 5.0f;
	if (GetVehicleAnim()) {
		if (GetVehicleAnim()->animId == ANIM_STD_JACKEDCAR_LHS && bBodyPartJustCameOff &&
			GetVehicleAnim()->currentTime > 1.4f) {
			PedSetDraggedOutCarCB(GetVehicleAnim(), this);
			return;
		}
		if (GetVehicleAnim()->animId == ANIM_BIKE_HIT)
			LineUpPedWithCar(LINE_UP_TO_CAR_FALL);
		else if (GetVehicleAnim()->currentTime > 1.4f)
			LineUpPedWithCar(LINE_UP_TO_CAR_2);
		else {
			SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
			LineUpPedWithCar(LINE_UP_TO_CAR_START);
		}
		DoBumpNoiseWhenPassengerPulledOut();
		if (m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE) {
			CVehicle *veh = m_pMyVehicle;
			if (veh)
				veh->ProcessOpenDoor(m_vehDoor, ANIM_STD_NUM, mult * GetVehicleAnim()->currentTime);
		}
		return;
	}
	m_bBumpNoiseDone = 0;
	BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 1000.0f);
	if (m_pMyVehicle) {
		if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE || m_pMyVehicle->m_vehType == VEHICLE_TYPE_BICYCLE ||
			m_pMyVehicle->m_vehType == VEHICLE_TYPE_QUAD || m_pMyVehicle->m_vehType == VEHICLE_TYPE_JETSKI) {
			AssocGroupId group = m_pMyVehicle->GetAnimGroupId();
			SetVehicleAnim(AddAnimation(GetClump(), group, ANIM_BIKE_HIT));
		} else {
			CVehicleDoorInfo info(m_pMyVehicle, m_vehDoor);
			CPedVehicleAnim anim(this, m_pMyVehicle, info.m_door);
			anim.Add(VEHICLEACTION_JACKED);
			bool rightSide = !info.IsLeft();
			if (rightSide && bBodyPartJustCameOff)
				GetVehicleAnim()->flags |= 0x40;
		}
	}
	GetVehicleAnim()->SetFinishCallback(PedSetDraggedOutCarCB, this);
	if (m_pMyVehicle && m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE)
		LineUpPedWithCar(LINE_UP_TO_CAR_FALL);
	else
		LineUpPedWithCar(LINE_UP_TO_CAR_START);
}

void
CPed::SetEnterCar(CVehicle *car, uint32 unused, bool force)
{
	if (CCranes::IsThisCarBeingCarriedByAnyCrane(car)) {
		RestorePreviousState();
		RestorePreviousObjective();
		return;
	}
	CVehicleDoorInfo info(car, m_vehDoor);
	if ((IsPedInControl() || force) && m_fHealth > 0.0f && !(car->m_nGettingInFlags & info.m_flag) &&
		!(car->m_nGettingOutFlags & info.m_flag) && !car->bIsBeingCarJacked &&
		(info.m_flag == 0 || car->IsDoorReadyOrFullyOpen(info.m_door)) && (!GetVehicleAnim() || force)) {
		if (car->GetVehicleAppearance() != VEHICLE_APPEARANCE_BIKE) {
			if ((m_vehDoor == CAR_DOOR_LF && car->pDriver && car->pDriver->bDontDragMeOutCar) ||
				(m_vehDoor == CAR_DOOR_LR && car->GetPassenger(1) && car->GetPassenger(1)->bDontDragMeOutCar) ||
				(m_vehDoor == CAR_DOOR_RR && car->GetPassenger(2) && car->GetPassenger(2)->bDontDragMeOutCar)) {
				QuitEnteringCar();
				return;
			}
		}
		SetEnterCar_AllClear(car, m_vehDoor, info.m_flag, force);
	} else {
		SetMyVehicle(NULL);
		SetMoveState(PEDMOVE_STILL);
	}
}

void
CPed::SetEnterCar_AllClear(CVehicle *car, uint32 doorNode, uint32 doorFlag, bool force)
{
	float zDiff = 0.0f;
	car->m_nGettingInFlags |= doorFlag;
	bVehEnterDoorIsBlocked = false;
	if (GetPedState() != PED_SEEK_CAR && GetPedState() != PED_SEEK_IN_BOAT)
		SetStoredState();
	SetSeekTarget(car);
	m_vehDoor = doorNode;
	SetPedState(PED_ENTER_CAR);
	if (m_vehDoor == CAR_DOOR_RF && GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER &&
		car->m_vehType != VEHICLE_TYPE_BIKE && car->m_vehType != VEHICLE_TYPE_BICYCLE)
		car->bIsBeingCarJacked = true;
	SetMyVehicle((CVehicle *)GetSeekTarget());
	((CVehicle *)GetSeekTarget())->m_nNumGettingIn++;
	bUsesCollision = false;
	CVector doorOpenPos;
	doorOpenPos = GetPositionToOpenCarDoor(car, m_vehDoor, this);
	if (!m_pMyVehicle->bIsBus)
		zDiff = doorOpenPos.z - GetPosition().z; // no longer used
	if (zDiff < 0.0f)
		zDiff = 0.0f;
	m_vecOffsetSeek = doorOpenPos - GetPosition();
	m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 600;
	if (car->m_vehType == VEHICLE_TYPE_JETSKI) {
		if (force) {
			PedSetInCarCB(NULL, this);
			car->m_nGettingInFlags &= ~doorFlag;
			bVehExitWillBeInstant = true;
		} else {
			CVehicleDoorInfo info(car, m_vehDoor);
			CPedVehicleAnim anim(this, car, info.m_door);
			anim.Blend(VEHICLEACTION_ALIGN, 4.0f);
			GetVehicleAnim()->SetFinishCallback(PedAnimAlignCB, this);
			car->AutoPilot.m_nCruiseSpeed = 0;
		}
	} else if (car->m_vehType == VEHICLE_TYPE_BOAT) {
		PedSetInCarCB(NULL, this);
		if (car->pHandling->ModelFlags & HANDLING_SIT_IN_BOAT)
			SetVehicleAnim(BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT, 100.0f));
		else
			SetVehicleAnim(BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_BOAT_DRIVE, 100.0f));
		car->m_nGettingInFlags &= ~doorFlag;
		bVehExitWillBeInstant = true;
	} else if (car->GetVehicleAppearance() != VEHICLE_APPEARANCE_BIKE) { // so in the original
		PedAnimAlignCB(NULL, this);
		car->AutoPilot.m_nCruiseSpeed = 0;
	} else if (car->bIsBus) {
		PedAnimAlignCB(NULL, this);
	} else {
		CVehicleDoorInfo info(car, m_vehDoor);
		CPedVehicleAnim anim(this, car, info.m_door);
		anim.Blend(VEHICLEACTION_ALIGN, 4.0f);
		GetVehicleAnim()->SetFinishCallback(PedAnimAlignCB, this);
	}
}

void
CPed::EnterCar()
{
	CVehicle *veh = m_pMyVehicle;
	if (IsPlayer()) {
		bKnockedUpIntoAir = false;
		bKnockedOffBike = false;
	}
	if (m_pMyVehicle == NULL || m_pMyVehicle->GetStatus() == STATUS_WRECKED || m_fHealth <= 1.0f) {
		QuitEnteringCar();
		SetDie();
		return;
	}
	CVector posForDoor;
	posForDoor = GetPositionToOpenCarDoor(veh, m_vehDoor, this);
	//! GUESS: inferred from SetEnterCar_AllClear; the clamped height is no longer used
	float zDiff = posForDoor.z - GetPosition().z;
	if (zDiff < 0.0f)
		zDiff = 0.0f;
	if (veh->CanPedOpenLocks(this) && m_vehDoor && GetVehicleAnim()) {
		veh->ProcessOpenDoor(m_vehDoor, GetVehicleAnim()->animId, GetVehicleAnim()->currentTime);
	}
	bIsInTheAir = false;
	CAnimBlendAssociation *anim = GetVehicleAnim(); // not used
	LineUpPedWithCar(LINE_UP_TO_CAR_START);
	if (veh->GetVehicleType() == VEHICLE_TYPE_BIKE || veh->GetVehicleType() == VEHICLE_TYPE_BICYCLE) {
		CBike *bike = (CBike *)veh;
		if (bike->GetStatus() == STATUS_ABANDONED && !bike->bIsBeingPickedUp && GetVehicleAnim()) {
			if ((GetVehicleAnim()->GetAnimId() == ANIM_STD_BIKE_PICKUP_LHS ||
					GetVehicleAnim()->GetAnimId() == ANIM_STD_BIKE_PICKUP_RHS) &&
				GetVehicleAnim()->currentTime > 0.4667f)
				bike->bIsBeingPickedUp = true;
			else if ((GetVehicleAnim()->GetAnimId() == ANIM_STD_BIKE_PULLUP_LHS ||
						 GetVehicleAnim()->GetAnimId() == ANIM_STD_BIKE_PULLUP_RHS) &&
				GetVehicleAnim()->currentTime > 0.4667f)
				bike->bIsBeingPickedUp = true;
		} else if (GetPedState() == PED_CARJACK && GetVehicleAnim()) {
			if (GetVehicleAnim()->currentTime > 0.4f) {
				float lastTime = GetVehicleAnim()->currentTime;
				lastTime -= GetVehicleAnim()->timeStep;
				if (lastTime <= 0.4f) {
					if (GetVehicleAnim()->GetAnimId() == ANIM_BIKE_KICK)
						DMAudio.PlayOneShot(m_audioEntityId, SOUND_188, 3.0f);
					else if (GetVehicleAnim()->GetAnimId() == ANIM_STD_BIKE_ELBOW_LHS ||
						GetVehicleAnim()->GetAnimId() == ANIM_STD_BIKE_ELBOW_RHS)
						DMAudio.PlayOneShot(m_audioEntityId, SOUND_187, 3.0f);
				}
			}
		}
	}
}

void
CPed::QuitEnteringCar()
{
	CVehicle *veh = m_pMyVehicle;
	if (GetVehicleAnim())
		GetVehicleAnim()->blendDelta = -1000.0f;
	RestartNonPartialAnims();
	if (!GetAnimAssociation(GetClump(), ANIM_STD_IDLE))
		BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 100.0f);
	if (veh) {
		if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER || GetPedState() == PED_CARJACK)
			veh->bIsBeingCarJacked = false;
		if (veh->m_nNumGettingIn != 0)
			veh->m_nNumGettingIn--;
		if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER || GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER)
			if (veh->GetModelIndex() != MI_AMBULAN)
				RestorePreviousObjective();
		if (veh->m_vehType == VEHICLE_TYPE_BIKE || veh->m_vehType == VEHICLE_TYPE_BICYCLE ||
			veh->m_vehType == VEHICLE_TYPE_JETSKI) {
			CVehicleDoorInfo info(veh, m_vehDoor);
			veh->m_nGettingInFlags &= ~info.m_flag;
			((CBike *)veh)->bIsBeingPickedUp = false;
		} else {
			CVehicleDoorInfo info(veh, m_vehDoor);
			veh->m_nGettingInFlags &= ~info.m_flag;
		}
	}
	SetUsesCollision(true);
	if (GetPedState() != PED_DEAD && GetPedState() != PED_DIE) {
		SetPedState(PED_UNK_69);
		SetMyVehicle(NULL);
		SetIdle();
	} else if (GetVehicleAnim()) {
		GetVehicleAnim()->blendDelta = -4.0f;
		GetVehicleAnim()->flags |= ASSOC_DELETEFADEDOUT;
		GetVehicleAnim()->flags &= ~ASSOC_RUNNING;
	}
	SetVehicleAnim(NULL);
	if (veh && veh->VehicleCreatedBy == RANDOM_VEHICLE && veh->GetAutoPilot()->m_nCruiseSpeed == 0)
		veh->GetAutoPilot()->m_nCruiseSpeed = 17;
}

void
CPed::SetExitBoat(CVehicle *boat)
{
	SetPedState(PED_IDLE);
	CVector newPos = GetPosition();
	BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 100.0f);
	RemoveInCarAnims(false);
	if (boat->IsUpsideDown()) {
		newPos = CModelInfo::ms_modelInfoPtrs[boat->GetModelIndex()]->GetColModel()->boundingBox.min;
		newPos.x = 0.0f;
		newPos.y = 0.0f;
		newPos = boat->GetMatrix() * newPos;
		newPos.z += 1.0f;
		m_vehDoor = CAR_DOOR_RF;
		PedSetOutCarCB(NULL, this);
		SetIsStanding(true);
		m_pCurSurface = boat;
		m_pCurSurface->RegisterReference((CEntity **)&m_pCurSurface);
		m_pCurrentPhysSurface = boat;
	} else {
		if (boat->GetModelIndex() == MI_SKIMMER) {
			if (!boat->bIsInWater) {
				m_vehDoor = CAR_DOOR_RF;
				PedSetOutCarCB(NULL, this);
				SetIsStanding(true);
				SetMoveState(PEDMOVE_STILL);
				bTryingToReachDryLand = true;
				newPos = boat->GetPosition() +
					CModelInfo::ms_modelInfoPtrs[boat->GetModelIndex()]->GetColModel()->boundingBox.max.x * 0.6f *
						boat->GetRight() +
					(CModelInfo::ms_modelInfoPtrs[boat->GetModelIndex()]->GetColModel()->boundingBox.min.z + 1.04f) *
						boat->GetUp();
				SetPosition(newPos);
				if (m_pMyVehicle) {
					PositionPedOutOfCollision();
				} else {
					SetMyVehicle(boat);
					PositionPedOutOfCollision();
					SetMyVehicle(NULL);
				}
				return;
			}
			newPos.z += 2.0f;
		}
		m_vehDoor = CAR_DOOR_RF;
		PedSetOutCarCB(NULL, this);
		SetIsStanding(true);
		m_pCurSurface = boat;
		m_pCurSurface->RegisterReference((CEntity **)&m_pCurSurface);
		m_pCurrentPhysSurface = boat;
		CColPoint foundCol;
		CEntity *foundEnt = NULL;
		newPos.z += 1.0f;
		if (CWorld::ProcessVerticalLine(
				newPos, newPos.z - 2.4f, foundCol, foundEnt, false, true, false, false, false, false, NULL))
			newPos.z = foundCol.GetPoint().z + 1.04f;
	}
	SetPosition(newPos);
	SetMoveState(PEDMOVE_STILL);
	SetMoveSpeed(boat->m_vecMoveSpeed);
}

void
CPed::SetExitCar(CVehicle *veh, uint32 wantedDoorNode)
{
	CVector exitPos;
	uint32 optedDoorNode = wantedDoorNode;
	bool canJumpOut = false;
	bool isPlayer = IsPlayer();
	bool teleportNeeded = false;
	bool noDriver = false;
	if (!isPlayer && CharCreatedBy == MISSION_CHAR)
		noDriver = veh->pDriver == NULL;
	if (!veh->CanPedExitCar(noDriver)) {
		if (IsPlayer())
			canJumpOut = veh->CanPedJumpOutCar();
		if (!canJumpOut) {
			if (veh->pDriver) {
				if (!veh->pDriver->IsPlayer() && veh->GetAutoPilot()->m_nCarMission != MISSION_HELI_OUTOFCONTROL) {
					veh->GetAutoPilot()->m_nCruiseSpeed = 0;
					veh->GetAutoPilot()->m_nCarMission = MISSION_NONE;
				} else if (veh->pDriver != this) {
					m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 5000;
					if (bFrightenedInJackedCar)
						bHeldHostageInCar = true;
				}
			}
			return;
		}
	}
	if (m_nPedState == PED_EXIT_CAR || m_nPedState == PED_DRAG_FROM_CAR)
		return;
	SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
	m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
	CPed *pedOnSideSeat = NULL;
	if (wantedDoorNode == 0) {
		optedDoorNode = CAR_DOOR_LF;
		if (veh->IsBikeType()) {
			if (canJumpOut) {
				optedDoorNode = CAR_BOOT;
				if (veh->GetPassenger(0) == this)
					optedDoorNode = CAR_BUMP_REAR;
			} else {
				optedDoorNode = CAR_DOOR_LF;
				if (veh->GetPassenger(0) == this)
					optedDoorNode = CAR_DOOR_LR;
			}
		} else if (veh->bIsBus) {
			optedDoorNode = CAR_DOOR_LF;
		} else if (veh->pDriver == this) {
			optedDoorNode = CAR_DOOR_LF;
		} else if (veh->GetPassenger(0) == this) {
			optedDoorNode = CAR_DOOR_RF;
		} else if (veh->GetPassenger(1) == this) {
			optedDoorNode = CAR_DOOR_LR;
		} else if (veh->GetPassenger(2) == this) {
			optedDoorNode = CAR_DOOR_RR;
		} else {
			for (int i = 3; i < veh->m_nNumMaxPassengers; i++) {
				if (veh->GetPassenger(i) == this) {
					if (i & 1)
						optedDoorNode = CAR_DOOR_RR;
					else
						optedDoorNode = CAR_DOOR_LR;
					break;
				}
			}
		}
	}
	CVehicleDoorInfo info(veh, optedDoorNode);
	bool someoneEntersFromOurExitDoor, someoneExitsFromOurExitDoor;
	if (veh->m_nGettingInFlags & info.m_flag)
		someoneEntersFromOurExitDoor = true;
	else
		someoneEntersFromOurExitDoor = false;
	if (veh->m_nGettingOutFlags & info.m_flag)
		someoneExitsFromOurExitDoor = true;
	else
		someoneExitsFromOurExitDoor = false;
	if (someoneEntersFromOurExitDoor && m_objective == OBJECTIVE_LEAVE_CAR) {
		RestorePreviousObjective();
		return;
	}
	if (someoneExitsFromOurExitDoor && !(m_nPedType == PEDTYPE_COP && veh->bIsBus))
		return;
	bool thereIsRoom;
	if (canJumpOut) {
		exitPos = GetPosition();
		if (veh->m_vehType == VEHICLE_TYPE_HELI)
			thereIsRoom = veh->IsRoomForPedToLeaveCar(optedDoorNode, NULL);
		else
			thereIsRoom = true;
	} else {
		exitPos = GetPositionToOpenCarDoor(veh, optedDoorNode, this);
		thereIsRoom = veh->IsRoomForPedToLeaveCar(optedDoorNode, NULL);
	}
	if (!thereIsRoom) {
		uint32 firstOptedDoor = optedDoorNode;
		bool trySideSeat = false;
		if (veh->m_vehType != VEHICLE_TYPE_HELI || !IsPlayer()) {
			if (veh->IsBikeType()) {
				switch (optedDoorNode) {
				case CAR_DOOR_RF: optedDoorNode = CAR_DOOR_LF; break;
				case CAR_DOOR_LR: optedDoorNode = CAR_DOOR_RR; break;
				case CAR_DOOR_LF: optedDoorNode = CAR_DOOR_RF; break;
				case CAR_DOOR_RR: optedDoorNode = CAR_DOOR_LR; break;
				default: break;
				}
			} else {
				switch (optedDoorNode) {
				case CAR_DOOR_LF:
					if (veh->GetPassenger(0) == NULL && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RF) &&
						!(veh->m_nGettingOutFlags & CAR_DOOR_FLAG_RF))
						optedDoorNode = CAR_DOOR_RF;
					else {
						pedOnSideSeat = veh->GetPassenger(0);
						trySideSeat = true;
					}
					break;
				case CAR_DOOR_LR:
					if (veh->GetPassenger(2) == NULL && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RR) &&
						!(veh->m_nGettingOutFlags & CAR_DOOR_FLAG_RR))
						optedDoorNode = CAR_DOOR_RR;
					else {
						pedOnSideSeat = veh->GetPassenger(2);
						trySideSeat = true;
					}
					break;
				case CAR_DOOR_RF:
					if (veh->pDriver == NULL && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_LF) &&
						!(veh->m_nGettingOutFlags & CAR_DOOR_FLAG_LF))
						optedDoorNode = CAR_DOOR_LF;
					else {
						pedOnSideSeat = veh->pDriver;
						trySideSeat = true;
					}
					break;
				case CAR_DOOR_RR:
					if (veh->GetPassenger(1) == NULL && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_LR) &&
						!(veh->m_nGettingOutFlags & CAR_DOOR_FLAG_LR))
						optedDoorNode = CAR_DOOR_LR;
					else {
						pedOnSideSeat = veh->GetPassenger(1);
						trySideSeat = true;
					}
					break;
				default: break;
				}
			}
			if (trySideSeat) {
				if (pedOnSideSeat && !IsPlayer() && CharCreatedBy != MISSION_CHAR)
					return;
				switch (optedDoorNode) {
				case CAR_DOOR_LF: optedDoorNode = CAR_DOOR_RF; break;
				case CAR_DOOR_LR: optedDoorNode = CAR_DOOR_RR; break;
				case CAR_DOOR_RF: optedDoorNode = CAR_DOOR_LF; break;
				case CAR_DOOR_RR: optedDoorNode = CAR_DOOR_LR; break;
				default: break;
				}
			}
			exitPos = GetPositionToOpenCarDoor(veh, optedDoorNode, this);
			thereIsRoom = veh->IsRoomForPedToLeaveCar(optedDoorNode, NULL);
		}
		if (!thereIsRoom) {
			if (!IsPlayer() && CharCreatedBy != MISSION_CHAR)
				return;
			optedDoorNode = firstOptedDoor; // needed for PositionPedOutOfCollision()
			m_vehDoor = optedDoorNode;
			PositionPedOutOfCollision();
			teleportNeeded = true;
		}
	}
	if (!someoneExitsFromOurExitDoor && (optedDoorNode == CAR_DOOR_LF || optedDoorNode == CAR_DOOR_RF) && !IsPlayer() &&
		m_nPedType != PEDTYPE_COP) {
		int playerState = FindPlayerPed()->GetPedState();
		if (playerState == PED_EXIT_CAR)
			return;
		if (playerState == PED_IDLE) {
			CVector doorPos = GetPositionToOpenCarDoor(veh, optedDoorNode);
			CVector dist = FindPlayerPed()->GetPosition() - doorPos;
			if (dist.MagnitudeSqr() < sq(0.6f))
				return;
		}
	}
	uint16 exitDoor = optedDoorNode;
	if (!teleportNeeded && veh->IsOnItsSide()) {
		m_vehDoor = exitDoor;
		PositionPedOutOfCollision();
		teleportNeeded = true;
	}
	if (GetPedState() == PED_FLEE_POS) {
		SetLastPedState(PED_FLEE_POS);
		SetPrevMoveState(PEDMOVE_RUN);
		SetMoveState(PEDMOVE_SPRINT);
	} else {
		SetLastPedState(PED_IDLE);
		SetPrevMoveState(PEDMOVE_STILL);
		SetMoveState(PEDMOVE_STILL);
	}
	bUsesCollision = false;
	SetSeekTarget(veh);
	m_vehDoor = exitDoor;
	SetPedState(PED_EXIT_CAR);
	CVehicleDoorInfo exitInfo(veh, m_vehDoor);
	CPedVehicleAnim anim(this, veh, exitInfo.m_door);
	if (GetVehicleAnim() && GetVehicleAnim()->flags & ASSOC_PARTIAL)
		GetVehicleAnim()->blendDelta = -1000.0f;
	RemoveVehicleAimAnims();
	RemoveInCarAnims(false);
	SetMoveState(PEDMOVE_NONE);
	BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 100.0f);
	veh->AutoPilot.m_nCruiseSpeed = 0;
	if (teleportNeeded) {
		PedSetOutCarCB(NULL, this);
	} else if (veh->GetUp().z <= -0.8f && veh->m_vehType != VEHICLE_TYPE_BIKE &&
		veh->m_vehType != VEHICLE_TYPE_BICYCLE && veh->m_vehType != VEHICLE_TYPE_JETSKI) {
		anim.Add(VEHICLEACTION_CRAWL_OUT);
		GetVehicleAnim()->SetFinishCallback(PedSetOutCarCB, this);
		HoldPosition();
	} else {
		if (veh->UsesJumpInAnims() && !canJumpOut)
			anim.Add(VEHICLEACTION_JUMP_OUT);
		else
			anim.Add(VEHICLEACTION_GET_OUT);
		if (!canJumpOut && !bBusJacked)
			veh->m_nGettingOutFlags |= exitInfo.m_flag;
		if (!canJumpOut || veh->m_vehType == VEHICLE_TYPE_HELI || veh->m_vehType == VEHICLE_TYPE_PLANE)
			GetVehicleAnim()->SetFinishCallback(PedAnimStepOutCarCB, this);
		else {
			GetVehicleAnim()->SetFinishCallback(RestoreHeadingRateCB, this);
			m_headingRate = 0.0f;
		}
		HoldPosition();
	}
	bChangedSeat = false;
	if (veh->bIsBus)
		bRenderPedInCar = true;
	SetRadioStation();
	if (this == veh->pDriver) {
		if (IsPlayer())
			veh->SetStatus(STATUS_PLAYER_DISABLED);
		else
			veh->SetStatus(STATUS_ABANDONED);
	}
}

void
CPed::ExitCar()
{
	CVehicle *veh = m_pMyVehicle;
	if (bAimsFromVehicle) {
		bAimsFromVehicle = false;
		return;
	}
	if (!GetVehicleAnim())
		return;
	AnimationId exitAnim = (AnimationId)GetVehicleAnim()->animId;
	float animTime = GetVehicleAnim()->currentTime;
	if (exitAnim == ANIM_BIKE_GETOFF_BACK) {
		float knockOffTime = 0.35f;
		if (m_pMyVehicle->GetModelIndex() == MI_FAGGIO || m_pMyVehicle->GetModelIndex() == MI_FREEWAY ||
			m_pMyVehicle->GetModelIndex() == MI_ANGEL)
			knockOffTime = 0.55f;
		if (animTime > knockOffTime && m_pMyVehicle && m_pMyVehicle->IsBikeType())
			((CBike *)m_pMyVehicle)->KnockOffRider(WEAPONTYPE_UNARMED, 0, this, false);
		else
			LineUpPedWithCar(LINE_UP_TO_CAR_FALL);
	} else if (exitAnim == ANIM_STD_ROLLOUT_LHS || exitAnim == ANIM_STD_ROLLOUT_RHS) {
		if (animTime > 0.07f && m_pMyVehicle &&
			(m_pMyVehicle->IsHovercraft() || m_pMyVehicle->m_vehType == VEHICLE_TYPE_CAR || m_pMyVehicle->bIsBus)) {
			if (exitAnim == ANIM_STD_ROLLOUT_LHS)
				((CAutomobile *)m_pMyVehicle)->KnockPedOutCar(WEAPONTYPE_UNIDENTIFIED, CAR_DOOR_LF, this);
			else
				((CAutomobile *)m_pMyVehicle)->KnockPedOutCar(WEAPONTYPE_UNIDENTIFIED, CAR_DOOR_RF, this);
		} else
			LineUpPedWithCar(LINE_UP_TO_CAR_FALL);
	} else {
		veh->ProcessOpenDoor(m_vehDoor, GetVehicleAnim()->animId, GetVehicleAnim()->currentTime);
		if (GetSeekTarget()) {
			if (veh->GetUp().z <= -0.8f || exitAnim == ANIM_STD_CAR_CLOSE_RHS || exitAnim == ANIM_STD_CAR_CLOSE_LHS ||
				animTime > 0.3f || m_pMyVehicle->GetModelIndex() == MI_DODO)
				LineUpPedWithCar(LINE_UP_TO_CAR_END);
			else
				LineUpPedWithCar(LINE_UP_TO_CAR_START);
		}
		if (m_nPedState == PED_EXIT_CAR) {
			CPed *foundPed = NULL;
			for (int i = 0; i < m_numNearPeds; i++) {
				CVector2D dist;
				dist = CVector2D(m_nearPeds[i]->GetPosition() - GetPosition());
				if (dist.MagnitudeSqr() < sq(0.2f)) {
					foundPed = m_nearPeds[i];
					break;
				}
			}
			if (foundPed &&
				(!foundPed->IsPlayer() || m_nPedType == PEDTYPE_COP || GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT ||
					GetObjective() == OBJECTIVE_KILL_CHAR_ANY_MEANS))
				if (animTime > 0.4f && foundPed->IsPedInControl())
					foundPed->SetFall(1000, ANIM_STD_HIGHIMPACT_FRONT, 1);
		}
	}
}

CVector
CPed::GetPositionToOpenCarDoor(CVehicle *veh, uint32 component, CPed *ped)
{
	CVector doorPos;
	CVector vehDoorOffset;
	CVector result;
	CVector vehPos;
	CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
	if (veh->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE || veh->m_vehType == VEHICLE_TYPE_JETSKI) {
		CBike *bike = (CBike *)veh;
		if (component == CAR_WINDSCREEN) {
			vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_BIKE_HARLEY, ANIM_BIKE_KICK);
			doorPos = vehModel->GetFrontSeatPosn();
			if (ped)
				ped->AdjustFrontSeatPosition(doorPos);
			result = doorPos + vehDoorOffset;
			result = bike->GetMatrix() * result;
		} else {
			vehDoorOffset = *PedAnimInfo->GetOffset(veh->GetAnimGroupId(), veh->GetJumpOnAnim(true));
			doorPos = vehModel->GetFrontSeatPosn();
			if (ped)
				ped->AdjustFrontSeatPosition(doorPos);
			if (component == CAR_DOOR_LR || component == CAR_DOOR_RR)
				doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			if (component == CAR_DOOR_LF || component == CAR_DOOR_LR)
				vehDoorOffset.x = -vehDoorOffset.x;
			bike->GetCorrectedWorldDoorPosition(result, vehDoorOffset, doorPos);
		}
	} else {
		float seatOffset;
		if (veh->bIsVan && (component == CAR_DOOR_LR || component == CAR_DOOR_RR)) {
			seatOffset = 0.0f;
			vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_VAN, ANIM_STD_VAN_GET_IN_REAR_LHS);
		} else {
			seatOffset = veh->pHandling->fSeatOffsetDistance;
			if (veh->bLowVehicle)
				vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS);
			else if (veh->UsesJumpInAnims())
				vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_JUMP_IN_LHS);
			else
				vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
		}
		switch (component) {
		case CAR_DOOR_LF:
			doorPos = vehModel->GetFrontSeatPosn();
			doorPos.x = -(doorPos.x + seatOffset);
			break;
		case CAR_DOOR_RF:
			doorPos = vehModel->GetFrontSeatPosn();
			doorPos.x += seatOffset;
			vehDoorOffset.x = -vehDoorOffset.x;
			break;
		case CAR_DOOR_LR:
			doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			doorPos.x = -(doorPos.x + seatOffset);
			break;
		case CAR_DOOR_RR:
			doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			doorPos.x += seatOffset;
			vehDoorOffset.x = -vehDoorOffset.x;
			break;
		default:
			doorPos = vehModel->GetFrontSeatPosn();
			vehDoorOffset = CVector(0.0f, 0.0f, 0.0f);
			break;
		}
		result = doorPos - vehDoorOffset;
		result = Multiply3x3(veh->GetMatrix(), result);
		vehPos = veh->GetPosition();
		result += vehPos;
		doorPos = Multiply3x3(veh->GetMatrix(), doorPos); // not used
		vehPos = veh->GetPosition();
		doorPos += vehPos;
	}
	return result;
}

// the nearest front door of a vehicle of another player (new in VCS, name ours)
int32
CPed::GetNearestDoor(CNetVehicle *veh, CVector *doorPos)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
	if (mi->m_pHandling->ModelFlags & HANDLING_IS_BIKE) {
		*doorPos = veh->GetPosition();
		return CAR_DOOR_LF;
	}
	cNetVehicleStates *states = (cNetVehicleStates *)veh->GetStates();
	CVector vehPos = ((cNetVehicleState *)states->Get())->m_matrix.GetPosition();
	CVector seat, pos;
	CVector offset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
	offset.x = -offset.x;
	seat = mi->GetFrontSeatPosn();
	seat.x = -seat.x;
	pos = seat + offset;
	pos = Multiply3x3(((cNetVehicleState *)states->Get())->m_matrix, pos);
	pos += vehPos;
	CVector lfPos = pos;
	seat = mi->GetFrontSeatPosn();
	offset.x = -offset.x;
	pos = seat + offset;
	pos = Multiply3x3(((cNetVehicleState *)states->Get())->m_matrix, pos);
	pos += vehPos;
	CVector rfPos = pos;
	if (doorPos)
		*doorPos = pos;
	if ((rfPos - GetPosition()).Magnitude2D() > (lfPos - GetPosition()).Magnitude2D())
		return CAR_DOOR_LF;
	return CAR_DOOR_RF;
}

// room to open the left front door of the vehicle of another player and to pull out the driver (new in VCS, name ours)
bool
CPed::IsRoomToEnterNetVehicle(CNetVehicle *veh, CVector *doorPos)
{
	CMatrix matrix;
	CVector seatPos, offset;
	if (veh->GetVehicleType() == VEHICLE_TYPE_BIKE) {
		CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
		cNetVehicleStates *states = (cNetVehicleStates *)veh->GetStates();
		CVector pos = mi->GetFrontSeatPosn();
		pos.x = -pos.x;
		seatPos = ((cNetVehicleState *)states->Get())->m_matrix * pos;
		offset = pos - *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
		offset += *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_BIKE_FALLOFF);
		matrix = ((cNetVehicleState *)states->Get())->m_matrix;
	} else if (veh->GetVehicleType() == VEHICLE_TYPE_BOAT) {
		CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
		cNetVehicleStates *states = (cNetVehicleStates *)veh->GetStates();
		CVector pos = mi->GetFrontSeatPosn();
		pos.x = -pos.x;
		seatPos = ((cNetVehicleState *)states->Get())->m_matrix * pos;
		offset = pos - *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
		offset += *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LHS);
		matrix = ((cNetVehicleState *)states->Get())->m_matrix;
	} else if (veh->GetVehicleType() == VEHICLE_TYPE_HELI) {
		CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
		cNetVehicleStates *states = (cNetVehicleStates *)veh->GetStates();
		CVector pos = mi->GetFrontSeatPosn();
		pos.x = -pos.x;
		seatPos = ((cNetVehicleState *)states->Get())->m_matrix * pos;
		offset = pos - *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
		offset += *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LHS);
		matrix = ((cNetVehicleState *)states->Get())->m_matrix;
	} else if (veh->GetVehicleType() == VEHICLE_TYPE_QUAD) {
		CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
		cNetVehicleStates *states = (cNetVehicleStates *)veh->GetStates();
		CVector pos = mi->GetFrontSeatPosn();
		pos.x = -pos.x;
		seatPos = ((cNetVehicleState *)states->Get())->m_matrix * pos;
		offset = pos - *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
		offset += *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_BIKE_FALLOFF);
		matrix = ((cNetVehicleState *)states->Get())->m_matrix;
	} else {
		CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
		cNetVehicleStates *states = (cNetVehicleStates *)veh->GetStates();
		CVector pos = mi->GetFrontSeatPosn();
		pos.x = -pos.x;
		seatPos = ((cNetVehicleState *)states->Get())->m_matrix * pos;
		offset = pos - *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
		bool not3 = ((uint8 *)states->Get())[0x382] != 3; // meaning unknown
		if (not3)
			offset += *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_QUICKJACKED);
		else {
			offset += *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LHS);
			offset.x -= 2.0f;
			offset.y += 0.2f;
		}
		matrix = ((cNetVehicleState *)states->Get())->m_matrix;
	}
	CVector pos = Multiply3x3(matrix, offset);
	pos.x += matrix.px;
	pos.y += matrix.py;
	pos.z += matrix.pz;
	CVector dir = pos - seatPos;
	pos.z += 0.5f;
	if (((CVehicle *)veh)->bLowVehicle)
		pos.z += 0.3f;
	float length = dir.Magnitude();
	CVector target = seatPos + (length + 0.6f) / length * dir;
	if (CWorld::GetIsLineOfSightClear(seatPos, target, true, false, false, true, false, false) == false)
		return false;
	if (CWorld::TestSphereAgainstWorld(pos, 0.6f, this, true, true, false, true, false, false))
		return false;
	return true;
}

void
CPed::GetNearestDoor(CVehicle *veh, CVector &posToOpen)
{
	CVector lfPos, rfPos;
	CVector2D lfDist, rfDist;
	CVector *enterOffset = NULL;
	if (veh->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE || veh->m_vehType == VEHICLE_TYPE_JETSKI) {
		if (GetObjective() != OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
			if (Abs(veh->GetRight().z) < 0.1f || veh->m_vehType == VEHICLE_TYPE_BICYCLE) {
				lfPos = GetPosition() - veh->GetPosition();
				float angleDiff = Atan2(-lfPos.x, lfPos.y);
				angleDiff -= Atan2(-veh->GetForward().x, veh->GetForward().y);
				if (angleDiff > PI)
					angleDiff -= TWOPI;
				else if (angleDiff < -PI)
					angleDiff += TWOPI;
				if (Abs(angleDiff) < DEGTORAD(30.0f) &&
					((IsPlayer() && ((CPlayerPed *)this)->m_fMoveSpeed > 1.5f && !m_vehDoor) ||
						(!IsPlayer() && m_nPedType != PEDTYPE_COP && GetMoveState() == PEDMOVE_RUN &&
							m_pedStats->m_temper > 65 && !m_vehDoor) ||
						m_vehDoor == CAR_WINDSCREEN)) {
					m_vehDoor = CAR_WINDSCREEN;
					posToOpen = GetPositionToOpenCarDoor(veh, CAR_WINDSCREEN, this);
					return;
				}
			}
		}
	} else if (m_vehDoor == CAR_DOOR_LF && veh->pDriver && !veh->bLowVehicle && !veh->bIsBus)
		enterOffset = PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_QUICKJACKED);
	lfPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_LF, this);
	rfPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_RF, this);
	lfDist.x = lfPos.x - GetPosition().x;
	lfDist.y = lfPos.y - GetPosition().y;
	rfDist.x = rfPos.x - GetPosition().x;
	rfDist.y = rfPos.y - GetPosition().y;
	if (lfDist.MagnitudeSqr() < rfDist.MagnitudeSqr()) {
		if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, enterOffset)) {
			m_vehDoor = CAR_DOOR_LF;
			posToOpen = lfPos;
		} else if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_RF, enterOffset)) {
			m_vehDoor = CAR_DOOR_RF;
			posToOpen = rfPos;
		}
	} else {
		if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_RF, enterOffset)) {
			if ((veh->GetPassenger(0) && veh->m_vehType != VEHICLE_TYPE_BIKE &&
					veh->m_vehType != VEHICLE_TYPE_BICYCLE && veh->m_vehType != VEHICLE_TYPE_JETSKI &&
					(veh->GetPassenger(0)->m_leader == this || veh->GetPassenger(0)->bDontDragMeOutCar ||
						(veh->VehicleCreatedBy == MISSION_VEHICLE &&
							GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER)) &&
					veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, enterOffset)) ||
				((veh->m_nGettingInFlags & CAR_DOOR_FLAG_RF) &&
					veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, enterOffset))) {
				m_vehDoor = CAR_DOOR_LF;
				posToOpen = lfPos;
			} else {
				m_vehDoor = CAR_DOOR_RF;
				posToOpen = rfPos;
			}
		} else if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, enterOffset)) {
			m_vehDoor = CAR_DOOR_LF;
			posToOpen = lfPos;
		}
	}
}

bool
CPed::GetNearestPassengerDoor(CVehicle *veh, CVector &posToOpen)
{
	CVector rfPos, lrPos, rrPos;
	CVector2D rfPosDist, lrPosDist, rrPosDist, nextToCompare;
	bool canEnter = false;
	CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
	switch (veh->GetModelIndex()) {
	case MI_BUS:
		m_vehDoor = CAR_DOOR_RF;
		posToOpen = GetPositionToOpenCarDoor(veh, CAR_DOOR_RF, this);
		return true;
	case MI_FIRETRUCK:
		if (bOnlySitsInRear)
			return false;
		if (veh->GetPassenger(0))
			return false;
		if (veh->m_nGettingInFlags & CAR_DOOR_FLAG_RF)
			return false;
		if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_RF, NULL)) {
			m_vehDoor = CAR_DOOR_RF;
			posToOpen = GetPositionToOpenCarDoor(veh, CAR_DOOR_RF, this);
			return true;
		}
		return false;
	case MI_RHINO:
	default: break;
	}
	rfPosDist = CVector2D(999.0f, 999.0f);
	lrPosDist = CVector2D(999.0f, 999.0f);
	rrPosDist = CVector2D(999.0f, 999.0f);
	if (veh->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE) {
		if (!veh->GetPassenger(0) && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_LR) &&
			veh->IsRoomForPedToLeaveCar(CAR_DOOR_LR, NULL)) {
			lrPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_LR, this);
			lrPosDist.x = lrPos.x - GetPosition().x;
			lrPosDist.y = lrPos.y - GetPosition().y;
			canEnter = true;
		}
		if (!veh->GetPassenger(0) && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RR) &&
			veh->IsRoomForPedToLeaveCar(CAR_DOOR_RR, NULL)) {
			rrPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_RR, this);
			rrPosDist.x = rrPos.x - GetPosition().x;
			rrPosDist.y = rrPos.y - GetPosition().y;
			canEnter = true;
		}
	} else if (!bOnlySitsInRear && !veh->GetPassenger(0) && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RF) &&
		veh->IsRoomForPedToLeaveCar(CAR_DOOR_RF, NULL) && !(veh->pHandling->ModelFlags & HANDLING_MIDDLE_SEAT)) {
		rfPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_RF, this);
		rfPosDist.x = rfPos.x - GetPosition().x;
		rfPosDist.y = rfPos.y - GetPosition().y;
		canEnter = true;
	}
	if (!bOnlySitsInFront && vehModel->m_numDoors == 4) {
		if (!veh->GetPassenger(1) && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_LR) &&
			veh->IsRoomForPedToLeaveCar(CAR_DOOR_LR, NULL)) {
			lrPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_LR, this);
			lrPosDist.x = lrPos.x - GetPosition().x;
			lrPosDist.y = lrPos.y - GetPosition().y;
			canEnter = true;
		}
		if (!veh->GetPassenger(2) && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RR) &&
			veh->IsRoomForPedToLeaveCar(CAR_DOOR_RR, NULL)) {
			rrPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_RR, this);
			rrPosDist.x = rrPos.x - GetPosition().x;
			rrPosDist.y = rrPos.y - GetPosition().y;
			canEnter = true;
		}
		if (!canEnter)
			veh->ShufflePassengersToMakeSpace();
	}
	nextToCompare = rfPosDist;
	posToOpen = rfPos;
	m_vehDoor = CAR_DOOR_RF;
	if (lrPosDist.MagnitudeSqr() < nextToCompare.MagnitudeSqr()) {
		m_vehDoor = CAR_DOOR_LR;
		nextToCompare = lrPosDist;
		posToOpen = lrPos;
	}
	if (rrPosDist.MagnitudeSqr() < nextToCompare.MagnitudeSqr()) {
		m_vehDoor = CAR_DOOR_RR;
		nextToCompare = rrPosDist;
		posToOpen = rrPos;
	}
	return canEnter;
}

void
CPed::GoToNearestDoor(CVehicle *veh)
{
	CVector posToOpen = veh->GetPosition();
	GetNearestDoor(veh, posToOpen);
	SetSeek(posToOpen, 0.5f);
	SetMoveState(PEDMOVE_RUN);
}

void
SetPedAnimInfo(CPedAnimInfo *info)
{
	PedAnimInfo = info;
} // 0x305FF8, image +0x64

void
CPed::PedSetQuickDraggedOutCarPositionCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CMatrix pedMat(ped->GetMatrix());
	CVector finalPos;
	CVector draggedOutOffset;
	ped->SetUsesCollision(true);
	ped->RestartNonPartialAnims();
	draggedOutOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_QUICKJACKED);
	if (ped->GetVehDoor() == CAR_DOOR_RF || ped->GetVehDoor() == CAR_DOOR_RR)
		draggedOutOffset.x = -draggedOutOffset.x;
	finalPos = Multiply3x3(pedMat, draggedOutOffset);
	finalPos += ped->GetPosition();
	CVehicle *veh = ped->m_carInObjective;
	CPedPlacement::FindZCoorForPed(&finalPos, false);
	ped->SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
	ped->SetPosition(finalPos);
	if (veh) {
		ped->m_fRotationDest = veh->GetForward().Heading() - HALFPI;
		ped->m_fRotationCur = ped->m_fRotationDest;
		ped->CalculateNewOrientation();
	}
	if (veh &&
		!veh->IsRoomForPedToLeaveCar(ped->GetVehDoor(), PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_QUICKJACKED)))
		ped->PositionPedOutOfCollision();
	if (ped->CanSetPedState()) {
		ped->SetIdle();
		if (!ped->IsPlayer()) {
			if (veh) {
				if (ped->bFleeAfterExitingCar) {
					ped->bFleeAfterExitingCar = false;
					ped->SetFlee(CVector2D(veh->GetPosition().x, veh->GetPosition().y), 14000);
				} else if (ped->bWanderPathAfterExitingCar) {
					ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
					ped->bWanderPathAfterExitingCar = false;
				} else if (ped->bGonnaKillTheCarJacker) {
					ped->bGonnaKillTheCarJacker = false;
					ped->bFleeAfterExitingCar = false;
					if (ped->IsGangMember() && ped->CharCreatedBy != MISSION_CHAR) {
						if ((ped->GetPosition() - FindPlayerPed()->GetPosition()).Magnitude() < 3.5f)
							ped->SetPedInObjective(FindPlayerPed());
					}
					if (ped->m_pedInObjective) {
						if (ped->GetObjective() != OBJECTIVE_KILL_CHAR_ON_FOOT)
							ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, ped->m_pedInObjective);
					} else {
						if (veh->pDriver && veh->pDriver != ped &&
							(!veh->pDriver->IsPlayer() || !CTheScripts::IsPlayerOnAMission())) {
							ped->ClearObjective();
							ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
						} else
							ped->SetFlee(CVector2D(veh->GetPosition().x, veh->GetPosition().y), 14000);
						ped->bUsePedNodeSeek = true;
						ped->ClearNextPathNode();
						ped->Say(SOUND_PED_FLEE_RUN);
					}
				} else if (ped->m_pedStats->m_temper > ped->m_pedStats->m_fear && ped->CharCreatedBy != MISSION_CHAR &&
					veh->VehicleCreatedBy != MISSION_VEHICLE && veh->pDriver && veh->pDriver->IsPlayer() &&
					!CTheScripts::IsPlayerOnAMission()) {
					ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
				} else {
					ped->SetFlee(CVector2D(veh->GetPosition().x, veh->GetPosition().y), 10000);
					ped->bUsePedNodeSeek = true;
					ped->m_pNextPathNode = NULL;
					if (CGeneral::GetRandomNumber() & 1 || ped->m_pedStats->m_fear > 70) {
						ped->SetMoveState(PEDMOVE_SPRINT);
						ped->Say(SOUND_PED_FLEE_SPRINT);
					} else
						ped->Say(SOUND_PED_FLEE_RUN);
				}
			}
			if (ped->m_nLastPedState == PED_IDLE)
				ped->SetLastPedState(PED_WANDER_PATH);
		}
	}
}

void
CPed::PedSetDraggedOutCarPositionCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CMatrix pedMat(ped->GetMatrix());
	CVector finalPos;
	CVector draggedOutOffset;
	ped->SetUsesCollision(true);
	int32 animId = animAssoc->animId;
	ped->HoldPosition();
	ped->RestartNonPartialAnims();
	CVehicle *veh = ped->m_carInObjective;
	if (veh &&
		(veh->m_vehType == VEHICLE_TYPE_BIKE || veh->m_vehType == VEHICLE_TYPE_BICYCLE ||
			veh->m_vehType == VEHICLE_TYPE_QUAD))
		draggedOutOffset = *PedAnimInfo->GetOffset(veh->GetAnimGroupId(), ANIM_BIKE_HIT);
	else {
		if (animId == ANIM_STD_JACKEDCAR_LO_LHS)
			draggedOutOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LO_LHS);
		else
			draggedOutOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LHS);
		draggedOutOffset.z = 0.0f;
	}
	if (ped->GetVehDoor() == CAR_DOOR_RF || ped->GetVehDoor() == CAR_DOOR_RR)
		draggedOutOffset.x = -draggedOutOffset.x;
	if (ped->bBodyPartJustCameOff) {
		draggedOutOffset.x += 1.0f;
		draggedOutOffset.y += 0.2f;
	}
	finalPos = Multiply3x3(pedMat, draggedOutOffset);
	finalPos += ped->GetPosition();
	CPedPlacement::FindZCoorForPed(&finalPos, false);
	ped->SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
	ped->SetPosition(finalPos);
	if (veh && veh->m_vehType != VEHICLE_TYPE_BIKE && veh->m_vehType != VEHICLE_TYPE_BICYCLE &&
		!veh->IsRoomForPedToLeaveCar(ped->GetVehDoor(), &draggedOutOffset))
		ped->PositionPedOutOfCollision();
	if (ped->CanSetPedState()) {
		ped->SetPedState(PED_NONE);
		if (!veh) {
			ped->SetIdle();
			ped->SetGetUp();
			return;
		}
		if (ped->IsPlayer())
			ped->SetIdle();
		else if (ped->bFleeAfterExitingCar) {
			ped->bFleeAfterExitingCar = false;
			ped->SetFlee(CVector2D(veh->GetPosition().x, veh->GetPosition().y), 4000);
		} else if (ped->bWanderPathAfterExitingCar) {
			ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
			ped->bWanderPathAfterExitingCar = false;
		} else if (ped->bGonnaKillTheCarJacker) {
			ped->bGonnaKillTheCarJacker = false;
			ped->bFleeAfterExitingCar = false;
			if (ped->IsGangMember() && ped->CharCreatedBy != MISSION_CHAR) {
				if ((ped->GetPosition() - FindPlayerPed()->GetPosition()).Magnitude() < 3.5f)
					ped->SetPedInObjective(FindPlayerPed());
			}
			if (ped->m_pedInObjective) {
				if (veh && veh->pDriver)
					ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, veh->pDriver);
			} else {
				if (veh->pDriver && veh->pDriver != ped &&
					(!veh->pDriver->IsPlayer() || !CTheScripts::IsPlayerOnAMission())) {
					ped->ClearObjective();
					ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
				} else {
					ped->SetPedState(PED_NONE);
					ped->SetLastPedState(PED_NONE);
					ped->SetFlee(CVector2D(veh->GetPosition().x, veh->GetPosition().y), 4000);
				}
			}
		} else if (ped->m_pedStats->m_temper > ped->m_pedStats->m_fear && ped->CharCreatedBy != MISSION_CHAR &&
			veh->VehicleCreatedBy != MISSION_VEHICLE && veh->pDriver && veh->pDriver->IsPlayer() &&
			!CTheScripts::IsPlayerOnAMission()) {
			ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
		} else if (ped->m_pedStats->m_temper > ped->m_pedStats->m_fear && ped->CharCreatedBy != MISSION_CHAR &&
			veh->VehicleCreatedBy != MISSION_VEHICLE && !veh->pDriver && FindPlayerPed()->m_carInObjective == veh &&
			!CTheScripts::IsPlayerOnAMission()) {
			ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
		} else {
			ped->SetPedState(PED_NONE);
			ped->SetLastPedState(PED_NONE);
			ped->SetFlee(CVector2D(veh->GetPosition().x, veh->GetPosition().y), 10000);
			ped->bUsePedNodeSeek = true;
			ped->ClearNextPathNode();
		}
		ped->SetGetUp();
	}
	if (animId == ANIM_STD_JACKEDCAR_RHS || ped->bBodyPartJustCameOff) {
		float heading = ped->GetForward().Heading() + PI;
		ped->SetHeading(heading);
		ped->m_fRotationCur = heading;
		ped->m_fRotationDest = heading;
	}
}

bool
CPed::GetNearestTrainDoor(CVehicle *train, CVector &doorPos)
{
	CVehicleModelInfo *trainModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(train->GetModelIndex());
	CVector doorPosition, enterStepOffset;
	CMatrix trainMat(train->GetMatrix());

	GetNearestTrainPedPosition(train, doorPos);
	enterStepOffset = CVector(1.5f, 0.0f, 0.0f);
	const CVector &pos = trainModel->m_positions[m_vehDoor];
	doorPosition = pos - enterStepOffset;
	doorPosition = Multiply3x3(trainMat, doorPosition);
	doorPosition += train->GetPosition(); // not used
	return true;
}

uint8
CPed::GetNearestTrainPedPosition(CVehicle *train, CVector &enterPos)
{
	CVector leftEntryPos, midEntryPos, rightEntryPos, nearestPos;
	CVector leftDist, midDist, rightDist;
	CVector enterStepOffset;
	float distLeftEntry, distMidEntry, distRightEntry;
	CVehicleModelInfo *trainModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(train->GetModelIndex());
	enterStepOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
	CMatrix trainMat(train->GetMatrix());
	enterStepOffset = CVector(1.5f, 0.0f, 0.0f);
	if (train->GetPassenger(2) == NULL) {
		leftEntryPos = trainModel->m_positions[2] - enterStepOffset;
		leftEntryPos = Multiply3x3(trainMat, leftEntryPos);
		leftEntryPos += train->GetPosition();
		leftDist = leftEntryPos - GetPosition();
		distLeftEntry = leftDist.Magnitude();
	} else
		distLeftEntry = 999.0f;
	if (train->GetPassenger(3) == NULL) {
		midEntryPos = trainModel->m_positions[3] - enterStepOffset;
		midEntryPos = Multiply3x3(trainMat, midEntryPos);
		midEntryPos += train->GetPosition();
		midDist = midEntryPos - GetPosition();
		distMidEntry = midDist.Magnitude();
	} else
		distMidEntry = 999.0f;
	if (train->GetPassenger(4) == NULL) {
		rightEntryPos = trainModel->m_positions[4] - enterStepOffset;
		rightEntryPos = Multiply3x3(trainMat, rightEntryPos);
		rightEntryPos += train->GetPosition();
		rightDist = rightEntryPos - GetPosition();
		distRightEntry = rightDist.Magnitude();
	} else
		distRightEntry = 999.0f;
	if (distLeftEntry < distMidEntry) {
		if (distLeftEntry < distRightEntry) {
			m_vehDoor = 2;
			nearestPos = leftEntryPos;
		} else {
			m_vehDoor = 4;
			nearestPos = rightEntryPos;
		}
	} else {
		if (distMidEntry < distRightEntry) {
			m_vehDoor = 3;
			nearestPos = midEntryPos;
		} else {
			m_vehDoor = 4;
			nearestPos = rightEntryPos;
		}
	}
	enterPos = nearestPos;
	return 1;
}

void
CPed::RegisterThreatWithGangPeds(CEntity *attacker)
{
	CPed *attackerPed = NULL;
	int i;
	if (CharCreatedBy == MISSION_CHAR && bIsPlayerFriend &&
		(attacker == FindPlayerPed() || attacker == FindPlayerVehicle()))
		return;
	if (attacker && m_leader == attacker)
		return;
	if (IsInPlayersGang() && attacker == FindPlayerPed())
		return;
	if (attacker && GetObjective() != OBJECTIVE_KILL_CHAR_ON_FOOT && GetObjective() != OBJECTIVE_KILL_CHAR_ANY_MEANS) {
		if (attacker->GetType() == ENTITY_TYPE_PED)
			attackerPed = (CPed *)attacker;
		else {
			if (attacker->GetType() != ENTITY_TYPE_VEHICLE)
				return;
			if (((CVehicle *)attacker)->pDriver == nil)
				return;
			attackerPed = ((CVehicle *)attacker)->pDriver;
		}
		if (attackerPed && (attackerPed->IsPlayer() || attackerPed->IsGangMember())) {
			m_fearFlags |= CPedType::GetFlag(attackerPed->m_nPedType);
			for (i = 0; i < m_numNearPeds; i++) {
				if (m_nearPeds[i]->IsPointerValid()) {
					CPed *nearPed = m_nearPeds[i];
					if (nearPed->CharCreatedBy == RANDOM_CHAR && nearPed != this && nearPed->m_nPedType == m_nPedType)
						nearPed->m_fearFlags |= CPedType::GetFlag(attackerPed->m_nPedType);
				}
			}
		}
	}
	if (attackerPed && attackerPed->IsPlayer() &&
		(attackerPed->GetPedState() == PED_CARJACK || attackerPed->InVehicle())) {
		if (attackerPed->m_pMyVehicle && attackerPed->m_pMyVehicle->GetModelIndex() == MI_TOPFUN_VC)
			return;
		int16 lastVehicle;
		CEntity *vehicles[8];
		CWorld::FindObjectsInRange(
			CVector(GetPosition()), 30.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
		if (lastVehicle > 8)
			lastVehicle = 8;
		for (i = 0; i < lastVehicle; i++) {
			CVehicle *nearVeh = (CVehicle *)vehicles[i];
			if (nearVeh->VehicleCreatedBy != MISSION_VEHICLE) {
				CPed *driver = nearVeh->pDriver;
				if (driver && driver != this && driver->m_nPedType == m_nPedType &&
					driver->CharCreatedBy == RANDOM_CHAR && nearVeh->IsVehicleNormal() &&
					nearVeh->m_vehType == VEHICLE_TYPE_CAR) {
					nearVeh->GetAutoPilot()->m_nCruiseSpeed =
						nearVeh->pHandling->Transmission.fMaxCruiseVelocity * 48.0f;
					nearVeh->GetAutoPilot()->m_nCarMission = MISSION_RAMPLAYER_FARAWAY;
					nearVeh->SetStatus(STATUS_PHYSICS);
					nearVeh->GetAutoPilot()->m_nTempAction = TEMPACT_NONE;
					nearVeh->GetAutoPilot()->m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
				}
			}
		}
	}
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline CVector
GetNodeOffset(const CVector &point, const CVector &origin)
{
	return point - origin;
}

bool
CPed::FindBestCoordsFromNodes(CVector unused, CVector *bestCoords)
{
	CVector2D posDiff, farDist, seekPosDist, nodeDist, closestDist, closeDist;
	if (HasNextPathNode() || !bUsePedNodeSeek)
		return false;
	bool skateable = ((CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_pedStatType == PEDSTAT_SKATER;
	int closestNodeId =
		gpThePaths->FindNodeClosestToCoors(GetPosition(), PATH_PED, 999999.9f, false, false, false, false, skateable);
	CVector seekObjPos;
	seekObjPos.x = GetSeekPos().x;
	seekObjPos.y = GetSeekPos().y;
	seekObjPos.z = GetSeekPos().z + 1.0f;
	if (CWorld::GetIsLineOfSightClear(GetPosition(), seekObjPos, true, false, false, true, false, false, false))
		return false;
	CPathNode *closestNode = &gpThePaths->m_pathNodes[closestNodeId];
	ClearNextPathNode();
	seekPosDist = CVector2D(GetSeekPos() - GetPosition());
	farDist = seekPosDist;
	closestDist = CVector2D(GetNodeOffset(closestNode->GetPosition(), GetPosition()));
	closeDist = CVector2D(GetSeekPos() - closestNode->GetPosition());
	int i, j, k, l;
	for (i = 0; i < closestNode->numLinks; i++) {
		CPathNode *node1 = &gpThePaths->m_pathNodes[gpThePaths->ConnectedNode(closestNode->firstLink + i)];
		if (node1 == NULL)
			continue;
		posDiff = CVector2D(GetSeekPos() - node1->GetPosition());
		if (posDiff.MagnitudeSqr() < farDist.MagnitudeSqr()) {
			nodeDist = CVector2D(GetNodeOffset(node1->GetPosition(), GetPosition()));
			if (posDiff.MagnitudeSqr() < closeDist.MagnitudeSqr()) {
				SetNextPathNode(node1);
				farDist = posDiff;
				closestDist = CVector2D(GetNodeOffset(node1->GetPosition(), GetPosition()));
			} else {
				SetNextPathNode(closestNode);
				closeDist = posDiff;
			}
		}
		for (j = 0; j < node1->numLinks; j++) {
			CPathNode *node2 = &gpThePaths->m_pathNodes[gpThePaths->ConnectedNode(node1->firstLink + j)];
			if (node2 == NULL || node2 == closestNode)
				continue;
			posDiff = CVector2D(GetSeekPos() - node2->GetPosition());
			if (posDiff.MagnitudeSqr() < farDist.MagnitudeSqr()) {
				nodeDist = CVector2D(GetNodeOffset(node2->GetPosition(), GetPosition()));
				if (posDiff.MagnitudeSqr() < closeDist.MagnitudeSqr()) {
					SetNextPathNode(node1);
					farDist = posDiff;
					closestDist = CVector2D(GetNodeOffset(node2->GetPosition(), GetPosition()));
				} else {
					SetNextPathNode(closestNode);
					closeDist = posDiff;
				}
			}
			for (k = 0; k < node2->numLinks; k++) {
				CPathNode *node3 = &gpThePaths->m_pathNodes[gpThePaths->ConnectedNode(node2->firstLink + k)];
				if (node3 == NULL || node3 == node1)
					continue;
				posDiff = CVector2D(GetSeekPos() - node3->GetPosition());
				if (posDiff.MagnitudeSqr() < farDist.MagnitudeSqr()) {
					nodeDist = CVector2D(GetNodeOffset(node3->GetPosition(), GetPosition()));
					if (posDiff.MagnitudeSqr() < closeDist.MagnitudeSqr()) {
						SetNextPathNode(node1);
						farDist = posDiff;
						closestDist = CVector2D(GetNodeOffset(node2->GetPosition(), GetPosition()));
					} else {
						SetNextPathNode(closestNode);
						closeDist = posDiff;
					}
				}
				for (l = 0; l < node3->numLinks; l++) {
					CPathNode *node4 = &gpThePaths->m_pathNodes[gpThePaths->ConnectedNode(node3->firstLink + l)];
					if (node4 == NULL || node4 == node2)
						continue;
					posDiff = CVector2D(GetSeekPos() - node4->GetPosition());
					if (posDiff.MagnitudeSqr() < farDist.MagnitudeSqr()) {
						nodeDist = CVector2D(GetNodeOffset(node4->GetPosition(), GetPosition()));
						if (posDiff.MagnitudeSqr() < closeDist.MagnitudeSqr()) {
							SetNextPathNode(node1);
							farDist = posDiff;
							closestDist = CVector2D(GetNodeOffset(node3->GetPosition(), GetPosition()));
						} else {
							SetNextPathNode(closestNode);
							closeDist = posDiff;
						}
					}
				}
			}
		}
	}
	if (HasNextPathNode()) {
		CVector2D dist;
		//! @bug the position itself, not the distance to it
		GetNextPathNodePos(dist);
		if (dist.MagnitudeSqr() < seekPosDist.MagnitudeSqr()) {
			GetNextPathNodePos(*bestCoords);
			return true;
		}
		ClearNextPathNode();
	}
	return false;
}

bool
CPed::DuckAndCover()
{
	if (m_pedInObjective && CTimer::GetTimeInMilliseconds() > m_duckAndCoverTimer) {
		if (!bKindaStayInSamePlace) {
			CVector dist, wheelsMid, duckPos;
			CEntity *vehicles[8];
			int16 i;
			int16 lastVehicle = 0;
			bool justDucked = false;
			float maxDist = 225.0f;
			CVehicle *foundVeh = NULL;
			if (bIsDucking)
				ClearDuck(true);
			bCrouchWhenShooting = false;
			bool duckingWithoutVeh = false;
			if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer) {
				for (i = 0; i < 6; i++) {
					if (((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].ped != this)
						continue;
					duckingWithoutVeh = true;
					if (GetSeekPos() != ((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].pos) {
						SetSeek(((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].pos, 1.0f);
						if (((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].bBehindObject)
							bCrouchWhenShooting = CGeneral::GetRandomNumberInRange(0, 100) < 15;
						else
							bCrouchWhenShooting = false;
						m_attackTimer = CTimer::GetTimeInMilliseconds() + 1000;
						bDuckAndCover = true;
						duckingWithoutVeh = true;
					}
					break;
				}
				if (!duckingWithoutVeh) {
					for (i = 0; i < 6; i++) {
						if (((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].ped == NULL &&
							((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].pos.x != 0.0f) {
							((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].ped = this;
							if (((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].bBehindObject)
								bCrouchWhenShooting = CGeneral::GetRandomNumberInRange(0, 100) < 25;
							else
								bCrouchWhenShooting = false;
							SetSeek(((CPlayerPed *)m_pedInObjective)->m_pFight->m_safePositions[i].pos, 1.0f);
							SetHeadingRate(15.0f);
							ClearPointGunAt();
							bIsRunning = true;
							bDuckAndCover = true;
							m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 500;
							justDucked = true;
							duckingWithoutVeh = true;
							break;
						}
					}
				}
				if (!duckingWithoutVeh)
					CWorld::FindObjectsInRange(CVector(GetPosition()), 15.0f, true, &lastVehicle, 6, vehicles, false,
						true, false, false, false);
				for (i = 0; i < lastVehicle; i++) {
					CVehicle *veh = (CVehicle *)vehicles[i];
					if (veh->m_vehType == VEHICLE_TYPE_CAR && veh->m_vecMoveSpeed.Magnitude() <= 0.02f &&
						!veh->bIsBus && !veh->bIsVan && !veh->bIsBig && veh->m_numPedsUseItAsCover < 3) {
						dist = GetPosition() - veh->GetPosition();
						if (dist.MagnitudeSqr() < maxDist) {
							maxDist = dist.MagnitudeSqr();
							foundVeh = veh;
						}
					}
				}
				if (foundVeh) {
					CVector rfWheelPos, lfWheelPos, rightSide, leftSide, duckAtRightSide, duckAtLeftSide,
						distWithPedRightSide, distWithPedLeftSide;
					foundVeh->GetComponentWorldPosition(CAR_WHEEL_RF, rfWheelPos);
					foundVeh->GetComponentWorldPosition(CAR_WHEEL_LF, lfWheelPos);
					wheelsMid = (rfWheelPos + lfWheelPos) * 0.5f; // not used
					if (foundVeh->m_numPedsUseItAsCover == 1) {
						rightSide = CVector(1.5f, 0.5f, 0.0f);
						leftSide = CVector(-1.5f, 0.5f, 0.0f);
					} else if (foundVeh->m_numPedsUseItAsCover == 2) {
						rightSide = CVector(1.5f, -0.5f, 0.0f);
						leftSide = CVector(-1.5f, -0.5f, 0.0f);
					} else {
						rightSide = CVector(1.5f, 0.0f, 0.0f);
						leftSide = CVector(-1.5f, 0.0f, 0.0f);
					}
					CMatrix vehMatrix(foundVeh->GetMatrix());
					duckAtRightSide = Multiply3x3(vehMatrix, rightSide) + foundVeh->GetPosition();
					duckAtLeftSide = Multiply3x3(vehMatrix, leftSide) + foundVeh->GetPosition();
					distWithPedRightSide = m_pedInObjective->GetPosition() - duckAtRightSide;
					distWithPedLeftSide = m_pedInObjective->GetPosition() - duckAtLeftSide;
					if (distWithPedLeftSide.MagnitudeSqr() < distWithPedRightSide.MagnitudeSqr())
						duckPos = duckAtRightSide;
					else
						duckPos = duckAtLeftSide;
					if (CWorld::TestSphereAgainstWorld(duckPos, 0.5f, NULL, true, true, true, false, false, false)) {
						SetSeek(duckPos, 1.0f);
						SetHeadingRate(15.0f);
						bIsRunning = true;
						bDuckAndCover = true;
						justDucked = true;
						m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 500;
						if (foundVeh->bIsLawEnforcer) {
							SetCarInObjective(foundVeh);
						}
						SetSeekTarget(foundVeh);
						ClearPointGunAt();
					} else {
						m_duckAndCoverTimer =
							CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(10000, 15000);
						bDuckAndCover = false;
					}
				} else if (!duckingWithoutVeh)
					bDuckAndCover = false;
			}
			if (!justDucked && !bDuckAndCover)
				return false;
			if (Seek()) {
				bKindaStayInSamePlace = true;
				bDuckAndCover = false;
				SetSeekPos(CVector(0.0f, 0.0f, 0.0f));
				if (GetSeekTarget() && GetSeekTarget()->GetType() == ENTITY_TYPE_VEHICLE)
					((CVehicle *)GetSeekTarget())->m_numPedsUseItAsCover++;
				SetIdle();
				SetMoveState(PEDMOVE_STILL);
				SetMoveAnim();
				if (m_pLookTarget == NULL || m_pLookTarget != m_pedInObjective) {
					m_pLookTarget = m_pedInObjective;
					if (m_pLookTarget)
						m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
				}
				m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(3000, 6000);
				bCrouchWhenShooting = true;
				SetDuck(CGeneral::GetRandomNumberInRange(2000, 5000), true);
				return false;
			}
			if (GetMoveState() == PEDMOVE_STILL) {
				bDuckAndCover = false;
				return false;
			}
			return true;
		} else {
			if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer) {
				if (bIsDucking)
					ClearDuck(true);
				bCrouchWhenShooting = false;
				bDuckAndCover = false;
				m_headingRate = 10.0f;
				m_duckAndCoverTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(9000, 13000);
				if (GetSeekTarget() && GetSeekTarget()->GetType() == ENTITY_TYPE_VEHICLE)
					((CVehicle *)GetSeekTarget())->m_numPedsUseItAsCover--;
			} else {
				if (m_pLookTarget == NULL || m_pLookTarget != m_pedInObjective) {
					m_pLookTarget = m_pedInObjective;
					m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
				}
				if (!bIsAimingGun)
					SetAimFlag(m_pedInObjective);
			}
		}
	}
	return false;
}

CVector
CPed::GetPositionToOpenCarDoor(CVehicle *veh, uint32 component, float seatPosMult, CPed *ped)
{
	CVector result;
	CVector vehPos;
	CMatrix vehMat(veh->GetMatrix());
	if (veh->IsBikeType()) {
		CBike *bike = (CBike *)veh;
		CVector doorPos;
		CVector vehDoorOffset;
		CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
		doorPos = vehModel->GetFrontSeatPosn();
		if (ped)
			ped->AdjustFrontSeatPosition(doorPos);
		if (component == CAR_WINDSCREEN) {
			vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_BIKE_HARLEY, ANIM_BIKE_KICK);
			result = doorPos + vehDoorOffset;
			result = bike->GetMatrix() * result;
		} else {
			AssocGroupId group = veh->GetAnimGroupId();
			if (group == ASSOCGRP_BIKE_HARLEY && ped && ped->GetVehicleAnim() &&
				ped->GetVehicleAnim()->animId == ANIM_BIKE_GETOFF_LHS)
				vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_BIKE_HARLEY, ANIM_BIKE_GETOFF_RHS);
			else
				vehDoorOffset = *PedAnimInfo->GetOffset(group, veh->GetJumpOnAnim(true));
			vehDoorOffset.x += seatPosMult * veh->pHandling->fSeatOffsetDistance;
			if (component == CAR_DOOR_LR || component == CAR_DOOR_RR)
				doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			if (component == CAR_DOOR_LF || component == CAR_DOOR_LR)
				vehDoorOffset.x = -vehDoorOffset.x;
			bike->GetCorrectedWorldDoorPosition(result, vehDoorOffset, doorPos);
		}
	} else {
		result = GetLocalPositionToOpenCarDoor(veh, component, seatPosMult, ped, 0);
		result = Multiply3x3(vehMat, result);
		vehPos = veh->GetPosition();
		result += vehPos;
	}
	return result;
}

CVector
CPed::GetLocalPositionToOpenCarDoor(CVehicle *veh, uint32 component, float seatPosMult, CPed *ped, uint32 local)
{
	CVector result;
	CVector doorPos;
	CVector vehDoorOffset;
	CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
	if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
		CBike *bike = (CBike *)veh;
		doorPos = vehModel->GetFrontSeatPosn();
		if (ped)
			ped->AdjustFrontSeatPosition(doorPos);
		if (component == CAR_WINDSCREEN) {
			vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_BIKE_HARLEY, ANIM_BIKE_KICK);
			result = doorPos + vehDoorOffset;
			if (!local)
				result = bike->GetMatrix() * result;
		} else {
			//! @bug vehDoorOffset is read without a value
			PedAnimInfo->GetOffset(veh->GetAnimGroupId(), veh->GetJumpOnAnim(true));
			vehDoorOffset.x += seatPosMult * veh->pHandling->fSeatOffsetDistance;
			if (component == CAR_DOOR_LR || component == CAR_DOOR_RR)
				doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			if (component == CAR_DOOR_LF || component == CAR_DOOR_LR)
				vehDoorOffset.x = -vehDoorOffset.x;
			result = doorPos + vehDoorOffset;
			if (!local)
				result = bike->GetMatrix() * result;
		}
	} else {
		float seatOffset;
		if (veh->bIsVan && (component == CAR_DOOR_LR || component == CAR_DOOR_RR)) {
			seatOffset = 0.0f;
			vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_VAN, ANIM_STD_VAN_GET_IN_REAR_LHS);
		} else {
			seatOffset = veh->pHandling->fSeatOffsetDistance * seatPosMult;
			if (veh->bLowVehicle)
				vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS);
			else if (veh->UsesJumpInAnims())
				vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_JUMP_IN_LHS);
			else
				vehDoorOffset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
		}
		switch (component) {
		case CAR_DOOR_LF:
			doorPos = vehModel->GetFrontSeatPosn();
			doorPos.x = -(doorPos.x + seatOffset);
			break;
		case CAR_DOOR_RF:
			doorPos = vehModel->GetFrontSeatPosn();
			doorPos.x += seatOffset;
			vehDoorOffset.x = -vehDoorOffset.x;
			break;
		case CAR_DOOR_LR:
			doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			doorPos.x = -(doorPos.x + seatOffset);
			break;
		case CAR_DOOR_RR:
			doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			doorPos.x += seatOffset;
			vehDoorOffset.x = -vehDoorOffset.x;
			break;
		default:
			doorPos = vehModel->GetFrontSeatPosn();
			vehDoorOffset = CVector(0.0f, 0.0f, 0.0f);
			break;
		}
		result = doorPos - vehDoorOffset;
	}
	return result;
}

void
CPed::SetDuck(int32 time, bool force)
{
	CAnimBlendAssociation *animAssoc;
	if (time == -1) {
		animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_DUCK_DOWN);
		if (!animAssoc || animAssoc->blendDelta < 0.0f) {
			animAssoc = BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_DUCK_WEAPON, 4.0f);
			animAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
			m_duckTimer = time;
			bIsDucking = true;
		}
	} else if (!bIsDucking) {
		if (CTimer::GetTimeInMilliseconds() > m_duckTimer || force) {
			if (bCrouchWhenShooting) {
				animAssoc = BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_DUCK_WEAPON, 4.0f);
				animAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
				bIsDucking = true;
				m_duckTimer = CTimer::GetTimeInMilliseconds() + time;
			} else {
				animAssoc = GetAnimAssociation(GetClump(), ANIM_STD_DUCK_DOWN);
				if (!animAssoc || animAssoc->blendDelta < 0.0f) {
					BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_DUCK_DOWN, 4.0f);
					bIsDucking = true;
					m_duckTimer = CTimer::GetTimeInMilliseconds() + time;
				}
			}
		}
	} else if (force && CTimer::GetTimeInMilliseconds() + time > m_duckTimer) {
		m_duckTimer = CTimer::GetTimeInMilliseconds() + time;
	}
}

void
CPed::Duck()
{
	if (m_duckTimer != -1 && CTimer::GetTimeInMilliseconds() > m_duckTimer) {
		ClearDuck(false);
		return;
	}
	if (bIsDucking && bCrouchWhenShooting) {
		CWeaponInfo *weapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
		CAnimBlendAssociation *crouchAnim = GetAnimAssociation(GetClump(), ANIM_STD_DUCK_WEAPON);
		if (crouchAnim)
			return;
		if (GetCrouchFireAnim(weapon)) {
			AnimationId anim = GetCrouchFireAnim(weapon);
			crouchAnim = GetAnimAssociation(GetClump(), anim);
		}
		if (crouchAnim)
			return;
		if (GetCrouchReloadAnim(weapon)) {
			AnimationId anim = GetCrouchReloadAnim(weapon);
			crouchAnim = GetAnimAssociation(GetClump(), anim);
		}
		if (crouchAnim)
			return;
		bIsDucking = false;
	}
}

void
CPed::ClearDuck(bool clearTimer)
{
	CAnimBlendAssociation *animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_DUCK_DOWN);
	if (!animAssoc) {
		animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_DUCK_LOW);
	}
	if (!animAssoc) {
		animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_DUCK_WEAPON);
	}
	if (animAssoc) {
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		animAssoc->blendDelta = -4.0f;
	}
	bIsDucking = false;
	if (clearTimer) {
		m_duckTimer = 0;
	}
}

void
CPed::InformMyGangOfAttack(CEntity *attacker)
{
	CPed *attackerPed;

	if (GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT || GetObjective() == OBJECTIVE_KILL_CHAR_ANY_MEANS)
		return;
	if (attacker->GetType() == ENTITY_TYPE_PED)
		attackerPed = (CPed *)attacker;
	else {
		if (attacker->GetType() != ENTITY_TYPE_VEHICLE)
			return;
		if (((CVehicle *)attacker)->pDriver == nil)
			return;
		attackerPed = ((CVehicle *)attacker)->pDriver;
	}
	if (attackerPed->m_nPedType == PEDTYPE_COP)
		return;
	for (int i = 0; i < m_numNearPeds; i++) {
		if (m_nearPeds[i] != this && m_nearPeds[i]->m_leader && m_nearPeds[i]->m_leader == this &&
			m_nearPeds[i]->m_pedStats->m_fear < m_nearPeds[i]->m_pedStats->m_temper) {
			m_nearPeds[i]->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, attackerPed);
			m_nearPeds[i]->SetObjectiveTimer(30000);
		}
	}
}

void
CPed::PedAnimDoorCloseRollingCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CAutomobile *veh = (CAutomobile *)ped->m_pMyVehicle;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	if (!veh)
		return;
	if (!veh->HasNoDoors()) {
		if (veh->bLowVehicle)
			veh->ProcessOpenDoor(CAR_DOOR_LF, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS, 1.0f);
		else
			veh->ProcessOpenDoor(CAR_DOOR_LF, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS, 1.0f);
	}
	veh->m_nGettingOutFlags &= ~CAR_DOOR_FLAG_LF;
	if (veh->Damage.GetDoorStatus(DOOR_FRONT_LEFT) == DOOR_STATUS_SWINGING)
		veh->SetDoorSwinging(DOOR_FRONT_LEFT);
}

void
CPed::SetSeekBoatPosition(CVehicle *boat)
{
	if (!IsPedInControl() || GetPedState() == PED_SEEK_IN_BOAT || boat->pDriver)
		return;
	SetStoredState();
	SetCarInObjective(boat);
	if (boat && boat->GetModelIndex() == MI_TROPIC)
		SetDistanceToCountSeekDone(
			m_pCurrentPhysSurface && m_pCurrentPhysSurface->GetModelIndex() == MI_TROPIC ? 7.0f : 3.0f);
	else
		SetDistanceToCountSeekDone(0.5f);
	SetPedState(PED_SEEK_IN_BOAT);
}

void
CPed::SeekBoatPosition()
{
	CVehicle *boat = m_carInObjective;
	if (boat == NULL || boat->pDriver || !boat->CanPedOpenLocks(this)) {
		RestorePreviousState();
		return;
	}
	CVehicleModelInfo *boatModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(boat->GetModelIndex());
	CVector enterOffset;
	CVector pos = GetPosition(); // not used
	enterOffset = boatModel->GetFrontSeatPosn();
	enterOffset.x = 0.0f;
	CMatrix boatMat(boat->GetMatrix());
	enterOffset = Multiply3x3(boatMat, enterOffset);
	enterOffset += boat->GetPosition();
	SetMoveState(PEDMOVE_WALK);
	SetSeekPos(enterOffset);
	if (Seek()) {
		SetEnterCar(boat, m_vehDoor);
	}
}

bool
CPed::IsRoomToBeCarJacked(CVehicle *veh)
{
	CVector offset;
	if (veh->m_vehType == VEHICLE_TYPE_BIKE || veh->m_vehType == VEHICLE_TYPE_BICYCLE)
		offset = *PedAnimInfo->GetOffset(ASSOCGRP_BIKE_STANDARD, veh->GetJumpOnAnim(true));
	else if (veh->bLowVehicle || m_nPedType == PEDTYPE_COP)
		offset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LHS);
	else
		offset = *PedAnimInfo->GetOffset(ASSOCGRP_STD, ANIM_STD_QUICKJACKED);
	offset.z = 0.0f;
	if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, &offset))
		return true;
	return false;
}

void
CPed::AddInCarAnims(CVehicle *car, bool isDriver)
{
	HoldPosition();
	if (car->m_vehType != VEHICLE_TYPE_BOAT) {
		if (isDriver) {
			if (car->IsBikeType()) {
				AssocGroupId group = car->GetAnimGroupId();
				SetVehicleAnim(BlendAnimation(GetClump(), group, ANIM_BIKE_RIDE, 100.0f));
			} else if (car->bLowVehicle)
				SetVehicleAnim(BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT_LO, 100.0f));
			else
				SetVehicleAnim(BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT, 100.0f));
		} else {
			if (car->m_vehType == VEHICLE_TYPE_JETSKI) {
				AssocGroupId group = car->GetAnimGroupId();
				SetVehicleAnim(BlendAnimation(GetClump(), group, ANIM_BIKE_RIDE_P, 100.0f));
			} else if (car->m_vehType == VEHICLE_TYPE_BIKE || car->m_vehType == VEHICLE_TYPE_BICYCLE) {
				AssocGroupId group = car->GetAnimGroupId();
				SetVehicleAnim(BlendAnimation(GetClump(), group, ANIM_BIKE_RIDE_P, 100.0f));
			} else if (car->m_vehType == VEHICLE_TYPE_QUAD) {
				AssocGroupId group = car->GetAnimGroupId();
				SetVehicleAnim(BlendAnimation(GetClump(), group, ANIM_BIKE_RIDE_P, 100.0f));
			} else if (car->bLowVehicle)
				SetVehicleAnim(BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT_P_LO, 100.0f));
			else
				SetVehicleAnim(BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT_P, 100.0f));
		}
	} else {
		if (car->pHandling->ModelFlags & HANDLING_SIT_IN_BOAT)
			SetVehicleAnim(BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT, 100.0f));
		else
			SetVehicleAnim(BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_BOAT_DRIVE, 100.0f));
	}
	StopNonPartialAnims();
}

void
CPed::RemoveDrivebyAnims()
{
	AnimationId left = ANIM_STD_CAR_DRIVEBY_LEFT, right = ANIM_STD_CAR_DRIVEBY_RIGHT;
	if (m_pMyVehicle->pHandling->ModelFlags & HANDLING_IS_BIKE) {
		left = ANIM_BIKE_DRIVEBY_LHS;
		right = ANIM_BIKE_DRIVEBY_RHS;
	} else if (m_pMyVehicle->bLowVehicle) {
		left = ANIM_STD_CAR_DRIVEBY_LEFT_LO;
		right = ANIM_STD_CAR_DRIVEBY_RIGHT_LO;
	}
	CAnimBlendAssociation *assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, left);
	if (assoc)
		assoc->blendDelta = -1000.0f;
	assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, right);
	if (assoc)
		assoc->blendDelta = -1000.0f;
	assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_BIKE_DRIVEBY_FORWARD);
	if (assoc)
		assoc->blendDelta = -1000.0f;
}

void
CPed::RemoveInCarAnims(bool unk)
{
	CAnimBlendAssociation *assoc;
	for (assoc = RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_DRIVING); assoc;
		assoc = RslAnimBlendGetNextAssociation(assoc, ASSOC_DRIVING)) {
		assoc->flags |= ASSOC_DELETEFADEDOUT;
		assoc->blendDelta = -1000.0f;
	}
}

bool
CPed::CanBeDamagedByThisGangMember(CPed *who)
{
	uint16 gangFlag = 1 << (who->m_nPedType - PEDTYPE_GANG1);
	if (m_gangFlags & gangFlag)
		return true;
	return false;
}

void
CPed::PlaceBeingJacked()
{
	CMatrix matrix = m_jackedMatrix;
	CVector pos, offset;
	if (m_nJackedKind == 6) {
		pos = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(m_nJackedModel))->GetFrontSeatPosn();
		AdjustFrontSeatPosition(pos);
	} else
		pos = m_vecJackedOffset;
	float time = GetVehicleAnim()->GetCurrentTime();
	float progress = time / GetVehicleAnim()->GetTotalLength();
	pos.x += Max(0.0f, progress) * m_fJackedMove;
	offset = Multiply3x3(matrix, pos);
	matrix.Translate(offset);
	float ground = 1.0f;
	if (m_nJackedKind != 6) {
		if (GetVehicleAnim()->animId != ANIM_STD_JACKEDCAR_LO_LHS)
			ground =
				Max(0.0f, GetVehicleAnim()->GetCurrentTime() / GetVehicleAnim()->GetTotalLength() - fGetInBlendTime) /
				(1.0f - fGetInBlendTime);
		else
			ground =
				Max(0.0f, GetVehicleAnim()->GetCurrentTime() / GetVehicleAnim()->GetTotalLength() - fJackedBlendTime) /
				(1.0f - fJackedBlendTime);
	}
	CVector groundPos = matrix.GetPosition();
	CPedPlacement::FindZCoorForPed(&groundPos, false);
	matrix.pz += ground * (groundPos.z - matrix.pz);
	GetMatrix() = matrix;
}

CVector *
CPedAnimInfo::GetOffset(int32 groupId, int32 animId)
{
	for (int32 i = 0; i < numEntries; i++)
		if (entries[i].groupId == groupId && entries[i].animId == animId)
			return &entries[i].offset;
	return &entries[0].offset;
}
