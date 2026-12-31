// New in VCS: chooses the animation with which a ped gets in, out of or around a vehicle, by action, side and kind of
// vehicle. Replaces the case distinctions in PedAI.cpp of LCS. All names ours
#pragma once
#include "ped.h"
#include "vehicle.h"
#include "animation.h"
enum ePedVehicleAction { // lines of the table; named after the animations that Initialise puts there
	VEHICLEACTION_PULL_OUT_PED,
	VEHICLEACTION_GET_IN,
	VEHICLEACTION_CLOSE_DOOR,
	VEHICLEACTION_SHUFFLE,
	VEHICLEACTION_CLOSE,
	VEHICLEACTION_JACKED,
	VEHICLEACTION_ALIGN,
	VEHICLEACTION_CRAWL_OUT,
	VEHICLEACTION_GET_OUT,
	VEHICLEACTION_GET_OFF,
	VEHICLEACTION_QUICK_JACKED,
	VEHICLEACTION_ALIGN_HIGH,
	VEHICLEACTION_COACH_GET_OUT,
	VEHICLEACTION_ROLL_OUT,
	VEHICLEACTION_JUMP_OUT,
	VEHICLEACTION_JUMP_OFF,
	VEHICLEACTION_JUMP_OUT_HELI,
	NUM_VEHICLEACTIONS
};
// the right side is added
enum {
	VEHICLEKIND_NORMAL,
	VEHICLEKIND_LOW,
	VEHICLEKIND_VAN_REAR,
	VEHICLEKIND_JETSKI_IN_WATER,
	VEHICLEKIND_RIGHT_SIDE,
	NUM_VEHICLEKINDS = 8
};
class CPedVehicleAnim {
public: // size 0x10
	CVehicle *m_vehicle; // 0x00
	CPed *m_ped;  // 0x04
	eDoors m_door;  // 0x08
	int32 m_kind;  // 0x0C, column of the table

	static int32 ms_animations[NUM_VEHICLEACTIONS][NUM_VEHICLEKINDS]; // 0x7114F0
	static bool ms_initialised; // 0x48A0E0

	CPedVehicleAnim(CPed *ped, CVehicle *vehicle, eDoors door);
	void FindKind();
	AssocGroupId GetGroup(int32 anim);
	void Add(int32 action);
	void Blend(int32 action, float delta);
	int32 ChooseAction(int32 action);
	static int32 GetAnimation(int32 action, int32 kind) { return ms_animations[action][kind]; }
	static void Initialise();
	static void SetAnimation(int32 action, int32 anim);
	static void SetAnimations(int32 action, int32 left, int32 right);
	static void SetVanAnimations(int32 action, int32 left, int32 right);
	static void SetLowAnimations(int32 action, int32 left, int32 right);
	static void SetJetskiAnimations(int32 action, int32 left, int32 right);
};
