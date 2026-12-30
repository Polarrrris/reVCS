// What the ped code uses of classes that have no header yet
#pragma once
#include "animblend.h"
#include "ped.h"
#include "modelinfo.h"
RslTAnimTree *GetAnimTreeFromSkinElementGroup(RslElementGroup *group);
#include "playerinfo.h"
#include "pedattractor.h"
#include "shadows.h"
#include "game.h"
#include "visibility.h"
#include "ZoneCull.h"
#include "windmodifiers.h"
#include "specialfx.h"
#include "streaming.h"
#include "modelindices.h"
#include "general.h"
#include "object.h"
#include "cranes.h"
#include "buoyancy.h"
#include "stinger.h"
#include "heli.h"
#include "weaponeffects.h"
float tanf(float);
float powf(float, float);
typedef RslRGBA CRGBA_;
#define TIMECYCLE pTimeCycle
#include "audiomanager.h"
#define FEET_OFFSET 1.04f
#define NUMPEDS 71 // ok (IsPedPointerValid_NotInWorld)
extern int16 nThreatReactionRangeMultiplier;
bool RslElementDestroy(RslElement *element);
bool RslNodeDestroy(RslNode *node);
void FinishTalkingOnMobileCB(CAnimBlendAssociation *assoc, void *arg);
void StartTalkingOnMobileCB(CAnimBlendAssociation *assoc, void *arg);
void RemoveAnimsFromAnimationBlock(RslElementGroup *group, const char *block);
bool IsEntityPointerValid(CEntity *entity);
bool IsPedPointerValid(CPed *ped);
bool IsPedPointerValid_NotInWorld(CPed *ped);
enum { MI_PGA = 91, MI_PGB = 92, MI_MOBILE = 330, MI_MINIGUN = 362, MI_MINIGUN2 = 366 }; // ok
void PlayRandomAnimationsFromAnimBlock(CPed *ped, AssocGroupId group, uint32 firstAnim, int32 numAnims);
#define MYRAND_MAX 0x7FFFFFFF
#ifndef SQR
#define SQR(x) ((x) * (x))
#endif
// resource data; PedAnimInfo points to it. In VCS a table: the end position of an animation, found by group and
// animation (0x30B280)
struct CPedAnimInfo {
	struct Entry {
		int32 groupId;
		int32 animId;
		CVector offset;
	}; // 0x20 bytes
	int32 numEntries; // 0x00 ok
	Entry entries[1]; // 0x10 ok, as many as numEntries
	CVector *GetOffset(int32 groupId, int32 animId); // 0x30B280, name ours; the first entry if there is none
};
extern CPedAnimInfo *PedAnimInfo;
// 0x1C bytes
struct FightMove {
	AnimationId animId;
	float startFireTime, endFireTime, comboFollowOnTime, strikeRadius, extendReachMultiplier;
	uint8 hitLevel, damage, flags;
};
extern FightMove *tFightMoves; // 0x3D4B14
// 0x18 bytes, CPed::Say
struct CPedCommentTime {
	uint32 field_0, field_4;
	uint32 m_nFixedDelayTime, m_nOverrideFixedDelayTime, field_10, field_14;
};
extern CColPoint gaTempSphereColPoints[];
extern RslTexture *gpBloodPoolTex;
class CRopes {
public:
	static bool FindCoorsAlongRope(uint32 id, float t, CVector *coors);
	static void SetSpeedOfTopNode(uint32 id, CVector speed);
	static bool RegisterRope(uint32 id, CVector pos, bool moveUp);
};
#include "routenode.h"
#define CHECK_NEARBY_THINGS_MAX_DIST 15.0f
#define ENTER_CAR_MAX_DIST 50.0f // 30 in Vice City and LCS
#define CAN_SEE_ENTITY_ANGLE_THRESHOLD DEGTORAD(60.0f)
#define GAME_SPEED_TO_CARAI_SPEED 60.0f
#define DOOMAUTOAIMING_MAXDIST 9000.0f
#define CAR_DRIVEBYAUTOAIMING_MAXDIST 2.5f
enum { MI_VICE1 = 97, MI_VICE2, MI_VICE3, MI_VICE4, MI_VICE5, MI_VICE6, MI_VICE7, MI_VICE8 }; // LCS numbers
// not the numbers of Vice City. 1, 2, 3..8, 12..18 from the code (3..8 play the reaction 51..56 = ANIM_STD_HIT_LHOOK..)
enum PedFightMoves {
	FIGHTMOVE_NULL,
	FIGHTMOVE_IDLE,
	FIGHTMOVE_SHUFFLE_F,
	FIGHTMOVE_LHOOK,
	FIGHTMOVE_RHOOK,
	FIGHTMOVE_UPPERCUT,
	FIGHTMOVE_HEADBUTT,
	FIGHTMOVE_FRONTKICK,
	FIGHTMOVE_ROUNDHOUSE,
	FIGHTMOVE_GROUNDKICK = 12,
	FIGHTMOVE_HITFRONT,
	FIGHTMOVE_HITBACK,
	FIGHTMOVE_HITRIGHT,
	FIGHTMOVE_HITLEFT,
	FIGHTMOVE_HITONFLOOR,
	FIGHTMOVE_HITBEHIND,
	NUM_FIGHTMOVES
};

