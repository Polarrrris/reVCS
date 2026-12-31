// CPed. Layout settled for VCS (constructor 0x1ED840, accessors 0x218400 to 0x219770, aligned comparison with LCS):
// CPed 0x900, CPlayerPed 0xD20. The order of the members differs from Vice City and LCS. The fight members of LCS
// (m_curFightMove, m_lastFightMove, m_fightButtonPressure, m_fightState, m_takeAStepAfterAttack) and bInVehicle no
// longer exist. "unk_" members: seen in the constructor or not at all, meaning not proved
#pragma once
#include "physical.h"
#include "pathgrid.h"
#include "fightattackers.h"
#include "pedik.h"
#include "pedtype.h"
#include "weapon.h"
#include "eventlist.h"
#include "crime.h"
#include "playertargets.h"
#include "pedfight.h"
#include "rgba.h"
class CVehicle;
class CObject;
class CFire;
class CAccident;
class CPedAttractor;
class CPad;
enum { ATTACK_IN_PROGRESS, CANT_ATTACK, WATCH_UNTIL_HE_DISAPPEARS };
enum eFormation {
	FORMATION_UNDEFINED,
	FORMATION_REAR,
	FORMATION_REAR_LEFT,
	FORMATION_REAR_RIGHT,
	FORMATION_FRONT_LEFT,
	FORMATION_FRONT_RIGHT,
	FORMATION_LEFT,
	FORMATION_RIGHT,
	FORMATION_FRONT
};
enum FightState { FIGHTSTATE_MOVE_FINISHED = -2, FIGHTSTATE_JUST_ATTACKED, FIGHTSTATE_NO_MOVE, FIGHTSTATE_1 };
enum PedRouteType { PEDROUTE_STOP_WHEN_DONE = 1, PEDROUTE_GO_BACKWARD_WHEN_DONE, PEDROUTE_GO_TO_START_WHEN_DONE };
enum FightMoveHitLevel { HITLEVEL_NULL, HITLEVEL_GROUND, HITLEVEL_LOW, HITLEVEL_MEDIUM, HITLEVEL_HIGH };
enum ePedPieceTypes {
	PEDPIECE_TORSO,
	PEDPIECE_MID,
	PEDPIECE_LEFTARM,
	PEDPIECE_RIGHTARM,
	PEDPIECE_LEFTLEG,
	PEDPIECE_RIGHTLEG,
	PEDPIECE_HEAD
};
enum eWaitState {
	WAITSTATE_FALSE,
	WAITSTATE_TRAFFIC_LIGHTS,
	WAITSTATE_CROSS_ROAD,
	WAITSTATE_CROSS_ROAD_LOOK,
	WAITSTATE_LOOK_PED,
	WAITSTATE_LOOK_SHOP,
	WAITSTATE_LOOK_ACCIDENT,
	WAITSTATE_FACEOFF_GANG,
	WAITSTATE_DOUBLEBACK,
	WAITSTATE_HITWALL,
	WAITSTATE_TURN180,
	WAITSTATE_SURPRISE,
	WAITSTATE_STUCK,
	WAITSTATE_LOOK_ABOUT,
	WAITSTATE_PLAYANIM_DUCK,
	WAITSTATE_PLAYANIM_COWER,
	WAITSTATE_PLAYANIM_TAXI,
	WAITSTATE_PLAYANIM_HANDSUP,
	WAITSTATE_PLAYANIM_HANDSCOWER,
	WAITSTATE_PLAYANIM_CHAT,
	WAITSTATE_FINISH_FLEE,
	WAITSTATE_SIT_DOWN,
	WAITSTATE_SIT_DOWN_RVRS,
	WAITSTATE_SIT_UP,
	WAITSTATE_SIT_IDLE,
	WAITSTATE_USE_ATM,
	WAITSTATE_SUN_BATHE_PRE,
	WAITSTATE_SUN_BATHE_DOWN,
	WAITSTATE_SUN_BATHE_IDLE,
	WAITSTATE_FAST_FALL,
	WAITSTATE_BOMBER,
	WAITSTATE_STRIPPER,
	WAITSTATE_GROUND_ATTACK,
	WAITSTATE_PLAYANIM_HANDSUP_SIMPLE
};
enum eObjective {
	OBJECTIVE_NONE,
	OBJECTIVE_WAIT_ON_FOOT,
	OBJECTIVE_WAIT_ON_FOOT_FOR_COP,
	OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE,
	OBJECTIVE_GUARD_SPOT,
	OBJECTIVE_GUARD_AREA,
	OBJECTIVE_WAIT_IN_CAR,
	OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT,
	OBJECTIVE_KILL_CHAR_ON_FOOT,
	OBJECTIVE_KILL_CHAR_ANY_MEANS,
	OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE,
	OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS,
	OBJECTIVE_GOTO_CHAR_ON_FOOT,
	OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING,
	OBJECTIVE_HASSLE_CHAR,
	OBJECTIVE_FOLLOW_CHAR_IN_FORMATION,
	OBJECTIVE_LEAVE_CAR,
	OBJECTIVE_ENTER_CAR_AS_PASSENGER,
	OBJECTIVE_ENTER_CAR_AS_DRIVER,
	OBJECTIVE_FOLLOW_CAR_IN_CAR,
	OBJECTIVE_FIRE_AT_OBJECT_FROM_VEHICLE,
	OBJECTIVE_DESTROY_OBJECT,
	OBJECTIVE_DESTROY_CAR,
	OBJECTIVE_GOTO_AREA_ANY_MEANS,
	OBJECTIVE_GOTO_AREA_ON_FOOT,
	OBJECTIVE_RUN_TO_AREA,
	OBJECTIVE_GOTO_AREA_IN_CAR,
	OBJECTIVE_FOLLOW_CAR_ON_FOOT_WITH_OFFSET,
	OBJECTIVE_GUARD_ATTACK,
	OBJECTIVE_SET_LEADER,
	OBJECTIVE_FOLLOW_ROUTE,
	OBJECTIVE_SOLICIT_VEHICLE,
	OBJECTIVE_HAIL_TAXI,
	OBJECTIVE_CATCH_TRAIN,
	OBJECTIVE_BUY_ICE_CREAM,
	OBJECTIVE_STEAL_ANY_CAR,
	OBJECTIVE_STEAL_ANY_MISSION_CAR,
	OBJECTIVE_MUG_CHAR,
	OBJECTIVE_LEAVE_CAR_AND_DIE,
	OBJECTIVE_GOTO_SEAT_ON_FOOT,
	OBJECTIVE_GOTO_ATM_ON_FOOT,
	OBJECTIVE_FLEE_CAR,
	OBJECTIVE_SUN_BATHE,
	OBJECTIVE_GOTO_BUS_STOP_ON_FOOT,
	OBJECTIVE_GOTO_PIZZA_ON_FOOT,
	OBJECTIVE_GOTO_SHELTER_ON_FOOT,
	OBJECTIVE_AIM_GUN_AT,
	OBJECTIVE_WANDER,
	OBJECTIVE_WAIT_ON_FOOT_AT_SHELTER,
	OBJECTIVE_SPRINT_TO_AREA,
	OBJECTIVE_KILL_CHAR_ON_BOAT,
	OBJECTIVE_SOLICIT_FOOT,
	OBJECTIVE_WAIT_ON_FOOT_AT_BUS_STOP,
	OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT,
	OBJECTIVE_WAIT_ON_FOOT_AT_ICE_CREAM_VAN,
	OBJ_55,
	OBJ_56,
	OBJ_57,
	OBJ_58,
	OBJ_59
};
enum PedLineUpPhase { LINE_UP_TO_CAR_START, LINE_UP_TO_CAR_END, LINE_UP_TO_CAR_2, LINE_UP_TO_CAR_FALL };
enum PedOnGroundState { NO_PED, PED_IN_FRONT_OF_ATTACKER, PED_ON_THE_FLOOR, PED_DEAD_ON_THE_FLOOR };
enum PointBlankNecessity { NO_POINT_BLANK_PED, POINT_BLANK_FOR_WANTED_PED, POINT_BLANK_FOR_SOMEONE_ELSE };
enum PedState {
	PED_NONE,
	PED_IDLE,
	PED_LOOK_ENTITY,
	PED_LOOK_HEADING,
	PED_WANDER_RANGE,
	PED_WANDER_PATH,
	PED_SEEK_POS,
	PED_SEEK_ENTITY,
	PED_FLEE_POS,
	PED_FLEE_ENTITY,
	PED_PURSUE,
	PED_FOLLOW_PATH,
	PED_SNIPER_MODE,
	PED_ROCKET_MODE,
	PED_DUMMY,
	PED_PAUSE,
	PED_ATTACK,
	PED_FIGHT,
	PED_FACE_PHONE,
	PED_MAKE_CALL,
	PED_CHAT,
	PED_MUG,
	PED_AIM_GUN,
	PED_AI_CONTROL,
	PED_SEEK_CAR,
	PED_SEEK_IN_BOAT,
	PED_FOLLOW_ROUTE,
	PED_CPR,
	PED_SOLICIT,
	PED_BUY_ICECREAM,
	PED_INVESTIGATE,
	PED_STEP_AWAY,
	PED_ON_FIRE,
	PED_SUN_BATHE,
	PED_FLASH,
	PED_JOG,
	PED_ANSWER_MOBILE,
	PED_UNKNOWN,
	PED_UNK_38,
	PED_UNK_39,
	PED_STATES_NO_AI,
	PED_ABSEIL,
	PED_SIT,
	PED_JUMP,
	PED_UNK_44,
	PED_FALL,
	PED_GETUP,
	PED_STAGGER,
	PED_DIVE_AWAY,
	PED_STATES_NO_ST,
	PED_UNK_50,
	PED_PASSENGER,
	PED_ENTER_TRAIN,
	PED_EXIT_TRAIN,
	PED_ARREST_PLAYER,
	PED_DRIVING,
	PED_OPEN_DOOR,
	PED_DIE,
	PED_DEAD,
	PED_CARJACK,
	PED_DRAG_FROM_CAR,
	PED_ENTER_CAR,
	PED_STEAL_CAR,
	PED_EXIT_CAR,
	PED_HANDS_UP,
	PED_ARRESTED,
	PED_DEPLOY_STINGER,
	PED_UNK_67,
	PED_DROWNING,
	PED_UNK_69
	// numbers checked against LCS in the comparisons of the whole game: 1 to 36, 41, 43, 45, 46, 52 to 63 and 65; most
	// of them again from the constants given to SetPedState (0x219340). PED_PASSENGER is ok (0x213368). New: 38, 39
	// (CPed::SetSeek), 44 (CPed::CanPedJumpThis), 50 (passenger who shoots: SetPointGunAt, Attack), 67, 68 (0x202290)
	// and 69 (after leaving a car, SetIdleAndResetAnim)
};
enum eMoveState { PEDMOVE_NONE, PEDMOVE_STILL, PEDMOVE_WALK, PEDMOVE_JOG, PEDMOVE_RUN, PEDMOVE_SPRINT, PEDMOVE_THROWN };
enum PedNode {
	PED_TORSO = 0,
	PED_MID,
	PED_HEAD,
	PED_UPPERARML,
	PED_UPPERARMR,
	PED_HANDL,
	PED_HANDR,
	PED_UPPERLEGL,
	PED_UPPERLEGR,
	PED_FOOTL,
	PED_FOOTR,
	PED_LOWERLEGR,
	PED_LOWERLEGL,
	PED_FOREARML,
	PED_FOREARMR,
	PED_CLAVICLEL,
	PED_CLAVICLER,
	PED_NECK,
	PED_NODE_MAX
};
enum { ENDFIGHT_NORMAL, ENDFIGHT_WITH_A_STEP, ENDFIGHT_FAST };
enum { RANDOM_CHAR = 1, MISSION_CHAR, UNK_CHAR };
#include "pathnode.h"
class CRange2D;
// size 0x10, a class of its own: the constructor of CPed fills it through its address; name ours
class CPedSpeech {
public:
	uint32 m_lastSoundStart; // 0x0
	uint32 m_soundStart; // 0x4
	uint16 m_lastQueuedSound; // 0x8
	uint16 m_queuedSound; // 0xA
	uint8 m_canTalk; // 0xC
	// 239: SOUND_NO_SOUND (0x1ED9E8)
	CPedSpeech()
	{
		m_lastSoundStart = 0;
		m_soundStart = 0;
		m_lastQueuedSound = 239;
		m_queuedSound = 239;
		m_canTalk = 1;
	}
};
class CSeekTarget;
class CSeekTargetNode;
class CSeekWay;
enum eSeekPhase { // names ours
	SEEKPHASE_NONE,
	SEEKPHASE_1, // only for the way around an obstacle
	SEEKPHASE_MEASURE, // the length of the way
	SEEKPHASE_TARGETS,
	SEEKPHASE_OBSTACLES,
	SEEKPHASE_SHORTEN, // too long: targets are left out
	SEEKPHASE_NEW
};
// size 0x28, new in VCS, name ours: where the ped is going (position, entity or path). Used instead of the members of
// CPed when the variable at 0x48A638 is set. PedSeek.cpp
class CPedSeek {
public:
	uint16 m_first;  // 0x0, targets of the way, indices in CSeekTargetPool
	uint16 m_last;  // 0x2
	uint16 m_obstacle; // 0x4, the target that the way around an obstacle begins at
	uint16 m_current; // 0x6
	CVector2D m_lastPos; // 0x8
	float m_distance; // 0x10
	float m_totalDistance; // 0x14
	uint8 m_nDistance; // 0x18, metres, names ours
	uint8 m_nDistance2; // 0x19
	uint8 m_nNumWays; // 0x1A
	uint8 m_nDoneDistance; // 0x1B, in quarters of the radius
	CPathGridGraph m_graph; // 0x1C
	uint32 bUnk24_0 : 1; // 0x24
	uint32 m_nPhase : 4; // eSeekPhase, what Process does next
	uint32 m_nObstaclePhase : 4; // of the way around an obstacle
	uint32 bUsesCarPaths : 1;
	uint32 bUnk24_10 : 1;
	uint32 bUnk24_11 : 1;
	uint32 bUnk24_12 : 1;
	uint32 m_nStepMode : 2; // names ours: 0 stops after one round, 2 after each step
	uint32 bLimitsSteps : 1;
	uint32 bUnk24_16 : 1;
	uint32 bUnk24_17 : 1;
	uint32 bWayWasLong : 1;
	uint32 m_nAddsRandomTargets : 2;
	uint32 bFinished : 1; // 21
	uint32 bReached : 1; // 22
	int8 m_search;  // 0x27, index in CPathSearchPool, -1: none

