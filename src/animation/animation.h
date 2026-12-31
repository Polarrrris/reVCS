// Animation ids, groups, CAnimBlendAssociation and CAnimManager. Ids and flags read from the table at 0x399A68 (names
// of the animations in the game's data in comments where they differ from Vice City)
#pragma once
#include "rsl.h"
#include "singleton.h"
// Numbers of VCS, from the constants of the calls in the original (Ped, PlayerPed, PedAI, CopPed, EmergencyPed) and the
// jump table of CAutomobile::ProcessOpenDoor (0x49B220). Names without a proof carry their number
enum AnimationId {
	ANIM_STD_0,
	ANIM_STD_1, // new
	// 2 ok
	ANIM_STD_WALK,
	ANIM_STD_3 /* new */,
	ANIM_STD_RUN,
	ANIM_STD_RUNFAST,
	ANIM_STD_IDLE,
	ANIM_STD_STARTWALK,
	ANIM_STD_RUNSTOP1,
	ANIM_STD_RUNSTOP2,
	// 10 ok
	ANIM_STD_IDLE_CAM,
	ANIM_STD_IDLE_HBHB,
	ANIM_STD_IDLE_TIRED,
	ANIM_STD_IDLE_BIGGUN,
	ANIM_STD_CHAT,
	ANIM_STD_HAILTAXI,
	ANIM_STD_KO_FRONT,
	ANIM_STD_KO_LEFT,
	ANIM_STD_KO_BACK,
	ANIM_STD_KO_RIGHT,
	ANIM_STD_KO_SHOT_FACE,
	ANIM_STD_KO_SHOT_STOMACH,
	ANIM_STD_KO_SHOT_ARM_L,
	ANIM_STD_KO_SHOT_ARM_R,
	ANIM_STD_KO_SHOT_LEG_L,
	ANIM_STD_KO_SHOT_LEG_R,
	ANIM_STD_SPINFORWARD_LEFT,
	ANIM_STD_SPINFORWARD_RIGHT,
	ANIM_STD_HIGHIMPACT_FRONT,
	ANIM_STD_HIGHIMPACT_LEFT,
	ANIM_STD_HIGHIMPACT_BACK,
	ANIM_STD_HIGHIMPACT_RIGHT, // 28 ok
	ANIM_STD_HITBYGUN_FRONT,
	ANIM_STD_HITBYGUN_LEFT,
	ANIM_STD_HITBYGUN_BACK,
	ANIM_STD_HITBYGUN_RIGHT,
	ANIM_STD_HIT_FRONT,
	ANIM_STD_HIT_LEFT,
	ANIM_STD_HIT_BACK,
	ANIM_STD_HIT_RIGHT,
	ANIM_STD_HIT_FLOOR, // 40 ok
	ANIM_STD_HIT_WALL,
	ANIM_STD_HIT_FLOOR_FRONT,
	ANIM_STD_HIT_BEHIND,
	ANIM_STD_FIGHT_IDLE, // 41, 44 ok
	// rest of the moves of LCS
	ANIM_STD_45,
	ANIM_STD_46,
	ANIM_STD_47,
	ANIM_STD_48,
	ANIM_STD_49,
	ANIM_STD_50,
	ANIM_STD_51,
	ANIM_STD_52,
	ANIM_STD_53,
	ANIM_STD_54,
	ANIM_STD_DETONATE,
	ANIM_STD_PARTIAL_PUNCH,
	ANIM_STD_KICKGROUND,
	ANIM_STD_THROW_UNDER, // 55 ok
	// 59, 63 and 64 ok
	ANIM_STD_JACKEDCAR_RHS,
	ANIM_STD_JACKEDCAR_LO_RHS,
	ANIM_STD_JACKEDCAR_LHS,
	ANIM_STD_JACKEDCAR_LO_LHS,
	ANIM_STD_QUICKJACK,
	ANIM_STD_QUICKJACKED,
	// 65, 67 ok
	ANIM_STD_CAR_ALIGN_DOOR_LHS,
	ANIM_STD_CAR_ALIGNHI_DOOR_LHS,
	ANIM_STD_CAR_OPEN_DOOR_LHS,
	ANIM_STD_CARDOOR_LOCKED_LHS,
	ANIM_STD_CAR_PULL_OUT_PED_LHS,
	ANIM_STD_CAR_PULL_OUT_PED_LO_LHS,
	// 71 ok
	ANIM_STD_CAR_GET_IN_LHS,
	ANIM_STD_CAR_GET_IN_LO_LHS,
	ANIM_STD_CAR_CLOSE_DOOR_LHS,
	ANIM_STD_CAR_CLOSE_DOOR_LO_LHS,
	ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS,
	ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS,
	// 77, 82 to 84 ok
	ANIM_STD_CAR_JUMP_IN_LO_LHS,
	ANIM_STD_78,
	ANIM_STD_79,
	ANIM_STD_80,
	ANIM_STD_81 /* new */,
	ANIM_STD_GETOUT_LHS,
	ANIM_STD_GETOUT_LO_LHS,
	ANIM_STD_CAR_CLOSE_LHS,
	// 85
	ANIM_STD_CAR_ALIGN_DOOR_RHS,
	ANIM_STD_CAR_ALIGNHI_DOOR_RHS,
	ANIM_STD_CAR_OPEN_DOOR_RHS,
	ANIM_STD_CARDOOR_LOCKED_RHS,
	ANIM_STD_CAR_PULL_OUT_PED_RHS,
	ANIM_STD_CAR_PULL_OUT_PED_LO_RHS,
	// 91
	ANIM_STD_CAR_GET_IN_RHS,
	ANIM_STD_CAR_GET_IN_LO_RHS,
	ANIM_STD_CAR_CLOSE_DOOR_RHS,
	ANIM_STD_CAR_CLOSE_DOOR_LO_RHS,
	ANIM_STD_CAR_SHUFFLE_RHS,
	ANIM_STD_CAR_SHUFFLE_LO_RHS,
	// 97
	ANIM_STD_CAR_SIT,
	ANIM_STD_CAR_SIT_LO,
	ANIM_STD_CAR_SIT_P,
	ANIM_STD_CAR_SIT_P_LO,
	ANIM_STD_CAR_DRIVE_LEFT,
	ANIM_STD_CAR_DRIVE_RIGHT,
	ANIM_STD_CAR_DRIVE_LEFT_LO,
	ANIM_STD_CAR_DRIVE_RIGHT_LO,
	// 105
	ANIM_STD_CAR_DRIVEBY_LEFT,
	ANIM_STD_CAR_DRIVEBY_RIGHT,
	ANIM_STD_CAR_DRIVEBY_LEFT_LO,
	ANIM_STD_CAR_DRIVEBY_RIGHT_LO,
	ANIM_STD_CAR_LOOKBEHIND,
	ANIM_STD_BOAT_DRIVE,
	ANIM_STD_BOAT_DRIVE_LEFT,
	ANIM_STD_BOAT_DRIVE_RIGHT,
	ANIM_STD_BOAT_LOOKBEHIND, // 110
	// 114
	ANIM_STD_BIKE_PICKUP_LHS,
	ANIM_STD_BIKE_PICKUP_RHS,
	ANIM_STD_BIKE_PULLUP_LHS,
	ANIM_STD_BIKE_PULLUP_RHS,
	ANIM_STD_BIKE_ELBOW_LHS,
	ANIM_STD_BIKE_ELBOW_RHS,
	ANIM_STD_BIKE_FALLOFF,
	ANIM_STD_BIKE_FALLBACK,
	// 122
	ANIM_STD_GETOUT_RHS,
	ANIM_STD_GETOUT_LO_RHS,
	ANIM_STD_CAR_CLOSE_RHS,
	ANIM_STD_CAR_HOOKERTALK,
	ANIM_STD_TRAIN_GETIN,
	ANIM_STD_TRAIN_GETOUT,
	ANIM_STD_CRAWLOUT_LHS,
	ANIM_STD_CRAWLOUT_RHS,
	ANIM_STD_ROLLOUT_LHS,
	ANIM_STD_ROLLOUT_RHS,
	// 132
	ANIM_STD_GET_UP,
	ANIM_STD_GET_UP_LEFT,
	ANIM_STD_GET_UP_RIGHT,
	ANIM_STD_GET_UP_FRONT,
	ANIM_STD_JUMP_LAUNCH,
	ANIM_STD_JUMP_GLIDE,
	ANIM_STD_JUMP_LAND,
	// 139
	ANIM_STD_FALL,
	ANIM_STD_FALL_GLIDE,
	ANIM_STD_FALL_LAND,
	ANIM_STD_FALL_COLLAPSE,
	ANIM_STD_FALL_ONBACK,
	ANIM_STD_FALL_ONFRONT,
	ANIM_STD_EVADE_STEP,
	ANIM_STD_EVADE_DIVE,
	ANIM_STD_COMMANDO_ROLL, // 147, new in LCS
	// 148 ok; ANIM_STD_RBLOCK_SHOOT of LCS is gone
	ANIM_STD_XPRESS_SCRATCH,
	ANIM_STD_ROADCROSS,
	ANIM_STD_TURN180,
	ANIM_STD_ARREST,
	ANIM_STD_DROWN,
	ANIM_STD_DUCK_DOWN,
	ANIM_STD_DUCK_LOW,
	ANIM_STD_DUCK_WEAPON,
	// 156 ok
	ANIM_STD_HANDSUP,
	ANIM_STD_HANDSCOWER,
	ANIM_STD_PARTIAL_FUCKU,
	ANIM_STD_PHONE_IN,
	ANIM_STD_PHONE_OUT,
	ANIM_STD_PHONE_TALK,
	ANIM_STD_SEAT_DOWN,
	ANIM_STD_SEAT_UP,
	ANIM_STD_SEAT_IDLE,
	ANIM_STD_SEAT_RVRS,
	ANIM_STD_ATM,
	ANIM_STD_ABSEIL,
	ANIM_STD_168,
	ANIM_STD_169,
	ANIM_STD_170,
	ANIM_STD_171,
	ANIM_STD_172, // new; 172: aiming (AimGun)
	ANIM_STD_NUM, // 173 ok
	// 174 ok
	ANIM_STD_VAN_OPEN_DOOR_REAR_LHS,
	ANIM_STD_VAN_GET_IN_REAR_LHS,
	ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS,
	ANIM_STD_VAN_GET_OUT_REAR_LHS,
	ANIM_STD_VAN_OPEN_DOOR_REAR_RHS,
	ANIM_STD_VAN_GET_IN_REAR_RHS,
	ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS,
	ANIM_STD_VAN_GET_OUT_REAR_RHS,
	// 182 ok
	ANIM_STD_COACH_OPEN_LHS,
	ANIM_STD_COACH_OPEN_RHS,
	ANIM_STD_COACH_GET_IN_LHS,
	ANIM_STD_COACH_GET_IN_RHS,
	ANIM_STD_COACH_GET_OUT_LHS,
	// 187 ok
	ANIM_BIKE_RIDE,
	ANIM_BIKE_READY,
	ANIM_BIKE_LEFT,
	ANIM_BIKE_RIGHT,
	ANIM_BIKE_LEANB,
	ANIM_BIKE_LEANF,
	ANIM_BIKE_WALKBACK,
	ANIM_BIKE_JUMPON_LHS,
	ANIM_BIKE_JUMPON_RHS,
	ANIM_BIKE_KICK,
	ANIM_BIKE_HIT,
	// 198 ok
	ANIM_BIKE_GETOFF_LHS,
	ANIM_BIKE_GETOFF_RHS,
	ANIM_BIKE_GETOFF_BACK,
	ANIM_BIKE_DRIVEBY_LHS,
	ANIM_BIKE_DRIVEBY_RHS,
	ANIM_BIKE_DRIVEBY_FORWARD,
	ANIM_BIKE_RIDE_P,
	ANIM_205,
	ANIM_206,
	ANIM_207,
	ANIM_208,
	ANIM_209,
	ANIM_210,
	ANIM_211,
	ANIM_212,
	ANIM_213, // new
	ANIM_ATTACK_1,
	ANIM_ATTACK_2,
	ANIM_ATTACK_EXTRA1,
	ANIM_ATTACK_EXTRA2,
	ANIM_ATTACK_3, // 214 ok
	ANIM_WEAPON_FIRE = ANIM_ATTACK_1,
	ANIM_WEAPON_CROUCHFIRE,
	ANIM_WEAPON_FIRE_2ND = ANIM_WEAPON_CROUCHFIRE,
	ANIM_WEAPON_RELOAD,
	ANIM_WEAPON_CROUCHRELOAD,
	ANIM_WEAPON_FIRE_3RD,
	ANIM_THROWABLE_THROW = ANIM_ATTACK_1,
	ANIM_THROWABLE_THROWU,
	ANIM_THROWABLE_START_THROW,
	ANIM_MELEE_ATTACK = ANIM_ATTACK_1,
	ANIM_MELEE_ATTACK_2ND,
	ANIM_MELEE_ATTACK_START,
	ANIM_MELEE_IDLE_FIGHTMODE,
	ANIM_MELEE_ATTACK_FINISH,
	ANIM_SUNBATHE_IDLE,
	ANIM_SUNBATHE_DOWN,
	ANIM_SUNBATHE_UP,
	ANIM_SUNBATHE_ESCAPE,
	ANIM_MEDIC_CPR, // 219 ok
	ANIM_PLAYER_IDLE1,
	ANIM_PLAYER_IDLE2,
	ANIM_PLAYER_IDLE3,
	ANIM_PLAYER_IDLE4, // 224
	// 228 ok (CPed::Wait); the riot animations and their group are gone
	ANIM_STRIP_A,
	ANIM_STRIP_B,
	ANIM_STRIP_C,
	ANIM_STRIP_D,
	ANIM_STRIP_E,
	ANIM_STRIP_F,
	ANIM_STRIP_G,
	// 235 to 249: a ped aims out of a vehicle (PedVehicleAim.cpp), names ours. RHS and LHS: where the ped sits; then
	// where the gun points 235
	ANIM_VEHICLEAIM_RHS_START,
	ANIM_VEHICLEAIM_RHS_RIGHT,
	ANIM_VEHICLEAIM_RHS_LEFT,
	ANIM_VEHICLEAIM_RHS_TOLEFT_BACK,
	ANIM_VEHICLEAIM_RHS_TORIGHT_BACK,
	ANIM_VEHICLEAIM_RHS_TOLEFT_FRONT,
	ANIM_VEHICLEAIM_RHS_TORIGHT_FRONT,
	// 242
	ANIM_VEHICLEAIM_LHS_START,
	ANIM_VEHICLEAIM_LHS_LEFT,
	ANIM_VEHICLEAIM_LHS_RIGHT,
	ANIM_VEHICLEAIM_LHS_TORIGHT_BACK,
	ANIM_VEHICLEAIM_LHS_TOLEFT_BACK,
	ANIM_VEHICLEAIM_LHS_TORIGHT_FRONT,
	ANIM_VEHICLEAIM_LHS_TOLEFT_FRONT,
	ANIM_VEHICLEAIM_QUAD, // 249
	ANIM_SWIM_IDLE = 250,
	ANIM_SWIM_WALK,
	ANIM_SWIM_RUN,
	ANIM_SWIM_RUNFAST,
	ANIM_SWIM_RUNSTOP1,
	ANIM_SWIM_RUNSTOP2,
	ANIM_SWIM_STARTWALK,
	// 257 to 261: out of the water (0x211B58), names ours
	ANIM_SWIM_CLIMB_HOLD,
	ANIM_SWIM_CLIMB_PULLUP,
	ANIM_SWIM_CLIMB_KNEE,
	ANIM_SWIM_CLIMB_STANDUP,
	ANIM_SWIM_CLIMB_MISSED,
	// 250 to 256 ok: 0x215560 gives them for ANIM_STD_IDLE, WALK, RUN .. in the water; up to 260 (0x2153D0)
};
enum AssocGroupId {
	ASSOCGRP_STD,
	ASSOCGRP_VAN,
	ASSOCGRP_COACH,
	ASSOCGRP_BIKE_STANDARD,
	ASSOCGRP_BIKE_VESPA,
	ASSOCGRP_BIKE_HARLEY,
	ASSOCGRP_BIKE_DIRT,
	// 7
	ASSOCGRP_UNARMED,
	ASSOCGRP_SCREWDRIVER,
	ASSOCGRP_KNIFE,
	ASSOCGRP_BASEBALLBAT,
	ASSOCGRP_GOLFCLUB,
	ASSOCGRP_CHAINSAW,
	ASSOCGRP_PYTHON,
	ASSOCGRP_COLT,
	ASSOCGRP_SHOTGUN,
	ASSOCGRP_BUDDY,
	ASSOCGRP_TEC,
	ASSOCGRP_UZI,
	ASSOCGRP_RIFLE,
	ASSOCGRP_M60,
	ASSOCGRP_SNIPER,
	ASSOCGRP_THROW,
	ASSOCGRP_FLAMETHROWER,
	ASSOCGRP_ROCKETLAUNCHER, // 24, new in LCS
	// 25, 26, 28 ok (strip, CPed::Wait); one group less than LCS before ASSOCGRP_PLAYER
	ASSOCGRP_SUNBATHE,
	ASSOCGRP_MEDIC,
	ASSOCGRP_PLAYER_IDLE,
	ASSOCGRP_STRIP,
	ASSOCGRP_29,
	// 30 ok (CPlayerPed::ProcessAnimGroups)
	ASSOCGRP_PLAYER,
	ASSOCGRP_PLAYERROCKET,
	ASSOCGRP_PLAYER1ARMED,
	ASSOCGRP_PLAYER2ARMED,
	ASSOCGRP_PLAYERBBBAT,
	ASSOCGRP_AICHAINSAW, // 35
	// 36; ASSOCGRP_WOMAN 44 and ASSOCGRP_SEXYWOMAN 47 ok
	ASSOCGRP_PLAYERCHAINSAW,
	ASSOCGRP_SHUFFLE,
	ASSOCGRP_OLD,
	ASSOCGRP_GANG1,
	ASSOCGRP_GANG2,
	ASSOCGRP_FAT,
	ASSOCGRP_OLDFAT,
	ASSOCGRP_JOGGER,
	ASSOCGRP_WOMAN,
	ASSOCGRP_WOMANSHOP,
	ASSOCGRP_BUSYWOMAN,
	ASSOCGRP_SEXYWOMAN,
	ASSOCGRP_FATWOMAN,
	ASSOCGRP_OLDWOMAN,
	ASSOCGRP_JOGWOMAN,
	ASSOCGRP_PANICCHUNKY,
	ASSOCGRP_SKATE,
	// 53
	ASSOCGRP_PLAYERBACK,
	ASSOCGRP_PLAYERLEFT,
	ASSOCGRP_PLAYERRIGHT,
	ASSOCGRP_ROCKETBACK,
	ASSOCGRP_ROCKETLEFT,
	ASSOCGRP_ROCKETRIGHT,
	ASSOCGRP_VEHICLEAIM, // 59 ok, name ours: animations 235 to 249
	ASSOCGRP_SWIM // 60 ok, name ours: animations 250 to 260, played in the water (0x215560)
};
enum {
	ASSOC_RUNNING = 1,
	ASSOC_REPEAT = 2,
	ASSOC_DELETEFADEDOUT = 4,
	ASSOC_FADEOUTWHENDONE = 8,
	ASSOC_PARTIAL = 0x10,
	ASSOC_MOVEMENT = 0x20,
	ASSOC_HAS_TRANSLATION = 0x40,
	ASSOC_HAS_X_TRANSLATION = 0x80,
	ASSOC_WALK = 0x100,
	ASSOC_IDLE = 0x200,
	ASSOC_NOWALK = 0x400,
	ASSOC_BLOCK = 0x800,
	ASSOC_FRONTAL = 0x1000,
	ASSOC_DRIVING = 0x2000,
	// new in VCS, name ours: asked for by CPed::IsPlayingAirAnim (0x202D28), which SetInTheAir and SetLanding use
	ASSOC_AIR = 0x4000,
	// new in VCS, name ours: every node plays the sequence of the bone on the other side, turned over
	ASSOC_MIRRORED = 0x8000,
	ASSOC_SWIM = 0x40000, // new in VCS, name ours: set for all animations of the group ASSOCGRP_SWIM
	// new in VCS, name ours: CAnimManager::BlendAnimation neither fades it out nor lets it fade out others
	ASSOC_INDEPENDENT = 0x100000
};
class CVector2D;
struct RslQuat {
	RslV3 imag;
	float real;
};
#ifndef LCS_LIBRW
// size 0x24, rotation at 0x8 ok, translation at 0x18 ok
struct RslTAnimInterpFrame {
	RslTAnimInterpFrame *prev;
	float time;
	RslQuat q;
	RslV3 t;
};
// size 0x14, 0x4.. ok
struct RslTAnimAnimation {
	int32 unk_0, numFrames, flags;
	float duration;
	RslTAnimInterpFrame *frames;
};
typedef RslTAnimInterpFrame RslTAnimKeyFrame; // a frame of RslTAnimAnimation, name ours
inline RslTAnimKeyFrame *
RslTAnimAnimationGetFrames(RslTAnimAnimation *anim)
{
	return anim->frames;
}
#else
struct RslTAnimInterpFrame {
	rw::HAnimKeyFrame *keyFrame1, *keyFrame2;
	RslQuat q;
	RslV3 t;
}; // rw::HAnimInterpFrame
struct RslTAnimKeyFrame {
	rw::HAnimKeyFrame *prev;
	float time;
	RslQuat q;
	RslV3 t;
}; // rw::HAnimKeyFrame
inline RslTAnimKeyFrame *
RslTAnimAnimationGetFrames(RslTAnimAnimation *anim)
{
	return (RslTAnimKeyFrame *)anim->keyframes;
}
#endif
enum RslTAnimTreeFlag { rslTANIM_NOMATRICES = 2 }; // name ours
class CVector;
class CVector2D;
struct AnimBlendNodeData { // size 0x18
	enum {
		IGNORE_ROTATION = 2,
		IGNORE_TRANSLATION = 4,
		VELOCITY_EXTRACTION = 8,
		VELOCITY_EXTRACTION_3D = 0x10,
		OFFSCREEN = 0x20
	};
	uint8 flag; // 0x0 ok
	RslV3 resetPos; // 0x4
	union {
		RslTAnimInterpFrame *hanimFrame;
		RslNode *node;
	}; // 0x10 ok
	int32 nodeID; // 0x14 ok
};
class CAnimBlendSequence;
class CAnimBlendTree {
public: // size 0x28 (the hierarchy of Vice City; LCS 0x24)
	CAnimBlendSequence *sequences; // 0x00 ok
	char name[0x18]; // 0x04 ok, strncpy with 24
	int16 numSequences; // 0x1C ok
	int16 unk_1E;
	float totalLength; // 0x20 ok
	int32 unk_24; // new
	void Shutdown();
	void SetName(const char *name);
	void CalcTotalTime();
	void RemoveQuaternionFlips();
	void RemoveAnimSequences();
};
struct CAnimBlendLink {
	CAnimBlendLink *next, *prev;
};
struct CAnimBlendElementGroupData { // size 0x14, after CAnimBlendClumpData of Vice City
	CAnimBlendLink link; // 0x0
	int32 numNodes;  // 0x8
	union {
		CVector *velocity3d;
		CVector2D *velocity2d;
	}; // 0xC ok
	AnimBlendNodeData *nodes; // 0x10 ok
	// name ours
	void PrependLink(CAnimBlendLink *l)
	{
		if (link.next)
			link.next->prev = l;
		l->next = link.next;
		l->prev = &link;
		link.next = l;
	}
	CAnimBlendElementGroupData(); // 0x337D88
	~CAnimBlendElementGroupData();
	void SetNumberOfBones(int32 n);
	void ForAllNodes(void (*callback)(AnimBlendNodeData *, void *), void *arg);
};
class CAnimBlendNode;
struct CAnimBlock;
class CAnimBlendAssociation {
public: // size 0x44
	CAnimBlendAssociation *next, *prev; // 0x00
	union {
		int32 flags; // 0x08
		struct {
			uint8 : 7; // the same size as bool: else compilers for Windows put the next one behind it
			bool bHasXTranslation : 1;
		};
	};
	float timeStep;  // 0x0C ok
	float blendAmount; // 0x10 ok
	int32 unk_14;  // 0x14, set to 0 by the constructors
	int32 numNodes;  // 0x18 ok
	CAnimBlendNode *nodes; // 0x1C ok
	CAnimBlendTree *hierarchy; // 0x20 ok
	float blendDelta; // 0x24 ok
	float currentTime; // 0x28 ok
	float speed;  // 0x2C ok
	int16 animId;  // 0x30 ok
	int16 GetAnimId() const { return animId; } // name ours; keeps separate compares apart (CPed::PlayFootSteps)
	int16 groupId;  // 0x32 ok, CAnimBlendAssocGroup::CreateAssociations
	int32 callbackType; // 0x34 ok, 1 = finish, 2 = delete
	void (*callback)(CAnimBlendAssociation *, void *); // 0x38 ok
	void *callbackArg; // 0x3C ok
	int32 unk_40;  // 0x40, 0 in the constructor, 1 in CAnimManager::AddAnimation
	float GetBlendAmount(float weight) { return flags & ASSOC_PARTIAL ? blendAmount : blendAmount * weight; }
	bool IsRunning() { return !!(flags & ASSOC_RUNNING); }
	bool IsRepeating() { return !!(flags & ASSOC_REPEAT); }
	bool IsPartial() { return !!(flags & ASSOC_PARTIAL); }
	// names ours; the shape is proved by the byte reads
	bool IsMirrored()
	{
		if (flags & ASSOC_MIRRORED)
			return true;
		return false;
	}
	bool HasTranslation()
	{
		if (flags & ASSOC_HAS_TRANSLATION)
			return true;
		return false;
	}
	bool HasXTranslation()
	{
		if (flags & ASSOC_HAS_X_TRANSLATION)
			return true;
		return false;
	}
	bool IsMovement() { return !!(flags & ASSOC_MOVEMENT); }
	void SetRun() { flags |= ASSOC_RUNNING; }
	float GetCurrentTime() const { return currentTime; } // name ours
	float GetTotalLength() const { return hierarchy->totalLength; } // name ours
	float GetTimeStep() const { return timeStep; } // name ours
	float GetTimeLeft() { return hierarchy->totalLength - currentTime; }
	float GetProgress() { return currentTime / hierarchy->totalLength; }
	CAnimBlendAssociation();
	CAnimBlendAssociation(CAnimBlendAssociation &other);
	~CAnimBlendAssociation();
	void SetCurrentTime(float time);
	void SyncAnimation(CAnimBlendAssociation *other);
	CAnimBlendNode *GetNode(int32 i);
	void Start(float time);
	void SetDeleteCallback(void (*callback)(CAnimBlendAssociation *, void *), void *arg);
	void SetFinishCallback(void (*callback)(CAnimBlendAssociation *, void *), void *arg);
	void Remove();
	// 18e680, names of the new parameters ours
	void Init(RslElementGroup *group, CAnimBlendTree *hier, bool mirrored, bool useIdleRoot);
	void Init(CAnimBlendAssociation &other);
	void AllocateAnimBlendNodeArray(int32 n);
	void FreeAnimBlendNodeArray();
	void SetBlend(float amount, float delta)
	{
		blendAmount = amount;
		blendDelta = delta;
	} // inline in the original
	bool UpdateTime(float timeDelta, float relSpeed);
	bool UpdateBlend(float timeDelta);
	void SetBlendDelta(float delta) { blendDelta = delta; }
	void SetFlags(int32 f) { flags |= f; }
	uint32 HasFlag(uint32 f) const { return flags & f; } // name ours
	void ClearFlags(int32 f) { flags &= ~f; } // name ours: CPlayerPed::SetRealMoveAnim has the mask as -2 in a register
	void SetAnimId(int32 id) { animId = id; } // names ours; the original reads the words whole
	void SetGroupId(int32 id) { groupId = id; }
};
class CAnimBlendAssocGroup {
public: // size 0x14
	CAnimBlock *animBlock; // 0x00 ok
	CAnimBlendAssociation *assocList; // 0x04 ok
	int32 numAssociations; // 0x08 ok
	int32 firstAnimDesc; // 0x0C ok, index into the animation descriptions of CAnimManager (LCS: the first animation id)
	int32 groupId; // 0x10 ok
	CAnimBlendAssocGroup(); // 0x1CEFB0
	~CAnimBlendAssocGroup(); // 0x1CEFD0, new
	void CreateAssociations(const char *blockName); // 0x1CF188
	// 0x1CF380
	void CreateAssociations(const char *blockName, const char *animNames, const char *nodeNames, int32 stride);
	void CreateAssociations(const char *blockName, RslElementGroup *group, int32 numAssocs);
	void DestroyAssociations();
	int32 GetNumAssociations() const { return numAssociations; }
	CAnimBlendAssociation *GetAnimation(const char *name);
	CAnimBlendAssociation *GetAnimation(uint32 id);
	CAnimBlendAssociation *CopyAnimation(const char *name);
	CAnimBlendAssociation *CopyAnimation(uint32 id);
};
// size 0x30 (LCS 0x28), all ok except the last two
struct CAnimBlock {
	char name[20];
	bool4 isLoaded;
	int16 refCount;
	int32 firstIndex, numAnims;
	void *chunk;
	int32 unk_28, unk_2C;
};
struct RslStream;
// size 0x38, all ok except the second name
struct AnimAssocDesc {
	int32 animId;
	char name[24], unk_1C[24];
	int32 flags;
};
struct AnimAssocDefinition {
	char name[24], blockName[20];
	int32 firstDesc, numAnims;
}; // size 0x34, ok
#define NUM_ANIM_ASSOC_GROUPS 200 // place in the table; the used number is numAssocGroups
#define NUM_ANIM_ASSOC_DESCS 990
// VCS: an object that is made at the first use; all tables come from the resource image
// size 0x10, pointer 0x48F048, CreateInstance 0x46FE00
class CAnimManager : public base::cSingleton<CAnimManager> {
public:
	struct Data { // name ours, size 0x10154 or more
		AnimAssocDefinition assocDefinitions[NUM_ANIM_ASSOC_GROUPS]; // 0x0 ok
		AnimAssocDesc assocDescs[NUM_ANIM_ASSOC_DESCS]; // 0x28A0 ok
		uint32 numAssocGroups; // 0x10130 ok
		int32 unk_10134, unk_10138;
		CAnimBlendTree *trees; // 0x1013C ok
		CAnimBlock *animBlocks; // 0x10140 ok
		int32 numAnimations; // 0x10144
		int32 numAnimBlocks; // 0x10148 ok
		CAnimBlendAssocGroup *assocGroups; // 0x1014C ok
		CAnimBlendSequence *rootSequence; // 0x10150 ok, the first sequence of bone 6 that was set, name ours
	};
	Data *data; // 0xC ok
	void SetData(Data *data); // 0x224D80
	CAnimBlock *GetAnimationBlock(const char *name);
	int32 GetAnimationBlockIndex(const char *name);
	CAnimBlendTree *GetAnimation(const char *name, CAnimBlock *block);
	CAnimBlendTree *GetAnimation(int32 i) { return &data->trees[i]; }
	const char *GetAnimGroupName(AssocGroupId group);
	CAnimBlendAssociation *CreateAnimAssociation(AssocGroupId group, AnimationId anim);
	CAnimBlendAssociation *GetAnimAssociation(AssocGroupId group, AnimationId anim);
	CAnimBlendAssociation *AddAnimation(RslElementGroup *clump, AssocGroupId group, AnimationId anim);
	CAnimBlendAssociation *AddAnimationAndSync(
		RslElementGroup *clump, CAnimBlendAssociation *sync, AssocGroupId group, AnimationId anim);
	CAnimBlendAssociation *BlendAnimation(RslElementGroup *clump, AssocGroupId group, AnimationId anim, float delta);
	void CreateAnimAssocGroups();
	AnimAssocDesc *GetAnimAssocDesc(int32 i) { return &data->assocDescs[i]; } // name ours
	CAnimBlendAssocGroup *GetGroup(int32 id) { return &data->assocGroups[id]; }
	CAnimBlock *GetAnimationBlock(int32 block) { return &data->animBlocks[block]; }
	void LoadAnimBlock(int32 block, void *data, void *chunk);
	void RemoveAnimBlock(int32 block);
	void AddAnimBlockRef(int32 block);
	void RemoveAnimBlockRef(int32 block);
	void RemoveAnimBlockRefWithoutDelete(int32 block);
	int32 GetNumRefsToAnimBlock(int32 block);
	bool IsAnimPlaying(RslElementGroup *clump, AnimationId anim);
};
CAnimBlendAssociation *RslAnimBlendElementGroupGetFirstAssociation(RslElementGroup *group);
CAnimBlendAssociation *RslAnimBlendElementGroupGetFirstAssociation(RslElementGroup *group, uint32 mask);
CAnimBlendAssociation *RslAnimBlendElementGroupGetAssociation(RslElementGroup *group, uint32 id);
CAnimBlendAssociation *RslAnimBlendGetNextAssociation(CAnimBlendAssociation *assoc);
CAnimBlendAssociation *RslAnimBlendGetNextAssociation(CAnimBlendAssociation *assoc, uint32 mask);
void RslAnimBlendElementGroupSetBlendDeltas(RslElementGroup *group, uint32 mask, float delta);
// 0x1786F8, new
void RslAnimBlendElementGroupSetBlendDeltas(RslElementGroup *group, uint32 mask, uint32 exceptMask, float delta);
void RslAnimBlendElementGroupRemoveAssociations(RslElementGroup *group, uint32 mask);
void RslAnimBlendElementGroupRemoveAllAssociations(RslElementGroup *group);
void RslAnimBlendElementGroupInit(RslElementGroup *group);
// the second argument is the key of the name in LCS
AnimBlendNodeData *RslAnimBlendElementGroupFindNode(RslElementGroup *group, const char *name);
AnimBlendNodeData *RslAnimBlendElementGroupFindBone(RslElementGroup *group, uint32 bone);
void RslAnimBlendElementGroupFillNodeArray(RslElementGroup *group, AnimBlendNodeData **nodes);
bool RslAnimBlendElementGroupIsInitialized(RslElementGroup *group);
enum RslOpCombineType { rslCOMBINEREPLACE, rslCOMBINEPRECONCAT, rslCOMBINEPOSTCONCAT };
RslMatrix *RslMatrixTransform(RslMatrix *matrix, const RslMatrix *transform, RslOpCombineType op);
RslQuat *RslQuatRotate(RslQuat *quat, const RslV3 *axis, float angle, RslOpCombineType op);
void RslQuatConvertToMatrix(const RslQuat *quat, RslMatrix *matrix);
RslMatrix *RslMatrixCreate();
RslMatrix *RslMatrixTransform(RslMatrix *matrix, const RslMatrix *transform, RslOpCombineType op);
int32 RslTAnimIDGetIndex(RslTAnimTree *tree, int32 id);
RslMatrix *RslTAnimTreeGetMatrixArray(RslTAnimTree *tree);
enum RslStreamType { rslSTREAMFILENAME = 2 };
enum RslStreamAccessType { rslSTREAMREAD = 1 };
RslStream *RslStreamOpen(RslStreamType type, RslStreamAccessType access, const void *data);
bool RslStreamClose(RslStream *stream, void *data);
RslStream *RslStreamSkip(RslStream *stream, uint32 offset);
uint32 RslStreamRead(RslStream *stream, void *buf, uint32 len);