inline void
CPed::TransformToNode(CVector &pos, int32 node) // inlined everywhere: IsPedHeadAbovePos, StartFightDefend
{
	RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(GetClump());
	int32 idx = RslTAnimIDGetIndex(tree, m_pFrames[node]->nodeID);
	RslMatrix *mats = RslTAnimTreeGetMatrixArray(tree);
	RslV3TransformPoints(&pos, &pos, 1, &mats[idx]);
}
inline CVector
CPed::GetNodePosition(int32 node)
{
	CVector pos(0.0f, 0.0f, 0.0f);
	TransformToNode(pos, node);
	return pos;
}
extern const uint16 aHitSounds[][10]; // 0x3B3E80, name ours: sound of a fight move (row) on the hit victim's move
#define PAD_MOVE_TO_GAME_WORLD_MOVE 60.0f
#define INT32_MAX 0x7FFFFFFF
#define NUMPEDROUTES 200
#define ENTER_CAR_MAX_DIST 50.0f // 30 in Vice City and LCS
extern uint16 nPlayerInComboMove;
enum { MI_FIRST_VEHICLE = 130, MI_LAST_VEHICLE = 217 }; // 87 vehicle models (CCivilianPed::CCivilianPed)
#define FLT_MAX 3.402823466e+38f
#define AEHANDLE_IS_OK(h) ((h) >= 0)
#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 448
enum { AREA_MALL = 4 };
void Error(const char *format, ...);
extern int32 gFrequencyOfAttractorAttempt; // 0x3D8AEC
extern float gDistanceToSeekAttractors, gMaxDistanceToAttract; // 0x3D8ADC, 0x3D8AE0
extern float fReloadAnimSampleFraction[5]; // 0x3939F8
extern float fPlayerAimScaleDist, fPlayerAimScale, fSeaSparrowAimingAngle, fHunterAimingAngle;
// 24 bytes
struct tPedCommentWaitTime {
	uint32 m_nFixedTime, m_nMaxRandomTime, m_nMinDelay, m_nMaxDelay, m_nLastCommentedTime, m_nTime;
};
#include "tempcolmodels.h"
#include "audioscriptobject.h"
void CamShakeNoPos(CCamera *cam, float strength);
// 0x18 ok (ServiceTalking); names of the last two and unk ours
struct PedAudioData {
	int32 m_nFixedDelayTime, m_nOverrideFixedDelayTime;
	uint32 m_nOverrideMaxRandomDelayTime;
	int32 m_nMaxRandomDelayTime;
	uint32 m_nRepeatDelay, m_nNextTime;
};
extern PedAudioData CommentWaitTime[58]; // 0x485AA8
inline bool
faststrcmp(const char *str1, const char *str2)
{
	for (; *str2; str1++, str2++)
		if (*str2 != *str1)
			return true;
	return *str1 != 0 ? true : false;
}
// ok (CPed::Fight, ChooseAttackAI)
const int32 FIGHTMOVE_MELEE1 = 9, FIGHTMOVE_MELEE2 = 10, FIGHTMOVE_MELEE3 = 11, FIGHTMOVE_IDLE2NORM = 19;
#define NUM_STD_ANIMS ((AnimationId)169)
extern float gfFightGroundRange, gfFightRange, gfFightMaxRange; // 0x3D4B08, 0x3D4B0C, 0x3D4B10, names ours
int32 GetPedState(CPhysical *ped); // 0x1BA200
extern int32 idleAnimBlockIndex; // 0x3D902C

#define SCREEN_STRETCH_X(a) (a)
int32 ConvertPedNode2BoneTag(int32 node); // 0x2F45E0, name from Vice City
RslMatrix *RslMatrixScale(RslMatrix *matrix, const RslV3 *scale, RslOpCombineType op);
RslNode *RslNodeUpdateObjects(RslNode *node);
RslElement *ElementDefaultRenderCallBack(RslElement *element);
struct tElementGroupAnimData { // CAnimBlendClumpData of Vice City
	CAnimBlendAssociation *firstAssoc; // 0x00 ok
	CAnimBlendAssociation *lastAssoc; // name ours, not used
	int32 numNodes; // 0x08
	CVector2D *velocity; // 0x0C ok (CPed::SetModelIndex)
	AnimBlendNodeData *frames; // 0x10 ok
};
// names ours
inline tElementGroupAnimData *
GetAnimData(RslElementGroup *group)
{
	return (tElementGroupAnimData *)RslElementGroupGetAnimBlend(group);
}
// name ours; vector on the stack (CWeapon::DoTankDoomAiming)
inline float
Distance(const CVector &a, const CVector &b)
{
	CVector dist = a - b;
	return dist.Magnitude();
}