	CPedSeek(); // 0x17AA30
	~CPedSeek(); // 0x17AB10
	// names ours
	struct sKindLoop {
		int32 kind;
		bool Add(int32 k);
	}; // 0x17A830
	static void GetNodes(CSeekTarget *target, CSeekTargetNode **prev, CSeekTargetNode **next); // 0x17A858
	// 0x17A8F0
	static void GetLinkFlags(CSeekTargetNode *node1, CSeekTargetNode *node2, bool *crossesRoad, bool *trafficLight);
	bool GetLinkFlags(bool *crossesRoad, bool *trafficLight); // 0x17A9C0
	void Free(); // 0x17AB58
	bool AddRandomTarget(CSeekTarget *target); // 0x17AC18
	void Clear(); // 0x17ACA8
	bool IsNext(CSeekTarget *target); // 0x17ACE8
	bool IsFirst(CSeekTarget *target); // 0x17AD48
	bool IsLast(CSeekTarget *target); // 0x17AD90
	bool TestObstacle(CSeekWay *way); // 0x17ADD8
	void FreeSearch(); // 0x17AE90
	void FreeGrid(); // 0x17AF20
	bool GoToNextWay(CSeekWay *way); // 0x17AF80
	static bool IsWayLong(int32 numWays, float distance); // 0x17B038
	void StartAgain(); // 0x17B068
	void Process(); // 0x17B1A0
	void EndObstacle(); // 0x17B788
	bool IsAtEnd();  // 0x17B800
	CVector GetPos(); // 0x17B900, the next point of the way
	uint8 GetPathType(); // 0x17B9C0, PATH_CAR or PATH_PED
	bool IsNear(CSeekWay *way); // 0x17B9D8
	bool IsFar(CSeekWay *way); // 0x17BA38
	int32 GetNumSteps(); // 0x17BAA0
	float GetDoneDistance(CSeekTarget *target); // 0x17BAC8
	float GetDoneDistance(); // 0x17BB18
	CSeekTarget *GetFirst(); // 0x17BB58
	void SetDistances(float dist, float dist2)
	{
		m_nDistance = (uint8)dist;
		m_nDistance2 = (uint8)dist2;
	}
	bool AddTargetInDirection(CSeekTarget *target, CVector2D *dir); // 0x17BB88
	bool HasTrafficLight(); // 0x17C1A0
	bool CrossesRoad(); // 0x17C1D0
	CEntity *FindTarget(); // 0x17C200
	uint32 GetPhase() { return m_nPhase; }
	uint32 GetObstaclePhase() { return m_nObstaclePhase; }
	uint32 AddsRandomTargets() { return m_nAddsRandomTargets; }
	bool IsFinished() { return bFinished; }
	void SetFinished(bool on) { bFinished = on; }
	void SetReached() { bReached = true; }
	CEntity *GetTarget()
	{
		if (GetPhase() != SEEKPHASE_NONE)
			return FindTarget();
		return NULL;
	}
	CVector GetTargetPos(); // 0x17C258
};
enum eClimbPhase { CLIMB_START, CLIMB_REACHED, CLIMB_PULLUP, CLIMB_KNEE, CLIMB_STANDUP, CLIMB_FINISHED }; // names ours
// size 0x20, what CPed::FindLedge fills: something to jump onto out of the water, names ours
struct sLedge {
	int32 found;
	float distance;
	CEntity *entity;
	int32 unk_C;
	CVector pos;
};
struct sSeekWayHit;
// 0x19B718, name ours: SeekArea.cpp
CVector ClampToArea(const CVector &from, const CVector &to, const CVector2D &min, const CVector2D &max);
// 0x2074D8, name ours: a capsule through the collision library
bool IsWayClear(const CVector &from, const CVector &to, sSeekWayHit *hit);
extern bool gbPathSeekForAll; // 0x48A638
extern bool gbPedsUsePathSeek; // 0x486DCC
extern bool gbPedsUseFollowPathSeek; // 0x486DD0
class CPed : public CPhysical {
public: // size 0x900 ok
	CStoredCollPoly m_collPoly; // 0x160, valid at 0x190
	float m_fCollisionSpeed; // 0x1A0 ok
	int32 m_nHitsBeforeNoise; // 0x1A4, name ours (MakeFightNoise)
	uint8 unk_1A8[8];
	// 0x1B0 ok (0x217F60), names ours: the point the ped holds on to, relative to m_pGripEntity if there is one
	CVector m_gripPos;
	CEntity *m_pGripEntity; // 0x1C0 ok, a reference, cleaned up by the destructor
	float m_fDistanceFallen; // 0x1C4, distance fallen: summed up in InTheAir, 11 = hard landing
	bool bIsStanding : 1; // 0x1C8 ok
	bool bWasStanding : 1; // ok
	uint32 bIsAttacking : 1;
	uint32 bIsPointingGunAt : 1;
	uint32 bIsLooking : 1;
	uint32 bKeepTryingToLook : 1;
	// new, before bIsRestoringLook (constructor, MoveHeadToLook, SetLookFlag); set by a script command
	uint32 bKeepsLooking : 1;
	uint32 bIsRestoringLook : 1;
	uint32 bIsAimingGun : 1;
	uint32 bIsRestoringGun : 1;
	uint32 bCanPointGunAtTarget : 1;
	uint32 bIsTalking : 1;
	uint32 bIsInTheAir : 1;
	uint32 bIsLanding : 1;
	uint32 bIsRunning : 1;
	uint32 bHitSomethingLastFrame : 1;
	uint32 bVehEnterDoorIsBlocked : 1;
	uint32 bCanPedEnterSeekedCar : 1;
	uint32 bRespondsToThreats : 1;
	uint32 bRenderPedInCar : 1;
	uint32 bChangedSeat : 1;
	uint32 bUpdateAnimHeading : 1;
	uint32 bBodyPartJustCameOff : 1;
	uint32 bIsShooting : 1;
	uint32 bFindNewNodeAfterStateRestore : 1;
	uint32 bHasACamera : 1; // bit 25 ok
	uint32 bGonnaInvestigateEvent : 1;
	uint32 bPedIsBleeding : 1;
	uint32 bStopAndShoot : 1;
	uint32 bIsPedDieAnimPlaying : 1;
	uint32 bUsePedNodeSeek : 1;
	uint32 bUsesFollowPathSeek : 1; // 31 to 33: new, set by script commands
	uint32 bUsesPathSeek : 1;
	uint32 bStopsBeforeDrops : 1; // walks no further when there is no ground a metre ahead, name ours
	uint32 m_nWalkAroundDir : 3; // 34 to 36: one of the 8 directions (SetPathDirTo, TurnPathDir), name ours
	uint32 bFollowsWayOnGrid : 1; // new
	uint32 bWalkAroundLeft : 1; // 38: chosen by chance (0x219148), name ours
	uint32 bObjectiveCompleted : 1; // bit 39 ok
	uint32 bScriptObjectiveCompleted : 1;
	uint32 bKindaStayInSamePlace : 1;
	uint32 bBeingChasedByPolice : 1;
	uint32 bNotAllowedToDuck : 1;
	uint32 bCrouchWhenShooting : 1;
	uint32 bIsDucking : 1;
	uint32 bGetUpAnimStarted : 1;
	uint32 bFleeAfterExitingCar : 1; // bDoBloodyFootprints, before it in LCS, no longer exists
	uint32 bWanderPathAfterExitingCar : 1;
	uint32 bIsLeader : 1;
	uint32 bDontDragMeOutCar : 1;
	uint32 m_ped_flagF8 : 1;
	uint32 bWillBeQuickJacked : 1;
	uint32 bCancelEnteringCar : 1;
	uint32 bObstacleShowedUpDuringKillObjective : 1;
	uint32 bDuckAndCover : 1;
	uint32 bStillOnValidPoly : 1;
	uint32 bAllowMedicsToReviveMe : 1;
	uint32 bResetWalkAnims : 1;
	uint32 bStartWanderPathOnFoot : 1;
	uint32 bOnBoat : 1;
	uint32 bBusJacked : 1;
	uint32 bGonnaKillTheCarJacker : 1;
	uint32 bFadeOut : 1; // bit 63 ok
	uint32 bKnockedUpIntoAir : 1; // 0x1D0 bit 0
	uint32 bHitSteepSlope : 1;
	uint32 bCullExtraFarAway : 1;
	uint32 bClearObjective : 1;
	uint32 bTryingToReachDryLand : 1;
	uint32 bCollidedWithMyVehicle : 1;
	uint32 bRichFromMugging : 1;
	uint32 bChrisCriminal : 1;
	uint32 bShakeFist : 1;
	uint32 bNoCriticalHits : 1;
	uint32 bVehExitWillBeInstant : 1;
	uint32 bHasAlreadyBeenRecorded : 1;
	uint32 bFallenDown : 1;
	uint32 bDontAcceptIKLookAts : 1;
	uint32 bReachedAttractorHeadingTarget : 1;
	uint32 bTurnedAroundOnAttractor : 1;
	uint32 bHasAlreadyUsedAttractor : 1;
	uint32 bHasAlreadyStoleACar : 1;
	uint32 bCarPassenger : 1;
	uint32 bFleeWhenStanding : 1;
	uint32 bGotUpOfMyOwnAccord : 1;
	uint32 bMiamiViceCop : 1;
	uint32 bMoneyHasBeenGivenByScript : 1;
	uint32 bHasBeenPhotographed : 1;
	uint32 bDrownsInWater : 1; // ok (constructor); bIsDrowning, before it in LCS, is at 0x1D8 now
	uint32 bWaitForLeaderToComeCloser : 1;
	uint32 bHeldHostageInCar : 1;
	uint32 bHasScreamed : 1; // bUnk198_52 of LCS
	uint32 bIsPlayerFriend : 1;
	uint32 bHeadStuckInCollision : 1;
	uint32 bDeadPedInFrontOfCar : 1;
	uint32 bStayInCarOnJack : 1;
	uint32 bDontFight : 1;
	uint32 bDoomAim : 1;
	uint32 bCanBeShotInVehicle : 1;
	uint32 bCanGiveUpSunbathing : 1; // bit 35 ok
	uint32 bMakeFleeScream : 1;
	uint32 bPushedAlongByCar : 1;
	uint32 bRemoveMeWhenIGotIntoCar : 1;
	uint32 bIgnoreThreatsBehindObjects : 1;
	uint32 bNeverEverTargetThisPed : 1;
	uint32 bCrouchWhenScared : 1;
	uint32 bKnockedOffBike : 1;
	uint32 b158_8 : 1;
	uint32 bCollectBusFare : 1;
	uint32 bBoughtIceCream : 1;
	uint32 bDonePositionOutOfCollision : 1;
	uint32 bCanAttackPlayerWithCops : 1;
	uint32 bOnlySitsInRear : 1; // bits 48 to 52 are 9 to 13 of 0x1A0 in LCS
	uint32 bOnlySitsInFront : 1;
	uint32 bSkipsOnePadMove : 1;
	uint32 bTurnsRoundWhenIdle : 1;
	uint32 bKeepsOwnAnimGroup : 1;
	uint32 bDoesNotDropWeapons : 1; // SetDead neither drops nor keeps the weapon of such a ped
	uint32 bFrightenedInJackedCar : 1; // set by the constructor
	uint32 bAttacksPlayerNearCops : 1;
	uint32 bIgnoresBeingJacked : 1; // ProcessBeingJacked does nothing
	// a follower of the player that can still be targeted (CPlayerPed::FindNextWeaponLockOnTarget)
	uint32 bCanBeTargetedByLeader : 1;
	uint32 bJumpsOutOfWater : 1; // new, set and cleared in SetJump, read in FinishLaunchCB
	uint32 m_nStandStillFrames : 3; // 0x1D0, 4 in SetIdleAndResetAnim
	uint32 bHasMovementZone : 1;
	uint32 bSitsLeft : 1;
	// 0x1D8: new flags; order and initial values from the constructor. 0 to 2: a gun is aimed out of a vehicle
	// (0x216A10, 0x216B60, 0x217950)
	uint32 bAimsFromVehicle : 1;
	uint32 bAimsLeft : 1;
	uint32 bAimsForward : 1;
	uint32 bMayShootFromVehicle : 1;
	uint32 bClampsSeekPosToZone : 1;
	uint32 bStoppedByMovementZone : 1;
	uint32 bUnk1D8_6 : 1;
	uint32 bIsDrowning : 1; // set and cleared in ProcessBuoyancy
	uint32 m_nClimbPhase : 3; // bits 8 to 10, eClimbPhase (PED_UNK_44), name ours
	uint32 bNotKnockedDownByShots : 1; // name ours (CWeapon::FireInstantHit)
	// leaves footprints of blood or something else, m_bloodyFootprintCountOrDeathTime of them
	uint32 m_nFootprintKind : 2;
	uint32 bRenderInCarFromAnyDistance : 1;
	uint32 bIsSeeking : 1;
	uint8 unk_1DA; // 100
	uint32 m_nLimbsUnderWater : 4;
	uint32 bWasSeeking : 1;
	uint32 bHitByShotsAtVehicle : 1;
	uint32 bIsAboutToThrow : 1; // set in Attack, cleared in CWeapon::Fire
	uint32 bIsSwimming : 1; // ProcessBuoyancy
	uint32 bPlaysAnim414 : 1;
	uint32 bHasPointBlankPed : 1;
	uint32 bCannotBeHitInFight : 1;
	uint32 bDoesNotGetBackOn : 1;
	uint32 bDucksLikeRandomChar : 1; // name ours, of a ped of the mission (PedKillChar.cpp)
	uint32 bIsFreeToAttack : 1;
	uint32 m_nDiveAwaySide : 2;
	uint32 bMovesOverWhenJacked : 1;
	uint32 bFindsNodesToTarget : 1; // name ours (FindSeekNodes)
	uint32 : 6;
	uint16 m_gangFlags; // 0x1DE ok
	uint64 bCanBeHeld : 1; // set by the constructor, read in CObject::SetupLighting
	uint8 unk_1E1[3];
	// 0x1E4, names of these members ours: a ped that is pulled out of its vehicle in the net game (ProcessBeingJacked)
	int32 m_nJackedAnimPair;
	uint8 unk_1E8[8];
	int32 m_nJackedModel; // 0x1F0, of the vehicle
	uint8 unk_1F4[0xC];
	CMatrix m_jackedMatrix; // 0x200, of the vehicle
	float m_fJackedHeading; // 0x250
	CVector m_vecJackedOffset; // 0x260
	int32 m_nJackedKind; // 0x270, 6: from the front seat of a motorbike
	uint8 unk_274[4];
	float m_fJackedMove; // 0x278, to the side during the animation
	uint8 unk_27C[4];
	eObjective m_prevObjective; // 0x280 ok
	uint8 unk_284[0xC];
	CVector m_nextRoutePointPos; // 0x290
	float m_attractorHeading; // 0x2A0
	CPed *m_leader; // 0x2A4 ok
	eFormation m_pedFormation; // 0x2A8
	int32 m_fearFlags; // 0x2AC ok
	int32 m_eventType; // 0x2B0
	CEntity *m_pEventEntity; // 0x2B4
	float m_fAngleToEvent; // 0x2B8
	AnimBlendNodeData *m_pFrames[PED_NODE_MAX]; // 0x2BC ok
	RslElement *m_pWeaponModel; // 0x304 ok
	AssocGroupId m_animGroup; // 0x308 ok
	CAnimBlendAssociation *m_pVehicleAnim; // 0x30C
	// 0x310, names ours: number and group of m_pVehicleAnim, kept after it is gone (SetVehicleAnim)
	int32 m_nVehicleAnimId;
	int32 m_nVehicleAnimGroup; // 0x314
	CVector2D m_vecAnimMoveDelta; // 0x318 ok
	CVector m_vecOffsetSeek; // 0x320
	CPedIK m_pedIK; // 0x330 ok
	CPedSeek m_seek; // 0x360
	int16 m_nNumPathNodes, m_nCurPathNodeId; // 0x388
	CPathNode *m_pathNodesToGo[8]; // 0x38C
	CEntity *m_followPathWalkAroundEnt; // 0x3AC (accessors 0x218B58, 0x218BA8)
	CPathNode m_pathNodeObjPool[8]; // 0x3B0, 0xA bytes each
	CPathNode *m_pCurPathNode; // 0x400
	CPathNode *m_pLastPathNode; // 0x404
	CPathNode *m_pNextPathNode; // 0x408 (accessors 0x2186B0, 0x218750, 0x218758)
	CVector m_followPathDestPos; // 0x410 (accessors 0x218958, 0x2188F0)
	CVector m_vecToSeekPos; // 0x420, written in Seek
	float m_followPathAbortDist; // 0x430 (accessors 0x218F20, 0x218F68)
	CVector m_vecSeekPos; // 0x440 (accessors 0x218500, 0x2189E0)
	CEntity *m_pSeekTarget; // 0x450 (accessors 0x218478, 0x218990)
	CVector2D m_fleeFromPos; // 0x454 (accessors 0x218640, 0x218A98)
	CEntity *m_fleeFrom; // 0x45C (accessors 0x2185D0, 0x218A48)
	CVector2D m_eventOrThreat; // 0x460 (accessors 0x218738, 0x218B40)
	CEntity *m_threatEntity; // 0x468 (accessors 0x2186E8, 0x218B38)
	uint32 m_pathNodeTimer; // 0x46C (accessors 0x2188E0, 0x2188E8)
	CEntity *m_followPathTargetEnt; // 0x470 ok
	int16 m_routeLastPoint; // 0x474
	uint16 m_routeStartPoint; // 0x476
	int16 m_routePointsPassed; // 0x478
	int16 m_routeType; // 0x47A
	int16 m_routePointsBeingPassed; // 0x47C
	enum { // names ours: the corner of the thing that is blocked
		WALKAROUND_ANY,
		WALKAROUND_BOTTOM_RIGHT,
		WALKAROUND_BOTTOM_LEFT,
		WALKAROUND_TOP_LEFT,
		WALKAROUND_TOP_RIGHT
	};
	uint16 m_walkAroundType; // 0x47E
	CVehicle *m_pMyVehicle; // 0x480 ok
	CVehicle *m_carInObjective; // 0x484 ok
	uint8 unk_488[8];
	CMatrix unk_490; // 0x490
	eMoveState m_followPathMoveState; // 0x4E0
	float m_fHealth; // 0x4E4 ok
	float m_fArmour; // 0x4E8 ok
	uint32 m_nExtendedRangeTimer; // 0x4EC
	uint32 m_nShootTimerOverride; // 0x4F0, ok unsigned (SetShootTimer), see SetShootTimer
	uint32 m_nAttackTimerOverride; // 0x4F4, attack timer override, see SetAttackTimer
	// 0x4F8, name ours: grows with every press of the sprint button (CPlayerPed::ControlButtonSprint)
	float m_fSprintCounter;
	CRGBA m_colours[6]; // 0x4FC, the colours of the model, CPedColours
	CPhysical *m_pCurrentPhysSurface; // 0x514 ok
	CVector m_vecOffsetFromPhysSurface; // 0x520
	CEntity *m_pCurSurface; // 0x530
	float m_acceptableHeadingOffset; // 0x534
	CVehicle *m_vehicleInAccident; // 0x538
	CPedAttractor *m_attractor; // 0x53C ok
	int32 m_positionInQueue; // 0x540
	eCrimeType m_crimeToReportOnPhone; // 0x544
	uint32 m_phoneTalkTimer; // 0x548
	CAccident *m_lastAccident; // 0x54C
	int32 m_nPedType; // 0x550 ok, signed (IsGangMember)
	CPedStats *m_pedStats; // 0x554 ok
	uint32 m_fleeTimer; // 0x558
	CEntity *m_threatEx; // 0x55C
	CEntity *m_collidingEntityWhileFleeing; // 0x560
	uint32 m_collidingThingTimer; // 0x564
	int32 m_stateUnused; // 0x568
	uint32 m_timerUnused; // 0x56C
	CRange2D *m_wanderRangeBounds; // 0x570
	CWeapon m_weapons[TOTAL_WEAPON_SLOTS]; // 0x574 ok
	eWeaponType m_storedWeapon; // 0x68C
	eWeaponType m_delayedWeapon; // 0x690 ok
	uint32 m_delayedWeaponAmmo; // 0x694 ok
	CVector m_vecHitLastPos; // 0x6A0
	CFire *m_pFire; // 0x6B0 ok
	CEntity *m_pLookTarget; // 0x6B4 ok
	float m_fLookDirection; // 0x6B8
	// 0x6BC ok, given to GetPhrase. LCS has m_wepModelID after m_fLookDirection; AddWeaponModel stores no id in VCS
	uint32 m_lastComment;
	uint32 m_leaveCarTimer; // 0x6C0
	int32 m_getUpTimer; // 0x6C4
	uint32 m_lookTimer; // 0x6C8
	uint32 m_chatTimer; // 0x6CC
	uint32 m_attackTimer; // 0x6D0 ok
	uint32 m_shootTimer; // 0x6D4 ok
	uint32 m_carJackTimer; // 0x6D8
	uint32 m_objectiveTimer; // 0x6DC
	int32 m_duckTimer; // 0x6E0
	uint32 m_duckAndCoverTimer; // 0x6E4
	uint32 m_bloodyFootprintCountOrDeathTime; // 0x6E8
	uint32 m_shotTime; // 0x6EC
	uint32 m_ceaseAttackTimer; // 0x6F0
	bool m_deadBleeding : 1; // 0x6F4
	bool bMovesWithoutCollision : 1; // returned by the virtual function at vtable 0x60
	CPed *m_nearPeds[10]; // 0x6F8 ok
	CPed *m_nearNetPeds[10]; // 0x720, a second list of the same kind (constructor, BuildPedLists); number at 0x778
	CEntity *m_lastDamEntity; // 0x748
	CVector m_vecAttachOffset; // 0x750
	float m_attachRotStep; // 0x760
	int32 m_attachWepAmmo; // 0x764
	eWeaponType m_weaponTypeBeforeAttachment; // 0x768
	uint32 m_threatFlags; // 0x76C
	uint32 m_threatCheckTimer; // 0x770
	uint32 m_threatCheckInterval; // 0x774
	uint16 m_numNearNetPeds; // 0x778, number of peds in m_nearNetPeds
	uint16 m_numNearPeds; // 0x77A ok
	uint16 m_nTeam; // 0x77C
	uint16 m_nPedMoney; // 0x77E ok
	uint16 m_attachType; // 0x780, direction as GetLocalDirection
	uint16 m_weaponAmmoBeforeAttachment; // 0x782
	int16 m_phoneId; // 0x784
	int8 m_bodyPartBleeding; // 0x786
	uint8 unk_787;
	int8 unk_788; // -1
	int8 m_currentWeapon; // 0x789 ok
	int8 m_nPathDir; // 0x78A ok
	int8 unk_78B; // name lost: set to 2 by HoldPosition, 0 by the constructor
	uint16 m_wepSkills; // 0x78C, 16 bits now (CCopPed::CCopPed: 2000)
	uint8 m_wepAccuracy; // 0x78E ok
	uint8 m_bleedCounter; // 0x78F
	uint8 bRunningToPhone; // 0x790
	uint8 unk_791;
	uint8 m_panicCounter; // 0x792
	int8 m_nNoPathSearchDistance; // 0x793, 5, no path nodes are looked for within this distance (0x204A10)
	CVector2D m_moved; // 0x794 ok
	uint16 m_nGangsThatDoNotAttack; // 0x79C
	int32 m_delayedSoundID; // 0x7A0
	uint32 m_delayedSoundTimer; // 0x7A4
	CPedSpeech m_speech; // 0x7A8 ok
	CVector m_vecLastPosOutOfWalls; // 0x7C0
	CVector m_vecLastHoldPosOutOfWalls; // 0x7D0
	cPedFightAI m_fight; // 0x7E0 ok (constructor), returned by the virtual functions at vtable 0x70 and 0x74
	float m_distanceToCountSeekDone; // 0x810 (setter 0x218400)
	CVector2D m_action; // 0x814, one vector (constructor), m_actionX and m_actionY of Vice City
	uint32 m_nPedStateTimer; // 0x81C ok
	CEntity *m_pPointGunAt; // 0x820 ok
	CEntity *m_pScriptTarget; // 0x824
	float m_fMaxHealth; // 0x828, 100, name ours: set together with the health by a script command
	int32 m_bBumpNoiseDone; // 0x82C
	float m_fBreath; // 0x830, the breath: 1.0, used up in the water (0x1F3060), cleared in InflictDamage
	CVector m_vecSpotToGuard; // 0x840
	float m_radiusToGuard; // 0x850
	CEntity *m_pCollidingEntity; // 0x854 ok
	CEntity *m_attachedTo; // 0x858 ok
	tPlayerTarget m_obstacle; // 0x860 ok, copied by 0x219440, name ours: what CPedSeek walks around
	CPed *m_pedInObjective; // 0x8A0 ok (setter 0x219078)
	eObjective m_objective; // 0x8A4 ok
	int32 m_nSubwayNailTime, m_bNailedToSubwayTracks; // 0x8A8
	int32 m_nLockOnPriority; // 0x8B0, 0, or 9 for the peds of a frenzy (constructor)
	// 0x8B4, 0x8BC, names ours: the area of CommandSetCharArea (used while bHasMovementZone is set); read in
	// CalculateNewVelocity
	CVector2D m_areaMin, m_areaMax;
	PedState m_nPedState; // 0x8C4 ok (setter 0x219340)
	PedState m_nLastPedState; // 0x8C8 ok (setter 0x2190C0)
	eWaitState m_nWaitState; // 0x8CC ok
	eWaitState GetWaitState() { return m_nWaitState; } // name ours
	uint32 m_nWaitTimer; // 0x8D0 ok
	eMoveState m_nMoveState; // 0x8D4 ok
	int32 m_nStoredMoveState; // 0x8D8 (setter 0x1EF928)
	int32 m_nPrevMoveState; // 0x8DC (setter 0x1EF920)
	float m_fRotationCur; // 0x8E0 ok
	float m_fRotationDest; // 0x8E4 ok
	float m_headingRate; // 0x8E8
	cNoFightAttackers m_attackers; // 0x8EC, returned by the virtual function at vtable 0x78
	int8 m_nColourSet; // 0x8F0, number of the set of colours (SetModelIndex)
	int8 m_nScriptColourSet; // 0x8F1, -1
	uint16 m_vehDoor; // 0x8F2 ok
	// name ours: two compares joined with || stay two compares (CVehicle::PedStartGettingIn)
	uint16 GetVehDoor() { return m_vehDoor; }
	int32 CharCreatedBy; // 0x8F4 ok, 32 bits now
	// 0x8F8 ok, name ours: -1 in the constructor; 1 to 29 selects the lines of a mission character (0x1C24F8, table at
	// 0x1C8560)
	int32 m_nVoice;
	// 0x8FC, distance to the player, probably: 10 in the constructor, written in PlayFootSteps
	float m_fFootStepAnimTime;

