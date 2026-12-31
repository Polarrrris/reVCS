// Animation ids, groups, CAnimBlendAssociation and CAnimManager. Ids and flags read from the table at 0x399A68 (names
// of the animations in the game's data in comments where they differ from Vice City)
#pragma once
#include "rsl.h"
#include "singleton.h"
// Numbers of VCS, from the constants of the calls in the original (Ped, PlayerPed, PedAI, CopPed, EmergencyPed) and the
// jump table of CAutomobile::ProcessOpenDoor (0x49B220). Names without a proof carry their number
enum AnimationId {
	ANIM_STD_JAW_STILL,
	ANIM_NONE = ANIM_STD_JAW_STILL, // where a weapon has no such animation
	ANIM_STD_JAW_TEST, // new
	// 2 ok
	ANIM_STD_WALK,
	ANIM_STD_WALK_BACK /* new */,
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
	ANIM_STD_FIGHT_2IDLE,
	ANIM_STD_FIGHT_UPPERCUT,
	ANIM_STD_FIGHT_FRONTKICK,
	ANIM_STD_FIGHT_ROUNDHOUSE,
	ANIM_STD_HIT_LHOOK,
	ANIM_STD_HIT_RHOOK,
	ANIM_STD_HIT_UPPERCUT,
	ANIM_STD_HIT_HEADBUTT,
	ANIM_STD_HIT_FRONTKICK,
	ANIM_STD_HIT_ROUNDHOUSE,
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
	ANIM_STD_CAR_JUMP_IN_LHS,
	ANIM_STD_CAR_JUMP_IN_RHS,
	ANIM_STD_ATV_JUMP_OUT_LHS,
	ANIM_STD_ATV_JUMP_OUT_RHS /* new */,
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
	ANIM_STD_GET_UP_FAST,
	ANIM_STD_KO_SKID_FRONT,
	ANIM_STD_FIGHT_IDLE_PARTIAL,
	ANIM_STD_WEAPON_AIM,
	ANIM_STD_AI_COLT_FIRE, // new; 172: aiming (AimGun)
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
	ANIM_BMX_BUNNYHOP,
	ANIM_BMX_PEDAL,
	ANIM_BMX_SPRINT,
	ANIM_JETSKI_ON_LHS,
	ANIM_JETSKI_ON_RHS,
	ANIM_JETSKI_BACK,
	ANIM_JETSKI_READY,
	ANIM_JETSKI_GETOFF_LHS,
	ANIM_JETSKI_GETOFF_RHS, // new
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
	// 235 to 249: a ped aims out of a vehicle (Ped.cpp), names ours. RHS and LHS: where the ped sits; then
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
	ANIM_SWIM_JUMP_IDLE, // 262, the last of the group ASSOCGRP_SWIM
	// fight, from 263
	ANIM_FIGHT_GRAB,
	ANIM_FIGHT_GRAB_IDLE,
	ANIM_FIGHT_GRABBED,
	ANIM_FIGHT_GRABBED_BUTT,
	ANIM_FIGHT_GRABBED_IDLE,
	ANIM_FIGHT_SHOVE,
	ANIM_FIGHT_SHOVED,
	ANIM_FIGHT_SHUFFLE_BWD,
	ANIM_FIGHT_SHUFFLE_FWD,
	ANIM_FIGHT_SHUFFLE_LEFT,
	ANIM_FIGHT_SHUFFLE_RIGHT,
	ANIM_FIGHT_FLOOR_STOMP,
	ANIM_FIGHT_FLOOR_STILL,
	ANIM_FIGHT_SFE_BWD_W,
	ANIM_FIGHT_SFE_FWD_W,
	ANIM_FIGHT_SFE_LEFT_W,
	ANIM_FIGHT_SFE_RIGHT_W,
	ANIM_FIGHT_SFE_BWD_CS,
	ANIM_FIGHT_SFE_FWD_CS,
	ANIM_FIGHT_SFE_LEFT_CS,
	ANIM_FIGHT_SFE_RIGHT_CS,
	ANIM_FIGHT_BAT_SWEEP,
	ANIM_FIGHT_BLOCK,
	ANIM_FIGHT_BLOCK_HIT,
	ANIM_FIGHT_GRAB_JAB,
	ANIM_FIGHT_GRABBED_JAB,
	ANIM_FIGHT_GRAB_STOM,
	ANIM_FIGHT_GRABBED_STOM,
	ANIM_FIGHT_SHOVE_RE,
	ANIM_FIGHT_SHOVED_FALL,
	ANIM_FIGHT_SHOVED_END,
	ANIM_FIGHT_GRABBED_STRUG,
	ANIM_FIGHT_GRAB_BREAK,
	ANIM_FIGHT_GRABBED_BREAK,
	ANIM_FIGHT_GRAB_KO,
	ANIM_FIGHT_GRABBED_KO,
	ANIM_FIGHT_GRAB_KO_RE,
	ANIM_FIGHT_GRABBED_KO_RE,
	ANIM_FIGHT_GRAB_FWD,
	ANIM_FIGHT_GRABBED_FWD,
	ANIM_FIGHT_HIT_LEFT,
	ANIM_FIGHT_RFRONT_KICK,
	ANIM_FIGHT_LHOOK,
	ANIM_FIGHT_RCROSS,
	ANIM_FIGHT_LJAB,
	ANIM_FIGHT_GRB_IDL,
	ANIM_FIGHT_GRBD_IDL,
	ANIM_FIGHT_GRB_R_END,
	ANIM_FIGHT_GRBD_R_END,
	ANIM_FIGHT_GRB_SNAP,
	ANIM_FIGHT_GRBD_R_SNAP,
	ANIM_FIGHT_GRB_R,
	ANIM_FIGHT_FLR_ID,
	ANIM_FIGHT_FLR_UP,
	ANIM_FIGHT_FLR_UP_RE,
	ANIM_FIGHT_ID_2_FLR,
	ANIM_FIGHT_RUN_PUNCH,
	ANIM_FIGHT_FLR_PCHR,
	ANIM_FIGHT_FLR_PCHL,
	ANIM_FIGHT_GRB_R_ESC,
	ANIM_FIGHT_GRBD_R_ESC,
	ANIM_FIGHT_GRB_R_HI,
	ANIM_FIGHT_GRBD_R_HI,
	ANIM_FIGHT_GRB_R_LO,
	ANIM_FIGHT_GRBD_R_LO,
	ANIM_FIGHT_FLR_RET,
	ANIM_FIGHT_GRB_R_KNEE,
	ANIM_FIGHT_GRBD_R_KNEE,
	// JER_92, from 331
	ANIM_BOAT_FIX,
	// UMB_4, from 332
	ANIM_UMB_4_BOX_CARRY_F,
	ANIM_UMB_4_BOX_CARRY,
	ANIM_UMB_4_BOX_CARRY_S,
	ANIM_UMB_4_BOX_PICKUP,
	ANIM_UMB_4_BOX_PUSH,
	// LOU_A3, from 337
	ANIM_LOU_A3_BUZZER,
	ANIM_LOU_A3_LISTEN,
	ANIM_LOU_A3_TALK,
	// EMP, from 340
	ANIM_EMP_BAR_CLEAN,
	ANIM_EMP_BAR_IDLE,
	ANIM_EMP_BAR_LOOK,
	ANIM_EMP_GANG_CROSS_IDLE,
	ANIM_EMP_GANG_IDLE,
	ANIM_EMP_GANG_SCRATCH,
	ANIM_EMP_JAN_SMOKE,
	ANIM_EMP_STRIP_DANCE1,
	ANIM_EMP_STRIP_DANCE2,
	ANIM_EMP_PROS_IDLE,
	ANIM_EMP_PROS_PREEN,
	// BRY_B3, from 351
	ANIM_BRY_B3_UNTIE,
	ANIM_BRY_B3_UNTIED,
	ANIM_BRY_B3_STAND,
	ANIM_BRY_B3_DRAG,
	ANIM_BRY_B3_DRAGGED,
	// LAN_B4, from 356
	ANIM_LAN_B4_CHAIR_TIED,
	ANIM_LAN_B4_CHAIR_TK,
	// LAN_C4, from 358
	ANIM_LAN_C4_HELI_COWER,
	ANIM_LAN_C4_ANTENNA,
	ANIM_LAN_C4_BUG,
	// LAN_C7, from 361
	ANIM_LAN_C7_FONE_LIS,
	ANIM_LAN_C7_FONE_TK,
	ANIM_LAN_C7_SOFA_HANG,
	ANIM_LAN_C7_SOFA_SLEEP,
	ANIM_LAN_C7_SOFA_TALK,
	ANIM_LAN_C7_CAR_HURT,
	// LAN_C9, from 367
	ANIM_LAN_C9_HELI_WAVE,
	ANIM_LAN_C9_PAGER_TK,
	ANIM_LAN_C9_PAGER_ANS,
	// MEN_C1, from 370
	ANIM_MEN_C1_COVER_UP,
	// GEN, from 371
	ANIM_SUNBATHE,
	ANIM_SUNBATHE_SIT,
	ANIM_SUNBATHE_STAND,
	ANIM_SUNBATHE_TO_SIT,
	// golf, from 375
	ANIM_GOLF_IDLE,
	ANIM_GOLF_READY,
	ANIM_GOLF_SWING,
	ANIM_GOLF_WAIT,
	ANIM_GOLF_BAD,
	// UMB_B4, from 380
	ANIM_UMB_B4_KISS,
	ANIM_UMB_B4_NO_KISS,
	// REN_C6, from 382
	ANIM_REN_C6_LOOK,
	ANIM_REN_C6_SQUAT,
	ANIM_REN_C6_YELL,
	// OJ, from 385
	ANIM_OJ_SWIM_WAVE,
	ANIM_OJ_RESCUE_PED,
	ANIM_OJ_HELI_WAVE,
	// JER_A3, from 388
	ANIM_JER_A3_FEM_COWER,
	// CARRY, from 389
	ANIM_CARRY_CASE,
	ANIM_CARRY_CASE_2,
	// DIA_C4, from 391
	ANIM_DIA_C4_SAT_IDLE,
	ANIM_DIA_C4_TK_IDLE,
	// REN_C1, from 393
	ANIM_REN_C1_CAM_MID,
	ANIM_REN_C1_CAML,
	ANIM_REN_C1_CAMR,
	// GON_C3, from 396
	ANIM_GON_C3_SAT,
	ANIM_GON_C3_SNORT,
	ANIM_GON_C3_SNORT_ID,
	// INJURED_PED, from 399
	ANIM_PED_FLOOR_HURT,
	ANIM_PED_FLOOR_DIE,
	ANIM_PED_FLOOR_RECOVER,
	// JER_A1, from 402
	ANIM_JER_A1_WAVE,
	ANIM_JER_A1_COWER,
	ANIM_JER_A1_DIVE,
	// AMB_LS, from 405
	ANIM_AMB_LS_THW_FLOAT,
	ANIM_AMB_LS_FLOAT,
	ANIM_AMB_LS_THW_FLOATL,
	// JER_A2, from 408
	ANIM_JER_A2_SMOKE,
	ANIM_JER_A2_IDLE,
	ANIM_JER_A2_CAR_LEAN,
	ANIM_JER_A2_RUMMAGE,
	// heli, from 412
	ANIM_HELI_BAIL,
	ANIM_HELI_AIM,
	ANIM_HELI_HOLD,
	// pc_conc, from 415
	ANIM_CONC_PHIL,
	ANIM_CONC_PHIL_LIPSYNC,
	// Ren_c3, from 417
	ANIM_REN_C3_HELI_WALK,
	// Intro, from 418
	ANIM_INTRO_POINT,
	// PHI_A1, from 419
	ANIM_PHI_A1_TRUCKLEAN,
	ANIM_PHI_A1_YEEHA,
	// PHI_A2, from 421
	ANIM_PHI_A2_STANCE,
	ANIM_PHI_A2_LYING,
	ANIM_PHI_A2_LOOKBACK,
	ANIM_PHI_A2_LOOKDOWN,
	// PHI_A3, from 425
	ANIM_PHI_A3_TRUCKLEAN,
	ANIM_PHI_A3_HEADNOD,
	// JER_A1, from 427
	ANIM_JER_A1_LOOKUP,
	ANIM_JER_A1_HANDS_J,
	ANIM_JER_A1_HANDS_V,
	// MAR_A1, from 430
	ANIM_MAR_A1_LOOK_RIGHT,
	ANIM_MAR_A1_LOOK_LEFT,
	// MAR_A3, from 432
	ANIM_MAR_A3_LK_L_DWN,
	ANIM_MAR_A3_ABOUTFACE,
	// MAR_A4, from 434
	ANIM_MAR_A4_POSTLEAN,
	ANIM_MAR_A4_HEADNOD,
	ANIM_MAR_A4_OVERSHOULDER,
	ANIM_MAR_A4_LOOKBACK,
	// MAR_A5, from 438
	ANIM_MAR_A5_HOOKERSTANCE,
	// LOU_A2, from 439
	ANIM_LOU_A2_OV_SHLDR_L,
	ANIM_LOU_A2_OV_SHLDR_R,
	ANIM_LOU_A2_GET_SOME,
	ANIM_LOU_A2_LK_R_RET,
	// LOU_A3, from 443
	ANIM_LOU_A3_LK_AROUND,
	ANIM_LOU_A3_JUMP_READY,
	ANIM_LOU_A3_TRUK_LK_BK,
	ANIM_LOU_A3_LYING,
	// LOU_A4, from 447
	ANIM_LOU_A4_SIT_LOOKUP,
	ANIM_LOU_A4_STAND,
	// UMB_B1, from 449
	ANIM_UMB_B1_CARLEAN,
	ANIM_UMB_B1_GESTURE,
	// UMB_B4, from 451
	ANIM_UMB_B4_ABOUTFACE,
	ANIM_UMB_B4_OV_SHLDR,
	// UMB_B4, from 453
	ANIM_UMB_B4_MT_ARMS,
	ANIM_UMB_B4_MT_URGH,
	ANIM_UMB_B4_MT_LAUGH,
	ANIM_UMB_B4_MT_MAC_LK,
	ANIM_UMB_B4_MT_ARMS_PT,
	// LOU_B1, from 458
	ANIM_LOU_B1_INTCOM,
	ANIM_LOU_B1_INTCOM_SPK,
	ANIM_LOU_B1_POINT,
	// LOU_B2, from 461
	ANIM_LOU_B2_SIT_HD_HDS,
	ANIM_LOU_B2_SIT_LK_UP,
	ANIM_LOU_B2_SIT_LK_DWN,
	ANIM_LOU_B2_VC_LK_DWN,
	ANIM_LOU_B2_SIT_LK_DN2,
	// BRY_B1, from 466
	ANIM_BRY_B1_HEADTURN,
	ANIM_BRY_B1_OPENARMS,
	// BRY_B3, from 468
	ANIM_BRY_B3_TIEDSTRUG,
	ANIM_BRY_B3_ARMSFOLD,
	ANIM_BRY_B3_TIEDLKUP,
	ANIM_BRY_B3_STARE,
	ANIM_BRY_B3_LOOKPAST,
	ANIM_BRY_B3_SLAPFIST,
	// BRY_B4, from 474
	ANIM_BRY_B4_STARE,
	ANIM_BRY_B4_TIED_LK_UP,
	// LAN_B1, from 476
	ANIM_LAN_B1_SWAGGER,
	ANIM_LAN_B1_WIN_LEAN,
	ANIM_LAN_B1_CAR_LK_R,
	ANIM_LAN_B1_CAR_LK_L,
	// LAN_B4, from 480
	ANIM_LAN_B4_TIE,
	ANIM_LAN_B4_TIE_LOOK,
	ANIM_LAN_B4_HEADTURN,
	ANIM_LAN_B4_PAT,
	ANIM_LAN_B4_TURNWALK,
	// LAN_B5, from 485
	ANIM_LAN_B5_JANET_SIT,
	ANIM_LAN_B5_SUIT_LOOK,
	ANIM_LAN_B5_SUIT_TURN,
	ANIM_LAN_B5_HEAD_GEST,
	ANIM_LAN_B5_SLUMP,
	ANIM_LAN_B5_PHONE_ANS,
	ANIM_LAN_B5_FONE_IDLE,
	ANIM_LAN_B5_ANGRY,
	// LAN_C2, from 493
	ANIM_LAN_C2_HAND_HEAD,
	ANIM_LAN_C2_SUMMON,
	ANIM_LAN_C2_BOOT_LK,
	// pc_conc, from 496
	ANIM_CONC_PC_LEAD_LOOK,
	ANIM_CONC_PC_LEAD_SM_WAIL,
	ANIM_CONC_PC_LEAD_WAIL,
	ANIM_CONC_PC_LEAD_PLAY,
	ANIM_CONC_PC_BASS_PLAY,
	ANIM_CONC_PC_BASS_WAIT,
	ANIM_CONC_PC_KEY_PLAY,
	ANIM_CONC_PC_KEY_FUNK,
	ANIM_CONC_REN_C7_CUT,
	// LAN_C5, from 505
	ANIM_LAN_C5_BIKE_CHAT,
	// DIA_C3, from 506
	ANIM_DIA_C3_SIT,
	ANIM_DIA_C3_COMMAND,
	// CONVERSE, from 508
	ANIM_CONVERSE_IDLE_ANGRY,
	ANIM_CONVERSE_IDLE_POSITIVE,
	ANIM_CONVERSE_IDLE_NEGATIVE,
	// POSES, from 511
	ANIM_POSE_FA_LEFT,
	ANIM_POSE_FA_MID,
	ANIM_POSE_FA_RIGHT,
	ANIM_POSE_HOE_LEFT,
	ANIM_POSE_HOE_MID,
	ANIM_POSE_HOE_RIGHT,
	ANIM_POSE_HBB_LEFT,
	ANIM_POSE_HBB_MID,
	ANIM_POSE_HBB_RIGHT,
	ANIM_POSE_HIF_LEFT,
	ANIM_POSE_HIF_MID,
	ANIM_POSE_HIF_RIGHT,
	ANIM_POSE_HOH_LEFT,
	ANIM_POSE_HOH_MID,
	ANIM_POSE_HOH_RIGHT,
	ANIM_POSE_LEAN_LEFT,
	ANIM_POSE_LEAN_RIGHT,
	// PARTIALS, from 528
	ANIM_PARTIAL_AGGROIN,
	ANIM_PARTIAL_AGGROMID,
	ANIM_PARTIAL_AGGROOUT,
	ANIM_PARTIAL_BEGIN,
	ANIM_PARTIAL_BEGMID,
	ANIM_PARTIAL_BEGOUT,
	ANIM_PARTIAL_DEFIN,
	ANIM_PARTIAL_DEFMID,
	ANIM_PARTIAL_DEFOUT,
	ANIM_PARTIAL_FIERCEIN,
	ANIM_PARTIAL_FIERCEMID,
	ANIM_PARTIAL_FIERCEOUT,
	ANIM_PARTIAL_HEADLKDWN,
	ANIM_PARTIAL_HEADLKUP,
	ANIM_PARTIAL_HEADLK_L,
	ANIM_PARTIAL_HEADLK_R,
	ANIM_PARTIAL_HEADTILT_L,
	ANIM_PARTIAL_HEADTILT_R,
	ANIM_PARTIAL_PASSTKIN,
	ANIM_PARTIAL_PASSTKMID,
	ANIM_PARTIAL_PASSTKOUT,
	ANIM_PARTIAL_SHRUG,
	ANIM_PARTIAL_BIGSHRUG,
	ANIM_PARTIAL_COMEGETSOME,
	ANIM_PARTIAL_FLICKHDL,
	ANIM_PARTIAL_FLICKHDR,
	ANIM_PARTIAL_HANDTOFHD,
	ANIM_PARTIAL_LAUGH,
	ANIM_PARTIAL_PALMUPBOTH,
	ANIM_PARTIAL_PALMUPR,
	ANIM_PARTIAL_SLAPFIST,
	ANIM_PARTIAL_AGGRESIVE_ALL,
	ANIM_PARTIAL_BEGGING_ALL,
	ANIM_PARTIAL_DEFENSIVE_ALL,
	ANIM_PARTIAL_FIERCE_ALL,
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
	ASSOCGRP_LANCE,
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
	ASSOCGRP_SWIM, // 60 ok, name ours: animations 250 to 260, played in the water (0x215560)
	// from here on named as in the game's own table (AnimAssocDefinition); most belong to one mission
	ASSOCGRP_QUAD, // 61
	ASSOCGRP_BMX,
	ASSOCGRP_FIGHT,
	ASSOCGRP_JER_92,
	ASSOCGRP_UMB_4,
	ASSOCGRP_LOU_A3,
	ASSOCGRP_EMP,
	ASSOCGRP_BRY_B3,
	ASSOCGRP_LAN_B4,
	ASSOCGRP_LAN_C4, // 70
	ASSOCGRP_LAN_C7,
	ASSOCGRP_LAN_C9,
	ASSOCGRP_MEN_C1,
	ASSOCGRP_GEN,
	ASSOCGRP_GOLF,
	ASSOCGRP_UMB_B4,
	ASSOCGRP_REN_C6,
	ASSOCGRP_OJ,
	ASSOCGRP_JER_A3,
	ASSOCGRP_CARRY, // 80
	ASSOCGRP_DIA_C4,
	ASSOCGRP_REN_C1,
	ASSOCGRP_LAN_C1,
	ASSOCGRP_GON_C3,
	ASSOCGRP_INJURED_PED,
	ASSOCGRP_JER_A1,
	ASSOCGRP_AMB_LS,
	ASSOCGRP_JER_A2,
	ASSOCGRP_HELI,
	ASSOCGRP_CONCERT_PHIL, // 90
	ASSOCGRP_REN_C3,
	ASSOCGRP_INTRO,
	ASSOCGRP_PHI_A1,
	ASSOCGRP_PHI_A2,
	ASSOCGRP_PHI_A3,
	ASSOCGRP_JER_A1_2,
	ASSOCGRP_MAR_A1,
	ASSOCGRP_MAR_A3,
	ASSOCGRP_MAR_A4,
	ASSOCGRP_MAR_A5, // 100
	ASSOCGRP_LOU_A2,
	ASSOCGRP_LOU_A3_2,
	ASSOCGRP_LOU_A4,
	ASSOCGRP_UMB_B1,
	ASSOCGRP_UMB_B4_2,
	ASSOCGRP_UMB_B4_3,
	ASSOCGRP_LOU_B1,
	ASSOCGRP_LOU_B2,
	ASSOCGRP_BRY_B1,
	ASSOCGRP_BRY_B3_2, // 110
	ASSOCGRP_BRY_B4,
	ASSOCGRP_LAN_B1,
	ASSOCGRP_LAN_B4_2,
	ASSOCGRP_LAN_B5,
	ASSOCGRP_LAN_C2,
	ASSOCGRP_CONCERT,
	ASSOCGRP_LAN_C5,
	ASSOCGRP_DIA_C3,
	ASSOCGRP_CONVERSE,
	ASSOCGRP_POSES, // 120
	ASSOCGRP_PARTIALS,
	ASSOCGRP_PLAYER_TEC, // 122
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
void RslAnimBlendElementGroupUpdateAnimations(RslElementGroup *group, float timeDelta, bool update);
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