	static bool unk_3d4e84, bNastyLimbsCheat, bFannyMagnetCheat, bPedCheat3;
	static int32 nCloseBlockedLosWaitTime; // lw in SetAttack
	static int32 nFarBlockedLosWaitTime; // 0x3D4E98, name ours
	static void *operator new(size_t size);
	static void operator delete(void *p);
	void DeadPedMakesTyresBloody();
	void MakeTyresMuddySectorList(CPtrList &);
	// the second parameter is new, name ours: a player who fires a shotgun stays in PED_ATTACK
	void SetPointGunAt(CEntity *, bool keepAttack = false);
	void PointGunAt();
	void ClearPointGunAt();
	void SetAttack(CEntity *);
	void ClearAttack();
	void ClearAttackByRemovingAnim();
	static void FinishedAttackCB(CAnimBlendAssociation *, void *);
	static void FinishedReloadCB(CAnimBlendAssociation *, void *);
	uint8 CheckForPointBlankPeds(CPed *, bool = false);
	void SetShootTimer(uint32 time); // 1e4088, no name in the table
	void Attack();
	void StartFight(CEntity *opponent); // 0x1D4320, name ours; StartFightAttack of LCS
	CAnimBlendAssociation *StartFightMove(bool);
	int32 ChooseAttackAI(uint8, bool);
	int32 ChooseAttackPlayer(uint8, bool);
	void EndFight(uint8);
	void PlayHitSound(CPed *);
	bool FightStrike(CVector &, bool);
	void FightHitPed(CPhysical *, CVector &, CVector &, int16);
	static void FinishFightMoveCB(CAnimBlendAssociation *, void *);
	void SetInvestigateEvent(eEventType, CVector2D, float, uint16, float);
	void InvestigateEvent();
	void ClearInvestigateEvent();
	RslMatrix *GetBoneMatrix(int32 bone); // 0x1FA7D0, name ours: matrix of a bone id in the skeleton
	// 0x1D7940, the sixth parameter is new: the position of the hit (only FightHitPed passes one)
	bool InflictDamage(void *, eWeaponType, float, ePedPieceTypes, uint8, const CVector *hitPos = 0);
	void RemoveBodyPart(int32, int8);
	bool IsPedHeadAbovePos(float);
	bool GetPedBoneWorldPosition(CVector &, int32) const;
	bool PlacePedOnDryLand();
	void CollideWithPed(CPed *);
	// the second: 0x214BC0, new, name ours
	void KillPedWithCar(CPhysical *, float);
	void KillPedWithNetVehicle(CEntity *vehicle, float);
	void DriveVehicle(); // 0x1DD4B0
	void DriveBike(); // 0x1DB5F8, the three names ours: the branches of DriveVehicle in LCS
	void DriveJetSki(); // 0x1DC3E8
	void DriveCar(); // 0x1DCF10
	void RemoveWeaponAnims(int32, float);
	bool CanStrikeLockonTarget() const;
	void CreateDeadPedMoney();
	void CreateDeadPedWeaponPickups();
	void CreateDeadPedPickupCoors(float *, float *, float *);
	// Animation of a weapon, from its flags (inline in the original too)
	static AnimationId Get3rdFireAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_COP3_RD))
			return ANIM_WEAPON_FIRE_3RD;
		else
			return ANIM_NONE;
	}

	static AnimationId GetFireAnimGround(CWeaponInfo *weapon, bool kickFloorIfNone = true)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_GROUND_2ND))
			return ANIM_WEAPON_CROUCHFIRE;
		else if (weapon->IsFlagSet(WEAPONFLAG_GROUND_3RD))
			return ANIM_WEAPON_FIRE_3RD;
		else if (kickFloorIfNone)
			return ANIM_STD_KICKGROUND;
		else
			return ANIM_NONE;
	}

	static AnimationId GetPrimaryFireAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_ANIMDETONATE))
			return ANIM_STD_DETONATE;
		else
			return ANIM_WEAPON_FIRE;
	}

	AnimationId GetFireAnimNotDucking(CWeaponInfo *weapon)
	{
		if (m_nPedType == PEDTYPE_COP && Get3rdFireAnim(weapon))
			return Get3rdFireAnim(weapon);
		else
			return GetPrimaryFireAnim(weapon);
	}

	static AnimationId GetCrouchReloadAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_RELOAD))
			return ANIM_WEAPON_CROUCHRELOAD;
		else
			return ANIM_NONE;
	}

	static AnimationId GetCrouchFireAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_CROUCHFIRE))
			return ANIM_WEAPON_CROUCHFIRE;
		else
			return ANIM_NONE;
	}

	static AnimationId GetReloadAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_RELOAD))
			return ANIM_WEAPON_RELOAD;
		else
			return ANIM_NONE;
	}

	static AnimationId GetFightIdleWithMeleeAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_FIGHTMODE))
			return ANIM_MELEE_IDLE_FIGHTMODE;
		else
			return ANIM_NONE;
	}

	static AnimationId GetFinishingAttackAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_FINISH_3RD))
			return ANIM_MELEE_ATTACK_FINISH;
		else
			return ANIM_NONE;
	}

	static AnimationId GetSecondFireAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_USE_2ND))
			return ANIM_WEAPON_FIRE_2ND;
		else
			return ANIM_NONE;
	}

	static AnimationId GetMeleeStartAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_PARTIALATTACK))
			return ANIM_MELEE_ATTACK_START;
		else
			return ANIM_NONE;
	}

	static AnimationId GetThrowAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_THROW))
			return ANIM_THROWABLE_START_THROW;
		else
			return ANIM_NONE;
	}
	inline void TransformToNode(CVector &pos, int32 node);
	CVector &GetBonePosition(CVector &pos, uint32 node); // 0x1DC0F8, name ours
	inline CVector GetNodePosition(int32 node);
	bool IsNotInWreckedVehicle()
	{
		return m_pMyVehicle != NULL && ((CEntity *)m_pMyVehicle)->GetStatus() != STATUS_WRECKED;
	}
	eObjective GetObjective() const { return m_objective; } // name ours; keeps compares apart
	uint32 GetStoredMoveState() const { return m_nStoredMoveState; } // name ours; keeps compares apart
	bool IsUseAttractorObjective(eObjective obj)
	{
		return obj == OBJECTIVE_GOTO_ATM_ON_FOOT || obj == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT ||
			obj == OBJECTIVE_GOTO_PIZZA_ON_FOOT || obj == OBJECTIVE_GOTO_SEAT_ON_FOOT ||
			obj == OBJECTIVE_GOTO_SHELTER_ON_FOOT || obj == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT;
	}
	void SetFindPathAndFlee(CEntity *fleeFrom, int time, bool walk = false)
	{
		SetFlee(fleeFrom, time);
		bUsePedNodeSeek = true;
		ClearNextPathNode();
		if (walk)
			SetMoveState(PEDMOVE_WALK);
	}
	void SetFindPathAndFlee(CVector2D const &from, int time, bool walk = false)
	{
		SetFlee(from, time);
		bUsePedNodeSeek = true;
		ClearNextPathNode();
		if (walk)
			SetMoveState(PEDMOVE_WALK);
	}
	CPed(uint32);
	virtual ~CPed();
	virtual class CSector *WaitForCollision(); // vtable 0x58, name ours, 0x219A38
	virtual bool MovesWithoutCollision() { return bMovesWithoutCollision; } // vtable 0x60, name ours, 0x476940
	virtual cPedFight *GetFightObject(); // vtable 0x70, new (CPlayerPed: its own object at 0xCEC)
	virtual cPedFight *unk_vt74(); // vtable 0x74, new
	virtual cFightAttackers *GetFightAttackers(); // vtable 0x78, new
	virtual void SetWeaponLockOnTarget(CEntity *); // vtable 0x7C, virtual now
	// vtable 0x80; the parameter is new in VCS, name ours: this animation does not count for IsPlayingFullBodyAnim
	virtual void SetMoveAnim(CAnimBlendAssociation *except = 0);
	virtual void ProcessVehicleAim(); // vtable 0x84, new, name ours (0x2163B8, CPlayerPed 0x23AC10)
	void SetModelIndex(uint32);
	void SetPedStats(ePedStats);
	bool UsesPathSeek(); // 0x204830, name ours: true for the peds whose ways are found by m_seek
	void DeleteRslObject();
	void BuildPedLists();
	bool OurPedCanSeeThisOne(CEntity *, bool = false);
	// 0x1EF590, name ours: half of the function above
	static bool IsLineOfSightClear(CPed *ped, CEntity *target, bool shootablesDoBlock);
	void SortPeds(CPhysical **, int32, int32);
	void SetMoveState(eMoveState);
	void StopNonPartialAnims();
	void RestartNonPartialAnims();
	void SetStoredState();
	void SetRespondsToThreats(bool value) { bRespondsToThreats = value; } // name ours
	void SetStayInSamePlace(bool value) { bKindaStayInSamePlace = value; } // name ours
	void RestorePreviousState();
	uint32 ScanForThreats();
	void ScanForDelayedResponseThreats();
	void CheckThreatValidity();
	bool CanUseTorsoWhenLooking();
	void SetLookFlag(float, bool, bool = false, bool evenWhenFighting = false); // last parameter new in VCS, name ours
	bool IsSexyPedNear(CPed *ped); // name ours
	void SetLookFlag(CEntity *, bool, bool = false, bool evenWhenFighting = false);
	bool IsPlayingAirAnim(); // 0x202D28, name ours
	void ClearLookFlag();
	void MoveHeadToLook();
	void RestoreHeadPosition();
	void SetAimFlag(float);
	void SetAimFlag(CEntity *);
	void ClearAimFlag();
	void AimGun();
	void RestoreGunPosition();
	bool CanWeRunAndFireWithWeapon();
	void ScanForInterestingStuff();
	bool WillChat(CPed *);
	void CalculateNewVelocity();
	float WorkOutHeadingForMovingFirstPerson(float);
	void UpdatePosition();
	void CalculateNewOrientation();
	void ClearAll();
	void ProcessBuoyancy();
	void ProcessControl();
	int32 ProcessEntityCollision(CEntity *, CColPoint *);
	void PlayFootSteps();
	enum { LOCALDIR_FRONT, LOCALDIR_LEFT, LOCALDIR_BACK, LOCALDIR_RIGHT }; // GetLocalDirection, names ours
	static uint8 GetLocalDirection(float, const CVector2D &);
	uint8 GetLocalDirection(const CVector2D &);
	void SetDirectionToWalkAroundVehicle(CPhysical *);
	void SetDirectionToWalkAroundObject(CEntity *);
	bool IsPedInControl();
	void FindLedge(sLedge *ledge); // 0x2159E8, name ours
	// walking around things, new in VCS (names ours)
	void LimitSeekSpeed(float distance, eMoveState *move); // 0x204620, name ours
	int32 FindPathDir(const CVector &from, const CVector &to); // 0x2046D0, 0 to 7
	void SetPathDirTo(const CVector &pos); // 0x2047D0
	void ChooseWalkAroundSide(); // 0x219148
	int32 WrapPathDir(int32 dir); // 0x2191B0
	void TurnPathDir(); // 0x2191D0
	void TurnPathDirBack(); // 0x219258
	bool UsesFollowPathSeek(); // 0x204970
	void StopFight(CEntity *opponent); // 0x2196D8; the parameter is not used
	void HoldPed(CPed *opponent); // 0x1D6800, the names of this group are ours except FightStrike and FightHitPed
	void StartFightWithNoise(CEntity *opponent, bool noise); // 0x1D44A8
	void MakeFightNoise(bool noise); // 0x1D4528
	bool IsNotStriking(); // 0x1D46E0
	bool FightStrike(); // 0x1D47B8
	bool OnlyReactsToHit(CPed *attacker, uint32 *byPlayer); // 0x1D5878
	// 0x1D59C8
	void FightHitPed(
		CPhysical *entity, const CVector &strikePos, const CVector &hitPos, int32 direction, int16 piece, float radius);
	void SetObstacle(const tPlayerTarget &target); // 0x219440, names of these ours
	void TalkInFight(); // 0x2197B0
	void KeepFightOutOfWalls(); // 0x219898
	int32 FindCollidingSphere(CEntity **hit); // 0x3C6000, spheres of the ped against the world
	void RemoveUnloadedAnims(); // 0x219C00
	bool AdvanceOnRoute(float dist); // 0x392DA0, at the next point of the route?
	int32 IsPlaceFree(CVehicle *veh, CVector from, CVector to); // 0x27A1A8, for PositionPedOutOfCollision
	void unk_219ff8(); // 0x219FF8
	// 0x1F4998: whether an animation of the whole body other than this one is playing
	bool IsPlayingFullBodyAnim(CAnimBlendAssociation *assoc);
	// 0x1D8B30, name ours: the event when the player hurts this ped
	void RegisterAttack(eWeaponType method, CEntity *attacker);
	bool IsPointBlankRange(CPed *ped); // 0x1D25C0, name ours
	bool unk_219d80(); // 0x219D80
	void StartClimb(sLedge *ledge); // 0x211E50, name ours: from the water onto something, PED_UNK_44
	void LeaveGrip(); // 0x211F70, leaves state 44, name ours
	void ProcessClimb(); // 0x212030, name ours
	bool CanBeInterrupted(); // 0x2190C8, name ours, new: false in a fight with a weapon that has bit 34 of its flags
	bool IsPedShootable();
	bool UseGroundColModel();
	bool CanPedReturnToState();
	bool CanSetPedState();
	bool CanStrafeOrMouseControl();
	static void PedGetupCB(CAnimBlendAssociation *, void *);
	static void PedLandCB(CAnimBlendAssociation *, void *);
	static void PedSetOutCarCB(CAnimBlendAssociation *, void *);
	static void PedSetDraggedOutCarCB(CAnimBlendAssociation *, void *);
	static void PedSetInCarCB(CAnimBlendAssociation *, void *);
	bool CanBeDeleted();
	bool CanBeDeletedEvenInVehicle();
	void AddWeaponModel(int32);
	void RemoveWeaponModel(int32);
	void RequestDelayedWeapon();
	void GiveDelayedWeapon(eWeaponType, uint32);
	int32 GiveWeapon(eWeaponType, uint32, bool = true);
	int32 GetWeaponSlot(eWeaponType);
	void SetCurrentWeapon(int32);
	void SetCurrentWeapon(eWeaponType);
	void GrantAmmo(eWeaponType, uint32);
	void SetAmmo(eWeaponType, uint32);
	void ClearWeapons(); // 1e16c8, without the bool of the symbol table: no caller sets a1
	void RemoveWeaponWhenEnteringVehicle();
	void ReplaceWeaponWhenExitingVehicle();
	void PreRender();
	void Render();
	void SetIdleAndResetAnim();
	void SetIdle();
	void Idle();
	void ClearPause() { RestorePreviousState(); }
	void Pause();
	void SetFall(int32, AnimationId, uint8);
	void ClearFall();
	void Fall();
	bool CheckIfInTheAir();
	void SetInTheAir();
	void InTheAir();
	void SetLanding();
	void SetGetUp();
	void Mug();
	void SetLook(CEntity *);
	void SetLookTimer(uint32);
	void SetAttackTimer(uint32);
	void ClearLook();
	void Look();
	bool TurnBody();
	void SetSeek(CVector, float);
	void SetSeek(CEntity *, float);
	void ClearSeek();
	bool Seek();
	void SetFlee(const CVector2D &, int32);
	void SetFlee(CEntity *, int32);
	void ClearFlee();
	void Flee();
	bool SetWanderPath(int8);
	void WanderPath();
	void Avoid();
	CVector *SeekFollowingPath();
	bool SetFollowPath(const CVector &, float, eMoveState, CEntity *, CEntity *, int32);
	bool SetFollowPathStatic();
	bool SetFollowPathDynamic();
	void FollowPath();
	void SetEvasiveStep(CPhysical *, uint8);
	void SetEvasiveDive(CPhysical *, uint8);
	static void PedEvadeCB(CAnimBlendAssociation *, void *);
	// the fourth is new: AssocGroupId of the animation; returns the animation
	CAnimBlendAssociation *SetDie(AnimationId = ANIM_STD_KO_FRONT, float = 4.0f, float = 0.0f, int32 group = 0);
	static void FinishDieAnimCB(CAnimBlendAssociation *, void *);
	void SetDead();
	void SetChat(CEntity *, uint32);
	void Chat();
	void ClearChat();
	bool FacePhone();
	bool MakePhonecall();
	void SetAnswerMobile();
	void ClearAnswerMobile();
	void AnswerMobile();
	void Teleport(CVector);
	void SetSeekCar(CVehicle *, uint32);
	void SeekCar();
	bool CheckForExplosions(CVector2D &);
	CPed *CheckForGunShots();
	CPed *CheckForDeadPeds();
	bool IsPlayer() const;
	// 0x2192E0, name ours: PED_ARRESTED, or PED_FALL with bUnk1D0_12 and without bit 46 of 0x1C8
	bool IsLyingOnGround();
	bool IsGangMember() const;
	bool IsPointerValid();
	void SetPedPositionInCar();
	void LookForSexyPeds();
	void LookForSexyCars();
	bool LookForInterestingNodes();
	void ClearWaitState();
	// last parameter new in VCS, name ours
	void SetWaitState(eWaitState, void * = 0, bool = false, bool evenWhenFighting = false);
	void Wait();
	static void DeleteSunbatheIdleAnimCB(CAnimBlendAssociation *, void *);
	static void FinishedWaitCB(CAnimBlendAssociation *, void *);
	void RestoreHeadingRate();
	static void RestoreHeadingRateCB(CAnimBlendAssociation *, void *);
	void FlagToDestroyWhenNextProcessed();
	void Die(); // 0x1E9528, empty
	void SetSolicit(uint32);
	void Solicit();
	void SetBuyIceCream();
	void BuyIceCream();
	bool PossiblyFindBetterPosToSeekCar(CVector *, CVehicle *);
	void SetLeader(CPed *);
	bool CanPedJumpThis(CEntity *, CVector * = 0);
	void SetJump();
	static void FinishLaunchCB(CAnimBlendAssociation *, void *);
	static void FinishJumpCB(CAnimBlendAssociation *, void *);
	static void FinishHitHeadCB(CAnimBlendAssociation *, void *);
	bool CanPedDriveOff();
	void SetRadioStation();
	void WarpPedIntoCar(CVehicle *);
	void WarpPedIntoCarAsPassenger(CVehicle *, int32);
	bool HasAttractor() const;
	void SetNewAttraction(CPedAttractor *, const CVector &, float, float, int32);
	CEntity *AttachPedToEntity(CEntity *, CVector, uint16, float, eWeaponType);
	void DettachPedFromEntity();
	void PositionAttachedPed();
	void Undress(char *);
	void Dress();
	void Say(uint16, int32);
	void AdjustFrontSeatPosition(CVector &);
	void HoldPosition();
	static CVector2D ms_vec2DFleePosition; // 0x3D9860 (Flee)
	void NailToSubwayTracks();
	bool RunToReportCrime(eCrimeType);
	bool ServiceTalkingWhenDead();
	void StopNextCommentPhrase();
	void ServiceTalking();
	void Say(uint16);
	bool IsPedDoingDriveByShooting();
	bool SetupLighting();
	void RemoveLighting(bool);
	void SetObjectiveTimer(uint32);
	void SetStoredObjective(); // 0x3080C8
	void ForceStoredObjective(eObjective);
	bool IsTemporaryObjective(eObjective);
	void SetObjective(eObjective);
	void SetObjective(eObjective, void *);
	void SetObjective(eObjective, CVector, float);
	void SetObjective(eObjective, int16, int16);
	void SetObjective(eObjective, CVector);
	void SetObjective(eObjective, float, const CVector &);
	void ClearObjective();
	void ClearLeader();
	void UpdateFromLeader();
	void RestorePreviousObjective();
	void ProcessObjective();
	void SetFollowRoute(int16, int16);
	int16 GetNextPointOnRoute();
	bool CanSeeEntity(CEntity *, float = 1.047198f);
	bool SelectGunIfArmed();
	void ReactToPointGun(CEntity *);
	void ReactToBeingAimedAt(CEntity *shooter); // 0x2200C0, new, name ours
	void ReactToAttack(CEntity *);
	static void PedAnimAlignCB(CAnimBlendAssociation *, void *);
	static void PedAnimDoorOpenCB(CAnimBlendAssociation *, void *);
	static void PedAnimPullPedOutCB(CAnimBlendAssociation *, void *);
	static void PedAnimGetInCB(CAnimBlendAssociation *, void *);
	void PedShuffle();
	static void PedAnimDoorCloseCB(CAnimBlendAssociation *, void *);
	void SetFormation(eFormation);
	CVector GetFormationPosition();
	static void PedAnimStepOutCarCB(CAnimBlendAssociation *, void *);
	void LineUpPedWithCar(uint32);
	void SetCarJack(CVehicle *);
	void SetCarJack_AllClear(CVehicle *, uint32, uint32);
	void SetBeingDraggedFromCar(CVehicle *, uint32, bool);
	void ProcessBeingJacked(); // 0x300B88, name ours
	void PlaceBeingJacked(); // 0x30AE98, name ours
	void unk_301280(); // empty
	void DoBumpNoiseWhenPassengerPulledOut();
	void BeingDraggedFromCar();
	// LCS; only World.cpp still calls it, the train functions of PedAI.cpp are gone in VCS
	void SetPedPositionInTrain();
	// the third is new: without animations (vehicles in water)
	void SetEnterCar(CVehicle *, uint32, bool force = false);
	void SetEnterCar_AllClear(CVehicle *, uint32, uint32, bool force);
	void EnterCar();
	void QuitEnteringCar();
	void LeaveVehicleAtOnce(); // 0x1EE730, name ours: the destructors
	CPed *GetPedInObjective() { return m_pedInObjective; } // names ours
	CVehicle *GetCarInObjective() { return m_carInObjective; }
	void SetExitBoat(CVehicle *);
	void SetExitCar(CVehicle *, uint32);
	void ExitCar();
	static CVector GetPositionToOpenCarDoor(CVehicle *, uint32, CPed * = 0);
	void GetNearestDoor(CVehicle *, CVector &);
	bool GetNearestPassengerDoor(CVehicle *, CVector &);
	void GoToNearestDoor(CVehicle *);
	static void PedSetQuickDraggedOutCarPositionCB(CAnimBlendAssociation *, void *);
	static void PedSetDraggedOutCarPositionCB(CAnimBlendAssociation *, void *);
	bool GetNearestTrainDoor(CVehicle *, CVector &);
	uint8 GetNearestTrainPedPosition(CVehicle *, CVector &);
	void RegisterThreatWithGangPeds(CEntity *);
	bool FindBestCoordsFromNodes(CVector, CVector *);
	bool DuckAndCover();
	static CVector GetPositionToOpenCarDoor(CVehicle *, uint32, float, CPed * = 0);
	// the callers pass the ped and the component again
	static CVector GetLocalPositionToOpenCarDoor(CVehicle *, uint32, float, CPed *, uint32);
	void SetDuck(int32, bool = false);
	void Duck();
	void ClearDuck(bool);
	void InformMyGangOfAttack(CEntity *);
	static void PedAnimDoorCloseRollingCB(CAnimBlendAssociation *, void *);
	void SetSeekBoatPosition(CVehicle *);
	void SeekBoatPosition();
	bool IsRoomToBeCarJacked(CVehicle *veh); // 0x30A9E8, the parameter is new
	void AddInCarAnims(CVehicle *, bool);
	void RemoveDrivebyAnims();
	void RemoveInCarAnims(bool);
	bool PositionPedOutOfCollision();
	bool PositionPedOutOfCollisionSlow();
	bool PositionAnyPedOutOfCollision();
	bool WarpPedToNearLeaderOffScreen();
	bool WarpPedToNearEntityOffScreen(CEntity *);
	int32 KillCharOnFootArmed(CVector &, CVector &, CVector &);
	int32 KillCharOnFootMelee(CVector &, CVector &, CVector &);
	bool CanBeDamagedByThisGangMember(CPed *);
	bool IsFemale() { return m_nPedType == PEDTYPE_PROSTITUTE || m_nPedType == PEDTYPE_CIVFEMALE; }
	bool HasWeaponSlot(int32 slot) { return m_weapons[slot].m_eWeaponType != WEAPONTYPE_UNARMED; }
	CWeapon &GetWeapon(int32 slot) { return m_weapons[slot]; }
	CWeapon &GetWeaponInSlot(int32 slot) { return m_weapons[slot]; } // name ours (AttachPedToEntity)
	CWeapon *GetWeapon() { return &m_weapons[m_currentWeapon]; }
	void SetIsStanding(bool state) { bIsStanding = state; }
	void SetWasStanding(bool state) { bWasStanding = state; }
	void SetScriptObjectiveCompleted(bool on) { bScriptObjectiveCompleted = on; } // name ours
	RslElementGroup *GetClump() { return (RslElementGroup *)m_rslObject; }
	PedState GetPedState() { return m_nPedState; }
	eMoveState GetMoveState() { return m_nMoveState; }
	void ClearFollowPath();
	bool IsFollowingRoute(int16 routePoint, int16 routeType); // 0x3C1168, name ours; never with gbPathSeekForAll
	// 0x1009F8: when a mission char gets a target or shoots; the player's or a gun's flags in the ped
	void unk_1009f8(bool unk);
	void MoveToRootBone(); // 0x219DD8: moves the ped to where the root bone of the animation is
	void RemoveVehicleAimAnims(); // 0x216560: removes the animations 235..249 and 201..203 before the ped leaves a car
	// Accessors, one block of small functions in the original (0x218400 to 0x219D7C), no longer inline. Names ours;
	// those of the path are diverted to m_seek when the variable at 0x48A638 is set
	void SetDistanceToCountSeekDone(float dist); // 0x218400
	void SetSeekTarget(CEntity *target); // 0x218478
	void SetSeekPos(const CVector &pos); // 0x218500
	void SetFleeFrom(CEntity *entity); // 0x2185D0
	void SetFleeFromPos(const CVector2D &pos); // 0x218640
	void SetNextPathNode(CPathNode *node); // 0x2186B0
	void SetThreatEntity(CEntity *entity); // 0x2186E8
	void SetEventOrThreat(const CVector2D &pos); // 0x218738
	void ClearNextPathNode(); // 0x218750
	bool HasNextPathNode(); // 0x218758
	void GetNextPathNodePos(CVector2D &pos); // 0x218788
	void GetNextPathNodePos(CVector &pos); // 0x218818
	void SetPathNodeTimer(uint32 time); // 0x2188E0
	uint32 GetPathNodeTimer(); // 0x2188E8
	CVector GetFollowPathDestPos(); // 0x2188F0
	void SetFollowPathDestPos(const CVector &pos); // 0x218958
	CEntity *GetSeekTarget(); // 0x218990
	CVector GetSeekPos(); // 0x2189E0
	CEntity *GetFleeFrom(); // 0x218A48
	CVector2D GetFleeFromPos(); // 0x218A98
	void SetSeekPosFromTarget(); // 0x218AF8
	CEntity *GetThreatEntity(); // 0x218B38
	CVector2D GetEventOrThreat(); // 0x218B40
	void SetFollowPathWalkAroundEnt(CEntity *entity); // 0x218B58
	CEntity *GetFollowPathWalkAroundEnt(); // 0x218BA8
	CVector GetNextPathNodeOffsetPos(); // 0x218BC8, beside the path, by m_randomSeed
	CVector2D GetFollowPathNodePos(); // 0x218C20
	void SetSeekPosFromFollowPathNode(); // 0x218CE8
	bool NextPathNodeCrossesRoad(); // 0x218D48
	bool NextPathNodeHasTrafficLight(); // 0x218DB0
	void SetLastPathNodeFromNext(); // 0x218E18
	void unk_218e38(CPathNode *node); // 0x218E38, empty; called by Flee and WanderPath
	void unk_218e40(CPathNode *node); // 0x218E40, empty; called by WanderPath
	bool IsNextPathNodeOther(CPathNode *node); // 0x218E48
	bool FindNextWanderNode(uint8 oldDir, uint8 *newDir, bool skateable); // 0x218E90
	void SetFollowPathAbortDist(float dist); // 0x218F20
	float GetFollowPathAbortDist(); // 0x218F68
	bool IsFollowPathFinished(); // 0x218F98
	bool GetIsInWater() { return bIsInWater; } // name ours
	void SetFollowPathReached(); // 0x218FF0
	void SetSeekPosFromNextPathNode(float z); // 0x219018
	void SetPedInObjective(CPed *ped); // 0x219078
	void SetLastPedState(PedState state); // 0x2190C0
	void SetPedState(PedState state); // 0x219340
	void SetVehicleAnim(CAnimBlendAssociation *anim); // 0x219418
	CAnimBlendAssociation *GetVehicleAnim(); // 0x219438
	void SetCharCreatedBy(uint32 createdBy); // 0x219590, counts the mission peds
	void SetHeadingRate(float rate) { m_headingRate = rate; } // name ours
	void SetMyVehicle(CVehicle *vehicle); // 0x2195D8
	void RemoveFromVehicle(PedState state); // 0x219F08, name ours: takes the ped out of m_pMyVehicle and sets the state
	void SetCarInObjective(CVehicle *vehicle); // 0x219688
	void SetInVehicle(bool inVehicle); // 0x219CB8, empty: the member bInVehicle of LCS is gone
	uint16 GetTeam(); // 0x214AC0, reads 0x77C (team in a network game: CPlayerInfo::StealNetVehicle)
	int32 GetNearestDoor(class CNetVehicle *veh, CVector *doorPos); // 0x303F38: a vehicle of a network game
	bool IsRoomToEnterNetVehicle(class CNetVehicle *veh, CVector *doorPos); // 0x304438, name ours
	bool IsInVehicleState(); // 0x219CC0, by the state
	bool InVehicle(); // 0x219D50, m_pMyVehicle and IsInVehicleState
	// Animations of a ped: the group and the number go through ResolveAnim first (swimming, weapons). Names ours
	void FadeOutWrongAnims(RslElementGroup *clump); // 0x2153D0: those of the land in the water and the other way round
	void MapSwimAnim(RslElementGroup *clump, AssocGroupId *group, AnimationId *anim); // 0x215560
	void UnmapSwimAnim(RslElementGroup *clump, AssocGroupId *group, AnimationId *anim); // 0x2155F0
	void ResolveAnim(RslElementGroup *clump, AssocGroupId *group, AnimationId *anim); // 0x2156C0
	// 0x215868
	CAnimBlendAssociation *BlendAnimation(RslElementGroup *clump, AssocGroupId group, AnimationId anim, float delta);
	CAnimBlendAssociation *AddAnimation(RslElementGroup *clump, AssocGroupId group, AnimationId anim); // 0x215928
	CAnimBlendAssociation *GetAnimAssociation(RslElementGroup *clump, int32 anim); // 0x2159A8
	// 0x21A000, name ours: ASSOCGRP_PLAYER or one of its variants for the weapon in the hand
	AssocGroupId GetGroupForWeapon();
	void SwapSwimAnims(); // 0x1F31A0, name ours: replaces every animation when the ped enters or leaves the water
	bool IsShootingPassenger(); // 0x217A88: a passenger who may shoot (0x1D8 bit 3), not in a van
	bool IsVehicleShootTime(); // 0x216690: false in the pauses between the bursts out of a vehicle
	void ShootFromVehicle(); // 0x216768
	void ShootFromVehicleAt(CEntity *target); // 0x2168E8
	void StartVehicleAim(); // 0x216A10
	void AimFromQuad(const CVector &target); // 0x2175E8
	// 0x217AF8, for a script command: plays 413 or 414 of group 89 and shoots
	void AttackUsingFlyby(CEntity *target, int32 aim);
	void StopVehicleAim(); // 0x217950: ends the aiming out of a vehicle
	CVector GetGripPosition(); // 0x217E58
	void SetGripPosition(CEntity *entity, const CVector &pos); // 0x217F60
	void MoveNodeToGrip(int32 node); // 0x2180F0: moves the ped so that the bone is at the grip
	void MoveToGrip(); // 0x218298
	void SetGripFromNode(int32 node); // 0x2183C0
	void AimFromBike(const CVector &target); // 0x217188: aims at it from a bike
	void AimFromCar(const CVector &target); // 0x216B60: aims at it from a car
	uint64 GetWeaponBit() { return (uint64)1 << GetWeapon()->m_eWeaponType; } // inline, name ours
	void SetPrevMoveState(eMoveState state); // 0x1EF920
	void SetStoredMoveState(eMoveState state); // 0x1EF928
	uint32 GetPedType() { return m_nPedType; } // accessor: "a == x || a == y" is not folded into a range
	// name ours; types 13 and 15, tested where LCS compares with a constant that no ped has
	bool IsInPlayersGang() { return GetPedType() == PEDTYPE_GANG7 || GetPedType() == PEDTYPE_GANG9; }
	// name ours
	bool IsLawOrGuard()
	{
		switch (m_nPedType) {
		case PEDTYPE_COP:
		case PEDTYPE_GANG4:
		case PEDTYPE_GANG5: return true;
		}
		return false;
	}
	// 0x219A78, name ours: false if another ped near the victim already aims a gun at them
	bool IsFreeToAttack(CPed *victim);
	bool Dead() { return GetPedState() == PED_DEAD; }
	bool Dying() { return GetPedState() == PED_DIE; }
	bool IsDying() { return GetPedState() == PED_DIE; } // separate tests in the original (SetAnswerMobile)
	bool IsDead() { return GetPedState() == PED_DEAD; }
	void SetOnlySitsInRear(bool set) { bOnlySitsInRear = set; } // inline, name ours
	// the order of the original (SetIdle, UsesPathSeek)
	bool DyingOrDead() { return GetPedState() == PED_DEAD || GetPedState() == PED_DIE; }
	bool OnGround() { return GetPedState() == PED_FALL || GetPedState() == PED_DIE || GetPedState() == PED_DEAD; }
	bool OnGroundOrGettingUp() { return OnGround() || GetPedState() == PED_GETUP; }
	bool Fleeing() { return GetPedState() == PED_FLEE_ENTITY || GetPedState() == PED_FLEE_POS; } // name ours
	bool Jumping() { return GetPedState() == PED_JUMP || GetPedState() == PED_UNK_44; } // name ours
	bool IsInState68() { return GetPedState() == PED_DROWNING; } // name ours
	bool Driving() { return GetPedState() == PED_DRIVING; }
	bool EnteringCar() { return GetPedState() == PED_ENTER_CAR || GetPedState() == PED_CARJACK; }
	void UpdateBreath(); // 0x1F3060, name ours, called for the driver of a boat
	bool CanReach(CPed *other); // 0x21A158, name ours
	// 0x21A0D8, name ours: false for somebody in a plane or helicopter more than 3 m above z
	bool IsNotFlyingAbove(float z);
	void Drown(); // 0x2026F0, name ours
	bool TurnBodyTo(const CVector &pos, float slowness, bool always); // 0x203D18, name ours
	bool CanStepBackFrom(CEntity *entity); // 0x2041A0, name ours
	void SetStepBack(CEntity *entity, float distance); // 0x2043B8, name ours: PED_UNK_39
	bool StepBack(); // 0x2044E0, name ours
	void ClearStepBack(); // 0x2045B0, name ours
	bool StopsBeforeDrops(); // 0x2048F0, name ours
	void FindSeekNodes(); // 0x204A10, name ours
	void SetDrowning(); // 0x202208, name ours: PED_DROWNING
	CAnimBlendAssociation *GetWalkAnim(); // 0x1EFE90, name ours
	bool IsOffBalance(); // 0x1FA830, name ours
	void SetScriptTarget(CEntity *entity); // 0x1FA430, sets the entity at 0x824 (threat) with the references
	// 0x1FDA30, name ours: whether the state of the ped allows an animation of the script
	bool CanPlayAnim(CAnimBlendAssociation *assoc);
};
bool IsPedPointerValid(CPed *ped);
inline cPedFight *
GetFight(CPed *ped)
{
	return ped->GetFightObject();
}
#include "wanted.h"
// COP_BIKE: new, model 119, armed as COP_STREET
enum eCopType { COP_STREET, COP_FBI, COP_SWAT, COP_HELI_SWAT, COP_ARMY, COP_MIAMIVICE, COP_BIKE };
class CPlayerInfo;
#include "playertargets.h"
// what the player can aim at, PlayerAim.cpp
struct tAimTarget { // size 0x1C ok
	CVector2D m_dir; // 0x00, to the target
	CEntity *m_entity; // 0x08
	float m_distance; // 0x0C
	float m_heading; // 0x10, 0 is north
	float m_angle; // 0x14, between the forward vector and the target, never negative
	int32 m_skip; // 0x18

	CPed *GetPed() { return (CPed *)m_entity; }
	bool operator<(const tAimTarget &b) const { return m_heading < b.m_heading; }
};
struct tAimPriority {
	int32 m_priority;
	bool (*m_test)(tAimTarget *target);
};
enum { NUM_AIM_PRIORITIES = 10 };
class CPlayerFight {
public: // size 0x18B0 ok (constructor of CPlayerPed), name ours: the fight system of the player
	int32 unk_0000; // 0 (constructor of CPlayerPed)
	cPedFightPlayer m_fight; // 0x4 ok
	cPlayerFightAttackers m_attackers; // 0x9C, returned by the virtual function at vtable 0x78
	uint8 unk_A8[8];
	CPlayerTargets m_targets; // 0xB0 ok, updated in every frame
	_STL::list<tAimTarget> m_aimTargets; // 0x1770 ok, PlayerAim.cpp
	tAimPriority m_aimPriorities[NUM_AIM_PRIORITIES]; // 0x1778, the highest one first
	uint8 unk_17C8[8];
	// 0x17D0 ok, 0x20 bytes each; m_vecSafePos and m_pPedAtSafePos in LCS, the two bits (at 0x17E4) are new
	struct {
		CVector pos;
		CPed *ped;
		uint8 bBehindObject : 1; // name ours
		uint8 unk_1 : 1;
	} m_safePositions[6];
	CPed *m_pMeleeList[6]; // 0x1890 ok
	uint8 unk_18A8[8];
	CPlayerFight() : unk_0000(0) {}
	~CPlayerFight(); // 0x477700, inline; defined after its use in PlayerPed.cpp: called, not expanded
};
// size 0xD20 ok; offsets from the constructor (0x22F708) and the comparison with LCS
class CPlayerPed : public CPed {
public:
	CWanted m_Wanted; // 0x900 ok
	CCopPed *m_pArrestingCop; // 0xC60
	float m_fMoveSpeed; // 0xC64
	float m_fMaxStamina; // 0xC68
	uint32 m_nHitAnimDelayTimer; // 0xC6C
	float m_fAttackButtonCounter; // 0xC70
	CEntity *m_pEvadingFrom; // 0xC74
	int32 m_nTargettableObjects[4]; // 0xC78
	uint32 m_nAdrenalineTime; // 0xC88
	CVector m_vecTargetMarkPos; // 0xC90
	uint8 unk_CA0[8];
	float m_fWalkAngle; // 0xCA8
	float m_fFPSMoveHeading; // 0xCAC
	float m_fAttachedCamMaxAlpha, m_fAttachedCamMinAlpha; // 0xCB0, 0
	RslElement *m_pMinigunTopAtomic; // 0xCB8
	float m_fGunSpinSpeed; // 0xCBC
	float m_fGunSpinAngle; // 0xCC0
	uint32 m_nPadDownPressedInMilliseconds; // 0xCC4
	int8 m_nSelectedWepSlot; // 0xCC8 ok
	uint8 m_nEvadeAmount; // 0xCC9
	uint8 m_nDrunkenness; // 0xCCA
	uint8 m_nDrunkCountdown; // 0xCCB
	uint8 m_nAimAgainFrames; // 0xCCC
	uint32 m_nFadeDrunkenness : 1; // 0xCCD: flags; bit 40 of the 64-bit word at 0xCC8
	uint32 m_bHaveTargetSelected : 1;
	uint32 m_bSpeedTimerFlag : 1;
	uint32 m_bAdrenalineActive : 1;
	uint32 m_bCanBeDamaged : 1;
	uint32 m_bNoPosForMeleeAttack : 1;
	uint32 bUnkCCD_6 : 1; // unk_BAC of LCS
	uint32 bUnkCCD_7 : 1;
	uint32 m_bHasLockOnTarget : 1; // 0xCCE, bit 48
	uint32 bCannotSprint : 1; // new
	uint32 bUnkCCE_2 : 1; // new
	uint32 m_bFreeAim : 1; // bit 51, name ours: 0 when the target is locked
	uint32 bDriveByAimsAhead : 1; // new
	uint32 bForcedFreeAim : 1; // new
	uint32 bAttackPointsSearched : 1; // new, FindNewAttackPoints
	uint32 bIsDeactivated : 1; // new, DeactivatePlayerPed
	bool GetFreeAim() { return m_bFreeAim; }
	bool HasTarget(); // inline in PlayerPed.cpp, name ours
	bool AimsFreelyFromVehicle() { return m_bFreeAim && m_pMyVehicle && InVehicle(); } // name ours
	float m_fCurrentStamina; // 0xCD0
	float m_fStaminaProgress; // 0xCD4
	uint32 m_nSpeedTimer; // 0xCD8
	uint8 unk_CDC[4];
	uint32 m_nLastBusFareCollected; // 0xCE0
	uint8 unk_CE4[8];
	CPlayerFight *m_pFight; // 0xCEC ok, name ours; holds the safe positions and the melee list of LCS
	int32 unk_CF0, unk_CF4;
	CEntity *m_pFreeAimTarget; // 0xCF8, name ours
	CVector m_vecLastVehiclePos; // 0xD00
	int16 m_nAttackDirToCheck; // 0xD10
	// 0xD12: 1 quad damage, 2, 4, 0x10 and 0x20 other bonuses of a network game (0x239420 to 0x239450, 0x23ADA0)
	uint8 m_multiplayerFlags;
	CEntity *m_pLastTarget; // 0xD14, a reference: the last target
	int32 m_bCentreBlipVisible; // 0xD18, name of the Lua function that sets it
	int32 unk_D1C; // 0
	static bool bDontAllowWeaponChange; // 0x3D9034
	CPlayerPed(int32 model); // 0x22F708; the parameter is new
	~CPlayerPed();
	bool unk_23ad18(); // 0x23AD18, always false
	void SetDeadPedAsOpponent(); // 0x230348: something with the peds nearby (nasty game, no target, not in a vehicle)
	void MarkVisiblePeds(); // 0x237A00, name ours
	bool SetFirstPersonWeaponMode(); // 0x235C70, name ours; false for the M16 view of the other weapons
	void TurnToTarget(); // 0x236F80, name ours: m_fRotationDest towards m_pPointGunAt
	bool HasBonus() const; // 0x2393A8, name ours
	bool HasBonus2() const; // 0x239430
	bool HasBonus4() const; // 0x239440
	bool HasBonus20() const; // 0x23ADA0
	void RestoreCarHandling(); // 0x239450, name ours: takes the bonus of GiveCarHandling back
	uint8 *GetMultiplayerFlags(); // 0x2393A0, name ours
	// Empty functions that the network game calls, a remainder of the PSP version; the first three get a time in
	// milliseconds
	void unk_2394a8(int32 time);
	void unk_2394b0(int32 time);
	void unk_2394b8(int32 time);
	void unk_23adb0();
	void unk_23adb8();
	void CheatWantedLevel(int32 level); // 0x23A300
	bool HandleSprintEnergy(bool sprint, float use); // 0x23A870, name after San Andreas
	float ControlButtonSprint(int32 type); // 0x23A948, name after San Andreas; type: line of the table 0x486F90
	float GetButtonSprintResults(int32 type); // 0x23AB80, name after San Andreas
	CEntity *GetFreeAimTarget(); // 0x23AC08
	void StopFreeAim(); // 0x23ADC0, name ours
	void StartFreeAim(); // 0x2394D8, name ours
	// 0x23AE08, name ours, true while a partial animation with flag 0x40000 plays: no movement animations then
	bool IsPlayingFullSwimAnim();
	void SetFightStyles(); // 0x22FB98, name ours
	void ProcessFight(CPad *padUsed); // 0x2357F8, name ours
	CPlayerTargets *GetTargets(); // 0x23ADF0, name ours
	static void SetupPlayerPed(int32 index, int32 model);
	static void DeactivatePlayerPed(int32);
	static void ReactivatePlayerPed(int32);
	void SetInitialState();
	void ProcessControl();
	void ReApplyMoveAnims();
	void SetRealMoveAnim();
	void UseSprintEnergy();
	void RestoreSprintEnergy(float);
	float DoWeaponSmoothSpray();
	void PlayerControl1stPersonRunAround(CPad *padUsed); // 349b00, name from Vice City
	// 0x233920, new, name ours
	void PlayerControlZelda(CPad *);
	void DoJumpingStuff(CPad *);
	void ProcessSprint(CPad *);
	void PlayIdleAnimations(CPad *);
	void PlayerControlFighter(CPad *);
	void PlayerControlSniper(CPad *);
	void PlayerControlM16(CPad *);
	void PlayerControlFreeAim(CPad *);
	bool DoesPlayerWantNewWeapon(eWeaponType, bool);
	void ProcessPlayerWeapon(CPad *);
	void ProcessWeaponSwitch(CPad *);
	void UpdateCameraWeaponModes(CPad *);
	void MakeChangesForNewWeapon(int32);
	void MakeChangesForNewWeapon(eWeaponType);
	void ProcessAnimGroups();
	void ClearWeaponTarget(bool unk = false);
	void RotatePlayerToTrackTarget();
	bool MovementDisabledBecauseOfTargeting();
	void SetWantedLevel(int32);
	void SetWantedLevelNoDrop(int32);
	void RunningLand(CPad *);
	void MakeObjectTargettable(int32);
	bool DoesTargetHaveToBeBroken(CVector, CWeapon *);
	bool CanIKReachThisTarget(CVector, CWeapon *, bool);
	void KeepAreaAroundPlayerClear();
	CPlayerInfo *GetPlayerInfoForThisPlayerPed();
	void DoStuffToGoOnFire();
	void AnnoyPlayerPed(bool);
	void ClearAdrenaline();
	void FindNewAttackPoints();
	void UpdateMeleeAttackers();
	void GetMeleeAttackCoords(CVector &, int8, float);
	void RemovePedFromMeleeList(CPed *);
	void SetNearbyPedsToInteractWithPlayer();
	bool HasQuadDamage() const;
	void GiveCarHandling(uint32);
	CVector GetInitialFreeAimPosition() const;
	void Render();
	// 0x78, 0x74, 0x70 .. of the vtable, names ours
	cPedFight *GetFightObject();
	cPedFight *unk_vt74();
	cFightAttackers *GetFightAttackers();
	void SetWeaponLockOnTarget(CEntity *);
	void ProcessVehicleAim();
	void SetMoveAnim(CAnimBlendAssociation *except = 0) {}
	void SetFightStyle(); // 0x22FEF0, sets the style of the player's fight after the death
	void SetSelectedWeaponSlot(int32 slot) { m_nSelectedWepSlot = slot; } // name ours (CDarkel, end of a rampage)
};
// the choice of the target, PlayerAim.cpp; instead of FindWeaponLockOnTarget and FindNextWeaponLockOnTarget of LCS
void InitAimPriorities(CPlayerPed *player); // 0x2D66C8
bool FindAimTarget(CPlayerPed *player); // 0x2D68C8
bool FindNextAimTarget(CPlayerPed *player, int32 left); // 0x2D6DC0
bool CollectAimTargets(CPlayerPed *player); // 0x2D7240, true: there is at least one
class CStinger;
// layout of LCS + 0x110, size 0x950; offsets from the constructor (0x352D08 in LCS)
class CCopPed : public CPed {
public:
	CVehicle *m_nRoadblockVeh; // 0x900
	float m_fDistanceToTarget; // 0x904
	bool m_bIsInPursuit; // 0x908 ok
	bool m_bIsDisabledCop; // 0x90C
	bool field_5FE; // 0x910
	bool m_bBeatingSuspect; // 0x914
	bool m_bStopAndShootDisabledZone; // 0x918 ok
	bool m_bDragsPlayerFromCar; // 0x91C
	bool m_bZoneDisabled; // 0x920
	float m_fAbseilPos; // 0x924
	eCopType m_nCopType; // 0x928 ok
	bool m_bThrowsSpikeTrap; // 0x92C
	CEntity *m_pRopeEntity; // 0x930
	uint32 m_nRopeID; // 0x934
	uint32 m_nHassleTimer; // 0x938
	uint32 field_61C; // 0x93C ok
	CStinger *m_pStinger; // 0x940 ok
	int32 field_624; // 0x944
	int8 field_628; // 0x948 ok
	CCopPed(eCopType type, int32 modifier = 0);
	~CCopPed();
	void ClearPursuit();
	void ProcessControl();
	void SetArrestPlayer(CPed *);
	void SetPursuit(bool);
	void ArrestPlayer();
	void ScanForCrimes();
	void CopAI();
	void ProcessHeliSwat();
	void ProcessStingerCop();
	void SetWeaponOfType(); // 0x328200, name ours: the weapon for m_nCopType
};
// layout of LCS + 0x110, size 0x960; offsets from the constructor (0x264B50 in LCS)
class CCivilianPed : public CPed {
public:
	bool m_bLookForVacantCars; // 0x900 ok
	uint32 m_nLookForVacantCarsCounter; // 0x904
	bool m_bStealCarEvenIfThereIsSomeoneInIt; // 0x908
	bool m_bJustStoleACar; // 0x90C
	int32 m_nStealWishList[16]; // 0x910 ok
	bool m_bLikesAttractors; // 0x950 ok
	int32 m_nAttractorCycleState; // 0x954
	CCivilianPed(ePedType, uint32);
	~CCivilianPed(); // 0x2D8728
	void CivilianAI();
	void ProcessControl();
	void UseNearbyAttractors();
	bool IsAttractedTo(int32) const;
	void EnterVacantNearbyCars();
	bool IsOnStealWishList(int32 model);
};
class CAccident;
class CFire;
enum EmergencyPedState {
	EMERGENCY_PED_READY = 0,
	EMERGENCY_PED_DETERMINE_NEXT_STATE = 1,
	EMERGENCY_PED_START_CPR = 2,
	EMERGENCY_PED_FLAG_4 = 4,
	EMERGENCY_PED_FLAG_8 = 8,
	EMERGENCY_PED_FACE_TO_PATIENT = 0x10,
	EMERGENCY_PED_PERFORM_CPR = 0x20,
	EMERGENCY_PED_STOP_CPR = 0x40,
	EMERGENCY_PED_STAND_STILL = 0x80,
	EMERGENCY_PED_STOP = 0x100
};
class CEmergencyPed : public CPed {
public: // size 0x920; offsets from the constructor (0x2E48E0 in LCS)
	CPed *m_pRevivedPed; // 0x900 ok
	uint32 m_nEmergencyPedState; // 0x904 ok
	CAccident *m_pAttendedAccident; // 0x908
	CFire *m_pAttendedFire; // 0x90C
	int32 field_1360; // 0x910
	bool m_bStartedToCPR : 1; // 0x914
	CEmergencyPed(uint32);
	~CEmergencyPed();
	bool InRange(CPed *);
	void ProcessControl();
	void FiremanAI();
	void MedicAI();
};
CPlayerPed *FindPlayerPed();
class CVehicle *FindPlayerTrain(); // 0x24A3E0, PlayerInfo.cpp
CVector FindPlayerCoors();
// must follow CPed, see weapon.h
inline bool
CWeaponInfo::IsFlagSet(uint32 flag) const
{
	return (m_Flags & flag) != 0;
}
// name ours; the peds near a ped and, after them, the peds of the other players
inline int32
GetNumNearPeds(CPed *ped)
{
	return ped->m_numNearPeds + ped->m_numNearNetPeds;
}
inline void
GetPedMidPosition(CPed *ped, CVector &pos)
{
	ped->m_pedIK.GetComponentPosition(pos, PED_MID);
} // name ours
void VehicleAimAnimCB(CAnimBlendAssociation *assoc, void *arg); // 0x2161F8
bool IsBikerGang(ePedType pedType); // 0x219A68, the fourth gang
