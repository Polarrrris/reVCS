// Ped.cpp. Follows Vice City, adapted to the LCS code
#include "formats.h"
#include "tinyxml.h"
#include "ped.h"
#include "pedfight.h"
#include "animation.h"
#include "modelinfo.h"
#include "world.h"
#include "vehicle.h"
#include "object.h"
#include "general.h"
#include "timer.h"
#include "pools.h"
#include "streaming.h"
#include "camera.h"
#include "dmaudio.h"
#include "surface.h"
#include "weather.h"
#include "stats.h"
#include "pad.h"
#include "pathfind.h"
#include "population.h"
#include "fire.h"
#include "pickups.h"
#include "gamelogic.h"
#include "tracknode.h"
#include "waterborder.h"

extern "C" void FlushCache(int32 mode);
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
#include "colstore.h"
#include "seekway.h"
#include "obstacleway.h"
#include "gridwalk.h"
#include "gangs.h"
#include "netped.h"
#ifdef LCS_LIBRW
#include "../extras/mouselook.h"
#endif

bool IsBikerGang(ePedType type); // 0x219A68
// variables of this file (read through $gp)
bool CPed::bNastyLimbsCheat = false; // 0x3D4E88
int32 unk_486D94 = 0; // not used
int32 unk_486D98 = 0; // not used
int32 CPed::nCloseBlockedLosWaitTime = 1500; // 0x3D4E94
int32 CPed::nFarBlockedLosWaitTime = 3000; // 0x3D4E98
bool CPed::bFannyMagnetCheat; // 0x3D4E8C
CVector2D CPed::ms_vec2DFleePosition; // 0x3D9860
//! GUESS: nobody reads it any more, only its value is certain
CVector gUnk4FE9A0 = CVector(0.0f, 0.0f, -0.5f);
CColPoint aTempPedColPts[32]; // 0x426F60
CVector vecTestTemp = CVector(-1.0f, -1.0f, -1.0f);

extern CColPoint aTempPedColPts[32];
extern float gfTommyFatness;
static void particleProduceFootSplash(CPed *ped, const CVector &pos, float size, int times);
static void particleProduceFootDust(CPed *ped, const CVector &pos, float size, int times);
static float fWindShake1 = 0.2f; // 0x3D4EB4, names of these three ours
static float fWindShake2 = 0.1f; // 0x3D4EB8
static float fWindShake3 = 0.2f; // 0x3D4EBC
float unk_486DB0 = 0.7f; // not used
float unk_486DB4 = 0.65f; // not used

//! FAKE: the compiler's tables show that 24 to 27 more instructions stood in this constructor, all of which it then
//! removed. Setting the 12 flags twice gives that number; what really stood there is not known
#define TWICE(x) \
	x; \
	x
CPed::CPed(uint32 pedType)
	: m_pGripEntity(NULL), m_vecAnimMoveDelta(0.0f, 0.0f), m_pedIK(this), m_fHealth(100.0f), m_fArmour(0.0f),
	  m_fSprintCounter(0.0f), m_nPedType(pedType), bMovesWithoutCollision(false), unk_78B(0),
	  m_nNoPathSearchDistance(5), m_pScriptTarget(NULL), m_fMaxHealth(100.0f), m_objective(OBJECTIVE_NONE),
	  m_nLockOnPriority(0), m_nPedState(PED_IDLE), m_nWaitState(WAITSTATE_FALSE)
{
	m_type = ENTITY_TYPE_PED;
	CharCreatedBy = RANDOM_CHAR;
	m_nVoice = -1;
	m_obstacle.m_pEntity = NULL;
	m_prevObjective = OBJECTIVE_NONE;
	m_leader = NULL;
	m_fFootStepAnimTime = 10.0f;
	SetPedPhysics(true);
	SetUseCollisionRecords(true);
	SetPedInObjective(NULL);
	m_attractorHeading = 0.0f;
	m_carInObjective = NULL;
	m_pMyVehicle = NULL;
	m_pVehicleAnim = NULL;
	m_vecOffsetSeek = CVector(0.0f, 0.0f, 0.0f);
	m_positionInQueue = -1;
	m_attractor = NULL;
	m_pedFormation = FORMATION_UNDEFINED;
	m_collidingThingTimer = 0;
	m_nPedStateTimer = 0;
	m_action = CVector2D(0.0f, 0.0f);
	m_phoneTalkTimer = 0;
	m_stateUnused = 0;
	m_leaveCarTimer = 0;
	m_getUpTimer = 0;
	m_attackTimer = 0;
	m_timerUnused = 0;
	m_lookTimer = 0;
	m_chatTimer = 0;
	m_shootTimer = 0;
	m_carJackTimer = 0;
	m_objectiveTimer = 0;
	m_duckTimer = 0;
	m_duckAndCoverTimer = 0;
	m_bloodyFootprintCountOrDeathTime = 0;
	m_moved = CVector2D(0.0f, 0.0f);
	m_fRotationCur = 0.0f;
	m_headingRate = 15.0f;
	m_vehDoor = CAR_DOOR_LF;
	m_fRotationDest = 0.0f;
	m_pCurrentPhysSurface = NULL;
	m_vecOffsetFromPhysSurface = CVector(0.0f, 0.0f, 0.0f);
	SetSeekPos(CVector(0.0f, 0.0f, 0.0f));
	m_acceptableHeadingOffset = 0.1f;
	m_distanceToCountSeekDone = 1.0f;
	m_wepSkills = 0;
	m_walkAroundType = WALKAROUND_ANY;
	m_pSeekTarget = NULL;
	m_fleeFrom = NULL;
	m_followPathDestPos = CVector(0.0f, 0.0f, 0.0f);
	for (int i = 0; i < 8; i++)
		m_pathNodesToGo[i] = NULL;
	m_pLastPathNode = NULL;
	m_routeLastPoint = -1;
	m_followPathWalkAroundEnt = NULL;
	m_followPathTargetEnt = NULL;
	m_pCurPathNode = NULL;
	m_threatEntity = NULL;
	m_nNumPathNodes = 0;
	m_nCurPathNodeId = 0;
	m_routeStartPoint = 0;
	m_routePointsPassed = 0;
	m_routeType = 0;
	ClearNextPathNode();
	SetPathNodeTimer(0);
	m_followPathMoveState = PEDMOVE_NONE;
	m_phoneId = -1;
	bRunningToPhone = false;
	m_lastAccident = 0;
	SetFleeFromPos(CVector(0.0f, 0.0f, 0.0f));
	m_fleeTimer = 0;
	m_threatEx = NULL;
	m_vecSpotToGuard = CVector(0.0f, 0.0f, 0.0f);
	m_fBreath = 1.0f;
	m_radiusToGuard = 0.0f;
	m_nWaitTimer = 0;
	m_pCollidingEntity = NULL;
	SetLastPedState(PED_NONE);
	SetMoveState(PEDMOVE_STILL);
	SetPrevMoveState(PEDMOVE_NONE);
	SetStoredMoveState(PEDMOVE_NONE);
	m_fLookDirection = 0.0f;
	unk_788 = -1;
	m_pFire = NULL;
	m_pPointGunAt = NULL;
	m_pLookTarget = NULL;
	m_pCurSurface = NULL;
	m_wanderRangeBounds = NULL;
	m_pedStats = NULL;
	m_nPathDir = 0;
	m_threatFlags = 0;
	m_threatCheckTimer = 0;
	m_threatCheckInterval = CGeneral::GetRandomNumberInRange(250, 1000);
	m_fMass = 70.0f;
	m_fTurnMass = 100.0f;
	m_fAirResistance = 0.4f / m_fMass;
	m_fElasticity = 0.05f;
	bHasWaitedForCollision = false;
	m_shotTime = 0;
	m_ceaseAttackTimer = 0;
	m_bodyPartBleeding = -1;
	bIsStanding = false;
	bWasStanding = false;
	bIsAttacking = false;
	bIsPointingGunAt = false;
	bIsLooking = false;
	bKeepTryingToLook = false;
	bKeepsLooking = false;
	bIsRestoringLook = false;
	bIsAimingGun = false;
	bIsRestoringGun = false;
	bCanPointGunAtTarget = false;
	bIsTalking = false;
	bIsInTheAir = false;
	bIsLanding = false;
	bIsRunning = false;
	bHitSomethingLastFrame = false;
	bVehEnterDoorIsBlocked = false;
	bCanPedEnterSeekedCar = false;
	TWICE(bRespondsToThreats = true);
	TWICE(bRenderPedInCar = true);
	bChangedSeat = false;
	bUpdateAnimHeading = false;
	bBodyPartJustCameOff = false;
	bIsShooting = false;
	bFindNewNodeAfterStateRestore = false;
	bGonnaInvestigateEvent = false;
	bPedIsBleeding = false;
	bStopAndShoot = false;
	bIsPedDieAnimPlaying = false;
	bUsePedNodeSeek = false;
	bObjectiveCompleted = false;
	bScriptObjectiveCompleted = false;
	bKindaStayInSamePlace = false;
	bBeingChasedByPolice = false;
	bNotAllowedToDuck = false;
	bCrouchWhenShooting = false;
	bIsDucking = false;
	bGetUpAnimStarted = false;
	bFleeAfterExitingCar = false;
	bWanderPathAfterExitingCar = false;
	bIsLeader = false;
	bDontDragMeOutCar = false;
	bWillBeQuickJacked = false;
	bCancelEnteringCar = false;
	bObstacleShowedUpDuringKillObjective = false;
	bDuckAndCover = false;
	bStillOnValidPoly = false;
	TWICE(bAllowMedicsToReviveMe = true);
	bResetWalkAnims = false;
	bStartWanderPathOnFoot = false;
	bOnBoat = false;
	bBusJacked = false;
	bGonnaKillTheCarJacker = false;
	bFadeOut = false;
	bUsesFollowPathSeek = false;
	bUsesPathSeek = false;
	bStopsBeforeDrops = false;
	bFollowsWayOnGrid = false;
	m_nWalkAroundDir = 0;
	m_nStandStillFrames = 0;
	bKnockedUpIntoAir = false;
	bHitSteepSlope = false;
	bCullExtraFarAway = false;
	bClearObjective = false;
	bTryingToReachDryLand = false;
	bCollidedWithMyVehicle = false;
	bRichFromMugging = false;
	bChrisCriminal = false;
	bShakeFist = false;
	bNoCriticalHits = false;
	bVehExitWillBeInstant = false;
	bFallenDown = false;
	bDontAcceptIKLookAts = false;
	bReachedAttractorHeadingTarget = false;
	bTurnedAroundOnAttractor = false;
	bHasAlreadyUsedAttractor = false;
	bHasAlreadyStoleACar = false;
	bCarPassenger = false;
	bFleeWhenStanding = false;
	bGotUpOfMyOwnAccord = false;
	bMiamiViceCop = false;
	bMoneyHasBeenGivenByScript = false;
	bHasBeenPhotographed = false;
	m_nDiveAwaySide = 0;
	bIsDrowning = false;
	TWICE(bDrownsInWater = true);
	bWaitForLeaderToComeCloser = false;
	bHeldHostageInCar = false;
	bHasScreamed = false;
	bIsSwimming = false;
	bFindsNodesToTarget = false;
	m_nFootprintKind = 0;
	bUnk1D8_6 = false;
	bIsSeeking = false;
	bWasSeeking = false;
	bHitByShotsAtVehicle = false;
	bHasPointBlankPed = false;
	TWICE(bDucksLikeRandomChar = true);
	TWICE(bIsFreeToAttack = true);
	m_gangFlags = ~0;
	TWICE(bFrightenedInJackedCar = true);
	TWICE(bIsPlayerFriend = true);
	bHeadStuckInCollision = false;
	bDeadPedInFrontOfCar = false;
	bStayInCarOnJack = false;
	bDontFight = false;
	TWICE(bDoomAim = true);
	TWICE(bCanBeShotInVehicle = true);
	bPushedAlongByCar = false;
	bRemoveMeWhenIGotIntoCar = false;
	bIgnoreThreatsBehindObjects = false;
	bNeverEverTargetThisPed = false;
	bCrouchWhenScared = false;
	bKnockedOffBike = false;
	b158_8 = false;
	bCollectBusFare = false;
	bBoughtIceCream = false;
	bDonePositionOutOfCollision = false;
	bCanAttackPlayerWithCops = false;
	bOnlySitsInRear = false;
	bOnlySitsInFront = false;
	bSkipsOnePadMove = false;
	bTurnsRoundWhenIdle = false;
	bDoesNotDropWeapons = false;
	bAttacksPlayerNearCops = false;
	bKeepsOwnAnimGroup = false;
	bCanBeTargetedByLeader = false;
	bClampsSeekPosToZone = false;
	bStoppedByMovementZone = false;
	bAimsFromVehicle = false;
	bAimsLeft = false;
	TWICE(bAimsForward = true);
	bMayShootFromVehicle = false;
	bPlaysAnim414 = false;
	unk_1DA = 100;
	bNotKnockedDownByShots = false;
	bRenderInCarFromAnyDistance = false;
	m_nLimbsUnderWater = 0;
	bHasMovementZone = false;
	bSitsLeft = false;
	bMovesOverWhenJacked = false;
	if (CGeneral::GetRandomNumber() & 3)
		bHasACamera = false;
	else
		bHasACamera = true;
	if (base::RandomReal() > 0.95f)
		bCanGiveUpSunbathing = true;
	else
		bCanGiveUpSunbathing = false;
	bIsAboutToThrow = false;
	bCannotBeHitInFight = false;
	ChooseWalkAroundSide();
	bDoesNotGetBackOn = false;
	TWICE(bCanBeHeld = true);
	m_audioEntityId = DMAudio.CreateEntity(AUDIOTYPE_PHYSICAL, this);
	DMAudio.SetEntityStatus(m_audioEntityId, TRUE);
	m_fearFlags = CPedType::GetThreats(m_nPedType);
	SetEventOrThreat(CVector2D(0.0f, 0.0f));
	m_pEventEntity = NULL;
	m_eventType = 0;
	m_fAngleToEvent = 0.0f;
	m_nGangsThatDoNotAttack = 0;
	m_numNearPeds = 0;
	m_numNearNetPeds = 0;
	for (int16 i = 0; i < 10; i++) {
		m_nearPeds[i] = NULL;
		m_nearNetPeds[i] = NULL;
	}
	m_nTeam = 0;
	m_currentWeapon = WEAPONTYPE_UNARMED;
	m_storedWeapon = WEAPONTYPE_UNIDENTIFIED;
	m_delayedWeapon = WEAPONTYPE_UNIDENTIFIED;
	for (int i = 0; i < TOTAL_WEAPON_SLOTS; i++) {
		CWeapon *weapon = &m_weapons[i];
		weapon->m_eWeaponType = WEAPONTYPE_UNARMED;
		weapon->m_eWeaponState = WEAPONSTATE_READY;
		weapon->m_nAmmoInClip = 0;
		weapon->m_nAmmoTotal = 0;
		weapon->m_nTimer = 0;
	}
	GiveWeapon(WEAPONTYPE_UNARMED, 0, true);
	SetLastWeaponToDamage(this, -1);
	m_lastDamEntity = NULL;
	m_attachedTo = NULL;
	m_attachWepAmmo = 0;
	m_weaponAmmoBeforeAttachment = 0;
	m_collPoly.valid = false;
	m_fCollisionSpeed = 0.0f;
	m_wepAccuracy = 75;
	m_weaponTypeBeforeAttachment = WEAPONTYPE_UNIDENTIFIED;
	uint16 random = CGeneral::GetRandomNumber();
	m_nPedMoney = random % 25;
	if (m_nPedMoney == 23)
		m_nPedMoney = 400;
	m_bleedCounter = 0;
	m_nExtendedRangeTimer = 0;
	m_vehicleInAccident = NULL;
	m_attractor = NULL;
	m_positionInQueue = -1;
	m_nShootTimerOverride = 0;
	m_nAttackTimerOverride = 0;
	m_pWeaponModel = NULL;
	m_delayedSoundID = -1;
	m_delayedSoundTimer = 0;
	CPopulation::UpdatePedCount((ePedType)m_nPedType, false);
	m_bBumpNoiseDone = 0;
	m_nSubwayNailTime = 0;
	m_bNailedToSubwayTracks = 0;
	m_nHitsBeforeNoise = 0;
	m_lastComment = -1;
	GetFightAttackers()->SetOwner(this);
	m_vecLastPosOutOfWalls = CVector(0.0f, 0.0f, 0.0f);
	m_vecLastHoldPosOutOfWalls = CVector(0.0f, 0.0f, 0.0f);
	if (CDarkel::FrenzyOnGoing() && CPopulation::m_AllRandomPedsThisType != -1 &&
		m_nPedType == CPopulation::m_AllRandomPedsThisType)
		m_nLockOnPriority = 9;
}
#undef TWICE

void
CPed::LeaveVehicleAtOnce() // 0x1EE730
{
	if (InVehicle() && m_pMyVehicle) {
		uint8 door_flag = 0;
		switch (m_vehDoor) {
		case CAR_DOOR_LF: door_flag = CAR_DOOR_FLAG_LF; break;
		case CAR_DOOR_LR: door_flag = CAR_DOOR_FLAG_LR; break;
		case CAR_DOOR_RF: door_flag = CAR_DOOR_FLAG_RF; break;
		case CAR_DOOR_RR: door_flag = CAR_DOOR_FLAG_RR; break;
		}
		if (m_pMyVehicle->pDriver == this) {
			if (GetPedState() == PED_DRIVING)
				SetPedState(PED_IDLE);
			m_pMyVehicle->SetDriverPointer(NULL);
		} else {
			for (int32 i = 0; i < m_pMyVehicle->m_nNumMaxPassengers; i++) {
				if (m_pMyVehicle->GetPassenger(i) == this) {
					if (m_pMyVehicle->GetPassenger(i)->GetPedState() == PED_DRIVING)
						m_pMyVehicle->GetPassenger(i)->SetPedState(PED_IDLE);
					m_pMyVehicle->SetPassenger(i, NULL);
				}
			}
		}
		if (GetPedState() == PED_EXIT_CAR || GetPedState() == PED_DRAG_FROM_CAR)
			m_pMyVehicle->m_nGettingOutFlags &= ~door_flag;
		if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER || GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER)
			QuitEnteringCar();
		SetInVehicle(false);
		SetMyVehicle(NULL);
		SetPedState(PED_NONE);
	} else if (GetPedState() == PED_ENTER_CAR || GetPedState() == PED_CARJACK) {
		QuitEnteringCar();
	}
}

CPed::~CPed()
{
	GetFightObject()->Release(this);
	if (m_pGripEntity)
		m_pGripEntity->CleanUpOldReference(&m_pGripEntity);
	LeaveVehicleAtOnce();
	CWorld::Remove(this);
	if (m_attractor)
		GetPedAttractorManager()->DeRegisterPed(this, m_attractor, true);
	CRadar::Instance()->ClearBlipForEntity(BLIP_CHAR, CPools::GetPedPool()->GetIndex(this));
	if (m_pFire)
		m_pFire->Extinguish();
	ClearWeapons();
	if (bCarPassenger)
		CPopulation::ms_nTotalCarPassengerPeds--;
	if (bMiamiViceCop)
		CPopulation::NumMiamiViceCops--;
	CPopulation::UpdatePedCount((ePedType)m_nPedType, true);
	if (m_followPathTargetEnt)
		m_followPathTargetEnt->CleanUpOldReference(&m_followPathTargetEnt);
	SetFollowPathWalkAroundEnt(nil);
	DMAudio.DestroyEntity(m_audioEntityId);
	DMAudio.StopMissionAudioOfPed(this);
	if (CharCreatedBy == MISSION_CHAR) {
		CTheScripts::CleanUpThisPed(this, true, nil);
		int32 id = CPools::GetPedPool()->GetIndex(this);
		if (CTheScripts::MissionCleanUp.Contains(id, CLEANUP_CHAR))
			CTheScripts::MissionCleanUp.RemoveEntityFromList(id, CLEANUP_CHAR, nil, true);
	}
}

// 0x1D2DD0, the tables call it operator delete
void *
CPed::operator new(size_t size)
{
	return CPools::GetPedPool()->New();
}
void
CPed::operator delete(void *p)
{
	CPools::GetPedPool()->Delete((CPed *)p);
} // 0x1D2E00

void
CPed::SetModelIndex(uint32 mi)
{
	CEntity::SetModelIndex(mi);
	RslAnimBlendElementGroupInit((RslElementGroup *)m_rslObject);
	RslAnimBlendElementGroupFillNodeArray((RslElementGroup *)m_rslObject, m_pFrames);
	CPedModelInfo *modelInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
	if (CModelInfo::ms_modelInfoPtrs[GetModelIndex()]->GetColModel() != &gpTempColModels->ms_colModelPed1) {
		CBaseModelInfo *mi = CModelInfo::GetModelInfo(GetModelIndex());
		mi->m_colModel = &gpTempColModels->ms_colModelPed1;
		mi->m_bOwnsColModel = false;
	}
	m_animGroup = (AssocGroupId)modelInfo->m_animGroup;
	SetPedStats((ePedStats)modelInfo->m_pedStatType);
	RestoreHeadingRate();
	AddAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE);
	if (!CanUseTorsoWhenLooking())
		m_pedIK.SetFlag(CPedIK::LOOKAROUND_HEAD_ONLY);
	GetAnimData(GetClump())->velocity = &m_vecAnimMoveDelta;
	if (modelInfo->m_hitColModel == nil)
		modelInfo->CreateHitColModelSkinned(GetClump());
	m_nColourSet = modelInfo->ChoosePedColour((CRGBA *)m_colours);
	m_nScriptColourSet = -1;
	UpdateRslTAnim();
}

void
CPed::SetPedStats(ePedStats pedStat)
{
	bool changed = false;
	if (!IsPlayer() && m_pedStats)
		changed = gpFightStyles->GetStyle(pedStat) != gpFightStyles->GetStyle(m_pedStats->m_type);
	m_pedStats = CPedStats::ms_apPedStats[pedStat];
	if (changed)
		m_fight.SetStyle(this);
}

void
CPed::DeleteRslObject()
{
	CEntity::DeleteRslObject();
}

void
CPed::BuildPedLists()
{
	float distSq = nThreatReactionRangeMultiplier * 30.0f;
	float range = nThreatReactionRangeMultiplier * 20.0f;
	distSq *= distSq;
	if (((m_randomSeed + CTimer::GetFrameCounter()) & 15) == 0) {
		int32 numDead = 0;
		CVector centre = GetBoundCentre();
		CRect rect;
		rect.left = centre.x - range;
		rect.top = centre.y - range;
		rect.right = centre.x + range;
		rect.bottom = centre.y + range;
		int32 xstart = Max(GetSectorIndexX(rect.left), 0);
		int32 ystart = Max(GetSectorIndexY(rect.top), 0);
		int32 xend = Min(GetSectorIndexX(rect.right), NUMSECTORS_X);
		int32 yend = Min(GetSectorIndexY(rect.bottom), NUMSECTORS_Y);
		CVector2D pos(GetPosition().x, GetPosition().y);
		CVector2D dist;
		CPed *tempList[72];
		CPed *tempList2[72]; // nothing is ever put into it
		CVector unused1, unused2;
		int32 numPeds = 0;
		int32 numPeds2 = 0;
		for (int32 y = ystart; y <= yend; y++)
			for (int32 x = xstart; x <= xend; x++)
				for (CPtrNode *node = CWorld::GetSector(x, y)->m_lists[ENTITYLIST_PEDS].first; node;
					node = node->next) {
					CPed *ped = (CPed *)node->item;
					if (ped == this)
						continue;
					if (ped->InVehicle() && (!ped->m_pMyVehicle || ped->m_pMyVehicle->m_vehType != VEHICLE_TYPE_BIKE))
						continue;
					dist.x = ped->GetPosition().x - pos.x;
					dist.y = ped->GetPosition().y - pos.y;
					if (dist.MagnitudeSqr() < distSq) {
						if (ped->GetPedState() == PED_DEAD) {
							if (numDead > 3)
								continue;
							numDead++;
						}
						tempList[numPeds++] = ped;
					}
				}
		tempList[numPeds] = NULL;
		SortPeds((CPhysical **)tempList, 0, numPeds - 1);
		m_numNearPeds = 0;
		if (numPeds > 0)
			do {
				m_nearPeds[m_numNearPeds] = tempList[m_numNearPeds];
				m_numNearPeds++;
				if (m_numNearPeds == 10)
					break;
			} while (m_numNearPeds < numPeds);
		for (int32 i = m_numNearPeds; i < 10; i++)
			m_nearPeds[i] = NULL;
		SortPeds((CPhysical **)tempList2, 0, numPeds2 - 1);
		m_numNearNetPeds = 0;
		for (int32 i = 0; i < numPeds2; i++) {
			m_nearNetPeds[m_numNearNetPeds] = tempList2[i];
			m_numNearNetPeds++;
			if (m_numNearNetPeds == 10)
				break;
		}
		for (int32 i = m_numNearNetPeds; i < 10; i++)
			m_nearNetPeds[i] = NULL;
	}
	for (int16 i = 0; i < 10;) {
		CVector2D dist; // unused
		bool removePed = false;
		if (m_nearPeds[i]) {
			if (!m_nearPeds[i]->IsPointerValid())
				removePed = true;
			else if (sq(GetPosition().x - m_nearPeds[i]->GetPosition().x) +
					sq(GetPosition().y - m_nearPeds[i]->GetPosition().y) >
				distSq)
				removePed = true;
		}
		if (removePed) {
			for (int16 j = i; j < 9; j++)
				m_nearPeds[j] = m_nearPeds[j + 1];
			m_nearPeds[9] = NULL;
			m_numNearPeds--;
		} else
			i++;
	}
}

bool
CPed::OurPedCanSeeThisOne(CEntity *target, bool shootablesDoBlock)
{
	CVector2D dist(target->GetPosition().x - GetPosition().x, target->GetPosition().y - GetPosition().y);
	if (GetForward().x * dist.x + GetForward().y * dist.y >= 0.0f || IsShootingPassenger()) {
		if (dist.MagnitudeSqr() < 1600.0f)
			return IsLineOfSightClear(this, target, shootablesDoBlock);
	}
	return false;
}

bool
CPed::IsLineOfSightClear(CPed *ped, CEntity *target, bool shootablesDoBlock)
{
	CColPoint colpoint;
	CEntity *ent;
	CVector ourPos = ped->GetPosition();
	ourPos.z += 1.0f;
	CVector targetPos = target->GetPosition();
	targetPos.z += 1.0f;
	if (shootablesDoBlock) {
		if (CWorld::ProcessLineOfSight(
				ourPos, targetPos, colpoint, ent, true, false, false, true, false, false, false, true, false) &&
			ent != target)
			return false;
	} else {
		if (CWorld::ProcessLineOfSight(
				ourPos, targetPos, colpoint, ent, true, true, false, false, false, false, false, false, false) &&
			ent != ped->m_pMyVehicle)
			return false;
	}
	return true;
}

void
CPed::SortPeds(CPhysical **list, int32 min, int32 max)
{
	if (min >= max)
		return;
	int32 right = min;
	int32 left = max;
	float middleDist = (GetPosition() - list[(right + left) / 2]->GetPosition()).Magnitude();
	do {
		while (right < max && (GetPosition() - list[right]->GetPosition()).Magnitude() < middleDist)
			right++;
		while (min < left && middleDist < (GetPosition() - list[left]->GetPosition()).Magnitude())
			left--;
		if (left < right)
			break;
		CPhysical *ped = list[right];
		list[right] = list[left];
		list[left] = ped;
		right++;
		left--;
	} while (left >= right);
	SortPeds(list, min, left);
	SortPeds(list, right, max);
}

void
CPed::SetMoveState(eMoveState state)
{
	m_nMoveState = state;
}

void
CPed::SetPrevMoveState(eMoveState state)
{
	m_nPrevMoveState = state;
}

void
CPed::SetStoredMoveState(eMoveState state)
{
	m_nStoredMoveState = state;
}

// The idle animation instead of the one given, unless one is already coming up, name ours
static CAnimBlendAssociation *
BlendToIdle(CPed *ped, CAnimBlendAssociation *assoc, AssocGroupId group, float delta)
{
	RslElementGroup *clump = (RslElementGroup *)ped->m_rslObject;
	CAnimBlendAssociation *idleAssoc = RslAnimBlendElementGroupGetAssociation(clump, ANIM_STD_IDLE);
	if (!idleAssoc)
		idleAssoc = RslAnimBlendElementGroupGetAssociation(clump, ANIM_SWIM_IDLE);
	if (!idleAssoc)
		idleAssoc = RslAnimBlendElementGroupGetAssociation(clump, ANIM_STD_FIGHT_IDLE);
	if (!idleAssoc || idleAssoc->blendDelta <= 0.0f) {
		if (assoc)
			assoc->flags |= ASSOC_DELETEFADEDOUT;
		if (ped->GetPedState() == PED_FIGHT)
			assoc = ped->BlendAnimation(clump, ASSOCGRP_STD, ANIM_STD_FIGHT_IDLE, delta);
		else if (ped->GetIsInWater())
			assoc = ped->BlendAnimation(clump, ASSOCGRP_SWIM, ANIM_SWIM_IDLE, delta);
		else
			assoc = ped->BlendAnimation(clump, group, ANIM_STD_IDLE, delta);
	}
	return assoc;
}

void
CPed::SetMoveAnim(CAnimBlendAssociation *except)
{
	if (m_nStoredMoveState == m_nMoveState || !IsPedInControl())
		return;
	if (GetMoveState() == PEDMOVE_NONE) {
		SetStoredMoveState(PEDMOVE_NONE);
		return;
	}
	if (GetPedState() == PED_FIGHT)
		return;
	if (m_attachedTo && IsPlayingFullBodyAnim(except))
		return;
	AssocGroupId animGroupToUse;
	if (!bKeepsOwnAnimGroup && m_leader && m_leader->IsPlayer())
		animGroupToUse = ASSOCGRP_PLAYER;
	else
		animGroupToUse = m_animGroup;
	CAnimBlendAssociation *animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_MELEE_IDLE_FIGHTMODE);
	if (animAssoc && BlendToIdle(this, animAssoc, animGroupToUse, 8.0f))
		return;
	animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE_TIRED);
	if (animAssoc) {
		if (!GetIsInWater() && (m_nWaitState == WAITSTATE_STUCK || m_nWaitState == WAITSTATE_FINISH_FLEE))
			return;
		animAssoc = BlendToIdle(this, animAssoc, animGroupToUse, 4.0f);
		if (animAssoc)
			return;
	}
	SetStoredMoveState(GetMoveState());
	if (GetMoveState() == PEDMOVE_WALK || GetMoveState() == PEDMOVE_THROWN || GetMoveState() == PEDMOVE_RUN ||
		GetMoveState() == PEDMOVE_SPRINT) {
		for (CAnimBlendAssociation *assoc =
				 RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_PARTIAL);
			assoc; assoc = RslAnimBlendGetNextAssociation(assoc, ASSOC_PARTIAL)) {
			if (!assoc->HasFlag(ASSOC_FADEOUTWHENDONE) && !assoc->HasFlag(ASSOC_SWIM)) {
				assoc->blendDelta = -2.0f;
				assoc->flags |= ASSOC_DELETEFADEDOUT;
			}
		}
		ClearAimFlag();
		ClearLookFlag();
	}
	switch (GetMoveState()) {
	case PEDMOVE_STILL:
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, animGroupToUse, ANIM_STD_IDLE, 4.0f);
		break;
	case PEDMOVE_THROWN:
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, animGroupToUse, ANIM_STD_WALK_BACK, 1.0f);
		break;
	case PEDMOVE_WALK:
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, animGroupToUse, ANIM_STD_WALK, 1.0f);
		break;
	case PEDMOVE_RUN:
		if (GetPedState() == PED_FLEE_ENTITY) {
			animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, animGroupToUse, ANIM_STD_RUN, 3.0f);
		} else {
			animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, animGroupToUse, ANIM_STD_RUN, 1.0f);
		}
		break;
	case PEDMOVE_SPRINT:
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, animGroupToUse, ANIM_STD_RUNFAST, 1.0f);
		break;
	default: break;
	}
	//! @bug the speed was meant to differ from person to person, 0.8 to 1.2; but m_randomSeed has only 8 bits here
	//! and is divided by 0x7FFFFFFF: all but the persons of missions, the police too, have 1.2
	if (animAssoc) {
		if (m_leader) {
			CAnimBlendAssociation *walkAssoc =
				GetAnimAssociation((RslElementGroup *)m_leader->m_rslObject, ANIM_STD_WALK);
			if (!walkAssoc)
				walkAssoc = GetAnimAssociation((RslElementGroup *)m_leader->m_rslObject, ANIM_STD_WALK_BACK);
			if (!walkAssoc)
				walkAssoc = GetAnimAssociation((RslElementGroup *)m_leader->m_rslObject, ANIM_STD_RUN);
			if (!walkAssoc)
				walkAssoc = GetAnimAssociation((RslElementGroup *)m_leader->m_rslObject, ANIM_STD_RUNFAST);
			if (walkAssoc) {
				animAssoc->speed = walkAssoc->speed;
			} else {
				if (CharCreatedBy == MISSION_CHAR)
					animAssoc->speed = 1.0f;
				else
					animAssoc->speed = 1.2f - m_randomSeed * 0.4f / MYRAND_MAX;
			}
		} else {
			if (CharCreatedBy == MISSION_CHAR)
				animAssoc->speed = 1.0f;
			else
				animAssoc->speed = 1.2f - m_randomSeed * 0.4f / MYRAND_MAX;
		}
	}
}

// The association of the walking animations that is playing, NULL when the ped stands
CAnimBlendAssociation *
CPed::GetWalkAnim()
{
	CAnimBlendAssociation *assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_WALK);
	if (assoc)
		return assoc;
	assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_WALK_BACK);
	if (assoc)
		return assoc;
	assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_RUN);
	if (assoc)
		return assoc;
	return GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_RUNFAST);
}

void
CPed::StopNonPartialAnims()
{
	for (CAnimBlendAssociation *assoc = RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject);
		assoc; assoc = assoc->next)
		if (!(assoc->flags & ASSOC_PARTIAL))
			assoc->flags &= ~ASSOC_RUNNING;
}

void
CPed::RestartNonPartialAnims()
{
	for (CAnimBlendAssociation *assoc = RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject);
		assoc; assoc = assoc->next)
		if (!(assoc->flags & ASSOC_PARTIAL))
			assoc->flags |= ASSOC_RUNNING;
}

uint32
CPed::ScanForThreats()
{
	uint32 fearFlags = m_fearFlags;
	float closestPedDist = 60.0f;
	CVector2D explosionPos = GetPosition();
	CVector2D dist;
	CPed *ped;
	if (fearFlags & PED_FLAG_EXPLOSION && CheckForExplosions(explosionPos)) {
		SetEventOrThreat(explosionPos);
		return PED_FLAG_EXPLOSION;
	}
	if (fearFlags & PED_FLAG_GUN && !IsShootingPassenger()) {
		ped = CheckForGunShots();
		if (ped &&
			(m_nPedType != ped->m_nPedType || m_nPedType == PEDTYPE_CIVMALE || m_nPedType == PEDTYPE_CIVFEMALE)) {
			if (!IsGangMember()) {
				SetThreatEntity(ped);
				return PED_FLAG_GUN;
			}
			if (fearFlags & CPedType::GetFlag(ped->m_nPedType) || m_nPedType == PEDTYPE_GANG5) {
				SetThreatEntity(ped);
				return CPedType::GetFlag(ped->m_nPedType);
			}
		}
	}
	if (fearFlags & PED_FLAG_DEADPEDS && CharCreatedBy != MISSION_CHAR) {
		ped = CheckForDeadPeds();
		if (ped) {
			float distSq = (ped->GetPosition() - GetPosition()).MagnitudeSqr();
			if (distSq < sq(20.0f)) {
				m_pEventEntity = ped;
				m_pEventEntity->RegisterReference((CEntity **)&m_pEventEntity);
				return PED_FLAG_DEADPEDS;
			}
		}
	}
	int i;
	uint32 flagsOfNearPed = 0;
	ped = NULL;
	bool weMaySeeOurEnemy = false;
	uint32 flagsOfThreat = 0;
	bool weSawOurEnemy = false;
	float closestEnemyDist = 60.0f;
	if (IsShootingPassenger() || (CTimer::GetFrameCounter() + m_randomSeed) & 4) {
		for (i = 0; i < m_numNearPeds; i++) {
			if (CharCreatedBy == RANDOM_CHAR && m_nearPeds[i]->CharCreatedBy == MISSION_CHAR &&
				!m_nearPeds[i]->IsPlayer())
				continue;
			flagsOfNearPed = CPedType::GetFlag(m_nearPeds[i]->m_nPedType);
			bool isTarget = m_nearPeds[i] == m_pScriptTarget && m_nearPeds[i]; // the one a script has set
			if (fearFlags & flagsOfNearPed && m_nearPeds[i]->m_fHealth > 0.0f || isTarget) {
				dist = m_nearPeds[i]->GetPosition() - GetPosition();
				if (m_attachedTo && m_attachRotStep > 0.0f && m_attachRotStep <= 180.0f) {
					// tied to something: only what stands within the angle he can turn
					CVector dir;
					switch (m_attachType) {
					case LOCALDIR_FRONT: dir = m_attachedTo->GetForward(); break;
					case LOCALDIR_LEFT: dir = -m_attachedTo->GetRight(); break;
					case LOCALDIR_BACK: dir = -m_attachedTo->GetForward(); break;
					case LOCALDIR_RIGHT: dir = m_attachedTo->GetRight(); break;
					}
					float angle = CGeneral::LimitRadianAngle(atan2f(-dir.x, dir.y) - atan2f(-dist.x, dist.y));
					if (angle > m_attachRotStep || angle < -m_attachRotStep)
						continue;
				}
				if (OurPedCanSeeThisOne(m_nearPeds[i], bIgnoreThreatsBehindObjects)) {
					if (isTarget) {
						ped = m_nearPeds[i];
						flagsOfThreat = 1 << 26; // the one a script has set
						break;
					}
					if (m_nearPeds[i]->GetPedState() == PED_ATTACK) {
						if (m_nearPeds[i]->m_pedInObjective == this) {
							float distSq = dist.MagnitudeSqr();
							if (distSq < sq(closestEnemyDist)) {
								closestPedDist = Sqrt(distSq);
								closestEnemyDist = closestPedDist;
								ped = m_nearPeds[i];
								flagsOfThreat = flagsOfNearPed;
								weSawOurEnemy = true;
							}
						}
					} else {
						float distSq = dist.MagnitudeSqr();
						if (distSq < sq(closestPedDist) && !weSawOurEnemy) {
							closestPedDist = Sqrt(distSq);
							ped = m_nearPeds[i];
							flagsOfThreat = flagsOfNearPed;
						}
					}
				} else if (!weSawOurEnemy && m_nearPeds[i]->GetPedState() == PED_ATTACK) {
					CColPoint foundCol;
					CEntity *foundEnt;
					if (!CWorld::ProcessLineOfSight(GetPosition(), m_nearPeds[i]->GetPosition(), foundCol, foundEnt,
							true, true, false, bIgnoreThreatsBehindObjects, false, false, false, false, false)) {
						if (m_nearPeds[i]->m_pedInObjective == this) {
							float distSq = dist.MagnitudeSqr();
							if (distSq < sq(closestEnemyDist)) {
								weMaySeeOurEnemy = true;
								closestPedDist = Sqrt(distSq);
								closestEnemyDist = closestPedDist;
								ped = m_nearPeds[i];
								flagsOfThreat = flagsOfNearPed;
							}
						} else if (!m_nearPeds[i]->GetWeapon()->IsTypeMelee() && !weMaySeeOurEnemy) {
							float distSq = dist.MagnitudeSqr();
							if (distSq < sq(closestPedDist)) {
								weMaySeeOurEnemy = true;
								closestPedDist = Sqrt(distSq);
								ped = m_nearPeds[i];
								flagsOfThreat = flagsOfNearPed;
							}
						}
					}
				}
			}
		}
	}
	if (ped && !m_pScriptTarget) {
		SetThreatEntity(ped);
		return flagsOfThreat;
	}

	CEntity *vehicles[8];
	int16 lastVehicle;
	CWorld::FindObjectsInRange(
		CVector(GetPosition()), 20.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
	for (i = 0; i < lastVehicle; i++) {
		CVehicle *veh = (CVehicle *)vehicles[i];
		if (m_pScriptTarget && m_pScriptTarget == veh) {
			SetThreatEntity(veh);
			return 1 << 26; // the one a script has set
		}
		for (int32 seat = 0; seat < veh->m_nNumMaxPassengers + 1; seat++) {
			if (m_attachedTo && m_attachRotStep > 0.0f && m_attachRotStep <= 180.0f) {
				CVector2D vehDist;
				vehDist.x = veh->GetPosition().x - GetPosition().x;
				vehDist.y = veh->GetPosition().y - GetPosition().y;
				CVector dir;
				switch (m_attachType) {
				case LOCALDIR_FRONT: dir = m_attachedTo->GetForward(); break;
				case LOCALDIR_LEFT: dir = -m_attachedTo->GetRight(); break;
				case LOCALDIR_BACK: dir = -m_attachedTo->GetForward(); break;
				case LOCALDIR_RIGHT: dir = m_attachedTo->GetRight(); break;
				}
				float angle = CGeneral::LimitRadianAngle(atan2f(-dir.x, dir.y) - atan2f(-vehDist.x, vehDist.y));
				if (angle > m_attachRotStep || angle < -m_attachRotStep)
					continue;
			}
			CPed *occupant;
			if (seat == 0)
				occupant = veh->pDriver;
			else
				occupant = veh->GetPassenger(seat - 1);
			if (occupant && !ped) {
				flagsOfNearPed = CPedType::GetFlag(occupant->m_nPedType);
				bool isTarget = occupant == m_pScriptTarget;
				if ((fearFlags & flagsOfNearPed && occupant->m_fHealth > 0.0f || isTarget) &&
					OurPedCanSeeThisOne(occupant, true)) {
					dist = veh->GetPosition().To2D() - CVector2D(GetPosition());
					if (isTarget) {
						SetThreatEntity(occupant);
						return 1 << 26; // the one a script has set
					}
					float distSq = dist.MagnitudeSqr();
					if (distSq < sq(closestPedDist)) {
						closestPedDist = Sqrt(distSq);
						ped = occupant;
					}
				}
			}
		}
	}
	SetThreatEntity(ped);
	return flagsOfNearPed;
}

void
CPed::ScanForDelayedResponseThreats()
{
	if (m_threatFlags)
		return;
	SetThreatEntity(nil);
	m_pEventEntity = nil;
	m_threatFlags = ScanForThreats();
	if (m_threatFlags) {
		if (!GetThreatEntity() && !m_pEventEntity) {
			m_threatFlags = 0;
			m_threatCheckTimer = 0;
		} else
			m_threatCheckTimer = CTimer::GetTimeInMilliseconds() + m_threatCheckInterval;
	} else
		m_threatCheckTimer = 0;
}

void
CPed::CheckThreatValidity()
{
	if (GetThreatEntity() && !IsEntityPointerValid(GetThreatEntity())) {
		m_threatFlags = 0;
		SetThreatEntity(NULL);
	}
	if (m_pEventEntity && !IsEntityPointerValid(m_pEventEntity)) {
		m_threatFlags = 0;
		m_pEventEntity = NULL;
	}
	if (!GetThreatEntity() && !m_pEventEntity)
		m_threatFlags = 0;
}

bool
CPed::CanUseTorsoWhenLooking()
{
	if (GetPedState() == PED_DRIVING || GetPedState() == PED_DRAG_FROM_CAR || GetPedState() == PED_FIGHT ||
		bIsDucking || m_animGroup == ASSOCGRP_SEXYWOMAN || m_animGroup == ASSOCGRP_WOMAN || m_animGroup == ASSOCGRP_STD)
		return false;
	return true;
}

void
CPed::SetLookFlag(float direction, bool keepTryingToLook, bool cancelPrevious, bool evenWhenFighting)
{
	if (GetPedState() == PED_FIGHT && !evenWhenFighting)
		return;
	if (bKeepsLooking)
		return;
	if (m_lookTimer < CTimer::GetTimeInMilliseconds() || cancelPrevious) {
		bIsLooking = true;
		bIsRestoringLook = false;
		m_fLookDirection = direction;
		m_pLookTarget = NULL;
		m_lookTimer = 0;
		bKeepTryingToLook = keepTryingToLook;
		if (CanUseTorsoWhenLooking()) {
			m_pedIK.ClearFlag(CPedIK::LOOKAROUND_HEAD_ONLY);
		}
	}
}

void
CPed::SetLookFlag(CEntity *target, bool keepTryingToLook, bool cancelPrevious, bool evenWhenFighting)
{
	if (GetPedState() == PED_FIGHT && !evenWhenFighting)
		return;
	if (bKeepsLooking)
		return;
	if (m_lookTimer < CTimer::GetTimeInMilliseconds() || cancelPrevious) {
		bIsLooking = true;
		bIsRestoringLook = false;
		m_pLookTarget = target;
		m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
		m_fLookDirection = 999999.0f;
		m_lookTimer = 0;
		bKeepTryingToLook = keepTryingToLook;
		if (CanUseTorsoWhenLooking()) {
			m_pedIK.ClearFlag(CPedIK::LOOKAROUND_HEAD_ONLY);
		}
	}
}

void
CPed::ClearLookFlag()
{
	if (bIsLooking && !bKeepsLooking) {
		bIsLooking = false;
		bIsRestoringLook = true;
		bShakeFist = false;
		if (CanUseTorsoWhenLooking())
			m_pedIK.ClearFlag(CPedIK::LOOKAROUND_HEAD_ONLY);
		if (IsPlayer())
			m_lookTimer = CTimer::GetTimeInMilliseconds() + 2000;
		else
			m_lookTimer = CTimer::GetTimeInMilliseconds() + 4000;
		if (GetPedState() == PED_LOOK_HEADING || GetPedState() == PED_LOOK_ENTITY)
			ClearLook();
	}
}

void
CPed::MoveHeadToLook()
{
	if (GetAnimAssociation(GetClump(), ANIM_STD_AI_COLT_FIRE) || GetAnimAssociation(GetClump(), ANIM_ATTACK_3)) {
		RestoreHeadPosition();
		return;
	}
	if (m_lookTimer && CTimer::GetTimeInMilliseconds() > m_lookTimer)
		ClearLookFlag();
	else if (!CanUseTorsoWhenLooking())
		m_pedIK.SetFlag(CPedIK::LOOKAROUND_HEAD_ONLY);
	if (m_pLookTarget) {
		CVector lookPos;
		if (m_pLookTarget->GetType() == ENTITY_TYPE_PED)
			((CPed *)m_pLookTarget)->m_pedIK.GetComponentPosition(lookPos, PED_MID);
		else
			lookPos = m_pLookTarget->GetPosition();
		if (!m_pedIK.LookAtPosition(lookPos)) {
			if (!bKeepTryingToLook)
				ClearLookFlag();
			return;
		}
		if (!bShakeFist || bIsAimingGun || bIsRestoringGun)
			return;
		if (GetPedState() == PED_ANSWER_MOBILE)
			return;
		if (m_lookTimer - CTimer::GetTimeInMilliseconds() < 1000) {
			AnimationId animToPlay = ANIM_STD_NUM;
			CAnimBlendAssociation *assoc = NULL;
			bool handFree = false;
			if (!GetWeapon()->IsType2Handed() && GetWeapon()->m_eWeaponType != WEAPONTYPE_ROCKETLAUNCHER)
				handFree = true;
			if (IsPlayer()) {
				if (handFree) {
					if (m_pLookTarget->IsPed()) {
						if (m_pedStats->m_temper >= 49 && ((CPed *)m_pLookTarget)->m_nPedType != PEDTYPE_COP) {
							if (m_pedStats->m_temper < 47)
								animToPlay = ANIM_STD_PARTIAL_PUNCH;
						} else
							animToPlay = ANIM_STD_PARTIAL_FUCKU;
					} else if (m_pedStats->m_temper > 49 || m_pLookTarget->GetModelIndex() == MI_POLICE)
						animToPlay = ANIM_STD_PARTIAL_FUCKU;
				}
			} else if (handFree && CGeneral::GetRandomNumber() & 1)
				animToPlay = ANIM_STD_PARTIAL_FUCKU;
			if (animToPlay != ANIM_STD_NUM)
				assoc = BlendAnimation(GetClump(), ASSOCGRP_STD, animToPlay, 4.0f);
			if (assoc)
				assoc->flags |= ASSOC_FADEOUTWHENDONE | ASSOC_DELETEFADEDOUT;
			bShakeFist = false;
		}
	} else if (m_fLookDirection != 999999.0f) {
		if (!m_pedIK.LookInDirection(m_fLookDirection, 0.0f)) {
			if (!bKeepTryingToLook) {
				bKeepsLooking = false;
				ClearLookFlag();
			}
		}
	} else {
		bKeepsLooking = false;
		ClearLookFlag();
	}
}

void
CPed::RestoreHeadPosition()
{
	if (m_pedIK.RestoreLookAt())
		bIsRestoringLook = false;
}

void
CPed::SetAimFlag(float angle)
{
	bIsAimingGun = true;
	bIsRestoringGun = false;
	m_fLookDirection = angle;
	m_lookTimer = 0;
	m_pLookTarget = NULL;
	SetSeekTarget(NULL);
	if (bIsDucking)
		m_pedIK.ClearFlag(CPedIK::AIMS_WITH_ARM);
	if (CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM))
		m_pedIK.SetFlag(CPedIK::AIMS_WITH_ARM);
	else
		m_pedIK.ClearFlag(CPedIK::AIMS_WITH_ARM);
}

void
CPed::SetAimFlag(CEntity *to)
{
	bIsAimingGun = true;
	bIsRestoringGun = false;
	if (m_pLookTarget)
		m_pLookTarget->CleanUpOldReference(&m_pLookTarget);
	m_pLookTarget = to;
	m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
	SetSeekTarget(to);
	m_lookTimer = 0;
}

void
CPed::ClearAimFlag()
{
	if (bIsAimingGun) {
		bIsAimingGun = false;
		bIsRestoringGun = true;
		m_pedIK.ClearFlag(CPedIK::AIMS_WITH_ARM);
		m_lookTimer = 0;
	}
	if (IsPlayer()) {
		((CPlayerPed *)this)->m_fFPSMoveHeading = 0.0f;
	}
}

void
CPed::AimGun()
{
	CVector vector;
	if (GetAnimAssociation(GetClump(), ANIM_STD_AI_COLT_FIRE) || GetAnimAssociation(GetClump(), ANIM_ATTACK_3))
		return;
	if (IsPlayer() && bIsDucking)
		m_pedIK.ClearFlag(CPedIK::AIMS_WITH_ARM);
	if (GetSeekTarget()) {
		if (GetSeekTarget()->IsPed()) {
			((CPed *)GetSeekTarget())->m_pedIK.GetComponentPosition(vector, PED_MID);
		} else {
			vector = GetSeekTarget()->GetPosition();
		}
		if (!IsPlayer())
			Say(SOUND_PED_ATTACK);
		bCanPointGunAtTarget = m_pedIK.PointGunAtPosition(vector);
		if (m_pLookTarget != GetSeekTarget()) {
			SetLookFlag(GetSeekTarget(), true, true);
		}
	} else {
		if (IsPlayer()) {
			bCanPointGunAtTarget =
				m_pedIK.PointGunInDirection(m_fLookDirection, ((CPlayerPed *)this)->m_fFPSMoveHeading);
		} else {
			bCanPointGunAtTarget = m_pedIK.PointGunInDirection(m_fLookDirection, 0.0f);
		}
	}
}

void
CPed::RestoreGunPosition()
{
	if (bIsLooking) {
		m_pedIK.ClearFlag(CPedIK::LOOKAROUND_HEAD_ONLY);
		bIsRestoringGun = false;
	} else if (m_pedIK.RestoreGunPosn()) {
		bIsRestoringGun = false;
	} else {
		if (IsPlayer())
			((CPlayerPed *)this)->m_fFPSMoveHeading = 0.0f;
	}
}

bool
CPed::CanWeRunAndFireWithWeapon()
{
	return CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM);
}

void
CPed::ScanForInterestingStuff()
{
	if (!IsPedInControl())
		return;
	if (GetObjective() != OBJECTIVE_NONE)
		return;
	if (CharCreatedBy == MISSION_CHAR)
		return;
	LookForSexyPeds();
	LookForSexyCars();
	if (LookForInterestingNodes())
		return;
	if (m_nPedType == PEDTYPE_CRIMINAL && m_carJackTimer < CTimer::GetTimeInMilliseconds()) {
		int32 chance = (uint16)CGeneral::GetRandomNumber() % 100;
		if (chance < 10) {
			uint32 bestMonetaryValue = 0;
			int32 i = 0;
			int16 mostExpensiveVehAround = -1;
			CVehicle *veh;
			int16 lastVehicle;
			CEntity *vehicles[8];
			CWorld::FindObjectsInRange(
				CVector(GetPosition()), 10.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
			for (i = 0; i < lastVehicle; i++) {
				veh = (CVehicle *)vehicles[i];
				if (veh->VehicleCreatedBy == MISSION_VEHICLE || veh->m_vecMoveSpeed.Magnitude() > 0.1f)
					continue;
				if (veh->IsVehicleNormal() && veh->m_vehType == VEHICLE_TYPE_CAR) {
					if (veh->pHandling->nMonetaryValue > bestMonetaryValue) {
						mostExpensiveVehAround = i;
						bestMonetaryValue = veh->pHandling->nMonetaryValue;
					}
				}
			}
			if (bestMonetaryValue > 2000 && mostExpensiveVehAround != -1 &&
				(veh = (CVehicle *)vehicles[mostExpensiveVehAround]) != NULL) {
				SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
				m_carJackTimer = CTimer::GetTimeInMilliseconds() + 5000;
				return;
			}
			m_carJackTimer = CTimer::GetTimeInMilliseconds() + 5000;
		} else if (GetObjective() != OBJECTIVE_MUG_CHAR && !(CGeneral::GetRandomNumber() & 7)) {
			CPed *charToMug = NULL;
			for (uint16 i = 0; i < m_numNearPeds; i++) {
				CVector dist = m_nearPeds[i]->GetPosition() - GetPosition();
				if (dist.MagnitudeSqr() > 49.0f)
					break;
				uint16 pedType = m_nearPeds[i]->m_nPedType;
				if ((pedType == PEDTYPE_CIVMALE || pedType == PEDTYPE_CIVFEMALE || pedType == PEDTYPE_CRIMINAL ||
						pedType == PEDTYPE_UNUSED1 || pedType == PEDTYPE_PROSTITUTE) &&
					m_nearPeds[i]->CharCreatedBy != MISSION_CHAR && m_nearPeds[i]->IsPedShootable() &&
					m_nearPeds[i]->GetObjective() != OBJECTIVE_MUG_CHAR) {
					charToMug = m_nearPeds[i];
					break;
				}
			}
			if (charToMug)
				SetObjective(OBJECTIVE_MUG_CHAR, charToMug);
			m_carJackTimer = CTimer::GetTimeInMilliseconds() + 5000;
		}
	}
	if (GetPedState() == PED_WANDER_PATH) {
		if (CGeneral::GetRandomNumberInRange(0.0f, 1.0f) < 0.5f) {
			if (CTimer::GetTimeInMilliseconds() > m_chatTimer) {
				for (int32 i = 0; i < m_numNearPeds; i++) {
					CPed *nearPed = m_nearPeds[i];
					if (nearPed && nearPed->GetPedState() == PED_WANDER_PATH) {
						CVector dist = nearPed->GetPosition() - GetPosition();
						if (dist.Magnitude() < 1.8f && CanSeeEntity(nearPed, DEGTORAD(60.0f)) &&
							nearPed->CanSeeEntity(this, DEGTORAD(60.0f)) && WillChat(nearPed)) {
							int32 time = (uint16)CGeneral::GetRandomNumber() % 4000 + 10000;
							if (!IsBikerGang((ePedType)m_nPedType) && !IsBikerGang((ePedType)nearPed->m_nPedType)) {
								SetChat(nearPed, time);
								nearPed->SetChat(this, time);
							}
						}
					}
				}
			}
		} else
			m_chatTimer = CTimer::GetTimeInMilliseconds() + 200;
	}
}

bool
CPed::WillChat(CPed *stranger)
{
	if (NextPathNodeCrossesRoad())
		return false;
	if (m_nSurfaceTouched == SURFACE_TARMAC)
		return false;
	if (this == stranger)
		return false;
	if ((stranger->m_modelIndex >= MI_WFOBE && stranger->m_modelIndex <= MI_WMYCW) ||
		stranger->m_modelIndex == MI_BMYBB)
		return false;
	if (m_nPedType == stranger->m_nPedType)
		return true;
	if (m_nPedType == PEDTYPE_CRIMINAL)
		return false;
	if (stranger->m_nPedType == PEDTYPE_COP)
		return false;
	if (stranger->IsPlayer())
		return false;
	if ((IsGangMember() || stranger->IsGangMember()) && m_nPedType != stranger->m_nPedType)
		return false;
	return true;
}

void
CPed::CalculateNewVelocity()
{
	if (IsPedInControl() && (GetFight(this)->GetLookMode(this) == 5 || GetFight(this)->bIsHolding) &&
		!GetFight(this)->GetFightMove().CannotBeInterrupted()) {
		float headAmount = DEGTORAD(m_headingRate) * CTimer::GetTimeStep();
		float limitedRotDest = m_fRotationDest;
		if (GetFight(this)->bIsHolding)
			headAmount *= 0.2f;
		m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
		limitedRotDest = CGeneral::LimitRadianAngle(limitedRotDest);
		if (m_fRotationCur + PI < limitedRotDest)
			limitedRotDest -= TWOPI;
		else if (m_fRotationCur - PI > limitedRotDest)
			limitedRotDest += TWOPI;
		float neededTurn = limitedRotDest - m_fRotationCur;
		float turn;
		if (neededTurn > headAmount)
			turn = headAmount;
		else if (neededTurn < -headAmount)
			turn = -headAmount;
		else
			turn = neededTurn;
		m_fRotationCur += turn;
		if (GetFight(this)->bIsHolding) { // not with the held ped into a wall
			CalculateNewOrientation();
			CEntity *hit = NULL;
			FindCollidingSphere(&hit);
			if (hit) {
				m_fRotationDest = m_fRotationCur = m_fRotationCur - turn;
			}
		}
	}
	if (GetIsInWater())
		m_vecAnimMoveDelta *= 2.0f;
	if (GetPedState() == PED_FIGHT)
		GetFight(this)->LimitSpeed(this, m_vecAnimMoveDelta);
	m_moved.x = -Sin(m_fRotationCur) * m_vecAnimMoveDelta.y + Cos(m_fRotationCur) * m_vecAnimMoveDelta.x;
	m_moved.y = Cos(m_fRotationCur) * m_vecAnimMoveDelta.y + Sin(m_fRotationCur) * m_vecAnimMoveDelta.x;
	if (bHasMovementZone) { // stays in the area of the script
		const CVector &pos = GetPosition();
		bool outside = pos.x > m_areaMax.x || pos.x < m_areaMin.x || pos.y > m_areaMax.y || pos.y < m_areaMin.y;
		bStoppedByMovementZone = false;
		if (!outside) {
			bool stopped = false;
			CVector newPos(pos.x + m_moved.x, pos.y + m_moved.y, 0.0f);
			if (newPos.x >= m_areaMax.x) {
				m_moved.x = m_areaMax.x - pos.x;
				stopped = true;
			} else if (newPos.x <= m_areaMin.x) {
				m_moved.x = m_areaMin.x - pos.x;
				stopped = true;
			}
			if (newPos.y >= m_areaMax.y) {
				m_moved.y = m_areaMax.y - pos.y;
				stopped = true;
			} else if (newPos.y <= m_areaMin.y) {
				m_moved.y = m_areaMin.y - pos.y;
				stopped = true;
			}
			bStoppedByMovementZone = stopped;
		}
	}
	if (CTimer::GetTimeStep() < 0.5f)
		m_moved *= 0.5f;
	else
		m_moved *= 1.0f / CTimer::GetTimeStep();
	if (!TheCamera.Cams[TheCamera.ActiveCam].GetWeaponFirstPersonOn() &&
		!TheCamera.Cams[0].Using3rdPersonMouseCam() REPLAY(&&!WalksWhileAiming(this)))
		return;
	if (this != FindPlayerPed() || !CanStrafeOrMouseControl())
		return;
	float walkAngle = WorkOutHeadingForMovingFirstPerson(m_fRotationCur);
	float pedSpeed = m_moved.Magnitude();
	float localWalkAngle = CGeneral::LimitRadianAngle(walkAngle - m_fRotationCur);
	if (localWalkAngle < -HALFPI)
		localWalkAngle += PI;
	else if (localWalkAngle > HALFPI)
		localWalkAngle -= PI;
	if (localWalkAngle > -DEGTORAD(50.0f) && localWalkAngle < DEGTORAD(50.0f)) {
		m_moved.x = -Sin(walkAngle) * pedSpeed;
		m_moved.y = Cos(walkAngle) * pedSpeed;
	}
	CAnimBlendAssociation *idleAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE);
	if (!idleAssoc)
		idleAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_MELEE_IDLE_FIGHTMODE);
	if (!idleAssoc)
		idleAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FIGHT_IDLE);
	if (!idleAssoc || idleAssoc->blendAmount < 0.5f) {
		LimbOrientation newUpperLegs;
		newUpperLegs.yaw = CGeneral::LimitRadianAngle(walkAngle - m_fRotationCur);
		if (newUpperLegs.yaw > 1.7453293f)
			newUpperLegs.yaw -= PI;
		else if (newUpperLegs.yaw < -1.7453293f)
			newUpperLegs.yaw += PI;
		if (newUpperLegs.yaw > -DEGTORAD(50.0f) && newUpperLegs.yaw < DEGTORAD(50.0f)) {
			newUpperLegs.pitch = 0.0f;
			RslV3 Xaxis = { -1.0f, 0.0f, 0.0f }; // 3b4c38
			RslQuatRotate(
				&m_pFrames[PED_UPPERLEGL]->hanimFrame->q, &Xaxis, RADTODEG(newUpperLegs.yaw), rslCOMBINEPRECONCAT);
			RslQuatRotate(
				&m_pFrames[PED_UPPERLEGR]->hanimFrame->q, &Xaxis, RADTODEG(newUpperLegs.yaw), rslCOMBINEPRECONCAT);
			bDontAcceptIKLookAts = true;
		}
	}
}

float
CPed::WorkOutHeadingForMovingFirstPerson(float offset)
{
	if (!IsPlayer())
		return 0.0f;
	float leftRight = CPad::GetPad(0)->GetPedWalkLeftRight();
	float upDown = CPad::GetPad(0)->GetPedWalkUpDown();
	if (upDown == 0.0f) {
		if (leftRight > 0.0f)
			((CPlayerPed *)this)->m_fWalkAngle = -HALFPI;
		else if (leftRight < 0.0f)
			((CPlayerPed *)this)->m_fWalkAngle = HALFPI;
	} else
		((CPlayerPed *)this)->m_fWalkAngle = atan2f(-leftRight, -upDown);
	return CGeneral::LimitRadianAngle(offset + ((CPlayerPed *)this)->m_fWalkAngle);
}

void
CPed::UpdatePosition()
{
	if (!(bIsStanding || GetIsInWater()) || m_attachedTo)
		return;
	if (GetFight(this)->bIsHolding) {
		SetMoveSpeed(0.0f, 0.0f, 0.0f);
		return;
	}
	CVector2D velocityChange;
	CVector pos = GetPosition();
	SetRotateZ(m_fRotationCur);
	Translate(pos.x, pos.y, pos.z);
	if (m_pCurrentPhysSurface) {
		CVector velocityOfSurface;
		if (!IsPlayer() && m_pCurrentPhysSurface->IsVehicle() &&
			((CVehicle *)m_pCurrentPhysSurface)->GetVehicleType() == VEHICLE_TYPE_BOAT) {
			CVector offsetToSurface = GetPosition();
			offsetToSurface.z -= FEET_OFFSET;
			offsetToSurface -= m_pCurrentPhysSurface->GetPosition();
			velocityOfSurface = CrossProduct(m_pCurrentPhysSurface->m_vecTurnSpeed, offsetToSurface) +
				m_pCurrentPhysSurface->GetMoveSpeed();
			float slideMult = -m_pCurrentPhysSurface->m_vecTurnSpeed.MagnitudeSqr();
			velocityOfSurface += CTimer::GetTimeStep() * (slideMult * offsetToSurface);
			CVector speed = GetMoveSpeed();
			speed.z = velocityOfSurface.z;
			SetMoveSpeed(speed);
		} else {
			const CVector &offset = m_vecOffsetFromPhysSurface;
			float y = offset.y, x = offset.x, z = offset.z;
			velocityOfSurface = m_pCurrentPhysSurface->GetSpeed(x, y, z);
			if (m_pCurrentPhysSurface->IsVehicle() &&
				((CVehicle *)m_pCurrentPhysSurface)->GetVehicleType() == VEHICLE_TYPE_JETSKI) {
				velocityOfSurface.x *= 0.3f;
				velocityOfSurface.y *= 0.3f;
			}
		}
		velocityChange.x = m_moved.x + velocityOfSurface.x - GetMoveSpeed().x;
		velocityChange.y = m_moved.y + velocityOfSurface.y - GetMoveSpeed().y;
		m_fRotationCur += m_pCurrentPhysSurface->m_vecTurnSpeed.z * CTimer::GetTimeStep();
		m_fRotationDest += m_pCurrentPhysSurface->m_vecTurnSpeed.z * CTimer::GetTimeStep();
	} else if (m_nSurfaceTouched == SURFACE_STEEP_CLIFF &&
		(m_vecDamageNormal.x != 0.0f || m_vecDamageNormal.y != 0.0f)) {
		CVector2D reactionForce(m_vecDamageNormal.x, m_vecDamageNormal.y);
		reactionForce.Normalise();
		SetMoveSpeed(0.0f, 0.0f, -0.001f);
		velocityChange.x = 0.02f * reactionForce.x + m_moved.x;
		velocityChange.y = 0.02f * reactionForce.y + m_moved.y;
		float reactionAndVelocityDotProd = DotProduct2D(reactionForce, velocityChange);
		if (reactionAndVelocityDotProd < 0.0f) {
			velocityChange.x -= reactionAndVelocityDotProd * reactionForce.x;
			velocityChange.y -= reactionAndVelocityDotProd * reactionForce.y;
		}
	} else {
		velocityChange.x = m_moved.x - GetMoveSpeed().x;
		velocityChange.y = m_moved.y - GetMoveSpeed().y;
	}
	if (m_pCurrentPhysSurface && (!m_pCurrentPhysSurface->bInfiniteMass || m_pCurrentPhysSurface->m_phy_flagA08)) {
		float speedChange = velocityChange.Magnitude();
		float changeMult = speedChange;
		if (GetPedState() == PED_DIE && m_pCurrentPhysSurface->IsVehicle())
			changeMult = 0.002f * CTimer::GetTimeStep();
		else if (!(m_pCurrentPhysSurface->IsVehicle() &&
					 (((CVehicle *)m_pCurrentPhysSurface)->GetVehicleType() == VEHICLE_TYPE_BOAT ||
						 ((CVehicle *)m_pCurrentPhysSurface)->GetVehicleType() == VEHICLE_TYPE_JETSKI)))
			changeMult = 0.01f * CTimer::GetTimeStep();
		if (speedChange > changeMult) {
			velocityChange.x *= changeMult / speedChange;
			velocityChange.y *= changeMult / speedChange;
		}
	}
	CVector newSpeed = m_vecMoveSpeed;
	newSpeed.x += velocityChange.x;
	newSpeed.y += velocityChange.y;
	SetMoveSpeed(newSpeed);
	if (gbPathSeekForAll) {
		CAnimBlendAssociation *walkAssoc = GetWalkAnim();
		if (walkAssoc) {
			float animSpeed = walkAssoc->speed;
			if (m_seek.GetPhase() && !m_seek.IsAtEnd()) {
				animSpeed -= 0.1f;
				if (animSpeed < 0.0f)
					animSpeed = 0.0f;
			} else {
				animSpeed += 0.1f;
				if (animSpeed > 1.0f)
					animSpeed = 1.0f;
			}
			walkAssoc->speed = animSpeed;
		}
	}
}

void
CPed::CalculateNewOrientation()
{
	if (IsPedInControl()) {
		CVector pos = GetPosition();
		SetRotate(0.0f, 0.0f, m_fRotationCur);
		SetPosition(pos.x, pos.y, pos.z);
	}
}

void
CPed::ClearAll()
{
	if (!IsPedInControl() && GetPedState() != PED_DEAD)
		return;
	SetPedState(PED_NONE);
	SetMoveState(PEDMOVE_NONE);
	SetSeekTarget(NULL);
	SetSeekPos(CVector(0.0f, 0.0f, 0.0f));
	SetFleeFrom(NULL);
	SetFleeFromPos(CVector(0.0f, 0.0f, 0.0f));
	SetFleeFrom(NULL);
	m_fleeTimer = 0;
	m_threatEx = NULL;
	SetUsesCollision(true);
	ClearPointGunAt();
	bIsPointingGunAt = false;
	bRenderPedInCar = true;
	bKnockedUpIntoAir = false;
	bKnockedOffBike = false;
	m_pCollidingEntity = NULL;
}

static inline RslRGBA
MakeRGBA(uint8 r, uint8 g, uint8 b, uint8 a)
{
	RslRGBA c = { r, g, b, a };
	return c;
}

void
CPed::UpdateBreath()
{
	if (!GetIsInWater()) {
		m_fBreath = Min(1.0f, m_fBreath + CTimer::GetTimeStep() * 0.002f);
	} else if (!IsPlayer() || !((CPlayerPed *)this)->GetPlayerInfoForThisPlayerPed()->m_bInfiniteOxygen) {
		float use = m_vecMoveSpeed.Magnitude2D() * 0.005f + 0.00005f;
		//! MAYBE: a variable of its own is needed for the match
		float minBreath = 0.0f;
		if (m_nPedType == PEDTYPE_COP)
			use *= 3.0f;
		m_fBreath = MaxF(m_fBreath - use * CTimer::GetTimeStep(), minBreath);
		if (m_fBreath <= minBreath) {
			if (!bDrownsInWater)
				m_fBreath = 0.001f;
			else
				SetDrowning();
		}
	}
}

// The ped enters or leaves the water: every animation is replaced by the one of the other group at the same point
void
CPed::SwapSwimAnims()
{
	RslElementGroup *clump = (RslElementGroup *)m_rslObject;
	for (CAnimBlendAssociation *assoc = RslAnimBlendElementGroupGetFirstAssociation(clump); assoc;
		assoc = assoc->next) {
		AssocGroupId group;
		AnimationId anim;
		anim = (AnimationId)assoc->animId;
		group = (AssocGroupId)assoc->groupId;
		if (GetIsInWater())
			MapSwimAnim(clump, &group, &anim);
		else
			UnmapSwimAnim(clump, &group, &anim);
		if (anim != assoc->animId) {
			int32 flags = assoc->flags;
			float blendAmount = assoc->blendAmount;
			float blendDelta = assoc->blendDelta;
			CAnimBlendAssociation *newAssoc = AddAnimation(clump, group, anim);
			newAssoc->flags = flags;
			newAssoc->blendAmount = blendAmount;
			newAssoc->blendDelta = blendDelta;
			newAssoc->SetCurrentTime(newAssoc->hierarchy->totalLength * assoc->GetProgress());
			newAssoc->speed = assoc->speed;
			assoc->blendDelta = -8.0f;
			assoc->flags |= ASSOC_DELETEFADEDOUT | ASSOC_FADEOUTWHENDONE;
		}
	}
	if (DyingOrDead() && GetIsInWater()) {
		CAnimBlendAssociation *drownAssoc =
			BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_DROWN, 1000.0f);
		drownAssoc->SetCurrentTime(drownAssoc->hierarchy->totalLength * 0.95f);
		drownAssoc->blendAmount = 0.99f;
		drownAssoc->blendDelta = 0.0001f;
		drownAssoc->speed = 0.0f;
	}
}

static inline uint8
GetRed(RslRGBA c)
{
	return c.r;
}
static inline uint8
GetGreen(RslRGBA c)
{
	return c.g;
}
static inline uint8
GetBlue(RslRGBA c)
{
	return c.b;
}

void
CPed::ProcessBuoyancy()
{
	static uint32 nGeneratePedRaindrops = 0; // 0x486DB8, name ours (nGenerateRaindrops is a table name at 0x481A08)
	static uint32 nGenerateWaterCircles = 0; // 0x486DBC
	float buoyancyLevel = 2.0f;

	if (InVehicle()) {
		bool wasInWater = GetIsInWater();
		bIsInWater = false;
		bIsSwimming = false;
		if (wasInWater)
			SwapSwimAnims();
		bIsDrowning = false;
		return;
	}

	CVector buoyancyPoint;
	CVector buoyancyImpulse;
	if (GetPedState() == PED_DEAD || GetPedState() == PED_DIE)
		buoyancyLevel = 1.4f;
	else if (IsInState68() && m_fBreath <= 0.0f)
		buoyancyLevel = 1.0f;

	if (mod_Buoyancy.ProcessBuoyancy(this, GRAVITY * m_fMass * buoyancyLevel, &buoyancyPoint, &buoyancyImpulse)) {
		bTouchingWater = true;
		bool nearGround = false;
		CVector startPos = GetPosition();
		CColPoint point;
		CEntity *entity;
		float radius = CModelInfo::ms_modelInfoPtrs[m_modelIndex]->GetColModel()->boundingSphere.radius;
		float bottom = startPos.z - 3.0f;
		if (CWorld::ProcessVerticalLine(
				startPos, bottom, point, entity, true, true, false, false, false, false, NULL)) {
			if (entity->IsVehicle() &&
				(((CVehicle *)entity)->GetVehicleType() == VEHICLE_TYPE_BOAT ||
					((CVehicle *)entity)->GetVehicleType() == VEHICLE_TYPE_JETSKI) &&
				!entity->bRenderScorched) {
				bIsInWater = false;
				bIsSwimming = false;
				return;
			}
			if (startPos.z <
				point.GetPoint().z + CModelInfo::ms_modelInfoPtrs[m_modelIndex]->GetColModel()->boundingSphere.radius)
				nearGround = true;
		}
		if (!nearGround) {
			if (CWorld::ProcessVerticalLine(startPos + 0.3f * GetForward(), bottom, point, entity, true, true, false,
					false, false, false, NULL)) {
				if (startPos.z < point.GetPoint().z +
						CModelInfo::ms_modelInfoPtrs[m_modelIndex]->GetColModel()->boundingSphere.radius)
					nearGround = true;
			}
		}

		RslRGBA colour = MakeRGBA(127.5f * (pTimeCycle->m_fCurrentAmbientRed + pTimeCycle->GetDirectionalRed() * 0.5f),
			127.5f * (pTimeCycle->m_fCurrentAmbientGreen + pTimeCycle->GetDirectionalGreen() * 0.5f),
			127.5f * (pTimeCycle->m_fCurrentAmbientBlue + pTimeCycle->GetDirectionalBlue() * 0.5f),
			CGeneral::GetRandomNumberInRange(48, 96));

		bool wasInWater = GetIsInWater();
		float waterLevel;
		CVector headPos = startPos +
			CModelInfo::ms_modelInfoPtrs[m_modelIndex]->GetColModel()->boundingSphere.radius * GetUp() +
			0.2f * GetForward();
		CWaterLevel::GetWaterLevel(headPos.x, headPos.y, headPos.z, &waterLevel, bTouchingWater);
		if (IsInState68() && headPos.z > waterLevel)
			SetPedState(PED_IDLE);

		float height = startPos.z - waterLevel;
		if (height > radius * 0.55f)
			bIsDrowning = false;
		else if (height < radius * 0.5f)
			bIsDrowning = true;
		if (height > radius * 0.95f)
			bIsSwimming = false;
		else
			bIsSwimming = true;
		if (wasInWater) {
			if (height > radius * 0.08f) {
				if (nearGround) {
					bIsInWater = false;
					SwapSwimAnims();
				}
			}
			bIsDrowning = false;
		} else if (height < radius * 0.01f) {
			bIsInWater = true;
			SwapSwimAnims();
		}
		if (GetIsInWater())
			m_nSurfaceTouched = 35;

		// lie on the slope of the waves
		CVector2D dir(headPos.x - startPos.x, headPos.y - startPos.y);
		float rise = waterLevel - mod_Buoyancy.m_waterlevel;
		float dist = dir.Magnitude();
		if (dist != 0.0f) {
			CMatrix rot;
			rot.SetRotateX(atanf(rise / dist));
			rot.px = 0.0f;
			rot.py = 0.0f;
			rot.pz = 0.0f;
			rot.pw = 1.0f;
			GetMatrix() *= rot;
		}

		ApplyMoveForce(buoyancyImpulse);

		CRGBA splashColour(GetRed(colour), GetGreen(colour), GetBlue(colour), 100);
		CVector pos;
		if (m_nMoveState == PEDMOVE_STILL || GetPedState() == PED_DEAD) {
			uint32 step = (CTimer::GetTimeInMilliseconds() >> 6) & 15;
			if (step == 0 || step == 7) {
				GetPedBoneWorldPosition(pos, 1);
				pos.z = CWaterLevel::mspSurface->GetHeight(pos.x, pos.y) + 5.97f;
				CParticle::AddParticle(PARTICLE_RAIN_SPLASH_BIGGROW, pos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.0f,
					splashColour, 0, 0, 0, 600);
			} else if (step == 3 && GetPedState() != PED_DEAD) {
				GetPedBoneWorldPosition(pos, 1);
				pos.z = CWaterLevel::mspSurface->GetHeight(pos.x, pos.y) + 5.97f;
				CParticle::AddParticle(PARTICLE_RAIN_SPLASH_BIGGROW, pos, CVector(0.0f, 0.0f, 0.0f), NULL, 2.0f,
					splashColour, 0, 0, 0, 1200);
			}
		} else {
			GetPedBoneWorldPosition(pos, 1);
			pos -= GetForward();
			pos.z = CWaterLevel::mspSurface->GetHeight(pos.x, pos.y) + 5.97f;
			{
				CVector dir(0.0f, 0.0f, 0.0f);
				int32 side = CGeneral::GetRandomNumberInRange(-1, 2);
				if (side != 0) {
					dir += side * GetRight() * 0.001f;
					dir.z = -0.001f;
				}
				CParticle::AddParticle(CTimer::GetTimeInMilliseconds() & 1 ? PARTICLE_76 : PARTICLE_77, pos, dir, NULL,
					0.0f, splashColour, 0, 0, 0, 700);
			}
			if (m_nMoveState == PEDMOVE_SPRINT) {
				CVector forward = GetForward();
				forward.Normalise();
				forward.x *= 0.1f;
				forward.y *= 0.1f;
				forward.z = 0.02f;
				uint8 bones[4] = { 5, 6, 9, 10 }; // hands and feet
				for (uint8 i = 0; i < 4; i++) {
					GetPedBoneWorldPosition(pos, bones[i]);
					float level = CWaterLevel::mspSurface->GetHeight(pos.x, pos.y) + 5.97f - 0.1f;
					uint8 bit = 1 << i;
					if (m_nLimbsUnderWater & bit) {
						if (level < pos.z) {
							m_nLimbsUnderWater &= ~bit;
							pos.z = level;
							CParticle::AddParticle(
								PARTICLE_CAR_SPLASH, pos, forward, NULL, 0.006f, CRGBA(255, 255, 255, 255), 0, 0, 0, 0);
						}
					} else if (pos.z < level) {
						m_nLimbsUnderWater |= bit;
						pos.z = level;
						CParticle::AddParticle(
							PARTICLE_75, pos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.3f, splashColour, 0, 0, 0, 400);
						if (i < 2)
							// a stroke of the arm
							DMAudio.PlayOneShot(
								m_audioEntityId, SOUND_FRONTEND_HURRICANE, CGeneral::GetRandomNumberInRange(500, 1000));
					}
				}
			}
		}

		if (bTryingToReachDryLand && !(GetPedState() == PED_DIE || GetPedState() == PED_DEAD)) {
			if (buoyancyImpulse.z / m_fMass > GRAVITY * 0.4f * CTimer::GetTimeStep()) {
				bTryingToReachDryLand = false;
				CVector pos = GetPosition();
				if (PlacePedOnDryLand()) {
					if (m_fHealth > 20.0f)
						InflictDamage(NULL, WEAPONTYPE_DROWNING, 15.0f, PEDPIECE_TORSO, 0);
					if (bIsInTheAir) {
						RslAnimBlendElementGroupSetBlendDeltas((RslElementGroup *)m_rslObject, ASSOC_PARTIAL, -1000.0f);
						bIsInTheAir = false;
					}
					pos.z = pos.z - 0.8f;
					CParticleObject::AddObject(8, pos, CVector(0.0f, 0.0f, 0.0f), 0.0f, 50, colour, true);
					SetMoveSpeed(0.0f, 0.0f, 0.0f);
					if (GetPedState() != PED_FALL)
						SetPedState(PED_IDLE);
					return;
				}
			}
		}

		float speedMult = 0.0f;
		if (buoyancyImpulse.z / m_fMass > GRAVITY * CTimer::GetTimeStep() ||
			mod_Buoyancy.m_waterlevel > GetPosition().z + 0.6f) {
			speedMult = Pow(0.9f, CTimer::GetTimeStep());
			SetMoveSpeed(speedMult * GetMoveSpeed());
			bIsStanding = false;
		}
		if (buoyancyImpulse.z / m_fMass > GRAVITY * 0.25f * CTimer::GetTimeStep()) {
			if (speedMult == 0.0f)
				speedMult = Pow(0.9f, CTimer::GetTimeStep());
			CVector speed = GetMoveSpeed();
			speed.x *= speedMult;
			speed.y *= speedMult;
			if (speed.z < -0.1f) {
				speed.z = -0.01f;
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_SPLASH, 0.0f);
				CVector aBitForward = GetPosition() + 2.2f * speed;
				float level = 0.0f;
				if (CWaterLevel::GetWaterLevel(aBitForward.x, aBitForward.y, aBitForward.z, &level, false))
					aBitForward.z = level;
				CParticleObject::AddObject(8, aBitForward, CVector(0.0f, 0.0f, 0.1f), 0.0f, 200, colour, true);
				nGeneratePedRaindrops = CTimer::GetTimeInMilliseconds() + 80;
				nGenerateWaterCircles = CTimer::GetTimeInMilliseconds() + 100;
			} else if (speed.z < -0.04f)
				speed.z = -0.02f;
			SetMoveSpeed(speed);
		}
		if (nGenerateWaterCircles && CTimer::GetTimeInMilliseconds() >= nGenerateWaterCircles) {
			CVector pos = GetPosition();
			float level = 0.0f;
			if (CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &level, false))
				pos.z = level;
			if (pos.z != 0.0f) {
				nGenerateWaterCircles = 0;
				for (int i = 0; i < 4; i++) {
					CVector circlePos = pos;
					circlePos.x += CGeneral::GetRandomNumberInRange(-0.75f, 0.75f);
					circlePos.y += CGeneral::GetRandomNumberInRange(-0.75f, 0.75f);
					CParticle::AddParticle(PARTICLE_RAIN_SPLASH_BIGGROW, circlePos, CVector(0.0f, 0.0f, 0.0f), NULL,
						0.0f, colour, 0, 0, 0, 0);
				}
			}
		}
		if (nGeneratePedRaindrops && CTimer::GetTimeInMilliseconds() >= nGeneratePedRaindrops) {
			RslRGBA zeroColor = MakeRGBA(0, 0, 0, 0);
			CVector pos = GetPosition();
			float level = 0.0f;
			if (CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &level, false))
				pos.z = level;
			if (pos.z >= 0.0f) {
				nGeneratePedRaindrops = 0;
				pos.z += 0.25f;
				CParticleObject::AddObject(9, pos, CVector(0.0f, 0.0f, 0.0f), 4.5f, 1500, zeroColor, true);
			}
		}
	} else {
		bTouchingWater = false;
		if (GetIsInWater()) {
			bIsInWater = false;
			bIsSwimming = false;
			SwapSwimAnims();
		}
		bIsSwimming = false;
		bIsInWater = false;
		bIsDrowning = false;
	}
	UpdateBreath();
}
// adjustments of the turning part of the minigun, names ours
float fMinigunTopAngle = 6.431f; // 0x486DC0
float fMinigunTopZ = 0.046f; // 0x486DC4
float fMinigunTopX = 0.9f; // 0x486DC8
bool gbPedsUsePathSeek = true; // 0x486DCC
bool gbPedsUseFollowPathSeek = false; // 0x486DD0

bool
CPed::IsPlayingFullBodyAnim(CAnimBlendAssociation *except)
{
	CAnimBlendAssociation *assoc;
	for (assoc = RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject); assoc;
		assoc = assoc->next) {
		CAnimBlendAssociation *original =
			CAnimManager::Instance()->GetAnimAssociation((AssocGroupId)assoc->groupId, (AnimationId)assoc->animId);
		// a swimming animation counts when the one of its group is not partial
		if (assoc &&
			(!(assoc->flags & ASSOC_PARTIAL) || assoc->flags & ASSOC_SWIM && !(original->flags & ASSOC_PARTIAL)) &&
			(!except || except != assoc))
			break;
	}
	return assoc != NULL;
}

static CEntity *
GetNothing(CPed *ped) // 0x1F4A60, name ours
{
	CVector unused; // 16 bytes on the stack that nothing uses
	return NULL;
}

// The peds around see what the player of the fight does and react to it
static void
WarnPedsAroundFight(CPed *ped)
{
	if (ped->GetPedState() == PED_FIGHT)
		return;
	sFightMoveWeapon *weapon = GetFight(ped)->GetFightMove().GetWeapon(ped);
	if ((float)weapon->m_damage <= 0.0f)
		return;
	for (int32 i = 0; i < ped->m_numNearPeds; i++) {
		if ((ped->m_nearPeds[i]->GetPosition() - ped->GetPosition()).MagnitudeSqr() < 16.0f) {
			if (ped->m_nearPeds[i]->CanSeeEntity(ped, DEGTORAD(120.0f))) {
				uint32 byPlayer = 0;
				if (ped->m_nearPeds[i]->OnlyReactsToHit(ped, &byPlayer))
					ped->m_nearPeds[i]->ReactToAttack(ped);
			}
		}
	}
}

void
CPed::ProcessControl()
{
	CEntity *foundEnt;

	RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject);
	bIsSeeking = false;
	bool doFightAI = false;
	if (!IsPlayer())
		doFightAI = GetPedState() != PED_DRIVING;
	sFightKeys fightKeys(0, 0, 0);

	if (m_bNailedToSubwayTracks && CTimer::GetTimeInMilliseconds() > m_nSubwayNailTime && GetPedState() == PED_IDLE) {
		bCollidesWithEntities = 1;
		m_bNailedToSubwayTracks = 0;
	}

	if (((CTimer::GetFrameCounter() + m_randomSeed) & 31) == 0)
		PruneReferences();

	int32 alpha = CVisibilityComponents::GetElementGroupAlpha((RslElementGroup *)m_rslObject);
	if (bFadeOut) {
		RemoveUnloadedAnims();
		alpha -= 8;
		if (alpha < 0) {
			alpha = 0;
			FlagToDestroyWhenNextProcessed();
		}
	} else if (alpha < 255) {
		alpha += 16;
		if (alpha > 255)
			alpha = 255;
	}
	CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)m_rslObject, alpha);

	bIsShooting = false;
	bDonePositionOutOfCollision = false;
	BuildPedLists();
	ProcessBuoyancy();

	if (GetPedState() == PED_ARRESTED) {
		ServiceTalking();
		return;
	}

	TalkInFight();
	GetFightAttackers()->Update();
	if (doFightAI) {
		cPedFightAI *fight = &m_fight;
		fight->GetKeys(this, &fightKeys);
		if (fight->UpdateKeys(this, &fightKeys))
			fight->m_nextMove = 0xFF;
		fight->Process(&fightKeys, this);
	}

	if (GetPedState() == PED_DEAD) {
		DeadPedMakesTyresBloody();
		if (CGame::nastyGame && !GetIsInWater()) {
			uint32 timeSinceDeath = CTimer::GetTimeInMilliseconds() - m_bloodyFootprintCountOrDeathTime;
			float bloodRadius = 0.0f;
			if (timeSinceDeath >= 2000) {
				if (timeSinceDeath > 7000)
					bloodRadius = 5000.0f * 0.00015f;
				else
					bloodRadius = (timeSinceDeath - 2000) * 0.00015f;
			}

			for (uint16 i = 0; i < m_numNearPeds; i++) {
				if (m_nearPeds[i]->GetPedState() == PED_DIE || m_nearPeds[i]->GetPedState() == PED_DEAD)
					continue;
				CVector dist = m_nearPeds[i]->GetPosition() - GetPosition();
				bool inBlood = dist.MagnitudeSqr() < SQR(bloodRadius);
				if (inBlood) {
					m_nearPeds[i]->m_bloodyFootprintCountOrDeathTime = 200;
					m_nearPeds[i]->m_nFootprintKind = 1;
					if (m_nearPeds[i]->IsPlayer() && !m_nearPeds[i]->bIsLooking &&
						m_nearPeds[i]->GetPedState() != PED_ATTACK && m_nearPeds[i]->GetPedState() != PED_FIGHT) {
						int16 camMode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
						if (camMode != CCam::MODE_SNIPER && camMode != CCam::MODE_CAMERA && camMode != CCam::MODE_47 &&
							camMode != CCam::MODE_ROCKETLAUNCHER && camMode != CCam::MODE_M16_1STPERSON &&
							camMode != CCam::MODE_1STPERSON && camMode != CCam::MODE_HELICANNON_1STPERSON &&
							!TheCamera.Cams[TheCamera.ActiveCam].GetWeaponFirstPersonOn()) {
							m_nearPeds[i]->SetLookFlag(this, true);
							m_nearPeds[i]->SetLookTimer(500);
						}
					}
				}
			}

			if (timeSinceDeath > 2000) {
				CVector bloodPos = GetPosition();
				timeSinceDeath -= 2000;
				if (timeSinceDeath < 5000) {
					CShadows::StoreStaticShadow((uint32)this + 17, SHADOWTYPE_DARK, gpBloodPoolTex, &bloodPos,
						timeSinceDeath * 0.00015f, 0.0f, 0.0f, timeSinceDeath * -0.00015f, 255, 255, 0, 0, 4.0f, 1.0f,
						40.0f, false, 0.0f);
				} else if (!m_deadBleeding) {
					CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, &bloodPos, 5000.0f * 0.00015f, 0.0f,
						0.0f, -5000.0f * 0.00015f, 255, 255, 0, 0, 4.0f, 40000, 1.0f);
					m_deadBleeding = true;
				}
			}
		}
		if (ServiceTalkingWhenDead())
			ServiceTalking();
		if (GetIsInWater()) {
			bIsStanding = false;
			bWasStanding = false;
			CPhysical::ProcessControl();
			return;
		}
		// falls until it lies on something
		if (CheckCollision() || m_pMyVehicle)
			return;
		CMatrix oldMatrix(GetMatrix());
		bIsStuck = false;
		bHasContacted = false;
		bIsInSafePosition = false;
		bWasPostponed = false;
		bHasHitWall = false;
		SetUsesCollision(true);
		SetMoveSpeed(CVector(0.0f, 0.0f, m_vecMoveSpeed.z));
		ApplyMoveSpeed();
		if (CheckCollision())
			GetMatrix() = oldMatrix;
		SetIsInSafePosition(true);
		bIsStuck = false;
		bUsesCollision = false;
		CPhysical::ProcessControl();
		return;
	}

	KeepFightOutOfWalls();

	bWasStanding = false;
	if (bIsStanding && !CWorld::bForceProcessControl && m_pCurrentPhysSurface &&
		m_pCurrentPhysSurface->bIsInSafePosition) {
		SetWasPostponed(true);
		return;
	}

	if (IsPedInControl() && m_nWaitState == WAITSTATE_FALSE && 0.01f * CTimer::GetTimeStep() > m_fDistanceTravelled &&
		(m_nStoredMoveState == PEDMOVE_WALK || m_nStoredMoveState == PEDMOVE_RUN ||
			m_nStoredMoveState == PEDMOVE_SPRINT)) {
		if (m_panicCounter < 50)
			m_panicCounter++;
	} else
		m_panicCounter = 0;

	if (m_fHealth <= 1.0f && GetPedState() <= PED_STATES_NO_AI && !bIsInTheAir && !bIsLanding)
		SetDie();

	bool wasPushedAlongByCar = bPushedAlongByCar;
	bPushedAlongByCar = false;
	bCollidedWithMyVehicle = false;

	if (bUsesCollision && ((m_pDamageEntity && m_fDamageImpulse > 0.0f) || (IsPlayer() && bIsStuck)) &&
		GetPedState() != PED_DIE && !GetPedAttractorManager()->IsInQueue(this, m_attractor)) {
		CEntity *collidingEnt = m_pDamageEntity;

		if (m_panicCounter == 50 && IsPedInControl()) {
			SetWaitState(WAITSTATE_STUCK, NULL);
		} else if (collidingEnt) {
			switch (collidingEnt->GetType()) {
			case ENTITY_TYPE_7:
				if (!((CNetVehicle *)collidingEnt)->m_pStates->IsA(VehicleType))
					break;
				// a vehicle of another player
			case ENTITY_TYPE_VEHICLE: {
				CVehicle *collidingVeh = (CVehicle *)collidingEnt;
				float collidingVehSpeedSqr = collidingVeh->m_vecMoveSpeed.MagnitudeSqr();
				int32 oldHealth = m_fHealth;
				bool playerSufferSound = false;

				if (collidingVeh == m_carInObjective)
					bCollidedWithMyVehicle = true;

				if (collidingVeh->GetModelIndex() == MI_AIRTRAIN && IsPlayer() && collidingVehSpeedSqr > 0.0001f) {
					int32 dir =
						GetLocalDirection(CVector2D(-collidingVeh->GetMoveSpeed().x, -collidingVeh->GetMoveSpeed().y));
					bIsStanding = false;
					SetFall(1000, (AnimationId)(dir + ANIM_STD_HIGHIMPACT_FRONT), false);
					Say(SOUND_PED_DAMAGE);
					InflictDamage(collidingVeh, WEAPONTYPE_RAMMEDBYCAR, 75.0f, PEDPIECE_TORSO, dir);
				} else if (collidingVehSpeedSqr > SQR(0.05f)) {
					float adjustedImpulse = m_fDamageImpulse;
					if (IsPlayer() && bIsStanding) {
						float forwardVecAndDamageDirDotProd =
							DotProduct(m_vecAnimMoveDelta.y * GetForward(), m_vecDamageNormal);
						if (forwardVecAndDamageDirDotProd < 0.0f)
							adjustedImpulse = Max(0.0f, adjustedImpulse + forwardVecAndDamageDirDotProd * m_fMass);
					}
					if (adjustedImpulse > m_fMass / 20.0f)
						DMAudio.PlayOneShot(collidingVeh->m_audioEntityId, SOUND_CAR_PED_COLLISION, adjustedImpulse);

					if (IsPlayer()) {
						if (adjustedImpulse > 20.0f)
							adjustedImpulse = 20.0f;
						if (adjustedImpulse > 5.0f) {
							if (adjustedImpulse > 13.0f)
								Say(SOUND_PED_DAMAGE);
							else
								playerSufferSound = true;
						}

						// on which side of the vehicle is the player
						float angleToVehFront = collidingVeh->GetForward().Heading();
						CVector colMinVec = CModelInfo::GetColModel(collidingVeh->GetModelIndex())->boundingBox.min;
						CVector colMaxVec = CModelInfo::GetColModel(collidingVeh->GetModelIndex())->boundingBox.max;
						CVector vehColCenterDist = (colMinVec + colMaxVec) * 0.5f;
						vehColCenterDist = collidingVeh->GetMatrix() * vehColCenterDist;
						vehColCenterDist = vehColCenterDist - GetPosition();
						float angleDiff = CGeneral::LimitRadianAngle(angleToVehFront - vehColCenterDist.Heading());
						float vehTopRightHeading = Atan2(colMaxVec.x - colMinVec.x, colMaxVec.y - colMinVec.y);
						CVector vehDist = GetPosition() - collidingVeh->GetPosition();
						vehDist.Normalise();

						float speedTowardsPlayer;
						if (Abs(angleDiff) < vehTopRightHeading || Abs(angleDiff) > PI - vehTopRightHeading) {
							speedTowardsPlayer = DotProduct(vehDist, collidingVeh->m_vecMoveSpeed);
						} else if (angleDiff > 0.0f) {
							CVector left = -collidingVeh->GetRight();
							speedTowardsPlayer = DotProduct(left, collidingVeh->m_vecMoveSpeed);
							if (collidingVehSpeedSqr > SQR(0.1f) && speedTowardsPlayer < 0.1f &&
								DotProduct(collidingVeh->GetRight(), GetForward()) > 0.0f &&
								DotProduct(vehDist, collidingVeh->m_vecMoveSpeed) > 0.0f)
								SetEvasiveStep(collidingVeh, 1);
						} else {
							speedTowardsPlayer = DotProduct(collidingVeh->GetRight(), collidingVeh->m_vecMoveSpeed);
							if (collidingVehSpeedSqr > SQR(0.1f) && speedTowardsPlayer < 0.1f &&
								DotProduct(collidingVeh->GetRight(), GetForward()) < 0.0f &&
								DotProduct(vehDist, collidingVeh->m_vecMoveSpeed) > 0.0f)
								SetEvasiveStep(collidingVeh, 1);
						}

						if (speedTowardsPlayer > 0.1f) {
							bIsStanding = false;
							float damage = 50.0f;
							int32 dir = GetLocalDirection(
								CVector2D(-collidingVeh->GetMoveSpeed().x, -collidingVeh->GetMoveSpeed().y));
							SetFall(1000, (AnimationId)(dir + ANIM_STD_HIGHIMPACT_FRONT), false);
							if (collidingVeh->GetModelIndex() != MI_TRAIN)
								damage = wasPushedAlongByCar ? 10.0f : 20.0f;
							InflictDamage(collidingVeh, WEAPONTYPE_RAMMEDBYCAR, damage, PEDPIECE_TORSO, dir);
							if (GetPosition().z < 0.0f && collidingVeh->GetModelIndex() == MI_TRAIN)
								NailToSubwayTracks();
							Say(SOUND_PED_DAMAGE);
						} else if (GetPedState() != PED_FIGHT) {
							SetLookFlag(collidingVeh, true);
							SetLookTimer(700);
						}
					} else {
						KillPedWithCar(collidingVeh, m_fDamageImpulse);
					}
					if (m_pCollidingEntity != collidingVeh)
						bPushedAlongByCar = true;
				} else if (IsPedInControl() &&
					(!IsPlayer() || GetObjective() == OBJECTIVE_GOTO_AREA_ON_FOOT ||
						GetObjective() == OBJECTIVE_GOTO_SEAT_ON_FOOT || GetObjective() == OBJECTIVE_GOTO_ATM_ON_FOOT ||
						GetObjective() == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT ||
						GetObjective() == OBJECTIVE_GOTO_PIZZA_ON_FOOT ||
						GetObjective() == OBJECTIVE_GOTO_SHELTER_ON_FOOT ||
						GetObjective() == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT ||
						GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER || GetObjective() == OBJECTIVE_SPRINT_TO_AREA ||
						GetObjective() == OBJECTIVE_RUN_TO_AREA)) {
					if (collidingVeh == m_pCurrentPhysSurface && !IsPlayer()) {
						if (Abs(m_fRotationCur - m_fRotationDest) < 0.01f && CanPedJumpThis(collidingVeh, NULL))
							SetJump();
					} else if (!bVehEnterDoorIsBlocked && GetPedState() != PED_FIGHT) {
						if (collidingVeh->GetStatus() == STATUS_PLAYER && CharCreatedBy != MISSION_CHAR) {
							if (CTimer::GetTimeInMilliseconds() <
									CWorld::Players[CWorld::PlayerInFocus].m_nLastBumpPlayerCarTimer &&
								m_nPedStateTimer < CTimer::GetTimeInMilliseconds()) {
								if (GetFleeFrom() != collidingVeh) {
									SetFlee(collidingVeh, 4000);
									bUsePedNodeSeek = false;
									SetMoveState(PEDMOVE_WALK);
								}
							} else if (GetPedState() == PED_SEEK_CAR) {
								SetDirectionToWalkAroundObject(collidingVeh);
								CWorld::Players[CWorld::PlayerInFocus].m_nLastBumpPlayerCarTimer = m_nPedStateTimer;
							} else
								SetDirectionToWalkAroundVehicle(collidingVeh);
						} else if (GetPedState() != PED_SEEK_CAR) {
							SetDirectionToWalkAroundVehicle(collidingVeh);
						} else {
							SetDirectionToWalkAroundObject(collidingVeh);
							CWorld::Players[CWorld::PlayerInFocus].m_nLastBumpPlayerCarTimer = m_nPedStateTimer;
						}
					}
				} else if (IsPlayer() && !bIsInTheAir) {
					bool hasDriver = collidingVeh->Is7() ? ((CNetVehicle *)collidingVeh)->GetState()->bHasDriver
														 : collidingVeh->pDriver != NULL;
					if (IsPedInControl() && ((CPlayerPed *)this)->m_fMoveSpeed == 0.0f && !bIsLooking &&
						CTimer::GetTimeInMilliseconds() > m_lookTimer && hasDriver) {
						((CPlayerPed *)this)->AnnoyPlayerPed(false);
						SetLookFlag(collidingVeh, true);
						SetLookTimer(1300);
						if (GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED ||
							GetWeaponSlot(GetWeapon()->m_eWeaponType) == WEAPONSLOT_HANDGUN ||
							GetWeaponSlot(GetWeapon()->m_eWeaponType) == WEAPONSLOT_SUBMACHINEGUN ||
							GetWeaponSlot(GetWeapon()->m_eWeaponType) == WEAPONSLOT_MELEE)
							bShakeFist = true;
					} else {
						SetLookFlag(collidingVeh, true);
						SetLookTimer(500);
					}
				}

				if ((int32)m_fHealth < oldHealth && playerSufferSound)
					Say(SOUND_PED_HIT);
				break;
			}
			case ENTITY_TYPE_PED:
				CollideWithPed((CPed *)collidingEnt);
				if (((CPed *)collidingEnt)->IsPlayer()) {
					CPlayerPed *player = (CPlayerPed *)collidingEnt;
					Say(SOUND_PED_PED_COLLISION);
					if (GetMoveState() > PEDMOVE_STILL && player->IsPedInControl() && player->m_fMoveSpeed < 1.0f &&
						!player->bIsLooking && CTimer::GetTimeInMilliseconds() > player->m_lookTimer) {
						player->AnnoyPlayerPed(false);
						player->SetLookFlag(this, true);
						player->SetLookTimer(1300);
						// the slots of the weapon of this ped, not of the player
						if (player->GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED ||
							player->GetWeaponSlot(GetWeapon()->m_eWeaponType) == WEAPONSLOT_HANDGUN ||
							player->GetWeaponSlot(GetWeapon()->m_eWeaponType) == WEAPONSLOT_SUBMACHINEGUN ||
							player->GetWeaponSlot(GetWeapon()->m_eWeaponType) == WEAPONSLOT_MELEE)
							player->bShakeFist = true;
					}
				}
				break;
			case ENTITY_TYPE_BUILDING:
			case ENTITY_TYPE_5:
			case ENTITY_TYPE_OBJECT: {
				if ((collidingEnt->IsObject() &&
						((CObject *)collidingEnt)->m_nSpecialCollisionResponseCases != COLLRESPONSE_FENCEPART) ||
					(CModelInfo::GetColModel(collidingEnt->GetModelIndex())->boundingBox.GetMax().x < 3.0f &&
						CModelInfo::GetColModel(collidingEnt->GetModelIndex())->boundingBox.GetMax().y < 3.0f)) {
					if (!IsPlayer()) {
						SetDirectionToWalkAroundObject(collidingEnt);
						break;
					}
				}
				if (IsPlayer()) {
					bHitSomethingLastFrame = true;
					break;
				}

				float angleToFaceWhenHit = CGeneral::GetRadianAngleBetweenPoints(GetPosition().x, GetPosition().y,
					GetPosition().x + m_vecDamageNormal.x, GetPosition().y + m_vecDamageNormal.y);
				float neededTurn = Abs(m_fRotationCur - angleToFaceWhenHit);
				if (neededTurn > PI)
					neededTurn = TWOPI - neededTurn;
				float oldDestRot = CGeneral::LimitRadianAngle(m_fRotationDest);

				if (GetPedState() != PED_FOLLOW_PATH) {
					if (m_pedInObjective &&
						(GetObjective() == OBJECTIVE_GOTO_CHAR_ON_FOOT ||
							GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT)) {
						if (m_pedInObjective->IsPlayer() && (neededTurn < DEGTORAD(20.0f) || m_panicCounter > 10)) {
							if (CanPedJumpThis(collidingEnt, &m_vecDamageNormal)) {
								SetJump();
							} else if (m_vecDamageNormal.z > 0.5f) {
								// nothing: a slope
							} else {
								if (GetObjective() != OBJECTIVE_KILL_CHAR_ON_FOOT) {
									SetWaitState(WAITSTATE_PLAYANIM_TAXI, NULL);
									m_headingRate = 0.0f;
									SetLookFlag(m_pedInObjective, true);
									SetLookTimer(3000);
									Say(SOUND_PED_TAXI_CALL);
								} else {
									if (m_nPedType == PEDTYPE_COP && m_nWaitState != WAITSTATE_LOOK_ABOUT)
										((CCopPed *)this)->field_624++;
									SetWaitState(WAITSTATE_LOOK_ABOUT, NULL);
								}
							}
						} else {
							if (m_pLookTarget)
								m_pLookTarget->CleanUpOldReference(&m_pLookTarget);
							m_pLookTarget = m_pedInObjective;
							if (m_pLookTarget)
								m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
							TurnBody();
						}
					} else {
						if (m_nPedType != PEDTYPE_COP && neededTurn < DEGTORAD(15.0f) &&
							m_nWaitState == WAITSTATE_FALSE &&
							(GetStoredMoveState() == PEDMOVE_RUN || GetStoredMoveState() == PEDMOVE_SPRINT) &&
							m_vecDamageNormal.z < 0.3f) {
							CAnimBlendAssociation *runAssoc =
								GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_RUN);
							if (!runAssoc)
								runAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_RUNFAST);
							if (runAssoc && runAssoc->blendAmount > 0.9f && runAssoc->IsRunning())
								SetWaitState(WAITSTATE_HITWALL, NULL);
						}

						if (GetPedState() == PED_FLEE_POS) {
							CVector2D fleePos;
							fleePos = collidingEnt->GetPosition().To2D();
							uint32 oldFleeTimer = m_fleeTimer;
							SetFlee(fleePos, 5000);
							if (oldFleeTimer != m_fleeTimer)
								m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 500;
						} else if (GetPedState() == PED_FLEE_ENTITY &&
							(neededTurn < DEGTORAD(25.0f) || m_panicCounter > 10)) {
							m_collidingThingTimer = CTimer::GetTimeInMilliseconds() + 2500;
							m_collidingEntityWhileFleeing = collidingEnt;
							m_collidingEntityWhileFleeing->RegisterReference(
								(CEntity **)&m_collidingEntityWhileFleeing);
							if (m_nWaitState != WAITSTATE_HITWALL)
								SetWaitState(WAITSTATE_TURN180, NULL);
							m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 5000;
							Flee();
						} else if (neededTurn < DEGTORAD(60.0f)) {
							CVector2D nodePos = CVector(0.0f, 0.0f, 0.0f).To2D();
							int32 closestNodeId = gpThePaths->FindNodeClosestToCoors(
								GetPosition() + 4.0f * CVector(m_vecDamageNormal.x, m_vecDamageNormal.y, 0.0f),
								PATH_PED, 100.0f, false, false, false, false);

							float angleToFace;
							if (GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT ||
								GetObjective() == OBJECTIVE_KILL_CHAR_ANY_MEANS) {
								// half way to the direction away from the wall
								angleToFace = CGeneral::GetRadianAngleBetweenPoints(
									m_vecDamageNormal.x, m_vecDamageNormal.y, 0.0f, 0.0f);
								if (angleToFace < m_fRotationCur)
									angleToFace += TWOPI;
								angleToFace -= m_fRotationCur;
								if (angleToFace > PI) {
									angleToFace = m_fRotationCur - (TWOPI - angleToFace) * 0.5f;
									m_fRotationCur -= DEGTORAD(m_pedStats->m_headingChangeRate) * 2.0f;
								} else {
									angleToFace = m_fRotationCur + angleToFace * 0.5f;
									m_fRotationCur += DEGTORAD(m_pedStats->m_headingChangeRate) * 2.0f;
								}
								m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 200;
								if (m_nPedType == PEDTYPE_COP && m_pedInObjective) {
									float angleToCriminal =
										CGeneral::GetRadianAngleBetweenPoints(m_pedInObjective->GetPosition().x,
											m_pedInObjective->GetPosition().y, GetPosition().x, GetPosition().y);
									angleToCriminal = CGeneral::LimitRadianAngle(angleToCriminal);
									angleToFace = CGeneral::LimitRadianAngle(angleToFace);
									if (angleToCriminal < angleToFace)
										angleToCriminal += TWOPI;
									angleToCriminal -= angleToFace;
									if (angleToCriminal > DEGTORAD(150.0f) && angleToCriminal < DEGTORAD(210.0f))
										((CCopPed *)this)->m_bStopAndShootDisabledZone = true;
								}
							} else if (GetPedState() == PED_SEEK_POS || GetPedState() == PED_SEEK_CAR) {
								CVector2D distToNode, distToSeekPos;
								nodePos = gpThePaths->m_pathNodes[closestNodeId].GetPosition().To2D();
								angleToFace = CGeneral::GetRadianAngleBetweenPoints(
									nodePos.x, nodePos.y, GetPosition().x, GetPosition().y);
								distToNode = nodePos - GetPosition().To2D();
								distToSeekPos = CVector2D(GetSeekPos() - GetPosition());
								if (DotProduct2D(distToNode, distToSeekPos) < 0.0f) {
									m_fRotationCur = m_fRotationDest;
									break;
								}
							} else if (GetPedState() == PED_WANDER_PATH) {
								SetNextPathNode(&gpThePaths->m_pathNodes[closestNodeId]);
								nodePos = CVector2D(GetNextPathNodeOffsetPos());
								angleToFace = CGeneral::GetRadianAngleBetweenPoints(
									nodePos.x, nodePos.y, GetPosition().x, GetPosition().y);
							} else if (GetPedState() == PED_FOLLOW_PATH) {
								nodePos = GetFollowPathNodePos();
								angleToFace = CGeneral::GetRadianAngleBetweenPoints(
									nodePos.x, nodePos.y, GetPosition().x, GetPosition().y);
							} else {
								CVector2D node;
								gpThePaths->m_pathNodes[closestNodeId].GetPosition2D(node);
								if (node != nodePos) {
									nodePos = node;
								} else {
									// no node: away from the wall, a little at random
									CVector awayFromWall = GetPosition() + 3.0f * m_vecDamageNormal +
										CVector((CGeneral::GetRandomNumber() & 511) * 0.004f - 1.0f,
											(CGeneral::GetRandomNumber() & 511) * 0.004f - 1.0f, 0.0f);
									nodePos.x = awayFromWall.x;
									nodePos.y = awayFromWall.y;
								}
								angleToFace = CGeneral::GetRadianAngleBetweenPoints(
									nodePos.x, nodePos.y, GetPosition().x, GetPosition().y);
								if (GetPedState() != PED_FOLLOW_PATH)
									m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 500;
							}

							m_fRotationDest = CGeneral::LimitRadianAngle(angleToFace);
							if (m_fRotationDest > m_fRotationCur + PI)
								m_fRotationDest -= TWOPI;
							else if (m_fRotationDest < m_fRotationCur - PI)
								m_fRotationDest += TWOPI;

							if (oldDestRot == m_fRotationDest && CTimer::GetTimeInMilliseconds() > m_nPedStateTimer) {
								m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 200;
								m_fRotationDest += HALFPI;
							}
						}
					}
					if (GetPedState() != PED_WANDER_PATH && GetPedState() != PED_FLEE_ENTITY)
						ClearNextPathNode();
				} else if (DotProduct(m_vecDamageNormal, GetForward()) < -0.866f &&
					CanPedJumpThis(collidingEnt, &m_vecDamageNormal)) {
					SetJump();
				}
				bHitSomethingLastFrame = true;
				break;
			}
			}
		}

		CVector forceDir;
		CColPoint foundCol;
		CVector posToCheck;
		CColPoint foundCol2;
		// shared by all branches below: heights over the ground, walking direction, ground height (the registers of the
		// original show it; names ours)
		float value1, value2;
		if (!bIsInTheAir && !Jumping() && m_fDamageImpulse > 0.0f) {
			forceDir = m_vecDamageNormal;
			forceDir.z = 0.0f;
			if (bIsStanding)
				forceDir *= 4.0f;
			else
				forceDir *= 0.5f;
			ApplyMoveForce(forceDir);
		}

		if ((bIsInTheAir && !(GetPedState() == PED_DIE || GetPedState() == PED_DEAD)) ||
			(!bIsStanding && !bWasStanding && GetPedState() == PED_FALL)) {
			value1 = 0.0f;
			foundEnt = NULL;
			if (m_nPedStateTimer <= 0 || m_nPedStateTimer > 1000) {
				m_nPedStateTimer = 0;
				m_vecHitLastPos = GetPosition();
				forceDir = CVector(0.0f, 0.0f, 0.0f);
			} else {
				forceDir = GetPosition() - m_vecHitLastPos;
			}
			m_nPedStateTimer++;

			// has hardly moved for some time
			bool isStuck = (m_nPedStateTimer > 50.0f / (4.0f * Max(0.5f, CTimer::GetTimeStep())) &&
							   forceDir.MagnitudeSqr() < m_nPedStateTimer * 0.01f) ||
				(m_nCollisionRecords > 1 && m_nPedStateTimer > 50.0f / (2.0f * Max(0.5f, CTimer::GetTimeStep())) &&
					Abs(forceDir.z) < m_nPedStateTimer * 0.004f);

			if (isStuck) {
				if (((m_randomSeed + 3 + CTimer::GetFrameCounter()) % 8) == 0) {
					value1 = 1.0f;
					value2 = 1.04f;
					posToCheck = CVector(px, py, pz + value1);
					if (CWorld::ProcessVerticalLine(
							posToCheck, pz - value2, foundCol, foundEnt, true, true, false, true, false, false, NULL)) {
						if (!bHeadStuckInCollision || foundCol.GetPoint().z + value2 < pz) {
							GetMatrix().pz = foundCol.GetPoint().z + value2;
							GetMatrix().UpdateRW();
							if (bHeadStuckInCollision)
								bHeadStuckInCollision = false;
						}
						SetLanding();
						SetIsStanding(true);
					}
				} else if (IsPlayer() && !Jumping() && CPad::GetPad(0)->JumpJustDown()) {
					value1 = CPad::GetPad(0)->GetPedWalkLeftRight();
					value2 = CPad::GetPad(0)->GetPedWalkUpDown();
					if (Abs(value1) > 0.0f || Abs(value2) > 0.0f) {
						m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(0.0f, 0.0f, -value1, value2);
						m_fRotationDest = CGeneral::LimitRadianAngle(m_fRotationDest - TheCamera.Orientation);
						m_fRotationCur = m_fRotationDest;
						SetOrientation(0.0f, 0.0f, m_fRotationCur);
					}
					SetJump();
					m_nPedStateTimer = 0;
					m_vecHitLastPos = GetPosition();
					forceDir = CVector(0.0f, 0.0f, 0.0f);
				} else if (IsPlayer()) {
					value1 = CPad::GetPad(0)->GetPedWalkLeftRight();
					value2 = CPad::GetPad(0)->GetPedWalkUpDown();
					if (Abs(value1) > 0.0f || Abs(value2) > 0.0f) {
						m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(0.0f, 0.0f, -value1, value2);
						m_fRotationDest = CGeneral::LimitRadianAngle(m_fRotationDest - TheCamera.Orientation);
						m_fRotationCur = m_fRotationDest;
						SetOrientation(0.0f, 0.0f, m_fRotationCur);
					}
					CAnimBlendAssociation *jumpAssoc =
						GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_JUMP_GLIDE);
					if (!jumpAssoc)
						jumpAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL_GLIDE);
					if (jumpAssoc) {
						jumpAssoc->blendDelta = -3.0f;
						jumpAssoc->flags |= ASSOC_DELETEFADEDOUT;
					}
					if (Jumping())
						SetPedState(PED_IDLE);
				} else {
					CAnimBlendAssociation *jumpAssoc =
						GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_JUMP_GLIDE);
					if (!jumpAssoc)
						jumpAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL_GLIDE);
					if (jumpAssoc) {
						jumpAssoc->blendDelta = -3.0f;
						jumpAssoc->flags |= ASSOC_DELETEFADEDOUT;
					}
				}
			} else {
				bool isStuckAtBuilding = m_nCollisionRecords == 1 && m_aCollisionRecords[0] &&
					m_aCollisionRecords[0]->IsBuilding() &&
					m_nPedStateTimer > 50.0f / (2.0f * Max(0.5f, CTimer::GetTimeStep())) &&
					Abs(forceDir.z) < m_nPedStateTimer * 0.004f;

				if (isStuckAtBuilding) {
					posToCheck.x = -forceDir.y;
					posToCheck.y = forceDir.x;
					posToCheck.z = 1.0f;
					posToCheck.Normalise();

					// the ground on both sides
					float groundZ2;
					if (CWorld::ProcessVerticalLine(GetPosition() + posToCheck, -20.0f, foundCol, foundEnt, true, false,
							false, false, false, false, NULL))
						value1 = foundCol.GetPoint().z;
					else
						value1 = 500.0f;
					if (CWorld::ProcessVerticalLine(GetPosition() - posToCheck, -20.0f, foundCol2, foundEnt, true,
							false, false, false, false, false, NULL))
						groundZ2 = foundCol2.GetPoint().z;
					else
						groundZ2 = 501.0f;

					int16 sideToLand = 0;
					if ((GetPosition().z - 1.04f < value1 && groundZ2 < 500.0f) ||
						(GetPosition().z - 1.04f < value1 && GetPosition().z - 1.04f < groundZ2))
						sideToLand = 1;
					else if (GetPosition().z - 1.04f < groundZ2 && value1 < 499.0f)
						sideToLand = 2;

					if (sideToLand > 0 && !bHeadStuckInCollision) {
						if (sideToLand == 2)
							GetMatrix().GetPosition() = foundCol2.GetPoint();
						else
							GetMatrix().GetPosition() = foundCol.GetPoint();
						GetMatrix().pz += 1.04f;
						GetMatrix().UpdateRW();
						SetLanding();
						SetIsStanding(true);
					}

					if (value1 < groundZ2)
						posToCheck = -posToCheck;
					posToCheck.z = 1.0f;
					ApplyMoveForce(4.0f * posToCheck);
					GetMatrix().SetTranslateOnly(GetPosition() + 0.25f * posToCheck);
					m_fRotationCur = CGeneral::LimitRadianAngle(
						CGeneral::GetRadianAngleBetweenPoints(posToCheck.x, posToCheck.y, 0.0f, 0.0f));
					m_fRotationDest = m_fRotationCur;
					SetOrientation(0.0f, 0.0f, m_fRotationCur);
					if (GetPedState() != PED_FALL && !bIsPedDieAnimPlaying)
						SetFall(1000, ANIM_STD_HIGHIMPACT_BACK, true);
					bIsInTheAir = false;
				} else if (m_vecDamageNormal.z > 0.4f) {
					if (Jumping()) {
						if (m_nWaitTimer > 2000)
							m_nWaitTimer = 0;
						else if (m_nWaitTimer < 1000)
							m_nWaitTimer += (uint32)(CTimer::GetTimeStep() * 20.0f);
					}
					forceDir = m_vecDamageNormal;
					forceDir.z = 0.0f;
					if (Abs(forceDir.x) + Abs(forceDir.y) > 0.0f) {
						forceDir.Normalise();
						if (Jumping() && m_nWaitTimer < 300)
							ApplyMoveForce(-4.0f * forceDir);
						else
							ApplyMoveForce(2.0f * forceDir);
					}
				}
			}
		} else if (m_nPedStateTimer < 1001) {
			m_nPedStateTimer = 0;
		}
	} else {
		bHitSomethingLastFrame = false;
		if (m_nPedStateTimer < 1001) {
			if (m_nPedStateTimer >= 501 || !bIsInTheAir)
				m_nPedStateTimer = 0;
			else if (m_nPedStateTimer)
				m_nPedStateTimer--;
		}
	}

	if (bIsDucking)
		Duck();

	if (bStartWanderPathOnFoot) {
		if (IsPedInControl()) {
			ClearAll();
			SetWanderPath(m_nPathDir);
			bStartWanderPathOnFoot = false;
		} else if (GetPedState() == PED_DRIVING) {
			bWanderPathAfterExitingCar = true;
			SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
			bStartWanderPathOnFoot = false;
		}
	}

	if (!bIsStanding && GetMoveSpeed().z > 0.25f)
		SetMoveSpeed(Pow(0.95f, CTimer::GetTimeStep()) * GetMoveSpeed());

	bool doesNotMove = false;
	if (!IsPlayer() && bIsStanding && GetMoveSpeed().x == 0.0f && GetMoveSpeed().y == 0.0f &&
		GetMoveSpeed().z == 0.0f && (GetMoveState() == PEDMOVE_STILL || GetMoveState() == PEDMOVE_NONE) &&
		m_vecAnimMoveDelta.x == 0.0f && m_vecAnimMoveDelta.y == 0.0f && !Jumping() && !bIsInTheAir)
		doesNotMove = m_pCurrentPhysSurface == NULL;
	// one more frame after the collision around has been loaded
	if (bWaitsForCollision) {
		bHasWaitedForCollision = true;
	} else {
		bool hasWaited = bHasWaitedForCollision;
		bHasWaitedForCollision = false;
		if (hasWaited)
			doesNotMove = false;
	}

	if (doesNotMove) {
		bHasContacted = false;
		bIsInSafePosition = false;
		bWasPostponed = false;
		bHasHitWall = false;
		m_nCollisionRecords = 0;
		bHasCollided = false;
		m_nDamagePieceType = 0;
		m_fDamageImpulse = 0.0f;
		m_pDamageEntity = NULL;
		m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
		m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
	} else {
		CPhysical::ProcessControl();
	}

	if (GetPedState() == PED_DIE && !bIsPedDieAnimPlaying) {
		if ((bIsStanding && (!m_pCurrentPhysSurface || IsPlayer() || m_pCurrentPhysSurface->bInfiniteMass)) ||
			GetIsInWater() || !GetUsesCollision())
			SetDead();
		m_pCurrentPhysSurface = NULL;
		return;
	}

	RequestDelayedWeapon();
	PlayFootSteps();
	if (GetPedState() != PED_DEAD) {
		CalculateNewVelocity();
		CalculateNewOrientation();
	}
	UpdatePosition();
	if (IsPlayer())
		PushSwimmerBack(this);
	if (!GetFight(this)->bIsHeld && IsPedInControl() && !bIsStanding && !m_pDamageEntity) {
		if (m_attachedTo) {
			bIsInTheAir = false;
		} else if (CheckIfInTheAir()) {
			SetInTheAir();
			bHeadStuckInCollision = false;
		}
	}
	ProcessObjective();

	if (!bAimsFromVehicle) {
		CAnimBlendAssociation *assoc = NULL;
		bool shootsWithoutAiming = false;
		CWeaponInfo *info = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
		if (!IsPlayer() &&
			(GetWeapon()->m_eWeaponType == WEAPONTYPE_TEC9 || GetWeapon()->m_eWeaponType == WEAPONTYPE_SILENCED_INGRAM))
			shootsWithoutAiming = true;
		if (info) {
			assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, GetCrouchReloadAnim(info));
			if (!assoc)
				assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, GetReloadAnim(info));
		}
		m_pedIK.ClearFlag(0xF8);

		if (bIsAimingGun && !assoc && !shootsWithoutAiming)
			AimGun();
		else if (bIsRestoringGun)
			RestoreGunPosition();

		if (bIsLooking && GetPedState() != PED_FIGHT && !shootsWithoutAiming)
			MoveHeadToLook();
		else if (bIsRestoringLook)
			RestoreHeadPosition();
	}

	if (bIsInTheAir)
		InTheAir();

	if (bUpdateAnimHeading && GetPedState() != PED_GETUP && GetPedState() != PED_FALL) {
		m_fRotationCur -= HALFPI;
		m_fRotationDest = m_fRotationCur;
		bUpdateAnimHeading = false;
	}

	if (m_nWaitState != WAITSTATE_FALSE)
		Wait();

	FightStrike();

	switch (GetPedState()) {
	case PED_HANDS_UP:
		if (m_pedStats->m_flags & STAT_GUN_PANIC) {
			if (!GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_HANDSCOWER)) {
				AddAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HANDSCOWER);
				Say(SOUND_PED_HANDS_COWER, 1500);
			}
		} else if (!GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_HANDSUP)) {
			AddAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HANDSUP);
			Say(SOUND_PED_HANDS_COWER);
		}
		break;
	case PED_GETUP: SetGetUp(); break;
	case PED_UNK_39:
		if (StepBack())
			ClearStepBack();
		break;
	case PED_SEEK_IN_BOAT: SeekBoatPosition(); break;
	case PED_DRIVING:
		if (!m_pMyVehicle) {
			if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER || GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER)
				QuitEnteringCar();
			SetInVehicle(false);
			SetPedState(PED_NONE);
			FlagToDestroyWhenNextProcessed();
			return;
		}
		if (m_pMyVehicle->pDriver == this) {
			DriveVehicle();
			if (!m_pMyVehicle)
				return;
		} else {
			LookForSexyPeds();
			LookForSexyCars();
		}
		if (!IsPlayer() && m_pMyVehicle->m_vehType == VEHICLE_TYPE_BOAT &&
			FindPlayerPed()->m_pCurrentPhysSurface == m_pMyVehicle &&
			(CharCreatedBy != MISSION_CHAR || !bIsPlayerFriend))
			SetObjective(OBJECTIVE_KILL_CHAR_ON_BOAT, FindPlayerPed());
		break;
	case PED_SEEK_CAR: SeekCar(); break;
	case PED_FLEE_ENTITY:
		if (GetFleeFrom()) {
			if (CTimer::GetTimeInMilliseconds() > m_nPedStateTimer) {
				ms_vec2DFleePosition = GetFleeFrom()->GetPosition().To2D();
				Flee();
			}
		} else {
			bMakeFleeScream = false;
			SetIdle();
		}
		break;
	case PED_FLEE_POS:
		ms_vec2DFleePosition = GetFleeFromPos();
		Flee();
		break;
	case PED_ATTACK: Attack(); break;
	case PED_FIGHT: {
		CPed *attacker = (CPed *)GetNothing(this);
		uint32 byPlayer = 0;
		if (attacker && attacker->OnlyReactsToHit(this, &byPlayer))
			attacker->ReactToAttack(this);
		break;
	}
	case PED_AIM_GUN:
	case PED_UNK_50:
		if (m_pPointGunAt && m_pPointGunAt->IsPed() && ((CPed *)m_pPointGunAt)->CanSeeEntity(this, DEGTORAD(120.0f)))
			((CPed *)m_pPointGunAt)->ReactToPointGun(this);
		PointGunAt();
		break;
	case PED_CHAT: Chat(); break;
	case PED_UNK_44: ProcessClimb(); break;
	case PED_IDLE: Idle(); break;
	case PED_LOOK_ENTITY:
	case PED_LOOK_HEADING: TurnBody(); break;
	case PED_FALL: Fall(); break;
	case PED_DROWNING: Drown(); break;
	case PED_UNK_67: ProcessBeingJacked(); return;
	case PED_PAUSE: Pause(); break;
	case PED_WANDER_PATH: WanderPath(); break;
	case PED_FOLLOW_PATH: FollowPath(); break;
	case PED_BUY_ICECREAM: BuyIceCream(); break;
	case PED_INVESTIGATE: InvestigateEvent(); break;
	case PED_ANSWER_MOBILE: AnswerMobile(); break;
	case PED_ON_FIRE:
		if (IsPlayer())
			break;
		if (m_pFire) {
			if (CTimer::GetTimeInMilliseconds() > m_fleeTimer && !m_pFire->m_bIsScriptFire) {
				m_pFire->Extinguish();
			} else {
				if (GetFleeFrom())
					ms_vec2DFleePosition = GetFleeFrom()->GetPosition().To2D();
				else
					ms_vec2DFleePosition = GetFleeFromPos();
				Flee();
			}
		} else {
			SetLastPedState(PED_NONE);
			SetWanderPath(0);
			SetWaitState(WAITSTATE_FINISH_FLEE, NULL);
		}
		break;
	}
	WarnPedsAroundFight(this);
	SetMoveAnim();

	if ((bPedIsBleeding || m_bleedCounter != 0) && CGame::nastyGame) {
		if (m_bleedCounter != 0)
			m_bleedCounter--;
		if (!(CTimer::GetFrameCounter() & 7)) {
			CVector cameraDist = GetPosition() - TheCamera.GetPosition();
			if (cameraDist.MagnitudeSqr() < SQR(50.0f)) {
				float length = (CGeneral::GetRandomNumber() & 127) * 0.0015f + 0.15f;
				CVector bloodPos;
				bloodPos.x = px + ((CGeneral::GetRandomNumber() & 127) - 64) * 0.007f;
				bloodPos.y = py + ((CGeneral::GetRandomNumber() & 127) - 64) * 0.007f;
				bloodPos.z = pz + 1.0f;
				CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, &bloodPos, length, 0.0f, 0.0f, -length,
					255, 255, 0, 0, 4.0f, (CGeneral::GetRandomNumber() & 4095) + 2000, 1.0f);
			}
		}
	}

	ServiceTalking();
	if (InVehicle() && !m_pMyVehicle) {
		if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER || GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER)
			QuitEnteringCar();
		SetInVehicle(false);
	}

	if (bHeldHostageInCar && m_pMyVehicle && m_pMyVehicle->pDriver && m_pMyVehicle->pDriver->IsPlayer() &&
		m_pMyVehicle->PedsShouldScreamOnDisembarking() && !bHasScreamed) {
		bHasScreamed = true; // has screamed
		Say(SOUND_PED_FLEE_SPRINT);
	}

	if (m_delayedSoundID >= 0 && CTimer::GetTimeInMilliseconds() > m_delayedSoundTimer) {
		Say(m_delayedSoundID);
		m_delayedSoundID = -1;
		m_delayedSoundTimer = 0;
	}

	if (bFannyMagnetCheat && m_nPedType == PEDTYPE_CIVMALE && !m_leader) // 1dae1c: 4
		SetLeader(FindPlayerPed());

	if (!IsPlayer() && GetWeapon()->m_eWeaponType == WEAPONTYPE_CHAINSAW && GetPedState() != PED_ATTACK && !InVehicle())
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_CHAINSAW_IDLE, 0.0f);

	if (doFightAI)
		GetFight(this)->ProcessWalk(this, &fightKeys);
	bWasSeeking = bIsSeeking;
}

int32
CPed::ProcessEntityCollision(CEntity *collidingEnt, CColPoint *collidingPoints)
{
	bool collidedWithBoat = false;
	bool belowTorsoCollided = false;
	float gravityEffect = -0.15f * CTimer::GetTimeStep();
	CColPoint intersectionPoint;
	if (!bUsesCollision && !bJustCheckCollision)
		return 0;
	if (collidingEnt->IsVehicle()) {
		if (((CVehicle *)collidingEnt)->GetVehicleType() == VEHICLE_TYPE_BOAT ||
			((CVehicle *)collidingEnt)->GetVehicleType() == VEHICLE_TYPE_JETSKI)
			collidedWithBoat = true;
		else if (((CVehicle *)collidingEnt)->GetVehicleType() == VEHICLE_TYPE_BICYCLE && GetPedState() == PED_DEAD)
			return 0;
	}
	// ofc we're not vehicle
	if (!m_bIsVehicleBeingShifted && !bSkipLineCol && !collidingEnt->IsPed()) {
		if (!bCollisionProcessed) {
			m_pCurrentPhysSurface = NULL;
			if (bIsStanding) {
				SetIsStanding(false);
				SetWasStanding(true);
			}
			SetCollisionProcessed(true);
			m_fCollisionSpeed += GetMoveSpeed().Magnitude2D() * CTimer::GetTimeStep();
			bStillOnValidPoly = false;
			if (!IsPlayer() &&
				(m_fCollisionSpeed < 1.0f || (m_fCollisionSpeed < 2.0f && GetPedState() == PED_WANDER_PATH))) {
				CVector pos(px, py, pz);
				float potentialGroundZ = pz - FEET_OFFSET;
				if (bWasStanding) {
					pos.z += -0.25f;
				}
				if (CCollision::IsStoredPolyStillValidVerticalLine(
						pos, potentialGroundZ, intersectionPoint, &m_collPoly)) {
					bStillOnValidPoly = true;
					if (!bHeadStuckInCollision || FEET_OFFSET + intersectionPoint.point.z < pz) {
						pz = FEET_OFFSET + intersectionPoint.point.z;
						if (bHeadStuckInCollision)
							bHeadStuckInCollision = false;
					}
					if (!GetFight(this)->IsInShovedFall() || GetMoveSpeed().z <= 0.0f) {
						CVector speed = GetMoveSpeed();
						speed.z = 0.0f;
						SetMoveSpeed(speed);
						SetIsStanding(true);
					}
				} else {
					m_collPoly.valid = false;
					m_fCollisionSpeed = 0.0f;
					bHitSteepSlope = false;
				}
			} else {
				m_collPoly.valid = false;
				m_fCollisionSpeed = 0.0f;
				bHitSteepSlope = false;
			}
		}
		if (!bStillOnValidPoly) {
			CVector potentialCenter(px, py, pz - 0.52f);
			// 0.52f should be a ped's approx. radius
			float totalRadiusWhenCollided = collidingEnt->GetBoundRadius() + 0.52f - gravityEffect;
			if (bWasStanding) {
				if (collidedWithBoat) {
					potentialCenter.z += 2.0f * gravityEffect;
					totalRadiusWhenCollided += Abs(gravityEffect);
				} else {
					potentialCenter.z += gravityEffect;
				}
			}
			if ((potentialCenter - collidingEnt->GetBoundCentre()).MagnitudeSqr() < sq(totalRadiusWhenCollided)) {
				CColLine ourLine;
				ourLine.p0.x = px;
				ourLine.p0.y = py;
				ourLine.p0.z = pz;
				ourLine.p1.x = px;
				ourLine.p1.y = py;
				ourLine.p1.z = pz - FEET_OFFSET;
				if (bWasStanding) {
					ourLine.p1.z = ourLine.p1.z + gravityEffect;
					ourLine.p0.z = ourLine.p0.z + -0.25f;
				}
				float minDist = 1.0f;
				belowTorsoCollided = CCollision::ProcessVerticalLine(ourLine, collidingEnt->GetMatrix(),
					*CModelInfo::GetColModel(collidingEnt->GetModelIndex()), intersectionPoint, minDist, false, false,
					&m_collPoly);
				if (collidedWithBoat && bWasStanding && !belowTorsoCollided) {
					ourLine.p0.z = ourLine.p1.z;
					ourLine.p1.z = ourLine.p1.z + gravityEffect;
					belowTorsoCollided = CCollision::ProcessVerticalLine(ourLine, collidingEnt->GetMatrix(),
						*CModelInfo::GetColModel(collidingEnt->GetModelIndex()), intersectionPoint, minDist, false,
						false, &m_collPoly);
				}
				if (belowTorsoCollided) {
					if (!bIsStanding || FEET_OFFSET + intersectionPoint.point.z > pz ||
						collidedWithBoat && 3.12f + intersectionPoint.point.z > pz) {
						if (collidingEnt->IsVehicle() || collidingEnt->IsObject()) {
							m_pCurrentPhysSurface = (CPhysical *)collidingEnt;
							if (m_pCurrentPhysSurface)
								m_pCurrentPhysSurface->RegisterReference((CEntity **)&m_pCurrentPhysSurface);
							m_vecOffsetFromPhysSurface = intersectionPoint.point - collidingEnt->GetPosition();
							m_pCurSurface = collidingEnt;
							if (m_pCurSurface)
								m_pCurSurface->RegisterReference((CEntity **)&m_pCurSurface);
							m_collPoly.valid = false;
							if (collidingEnt->IsVehicle() &&
								(((CVehicle *)collidingEnt)->GetVehicleType() == VEHICLE_TYPE_BOAT ||
									((CVehicle *)collidingEnt)->GetVehicleType() == VEHICLE_TYPE_JETSKI)) {
								bOnBoat = true;
							} else {
								bOnBoat = false;
							}
						} else {
							m_pCurSurface = collidingEnt;
							if (m_pCurSurface)
								m_pCurSurface->RegisterReference((CEntity **)&m_pCurSurface);
							bTryingToReachDryLand = false;
							bOnBoat = false;
						}
						if (!bHeadStuckInCollision || FEET_OFFSET + intersectionPoint.point.z < pz) {
							if (GetPedState() != PED_UNK_44) { // climbs
								pz = FEET_OFFSET + intersectionPoint.point.z;
								if (bHeadStuckInCollision)
									bHeadStuckInCollision = false;
							}
						}
						m_nSurfaceTouched = intersectionPoint.GetSurfaceB();
						if (m_nSurfaceTouched == SURFACE_STEEP_CLIFF) {
							bHitSteepSlope = true;
							m_vecDamageNormal = intersectionPoint.GetNormal();
						}
					}
					float damage;
					CAnimBlendAssociation *fallAnim = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL);
					if (!bWasStanding &&
						(((damage = GetMoveSpeed().Magnitude2D()) > 0.66f && !bPushedAlongByCar) ||
							(GetMoveSpeed().z < -0.25f)) &&
						m_pCollidingEntity != collidingEnt) {
						float damage2 = 100.0f * Max(0.0f, damage - 0.25f);
						damage = damage2;
						if (GetMoveSpeed().z < -0.25f)
							damage += (-0.25f - GetMoveSpeed().z) * 300.0f;
						uint8 dir = 2; // from backward
						if (GetMoveSpeed().x > 0.01f || GetMoveSpeed().x < -0.01f || GetMoveSpeed().y > 0.01f ||
							GetMoveSpeed().y < -0.01f) {
							CVector2D offset = -GetMoveSpeed();
							dir = GetLocalDirection(offset);
						}
						if (CSurfaceTable::IsSoftLanding(intersectionPoint.surfaceB.type))
							damage *= 0.5f;
						InflictDamage(collidingEnt, WEAPONTYPE_FALL, damage, PEDPIECE_TORSO, dir);
						if (IsPlayer() && damage2 > 5.0f) {
							Say(SOUND_PED_LAND);
							DMAudio.PlayOneShot(m_audioEntityId, SOUND_FALL_COLLAPSE, 1.0f);
						}
					} else if (!bWasStanding && fallAnim && -0.016f * CTimer::GetTimeStep() > GetMoveSpeed().z) {
						InflictDamage(collidingEnt, WEAPONTYPE_FALL, 15.0f, PEDPIECE_TORSO, 2);
					}
					if (!GetFight(this)->IsInShovedFall() || GetMoveSpeed().z <= 0.0f) {
						CVector newSpeed = GetMoveSpeed();
						newSpeed.z = 0.0f;
						SetMoveSpeed(newSpeed);
						SetIsStanding(true);
					}
				} else {
					bOnBoat = false;
				}
			}
		}
	}
	int ourCollidedSpheres =
		CCollision::ProcessColModels(GetMatrix(), *CModelInfo::GetColModel(GetModelIndex()), collidingEnt->GetMatrix(),
			*CModelInfo::GetColModel(collidingEnt->GetModelIndex()), collidingPoints, NULL, NULL);
	if (collidingEnt->GetModelIndex() == MI_MISSILE && GetPedState() == PED_DEAD)
		ourCollidedSpheres = 0;
	if (ourCollidedSpheres > 0 || belowTorsoCollided) {
		AddCollisionRecord(collidingEnt);
		if (!collidingEnt->IsBuilding())
			((CPhysical *)collidingEnt)->AddCollisionRecord(this);
		if (ourCollidedSpheres > 0 && (collidingEnt->IsBuilding() || collidingEnt->GetIsStatic())) {
			SetHasHitWall(true);
		}
	}
	if (collidingEnt->IsBuilding() || collidingEnt->GetIsStatic()) {
		if (bWasStanding) {
			CVector sphereNormal;
			float normalLength;
			for (int sphere = 0; sphere < ourCollidedSpheres; sphere++) {
				sphereNormal = collidingPoints[sphere].normal;
				if (sphereNormal.z < -0.99f && IsPlayer()) {
					normalLength = Sqrt(GetMoveSpeed().x * GetMoveSpeed().x + GetMoveSpeed().y * GetMoveSpeed().y);
					if (normalLength < 0.001f)
						normalLength = 0.001f;
					sphereNormal.x = -GetMoveSpeed().x / normalLength;
					sphereNormal.y = -GetMoveSpeed().y / normalLength;
					pz -= 0.05f;
					bHeadStuckInCollision = true;
					if (sphereNormal.z < 0.0f && sphereNormal.z > -1.0f)
						sphereNormal.z = 0.0f;
				} else {
					normalLength = Sqrt(sphereNormal.x * sphereNormal.x + sphereNormal.y * sphereNormal.y);
					if (normalLength != 0.0f) {
						sphereNormal.x = sphereNormal.x / normalLength;
						sphereNormal.y = sphereNormal.y / normalLength;
					}
				}
				sphereNormal.Normalise();
				collidingPoints[sphere].normal = sphereNormal;
				if (collidingPoints[sphere].surfaceB.type == SURFACE_STEEP_CLIFF)
					bHitSteepSlope = true;
			}
		}
	}
	return ourCollidedSpheres;
}

void
CPed::SetWeaponLockOnTarget(CEntity *target)
{
	if (m_pPointGunAt)
		m_pPointGunAt->CleanUpOldReference(&m_pPointGunAt);
	//! GUESS: an empty macro, shown by the alignment of the next label
	do {
	} while (0);
	m_pPointGunAt = target;
	if (m_pPointGunAt)
		m_pPointGunAt->RegisterReference(&m_pPointGunAt);
}

void
CPed::SetScriptTarget(CEntity *entity)
{
	if (m_pScriptTarget)
		m_pScriptTarget->CleanUpOldReference(&m_pScriptTarget);
	m_pScriptTarget = entity;
	if (entity)
		entity->RegisterReference(&m_pScriptTarget);
}

static void
particleProduceFootSplash(CPed *ped, CVector const &pos, float size, int times)
{
	RslRGBA color = { 32, 32, 32, 32 };
	for (int i = 0; i < times; i++) {
		CVector adjustedPos = pos;
		adjustedPos.x += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
		adjustedPos.y += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
		CParticle::AddParticle(PARTICLE_RAIN_SPLASHUP, adjustedPos, ped->GetForward() * -0.05f, nil, size, color, 0, 0,
			CGeneral::GetRandomNumber() & 1, 200);
	}
}

static void
particleProduceFootDust(CPed *ped, CVector const &pos, float size, int times)
{
	RslRGBA color = { 0, 0, 0, 0 };
	switch (ped->m_nSurfaceTouched) {
	case SURFACE_DEFAULT:
	default: break;
	case SURFACE_TARMAC:
	case SURFACE_GRAVEL:
	case SURFACE_PAVEMENT:
	case SURFACE_SAND:
	case SURFACE_SAND_BEACH:
	case SURFACE_CONCRETE_BEACH:
		for (int i = 0; i < times; i++) {
			CVector adjustedPos = pos;
			adjustedPos.x += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
			adjustedPos.y += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
			CParticle::AddParticle(
				PARTICLE_PEDFOOT_DUST, adjustedPos, CVector(0.0f, 0.0f, 0.0f), nil, size, color, 0, 0, 0, 0);
		}
		break;
	}
}

CVector &
CPed::GetBonePosition(CVector &pos, uint32 node) // 0x1DC0F8
{
	TransformToNode(pos, node);
	return pos;
}

// Place of a bone in the skeleton of the ped (CPed, 0x1FA7D0)
RslMatrix *
CPed::GetBoneMatrix(int32 bone)
{
	RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject);
	int32 index = RslTAnimIDGetIndex(tree, bone);
	return RslTAnimTreeGetMatrixArray(tree) + index;
}

bool
CPed::IsOffBalance()
{
	if (GetPedState() == PED_FALL || GetPedState() == PED_GETUP || GetPedState() == PED_DIVE_AWAY ||
		bIsStanding == false && !DyingOrDead() || bFallenDown && !DyingOrDead() ||
		GetPedState() == PED_FIGHT && GetFight(this)->GetFightMove().LosesBalance())
		return true;
	return false;
}

// m_nFootprintKind == 1: footprints of blood; each step takes 20 of the 300 frames of m_bloodyFootprintCountOrDeathTime
void
CPed::PlayFootSteps()
{
	if (GetPedState() == PED_OPEN_DOOR || GetPedState() == PED_ENTER_CAR || GetPedState() == PED_EXIT_CAR ||
		GetPedState() == PED_GETUP || GetPedState() == PED_FALL || GetPedState() == PED_DIVE_AWAY)
		return;

	CAnimBlendAssociation *walkRunAssoc = NULL;
	bool footPosRok = false, footPosLok = false;
	//! GUESS: name ours, nothing sets it; the code behind it is not in the binary, but it kept the two flags above from
	//! being constants
	bool bothFeet = false;
	CAnimBlendAssociation *assoc = RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject);
	float walkRunAssocBlend = 0.0f, idleAssocBlend = 0.0f;
	bool isSkater = m_pedStats == CPedStats::ms_apPedStats[PEDSTAT_SKATER];
	CVector footPosR(0.0f, 0.0f, 0.0f), footPosL(0.0f, 0.0f, 0.0f);

	if (m_nFootprintKind && m_bloodyFootprintCountOrDeathTime && m_bloodyFootprintCountOrDeathTime < 300) {
		if (--m_bloodyFootprintCountOrDeathTime == 0)
			m_nFootprintKind = 0;
	}

	if (!bIsStanding)
		return;
	if (GetMoveState() == PEDMOVE_SPRINT) {
		for (; assoc; assoc = assoc->next) {
			if (((uint8 *)&assoc->flags)[1] & (ASSOC_WALK >> 8)) { // the original reads only this byte of the flags
				walkRunAssoc = assoc;
				walkRunAssocBlend += assoc->blendAmount;
			} else if ((assoc->flags & ASSOC_NOWALK) == 0)
				idleAssocBlend += assoc->blendAmount;
		}
	} else {
		for (; assoc; assoc = assoc->next) {
			if (assoc->GetAnimId() == ANIM_STD_WALK || assoc->GetAnimId() == ANIM_STD_WALK_BACK ||
				assoc->GetAnimId() == ANIM_STD_RUN || assoc->GetAnimId() == ANIM_STD_RUNFAST)
				walkRunAssoc = assoc;
			walkRunAssocBlend += assoc->blendAmount;
		}
	}
	if (bothFeet) {
		if (!footPosLok) {
			GetBonePosition(footPosL, PED_FOOTL);
			footPosLok = true;
		}
		if (!footPosRok) {
			GetBonePosition(footPosR, PED_FOOTR);
			footPosRok = true;
		}
	}
	float speed = m_vecMoveSpeed.Magnitude();
	if (walkRunAssoc) {
		// these two set only what nobody reads: the comparisons are gone, the loads for them are still in the binary
		if (walkRunAssoc->currentTime > 0.0f) {
			idleAssocBlend = 0.0f;
			if (bothFeet)
				walkRunAssoc->SetCurrentTime(0.0f);
		}
		float currentTime = walkRunAssoc->currentTime;
		if (walkRunAssoc->hierarchy)
			idleAssocBlend = 1.0f;
		float stepStart = 1.0f / 15.0f;
		float stepEnd = walkRunAssoc->hierarchy->totalLength / 2.0f + stepStart;
		if (isSkater) {
			float moveStart;
			if (walkRunAssoc->animId == ANIM_STD_WALK) {
				moveStart = 0.0f;
				stepEnd = 8.0f / 15.0f;
			} else {
				moveStart = 0.0f;
				stepEnd = 5.0f / 15.0f;
			}
			float soundVolume;
			switch (CSurfaceTable::GetAdhesionGroup(m_nSurfaceTouched)) {
			case ADHESIVE_LOOSE:
				if (CGeneral::GetRandomNumber() % 128 == 0)
					SetFall(0, ANIM_STD_HIGHIMPACT_BACK, false);
				else
					m_vecAnimMoveDelta *= 0.5f;
				soundVolume = 0.5f;
				break;
			case ADHESIVE_SAND:
				if (CGeneral::GetRandomNumber() % 64 == 0)
					SetFall(0, ANIM_STD_HIGHIMPACT_BACK, false);
				else
					m_vecAnimMoveDelta *= 0.2f;
				soundVolume = 0.2f;
				break;
			case ADHESIVE_WET:
				m_vecAnimMoveDelta *= 0.3f;
				soundVolume = 0.2f;
				break;
			case ADHESIVE_RUBBER:
			case ADHESIVE_HARD:
			case ADHESIVE_ROAD:
			default: soundVolume = 1.0f; break;
			}
			if (soundVolume > 0.2f && walkRunAssoc->currentTime > moveStart &&
				walkRunAssoc->currentTime - walkRunAssoc->timeStep <= moveStart)
				DMAudio.PlayOneShot(
					m_audioEntityId, SOUND_SKATING, ((walkRunAssoc->animId << 8) | (uint8)(127.0f * soundVolume)));
			else if (soundVolume > 0.2f && walkRunAssoc->currentTime > stepEnd &&
				walkRunAssoc->currentTime - walkRunAssoc->timeStep <= stepEnd)
				DMAudio.PlayOneShot(
					m_audioEntityId, SOUND_SKATING, ((walkRunAssoc->animId << 8) | (uint8)(127.0f * soundVolume)));
		} else if (currentTime >= stepStart && currentTime - walkRunAssoc->timeStep < stepStart) {
			if (speed > 0.03f)
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_STEP_START, 1.0f);
			CVector adjustedFootPos;
			if (!footPosLok) {
				GetBonePosition(footPosL, PED_FOOTL);
				footPosLok = true;
				adjustedFootPos = footPosL;
			} else
				adjustedFootPos = footPosL;
			CVector forward = GetForward();
			CVector right = GetRight();
			adjustedFootPos.z -= 0.1f;
			adjustedFootPos += 0.2f * forward;
			if (m_nFootprintKind) {
				if (m_nFootprintKind == 1)
					CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpFootPrintTex, &adjustedFootPos, forward.x * 0.16f,
						forward.y * 0.16f, right.x * 0.16f, right.y * 0.16f, 255, 100, 0, 0, 4.0f, 3000, 1.0f);
				if (m_bloodyFootprintCountOrDeathTime > 20)
					m_bloodyFootprintCountOrDeathTime -= 20;
				else {
					m_bloodyFootprintCountOrDeathTime = 0;
					m_nFootprintKind = 0;
				}
			}
			if (m_nSurfaceTouched == SURFACE_SAND || m_nSurfaceTouched == SURFACE_SAND_BEACH)
				CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpShadowPedTex, &adjustedFootPos, forward.x * -0.26f,
					forward.y * -0.26f, right.x * 0.1f, right.y * 0.1f, 50, 250, 250, 50, 4.0f, 5000, 1.0f);
			if (CWeather::Rain > 0.1f && !CCullZones::CamNoRain() && !CCullZones::PlayerNoRain())
				;
			else if (IsPlayer())
				particleProduceFootDust(this, adjustedFootPos, 0.0f, 4);
		} else if (currentTime >= stepEnd && currentTime - walkRunAssoc->timeStep < stepEnd) {
			if (speed > 0.03f)
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_STEP_END, 1.0f);
			CVector adjustedFootPos;
			if (!footPosRok) {
				GetBonePosition(footPosR, PED_FOOTR);
				footPosRok = true;
				adjustedFootPos = footPosR;
			} else
				adjustedFootPos = footPosR;
			CVector forward = GetForward();
			CVector right = GetRight();
			adjustedFootPos.z -= 0.1f;
			adjustedFootPos += 0.2f * forward;
			if (m_nFootprintKind) {
				if (m_nFootprintKind == 1)
					CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpFootPrintTex, &adjustedFootPos, forward.x * 0.12f,
						forward.y * 0.12f, right.x * 0.12f, right.y * 0.12f, 255, 100, 0, 0, 4.0f, 3000, 1.0f);
				if (m_bloodyFootprintCountOrDeathTime > 20)
					m_bloodyFootprintCountOrDeathTime -= 20;
				else {
					m_bloodyFootprintCountOrDeathTime = 0;
					m_nFootprintKind = 0;
				}
			}
			if (!isSkater) {
				if (m_nSurfaceTouched == SURFACE_SAND || m_nSurfaceTouched == SURFACE_SAND_BEACH)
					CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpShadowPedTex, &adjustedFootPos, forward.x * -0.26f,
						forward.y * -0.26f, right.x * 0.14f, right.y * 0.14f, 50, 250, 250, 50, 4.0f, 5000, 1.0f);
			}
			if (CWeather::Rain > 0.1f && !CCullZones::CamNoRain() && !CCullZones::PlayerNoRain())
				particleProduceFootSplash(this, adjustedFootPos, 0.15f, 4);
			else if (IsPlayer())
				particleProduceFootDust(this, adjustedFootPos, 0.0f, 4);
		}
	}
	m_fFootStepAnimTime = walkRunAssoc ? walkRunAssoc->currentTime : 10.0f;
	if (IsPlayer() && !walkRunAssoc && bIsLanding) {
		CVector adjustedFootPos;
		if (!footPosLok) {
			GetBonePosition(footPosL, PED_FOOTL);
			footPosLok = true;
			adjustedFootPos = footPosL;
		} else
			adjustedFootPos = footPosL;
		CVector forward = GetForward();
		CVector right = GetRight();
		adjustedFootPos.z -= 0.1f;
		adjustedFootPos += 0.2f * forward;
		if (m_nFootprintKind) {
			if (m_nFootprintKind == 1)
				CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpFootPrintTex, &adjustedFootPos, forward.x * 0.16f,
					forward.y * 0.16f, right.x * 0.16f, right.y * 0.16f, 255, 100, 0, 0, 4.0f, 3000, 1.0f);
			if (m_bloodyFootprintCountOrDeathTime > 20)
				m_bloodyFootprintCountOrDeathTime -= 20;
			else {
				m_bloodyFootprintCountOrDeathTime = 0;
				m_nFootprintKind = 0;
			}
		}
		if (!isSkater) {
			if (m_nSurfaceTouched == SURFACE_SAND || m_nSurfaceTouched == SURFACE_SAND_BEACH)
				CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpShadowPedTex, &adjustedFootPos, forward.x * -0.26f,
					forward.y * -0.26f, right.x * 0.14f, right.y * 0.14f, 5, 250, 250, 50, 4.0f, 5000, 1.0f);
		}
		if (!footPosRok) {
			GetBonePosition(footPosR, PED_FOOTR);
			footPosRok = true;
			adjustedFootPos = footPosR;
		} else
			adjustedFootPos = footPosR;
		forward = GetForward();
		right = GetRight();
		adjustedFootPos.z -= 0.1f;
		adjustedFootPos += 0.2f * forward;
		if (m_nFootprintKind) {
			if (m_nFootprintKind == 1)
				CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpFootPrintTex, &adjustedFootPos, forward.x * 0.12f,
					forward.y * 0.12f, right.x * 0.12f, right.y * 0.12f, 255, 100, 0, 0, 4.0f, 3000, 1.0f);
			if (m_bloodyFootprintCountOrDeathTime > 20)
				m_bloodyFootprintCountOrDeathTime -= 20;
			else {
				m_bloodyFootprintCountOrDeathTime = 0;
				m_nFootprintKind = 0;
			}
		}
		if (!isSkater) {
			if (m_nSurfaceTouched == SURFACE_SAND || m_nSurfaceTouched == SURFACE_SAND_BEACH)
				CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpShadowPedTex, &adjustedFootPos, forward.x * -0.26f,
					forward.y * -0.26f, right.x * 0.14f, right.y * 0.14f, 5, 250, 250, 50, 4.0f, 5000, 1.0f);
		}
	}
	if (m_nSurfaceTouched == SURFACE_WATER) {
		RslRGBA rubberSmokeColor = { 255, 255, 255, 196 };
		const CVector &velocity = GetMoveSpeed();
		float pedSpeed = velocity.MagnitudeSqr2D();
		if (pedSpeed > sq(0.03f) && !(CTimer::GetFrameCounter() & 1) && pedSpeed > sq(0.13f)) {
			float particleSize = 2.0f * Sqrt(pedSpeed);
			if (particleSize < 0.25f)
				particleSize = 0.25f;
			if (particleSize > 0.75f)
				particleSize = 0.75f;
			CVector particlePos = GetPosition() + GetForward() * 0.3f;
			particlePos.z -= 1.2f;
			CVector particleDir = velocity * -0.75f;
			particleDir.z = CGeneral::GetRandomNumberInRange(0.01f, 0.03f);
			CParticle::AddParticle(PARTICLE_CAR_SPLASH, particlePos, particleDir, NULL, 0.5f * particleSize,
				CRGBA(0, 0, 0, 0), 0, 0, 0, 0);
			CParticle::AddParticle(
				PARTICLE_RUBBER_SMOKE, particlePos, particleDir, NULL, particleSize, rubberSmokeColor, 0, 0, 0, 0);
		}
		if (Jumping()) {
			CVector particlePos = GetPosition();
			particlePos.z -= 0.1f;
			CVector particleDir(0.0f, 0.0f, 0.075f);
			CParticle::AddParticle(
				PARTICLE_CAR_SPLASH, particlePos, particleDir, NULL, 0.005f, CRGBA(0, 0, 0, 0), 0, 0, 0, 0);
			particleDir.x += CGeneral::GetRandomNumberInRange(-0.05f, 0.05f);
			particleDir.y += CGeneral::GetRandomNumberInRange(-0.05f, 0.05f);
			particleDir.z -= CGeneral::GetRandomNumberInRange(0.025f, 0.05f);
			CParticle::AddParticle(
				PARTICLE_RUBBER_SMOKE, particlePos, particleDir, NULL, 0.5f, rubberSmokeColor, 0, 0, 0, 0);
		}
	}
}

uint8
CPed::GetLocalDirection(float heading, const CVector2D &posOffset)
{
	float direction;
	direction = posOffset.Heading() - heading;
	direction += DEGTORAD(45.0f);
	while (direction < 0.0f)
		direction += TWOPI;
	int32 result = direction / HALFPI;
	while (result >= 4)
		result -= 4;
	return result;
}

uint8
CPed::GetLocalDirection(const CVector2D &posOffset)
{
	return GetLocalDirection(m_fRotationCur, posOffset);
}

void
CPed::SetDirectionToWalkAroundVehicle(CPhysical *vehicle)
{
	if (UsesPathSeek())
		return;
	int32 time;
	if (GetMoveState() == PEDMOVE_WALK || GetMoveState() == PEDMOVE_THROWN)
		time = 2000;
	else
		time = 250;
	GetSeekTarget();
	CPed *pedInObjective = m_pedInObjective;
	SetFollowPath(GetSeekPos(), 0.0f, m_nMoveState, vehicle, pedInObjective, time);
}

void
CPed::SetDirectionToWalkAroundObject(CEntity *obj)
{
	enum { TOP_LEFT, TOP_RIGHT, BOTTOM_RIGHT, BOTTOM_LEFT }; // corners of the object

	if (UsesPathSeek() && !obj->IsBuilding() && !obj->IsEmpireObject()) {
		m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 200.0f;
		return;
	}

	float distLimitForTimer = 8.0f;
	CVector objColMin = CModelInfo::GetColModel(obj->GetModelIndex())->boundingBox.min;
	CVector objColMax = CModelInfo::GetColModel(obj->GetModelIndex())->boundingBox.max;
	CVector objColCenter = (objColMin + objColMax) / 2.0f;
	CVector localPosToHead;
	CMatrix objMat(obj->GetMatrix());
	float dirToSet = obj->GetForward().Heading();
	bool goingToEnterCar = false;
	bool objUpsideDown = false;
	bool goingToEnterCarAndItsVan = false;

	float checkIntervalInDist = (objColMax.y - objColMin.y) * 0.1f;
	float checkIntervalInTime;

	if (GetMoveState() == PEDMOVE_STILL)
		return;
	if (GetMoveState() == PEDMOVE_NONE)
		return;

	if (CharCreatedBy != MISSION_CHAR && obj->GetModelIndex() == gpModelIndices->MI_PHONEBOOTH1) {
		bool isRunning = false;
		if (GetMoveState() == PEDMOVE_RUN || GetMoveState() == PEDMOVE_SPRINT)
			isRunning = true;
		SetFlee(obj, 5000);
		bUsePedNodeSeek = true;
		ClearNextPathNode();
		if (!isRunning)
			SetMoveState(PEDMOVE_WALK);
		return;
	}

	objColMin.x -= 0.35f;
	objColMin.y -= 0.35f;
	objColMax.x += 0.35f;
	objColMax.y += 0.35f;

	if (checkIntervalInDist < 0.5f)
		checkIntervalInDist = 0.5f;
	if (checkIntervalInDist > (objColMax.z - objColMin.z) / 2.0f)
		checkIntervalInDist = (objColMax.z - objColMin.z) / 2.0f;
	if (checkIntervalInDist > (objColMax.x - objColMin.x) / 2.0f)
		checkIntervalInDist = (objColMax.x - objColMin.x) / 2.0f;

	if (objMat.GetUp().z < 0.0f)
		objUpsideDown = true;

	if (obj->GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS ||
		obj->GetModelIndex() == gpModelIndices->MI_SINGLESTREETLIGHTS1 ||
		obj->GetModelIndex() == gpModelIndices->MI_SINGLESTREETLIGHTS2) {
		checkIntervalInDist = 0.4f;
		if (objMat.GetUp().z > 0.57f) {
			objColCenter.x = objColMax.x - 0.25f;
			objColCenter = obj->GetMatrix() * objColCenter;
			distLimitForTimer = 0.75f;
		} else {
			// the pole lies on the ground
			objColMin.x = 1.2f * Min(objColMin.x, objColMin.y);
			objColMax.x = 1.2f * Max(objColMax.x, objColMax.y);
			objColMin.y = 1.2f * objColMin.z;
			objColMax.y = 1.2f * objColMax.z;
			dirToSet = Atan2(-objMat.GetUp().x, objMat.GetUp().y);
			objMat.SetUnity();
			objMat.RotateZ(dirToSet);
			objMat.Translate(obj->GetPosition());
			objColCenter = obj->GetPosition();
		}
		objUpsideDown = false;
	} else {
		objColCenter = obj->GetMatrix() * objColCenter;
	}

	float oldRotDest = m_fRotationDest;
	objColCenter = objColCenter - GetPosition();
	float angleToFaceObjCenter = objColCenter.Heading();
	float angleDiffBtwObjCenterAndForward = CGeneral::LimitRadianAngle(dirToSet - angleToFaceObjCenter);
	float objTopRightHeading = Atan2(objColMax.x - objColMin.x, objColMax.y - objColMin.y);

	if (IsPlayer()) {
		if (FindPlayerPed()->m_fMoveSpeed > 0.0f)
			checkIntervalInTime = 2.0f / FindPlayerPed()->m_fMoveSpeed;
		else
			checkIntervalInTime = 0.0f;
	} else {
		switch (GetMoveState()) {
		case PEDMOVE_RUN: checkIntervalInTime = 0.5f; break;
		case PEDMOVE_SPRINT: checkIntervalInTime = 0.5f; break;
		case PEDMOVE_WALK: checkIntervalInTime = 2.0f; break;
		case PEDMOVE_THROWN: checkIntervalInTime = 2.0f; break;
		default: checkIntervalInTime = 0.0f; break;
		}
	}

	if (GetSeekTarget() == obj && obj->IsVehicle()) {
		if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER || GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER ||
			GetObjective() == OBJECTIVE_SOLICIT_VEHICLE) {
			goingToEnterCar = true;
			if (IsPlayer())
				checkIntervalInTime = 0.0f;
			if (((CVehicle *)obj)->bIsVan)
				goingToEnterCarAndItsVan = true;
		}
	}

	uint8 entityAt[4]; // 0 nothing, 1 building, 2 vehicle, 3 object
	for (uint16 i = 0; i < 4; i++)
		entityAt[i] = 0;

	if (CTimer::GetTimeInMilliseconds() > m_collidingThingTimer || m_collidingEntityWhileFleeing != obj) {
		CVector posToCheck;
		CVector corners[4];
		bool collidingThingChanged = true;
		CEntity *obstacle;

		if (obj->IsVehicle() && !objUpsideDown) {
			posToCheck.x = objColMin.x + 0.7f * checkIntervalInDist;
			posToCheck.y = objColMax.y - 0.7f * checkIntervalInDist;
			posToCheck.z = 0.0f;
			posToCheck = objMat * posToCheck;
			posToCheck.z += 0.6f;
			corners[TOP_LEFT] = posToCheck;
			obstacle = CWorld::TestSphereAgainstWorld(
				posToCheck, checkIntervalInDist, obj, true, true, false, true, false, false);
			if (obstacle) {
				if (obstacle->IsBuilding())
					entityAt[TOP_LEFT] = 1;
				else if (obstacle->IsVehicle())
					entityAt[TOP_LEFT] = 2;
				else
					entityAt[TOP_LEFT] = 3;
			}

			posToCheck.x = objColMax.x - 0.7f * checkIntervalInDist;
			posToCheck.y = objColMax.y - 0.7f * checkIntervalInDist;
			posToCheck.z = 0.0f;
			posToCheck = objMat * posToCheck;
			posToCheck.z += 0.6f;
			corners[TOP_RIGHT] = posToCheck;
			obstacle = CWorld::TestSphereAgainstWorld(
				posToCheck, checkIntervalInDist, obj, true, true, false, true, false, false);
			if (obstacle) {
				if (obstacle->IsBuilding())
					entityAt[TOP_RIGHT] = 1;
				else if (obstacle->IsVehicle())
					entityAt[TOP_RIGHT] = 2;
				else
					entityAt[TOP_RIGHT] = 3;
			}

			posToCheck.x = objColMax.x - 0.7f * checkIntervalInDist;
			posToCheck.y = objColMin.y + 0.7f * checkIntervalInDist;
			posToCheck.z = 0.0f;
			posToCheck = objMat * posToCheck;
			posToCheck.z += 0.6f;
			corners[BOTTOM_RIGHT] = posToCheck;
			obstacle = CWorld::TestSphereAgainstWorld(
				posToCheck, checkIntervalInDist, obj, true, true, false, true, false, false);
			if (obstacle) {
				if (obstacle->IsBuilding())
					entityAt[BOTTOM_RIGHT] = 1;
				else if (obstacle->IsVehicle())
					entityAt[BOTTOM_RIGHT] = 2;
				else
					entityAt[BOTTOM_RIGHT] = 3;
			}

			posToCheck.x = objColMin.x + 0.7f * checkIntervalInDist;
			posToCheck.y = objColMin.y + 0.7f * checkIntervalInDist;
			posToCheck.z = 0.0f;
			posToCheck = objMat * posToCheck;
			posToCheck.z += 0.6f;
			corners[BOTTOM_LEFT] = posToCheck;
			obstacle = CWorld::TestSphereAgainstWorld(
				posToCheck, checkIntervalInDist, obj, true, true, false, true, false, false);
			if (obstacle) {
				if (obstacle->IsBuilding())
					entityAt[BOTTOM_LEFT] = 1;
				else if (obstacle->IsVehicle())
					entityAt[BOTTOM_LEFT] = 2;
				else
					entityAt[BOTTOM_LEFT] = 3;
			}

			CColPoint foundCol;
			CEntity *foundEnt;
			if (!entityAt[TOP_LEFT] && !entityAt[TOP_RIGHT]) {
				corners[TOP_LEFT].x = objColMin.x - 0.3f;
				corners[TOP_LEFT].y = objColMax.y + 0.3f;
				corners[TOP_LEFT].z = 0.0f;
				corners[TOP_LEFT] = objMat * corners[TOP_LEFT];
				corners[TOP_RIGHT].x = objColMax.x + 0.3f;
				corners[TOP_RIGHT].y = objColMax.y + 0.3f;
				corners[TOP_RIGHT].z = 0.0f;
				corners[TOP_RIGHT] = objMat * corners[TOP_RIGHT];
				if (CWorld::ProcessLineOfSight(corners[TOP_LEFT], corners[TOP_RIGHT], foundCol, foundEnt, true, true,
						false, true, false, false, false, false, false)) {
					if (foundEnt->IsVehicle())
						entityAt[TOP_RIGHT] = entityAt[TOP_LEFT] = 2;
					else if (foundEnt->IsBuilding())
						entityAt[TOP_RIGHT] = entityAt[TOP_LEFT] = 1;
					else if (foundEnt->IsObject())
						entityAt[TOP_RIGHT] = entityAt[TOP_LEFT] = 3;
				}
			}
			if (!entityAt[BOTTOM_RIGHT] && !entityAt[BOTTOM_LEFT]) {
				corners[BOTTOM_RIGHT].x = objColMax.x + 0.3f;
				corners[BOTTOM_RIGHT].y = objColMin.y - 0.3f;
				corners[BOTTOM_RIGHT].z = 0.0f;
				corners[BOTTOM_RIGHT] = objMat * corners[BOTTOM_RIGHT];
				corners[BOTTOM_LEFT].x = objColMin.x - 0.3f;
				corners[BOTTOM_LEFT].y = objColMin.y - 0.3f;
				corners[BOTTOM_LEFT].z = 0.0f;
				corners[BOTTOM_LEFT] = objMat * corners[BOTTOM_LEFT];
				if (CWorld::ProcessLineOfSight(corners[BOTTOM_RIGHT], corners[BOTTOM_LEFT], foundCol, foundEnt, true,
						true, false, true, false, false, false, false, false)) {
					if (foundEnt->IsVehicle())
						entityAt[BOTTOM_LEFT] = entityAt[BOTTOM_RIGHT] = 2;
					else if (foundEnt->IsBuilding())
						entityAt[BOTTOM_LEFT] = entityAt[BOTTOM_RIGHT] = 1;
					else if (foundEnt->IsObject())
						entityAt[BOTTOM_LEFT] = entityAt[BOTTOM_RIGHT] = 3;
				}
			}
		} else {
			collidingThingChanged = false;
		}

		if (entityAt[TOP_LEFT] && entityAt[TOP_RIGHT] && entityAt[BOTTOM_RIGHT] && entityAt[BOTTOM_LEFT]) {
			for (uint16 i = 0; i < 4; i++)
				entityAt[i] = 0;
			collidingThingChanged = false;
		}

		if (!collidingThingChanged) {
			m_walkAroundType = WALKAROUND_ANY;
		} else if (AbsRef(angleDiffBtwObjCenterAndForward) < objTopRightHeading) {
			// behind the object
			if (goingToEnterCar && (GetVehDoor() == CAR_DOOR_LF || GetVehDoor() == CAR_DOOR_LR) ||
				CGeneral::LimitRadianAngle(m_fRotationDest - angleToFaceObjCenter) > 0.0f) {
				if (entityAt[BOTTOM_LEFT] == 1 ||
					entityAt[BOTTOM_LEFT] && !entityAt[TOP_RIGHT] && !entityAt[BOTTOM_RIGHT])
					m_walkAroundType = WALKAROUND_BOTTOM_LEFT;
				else
					m_walkAroundType = WALKAROUND_ANY;
			} else {
				if (entityAt[BOTTOM_RIGHT] == 1 ||
					entityAt[BOTTOM_RIGHT] && !entityAt[TOP_LEFT] && !entityAt[BOTTOM_LEFT])
					m_walkAroundType = WALKAROUND_BOTTOM_RIGHT;
				else
					m_walkAroundType = WALKAROUND_ANY;
			}
		} else if (AbsRef(angleDiffBtwObjCenterAndForward) > PI - objTopRightHeading) {
			// in front of it
			if (goingToEnterCar && (GetVehDoor() == CAR_DOOR_LF || GetVehDoor() == CAR_DOOR_LR) ||
				CGeneral::LimitRadianAngle(m_fRotationDest - angleToFaceObjCenter) < 0.0f) {
				if (entityAt[TOP_LEFT] == 1 || entityAt[TOP_LEFT] && !entityAt[TOP_RIGHT] && !entityAt[BOTTOM_RIGHT])
					m_walkAroundType = WALKAROUND_TOP_LEFT;
				else
					m_walkAroundType = WALKAROUND_ANY;
			} else {
				if (entityAt[TOP_RIGHT] == 1 || entityAt[TOP_RIGHT] && !entityAt[TOP_LEFT] && !entityAt[BOTTOM_LEFT])
					m_walkAroundType = WALKAROUND_TOP_RIGHT;
				else
					m_walkAroundType = WALKAROUND_ANY;
			}
		} else if (angleDiffBtwObjCenterAndForward > 0.0f && !objUpsideDown ||
			angleDiffBtwObjCenterAndForward >= 0.0f && objUpsideDown) {
			// on the left side
			if (goingToEnterCar && (GetVehDoor() == CAR_DOOR_LF || GetVehDoor() == CAR_DOOR_LR)) {
				m_walkAroundType = WALKAROUND_ANY;
			} else if (CGeneral::LimitRadianAngle(m_fRotationDest - angleToFaceObjCenter) > 0.0f) {
				if (entityAt[TOP_LEFT] == 1 || entityAt[TOP_LEFT] && !entityAt[BOTTOM_RIGHT] && !entityAt[BOTTOM_LEFT])
					m_walkAroundType = WALKAROUND_TOP_LEFT;
				else if (entityAt[TOP_RIGHT] == 1 ||
					entityAt[TOP_RIGHT] && !entityAt[BOTTOM_RIGHT] && !entityAt[BOTTOM_LEFT])
					m_walkAroundType = WALKAROUND_TOP_LEFT;
				else
					m_walkAroundType = WALKAROUND_ANY;
			} else {
				if (entityAt[BOTTOM_LEFT] == 1 || entityAt[BOTTOM_LEFT] && !entityAt[TOP_LEFT] && !entityAt[TOP_RIGHT])
					m_walkAroundType = WALKAROUND_BOTTOM_LEFT;
				else if (entityAt[BOTTOM_RIGHT] == 1 ||
					entityAt[BOTTOM_RIGHT] && !entityAt[TOP_LEFT] && !entityAt[TOP_RIGHT])
					m_walkAroundType = WALKAROUND_BOTTOM_LEFT;
				else
					m_walkAroundType = WALKAROUND_ANY;
			}
		} else {
			// on the right side
			if (goingToEnterCar && (GetVehDoor() == CAR_DOOR_RF || GetVehDoor() == CAR_DOOR_RR)) {
				m_walkAroundType = WALKAROUND_ANY;
			} else if (CGeneral::LimitRadianAngle(m_fRotationDest - angleToFaceObjCenter) < 0.0f) {
				if (entityAt[TOP_RIGHT] == 1 ||
					entityAt[TOP_RIGHT] && !entityAt[BOTTOM_RIGHT] && !entityAt[BOTTOM_LEFT])
					m_walkAroundType = WALKAROUND_TOP_RIGHT;
				else if (entityAt[TOP_LEFT] == 1 ||
					entityAt[TOP_LEFT] && !entityAt[BOTTOM_RIGHT] && !entityAt[BOTTOM_LEFT])
					m_walkAroundType = WALKAROUND_TOP_RIGHT;
				else
					m_walkAroundType = WALKAROUND_ANY;
			} else {
				if (entityAt[BOTTOM_RIGHT] == 1 ||
					entityAt[BOTTOM_RIGHT] && !entityAt[TOP_LEFT] && !entityAt[TOP_RIGHT])
					m_walkAroundType = WALKAROUND_BOTTOM_RIGHT;
				else if (entityAt[BOTTOM_LEFT] == 1 ||
					entityAt[BOTTOM_LEFT] && !entityAt[TOP_LEFT] && !entityAt[TOP_RIGHT])
					m_walkAroundType = WALKAROUND_BOTTOM_RIGHT;
				else
					m_walkAroundType = WALKAROUND_ANY;
			}
		}

		m_collidingEntityWhileFleeing = obj;
		m_collidingEntityWhileFleeing->RegisterReference((CEntity **)&m_collidingEntityWhileFleeing);
		m_collidingThingTimer = CTimer::GetTimeInMilliseconds() + 512 + (CGeneral::GetRandomNumber() & 0xFF);
	}

	if (AbsRef(angleDiffBtwObjCenterAndForward) < objTopRightHeading) {
		if (goingToEnterCar) {
			if (goingToEnterCarAndItsVan && (GetVehDoor() == CAR_DOOR_LR || GetVehDoor() == CAR_DOOR_RR))
				return;

			if (GetVehDoor() == CAR_DOOR_LF || GetVehDoor() == CAR_DOOR_LR ||
				entityAt[BOTTOM_RIGHT] && !entityAt[BOTTOM_LEFT]) {
				m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + HALFPI);
				localPosToHead.x = objColMin.x;
				localPosToHead.y = objColMin.y;
				localPosToHead.z = 0.0f;
			} else {
				m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet - HALFPI);
				localPosToHead.x = objColMax.x;
				localPosToHead.y = objColMin.y;
				localPosToHead.z = 0.0f;
			}
		} else if (m_walkAroundType == WALKAROUND_BOTTOM_RIGHT || m_walkAroundType == WALKAROUND_TOP_RIGHT ||
			m_walkAroundType == WALKAROUND_ANY &&
				CGeneral::LimitRadianAngle(m_fRotationDest - angleToFaceObjCenter) > 0.0f) {
			m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + HALFPI);
			localPosToHead.x = objColMin.x;
			localPosToHead.y = objColMin.y;
			localPosToHead.z = 0.0f;
		} else {
			m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet - HALFPI);
			localPosToHead.x = objColMax.x;
			localPosToHead.y = objColMin.y;
			localPosToHead.z = 0.0f;
		}
	} else if (AbsRef(angleDiffBtwObjCenterAndForward) > PI - objTopRightHeading) {
		if (goingToEnterCar &&
			!(goingToEnterCarAndItsVan && (GetVehDoor() == CAR_DOOR_LR || GetVehDoor() == CAR_DOOR_RR))) {
			if (GetVehDoor() == CAR_DOOR_LF || GetVehDoor() == CAR_DOOR_LR ||
				entityAt[TOP_RIGHT] && !entityAt[TOP_LEFT]) {
				m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + HALFPI);
				localPosToHead.x = objColMin.x;
				localPosToHead.y = objColMax.y;
				localPosToHead.z = 0.0f;
			} else {
				m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet - HALFPI);
				localPosToHead.x = objColMax.x;
				localPosToHead.y = objColMax.y;
				localPosToHead.z = 0.0f;
			}
		} else if (m_walkAroundType == WALKAROUND_BOTTOM_LEFT || m_walkAroundType == WALKAROUND_TOP_LEFT ||
			m_walkAroundType == WALKAROUND_ANY &&
				CGeneral::LimitRadianAngle(m_fRotationDest - angleToFaceObjCenter) > 0.0f) {
			m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet - HALFPI);
			localPosToHead.x = objColMax.x;
			localPosToHead.y = objColMax.y;
			localPosToHead.z = 0.0f;
		} else {
			m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + HALFPI);
			localPosToHead.x = objColMin.x;
			localPosToHead.y = objColMax.y;
			localPosToHead.z = 0.0f;
		}
	} else if (angleDiffBtwObjCenterAndForward > 0.0f) {
		if (goingToEnterCar && goingToEnterCarAndItsVan && (m_vehDoor == CAR_DOOR_LR || m_vehDoor == CAR_DOOR_RR)) {
			m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + PI);
			localPosToHead.x = objColMin.x;
			localPosToHead.y = objColMin.y;
			localPosToHead.z = 0.0f;
		} else {
			if (goingToEnterCar && (m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_LR && !goingToEnterCarAndItsVan))
				return;

			if (m_walkAroundType == WALKAROUND_BOTTOM_RIGHT || m_walkAroundType == WALKAROUND_BOTTOM_LEFT ||
				m_walkAroundType == WALKAROUND_ANY &&
					CGeneral::LimitRadianAngle(m_fRotationDest - angleToFaceObjCenter) > 0.0f) {
				m_fRotationDest = dirToSet;
				localPosToHead.x = objColMin.x;
				localPosToHead.y = objColMax.y;
				localPosToHead.z = 0.0f;
			} else {
				m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + PI);
				localPosToHead.x = objColMin.x;
				localPosToHead.y = objColMin.y;
				localPosToHead.z = 0.0f;
			}
		}
	} else {
		if (goingToEnterCar && goingToEnterCarAndItsVan && (m_vehDoor == CAR_DOOR_RR || m_vehDoor == CAR_DOOR_LR)) {
			m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + PI);
			localPosToHead.x = objColMax.x;
			localPosToHead.y = objColMin.y;
			localPosToHead.z = 0.0f;
		} else {
			if (goingToEnterCar && (m_vehDoor == CAR_DOOR_RF || m_vehDoor == CAR_DOOR_RR && !goingToEnterCarAndItsVan))
				return;

			if (m_walkAroundType == WALKAROUND_TOP_RIGHT || m_walkAroundType == WALKAROUND_TOP_LEFT ||
				m_walkAroundType == WALKAROUND_ANY &&
					CGeneral::LimitRadianAngle(m_fRotationDest - angleToFaceObjCenter) > 0.0f) {
				m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + PI);
				localPosToHead.x = objColMax.x;
				localPosToHead.y = objColMin.y;
				localPosToHead.z = 0.0f;
			} else {
				m_fRotationDest = dirToSet;
				localPosToHead.x = objColMax.x;
				localPosToHead.y = objColMax.y;
				localPosToHead.z = 0.0f;
			}
		}
	}

	if (objUpsideDown)
		localPosToHead.x = -localPosToHead.x;

	localPosToHead = objMat * localPosToHead;
	m_action.x = localPosToHead.x;
	m_action.y = localPosToHead.y;
	localPosToHead -= GetPosition();
	m_fRotationDest = CGeneral::LimitRadianAngle(localPosToHead.Heading());

	if (m_fRotationDest == m_fRotationCur && bHitSomethingLastFrame) {
		if (m_fRotationDest != oldRotDest)
			m_fRotationDest = oldRotDest;
		else
			m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + PI);
	}

	CVector2D vecToHead;
	vecToHead = CVector2D(localPosToHead);
	float dist = vecToHead.Magnitude();
	if (dist <= 0.5f)
		dist = 0.5f;
	if (dist > distLimitForTimer)
		dist = distLimitForTimer;
	m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 280.0f * dist * checkIntervalInTime;
}

bool
CPed::IsPedInControl()
{
	if (GetPedState() > PED_STATES_NO_AI || bIsInTheAir || bIsLanding || m_fHealth <= 0.0f)
		return false;
	return true;
}

bool
CPed::CanPlayAnim(CAnimBlendAssociation *assoc)
{
	switch (GetPedState()) {
	case PED_NONE:
	case PED_IDLE:
	case PED_LOOK_ENTITY:
	case PED_LOOK_HEADING:
	case PED_WANDER_RANGE:
	case PED_WANDER_PATH:
	case PED_SEEK_POS:
	case PED_SEEK_ENTITY:
	case PED_FLEE_POS:
	case PED_FLEE_ENTITY:
	case PED_PURSUE:
	case PED_FOLLOW_PATH:
	case PED_SEEK_CAR:
	case PED_SEEK_IN_BOAT:
	case PED_SUN_BATHE:
	case PED_FLASH:
	case PED_JOG:
	case PED_ANSWER_MOBILE:
	case PED_DRIVING: return true;
	case PED_ATTACK: return assoc->HasFlag(ASSOC_PARTIAL);
	default: return false;
	}
}

bool
CPed::IsPedShootable()
{
	return GetPedState() <= PED_STATES_NO_ST;
}

bool
CPed::UseGroundColModel()
{
	if (GetPedState() == PED_FALL || GetPedState() == PED_DIVE_AWAY || GetPedState() == PED_DIE ||
		GetPedState() == PED_DEAD)
		return true;
	return false;
}

bool
CPed::CanPedReturnToState()
{
	if (GetPedState() > PED_STATES_NO_AI || GetPedState() == PED_AIM_GUN || GetPedState() == PED_ATTACK ||
		GetPedState() == PED_FIGHT || GetPedState() == PED_STEP_AWAY || GetPedState() == PED_SNIPER_MODE ||
		GetPedState() == PED_LOOK_ENTITY || GetPedState() == PED_UNK_39)
		return false;
	return true;
}

bool
CPed::CanSetPedState()
{
	if (GetPedState() == PED_DIE || GetPedState() == PED_DEAD || GetPedState() == PED_ARRESTED ||
		GetPedState() == PED_ENTER_CAR || GetPedState() == PED_CARJACK || GetPedState() == PED_STEAL_CAR)
		return false;
	return true;
}

bool
CPed::CanStrafeOrMouseControl()
{
	if (GetPedState() == PED_IDLE || GetPedState() == PED_FLEE_ENTITY || GetPedState() == PED_FLEE_POS ||
		GetPedState() == PED_NONE || GetPedState() == PED_AIM_GUN || GetPedState() == PED_ATTACK ||
		GetPedState() == PED_FIGHT || Jumping())
		return true;
	return false;
}

void
CPed::PedGetupCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (ped->GetPedState() == PED_GETUP)
		RslAnimBlendElementGroupSetBlendDeltas((RslElementGroup *)ped->m_rslObject, ASSOC_PARTIAL, -1000.0f);
	ped->bFallenDown = false;
	//! FAKE: twice the same value
	animAssoc->blendDelta =
		(animAssoc->GetAnimId() == ANIM_STD_GET_UP || animAssoc->GetAnimId() == ANIM_STD_GET_UP_LEFT ||
			animAssoc->GetAnimId() == ANIM_STD_GET_UP_RIGHT || animAssoc->GetAnimId() == ANIM_STD_GET_UP_FRONT ||
			animAssoc->GetAnimId() == ANIM_SWIM_JUMP_IDLE)
		? -1000.0f
		: -1000.0f;
	if (ped->GetPedState() == PED_GETUP)
		ped->RestorePreviousState();
	if (ped->GetIsInWater()) {
		ped->SetMoveState(PEDMOVE_WALK);
		ped->SetMoveAnim();
		ped->SetMoveState(PEDMOVE_STILL);
		ped->SetMoveAnim();
	} else if (ped->bFleeWhenStanding && ped->m_threatEx) {
		ped->SetFlee(ped->m_threatEx, 10000);
		ped->Say(SOUND_PED_FLEE_SPRINT);
		ped->bFleeWhenStanding = false;
		ped->m_threatEx = NULL;
	} else if (ped->bGotUpOfMyOwnAccord) {
		ped->SetObjective(OBJECTIVE_NONE);
		ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
		ped->bGotUpOfMyOwnAccord = false;
	} else if (ped->GetPedState() != PED_FIGHT) {
		if (ped->GetPedState() == PED_FLEE_POS || ped->GetPedState() == PED_FLEE_ENTITY)
			ped->SetMoveState(PEDMOVE_RUN);
		else
			ped->SetMoveState(PEDMOVE_STILL);
		ped->SetMoveAnim();
	}
	ped->bGetUpAnimStarted = false;
}

void
CPed::PedLandCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	ped->bIsLanding = false;
	if (ped->Jumping())
		ped->RestorePreviousState();
}

void
CPed::PedSetOutCarCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	bool startedToRun = false;
	ped->bCollidesWithEntities = 1;
	ped->SetUsesCollision(true);
	ped->m_action = CVector2D(0.0f, 0.0f);
	ped->bVehExitWillBeInstant = false;
	if (veh && veh->GetVehicleType() == VEHICLE_TYPE_BOAT)
		ped->ApplyMoveSpeed();
	if (ped->GetObjective() == OBJECTIVE_LEAVE_CAR)
		ped->RestorePreviousObjective();
	else if (ped->GetObjective() == OBJECTIVE_LEAVE_CAR_AND_DIE) {
		ped->m_fHealth = 0.0f;
		ped->SetDie(ANIM_STD_HIT_FLOOR, 4.0f, 0.5f);
	}
	if (ped->GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER || ped->GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER)
		ped->QuitEnteringCar();
	ped->SetInVehicle(false);
	if (veh &&
		(veh->GetVehicleType() == VEHICLE_TYPE_CAR || veh->GetVehicleType() == VEHICLE_TYPE_BIKE ||
			veh->GetVehicleType() == VEHICLE_TYPE_JETSKI)) {
		CWorld::pIgnoreEntity = veh;
		bool collided = CWorld::TestSphereAgainstWorld(ped->GetPosition() - CVector(0.0f, 0.0f, 0.2f), 0.4f, veh, true,
							true, false, false, false, false, false, true) ||
			CWorld::TestSphereAgainstWorld(ped->GetPosition() + CVector(0.0f, 0.0f, 0.2f), 0.4f, veh, true, true, false,
				false, false, false, false, true) ||
			!CWorld::GetIsLineOfSightClear(
				veh->GetPosition(), ped->GetPosition(), true, false, false, true, false, false, false, true);
		CWorld::pIgnoreEntity = NULL;
		if (collided) {
			ped->PositionPedOutOfCollision();
			CWorld::pIgnoreEntity = NULL;
		}
	}
	PedState state = ped->GetPedState();
	ped->SetPedState(PED_UNK_69);
	ped->SetMyVehicle(NULL);
	if (state == PED_EXIT_CAR) {
		if (ped->m_nPedType == PEDTYPE_COP) {
			ped->SetIdle();
			if (((CCopPed *)ped)->m_nCopType == COP_MIAMIVICE && veh && veh->pDriver == ped)
				DMAudio.PlayOneShot(ped->m_audioEntityId, SOUND_PED_MIAMIVICE_EXITING_CAR, 0.0f);
		} else
			ped->RestorePreviousState();
		if (ped->IsPlayer())
			ped->SetIdle();
		else if (ped->bFleeAfterExitingCar && veh && (!ped->IsGangMember() || ped->CharCreatedBy == MISSION_CHAR)) {
			ped->bFleeAfterExitingCar = false;
			ped->SetFlee(veh->GetPosition().To2D(), 12000);
			ped->bUsePedNodeSeek = true;
			ped->ClearNextPathNode();
			if (CGeneral::GetRandomNumber() & 1 || ped->m_pedStats->m_fear > 70) {
				ped->SetMoveState(PEDMOVE_SPRINT);
				ped->Say(SOUND_PED_FLEE_SPRINT);
				startedToRun = true;
			} else {
				ped->SetMoveState(PEDMOVE_RUN);
				ped->Say(SOUND_PED_FLEE_RUN);
				startedToRun = true;
			}
			ped->SetLastPedState(PED_WANDER_PATH);
		} else if (ped->bWanderPathAfterExitingCar) {
			ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
			ped->bWanderPathAfterExitingCar = false;
			if (ped->m_nPedType == PEDTYPE_PROSTITUTE)
				ped->SetObjectiveTimer(30000);
			ped->SetLastPedState(PED_NONE);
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
				bool takeCarBack = false; // name ours
				CPed *driver = veh->pDriver;
				if (driver && driver != ped) {
					if (driver->IsPlayer())
						takeCarBack = CTheScripts::IsPlayerOnAMission() == false;
					else {
						takeCarBack = true;
						if (ped->CharCreatedBy == RANDOM_CHAR) {
							switch (driver->GetObjective()) {
							case OBJECTIVE_KILL_CHAR_ON_FOOT:
							case OBJECTIVE_KILL_CHAR_ANY_MEANS:
							case OBJECTIVE_KILL_CHAR_ON_BOAT:
								if (driver->m_pedInObjective->IsPlayer())
									takeCarBack = false;
								break;
							}
						}
					}
				}
				if (takeCarBack) {
					ped->ClearObjective();
					ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
				} else
					ped->SetFlee(veh->GetPosition().To2D(), 14000);
				ped->bUsePedNodeSeek = true;
				ped->ClearNextPathNode();
				ped->Say(SOUND_PED_FLEE_RUN);
			}
			int waitTime = 1500;
			ped->SetWaitState(WAITSTATE_PLAYANIM_COWER, &waitTime);
			ped->SetMoveState(PEDMOVE_RUN);
			startedToRun = true;
		} else if (ped->GetObjective() == OBJECTIVE_NONE && ped->CharCreatedBy != MISSION_CHAR &&
			ped->GetPedState() == PED_IDLE && !ped->IsPlayer())
			ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
	} else if (ped->GetPedState() == PED_DRIVING)
		ped->SetPedState(PED_IDLE);
	if (ped->GetPedState() == PED_UNK_69)
		ped->SetPedState(PED_IDLE);
	if (ped->IsInVehicleState())
		ped->SetMyVehicle(veh);
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	ped->RestartNonPartialAnims();
	ped->SetVehicleAnim(NULL);
	ped->SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
	if (veh) {
		if (ped->m_nPedType == PEDTYPE_PROSTITUTE && veh->pDriver && veh->pDriver->IsPlayer() &&
			ped->CharCreatedBy == RANDOM_CHAR) {
			CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime = 0;
			CWorld::Players[CWorld::PlayerInFocus].m_nNextSexMoneyUpdateTime = 0;
			if (CWorld::Players[CWorld::PlayerInFocus].m_pHooker)
				CWorld::Players[CWorld::PlayerInFocus].m_pHooker->m_nPedMoney += 100;
			CWorld::Players[CWorld::PlayerInFocus].m_pHooker = NULL;
			CWorld::Players[CWorld::PlayerInFocus].m_nMoney =
				Max(0, CWorld::Players[CWorld::PlayerInFocus].m_nMoney - 100);
		}
		CVehicleDoorInfo info(veh, ped->m_vehDoor);
		veh->m_nGettingOutFlags &= ~info.m_flag;
		if (veh->pDriver == ped) {
			veh->RemoveDriver();
			veh->SetStatus(STATUS_ABANDONED);
			if (veh->m_nDoorLock == CARLOCK_LOCKED_INITIALLY)
				veh->m_nDoorLock = CARLOCK_UNLOCKED;
			if (ped->m_nPedType == PEDTYPE_COP && veh->IsLawEnforcementVehicle())
				veh->ChangeLawEnforcerState(false);
			if (veh->GetVehicleType() == VEHICLE_TYPE_BIKE || veh->GetVehicleType() == VEHICLE_TYPE_BICYCLE) {
				if (Abs(veh->GetMoveSpeed().x) < 0.1f && Abs(veh->GetMoveSpeed().y) < 0.1f)
					((CBike *)veh)->bIsStanding = true;
			}
		} else
			veh->RemovePassenger(ped);
		if (veh->bIsBus && !veh->IsUpsideDown() && !veh->IsOnItsSide()) {
			ped->bTurnsRoundWhenIdle = true;
			if (!ped->bBusJacked)
				ped->SetMoveState(PEDMOVE_WALK);
		}
		CVector pos = ped->GetPosition();
		if (CGarages::IsPointWithinAnyGarage(pos))
			veh->bLightsOn = false;
	}
	if (ped->IsPlayer()) {
		AudioManager.PlayerJustLeftCar();
		ped->m_nStandStillFrames = 4;
	}
	ped->ReplaceWeaponWhenExitingVehicle();
	ped->bOnBoat = false;
	if (ped->bBusJacked) {
		ped->SetFall(1500, ANIM_STD_HIGHIMPACT_BACK, false);
		ped->bBusJacked = false;
	}
	ped->SetStoredMoveState(PEDMOVE_NONE);
	ped->SetMyVehicle(NULL);
	if (!ped->IsPlayer() && ped->CharCreatedBy != MISSION_CHAR && !startedToRun)
		ped->SetMoveState(PEDMOVE_WALK);
	ped->bHeldHostageInCar = false;
}

void
CPed::PedSetDraggedOutCarCB(CAnimBlendAssociation *dragAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	eDoors door = DOOR_FRONT_LEFT; // never changed
	CAnimBlendAssociation *quickJackedAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)ped->m_rslObject, ANIM_STD_QUICKJACKED);
	ped->HoldPosition();
	bool quickJacked = quickJackedAssoc != NULL;
	if (dragAssoc && dragAssoc->animId == ANIM_BIKE_HIT && ped->m_pMyVehicle &&
		ped->m_pMyVehicle->m_vehType != VEHICLE_TYPE_QUAD) {
		int32 flags;
		if (ped->GetVehDoor() == CAR_DOOR_LF || ped->GetVehDoor() == CAR_DOOR_RF) {
			ped->BlendAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_BIKE_FALLOFF, 100.0f);
			flags = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
		} else {
			ped->BlendAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_BIKE_FALLBACK, 100.0f);
			flags = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
		}
		ped->m_pMyVehicle->m_nGettingOutFlags &= ~flags;
		((CBike *)ped->m_pMyVehicle)->KnockOffRider(WEAPONTYPE_UNIDENTIFIED, 0, ped, true);
		return;
	}
	if (ped->GetPedState() != PED_ARRESTED) {
		ped->SetLastPedState(PED_NONE);
		if (dragAssoc)
			dragAssoc->blendDelta = -1000.0f;
	}
	ped->RestartNonPartialAnims();
	ped->SetVehicleAnim(NULL);
	ped->SetSeekTarget(NULL);
	if (ped->m_pMyVehicle) {
		CVehicleDoorInfo info(ped->m_pMyVehicle, ped->GetVehDoor());
		ped->m_pMyVehicle->m_nGettingOutFlags &= ~info.m_flag;
		if (ped->m_pMyVehicle->pDriver == ped) {
			ped->m_pMyVehicle->RemoveDriver();
			if (ped->m_pMyVehicle->m_nDoorLock == CARLOCK_LOCKED_INITIALLY)
				ped->m_pMyVehicle->m_nDoorLock = CARLOCK_UNLOCKED;
			if (ped->m_nPedType == PEDTYPE_COP && ped->m_pMyVehicle->IsLawEnforcementVehicle())
				ped->m_pMyVehicle->ChangeLawEnforcerState(false);
		} else {
			ped->m_pMyVehicle->RemovePassenger(ped);
		}
	}
	if (ped->GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER || ped->GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER)
		ped->QuitEnteringCar();
	ped->SetInVehicle(false);
	if (ped->IsPlayer())
		AudioManager.PlayerJustLeftCar();

	if (ped->GetObjective() == OBJECTIVE_LEAVE_CAR_AND_DIE) {
		dragAssoc->SetDeleteCallback(PedSetDraggedOutCarPositionCB, ped);
		ped->m_fHealth = 0.0f;
		if (ped->bBodyPartJustCameOff && (door == DOOR_FRONT_LEFT || door == DOOR_REAR_LEFT))
			ped->SetDie(ANIM_STD_HIT_FLOOR_FRONT, 1000.0f, 0.5f);
		else
			ped->SetDie(ANIM_STD_HIT_FLOOR, 1000.0f, 0.5f);
		return;
	}
	if (quickJacked) {
		dragAssoc->SetDeleteCallback(PedSetQuickDraggedOutCarPositionCB, ped);
	} else {
		dragAssoc->SetDeleteCallback(PedSetDraggedOutCarPositionCB, ped);
		if (ped->CanSetPedState())
			ped->BlendAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_GET_UP, 1000.0f);
	}
	ped->ReplaceWeaponWhenExitingVehicle();
	ped->SetStoredMoveState(PEDMOVE_NONE);
	ped->bVehExitWillBeInstant = false;
	if (!ped->m_carInObjective)
		ped->SetCarInObjective(ped->m_pMyVehicle);
	ped->SetPedState(PED_UNK_69);
	ped->SetMyVehicle(NULL);
	ped->SetPedState(PED_IDLE);
}

void
CPed::PedSetInCarCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	if (!veh) {
		ped->SetInVehicle(false);
		return;
	}
	ped->HoldPosition();
	ped->bAimsFromVehicle = false;
	ped->bAimsLeft = false;
	ped->bAimsForward = false;
	if (veh->pDriver && veh->pDriver->GetPedState() == PED_DRIVING &&
		veh->pDriver->GetObjective() != OBJECTIVE_LEAVE_CAR &&
		(ped->GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->GetPedState() == PED_CARJACK)) {
		if (ped->IsPlayer() || (ped->CharCreatedBy == MISSION_CHAR && !veh->pDriver->IsPlayer())) {
			CPed *driver = veh->pDriver;
			if (driver->CharCreatedBy != MISSION_CHAR) {
				driver->SetDead();
				veh->pDriver->FlagToDestroyWhenNextProcessed();
				veh->SetDriverPointer(NULL);
			} else {
				PedSetOutCarCB(NULL, driver);
				if (driver->m_pMyVehicle)
					driver->PositionPedOutOfCollision();
				else {
					driver->SetMyVehicle(veh);
					driver->PositionPedOutOfCollision();
					driver->SetMyVehicle(NULL);
				}
				veh->SetDriver(NULL);
			}
		} else {
			ped->QuitEnteringCar();
			ped->SetInVehicle(false);
			ped->SetMyVehicle(NULL);
			return;
		}
	}
	if (ped->bRemoveMeWhenIGotIntoCar) {
		ped->bRemoveMeWhenIGotIntoCar = false;
		ped->bRemoveFromWorld = true;
	}
	if (ped->bCollectBusFare) {
		ped->bCollectBusFare = false;
		CPlayerPed *player = FindPlayerPed();
		if (player)
			player->m_nLastBusFareCollected += 5;
	}
	if (!veh || veh->GetStatus() == STATUS_WRECKED || ped->GetPedState() == PED_DIE || ped->GetPedState() == PED_DEAD)
		return;
	if (ped->m_nPedType == PEDTYPE_PROSTITUTE) {
		if (veh->pDriver) {
			if (veh->pDriver->IsPlayer() && ped->CharCreatedBy == RANDOM_CHAR) {
				CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency = 1000;
				CWorld::Players[CWorld::PlayerInFocus].m_nNextSexMoneyUpdateTime =
					CTimer::GetTimeInMilliseconds() + 1000;
				CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime =
					CTimer::GetTimeInMilliseconds() + 3000;
				CWorld::Players[CWorld::PlayerInFocus].m_pHooker = (CCivilianPed *)ped;
			}
		}
	}
	if (ped->GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->GetPedState() == PED_CARJACK)
		veh->bIsBeingCarJacked = false;
	if (veh->m_nNumGettingIn)
		--veh->m_nNumGettingIn;
	if (ped->IsPlayer() && ((CPlayerPed *)ped)->m_bAdrenalineActive)
		((CPlayerPed *)ped)->ClearAdrenaline();
	if (veh->GetVehicleType() == VEHICLE_TYPE_JETSKI)
		veh->SetDriver(ped);
	if (veh->GetVehicleType() == VEHICLE_TYPE_BOAT) {
		if (ped->IsPlayer()) {
			if (ped->GetIsInWater())
				DMAudio.PlayOneShot(ped->m_audioEntityId, SOUND_CAR_SPLASH, 0.0f);
			CCarCtrl::RegisterVehicleOfInterest(veh);
			if (veh->GetStatus() == STATUS_SIMPLE) {
				veh->SetMoveSpeed(0.0f, 0.0f, -0.00001f);
				veh->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
			}
			veh->SetStatus(STATUS_PLAYER);
			AudioManager.PlayerJustGotInCar();
		}
		veh->SetDriver(ped);
		if (!veh->bEngineOn)
			veh->bEngineOn = true;
		ped->SetPedState(PED_DRIVING);
		ped->SetInVehicle(true);
		ped->StopNonPartialAnims();
		ped->RemoveWeaponWhenEnteringVehicle();
		return;
	}
	if (ped->GetVehicleAnim())
		ped->GetVehicleAnim()->blendDelta = -1000.0f;
	ped->m_nFootprintKind = 0;
	if (veh->m_nAlarmState == 0xFFFF)
		veh->m_nAlarmState = 15000;
	if (ped->IsPlayer()) {
		if (ped->GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER || veh->GetVehicleType() == VEHICLE_TYPE_BIKE ||
			veh->GetVehicleType() == VEHICLE_TYPE_JETSKI) {
			if (veh->GetStatus() == STATUS_SIMPLE) {
				veh->SetMoveSpeed(0.0f, 0.0f, 0.0f);
				veh->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
			}
			veh->SetStatus(STATUS_PLAYER);
		}
		AudioManager.PlayerJustGotInCar();
	} else if (ped->GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		if (veh->GetStatus() == STATUS_SIMPLE) {
			veh->SetMoveSpeed(0.0f, 0.0f, 0.0f);
			veh->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
		}
		veh->SetStatus(STATUS_PHYSICS);
	}
	if (ped->GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		for (int i = 0; i < veh->m_nNumMaxPassengers; ++i) {
			if (veh->GetPassenger(i) && !veh->GetPassenger(i)->bStayInCarOnJack &&
				!veh->GetPassenger(i)->bHeldHostageInCar &&
				(veh->GetPassenger(i)->m_leader != ped || !ped->bIsLeader)) {
				veh->GetPassenger(i)->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
				veh->GetPassenger(i)->m_leaveCarTimer = CTimer::GetTimeInMilliseconds();
			}
		}
	}
	if (ped->GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->GetPedState() == PED_CARJACK) {
		veh->SetDriver(ped);
		if (veh->VehicleCreatedBy == PARKED_VEHICLE) {
			veh->VehicleCreatedBy = RANDOM_VEHICLE;
			++CCarCtrl::NumRandomCars;
			--CCarCtrl::NumParkedCars;
		}
		if (veh->bIsAmbulanceOnDuty) {
			veh->bIsAmbulanceOnDuty = false;
			--CCarCtrl::NumAmbulancesOnDuty;
		}
		if (veh->bIsFireTruckOnDuty) {
			veh->bIsFireTruckOnDuty = false;
			--CCarCtrl::NumFiretrucksOnDuty;
		}
		if (ped->m_nPedType == PEDTYPE_COP && veh->IsLawEnforcementVehicle())
			veh->ChangeLawEnforcerState(true);
		if (!veh->bEngineOn) {
			veh->bEngineOn = true;
			DMAudio.PlayOneShot(veh->m_audioEntityId, SOUND_CAR_ENGINE_START, 1.0f);
		}
		if (ped->GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER && ped->CharCreatedBy == RANDOM_CHAR &&
			ped != FindPlayerPed() && ped->m_nPedType != PEDTYPE_EMERGENCY) {
			CCarCtrl::JoinCarWithRoadSystem(veh);
			CAutoPilot *autoPilot = &veh->AutoPilot;
			autoPilot->m_nCarMission = MISSION_CRUISE;
			autoPilot->m_nTempAction = TEMPACT_NONE;
			autoPilot->m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			autoPilot->m_nCruiseSpeed = 25;
		}
		ped->SetPedState(PED_DRIVING);
		ped->SetInVehicle(true);
		if (ped->GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
			if (ped->m_prevObjective == OBJECTIVE_RUN_TO_AREA || ped->m_prevObjective == OBJECTIVE_SPRINT_TO_AREA ||
				ped->m_prevObjective == OBJECTIVE_GOTO_CHAR_ON_FOOT ||
				ped->m_prevObjective == OBJECTIVE_KILL_CHAR_ON_FOOT)
				ped->m_prevObjective = OBJECTIVE_NONE;
			ped->RestorePreviousObjective();
		}
	} else {
		bool leaveCar = false;
		bool slowDown = false;
		if (ped->GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER && veh->pDriver)
			slowDown = ped->CharCreatedBy == RANDOM_CHAR;
		if (ped->GetPedState() == PED_CARJACK && ped->GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
			if (!veh->GetPassenger(0))
				veh->AddPassenger(ped, 0);
			else
				veh->AddPassenger(ped);
			leaveCar = true;
			slowDown = false;
		} else if (veh->GetVehicleType() == VEHICLE_TYPE_BIKE || veh->GetVehicleType() == VEHICLE_TYPE_QUAD)
			veh->AddPassenger(ped, 0);
		else if (veh->bIsBus)
			veh->AddPassenger(ped);
		else {
			switch (ped->m_vehDoor) {
			case CAR_DOOR_LR: veh->AddPassenger(ped, 1); break;
			case CAR_DOOR_RF: veh->AddPassenger(ped, 0); break;
			case CAR_DOOR_RR: veh->AddPassenger(ped, 2); break;
			default: veh->AddPassenger(ped); break;
			}
		}
		ped->SetPedState(PED_DRIVING);
		ped->SetInVehicle(true);
		if (ped->IsPlayer() && ped->GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER)
			ped->SetPedState(PED_PASSENGER);
		if (ped->m_prevObjective == OBJECTIVE_RUN_TO_AREA || ped->m_prevObjective == OBJECTIVE_SPRINT_TO_AREA ||
			ped->m_prevObjective == OBJECTIVE_GOTO_CHAR_ON_FOOT || ped->m_prevObjective == OBJECTIVE_KILL_CHAR_ON_FOOT)
			ped->m_prevObjective = OBJECTIVE_NONE;
		ped->RestorePreviousObjective();
		if (leaveCar)
			ped->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
		if (slowDown)
			veh->AutoPilot.m_nCruiseSpeed = 17;
	}
	CVehicleDoorInfo info(veh, ped->m_vehDoor);
	veh->m_nGettingInFlags &= ~info.m_flag;
	if (veh->bIsBus && !veh->m_nGettingInFlags)
		((CAutomobile *)veh)->SetBusDoorTimer(1000, 1);
	switch (ped->GetObjective()) {
	case OBJECTIVE_KILL_CHAR_ON_FOOT:
	case OBJECTIVE_KILL_CHAR_ANY_MEANS:
	case OBJECTIVE_LEAVE_CAR:
	case OBJECTIVE_FOLLOW_CAR_IN_CAR:
	case OBJECTIVE_GOTO_AREA_ANY_MEANS:
	case OBJECTIVE_GOTO_AREA_ON_FOOT:
	case OBJECTIVE_RUN_TO_AREA:
	case OBJECTIVE_GOTO_SEAT_ON_FOOT:
	case OBJECTIVE_GOTO_ATM_ON_FOOT:
	case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
	case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
	case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
	case OBJECTIVE_SPRINT_TO_AREA:
	case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT: break;
	default: ped->SetObjective(OBJECTIVE_NONE);
	}
	ped->AddInCarAnims(veh, veh->pDriver == ped);
	if (ped->IsPlayer() && veh->GetVehicleType() == VEHICLE_TYPE_JETSKI)
		ped->RemoveWeaponWhenEnteringVehicle();
	if (veh->bIsBus)
		ped->bRenderPedInCar = false;
	// FIX: RegisterVehicleOfInterest not just registers the vehicle, but also updates register time. So remove the
	// IsThisVehicleInteresting check.
	if (ped->IsPlayer() && !CCarCtrl::IsThisVehicleInteresting(veh) && veh->VehicleCreatedBy != MISSION_VEHICLE) {
		CCarCtrl::RegisterVehicleOfInterest(veh);
		if (!veh->bHasBeenOwnedByPlayer && veh->VehicleCreatedBy != MISSION_VEHICLE)
			CEventList::RegisterEvent(EVENT_STEAL_CAR, EVENT_ENTITY_VEHICLE, veh, ped, 1500);
		veh->bHasBeenOwnedByPlayer = true;
	}
	ped->bChangedSeat = true;
}

bool
CPed::CanBeDeleted()
{
	if (InVehicle())
		return false;
	switch (CharCreatedBy) {
	case RANDOM_CHAR: return true;
	case MISSION_CHAR: return false;
	case 0:
	default: return true;
	}
}

bool
CPed::CanBeDeletedEvenInVehicle()
{
	switch (CharCreatedBy) {
	case RANDOM_CHAR: return true;
	case MISSION_CHAR: return false;
	case 0:
	default: return true;
	}
}

void
CPed::AddWeaponModel(int32 id)
{
	if (id == -1)
		return;
	CBaseModelInfo *modelInfo = CModelInfo::GetModelInfo(id);
	if (m_pWeaponModel)
		RemoveWeaponModel(-1);
	if (!CStreaming::HasModelLoaded(id)) {
		CStreaming::RequestModel(id, STREAMFLAGS_DEPENDENCY, "Weapon");
		CStreaming::LoadAllRequestedModels(false);
	}
	if (modelInfo->m_chunk == nil)
		for (int32 i = 0; i < 100; i++)
			debugstub("WEAPON MODEL %i NOT LOADED!!!", id);
	m_pWeaponModel = (RslElement *)modelInfo->CreateInstance();
	modelInfo->AddRef();
	if (IsPlayer() && id == MI_MINIGUN) {
		modelInfo = CModelInfo::GetModelInfo(MI_MINIGUN2);
		((CPlayerPed *)this)->m_pMinigunTopAtomic = (RslElement *)modelInfo->CreateInstance();
	}
}

void
CPed::RemoveWeaponModel(int32 modelId)
{
	if (m_pWeaponModel) {
		if (modelId == -1 ||
			CVisibilityComponents::GetElementModelInfo(m_pWeaponModel) == CModelInfo::GetModelInfo(modelId)) {
			CVisibilityComponents::GetElementModelInfo(m_pWeaponModel)->RemoveRef();
			RslNode *node = RslElementGetNode(m_pWeaponModel);
			RslElementDestroy(m_pWeaponModel);
			RslNodeDestroy(node);
			m_pWeaponModel = nil;
		}
	}
	if (IsPlayer() && (modelId == -1 || modelId == MI_MINIGUN)) {
		CPlayerPed *player = (CPlayerPed *)this;
		if (player->m_pMinigunTopAtomic) {
			RslNode *node = RslElementGetNode(player->m_pMinigunTopAtomic);
			RslElementDestroy(player->m_pMinigunTopAtomic);
			RslNodeDestroy(node);
			player->m_pMinigunTopAtomic = nil;
		}
	}
}

void
CPed::RequestDelayedWeapon()
{
	if (m_delayedWeapon != WEAPONTYPE_UNIDENTIFIED) {
		int32 modelId1 = CWeaponInfo::GetWeaponInfo(m_delayedWeapon)->m_nModelId;
		int32 modelId2 = CWeaponInfo::GetWeaponInfo(m_delayedWeapon)->m_nModel2Id;
		int32 model1 = modelId1, model2 = modelId2;
		if (modelId1 != -1)
			CStreaming::RequestModel(modelId1, STREAMFLAGS_DEPENDENCY, "Weapon");
		if (modelId2 != -1)
			CStreaming::RequestModel(modelId2, STREAMFLAGS_DEPENDENCY, "Weapon");
		if ((model1 == -1 || CStreaming::HasModelLoaded(model1)) &&
			(model2 == -1 || CStreaming::HasModelLoaded(model2))) {
			GiveWeapon(m_delayedWeapon, m_delayedWeaponAmmo, true);
			m_delayedWeapon = WEAPONTYPE_UNIDENTIFIED;
		}
	}
}

void
CPed::GiveDelayedWeapon(eWeaponType weapon, uint32 ammo)
{
	m_delayedWeapon = weapon;
	m_delayedWeaponAmmo = ammo;
	RequestDelayedWeapon();
}

int32
CPed::GiveWeapon(eWeaponType weaponType, uint32 ammo, bool unused)
{
	int32 slot = GetWeaponSlot(weaponType);
	if (m_weapons[slot].GetWeaponType() == weaponType) {
		m_weapons[slot].SetAmmoTotal(m_weapons[slot].GetAmmoTotal() + ammo);
		if (weaponType < WEAPONTYPE_TOTALWEAPONS && weaponType > WEAPONTYPE_UNARMED &&
			CWeaponInfo::ms_aMaxAmmoForWeapon[weaponType] >= 0)
			m_weapons[slot].SetAmmoTotal(
				Min(m_weapons[slot].GetAmmoTotal(), CWeaponInfo::ms_aMaxAmmoForWeapon[weaponType]));
		else
			m_weapons[slot].SetAmmoTotal(Min(m_weapons[slot].GetAmmoTotal(), 99999));
		if (m_weapons[slot].GetAmmoTotal() >= 10000 && m_weapons[slot].GetAmmoTotal() < 20000)
			m_weapons[slot].SetAmmoTotal(9999);
		m_weapons[slot].Reload();
		if (m_weapons[slot].GetWeaponState() == WEAPONSTATE_OUT_OF_AMMO && m_weapons[slot].GetAmmoTotal() > 0)
			m_weapons[slot].SetWeaponState(WEAPONSTATE_READY);
	} else {
		if (m_weapons[slot].GetWeaponType() != WEAPONTYPE_UNARMED) {
			if (slot == WEAPONSLOT_SHOTGUN || slot == WEAPONSLOT_SUBMACHINEGUN || slot == WEAPONSLOT_RIFLE) {
				ammo += m_weapons[slot].GetAmmoTotal();
				if (ammo >= 10000 && ammo < 20000)
					ammo = 9999;
			}
			RemoveWeaponModel(CWeaponInfo::GetWeaponInfo((eWeaponType)m_weapons[slot].GetWeaponType())->m_nModelId);
			m_weapons[slot].Shutdown();
		}
		if (weaponType != WEAPONTYPE_UNARMED) {
			int32 modelId = CWeaponInfo::GetWeaponInfo(weaponType)->m_nModelId;
			int32 model2Id = CWeaponInfo::GetWeaponInfo(weaponType)->m_nModel2Id;
			if ((modelId >= 0 && !CStreaming::HasModelLoaded(modelId)) ||
				(model2Id >= 0 && !CStreaming::HasModelLoaded(model2Id))) {
				if (modelId >= 0)
					CStreaming::RequestModel(modelId, STREAMFLAGS_DEPENDENCY, "Weapon");
				if (model2Id >= 0)
					CStreaming::RequestModel(model2Id, STREAMFLAGS_DEPENDENCY, "Weapon");
				CStreaming::LoadAllRequestedModels(false);
			}
		}
		m_weapons[slot].Initialise(weaponType, ammo);
		if (slot == m_currentWeapon && !InVehicle())
			AddWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nModelId);
	}
	if (m_weapons[slot].GetWeaponState() != WEAPONSTATE_OUT_OF_AMMO)
		m_weapons[slot].SetWeaponState(WEAPONSTATE_READY);
	return slot;
}

int
CPed::GetWeaponSlot(eWeaponType weaponType)
{
	return CWeaponInfo::GetWeaponInfo(weaponType)->m_nWeaponSlot;
}

void
CPed::SetCurrentWeapon(int32 slot)
{
	if (slot == -1)
		return;
	if (GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED)
		RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nModelId);
	m_currentWeapon = slot;
	CPlayerPed *player = FindPlayerPed();
	if (player && IsPlayer())
		player->m_nSelectedWepSlot = m_currentWeapon;
	if (m_weapons[slot].m_eWeaponType != WEAPONTYPE_UNARMED)
		AddWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nModelId);
}

void
CPed::SetCurrentWeapon(eWeaponType weaponType)
{
	SetCurrentWeapon(GetWeaponSlot(weaponType));
}

void
CPed::GrantAmmo(eWeaponType weaponType, uint32 ammo)
{
	int32 slot = GetWeaponSlot(weaponType);
	if (slot == -1)
		return;
	m_weapons[slot].SetAmmoTotal(m_weapons[slot].GetAmmoTotal() + ammo);
	if (weaponType > WEAPONTYPE_UNARMED && weaponType < WEAPONTYPE_TOTALWEAPONS &&
		CWeaponInfo::ms_aMaxAmmoForWeapon[weaponType] >= 0)
		m_weapons[slot].SetAmmoTotal(
			Min(m_weapons[slot].GetAmmoTotal(), CWeaponInfo::ms_aMaxAmmoForWeapon[weaponType]));
	else
		m_weapons[slot].SetAmmoTotal(Min(m_weapons[slot].GetAmmoTotal(), 99999));
	if (m_weapons[slot].GetWeaponState() == WEAPONSTATE_OUT_OF_AMMO && m_weapons[slot].GetAmmoTotal() > 0)
		m_weapons[slot].SetWeaponState(WEAPONSTATE_READY);
}

void
CPed::SetAmmo(eWeaponType weaponType, uint32 ammo)
{
	int32 slot = GetWeaponSlot(weaponType);
	if (slot == -1)
		return;
	m_weapons[slot].SetAmmoTotal(ammo);
	if (weaponType < WEAPONTYPE_TOTALWEAPONS && weaponType > WEAPONTYPE_UNARMED &&
		CWeaponInfo::ms_aMaxAmmoForWeapon[weaponType] >= 0)
		m_weapons[slot].SetAmmoTotal(
			Min(m_weapons[slot].GetAmmoTotal(), CWeaponInfo::ms_aMaxAmmoForWeapon[weaponType]));
	else
		m_weapons[slot].SetAmmoTotal(Min(m_weapons[slot].GetAmmoTotal(), 99999));
	if (m_weapons[slot].GetWeaponState() == WEAPONSTATE_OUT_OF_AMMO && m_weapons[slot].GetAmmoTotal() > 0)
		m_weapons[slot].SetWeaponState(WEAPONSTATE_READY);
}

void
CPed::ClearWeapons()
{
	RemoveWeaponModel(-1);
	for (int16 i = 0; i < TOTAL_WEAPON_SLOTS; i++)
		m_weapons[i].Shutdown();
	SetCurrentWeapon(WEAPONTYPE_UNARMED);
}

void
CPed::RemoveWeaponWhenEnteringVehicle()
{
	bool canDriveBy = false;
	if (IsPlayer()) {
		if (GetWeaponInSlot(WEAPONSLOT_SUBMACHINEGUN).m_eWeaponType != WEAPONTYPE_UNARMED &&
			GetWeaponInSlot(WEAPONSLOT_SUBMACHINEGUN).m_nAmmoTotal > 0)
			canDriveBy = ((CPlayerPed *)this)->GetPlayerInfoForThisPlayerPed()->m_bDriveByAllowed != 0;
	} else {
		if (GetWeaponInSlot(WEAPONSLOT_SUBMACHINEGUN).m_eWeaponType != WEAPONTYPE_UNARMED)
			canDriveBy = GetWeaponInSlot(WEAPONSLOT_SUBMACHINEGUN).m_nAmmoTotal > 0;
	}
	if (m_storedWeapon == WEAPONTYPE_UNIDENTIFIED)
		m_storedWeapon = GetWeapon()->m_eWeaponType;
	if (canDriveBy && (!CDarkel::FrenzyOnGoing() || CDarkel::WeaponType == WEAPONTYPE_UZI_DRIVEBY))
		SetCurrentWeapon(GetWeaponInSlot(WEAPONSLOT_SUBMACHINEGUN).m_eWeaponType);
	else {
		RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nModelId);
		SetCurrentWeapon(WEAPONTYPE_UNARMED);
	}
}

void
CPed::ReplaceWeaponWhenExitingVehicle()
{
	if (!IsPlayer() || GetWeaponSlot(GetWeapon()->m_eWeaponType) != WEAPONSLOT_SUBMACHINEGUN)
		AddWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nModelId);
	if (m_storedWeapon != WEAPONTYPE_UNIDENTIFIED) {
		SetCurrentWeapon(m_storedWeapon);
		m_storedWeapon = WEAPONTYPE_UNIDENTIFIED;
	}
}

void
CPed::PreRender()
{
	if (bWaitsForCollision || this == FindPlayerPed() && bIsHidden)
		return;
	CShadows::StoreShadowForPed(this, pTimeCycle->m_fShadowDisplacementX[pTimeCycle->m_CurrentStoredValue],
		pTimeCycle->m_fShadowDisplacementY[pTimeCycle->m_CurrentStoredValue],
		pTimeCycle->m_fShadowFrontX[pTimeCycle->m_CurrentStoredValue],
		pTimeCycle->m_fShadowFrontY[pTimeCycle->m_CurrentStoredValue],
		pTimeCycle->m_fShadowSideX[pTimeCycle->m_CurrentStoredValue],
		pTimeCycle->m_fShadowSideY[pTimeCycle->m_CurrentStoredValue]);
	UpdateRslTAnim();
	bool bIsWindModifierTurnedOn = false;
	float fAnyDirectionShift = 1.0f;
	bool bIsPedDrivingBikeOrOpenTopCar = false;
	if (IsPlayer() && CWindModifiers::FindWindModifier(GetPosition(), &fAnyDirectionShift, &fAnyDirectionShift) &&
		!CCullZones::PlayerNoRain())
		bIsWindModifierTurnedOn = true;
	if (GetPedState() == PED_DRIVING && m_pMyVehicle) {
		if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE)
			bIsPedDrivingBikeOrOpenTopCar = true;
	}
	if (bIsWindModifierTurnedOn || bIsPedDrivingBikeOrOpenTopCar) {
		float fWindMult = 0.0f;
		if (bIsPedDrivingBikeOrOpenTopCar) {
			fWindMult = DotProduct(m_pMyVehicle->GetMoveSpeed(), m_pMyVehicle->GetForward());
			if (fWindMult > 0.4f) {
				float volume = (fWindMult - 0.4f) * (1.0f / 0.6f);
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_SHIRT_WIND_FLAP, volume);
			}
		}
		if (bIsWindModifierTurnedOn) {
			float shift = Abs(fAnyDirectionShift - 1.0f);
			if (shift > fWindMult)
				fWindMult = shift;
		}
		int32 idx;
		RslV3 scale;
		scale.x = CGeneral::GetRandomNumberInRange(1.0f - fWindShake1 * fWindMult, fWindShake1 * fWindMult + 1.0f);
		scale.y = CGeneral::GetRandomNumberInRange(1.0f - fWindShake1 * fWindMult, fWindShake1 * fWindMult + 1.0f);
		scale.z = CGeneral::GetRandomNumberInRange(1.0f - fWindShake1 * fWindMult, fWindShake1 * fWindMult + 1.0f);
		RslTAnimTree *hier = GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject);
		idx = RslTAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_NECK));
		RslMatrix *neck = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslMatrixScale(neck, &scale, rslCOMBINEPRECONCAT);
		scale.x = CGeneral::GetRandomNumberInRange(1.0f - fWindShake2 * fWindMult, fWindShake2 * fWindMult + 1.0f);
		scale.y = CGeneral::GetRandomNumberInRange(1.0f - fWindShake2 * fWindMult, fWindShake2 * fWindMult + 1.0f);
		scale.z = CGeneral::GetRandomNumberInRange(1.0f - fWindShake2 * fWindMult, fWindShake2 * fWindMult + 1.0f);
		idx = RslTAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_CLAVICLEL));
		RslMatrix *clavicleL = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslMatrixScale(clavicleL, &scale, rslCOMBINEPRECONCAT);
		idx = RslTAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_CLAVICLER));
		RslMatrix *clavicleR = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslMatrixScale(clavicleR, &scale, rslCOMBINEPRECONCAT);
		idx = RslTAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_MID));
		RslMatrix *mid = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslMatrixScale(mid, &scale, rslCOMBINEPRECONCAT);
		scale.x = CGeneral::GetRandomNumberInRange(1.0f - fWindShake3 * fWindMult, fWindShake3 * fWindMult + 1.0f);
		scale.y = CGeneral::GetRandomNumberInRange(1.0f - fWindShake3 * fWindMult, fWindShake3 * fWindMult + 1.0f);
		scale.z = CGeneral::GetRandomNumberInRange(1.0f - fWindShake3 * fWindMult, fWindShake3 * fWindMult + 1.0f);
		idx = RslTAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_UPPERARML));
		RslMatrix *upperArmL = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslMatrixScale(upperArmL, &scale, rslCOMBINEPRECONCAT);
		idx = RslTAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_UPPERARMR));
		RslMatrix *upperArmR = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslMatrixScale(upperArmR, &scale, rslCOMBINEPRECONCAT);
	}
	if (bNastyLimbsCheat) {
		float headScale = 2.5f;
		RslTAnimTree *hier = GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject);
		int32 idx = RslTAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_HEAD));
		RslMatrix *head = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslV3 scale = { 0.0f, 0.0f, 0.0f };
		scale.x = headScale;
		scale.y = headScale;
		scale.z = headScale;
		RslMatrixScale(head, &scale, rslCOMBINEPRECONCAT);
	}
	if (bBodyPartJustCameOff && m_bodyPartBleeding == PED_HEAD) {
		// scale head to 0 if shot off
		RslTAnimTree *hier = GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject);
		int32 idx = RslTAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_HEAD));
		RslMatrix *head = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslV3 zero = { 0.0f, 0.0f, 0.0f };
		RslMatrixScale(head, &zero, rslCOMBINEPRECONCAT);
		int32 idx2 = RslTAnimIDGetIndex(hier, 6);
		RslMatrix *mat = &RslTAnimTreeGetMatrixArray(hier)[idx2];
		if (mat)
			RslMatrixScale(mat, &zero, rslCOMBINEPRECONCAT);
	}
	if (bBodyPartJustCameOff && bIsPedDieAnimPlaying && m_bodyPartBleeding != -1 &&
		(CTimer::GetFrameCounter() & 7) > 3) {
		CVector bloodPos(0.0f, 0.0f, 0.0f);
		CVector bloodDir(0.0f, 0.0f, 0.0f);
		RslTAnimTree *hier = GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject);
		int32 idx = RslTAnimIDGetIndex(hier, m_pFrames[m_bodyPartBleeding]->nodeID);
		RslMatrix *mats = RslTAnimTreeGetMatrixArray(hier);
		RslV3TransformPoints(&bloodPos, &bloodPos, 1, &mats[idx]);
		switch (m_bodyPartBleeding) {
		case PED_HEAD: bloodDir = GetUp() * 0.1f; break;
		case PED_UPPERARML: bloodDir = GetRight() * -0.04f + GetUp() * 0.04f; break;
		case PED_UPPERARMR: bloodDir = GetRight() * 0.04f + GetUp() * 0.04f; break;
		case PED_UPPERLEGL:
		case PED_UPPERLEGR: bloodDir = GetForward() * 0.05f + GetUp() * 0.04f; break;
		default: bloodDir = CVector(0.0f, 0.0f, 0.0f); break;
		}
		for (uint8 i = 0; i < 4; i++)
			CParticle::AddParticle(PARTICLE_BLOOD_SPURT, bloodPos, bloodDir, NULL, 0.0f, 0, 0, 0, 0);
	}
	if (CWeather::Rain > 0.3f && TheCamera.SoundDistUp > 15.0f) {
		bool bNear = (TheCamera.GetPosition() - GetPosition()).Magnitude() < 25.0f;
		if (bNear) {
			bool doSplashUp = true;
			CColModel *ourCol = CModelInfo::GetColModel(GetModelIndex());
			CVector speed = FindPlayerSpeed();
			if (Abs(speed.x) > 0.05f || Abs(speed.y) > 0.05f || GetPedState() == PED_FALL || GetPedState() == PED_DIE ||
				GetPedState() == PED_DEAD || GetPedState() == PED_ATTACK || GetPedState() == PED_FIGHT ||
				!IsPedHeadAbovePos(0.3f))
				doSplashUp = false;
			else if (GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE_TIRED))
				doSplashUp = false;
			int32 numSpheres = ourCol->numSpheres;
			if (doSplashUp) {
				for (int32 i = 0; i < numSpheres; i++) {
					CColSphere *sphere = &ourCol->spheres[i];
					switch (sphere->surface.piece) {
					case PEDPIECE_LEFTARM:
					case PEDPIECE_RIGHTARM:
					case PEDPIECE_HEAD: {
						CVector worldPos = GetMatrix() * CVector(sphere->center);
						worldPos.z += sphere->radius * 0.7f;
						CVector splashPos = worldPos;
						splashPos.x += CGeneral::GetRandomNumberInRange(-0.15f, 0.15f);
						splashPos.y += CGeneral::GetRandomNumberInRange(-0.15f, 0.15f);
						CParticle::AddParticle(PARTICLE_RAIN_SPLASHUP, splashPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.0f,
							0, 0, CGeneral::GetRandomNumber() & 1, 0);
						break;
					}
					}
				}
			}
		}
	}
}

void
CPed::Render()
{
	if (InVehicle() && m_pMyVehicle && GetPedState() != PED_EXIT_CAR && GetPedState() != PED_DRAG_FROM_CAR &&
		m_pMyVehicle->m_vehType != VEHICLE_TYPE_BIKE && m_pMyVehicle->m_vehType != VEHICLE_TYPE_QUAD && !IsPlayer()) {
		if (!bRenderPedInCar)
			return;
		if (!bRenderInCarFromAnyDistance) {
			CCamera *cam = &TheCamera;
			float camDistSq = (cam->GetPosition() - GetPosition()).MagnitudeSqr();
			if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BOAT || m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE ||
				m_pMyVehicle->m_vehType == VEHICLE_TYPE_JETSKI) {
				if (TheCamera.LODDistMultiplier * SQR(70.0f) * TheCamera.LODDistMultiplier < camDistSq)
					return;
			} else {
				if (cam->LODDistMultiplier * SQR(25.0f) * cam->LODDistMultiplier < camDistSq)
					return;
			}
		}
	}
	((CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->SetMaterialColours((CRGBA *)m_colours);
	CEntity::Render();
	if (m_pWeaponModel && !GetIsInWater()) {
		RslTAnimTree *hier = GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject);
		int32 idx = RslTAnimIDGetIndex(hier, m_pFrames[PED_HANDR]->nodeID);
		RslMatrix *mat = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslNode *frame = RslElementGetNode(m_pWeaponModel);
		RslMatrix *handMat = RslNodeGetMatrix(frame);
		*handMat = *mat;
		RslNodeUpdateObjects(frame);
		RslElementRender(m_pWeaponModel);
		if (IsPlayer()) {
			CPlayerPed *player = (CPlayerPed *)this;
			if (player->m_pMinigunTopAtomic) {
				frame = RslElementGetNode(player->m_pMinigunTopAtomic);
				RslMatrix *topMat = RslNodeGetMatrix(frame);
				*topMat = *mat;
				player->m_fGunSpinAngle += player->m_fGunSpinSpeed * CTimer::GetTimeStep();
				if (player->m_fGunSpinAngle > TWOPI)
					player->m_fGunSpinAngle -= TWOPI;
				CMatrix mgTopMat;
				mgTopMat.Attach(topMat, false);
				CMatrix localAdjMat;
				localAdjMat.SetRotateX(player->m_fGunSpinAngle);
				float xAngle = DEGTORAD(-4.477f) * vecTestTemp.x;
				float yAngle = DEGTORAD(1.0f) * vecTestTemp.y;
				localAdjMat.Rotate(xAngle, yAngle * fMinigunTopAngle, DEGTORAD(1.064f) * vecTestTemp.z);
				localAdjMat.Translate(CVector(fMinigunTopX, -0.01f, fMinigunTopZ));
				mgTopMat = mgTopMat * localAdjMat;
				mgTopMat.UpdateRW();
				RslNodeUpdateObjects(frame);
				RslElementRender(player->m_pMinigunTopAtomic);
			}
		}
	}
}

void
CPed::SetIdleAndResetAnim()
{
	if (GetPedState() == PED_ENTER_CAR)
		return;
	SetPedState(PED_UNK_69);
	SetMyVehicle(NULL);
	SetUsesCollision(true);
	SetIdle();
	for (CAnimBlendAssociation *assoc = GetAnimData((RslElementGroup *)m_rslObject)->firstAssoc; assoc;
		assoc = assoc->next)
		assoc->blendDelta = -1000.0f;
	CAnimBlendAssociation *assoc = RslAnimBlendElementGroupGetFirstAssociation(GetClump());
	bool found = false;
	for (; assoc; assoc = assoc->next)
		if (assoc->animId == ANIM_STD_IDLE) {
			assoc->blendAmount = 1.0f;
			assoc->blendDelta = 1.0f;
			found = true;
			break;
		}
	if (!found)
		AddAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_IDLE);
	m_nStandStillFrames = 4;
}

void
CPed::SetIdle()
{
	if (DyingOrDead())
		return;
	if (GetPedState() != PED_IDLE && GetPedState() != PED_MUG && GetPedState() != PED_FLEE_ENTITY) {
		if (GetPedState() == PED_AIM_GUN)
			ClearPointGunAt();
		SetPedState(PED_IDLE);
		SetMoveState(PEDMOVE_STILL);
		SetLastPedState(PED_NONE);
	}
	if (m_nWaitState == WAITSTATE_FALSE) {
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(2000, 4000);
	}
}

static inline uint8
GetDoorFlag(uint16 door)
{
	uint8 flag = 0;
	switch (door) {
	case CAR_DOOR_LF: flag = CAR_DOOR_FLAG_LF; break;
	case CAR_DOOR_LR: flag = CAR_DOOR_FLAG_LR; break;
	case CAR_DOOR_RF: flag = CAR_DOOR_FLAG_RF; break;
	case CAR_DOOR_RR: flag = CAR_DOOR_FLAG_RR; break;
	}
	return flag;
}

void
CPed::Idle()
{
	if (bTurnsRoundWhenIdle) {
		bTurnsRoundWhenIdle = false;
		m_fRotationCur += PI;
		m_fRotationDest = m_fRotationCur;
	}
	if (m_pMyVehicle && m_pMyVehicle->m_nGettingOutFlags && GetVehDoor()) {
		if (m_pMyVehicle->m_nGettingOutFlags & GetDoorFlag(GetVehDoor())) {
			if (GetObjective() != OBJECTIVE_KILL_CHAR_ON_FOOT) {
				CVector doorPos, doorDist;
				doorPos = GetPositionToOpenCarDoor(m_pMyVehicle, GetVehDoor(), this);
				doorDist = GetPosition() - doorPos;
				if (doorDist.MagnitudeSqr() < sq(0.5f)) {
					SetMoveState(PEDMOVE_WALK);
					return;
				}
			}
		}
	}
	if (GetMoveState() != PEDMOVE_STILL && !IsPlayer())
		SetMoveState(PEDMOVE_STILL);
	m_moved = CVector2D(0.0f, 0.0f);
}

void
CPed::Pause()
{
	m_moved = CVector2D(0.0f, 0.0f);
	if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer)
		ClearPause();
}

void
CPed::SetDrowning()
{
	if (m_attachedTo || !IsPedInControl() || DyingOrDead() || IsInState68() || !GetIsInWater())
		return;
	ClearLookFlag();
	ClearAimFlag();
	SetStoredState();
	SetPedState(PED_DROWNING);
	CAnimBlendAssociation *assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL_COLLAPSE);
	if (assoc)
		assoc->blendDelta = 4.0f;
	else
		BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_FALL_COLLAPSE, 4.0f);
}

void
CPed::SetFall(int extraTime, AnimationId animId, uint8 evenIfNotInControl)
{
	CAnimBlendAssociation *fallAssoc = NULL;
	if (m_attachedTo)
		return;
	if (!IsPedInControl() && (!evenIfNotInControl || GetPedState() == PED_DIE || GetPedState() == PED_DEAD))
		return;
	ClearLookFlag();
	ClearAimFlag();
	SetStoredState();
	SetPedState(PED_FALL);
	if (animId != ANIM_STD_NUM) {
		fallAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, animId);
		if (fallAssoc) {
			fallAssoc->SetCurrentTime(0.0f);
			fallAssoc->blendAmount = 0.0f;
			fallAssoc->blendDelta = 8.0f;
			fallAssoc->SetRun();
		} else {
			if (animId == ANIM_STD_HIGHIMPACT_BACK && GetAnimAssociation(GetClump(), 275))
				animId = ANIM_STD_HIGHIMPACT_FRONT;
			fallAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, animId, 8.0f);
		}
		if (animId == ANIM_STD_BIKE_FALLBACK)
			fallAssoc->SetCurrentTime(0.4f);
	} else if (IsPlayer()) {
		fallAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_ROLLOUT_LHS);
		if (!fallAssoc)
			fallAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_ROLLOUT_RHS);
	}
	if (extraTime == -1)
		m_getUpTimer = -1;
	else if (IsPlayer() && fallAssoc) {
		if (fallAssoc->GetAnimId() == ANIM_STD_ROLLOUT_LHS || fallAssoc->GetAnimId() == ANIM_STD_ROLLOUT_RHS) {
			uint32 now = CTimer::GetTimeInMilliseconds();
			float length = fallAssoc->hierarchy->totalLength;
			float time = fallAssoc->currentTime;
			m_getUpTimer = now + 1000.0f * length - 1000.0f * time + 100.0f;
		} else {
			float length = fallAssoc->hierarchy->totalLength;
			float t = CTimer::GetTimeInMilliseconds() + 1000.0f * length + 500.0f;
			m_getUpTimer = t;
		}
	} else if (fallAssoc) {
		float length = fallAssoc->hierarchy->totalLength;
		float t = CTimer::GetTimeInMilliseconds();
		m_getUpTimer = t + 1000.0f * length + extraTime + (m_randomSeed + CTimer::GetFrameCounter()) % 1000;
	} else
		m_getUpTimer =
			CTimer::GetTimeInMilliseconds() + 1000 + extraTime + (m_randomSeed + CTimer::GetFrameCounter()) % 1000;
	bFallenDown = true;
}

void
CPed::ClearFall()
{
	SetGetUp();
}

// Called in PED_DROWNING for a ped without breath: he collapses and loses health
void
CPed::Drown()
{
	bool stop = false;
	if (!GetIsInWater())
		stop = true;
	if (DyingOrDead())
		stop = true;
	if (GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_DROWN))
		stop = true;
	CAnimBlendAssociation *assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL_COLLAPSE);
	if (stop) {
		if (assoc)
			assoc->blendDelta = -1000.0f;
	} else if (!assoc)
		BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_FALL_COLLAPSE, 4.0f);
	else
		assoc->blendDelta = 4.0f;
	InflictDamage(NULL, WEAPONTYPE_DROWNING, CTimer::GetTimeStep() * 3.0f, PEDPIECE_TORSO, 0);
}

void
CPed::Fall()
{
	if (m_getUpTimer != -1 && (bIsStanding || GetIsInWater()) && CTimer::GetTimeInMilliseconds() > m_getUpTimer)
		SetGetUp();
	if (IsPlayer() && (bKnockedUpIntoAir || bKnockedOffBike) && !bIsStanding) {
		CAnimBlendAssociation *fallAssoc;
		CAnimBlendAssociation *firstPartialAssoc =
			RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_PARTIAL);
		if (firstPartialAssoc &&
			(firstPartialAssoc->GetAnimId() == ANIM_STD_FALL_ONBACK ||
				firstPartialAssoc->GetAnimId() == ANIM_STD_FALL_ONFRONT))
			fallAssoc = firstPartialAssoc;
		else
			fallAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL_ONBACK);
		if (!fallAssoc)
			fallAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL_ONFRONT);
		// VC started a fall animation here after 80% of the partial. VCS leaves it alone.
		if (!fallAssoc && firstPartialAssoc &&
			0.8f * firstPartialAssoc->hierarchy->totalLength < firstPartialAssoc->currentTime)
			return;
		else if (fallAssoc && fallAssoc->blendAmount > 0.3f && fallAssoc->blendDelta >= 0.0f) {
			float time = fallAssoc->currentTime;
			if (time > 0.667f && time - fallAssoc->timeStep <= 0.667f) {
				fallAssoc->SetCurrentTime(0.0f);
				fallAssoc->SetRun();
			}
		}
	} else if ((bKnockedUpIntoAir || bKnockedOffBike) && bIsStanding && !bWasStanding) {
		CAnimBlendAssociation *assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL_ONBACK);
		if (!assoc)
			assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL_ONFRONT);
		if (assoc) {
			bKnockedUpIntoAir = false;
			bKnockedOffBike = false;
			assoc->speed = 3.0f;
			if (IsPlayer())
				Say(SOUND_PED_LAND);
		} else {
			assoc = RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_PARTIAL);
			if (assoc && !assoc->IsRunning()) {
				bKnockedUpIntoAir = false;
				bKnockedOffBike = false;
			}
		}
	}
}

bool
CPed::CheckIfInTheAir()
{
	CVector pos = GetPosition();
	float startZ = GetMatrix().pz - 1.54f;
	CColPoint foundColPoint;
	CEntity *foundEntity;
	if (!GetIsInWater() && !InVehicle() && !m_pCurrentPhysSurface) {
		int32 foundGround = CWorld::ProcessVerticalLine(
			pos, startZ, foundColPoint, foundEntity, true, true, false, true, false, false, nil);
		if (!foundGround && !Jumping()) {
			pos.z -= FEET_OFFSET;
			if (CWorld::TestSphereAgainstWorld(pos, 0.15f, this, true, true, false, false, false, false, true))
				foundGround = true;
		}
		return !foundGround;
	}
	return false;
}

void
CPed::SetInTheAir()
{
	if (bIsInTheAir)
		return;
	bIsInTheAir = true;
	m_fDistanceFallen = 0.0f;
	if (!IsPlayingAirAnim()) {
		CAnimManager::Instance()->GetAnimAssociation(ASSOCGRP_STD, ANIM_STD_FALL_GLIDE)->flags =
			ASSOC_REPEAT | ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL;
		BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_FALL_GLIDE, 4.0f);
	}
	if (GetPedState() == PED_ATTACK) {
		ClearAttack();
		ClearPointGunAt();
	}
}

bool
CPed::IsPlayingAirAnim()
{
	bool result = false;
	for (CAnimBlendAssociation *assoc = RslAnimBlendElementGroupGetFirstAssociation(GetClump()); assoc;
		assoc = assoc->next) {
		if (assoc->flags & ASSOC_AIR) {
			result = true;
			break;
		}
	}
	return result;
}

void
CPed::InTheAir()
{
	CVector pos(GetMatrix().px, GetMatrix().py, GetMatrix().pz);
	CColPoint foundCol;
	CEntity *foundEnt;
	float groundZ = GetMatrix().pz - 4.04f;
	if (m_vecMoveSpeed.z < 0.0f && !bIsPedDieAnimPlaying && GetPedState() != PED_DIE && GetPedState() != PED_DEAD) {
		m_fDistanceFallen += m_fDistanceTravelled;
		if (!CWorld::ProcessVerticalLine(
				pos, groundZ, foundCol, foundEnt, true, true, false, true, false, false, nil)) {
			if (GetPedState() == PED_ABSEIL)
				return;
			if (GetIsInWater())
				SetLanding();
			else if (m_fDistanceFallen > 10.0f) {
				CAnimBlendAssociation *fallAssoc = GetAnimAssociation(GetClump(), ANIM_STD_FALL_COLLAPSE);
				if (!fallAssoc) {
					if (IsPlayingAirAnim())
						return;
					CAnimManager::Instance()->GetAnimAssociation(ASSOCGRP_STD, ANIM_STD_FALL_COLLAPSE)->flags =
						ASSOC_REPEAT | ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION;
					BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_FALL_COLLAPSE, 4.0f);
				} else if (fallAssoc->blendAmount >= 1.0f)
					m_fDistanceFallen = 11.0f;
			}
		} else {
			if (GetMatrix().pz - foundCol.GetPoint().z < 1.3f || bIsStanding || GetIsInWater())
				SetLanding();
		}
	}
}

void
CPed::SetLanding()
{
	if (GetPedState() == PED_DIE || GetPedState() == PED_DEAD)
		return;
	CAnimBlendAssociation *assoc = NULL;
	if (!IsPlayingAirAnim()) {
		assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL);
		if (assoc && IsInState68())
			return;
		RslAnimBlendElementGroupSetBlendDeltas(GetClump(), ASSOC_PARTIAL, 0x40000, -1000.0f);
		if (m_fDistanceFallen >= 11.0f) {
			CAnimManager::Instance()->GetAnimAssociation(ASSOCGRP_STD, ANIM_STD_FALL)->flags =
				ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION;
			if (GetIsInWater()) {
				assoc = NULL;
				ApplyMoveForce(0.0f, 0.0f, -25.0f);
			} else
				assoc = AddAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_FALL);
			if (IsPlayer()) {
				Say(SOUND_PED_LAND);
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_FALL_LAND, 1.0f);
			}
		} else if (assoc || m_nPedType == PEDTYPE_COP && bKnockedUpIntoAir) {
			assoc = AddAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_FALL_LAND);
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_FALL_COLLAPSE, 1.0f);
			if (IsPlayer())
				Say(SOUND_PED_LAND);
			if (m_nPedType == PEDTYPE_COP) {
				if (bKnockedUpIntoAir)
					bKnockedUpIntoAir = false;
			}
		} else if (bIsInWater) {
			assoc = NULL;
		} else {
			assoc = AddAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_FALL_LAND);
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_FALL_LAND, 1.0f);
		}
	}
	m_fDistanceFallen = 0.0f;
	bIsLanding = true;
	bIsInTheAir = false;
	if (assoc)
		assoc->SetFinishCallback(PedLandCB, this);
	else
		PedLandCB(NULL, this);
}

static inline bool
IsBikeOrQuad(CVehicle *vehicle)
{
	return vehicle->GetVehicleType() == VEHICLE_TYPE_BICYCLE || vehicle->GetVehicleType() == VEHICLE_TYPE_QUAD ||
		vehicle->GetVehicleType() == VEHICLE_TYPE_BIKE;
}

void
CPed::SetGetUp()
{
	if (GetPedState() == PED_GETUP && bGetUpAnimStarted)
		return;
	if (!CanSetPedState())
		return;
	if ((m_fHealth < 1.0f && !IsPedHeadAbovePos(-0.3f)) || bBodyPartJustCameOff) {
		m_fHealth = 0.0f;
		if (!bBodyPartJustCameOff)
			SetDie(ANIM_STD_NUM, 4.0f, m_fHealth);
		return;
	}
	if (bUpdateAnimHeading) {
		m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
		m_fRotationCur -= HALFPI;
		bUpdateAnimHeading = false;
	}
	if (GetPedState() != PED_GETUP) {
		SetStoredState();
		SetPedState(PED_GETUP);
	}
	CVector pos = GetPosition();
	CVehicle *veh = (CVehicle *)CPedPlacement::IsPositionClearOfCars(&pos);
	CVehicle *collidingVeh;
	if ((veh && !IsBikeOrQuad(veh) && veh != m_attachedTo) ||
		((collidingVeh = (CVehicle *)m_pCollidingEntity) != NULL && collidingVeh->IsVehicle() &&
			!IsBikeOrQuad(collidingVeh) &&
			((CTimer::GetFrameCounter() + m_randomSeed + 5) % 8 ||
				CCollision::ProcessColModels(GetMatrix(), *GetColModel(), collidingVeh->GetMatrix(),
					*collidingVeh->GetColModel(), aTempPedColPts, NULL, NULL) > 0))) {
		bGetUpAnimStarted = false;
		if (IsPlayer())
			InflictDamage(NULL, WEAPONTYPE_RUNOVERBYCAR, CTimer::GetTimeStep(), PEDPIECE_TORSO, 0);
		else if (CPad::GetPad(0)->ArePlayerControlsDisabled())
			InflictDamage(NULL, WEAPONTYPE_RUNOVERBYCAR, 1000.0f, PEDPIECE_TORSO, 0);
		return;
	}
	m_pCollidingEntity = NULL;
	bGetUpAnimStarted = true;
	bKnockedUpIntoAir = false;
	bKnockedOffBike = false;
	bTurnsRoundWhenIdle = false;
	CAnimBlendAssociation *animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_RUNFAST);
	if (animAssoc) {
		if (GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_RUN))
			BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_RUN, 8.0f);
		else
			BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, 8.0f);
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
	if (m_nWaitState == WAITSTATE_SUN_BATHE_IDLE) {
		m_headingRate = 0.0f;
		if (bFleeWhenStanding && m_threatEx)
			animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_GET_UP, 1000.0f);
		else
			animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_GET_UP, 1000.0f);
		animAssoc->SetFinishCallback(PedGetupCB, this);
		return;
	}
	if (GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_BIKE_FALLBACK)) {
		m_fRotationDest = GetForward().Heading() + HALFPI;
		m_fRotationCur = m_fRotationDest;
		SetOrientation(0.0f, 0.0f, m_fRotationCur);
	}
	if (GetIsInWater()) {
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_SWIM, ANIM_SWIM_JUMP_IDLE, 1000.0f);
		animAssoc->speed = 1.0f;
		animAssoc->flags = animAssoc->flags & ~ASSOC_REPEAT | ASSOC_FADEOUTWHENDONE;
	} else if (RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_FRONTAL))
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_GET_UP_FRONT, 1000.0f);
	else
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_GET_UP, 1000.0f);
	animAssoc->SetFinishCallback(PedGetupCB, this);
}

void
CPed::Mug()
{
	if (GetSeekTarget() && GetSeekTarget()->IsPed()) {
		if (CTimer::GetTimeInMilliseconds() > m_attackTimer - 2000) {
			SetWanderPath(CGeneral::GetRandomNumber() & 7);
			SetFlee(GetSeekTarget(), 20000);
		} else {
			if ((GetSeekTarget()->GetPosition() - GetPosition()).Magnitude() > 3.0f)
				m_wepSkills = 50;
			Say(SOUND_PED_MUGGING);
			((CPed *)GetSeekTarget())->Say(SOUND_PED_ROBBED);
		}
	} else
		SetIdle();
}

void
CPed::SetLook(CEntity *to)
{
	if (IsPedInControl()) {
		SetStoredState();
		SetPedState(PED_LOOK_ENTITY);
		SetLookFlag(to, false);
	}
}

void
CPed::SetLookTimer(uint32 time)
{
	if (CTimer::GetTimeInMilliseconds() > m_lookTimer)
		m_lookTimer = CTimer::GetTimeInMilliseconds() + time;
}

void
CPed::SetAttackTimer(uint32 time)
{
	if (m_nAttackTimerOverride != 0) {
		int32 t =
			CGeneral::GetRandomNumberInRange((int32)m_nAttackTimerOverride, (int32)(m_nAttackTimerOverride * 1.5f));
		if (CTimer::GetTimeInMilliseconds() > m_attackTimer) {
			if (m_shootTimer > CTimer::GetTimeInMilliseconds())
				m_attackTimer = m_shootTimer + t;
			else
				m_attackTimer = CTimer::GetTimeInMilliseconds() + t;
		}
	} else if (CTimer::GetTimeInMilliseconds() > m_attackTimer) {
		if (m_shootTimer > CTimer::GetTimeInMilliseconds())
			m_attackTimer = m_shootTimer + time;
		else
			m_attackTimer = CTimer::GetTimeInMilliseconds() + time;
	}
}

void
CPed::SetShootTimer(uint32 time)
{
	if (m_nShootTimerOverride != 0) {
		int32 t = CGeneral::GetRandomNumberInRange((int32)m_nShootTimerOverride, (int32)(m_nShootTimerOverride * 1.5f));
		if (CTimer::GetTimeInMilliseconds() > m_shootTimer)
			m_shootTimer = CTimer::GetTimeInMilliseconds() + t;
	} else if (CTimer::GetTimeInMilliseconds() > m_shootTimer) {
		if (bCrouchWhenShooting)
			time *= 1.5f;
		m_shootTimer = CTimer::GetTimeInMilliseconds() + time;
	}
}

void
CPed::ClearLook()
{
	RestorePreviousState();
	ClearLookFlag();
}

void
CPed::Look()
{
	TurnBody();
}

bool
CPed::TurnBodyTo(const CVector &pos, float slowness, bool always)
{
	bool turnDone = true;
	if (m_pLookTarget || always)
		m_fLookDirection = CGeneral::GetRadianAngleBetweenPoints(pos.x, pos.y, GetPosition().x, GetPosition().y);
	float limitedLookDir = CGeneral::LimitRadianAngle(m_fLookDirection);
	float currentRot = m_fRotationCur;
	if (currentRot + PI < limitedLookDir)
		limitedLookDir -= 2 * PI;
	else if (currentRot - PI > limitedLookDir)
		limitedLookDir += 2 * PI;
	float neededTurn = currentRot - limitedLookDir;
	m_fRotationDest = limitedLookDir;
	if (Abs(neededTurn) > 0.05f) {
		turnDone = false;
		currentRot -= neededTurn / slowness;
	}
	m_fRotationCur = currentRot;
	m_fLookDirection = limitedLookDir;
	return turnDone;
}

bool
CPed::TurnBody()
{
	if (GetPedState() == PED_FIGHT)
		return false;
	float slowness = 5.0f;
	if (GetPedState() == PED_AIM_GUN || GetPedState() == PED_ATTACK)
		slowness = 1.0f;
	return TurnBodyTo(m_pLookTarget->GetPosition(), slowness, false);
}

void
CPed::SetSeek(CVector pos, float distanceToCountDone)
{
	if (!IsPedInControl() || GetFight(this)->GetFightMove().CannotBeInterrupted())
		return;
	bool same = GetPedState() == PED_SEEK_POS && GetSeekPos().x == pos.x && GetSeekPos().y == pos.y;
	if (same)
		return;
	if (GetPedState() == PED_FOLLOW_PATH)
		return;
	if (!CanWeRunAndFireWithWeapon())
		ClearPointGunAt();
	if (GetPedState() != PED_SEEK_POS)
		SetStoredState();
	GetFight(this)->SetOpponent(this, NULL, true);
	SetPedState(PED_SEEK_POS);
	m_nCurPathNodeId = 0;
	m_nNumPathNodes = 0;
	if (bFollowsWayOnGrid)
		ClearFollowPath();
	SetDistanceToCountSeekDone(distanceToCountDone);
	SetSeekPos(pos);
}

void
CPed::SetSeek(CEntity *seeking, float distanceToCountDone)
{
	if (!IsPedInControl() || GetFight(this)->GetFightMove().CannotBeInterrupted())
		return;
	if (GetPedState() == PED_SEEK_ENTITY && GetSeekTarget() == seeking || GetPedState() == PED_FOLLOW_PATH || !seeking)
		return;
	if (GetPedState() != PED_SEEK_ENTITY)
		SetStoredState();
	GetFight(this)->SetOpponent(this, NULL, false);
	if (bFollowsWayOnGrid)
		ClearFollowPath();
	m_nCurPathNodeId = 0;
	m_nNumPathNodes = 0;
	SetPedState(PED_SEEK_ENTITY);
	SetDistanceToCountSeekDone(distanceToCountDone);
	SetSeekTarget(seeking);
	SetMoveState(PEDMOVE_STILL);
}

// Whether the ped has room behind him, away from the entity or simply backwards
bool
CPed::CanStepBackFrom(CEntity *entity)
{
	if (GetPedState() == PED_FIGHT)
		return false;
	if (bKindaStayInSamePlace)
		return false;
	if (GetIsInWater())
		return false;
	CVector dir;
	if (!entity)
		dir = -GetForward();
	else {
		dir = GetPosition() - entity->GetPosition();
		dir.z = 0.0f;
		dir.Normalise();
	}
	CVector pos = GetPosition() + dir * 0.6f;
	return !CWorld::TestSphereAgainstWorld(pos, 0.25f, this, true, true, true, true, false, false);
}

// PED_UNK_39: the ped walks backwards until he is so far away from the entity
void
CPed::SetStepBack(CEntity *entity, float distance)
{
	if (!IsPedInControl() || GetFight(this)->GetFightMove().CannotBeInterrupted())
		return;
	if (GetPedState() == PED_UNK_39 && GetSeekTarget() == entity || !entity)
		return;
	GetFight(this)->SetOpponent(this, NULL, false);
	SetPedState(PED_UNK_39);
	SetDistanceToCountSeekDone(distance);
	SetSeekTarget(entity);
	SetMoveState(PEDMOVE_THROWN);
	SetMoveAnim();
}

bool
CPed::StepBack()
{
	float distance = m_distanceToCountSeekDone;
	CEntity *entity = GetSeekTarget();
	if (entity) {
		const CVector &pos = GetPosition();
		CVector dist = entity->GetPosition() - pos;
		if (dist.MagnitudeSqr() > distance * distance)
			return true;
		if (CanStepBackFrom(entity)) {
			SetMoveState(PEDMOVE_THROWN);
			SetMoveAnim();
			return false;
		}
	}
	return true;
}

void
CPed::ClearStepBack()
{
	SetMoveState(PEDMOVE_STILL);
	SetMoveAnim();
}

void
CPed::ClearSeek()
{
	SetIdle();
	m_nCurPathNodeId = 0;
	m_nNumPathNodes = 0;
	bRunningToPhone = false;
}

// Slows a ped down that comes near the end of its way
void
CPed::LimitSeekSpeed(float distance, eMoveState *move)
{
	if (gbPathSeekForAll && !m_seek.IsAtEnd()) {
		float doneDistance = m_seek.GetDoneDistance();
		if (distance < doneDistance) {
			if (*move > PEDMOVE_STILL)
				*move = PEDMOVE_STILL;
		} else if (distance < doneDistance * 2.0f) {
			if (*move > PEDMOVE_WALK)
				*move = PEDMOVE_WALK;
		}
	}
}

int32
CPed::FindPathDir(const CVector &from, const CVector &to)
{
	CVector dist = to - from;
	float angle = Atan2(-dist.x, dist.y);
	angle -= DEGTORAD(22.5f);
	angle += PI;
	angle *= 1.0f / TWOPI;
	if (angle < 0.0f)
		angle += 1.0f;
	angle *= 7.999999f;
	return ((int32)angle + 5) % 8;
}

void
CPed::SetPathDirTo(const CVector &pos)
{
	m_nWalkAroundDir = FindPathDir(GetPosition(), pos);
}

bool
CPed::UsesPathSeek()
{
	bool result = false;
	if (!DyingOrDead() && !InVehicle()) {
		if ((CharCreatedBy == RANDOM_CHAR && gbPedsUsePathSeek) ||
			(CharCreatedBy == MISSION_CHAR && (IsPlayer() || bUsesPathSeek)))
			result = true;
	}
	return result;
}

bool
CPed::StopsBeforeDrops()
{
	bool result = false;
	if (!DyingOrDead() && !InVehicle()) {
		if (bStopsBeforeDrops)
			result = true;
	}
	return result;
}

bool
CPed::UsesFollowPathSeek()
{
	bool result = false;
	if (!DyingOrDead() && !InVehicle()) {
		if (bUsesFollowPathSeek || gbPedsUseFollowPathSeek)
			result = true;
	}
	return result;
}

// Looks for path nodes to the place the ped wants to go to, not more than once in some seconds
void
CPed::FindSeekNodes()
{
	if (GetPedState() == PED_FOLLOW_PATH)
		return;
	if (!(m_nPedType == PEDTYPE_GANG4 && CharCreatedBy == RANDOM_CHAR)) {
		if (CharCreatedBy != MISSION_CHAR && m_nPedType != PEDTYPE_GANG4 || !bFindsNodesToTarget)
			return;
	}
	if (!IsFollowPathFinished())
		return;
	CVector distance = GetSeekPos() - GetPosition();
	distance.z = 0.0f;
	if (distance.MagnitudeSqr() < m_nNoPathSearchDistance * m_nNoPathSearchDistance)
		return;
	if (CTimer::GetTimeInMilliseconds() > GetPathNodeTimer()) {
		gpThePaths->DoPathSearch(PATH_PED, GetPosition(), -1, GetSeekPos(), m_pathNodesToGo, &m_nNumPathNodes, 8, NULL,
			NULL, 100.0f, -1, CharCreatedBy == MISSION_CHAR);
		m_nCurPathNodeId = 0;
		if (m_nNumPathNodes > 0)
			SetPathNodeTimer(CTimer::GetTimeInMilliseconds());
		else
			SetPathNodeTimer((int32)(CTimer::GetTimeInMilliseconds() + 8000.0f));
	}
}

bool
CPed::Seek()
{
	CVector2D distance;
	eMoveState nextMove = PEDMOVE_NONE;
	bIsSeeking = true;
	float distanceToCountItDone = m_distanceToCountSeekDone;
	SetFollowPathReached();
	CVector seekPos;
	seekPos = GetSeekPos();
	if (GetObjective() != OBJECTIVE_ENTER_CAR_AS_DRIVER && GetPedState() != PED_EXIT_TRAIN &&
		GetPedState() != PED_ENTER_TRAIN && GetPedState() != PED_SEEK_IN_BOAT &&
		GetObjective() != OBJECTIVE_ENTER_CAR_AS_PASSENGER && GetObjective() != OBJECTIVE_SOLICIT_VEHICLE &&
		!bDuckAndCover && (!m_pedInObjective || !m_pedInObjective->InVehicle()) &&
		(CTimer::GetFrameCounter() + m_randomSeed + 316) % 32 == 0) {
		CEntity *obstacle =
			CWorld::TestSphereAgainstWorld(seekPos, 0.4f, NULL, false, true, false, false, false, false);
		if (obstacle) {
			if (obstacle->IsVehicle() && ((CVehicle *)obstacle)->m_vehType != VEHICLE_TYPE_BOAT) {
				CColModel *col = obstacle->GetColModel();
				distanceToCountItDone = col->boundingBox.max.y - col->boundingBox.min.y;
				distanceToCountItDone *= 0.55f;
			} else
				distanceToCountItDone = 2.5f;
		}
	}
	distance.x = GetSeekPos().x - GetPosition().x;
	distance.y = GetSeekPos().y - GetPosition().y;
	if (!GetSeekTarget() && GetPedState() == PED_SEEK_ENTITY)
		ClearSeek();
	if (GetObjective() == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION && !m_pedInObjective) {
		m_objective = OBJECTIVE_NONE;
		ClearObjective();
		SetWanderPath(0);
		return false;
	}
	bool findWay = false;
	if (GetMoveState() != PEDMOVE_STILL && (IsPlayer() || CanReach(FindPlayerPed())))
		findWay = true;
	if (findWay)
		FindSeekNodes();
	CVector *nextNode = SeekFollowingPath();
	CVector pos;
	if (nextNode)
		pos = *nextNode;
	else
		pos = GetSeekPos();
	CSeekWay way(0.3f);
	CSeekTargetEntity own;
	CSeekTargetPoint target;
	if (findWay) {
		own.SetEntity(this);
		target.SetPosition(pos);
		way.SetEnds(&own, &target);
		if (!bOnBoat && UsesPathSeek()) {
			CObstacleAvoider avoider(this, pos);
			pos = avoider.GetPoint(true);
			target.SetPosition(pos);
		}
		if (StopsBeforeDrops()) {
			float minCos = 0.9396f; // 20 degrees
			if (DotProduct(way.GetDir(), own.m_entity->GetForward()) > minCos) {
				sSeekWayHit hit;
				TestGroundOfWay(
					own.GetPosition(), own.GetPosition() + own.m_entity->GetForward() * 1.0f, &hit, true, 1);
				if (!hit.bFree)
					pos = GetPosition();
			}
		}
	}
	if (bHasMovementZone && bClampsSeekPosToZone && bStoppedByMovementZone) {
		pos = ClampToArea(GetPosition(), pos, m_areaMin, m_areaMax);
		CVector toPos = pos - GetPosition();
		distance.x = toPos.x;
		distance.y = toPos.y;
	}
	if (findWay && UsesFollowPathSeek()) {
		if ((GetIsStuck() || m_nWaitState != WAITSTATE_FALSE) && bFollowsWayOnGrid) {
			bFollowsWayOnGrid = false;
			ClearFollowPath();
			SetIsStuck(false);
		}
		bool findNow = false;
		int32 index = CPools::GetPedPool()->GetIndex(this) % 4;
		if (!nextNode)
			findNow = CTimer::GetFrameCounter() % 4 == index;
		if (findNow) {
			if (FindWayOnGrid(&way, this)) {
				if (m_nNumPathNodes == 0)
					SetMoveState(PEDMOVE_STILL);
				else
					bFollowsWayOnGrid = true;
			} else
				SetPathDirTo(pos);
		}
	}
	m_vecToSeekPos = pos - GetPosition();
	bool isRunning = bIsRunning;
	float seekPosDist = distance.Magnitude();
	float runDist = 2.0f;
	if (m_nPedType == PEDTYPE_COP && GetPedState() == PED_SEEK_POS && GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT &&
		m_pedInObjective->IsPlayer()) {
		if (m_pedInObjective->GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER ||
			m_pedInObjective->GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER || m_pedInObjective->InVehicle()) {
			runDist += runDist;
			isRunning = false;
		}
	}
	if (seekPosDist < runDist || GetObjective() == OBJECTIVE_GOTO_AREA_ON_FOOT) {
		if (GetObjective() == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION) {
			if (m_pedInObjective->GetMoveState() != PEDMOVE_STILL)
				nextMove = m_pedInObjective->GetMoveState();
		} else
			nextMove = PEDMOVE_WALK;
	} else if (GetObjective() == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION) {
		if (seekPosDist > runDist)
			nextMove = PEDMOVE_RUN;
		else if (m_pedInObjective->GetMoveState() != PEDMOVE_STILL)
			nextMove = m_pedInObjective->GetMoveState();
	} else if (GetObjective() == OBJECTIVE_SPRINT_TO_AREA)
		nextMove = PEDMOVE_SPRINT;
	else if (GetObjective() == OBJECTIVE_KILL_CHAR_ANY_MEANS || GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT ||
		GetObjective() == OBJECTIVE_RUN_TO_AREA || GetObjective() == OBJECTIVE_DESTROY_CAR || bIsRunning)
		nextMove = PEDMOVE_RUN;
	else
		nextMove = PEDMOVE_WALK;
	if (GetPedState() == PED_SEEK_ENTITY && GetSeekTarget()->GetType() == ENTITY_TYPE_PED &&
		((CPed *)GetSeekTarget())->InVehicle()) {
		if (m_nPedType == PEDTYPE_COP)
			distanceToCountItDone += 1.0f;
		else
			distanceToCountItDone += 2.0f;
	}
	if (!nextNode && seekPosDist < distanceToCountItDone) {
		if (GetObjective() == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION && m_pedInObjective->GetMoveState() != PEDMOVE_STILL)
			nextMove = m_pedInObjective->GetMoveState();
		else if (GetMoveState() != PEDMOVE_STILL) {
			nextMove = PEDMOVE_STILL;
			m_nPedStateTimer = 0;
			m_action.x = 0.0f;
			m_action.y = 0.0f;
		}
		if (GetObjective() == OBJECTIVE_GOTO_AREA_ON_FOOT || GetObjective() == OBJECTIVE_RUN_TO_AREA ||
			GetObjective() == OBJECTIVE_SPRINT_TO_AREA || GetObjective() == OBJECTIVE_GOTO_AREA_ANY_MEANS ||
			GetObjective() == OBJECTIVE_GOTO_SEAT_ON_FOOT || GetObjective() == OBJECTIVE_GOTO_ATM_ON_FOOT ||
			GetObjective() == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT || GetObjective() == OBJECTIVE_GOTO_PIZZA_ON_FOOT ||
			GetObjective() == OBJECTIVE_GOTO_SHELTER_ON_FOOT ||
			GetObjective() == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT) {
			if (!HasNextPathNode())
				SetScriptObjectiveCompleted(true);
			else
				ClearNextPathNode();
			bUsePedNodeSeek = true;
		}
		return true;
	}
	if (isRunning && nextMove != PEDMOVE_SPRINT)
		nextMove = PEDMOVE_RUN;
	LimitSeekSpeed(seekPosDist, &nextMove);
	if (m_nPedStateTimer < CTimer::GetTimeInMilliseconds()) {
		m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(pos.x, pos.y, GetPosition().x, GetPosition().y);
		float neededTurn = Abs(m_fRotationDest - m_fRotationCur);
		if (neededTurn > PI)
			neededTurn = TWOPI - neededTurn;
		if (neededTurn > HALFPI) {
			if (seekPosDist < 1.0f)
				nextMove = PEDMOVE_STILL;
			else if (neededTurn > PI * 0.75f)
				nextMove = PEDMOVE_STILL;
			else if (seekPosDist < 2.0f)
				nextMove = PEDMOVE_WALK;
		}
	} else if (m_action.x != 0.0f && m_action.y != 0.0f) {
		m_fRotationDest =
			CGeneral::GetRadianAngleBetweenPoints(m_action.x, m_action.y, GetPosition().x, GetPosition().y);
		float neededTurn = Abs(m_fRotationDest - m_fRotationCur);
		if (neededTurn > PI)
			neededTurn = TWOPI - neededTurn;
		if (neededTurn > HALFPI) {
			if (seekPosDist < 1.0f)
				nextMove = PEDMOVE_STILL;
			else if (seekPosDist < 2.0f) {
				if (bIsRunning)
					nextMove = PEDMOVE_RUN;
				else
					nextMove = PEDMOVE_WALK;
			}
		}
		CVector2D moveDist = CVector2D(GetPosition()) - m_action;
		if (moveDist.Magnitude() < 0.5f) {
			m_nPedStateTimer = 0;
			m_action.x = 0.0f;
			m_action.y = 0.0f;
		}
	}
	if (GetPedState() == PED_FLEE_POS || GetPedState() == PED_FLEE_ENTITY) {
		if (GetMoveState() < nextMove || GetMoveState() == PEDMOVE_THROWN)
			SetMoveState(nextMove);
	} else if (GetPedState() != PED_FOLLOW_PATH && GetObjective() != OBJECTIVE_GOTO_CHAR_ON_FOOT &&
		m_nWaitState == WAITSTATE_FALSE)
		SetMoveState(nextMove);
	SetMoveAnim();
	return false;
}

void
CPed::SetFlee(const CVector2D &from, int time)
{
	if (GetFight(this)->GetFightMove().bCannotBeInterrupted)
		return;
	if (CTimer::GetTimeInMilliseconds() < m_nPedStateTimer || !IsPedInControl() || bKindaStayInSamePlace)
		return;
	if (GetPedState() != PED_FLEE_ENTITY) {
		SetStoredState();
		SetPedState(PED_FLEE_POS);
		SetMoveState(PEDMOVE_RUN);
		SetFleeFromPos(from);
	}
	bUsePedNodeSeek = true;
	ClearNextPathNode();
	m_fleeTimer = CTimer::GetTimeInMilliseconds() + time;
	float angleToFace = CGeneral::GetRadianAngleBetweenPoints(GetPosition().x, GetPosition().y, from.x, from.y);
	m_fRotationDest = CGeneral::LimitRadianAngle(angleToFace);
	if (m_fRotationCur + PI < m_fRotationDest)
		m_fRotationDest -= 2 * PI;
	else if (m_fRotationCur - PI > m_fRotationDest)
		m_fRotationDest += 2 * PI;
}

void
CPed::SetFlee(CEntity *fleeFrom, int time)
{
	if (GetFight(this)->GetFightMove().bCannotBeInterrupted)
		return;
	if (!IsPedInControl() || bKindaStayInSamePlace || !fleeFrom)
		return;
	SetStoredState();
	SetMoveState(PEDMOVE_RUN);
	SetPedState(PED_FLEE_ENTITY);
	bUsePedNodeSeek = true;
	SetFleeFrom(fleeFrom);
	if (time > 0)
		m_fleeTimer = CTimer::GetTimeInMilliseconds() + time;
	else
		m_fleeTimer = 0;
	float angleToFace = CGeneral::GetRadianAngleBetweenPoints(
		GetPosition().x, GetPosition().y, fleeFrom->GetPosition().x, fleeFrom->GetPosition().y);
	m_fRotationDest = CGeneral::LimitRadianAngle(angleToFace);
	if (m_fRotationCur + PI < m_fRotationDest)
		m_fRotationDest -= 2 * PI;
	else if (m_fRotationCur - PI > m_fRotationDest)
		m_fRotationDest += 2 * PI;
}

void
CPed::ClearFlee()
{
	RestorePreviousState();
	bUsePedNodeSeek = false;
	m_chatTimer = 0;
	m_fleeTimer = 0;
}

void
CPed::Flee()
{
	if (CTimer::GetTimeInMilliseconds() > m_fleeTimer && m_fleeTimer) {
		bool mayFinishFleeing = true;
		if (GetPedState() == PED_FLEE_ENTITY) {
			if (sq(GetPosition().x - ms_vec2DFleePosition.x) + sq(GetPosition().y - ms_vec2DFleePosition.y) < sq(30.0f))
				mayFinishFleeing = false;
		}
		if (mayFinishFleeing) {
			bMakeFleeScream = false;
			eMoveState moveState = m_nMoveState;
			ClearFlee();
			if (GetObjective() == OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE ||
				GetObjective() == OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS) {
				bBeingChasedByPolice = false;
				RestorePreviousObjective();
			}
			if ((GetPedState() == PED_IDLE || GetPedState() == PED_WANDER_PATH) && CGeneral::GetRandomNumber() & 1) {
				if (moveState > PEDMOVE_WALK)
					SetWaitState(WAITSTATE_FINISH_FLEE, NULL);
				else
					SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, NULL);
			}
			return;
		}
		m_fleeTimer = CTimer::GetTimeInMilliseconds() + 5000;
	}
	if (bMakeFleeScream && !((CTimer::GetFrameCounter() + m_randomSeed) & 7)) {
		Say(SOUND_PED_FLEE_SPRINT);
		bMakeFleeScream = false;
	}
	if (bUsePedNodeSeek) {
		uint8 nextDirection = 0;
		uint8 curDirectionShouldBe = 9; // means not defined yet
		if (m_nPedStateTimer < CTimer::GetTimeInMilliseconds() &&
			m_collidingThingTimer < CTimer::GetTimeInMilliseconds()) {
			if (HasNextPathNode() && CTimer::GetTimeInMilliseconds() > m_chatTimer) {
				curDirectionShouldBe = CGeneral::GetNodeHeadingFromVector(
					GetPosition().x - ms_vec2DFleePosition.x, GetPosition().y - ms_vec2DFleePosition.y);
				if (m_nPathDir < curDirectionShouldBe)
					m_nPathDir += 8;
				uint8 dirDiff = m_nPathDir - curDirectionShouldBe;
				if (dirDiff > 2 && dirDiff < 6) {
					SetLastPathNodeFromNext();
					ClearNextPathNode();
				}
			}
			if (HasNextPathNode()) {
				SetSeekPosFromNextPathNode(0.0f);
				if (GetMoveState() == PEDMOVE_RUN)
					bIsRunning = true;
				eMoveState moveState = GetMoveState();
				if (Seek()) {
					unk_218e38(NULL);
					SetLastPathNodeFromNext();
					ClearNextPathNode();
				}
				bIsRunning = false;
				SetMoveState(moveState);
			}
		}
		if (!HasNextPathNode()) {
			if (curDirectionShouldBe == 9)
				curDirectionShouldBe = CGeneral::GetNodeHeadingFromVector(
					GetPosition().x - ms_vec2DFleePosition.x, GetPosition().y - ms_vec2DFleePosition.y);
			if (!FindNextWanderNode(curDirectionShouldBe, &nextDirection,
					((CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_pedStatType == PEDSTAT_SKATER)) {
				SetIdle();
				return;
			}
			if (curDirectionShouldBe < nextDirection)
				curDirectionShouldBe += 8;
			if (IsNextPathNodeOther(NULL) || nextDirection == curDirectionShouldBe - 4) {
				bUsePedNodeSeek = false;
				SetMoveState(PEDMOVE_RUN);
				Flee();
			} else {
				m_nPathDir = nextDirection;
				m_chatTimer = CTimer::GetTimeInMilliseconds() + 2000;
			}
		}
		return;
	}
	if ((GetPedState() == PED_FLEE_ENTITY || GetPedState() == PED_ON_FIRE) &&
		m_nPedStateTimer < CTimer::GetTimeInMilliseconds()) {
		m_fRotationDest = CGeneral::LimitRadianAngle(CGeneral::GetRadianAngleBetweenPoints(
			GetPosition().x, GetPosition().y, ms_vec2DFleePosition.x, ms_vec2DFleePosition.y));
		if (m_fRotationCur + PI < m_fRotationDest)
			m_fRotationDest -= TWOPI;
		else if (m_fRotationCur - PI > m_fRotationDest)
			m_fRotationDest += TWOPI;
	}
	if (m_collidingThingTimer <= CTimer::GetTimeInMilliseconds())
		return;
	if (!m_collidingEntityWhileFleeing)
		return;
	float mult = (m_collidingThingTimer - CTimer::GetTimeInMilliseconds()) * 2.0f / 2500.0f;
	if (mult > 1.5f) {
		m_fRotationDest = CGeneral::LimitRadianAngle(
			CGeneral::GetRadianAngleBetweenPoints(m_vecDamageNormal.x, m_vecDamageNormal.y, 0.0f, 0.0f));
	} else {
		float angleToFleeEntity = CGeneral::GetRadianAngleBetweenPoints(GetPosition().x, GetPosition().y,
			m_collidingEntityWhileFleeing->GetPosition().x, m_collidingEntityWhileFleeing->GetPosition().y);
		angleToFleeEntity = CGeneral::LimitRadianAngle(angleToFleeEntity);
		float angleToFleeCollidingThing =
			CGeneral::GetRadianAngleBetweenPoints(m_vecDamageNormal.x, m_vecDamageNormal.y, 0.0f, 0.0f);
		angleToFleeCollidingThing = CGeneral::LimitRadianAngle(angleToFleeCollidingThing);
		if (angleToFleeEntity + PI < angleToFleeCollidingThing)
			angleToFleeCollidingThing -= TWOPI;
		else if (angleToFleeEntity - PI > angleToFleeCollidingThing)
			angleToFleeCollidingThing += TWOPI;
		if (mult > 1.0f) {
			mult = (mult - 1.0f) * 2.0f;
			m_fRotationDest = mult * angleToFleeCollidingThing + (1.0f - mult) * angleToFleeEntity;
		} else {
			float angleToFleeBoth = (angleToFleeCollidingThing + angleToFleeEntity) * 0.5f;
			if (m_fRotationDest + PI < angleToFleeBoth)
				angleToFleeBoth -= TWOPI;
			else if (m_fRotationDest - PI > angleToFleeBoth)
				angleToFleeBoth += TWOPI;
			m_fRotationDest = mult * angleToFleeBoth + (1.0f - mult) * m_fRotationDest;
		}
	}
	m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
	if (m_fRotationCur + PI < m_fRotationDest)
		m_fRotationDest -= TWOPI;
	else if (m_fRotationCur - PI > m_fRotationDest)
		m_fRotationDest += TWOPI;
}

bool
CPed::SetWanderPath(int8 pathStateDest)
{
	uint8 nextPathState;
	if (GetPedState() == PED_FIGHT)
		return false;
	if (IsPlayer())
		return false;
	if (!IsPedInControl()) {
		m_nPathDir = pathStateDest;
		bStartWanderPathOnFoot = true;
		return false;
	}
	if (bKindaStayInSamePlace) {
		if (m_nPedType == PEDTYPE_COP || CharCreatedBy != RANDOM_CHAR ||
			GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT) {
			SetIdle();
			return false;
		}
		bKindaStayInSamePlace = false;
	}
	m_nPathDir = pathStateDest;
	if (pathStateDest == 0)
		pathStateDest = CGeneral::GetRandomNumberInRange(1, 7);
	if (!FindNextWanderNode(m_nPathDir, &nextPathState,
			((CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_pedStatType == PEDSTAT_SKATER)) {
		SetIdle();
		return false;
	}
	while (!HasNextPathNode()) {
		m_nPathDir++;
		m_nPathDir %= 8;
		if (m_nPathDir == pathStateDest) {
			ClearAll();
			SetIdle();
			return false;
		}
		if (!FindNextWanderNode(m_nPathDir, &nextPathState,
				((CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_pedStatType == PEDSTAT_SKATER)) {
			SetIdle();
			return false;
		}
	}
	if (((CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_pedStatType == PEDSTAT_SKATER) {
		CVector pos;
		m_pNextPathNode->GetPosition(pos);
		if (!CPopulation::IsSkateable(pos))
			SetIdle();
	}
	m_nPathDir = nextPathState;
	SetPedState(PED_WANDER_PATH);
	SetMoveState(PEDMOVE_WALK);
	bIsRunning = false;
	return true;
}

void
CPed::WanderPath()
{
	if (!HasNextPathNode()) {
		SetIdle();
		return;
	}
	if (m_nWaitState == WAITSTATE_FALSE) {
		if (GetMoveState() == PEDMOVE_STILL || GetMoveState() == PEDMOVE_NONE)
			SetMoveState(PEDMOVE_WALK);
	}
	SetSeekPosFromNextPathNode(1.0f);
	if (!Seek())
		return;
	uint8 randVal = (m_randomSeed + 3 * CTimer::GetFrameCounter()) % 100;
	uint8 dirWeWouldntPrefer;
	int8 dir = m_nPathDir;
	if (dir > 3)
		dirWeWouldntPrefer = dir - 4;
	else
		dirWeWouldntPrefer = dir + 4;
	uint8 dirToSet = 9; // means undefined
	uint8 tryCount = 0;
	if (randVal > 90) {
		m_nPathDir -= 2;
		if (m_nPathDir < 0)
			m_nPathDir += 8;
	} else if (randVal > 80) {
		m_nPathDir += 2;
		m_nPathDir %= 8;
	}
	unk_218e38(NULL);
	SetLastPathNodeFromNext();
	FindNextWanderNode(m_nPathDir, &dirToSet,
		((CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_pedStatType == PEDSTAT_SKATER);
	if (((CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_pedStatType == PEDSTAT_SKATER &&
		HasNextPathNode()) {
		CVector pos;
		GetNextPathNodePos(pos);
		if (!CPopulation::IsSkateable(pos))
			ClearNextPathNode();
	}
	while (!HasNextPathNode()) {
		tryCount++;
		m_nPathDir++;
		m_nPathDir %= 8;
		if (tryCount > 7) {
			ClearAll();
			SetIdle();
			Error(
				"Can't find valid path node, SetWanderPath, Ped.cpp.  No nodes within 100m of %.2f, %.2f, %.2f.  Ped was %s",
				GetPosition().x, GetPosition().y, GetPosition().z,
				CharCreatedBy == MISSION_CHAR ? "mission ped" : "random ped");
			return;
		}
		FindNextWanderNode(m_nPathDir, &dirToSet,
			((CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_pedStatType == PEDSTAT_SKATER);
		if (HasNextPathNode() && dirToSet != dirWeWouldntPrefer) {
			unk_218e40(NULL);
			ClearNextPathNode();
		}
		if (((CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_pedStatType == PEDSTAT_SKATER &&
			HasNextPathNode()) {
			CVector pos;
			GetNextPathNodePos(pos);
			if (!CPopulation::IsSkateable(pos))
				ClearNextPathNode();
		}
	}
	m_nPathDir = dirToSet;
	if (!IsNextPathNodeOther(NULL)) {
		if (NextPathNodeHasTrafficLight())
			SetWaitState(WAITSTATE_TRAFFIC_LIGHTS, NULL);
		else if (NextPathNodeCrossesRoad())
			SetWaitState(WAITSTATE_CROSS_ROAD, NULL);
	} else {
		SetNextPathNode(NULL);
		SetWaitState(WAITSTATE_DOUBLEBACK, NULL);
		Say(SOUND_PED_WAIT_DOUBLEBACK);
	}
}

void
CPed::Avoid()
{
	if (gbPathSeekForAll || UsesPathSeek())
		return;
	if (m_pedStats->m_temper > m_pedStats->m_fear && m_pedStats->m_temper > 50)
		return;
	if (CTimer::GetTimeInMilliseconds() > m_nPedStateTimer) {
		if (GetMoveState() != PEDMOVE_STILL && GetMoveState() != PEDMOVE_NONE) {
			CPed *nearestPed = m_nearPeds[0];
			if (nearestPed && nearestPed->GetPedState() != PED_DEAD && nearestPed != GetSeekTarget() &&
				nearestPed != m_pedInObjective) {
				if (CPedType::GetAvoid(m_nPedType) & CPedType::GetFlag(nearestPed->m_nPedType)) {
					CVector2D forward(0.0f, 0.0f), distToPed(0.0f, 0.0f);
					forward.x = -Sin(m_fRotationCur * 0.9999956f); // degrees and back in Vice City
					forward.y = Cos(m_fRotationCur * 0.9999956f);
					forward.Normalise();
					distToPed = CVector2D(nearestPed->GetMatrix().px, nearestPed->GetMatrix().py) -
						CVector2D(GetMatrix().px + forward.x * 1.25f, GetMatrix().py + forward.y * 1.25f);
					if (distToPed.Magnitude() <= 1.0f && OurPedCanSeeThisOne((CEntity *)nearestPed)) {
						m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 500 +
							(m_randomSeed + 3 * CTimer::GetFrameCounter()) % 1000 / 5;
						m_fRotationDest += DEGTORAD(45.0f);
						if (!bIsLooking) {
							SetLookFlag(nearestPed, false);
							SetLookTimer(CGeneral::GetRandomNumberInRange(500, 800));
						}
					}
				}
			}
		}
	}
}

CVector *
CPed::SeekFollowingPath()
{
	static CVector vecNextPathNode;
	if (gbPathSeekForAll) {
		CPedSeek *seek = &m_seek;
		if (seek->IsFinished())
			return NULL;
		vecNextPathNode = seek->GetPos();
		return &vecNextPathNode;
	}
	if (m_nCurPathNodeId < m_nNumPathNodes && m_nNumPathNodes != 0) {
		vecNextPathNode = m_pathNodesToGo[m_nCurPathNodeId]->GetPosition();
		CVector2D dist(vecNextPathNode.x - GetPosition().x, vecNextPathNode.y - GetPosition().y);
		if (dist.Magnitude() < m_distanceToCountSeekDone) {
			m_nCurPathNodeId++;
			if (m_nCurPathNodeId < m_nNumPathNodes)
				m_pCurPathNode = m_pathNodesToGo[m_nCurPathNodeId];
		}
		if (m_nCurPathNodeId != m_nNumPathNodes)
			return &vecNextPathNode;
	}
	bFollowsWayOnGrid = false;
	return NULL;
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline const CVector &
FollowPathPosition(CEntity *targetEnt, const CVector &dest)
{
	if (targetEnt && targetEnt->GetType() == ENTITY_TYPE_PED)
		return targetEnt->GetPosition();
	return dest;
}

bool
CPed::SetFollowPath(
	const CVector &dest, float abortDist, eMoveState moveState, CEntity *walkAroundEnt, CEntity *targetEnt, int32 time)
{
	SetDistanceToCountSeekDone(0.5f);
	if (GetPedState() == PED_FOLLOW_PATH) {
		bool changed = false;
		if (walkAroundEnt && walkAroundEnt != GetFollowPathWalkAroundEnt())
			changed = true;
		else if (!walkAroundEnt && GetFollowPathWalkAroundEnt())
			changed = true;
		else if (targetEnt && targetEnt != m_followPathTargetEnt)
			changed = true;
		else if (!targetEnt && m_followPathTargetEnt)
			changed = true;
		else if (targetEnt && GetPedState() != PED_SEEK_POS) {
			if ((targetEnt->GetPosition() - GetFollowPathDestPos()).MagnitudeSqr() > 1.0f)
				changed = true;
		} else if (!walkAroundEnt && !targetEnt) {
			if ((dest - GetFollowPathDestPos()).MagnitudeSqr() > 1.0f)
				changed = true;
		}
		if (!changed)
			return false;
	}
	if (bFollowsWayOnGrid)
		ClearFollowPath();
	SetPathNodeTimer(CTimer::GetTimeInMilliseconds() + time);
	SetFollowPathWalkAroundEnt(walkAroundEnt);
	if (m_followPathTargetEnt)
		m_followPathTargetEnt->CleanUpOldReference(&m_followPathTargetEnt);
	m_followPathTargetEnt = targetEnt;
	if (m_followPathTargetEnt)
		m_followPathTargetEnt->RegisterReference(&m_followPathTargetEnt);
	SetFollowPathDestPos(FollowPathPosition(targetEnt, dest));
	if (targetEnt && GetPedState() == PED_SEEK_POS)
		SetFollowPathDestPos(GetSeekPos());
	SetFollowPathAbortDist(abortDist > 0.0f ? abortDist : 20.0f);
	m_followPathMoveState = moveState == PEDMOVE_RUN || moveState == PEDMOVE_WALK ? moveState : PEDMOVE_WALK;
	if (!GetFollowPathWalkAroundEnt())
		return SetFollowPathStatic();
	if (UsesPathSeek() && !GetFollowPathWalkAroundEnt()->IsBuilding() && !GetFollowPathWalkAroundEnt()->Is5())
		return true;
	if (UsesFollowPathSeek())
		return true;
	return SetFollowPathDynamic();
}

// The direction of the way between two points as a number from 0 to 7
// The third parameter is not used
bool
IsWayClear(const CVector &from, const CVector &to, sSeekWayHit *hit)
{
	CVector dir = from - to;
	dir *= 1.0f / __builtin_sqrtf(dir.MagnitudeSqr()); // not used
	//! GUESS: unused, inferred from the size of the frame
	CVector unused;
	CSeekTargetPoint start, end;
	start.SetPosition(from);
	end.SetPosition(to);
	CSeekWay way(0.3f);
	way.SetEnds(&start, &end);
	return way.GetHit(way.m_radius)->IsFree();
}

static inline bool
IsWithinAbortDist(CPed *ped, const CVector &a, const CVector &b) // name ours
{
	return (a - b).MagnitudeSqr() < ped->GetFollowPathAbortDist() * ped->GetFollowPathAbortDist();
}

bool
CPed::SetFollowPathStatic()
{
	ClearFollowPath();
	int16 numNodes = 0;
	CPathNode *node[1];
	int16 *pNumNodes;
	CPathNode **nodes;
	int32 maxNodes;
	sSeekWayHit hit;
	if (gbPathSeekForAll) {
		pNumNodes = &numNodes;
		nodes = node;
		maxNodes = 1;
	} else {
		pNumNodes = &m_nNumPathNodes;
		nodes = m_pathNodesToGo;
		maxNodes = ARRAY_SIZE(m_pathNodesToGo);
	}
	// nested: gives the bool of the original
	if ((GetPosition() - GetFollowPathDestPos()).MagnitudeSqr() < GetFollowPathAbortDist() * GetFollowPathAbortDist())
		if (IsWayClear(GetPosition(), GetFollowPathDestPos(), &hit)) {
			RestorePreviousState();
			if (GetObjective() == OBJECTIVE_NONE) {
				if (m_followPathMoveState == PEDMOVE_RUN)
					SetObjective(OBJECTIVE_RUN_TO_AREA, CVector(GetFollowPathDestPos()));
				else
					SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, CVector(GetFollowPathDestPos()));
			}
			SetPedState(PED_NONE);
			return true;
		}
	if (!gbPathSeekForAll) {
		gpThePaths->DoPathSearch(PATH_PED, CVector(GetPosition()), -1, CVector(GetFollowPathDestPos()), nodes,
			pNumNodes, maxNodes, NULL, NULL, 999999.9f, -1, CharCreatedBy == MISSION_CHAR);
		if (*pNumNodes == 0) {
			RestorePreviousState();
			if (GetObjective() == OBJECTIVE_NONE) {
				if (m_followPathMoveState == PEDMOVE_RUN)
					SetObjective(OBJECTIVE_RUN_TO_AREA, CVector(GetFollowPathDestPos()));
				else
					SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, CVector(GetFollowPathDestPos()));
			}
			SetPedState(PED_NONE);
			return true;
		}
		if (*pNumNodes > 0 && nodes[0] != m_pCurPathNode) {
			for (int i = 0; i < maxNodes - 1; i++)
				nodes[i] = nodes[i + 1];
			(*pNumNodes)--;
		}
	}
	int i;
	if (!UsesFollowPathSeek())
		for (i = 0; i < *pNumNodes; i++) {
			const CVector &nodePos = nodes[i]->GetPosition();
			const CVector &destPos = GetFollowPathDestPos();
			if (IsWithinAbortDist(this, nodePos, destPos) && IsWayClear(nodePos, destPos, &hit)) {
				*pNumNodes = i + 1;
				break;
			}
		}
	m_nCurPathNodeId = 0;
	if (m_pCurPathNode) {
		for (i = 0; i < *pNumNodes; i++) {
			if (nodes[i] == m_pCurPathNode) {
				m_nCurPathNodeId = i;
				break;
			}
		}
	}
	m_pCurPathNode = nodes[m_nCurPathNodeId];
	PedState lastState = m_nLastPedState;
	SetLastPedState(PED_NONE);
	SetStoredState();
	if (m_nLastPedState == PED_NONE)
		SetLastPedState(lastState);
	SetPedState(PED_FOLLOW_PATH);
	SetMoveState(m_followPathMoveState);
	return true;
}

static inline int32
WrapBoxCorner(int32 corner)
{
	return (corner + 4) % 4;
}

// name ours
//! GUESS: the two values written back to where they came from leave no instructions, but the order and the registers of
//! the original need them there; what stood in these places is not known
static inline void
AddFollowPathNode(CPed *ped, CVector pos)
{
	CPathNode *node = &ped->m_pathNodeObjPool[ped->m_nNumPathNodes];
	float px = pos.x, py = pos.y, pz = pos.z;
	int32 x = px * 8.0f, y = py * 8.0f;
#ifndef LCS_PC
	CEntity *ent = ped->m_followPathTargetEnt;
	ped->m_followPathTargetEnt = ent;
#endif
	node->x = x;
#ifndef LCS_PC
	int32 xy = *(int32 *)node;
	*(int32 *)node = xy;
#endif
	node->y = y;
	if (pz < 0.0f)
		node->z = (int8)(pz + 100.0f);
	else
		node->z = (int8)pz;
	ped->m_pathNodesToGo[ped->m_nNumPathNodes] = node;
	ped->m_nNumPathNodes++;
}

bool
CPed::SetFollowPathDynamic()
{
	enum { BEHIND_THE_PLANE = -1, ON_THE_PLANE = 0, FRONT_OF_PLANE = 1 };

	int32 i;
	CVector colBoxMin = CVector(-0.35f, -0.35f, 0.0f) + GetFollowPathWalkAroundEnt()->GetColModel()->boundingBox.min;
	CVector colBoxMax = CVector(0.35f, 0.35f, 0.0f) + GetFollowPathWalkAroundEnt()->GetColModel()->boundingBox.max;
	//! GUESS: not used, inferred from the order of the stack slots; names and formulas are ours
	float width = colBoxMax.x - colBoxMin.x;
	float length = colBoxMax.y - colBoxMin.y;
	float height = colBoxMax.z - colBoxMin.z;

	CVector colCornerOffsets[4] = { // bottom left, bottom right, top right, top left
		CVector(colBoxMin.x, colBoxMin.y, 0.0f), CVector(colBoxMax.x, colBoxMin.y, 0.0f),
		CVector(colBoxMax.x, colBoxMax.y, 0.0f), CVector(colBoxMin.x, colBoxMax.y, 0.0f)
	};
	if (GetFollowPathWalkAroundEnt()->IsVehicle() && ((CVehicle *)GetFollowPathWalkAroundEnt())->IsUpsideDown()) {
		CVector swap = colCornerOffsets[1];
		colCornerOffsets[1] = colCornerOffsets[0];
		colCornerOffsets[0] = swap;
		swap = colCornerOffsets[3];
		colCornerOffsets[3] = colCornerOffsets[2];
		colCornerOffsets[2] = swap;
	}

	CMatrix &entMat = GetFollowPathWalkAroundEnt()->GetMatrix();
	CVector colCornerPos[4]; // in the world, same order
	for (i = 0; i < 4; i++) {
		colCornerPos[i] = entMat * colCornerOffsets[i];
		colCornerPos[i].z = GetPosition().z;
		//! GUESS: not used, as width above
		float distToCorner = Sqrt(SQR(colCornerPos[i].x - GetPosition().x) + SQR(colCornerPos[i].y - GetPosition().y));
	}

	// planes of the four sides
	float planeDist[4];
	CVector planeNormal[4];
	CVector prevCorner = colCornerPos[3];
	for (i = 0; i < 4; i++) {
		const CVector &corner = colCornerPos[i];
		CVector side = corner - prevCorner;
		side.Normalise();
		planeNormal[i] = CVector(side.y, -side.x, 0.0f);
		planeDist[i] = -DotProduct(prevCorner, planeNormal[i]);
		prevCorner = corner;
	}

	bool outsideOfOnePlane = false;
	CVector startPos = GetPosition();
	CVector targetPos;
	targetPos = GetFollowPathDestPos();
	{
		CVector dirToGo = targetPos - startPos;
		dirToGo.Normalise();
		CVector lineStart = startPos;
		for (i = 0; i < 4; i++) {
			int32 startStatus, targetStatus;

			float startDist = DotProduct(planeNormal[i], startPos) + planeDist[i];
			if (startDist <= 0.1f) {
				if (startDist < -0.1f)
					startStatus = BEHIND_THE_PLANE;
				else
					startStatus = ON_THE_PLANE;
			} else
				startStatus = FRONT_OF_PLANE;

			float targetDist = DotProduct(planeNormal[i], targetPos) + planeDist[i];
			if (targetDist <= 0.1f) {
				if (targetDist < -0.1f)
					targetStatus = BEHIND_THE_PLANE;
				else
					targetStatus = ON_THE_PLANE;
			} else
				targetStatus = FRONT_OF_PLANE;

			if (startStatus != BEHIND_THE_PLANE && targetStatus != BEHIND_THE_PLANE) {
				outsideOfOnePlane = true;
				if (startStatus == ON_THE_PLANE)
					startPos += (0.1f - startDist) * planeNormal[i];
				if (targetStatus == ON_THE_PLANE)
					targetPos += (0.1f - targetDist) * planeNormal[i];
			} else if (startStatus == BEHIND_THE_PLANE && targetStatus == FRONT_OF_PLANE) {
				targetPos = lineStart +
					(-(DotProduct(planeNormal[i], lineStart) + planeDist[i]) / DotProduct(planeNormal[i], dirToGo)) *
						dirToGo;
			} else if (startStatus == FRONT_OF_PLANE && targetStatus == BEHIND_THE_PLANE) {
				startPos = lineStart +
					(-(DotProduct(planeNormal[i], lineStart) + planeDist[i]) / DotProduct(planeNormal[i], dirToGo)) *
						dirToGo;
			}
		}
	}

	if (!outsideOfOnePlane) {
		// the line crosses the box or lies in it: use the sphere around it
		CVector avgOfColPoints(0.0f, 0.0f, 0.0f);
		for (i = 0; i < 4; i++)
			avgOfColPoints += colCornerPos[i];
		avgOfColPoints *= 1.0f / 4.0f;

		float radiusSqr = 0.0f;
		for (i = 0; i < 4; i++) {
			float cornerDist = (colCornerPos[i] - avgOfColPoints).MagnitudeSqr();
			if (cornerDist > radiusSqr)
				radiusSqr = cornerDist;
		}

		CColSphere sphere;
		radiusSqr = Sqrt(radiusSqr);
		sphere.Set(radiusSqr * 1.1f, avgOfColPoints, 0, 0);
		CVector dirToDest = GetFollowPathDestPos() - GetPosition();
		dirToDest.z = 0.0f;
		if (dirToDest.Magnitude() == 0.0f)
			return false;
		dirToDest.Normalise();
		if (sphere.IntersectRay(CVector(GetPosition()), dirToDest, startPos, targetPos) == 0) {
			SetPathNodeTimer(0);
			if (GetPedState() == PED_FOLLOW_PATH)
				RestorePreviousState();
			return false;
		}
	}

	int32 planeInFront = -1; // the last plane that the line enters
	int32 planeBehind = -1;  // the last plane that it leaves
	CVector lineStart = startPos;
	CVector dirToGo = targetPos - startPos;
	dirToGo.Normalise();
	for (i = 0; i < 4; i++) {
		float targetDist = DotProduct(planeNormal[i], targetPos) + planeDist[i];
		float startDist = DotProduct(planeNormal[i], startPos) + planeDist[i];

		if (startDist > 0.0f && targetDist < 0.0f) {
			startPos = lineStart +
				(-(planeDist[i] + DotProduct(planeNormal[i], lineStart)) / DotProduct(planeNormal[i], dirToGo)) *
					dirToGo;
			planeInFront = i;
		} else if (startDist < 0.0f && targetDist > 0.0f) {
			targetPos = lineStart +
				(-(planeDist[i] + DotProduct(planeNormal[i], lineStart)) / DotProduct(planeNormal[i], dirToGo)) *
					dirToGo;
			planeBehind = i;
		}
	}

	if (planeBehind < 0 || planeInFront < 0) {
		SetPathNodeTimer(0);
		if (GetPedState() == PED_FOLLOW_PATH)
			RestorePreviousState();
		return false;
	}

	int32 behindCorner2 = WrapBoxCorner(planeBehind - 1);
	int32 behindCorner1 = WrapBoxCorner(planeBehind);
	int32 frontCorner1 = WrapBoxCorner(planeInFront - 1);
	int32 frontCorner2 = WrapBoxCorner(planeInFront);

	// the two ways round
	CVector destsVariant1[5];
	int32 numDestsVariant1 = 0;
	destsVariant1[numDestsVariant1++] = GetPosition();
	destsVariant1[numDestsVariant1++] = colCornerPos[frontCorner1];
	int32 corner1 = frontCorner1;
	while (corner1 != behindCorner1) {
		corner1 = (corner1 + 3) % 4;
		destsVariant1[numDestsVariant1] = colCornerPos[corner1];
		numDestsVariant1++;
	}
	destsVariant1[numDestsVariant1] = GetFollowPathDestPos();
	numDestsVariant1++;

	CVector destsVariant2[5];
	int32 numDestsVariant2 = 0;
	destsVariant2[numDestsVariant2++] = GetPosition();
	destsVariant2[numDestsVariant2++] = colCornerPos[frontCorner2];
	int32 corner2 = frontCorner2;
	while (corner2 != behindCorner2) {
		corner2 = (corner2 + 5) % 4;
		destsVariant2[numDestsVariant2] = colCornerPos[corner2];
		numDestsVariant2++;
	}
	destsVariant2[numDestsVariant2] = GetFollowPathDestPos();
	numDestsVariant2++;

	CVector avgOfColPoints(0.0f, 0.0f, 0.0f);
	for (int32 i = 0; i < 4; i++)
		avgOfColPoints += colCornerPos[i];
	avgOfColPoints *= 1.0f / 4.0f;

	CEntity *foundEnt1 = NULL;
	bool dests1isOk = true;
	int32 nodeToStopDestsVar1 = numDestsVariant1;
	{
		CVector prevDest = destsVariant1[0];
		for (i = 1; i < numDestsVariant1; i++) {
			const CVector &dest = destsVariant1[i];
			CVector routeNormalHalf = dest - prevDest;
			routeNormalHalf.z = 0.0f;
			routeNormalHalf.Normalise();
			routeNormalHalf = CVector(routeNormalHalf.y * 0.5f, -(routeNormalHalf.x * 0.5f), 0.0f);
			if (DotProduct(routeNormalHalf, dest - avgOfColPoints) < 0.0f) {
				routeNormalHalf.x = -routeNormalHalf.x;
				routeNormalHalf.y = -routeNormalHalf.y;
				routeNormalHalf.z = -routeNormalHalf.z;
			}

			CVector shiftedStart = prevDest + routeNormalHalf;
			CVector shiftedEnd = dest + routeNormalHalf;
			CColPoint foundCol;
			if (CWorld::ProcessLineOfSight(
					prevDest, dest, foundCol, foundEnt1, true, true, true, true, false, false, false, false, false) ||
				CWorld::ProcessLineOfSight(shiftedStart, shiftedEnd, foundCol, foundEnt1, true, true, true, true, false,
					false, false, false, false)) {
				if (foundEnt1 != GetFollowPathWalkAroundEnt() && foundEnt1 != this && foundEnt1 != GetSeekTarget()) {
					if (foundEnt1->GetType() != ENTITY_TYPE_PED || ((CPed *)foundEnt1)->GetPedState() == PED_IDLE) {
						nodeToStopDestsVar1 = i;
						dests1isOk = false;
						break;
					}
					CVector dir = dest - prevDest;
					if (DotProduct(dir, foundEnt1->GetForward()) < 0.0f) {
						nodeToStopDestsVar1 = i;
						dests1isOk = false;
						break;
					}
					if (((CPed *)foundEnt1)->m_pedInObjective == this) {
						nodeToStopDestsVar1 = i;
						dests1isOk = false;
						break;
					}
				} else {
					foundEnt1 = NULL;
				}
			}
			prevDest = dest;
		}
	}

	CEntity *foundEnt2 = NULL;
	bool dests2isOk = true;
	int32 nodeToStopDestsVar2 = numDestsVariant2;
	{
		CVector prevDest = destsVariant2[0];
		for (i = 1; i < numDestsVariant2; i++) {
			const CVector &dest = destsVariant2[i];
			CVector routeNormalHalf = dest - prevDest;
			routeNormalHalf.z = 0.0f;
			routeNormalHalf.Normalise();
			routeNormalHalf = CVector(routeNormalHalf.y * 0.5f, -(routeNormalHalf.x * 0.5f), 0.0f);
			if (DotProduct(routeNormalHalf, dest - avgOfColPoints) < 0.0f) {
				routeNormalHalf.x = -routeNormalHalf.x;
				routeNormalHalf.y = -routeNormalHalf.y;
				routeNormalHalf.z = -routeNormalHalf.z;
			}

			CVector shiftedStart = prevDest + routeNormalHalf;
			CVector shiftedEnd = dest + routeNormalHalf;
			CColPoint foundCol;
			if (CWorld::ProcessLineOfSight(
					prevDest, dest, foundCol, foundEnt2, true, true, true, true, false, false, false, false, false) ||
				CWorld::ProcessLineOfSight(shiftedStart, shiftedEnd, foundCol, foundEnt2, true, true, true, true, false,
					false, false, false, false)) {
				if (foundEnt2 != GetFollowPathWalkAroundEnt() && foundEnt2 != this && foundEnt2 != GetSeekTarget()) {
					if (foundEnt2->GetType() != ENTITY_TYPE_PED || ((CPed *)foundEnt2)->GetPedState() == PED_IDLE) {
						nodeToStopDestsVar2 = i;
						dests2isOk = false;
						break;
					}
					CVector dir = dest - prevDest;
					if (DotProduct(dir, foundEnt2->GetForward()) < 0.0f ||
						((CPed *)foundEnt2)->m_pedInObjective == this) {
						nodeToStopDestsVar2 = i;
						dests2isOk = false;
						break;
					}
				} else {
					foundEnt2 = NULL;
				}
			}
			prevDest = dest;
		}
	}

	float totalLengthVar1 = 0.0f;
	for (i = 0; i < numDestsVariant1 - 1; i++)
		totalLengthVar1 += (destsVariant1[i + 1] - destsVariant1[i]).Magnitude();

	float totalLengthVar2 = 0.0f;
	for (i = 0; i < numDestsVariant2 - 1; i++)
		totalLengthVar2 += (destsVariant2[i + 1] - destsVariant2[i]).Magnitude();

	int32 variantToUse;
	if (dests1isOk && dests2isOk) {
		if (totalLengthVar1 < totalLengthVar2)
			variantToUse = 1;
		else
			variantToUse = 2;
	} else if (dests1isOk) {
		variantToUse = 1;
	} else if (dests2isOk) {
		variantToUse = 2;
	} else if (nodeToStopDestsVar1 == 1 && nodeToStopDestsVar2 > 1) {
		variantToUse = 2;
	} else if (nodeToStopDestsVar1 > 1 && nodeToStopDestsVar2 == 1) {
		variantToUse = 1;
	} else if (foundEnt1 == foundEnt2) {
		if (totalLengthVar1 < totalLengthVar2)
			variantToUse = 1;
		else
			variantToUse = 2;
	} else {
		if (foundEnt1->GetColModel()->boundingSphere.radius < foundEnt2->GetColModel()->boundingSphere.radius)
			variantToUse = 1;
		else
			variantToUse = 2;
	}

	if (!gbPathSeekForAll) {
		if (variantToUse == 1) {
			ClearFollowPath();
			for (i = 1; i < numDestsVariant1 - 1; i++) {
				AddFollowPathNode(this, destsVariant1[i]);
			}
		} else if (variantToUse == 2) {
			ClearFollowPath();
			for (i = 1; i < numDestsVariant2 - 1; i++) {
				AddFollowPathNode(this, destsVariant2[i]);
			}
		}
	}

	if (IsFollowPathFinished()) {
		SetPathNodeTimer(0);
		if (GetPedState() == PED_FOLLOW_PATH)
			RestorePreviousState();
		return false;
	}

	PedState oldLastState = m_nLastPedState;
	SetLastPedState(PED_NONE);
	SetStoredState();
	if (m_nLastPedState == PED_NONE)
		SetLastPedState(oldLastState);
	SetPedState(PED_FOLLOW_PATH);
	SetMoveState(m_followPathMoveState);
	return true;
}

void
CPed::ClearFollowPath() // 0x1E8538
{
	for (int32 i = 0; i < 8; i++)
		m_pathNodesToGo[i] = nil;
	m_nNumPathNodes = 0;
	m_nCurPathNodeId = 0;
}

void
CPed::FollowPath()
{
	if ((GetPathNodeTimer() && CTimer::GetTimeInMilliseconds() > GetPathNodeTimer()) || IsFollowPathFinished()) {
		RestorePreviousState();
		ClearFollowPath();
		SetPathNodeTimer(0);
		return;
	}
	SetSeekPosFromFollowPathNode();
	SetFollowPathReached();
	if (Seek() && IsFollowPathFinished()) {
		RestorePreviousState();
		ClearFollowPath();
		int32 time = GetPathNodeTimer() - CTimer::GetTimeInMilliseconds();
		SetFollowPath(GetFollowPathDestPos(), GetFollowPathAbortDist(), m_followPathMoveState,
			GetFollowPathWalkAroundEnt(), m_followPathTargetEnt, time);
	}
}

void
CPed::SetEvasiveStep(CPhysical *reason, uint8 animType)
{
	AnimationId stepAnim;
	if (GetPedState() == PED_STEP_AWAY || bKindaStayInSamePlace || m_attachedTo || GetPedState() == PED_FIGHT ||
		!IsPedInControl() || ((IsPlayer() || !bRespondsToThreats) && animType == 0))
		return;
	float angleToFace = CGeneral::GetRadianAngleBetweenPoints(
		reason->GetPosition().x, reason->GetPosition().y, GetPosition().x, GetPosition().y);
	angleToFace = CGeneral::LimitRadianAngle(angleToFace);
	m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
	bool vehPressedHorn = false;
	float neededTurn = Abs(angleToFace - m_fRotationCur);
	if (neededTurn > PI)
		neededTurn = TWOPI - neededTurn;
	if (reason->GetType() == ENTITY_TYPE_VEHICLE && ((CVehicle *)reason)->m_vehType == VEHICLE_TYPE_CAR) {
		CVehicle *veh = (CVehicle *)reason;
		if (veh->m_nCarHornTimer != 0) {
			vehPressedHorn = true;
			if (!IsPlayer())
				animType = 1;
		}
	}
	if (neededTurn > HALFPI) {
		if (reason->GetModelIndex() != (uint32)MI_RCBANDIT && !vehPressedHorn && animType == 0)
			return;
	}
	{
		SetLookFlag(reason, true);
		if (!(CGeneral::GetRandomNumber() & 1) || reason->GetModelIndex() == (uint32)MI_RCBANDIT || animType != 0) {
			float dangerDirection =
				CGeneral::GetRadianAngleBetweenPoints(reason->m_vecMoveSpeed.x, reason->m_vecMoveSpeed.y, 0.0f, 0.0f);
			angleToFace += PI;
			if (angleToFace > PI)
				angleToFace -= TWOPI;
			float dangerZone = CGeneral::LimitRadianAngle(angleToFace - dangerDirection);
			if (dangerZone > 0.0f)
				angleToFace = dangerDirection - HALFPI;
			else
				angleToFace = dangerDirection + HALFPI;
			stepAnim = ANIM_STD_NUM;
			if (animType == 0 || animType == 1)
				stepAnim = ANIM_STD_EVADE_STEP;
			else if (animType == 2)
				stepAnim = ANIM_STD_HANDSCOWER;
			if (GetAnimAssociation((RslElementGroup *)m_rslObject, stepAnim))
				return;
			CAnimBlendAssociation *stepAssoc =
				BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, stepAnim, 8.0f);
			stepAssoc->flags &= ~ASSOC_DELETEFADEDOUT;
			stepAssoc->SetFinishCallback(PedEvadeCB, this);
		} else {
			if (GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_HAILTAXI))
				return;
			CAnimBlendAssociation *stepAssoc =
				BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HAILTAXI, 8.0f);
			stepAssoc->flags &= ~ASSOC_DELETEFADEDOUT;
			stepAssoc->SetFinishCallback(PedEvadeCB, this);
		}
		if (animType == 0)
			Say(SOUND_PED_EVADE);
		m_fRotationCur = CGeneral::LimitRadianAngle(angleToFace);
		ClearAimFlag();
		PedState lastState = m_nLastPedState;
		SetLastPedState(PED_NONE);
		SetStoredState();
		if (m_nLastPedState == PED_NONE)
			SetLastPedState(lastState);
		SetPedState(PED_STEP_AWAY);
	}
}

void
CPed::SetEvasiveDive(CPhysical *reason, uint8 onlyRandomJump)
{
	if (GetPedState() == PED_FIGHT || bKindaStayInSamePlace || m_attachedTo || !IsPedInControl() || !bRespondsToThreats)
		return;
	bool handsUp = false;
	float angleToFace = m_fRotationCur;
	CVehicle *veh = (CVehicle *)reason;
	if (reason->GetType() == ENTITY_TYPE_VEHICLE && veh->m_vehType == VEHICLE_TYPE_CAR && veh->m_nCarHornTimer != 0) {
		if (!IsPlayer())
			onlyRandomJump = true;
	}
	if (!onlyRandomJump) {
		if (IsPlayer()) {
			((CPlayerPed *)this)->m_nEvadeAmount = 5;
			((CPlayerPed *)this)->m_pEvadingFrom = reason;
			if (reason)
				reason->RegisterReference((CEntity **)&((CPlayerPed *)this)->m_pEvadingFrom);
			return;
		}
		angleToFace = CGeneral::GetRadianAngleBetweenPoints(
			reason->GetPosition().x, reason->GetPosition().y, GetPosition().x, GetPosition().y);
		angleToFace = CGeneral::LimitRadianAngle(angleToFace);
		m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
		float neededTurn = Abs(angleToFace - m_fRotationCur);
		if (neededTurn > PI)
			neededTurn = TWOPI - neededTurn;
		if (neededTurn > HALFPI) {
			if (CGeneral::GetRandomNumber() & 7)
				return;
		} else if (CGeneral::GetRandomNumber() & 1)
			handsUp = true;
		angleToFace += HALFPI;
		if (CGeneral::GetRandomNumber() & 1)
			angleToFace -= PI;
		Say(SOUND_PED_EVADE);
	} else if (reason) {
		angleToFace =
			CGeneral::GetRadianAngleBetweenPoints(reason->m_vecMoveSpeed.x, reason->m_vecMoveSpeed.y, 0.0f, 0.0f);
		switch (m_nDiveAwaySide) {
		case 0: angleToFace += (CGeneral::GetRandomNumber() & 1) * PI + -HALFPI; break;
		case 1: angleToFace += -HALFPI; break;
		case 2: angleToFace += HALFPI; break;
		}
		angleToFace = CGeneral::LimitRadianAngle(angleToFace);
	}
	if (GetWeaponBit() &
		(WEAPONBIT(BRASSKNUCKLE) | WEAPONBIT(SCREWDRIVER) | WEAPONBIT(GOLFCLUB) | WEAPONBIT(NIGHTSTICK) |
			WEAPONBIT(KNIFE) | WEAPONBIT(BASEBALLBAT) | WEAPONBIT(HAMMER) | WEAPONBIT(CLEAVER) | WEAPONBIT(MACHETE) |
			WEAPONBIT(KATANA) | WEAPONBIT(CHAINSAW) | WEAPONBIT(GRENADE) | WEAPONBIT(DETONATOR_GRENADE) |
			WEAPONBIT(LANDMINE) | WEAPONBIT(NAVALMINE) | WEAPONBIT(TEARGAS) | WEAPONBIT(MOLOTOV) | WEAPONBIT(ROCKET) |
			WEAPONBIT(COLT45) | WEAPONBIT(PYTHON) | WEAPONBIT(SHOTGUN) | WEAPONBIT(SPAS12_SHOTGUN) |
			WEAPONBIT(STUBBY_SHOTGUN) | WEAPONBIT(UZI) | WEAPONBIT(MP5) | WEAPONBIT(M4) | WEAPONBIT(RUGER) |
			WEAPONBIT(FLAMETHROWER) | WEAPONBIT(M60) | WEAPONBIT(MINIGUN))) {
		CAnimBlendAssociation *attack1 = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_ATTACK_1);
		if (attack1)
			attack1->blendDelta = -1000.0f;
		CAnimBlendAssociation *attack2 = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_ATTACK_2);
		if (attack2)
			attack2->blendDelta = -1000.0f;
		CAnimBlendAssociation *extra1 = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_ATTACK_EXTRA1);
		if (extra1)
			extra1->blendDelta = -1000.0f;
		CAnimBlendAssociation *extra2 = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_ATTACK_EXTRA2);
		if (extra2)
			extra2->blendDelta = -1000.0f;
	}
	if (handsUp || (!IsPlayer() && m_pedStats->m_flags & STAT_NO_DIVE)) {
		m_fRotationCur = angleToFace;
		ClearLookFlag();
		ClearAimFlag();
		SetLookFlag(reason, true);
		if (GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_HANDSUP))
			return;
		CAnimBlendAssociation *animAssoc =
			BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HANDSUP, 8.0f);
		animAssoc->flags &= ~ASSOC_DELETEFADEDOUT;
		animAssoc->SetFinishCallback(PedEvadeCB, this);
		PedState lastState = m_nLastPedState;
		SetLastPedState(PED_NONE);
		SetStoredState();
		if (m_nLastPedState == PED_NONE)
			SetLastPedState(lastState);
		SetPedState(PED_STEP_AWAY);
	} else {
		m_fRotationCur = angleToFace;
		ClearLookFlag();
		ClearAimFlag();
		SetStoredState();
		SetPedState(PED_DIVE_AWAY);
		CAnimBlendAssociation *animAssoc =
			BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_EVADE_DIVE, 8.0f);
		animAssoc->SetFinishCallback(PedEvadeCB, this);
	}
	if (reason->IsVehicle() && m_nPedType == PEDTYPE_COP) {
		if (veh->pDriver && veh->pDriver->IsPlayer()) {
			CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.RegisterCrime_Immediately(
				CRIME_RECKLESS_DRIVING, GetPosition(), (uint32)this, false);
			CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.RegisterCrime_Immediately(
				CRIME_SPEEDING, GetPosition(), (uint32)this, false);
		}
	}
}

void
CPed::PedEvadeCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (animAssoc) {
		if (animAssoc->animId == ANIM_STD_EVADE_DIVE) {
			ped->bUpdateAnimHeading = true;
			ped->ClearLookFlag();
			if (ped->GetPedState() == PED_DIVE_AWAY) {
				ped->m_getUpTimer = CTimer::GetTimeInMilliseconds() + 1;
				ped->SetPedState(PED_FALL);
			}
			animAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
			animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		} else if (!(animAssoc->flags & ASSOC_FADEOUTWHENDONE)) {
			if (ped->GetPedState() != PED_ARRESTED) {
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
				if (animAssoc->blendDelta >= 0.0f)
					animAssoc->blendDelta = -4.0f;
				ped->ClearLookFlag();
				if (ped->GetPedState() == PED_DIVE_AWAY || ped->GetPedState() == PED_STEP_AWAY)
					ped->RestorePreviousState();
			}
		} else {
			ped->ClearLookFlag();
			if (ped->GetPedState() == PED_DIVE_AWAY || ped->GetPedState() == PED_STEP_AWAY)
				ped->RestorePreviousState();
		}
	} else {
		ped->ClearLookFlag();
		if (ped->GetPedState() == PED_DIVE_AWAY || ped->GetPedState() == PED_STEP_AWAY)
			ped->RestorePreviousState();
	}
}

bool
IsBlockingAnim(CAnimBlendAssociation *assoc) // 0x20A398, name ours
{
	return assoc && assoc->HasFlag(ASSOC_BLOCK);
}

CAnimBlendAssociation *
CPed::SetDie(AnimationId animId, float delta, float speed, int32 group)
{
	if (m_attachedTo &&
		(uint32)m_attachedTo->GetModelIndex() == (uint32)MI_MAVERICK_VC) // 214 in LCS; no model any more
		m_attachedTo = NULL;
	if (m_attractor)
		GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
	if (this == FindPlayerPed()) {
		if (!FindPlayerPed()->m_bCanBeDamaged)
			return NULL;
		if (!FindPlayerPed()->IsInState68()) {
			CVehicle *veh = FindPlayerVehicle();
			if (veh && !veh->bIsDrowning)
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_PED_CRUNCH, 1.0f);
		}
		Say(SOUND_PED_DAMAGE);
	}
	SetThreatEntity(NULL);
	if (GetPedState() != PED_DEAD && GetPedState() != PED_DIE) {
		CAnimBlendAssociation *dieAssoc = NULL;
		if (GetPedState() == PED_FALL || GetPedState() == PED_GETUP)
			delta *= 0.5f;
		SetStoredState();
		ClearAll();
		m_fHealth = 0.0f;
		bKeepsLooking = false;
		if (GetPedState() == PED_DRIVING) {
			if (!IsPlayer() && (!m_pMyVehicle || m_pMyVehicle->GetVehicleType() != VEHICLE_TYPE_BIKE))
				FlagToDestroyWhenNextProcessed();
		} else if (InVehicle()) {
			if (GetVehicleAnim())
				GetVehicleAnim()->blendDelta = -1000.0f;
		} else if (GetPedState() == PED_ENTER_CAR || GetPedState() == PED_CARJACK)
			QuitEnteringCar();
		if (GetIsInWater()) {
			group = ASSOCGRP_STD;
			animId = ANIM_STD_DROWN;
		}
		if (animId != ANIM_STD_NUM) {
			if (GetPedState() == PED_FIGHT) {
				switch (GetFight(this)->GetMove()) {
				case 5:
				case 95:
				case 98: dieAssoc = BlendAnimation(GetClump(), ASSOCGRP_FIGHT, ANIM_FIGHT_FLOOR_STILL, delta); break;
				}
			}
			if (!dieAssoc)
				dieAssoc = BlendAnimation(GetClump(), (AssocGroupId)group, animId, delta);
			if (speed > 0.0f)
				dieAssoc->speed = speed;
			uint32 running = dieAssoc->flags & ASSOC_RUNNING;
			dieAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
			if (running) {
				dieAssoc->SetFinishCallback(FinishDieAnimCB, this);
				bIsPedDieAnimPlaying = true;
			}
		} else
			bIsPedDieAnimPlaying = false;
		SetPedState(PED_DIE);
		if (!IsBlockingAnim(dieAssoc))
			Say(SOUND_PED_DEATH);
		if (m_nLastPedState == PED_ENTER_CAR || m_nLastPedState == PED_CARJACK)
			QuitEnteringCar();
		if (!InVehicle())
			StopNonPartialAnims();
		m_bloodyFootprintCountOrDeathTime = CTimer::GetTimeInMilliseconds();
		if (!CGame::nastyGame && animId == ANIM_STD_HIT_FLOOR) {
			if (dieAssoc) {
				dieAssoc->SetCurrentTime(dieAssoc->hierarchy->totalLength - 0.01f);
				dieAssoc->SetRun();
			}
		}
		return dieAssoc;
	}
	return NULL;
}

void
CPed::FinishDieAnimCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (ped->bIsPedDieAnimPlaying)
		ped->bIsPedDieAnimPlaying = false;
}

void
CPed::SetDead()
{
	if (!GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_DROWN)) {
		if (this == FindPlayerPed() && InVehicle() && m_pMyVehicle->m_vehType == VEHICLE_TYPE_HELI) {
			TheCamera.SetCamPositionForFixedMode(TheCamera.GetPosition(), CVector(0.0f, 0.0f, 0.0f));
			TheCamera.TakeControlNoEntity(m_pMyVehicle->GetPosition(), 1, 1);
		}
		bUsesCollision = false;
	}
	m_fHealth = 0.0f;
	if (InVehicle()) {
		bIsHidden = true;
		RemoveFromVehicle(PED_DEAD);
	} else if (m_pMyVehicle &&
		(GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER || GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER))
		QuitEnteringCar();
	SetPedState(PED_DEAD);
	SetVehicleAnim(NULL);
	m_pCollidingEntity = NULL;
	RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nModelId);
	CEventList::RegisterEvent(EVENT_INJURED_PED, EVENT_ENTITY_PED, this, NULL, 250);
	if (this != FindPlayerPed()) {
		RemoveWeaponAnims(0, -1000.0f);
		if (!bDoesNotDropWeapons) {
			if (!IsGangMember() ||
				CGeneral::GetRandomNumberInRange(0, 101) <
					(uint8)CGangs::GetGangInfo(m_nPedType - PEDTYPE_GANG1)->m_nDropWeaponChance)
				CreateDeadPedWeaponPickups();
		}
		CreateDeadPedMoney();
	}
	bKeepsLooking = false;
	m_currentWeapon = WEAPONTYPE_UNARMED;
	m_bloodyFootprintCountOrDeathTime = CTimer::GetTimeInMilliseconds();
	m_deadBleeding = false;
	m_nFootprintKind = 0;
	bVehExitWillBeInstant = false;
	CEventList::RegisterEvent(EVENT_DEAD_PED, EVENT_ENTITY_PED, this, NULL, 1000);
	DMAudio.StopMissionAudioOfPed(this);
}

void
CPed::SetChat(CEntity *chatWith, uint32 time)
{
	if (GetPedState() != PED_CHAT) {
		SetLastPedState(PED_NONE);
		SetStoredState();
	}
	SetPedState(PED_CHAT);
	SetMoveState(PEDMOVE_STILL);
	m_lookTimer = 0;
	SetLookFlag(chatWith, true, true);
	m_chatTimer = CTimer::GetTimeInMilliseconds() + time;
	m_lookTimer = CTimer::GetTimeInMilliseconds() + 3000;
}

void
CPed::Chat()
{
	// We're already looking to our partner
	if (bIsLooking && TurnBody())
		ClearLookFlag();
	if (!m_pLookTarget || !m_pLookTarget->IsPed()) {
		ClearChat();
		return;
	}
	CPed *partner = (CPed *)m_pLookTarget;
	if (partner->GetPedState() != PED_CHAT) {
		ClearChat();
		m_chatTimer = CTimer::GetTimeInMilliseconds() + 30000;
		if (partner->m_pedInObjective) {
			if (partner->GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT ||
				partner->GetObjective() == OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE)
				ReactToAttack(partner->m_pedInObjective);
		}
		return;
	}
	CAnimBlendAssociation *chatAssoc;
	if (bIsTalking) {
		if (CGeneral::GetRandomNumber() < 512) {
			chatAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_CHAT);
			if (chatAssoc) {
				chatAssoc->blendDelta = -4.0f;
				chatAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
			bIsTalking = false;
		} else
			Say(SOUND_PED_CHAT);
	} else {
		if (CGeneral::GetRandomNumber() < 20 &&
			!RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_IDLE)) {
			BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
		}
		if (!partner->bIsTalking &&
			!RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_IDLE)) {
			chatAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_CHAT, 4.0f);
			float chatTime = CGeneral::GetRandomNumberInRange(0.0f, 3.0f);
			chatAssoc->SetCurrentTime(chatTime);
			bIsTalking = true;
			Say(SOUND_PED_CHAT);
		}
	}
	if (m_chatTimer && CTimer::GetTimeInMilliseconds() > m_chatTimer) {
		ClearChat();
		m_chatTimer = CTimer::GetTimeInMilliseconds() + 30000;
	}
}

void
CPed::ClearChat()
{
	CAnimBlendAssociation *animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_CHAT);
	if (animAssoc) {
		animAssoc->blendDelta = -8.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
	bIsTalking = false;
	ClearLookFlag();
	RestorePreviousState();
	if (GetObjective() == OBJECTIVE_BUY_ICE_CREAM) {
		bBoughtIceCream = true;
		SetObjective(OBJECTIVE_NONE);
		SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
	}
}

bool
CPed::FacePhone()
{
	float currentRot = RADTODEG(m_fRotationCur);
	float phoneDir = atan2f(GetPosition().x - gPhoneInfo.m_aPhones[m_phoneId].m_vecPos.x,
		gPhoneInfo.m_aPhones[m_phoneId].m_vecPos.y - GetPosition().y);
	SetLookFlag(phoneDir, true, true);
	phoneDir = CGeneral::LimitAngle(phoneDir);
	m_moved = CVector2D(0.0f, 0.0f);
	if (currentRot + 180.0f < phoneDir)
		phoneDir -= 360.0f;
	else if (currentRot - 180.0f > phoneDir)
		phoneDir += 360.0f;
	float neededTurn = currentRot - phoneDir;
	if (Abs(neededTurn) > 0.75f) {
		currentRot -= neededTurn * 0.2f;
		m_fRotationCur = DEGTORAD(currentRot);
		return false;
	}
	SetIdle();
	ClearLookFlag();
	m_phoneTalkTimer = CTimer::GetTimeInMilliseconds() + 10000;
	return true;
}

bool
CPed::MakePhonecall()
{
	if (m_phoneTalkTimer < CTimer::GetTimeInMilliseconds()) {
		SetIdle();
		gPhoneInfo.m_aPhones[m_phoneId].m_nState = PHONE_STATE_FREE;
		m_phoneId = -1;
		return true;
	}
	return false;
}

void
StartTalkingOnMobileCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (ped->GetPedState() == PED_ANSWER_MOBILE)
		ped->BlendAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_PHONE_TALK, 4.0f);
}

void
FinishTalkingOnMobileCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (ped->m_storedWeapon != WEAPONTYPE_UNIDENTIFIED) {
		ped->RemoveWeaponModel(MI_MOBILE);
		ped->SetCurrentWeapon(ped->m_storedWeapon);
		ped->m_storedWeapon = WEAPONTYPE_UNIDENTIFIED;
	}
	ped->m_lookTimer = 0;
}

void
CPed::SetAnswerMobile()
{
	if (GetPedState() != PED_ANSWER_MOBILE && GetPedState() != PED_DIE && GetPedState() != PED_DEAD) {
		SetPedState(PED_ANSWER_MOBILE);
		RemoveWeaponAnims(GetWeapon()->m_eWeaponType, -4.0f);
		CAnimBlendAssociation *assoc =
			BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_PHONE_IN, 4.0f);
		assoc->SetFinishCallback(StartTalkingOnMobileCB, this);
		m_lookTimer = 0x7FFFFFFF;
		if (m_storedWeapon == WEAPONTYPE_UNIDENTIFIED)
			m_storedWeapon = GetWeapon()->m_eWeaponType;
		RemoveWeaponModel(-1);
	}
}

void
CPed::ClearAnswerMobile()
{
	if (m_nLastPedState == PED_ANSWER_MOBILE)
		SetLastPedState(PED_NONE);
	if (GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_PHONE_TALK)) {
		CAnimBlendAssociation *assoc =
			BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_PHONE_OUT, 8.0f);
		assoc->SetFinishCallback(FinishTalkingOnMobileCB, this);
	} else
		FinishTalkingOnMobileCB(NULL, this);
	if (GetPedState() == PED_ANSWER_MOBILE) {
		SetPedState(PED_IDLE);
		RestorePreviousState();
		SetVehicleAnim(NULL);
	}
}

void
CPed::AnswerMobile()
{
	if (!IsPedInControl())
		return;
	CAnimBlendAssociation *phoneInAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_PHONE_IN);
	CAnimBlendAssociation *phoneOutAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_PHONE_OUT);
	CAnimBlendAssociation *phoneTalkAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_PHONE_TALK);
	if (!phoneInAssoc && !phoneTalkAssoc && !phoneOutAssoc)
		BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_PHONE_TALK, 4.0f);
	else if (phoneInAssoc) {
		if (phoneInAssoc->currentTime >= 0.35f && !m_pWeaponModel)
			AddWeaponModel(MI_MOBILE);
	} else if (phoneOutAssoc) {
		if (phoneOutAssoc->currentTime >= 0.5f && phoneOutAssoc->currentTime - phoneOutAssoc->timeStep < 0.5f) {
			RemoveWeaponModel(MI_MOBILE);
			SetCurrentWeapon(m_storedWeapon);
			m_storedWeapon = WEAPONTYPE_UNIDENTIFIED;
		}
	}
}

void
CPed::Teleport(CVector pos)
{
	CWorld::Remove(this, 2);
	SetPosition(pos);
	bIsStanding = false;
	bIsStanding = true;
	m_nPedStateTimer = 0;
	CVector2D zero(0.0f, 0.0f);
	m_action.x = zero.x;
	m_action.y = zero.x;
	m_pDamageEntity = NULL;
	CWorld::Add(this);
}

void
CPed::SetSeekCar(CVehicle *car, uint32 doorNode)
{
	if (GetPedState() == PED_SEEK_CAR || !CanSetPedState() || GetPedState() == PED_DRIVING)
		return;
	if (GetFight(this)->GetFightMove().bCannotBeInterrupted)
		return;
	SetStoredState();
	SetSeekTarget(car);
	SetCarInObjective(car);
	SetMyVehicle(NULL);
	m_vehDoor = doorNode;
	SetDistanceToCountSeekDone(0.5f);
	SetPedState(PED_SEEK_CAR);
}

// GetCarDoorFlag with the windscreen (bikes) as well; name ours
inline uint8
GetGettingInDoorFlag(int32 door)
{
	switch (door) {
	case CAR_DOOR_LF:
	case CAR_WINDSCREEN: return CAR_DOOR_FLAG_LF;
	case CAR_DOOR_LR: return CAR_DOOR_FLAG_LR;
	case CAR_DOOR_RF: return CAR_DOOR_FLAG_RF;
	case CAR_DOOR_RR: return CAR_DOOR_FLAG_RR;
	default: return CAR_DOOR_FLAG_UNKNOWN;
	}
}

void
CPed::SeekCar()
{
	CVector dest(0.0f, 0.0f, 0.0f);
	CVehicle *vehToSeek = m_carInObjective;
	if (!vehToSeek) {
		RestorePreviousState();
		return;
	}
	CVector ourPos = GetPosition();
	CVector distance;
	if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
		if (m_carJackTimer > CTimer::GetTimeInMilliseconds()) {
			SetMoveState(PEDMOVE_STILL);
			return;
		}
		if (vehToSeek->GetModelIndex() == MI_COACH)
			GetNearestDoor(vehToSeek, dest);
		else if (vehToSeek->m_vehType == VEHICLE_TYPE_TRAIN) {
			if (vehToSeek->GetStatus() != STATUS_TRAIN_NOT_MOVING || !GetNearestTrainDoor(vehToSeek, dest)) {
				RestorePreviousObjective();
				RestorePreviousState();
				return;
			}
		} else {
			if (!GetNearestPassengerDoor(vehToSeek, dest)) {
				if (vehToSeek->GetNumPassengers() == vehToSeek->m_nNumMaxPassengers) {
					RestorePreviousObjective();
					RestorePreviousState();
				} else
					SetMoveState(PEDMOVE_STILL);
				bVehEnterDoorIsBlocked = true;
				return;
			}
			bVehEnterDoorIsBlocked = false;
		}
	} else if (vehToSeek->IsBikeType())
		GetNearestDoor(vehToSeek, dest);
	else if (m_vehDoor && GetObjective() != OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		if (IsRoomToBeCarJacked(vehToSeek)) {
			//! GUESS: unused, inferred from the size of the frame
			CVector unused;
			dest = GetPositionToOpenCarDoor(vehToSeek, m_vehDoor, this);
		} else if (m_nPedType == PEDTYPE_COP)
			dest = GetPositionToOpenCarDoor(vehToSeek, CAR_DOOR_RF, this);
		else
			SetMoveState(PEDMOVE_STILL);
	} else {
		GetNearestDoor(vehToSeek, dest);
		IsPlayer();
	}
	if (dest.x == 0.0f && dest.y == 0.0f) {
		if ((IsPlayer() || CharCreatedBy == MISSION_CHAR) && !vehToSeek->pDriver && vehToSeek->CanPedOpenLocks(this)) {
			dest = vehToSeek->GetPosition();
			if (bCollidedWithMyVehicle) {
				WarpPedIntoCar(vehToSeek);
				return;
			}
		} else {
			RestorePreviousState();
			if (IsPlayer())
				ClearObjective();
			else if (CharCreatedBy == RANDOM_CHAR)
				m_carJackTimer = CTimer::GetTimeInMilliseconds() + 30000;
			SetMoveState(PEDMOVE_STILL);
			if (IsPlayer())
				TheCamera.ClearPlayerWeaponMode();
			CCarCtrl::RemoveFromInterestingVehicleList(vehToSeek);
			return;
		}
	}
	bool foundBetterPosToSeek;
	if (TheCamera.m_WideScreenOn)
		foundBetterPosToSeek = PossiblyFindBetterPosToSeekCar(&dest, vehToSeek);
	else
		foundBetterPosToSeek = false;
	SetSeekPos(dest);
	{
		CVector offset, unused2;
		CVector seek = GetSeekPos();
		RslV3Sub(&offset, &seek, &ourPos);
		distance = offset;
	}
	float distSq = distance.MagnitudeSqr();
	if (bIsRunning ||
		vehToSeek->pDriver && distSq > sq(2.0f) &&
			(Abs(vehToSeek->GetMoveSpeed().x) > 0.01f || Abs(vehToSeek->GetMoveSpeed().y) > 0.01f))
		SetMoveState(PEDMOVE_RUN);
	else if (distSq < sq(2.0f))
		SetMoveState(PEDMOVE_WALK);
	if (distSq < 1.0f) {
		if (distSq < 2.0f * vehToSeek->GetColModel()->boundingBox.max.x)
			bCanPedEnterSeekedCar = true;
	} else
		bCanPedEnterSeekedCar = false;
	if (vehToSeek->m_nGettingInFlags & GetGettingInDoorFlag(m_vehDoor))
		bVehEnterDoorIsBlocked = true;
	else
		bVehEnterDoorIsBlocked = false;
	if (Seek() && !foundBetterPosToSeek && dest.z < GetPosition().z + 1.6f && dest.z > GetPosition().z - 0.7f) {
		m_fRotationCur = m_fRotationDest;
		if (bVehEnterDoorIsBlocked) {
			SetMoveState(PEDMOVE_STILL);
			return;
		}
		vehToSeek->SetIsStatic(false);
		if (GetObjective() == OBJECTIVE_SOLICIT_VEHICLE)
			SetSolicit(1000);
		else if (GetObjective() == OBJECTIVE_BUY_ICE_CREAM)
			SetBuyIceCream();
		else if (vehToSeek->m_nNumGettingIn < vehToSeek->m_nNumMaxPassengers + 1 && vehToSeek->CanPedEnterCar()) {
			switch (vehToSeek->GetStatus()) {
			case STATUS_PLAYER:
			case STATUS_SIMPLE:
			case STATUS_PHYSICS:
			case STATUS_PLAYER_DISABLED:
				if (vehToSeek->GetVehicleType() == VEHICLE_TYPE_BIKE ||
					vehToSeek->GetVehicleType() == VEHICLE_TYPE_BICYCLE) {
					if ((!m_leader || m_leader != vehToSeek->pDriver) &&
						((GetVehDoor() == CAR_DOOR_LF || GetVehDoor() == CAR_DOOR_RF ||
							 GetVehDoor() == CAR_WINDSCREEN) &&
								vehToSeek->pDriver ||
							(GetVehDoor() == CAR_DOOR_LR || GetVehDoor() == CAR_DOOR_RR) && vehToSeek->GetPassenger(0)))
						SetCarJack(vehToSeek);
					else
						SetEnterCar(vehToSeek, m_vehDoor);
				} else {
					bool carJack = false; // name ours
					if (!vehToSeek->bIsBus && (!m_leader || m_leader != vehToSeek->pDriver) &&
						(m_vehDoor == CAR_DOOR_LF && vehToSeek->pDriver ||
							m_vehDoor == CAR_DOOR_RF &&
								(vehToSeek->GetPassenger(0) ||
									vehToSeek->pHandling->ModelFlags & HANDLING_MIDDLE_SEAT && vehToSeek->pDriver) ||
							m_vehDoor == CAR_DOOR_LR && vehToSeek->GetPassenger(1) ||
							m_vehDoor == CAR_DOOR_RR && vehToSeek->GetPassenger(2)))
						carJack = true;
					if (m_vehDoor == CAR_DOOR_RF && GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER &&
						!vehToSeek->GetPassenger(0)) {
						// the driver moves over
						CPed *driver = vehToSeek->pDriver;
						if (driver && driver->bMovesOverWhenJacked) {
							driver->SetPedState(PED_PASSENGER);
							carJack = true;
							vehToSeek->SetDriverPointer(NULL);
							vehToSeek->SetPassenger(0, driver);
						}
					}
					if (carJack) {
						SetCarJack(vehToSeek);
						if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER && vehToSeek->pDriver &&
							m_vehDoor != CAR_DOOR_LF)
							vehToSeek->pDriver->bFleeAfterExitingCar = true;
					} else
						SetEnterCar(vehToSeek, m_vehDoor);
				}
				break;
			case STATUS_ABANDONED:
				if (vehToSeek->GetVehicleType() == VEHICLE_TYPE_BIKE ||
					vehToSeek->GetVehicleType() == VEHICLE_TYPE_BICYCLE ||
					vehToSeek->GetVehicleType() == VEHICLE_TYPE_JETSKI) {
					if ((GetVehDoor() == CAR_DOOR_LR || GetVehDoor() == CAR_DOOR_RR) && vehToSeek->GetPassenger(0)) {
						if (vehToSeek->GetPassenger(0)->bDontDragMeOutCar ||
							vehToSeek->GetPassenger(0)->bStayInCarOnJack) {
							if (IsPlayer())
								SetEnterCar(vehToSeek, m_vehDoor);
						} else
							SetCarJack(vehToSeek);
					} else
						SetEnterCar(vehToSeek, m_vehDoor);
				} else if (m_vehDoor == CAR_DOOR_RF && vehToSeek->GetPassenger(0)) {
					if (vehToSeek->GetPassenger(0)->bDontDragMeOutCar || vehToSeek->GetPassenger(0)->bStayInCarOnJack) {
						if (IsPlayer())
							SetEnterCar(vehToSeek, m_vehDoor);
					} else
						SetCarJack(vehToSeek);
				} else
					SetEnterCar(vehToSeek, m_vehDoor);
				break;
			case STATUS_WRECKED: SetIdle(); break;
			}
		} else
			RestorePreviousState();
	}
}

bool
CPed::CheckForExplosions(CVector2D &area)
{
	int event = 0;
	if (CEventList::FindClosestEvent(EVENT_EXPLOSION, GetPosition(), &event)) {
		area = CVector2D(gaEvent[event].posn.x, gaEvent[event].posn.y);
		int32 ref = gaEvent[event].entityRef;
		eEventEntity type = gaEvent[event].entityType;
		CEntity *actualEntity = NULL;
		switch (type) {
		case EVENT_ENTITY_PED: actualEntity = CPools::GetPed(ref); break;
		case EVENT_ENTITY_VEHICLE: actualEntity = CPools::GetVehicle(ref); break;
		case EVENT_ENTITY_OBJECT: actualEntity = CPools::GetObject(ref); break;
		default: break;
		}
		if (actualEntity) {
			m_pEventEntity = actualEntity;
			m_pEventEntity->RegisterReference((CEntity **)&m_pEventEntity);
			bGonnaInvestigateEvent = true;
		} else
			bGonnaInvestigateEvent = false;
		CEventList::ClearEvent(event);
		return true;
	} else if (CEventList::FindClosestEvent(EVENT_FIRE, GetPosition(), &event)) {
		area = CVector2D(gaEvent[event].posn.x, gaEvent[event].posn.y);
		CEventList::ClearEvent(event);
		bGonnaInvestigateEvent = false;
		return true;
	}
	bGonnaInvestigateEvent = false;
	return false;
}

CPed *
CPed::CheckForGunShots()
{
	int event = 0;
	if (CEventList::FindClosestEvent(EVENT_GUNSHOT, GetPosition(), &event)) {
		int32 type = gaEvent[event].entityType;
		int32 ref = gaEvent[event].entityRef;
		if (type == EVENT_ENTITY_PED) {
			bGonnaInvestigateEvent = false;
			return CPools::GetPed(ref);
		}
	}
	bGonnaInvestigateEvent = false;
	return nil;
}

CPed *
CPed::CheckForDeadPeds()
{
	int event = 0;
	if (CEventList::FindClosestEvent(EVENT_DEAD_PED, GetPosition(), &event)) {
		int32 type = gaEvent[event].entityType;
		int32 ref = gaEvent[event].entityRef;
		if (type == EVENT_ENTITY_PED) {
			bGonnaInvestigateEvent = true;
			return CPools::GetPed(ref);
		}
	}
	bGonnaInvestigateEvent = false;
	return nil;
}

bool
CPed::IsPlayer() const
{
	return m_nPedType == PEDTYPE_PLAYER1;
}

bool
CPed::IsGangMember() const
{
	if (m_nPedType >= PEDTYPE_GANG1)
		if (m_nPedType <= PEDTYPE_GANG9)
			return true;
	return false;
}

bool
IsPedPointerValid(CPed *pPed)
{
	if (!IsPedPointerValid_NotInWorld(pPed))
		return false;
	if (pPed->InVehicle() && pPed->m_pMyVehicle)
		return IsEntityPointerValid(pPed->m_pMyVehicle);
	return pPed->m_entryInfoList.first || pPed == FindPlayerPed();
}

bool
IsPedPointerValid_NotInWorld(CPed *ped)
{
	if (ped == nil)
		return false;
	return (uint32)(CPools::GetPedPool()->GetIndex(ped) >> 8) < NUMPEDS;
}

bool
CPed::IsPointerValid()
{
	int32 pedIndex = CPools::GetPedPool()->GetIndex(this) >> 8;
	if (pedIndex < 0 || pedIndex >= 70)
		return false;
	if (m_entryInfoList.first == nil && this != FindPlayerPed())
		return false;
	return true;
}

void
CPed::SetPedPositionInCar()
{
	bool notYet = false;
	if (bChangedSeat) {
		if (m_pMyVehicle->IsBikeType()) {
			if (GetAnimAssociation((RslElementGroup *)m_rslObject, m_pMyVehicle->GetJumpOnAnim(true)) ||
				GetAnimAssociation((RslElementGroup *)m_rslObject, m_pMyVehicle->GetJumpOnAnim(false)) ||
				GetAnimAssociation(GetClump(), ANIM_BIKE_KICK)) {
				LineUpPedWithCar(LINE_UP_TO_CAR_START);
				return;
			}
			bChangedSeat = false;
		} else {
			if (GetAnimAssociation(GetClump(), ANIM_STD_CAR_GET_IN_LHS) ||
				GetAnimAssociation(GetClump(), ANIM_STD_CAR_GET_IN_LO_LHS) ||
				GetAnimAssociation(GetClump(), ANIM_STD_CAR_CLOSE_DOOR_LHS) ||
				GetAnimAssociation(GetClump(), ANIM_STD_CAR_CLOSE_DOOR_RHS) ||
				GetAnimAssociation(GetClump(), ANIM_STD_CAR_CLOSE_DOOR_LO_LHS) ||
				GetAnimAssociation(GetClump(), ANIM_STD_CAR_SHUFFLE_RHS) ||
				GetAnimAssociation(GetClump(), ANIM_STD_CAR_SHUFFLE_LO_RHS) ||
				GetAnimAssociation(GetClump(), ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS) ||
				GetAnimAssociation(GetClump(), ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS) ||
				GetAnimAssociation(GetClump(), ANIM_STD_VAN_GET_IN_REAR_LHS) ||
				GetAnimAssociation(GetClump(), ANIM_STD_VAN_GET_IN_REAR_RHS) ||
				GetAnimAssociation(GetClump(), ANIM_STD_COACH_GET_IN_LHS) ||
				GetAnimAssociation(GetClump(), ANIM_STD_COACH_GET_IN_RHS) ||
				(GetAnimAssociation(GetClump(), ANIM_STD_CAR_JUMP_IN_LO_LHS), true))
				notYet = true;
		}
		if (notYet) {
			LineUpPedWithCar(LINE_UP_TO_CAR_START);
			bChangedSeat = false;
			return;
		}
	}
	CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(m_pMyVehicle->GetModelIndex());
	CVector seatPos;
	CVector offset;
	CMatrix newMat(m_pMyVehicle->GetMatrix());
	CMatrix tempMat;
	if (this == m_pMyVehicle->pDriver) {
		seatPos = vehModel->GetFrontSeatPosn();
		AdjustFrontSeatPosition(seatPos);
		if (m_pMyVehicle->m_vehType != VEHICLE_TYPE_BOAT && m_pMyVehicle->m_vehType != VEHICLE_TYPE_BIKE &&
			m_pMyVehicle->m_vehType != VEHICLE_TYPE_JETSKI)
			seatPos.x = -seatPos.x;
		if (m_pMyVehicle->bIsBus)
			seatPos.y += 1.0f;
	} else if (this == m_pMyVehicle->GetPassenger(0)) {
		if (m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_BIKE || m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_QUAD)
			seatPos = vehModel->m_positions[CAR_POS_BACKSEAT];
		else
			seatPos = vehModel->GetFrontSeatPosn();
	} else if (this == m_pMyVehicle->GetPassenger(1)) {
		seatPos = vehModel->m_positions[CAR_POS_BACKSEAT];
		seatPos.x = -seatPos.x;
	} else if (this == m_pMyVehicle->GetPassenger(2)) {
		seatPos = vehModel->m_positions[CAR_POS_BACKSEAT];
	} else {
		seatPos = vehModel->GetFrontSeatPosn();
	}
	if (m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_BIKE || m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_BICYCLE) {
		((CBike *)m_pMyVehicle)->CalculateLeanMatrix();
		newMat = ((CBike *)m_pMyVehicle)->m_leanMatrix;
	}
	if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_JETSKI)
		newMat = newMat * CMatrix(RslNodeGetMatrix(((CBoat *)m_pMyVehicle)->m_aBoatNodes[BOAT_MOVING]), false);
	offset = Multiply3x3(newMat, seatPos);
	newMat.px += offset.x;
	newMat.py += offset.y;
	newMat.pz += offset.z;
	tempMat.SetUnity();
	if ((m_pMyVehicle->GetModelIndex() == MI_HERMES || m_pMyVehicle->GetModelIndex() == MI_CUBAN) && bAimsFromVehicle)
		newMat.pz += 0.2f;
	if (m_pMyVehicle->GetModelIndex() == MI_PEREN && bAimsFromVehicle &&
		(this == m_pMyVehicle->GetPassenger(1) || this == m_pMyVehicle->GetPassenger(2)))
		newMat.pz += 0.12f;
	if (m_pMyVehicle->bIsVan) {
		if (this == m_pMyVehicle->GetPassenger(1)) {
			m_fRotationCur = m_pMyVehicle->GetForward().Heading() - HALFPI;
			tempMat.SetTranslate(0.0f, 0.0f, 0.0f);
			tempMat.RotateZ(-HALFPI);
			tempMat.Translate(0.0f, 0.6f, 0.0f);
			newMat *= tempMat;
		} else if (this == m_pMyVehicle->GetPassenger(2)) {
			m_fRotationCur = m_pMyVehicle->GetForward().Heading() + HALFPI;
			tempMat.SetTranslate(0.0f, 0.0f, 0.0f);
			tempMat.RotateZ(HALFPI);
			newMat *= tempMat;
		} else {
			m_fRotationCur = m_pMyVehicle->GetForward().Heading();
		}
	} else {
		m_fRotationCur = m_pMyVehicle->GetForward().Heading();
	}
	GetMatrix() = newMat;
}

void
CPed::LookForSexyPeds()
{
	int32 i = 0;

	if ((!IsPedInControl() && GetPedState() != PED_DRIVING) || m_lookTimer >= CTimer::GetTimeInMilliseconds() ||
		m_nPedType != PEDTYPE_CIVMALE)
		return;
	for (; i < m_numNearPeds; i++) {
		if (CanSeeEntity(m_nearPeds[i], DEGTORAD(60.0f))) {
			CPed *ped = m_nearPeds[i];
			bool sexy = false;
			CVector dist = GetPosition() - ped->GetPosition();
			if (dist.Magnitude() < 10.0f && ped->m_pedStats->m_sexiness > m_pedStats->m_sexiness &&
				ped->m_nPedType == PEDTYPE_CIVFEMALE)
				sexy = true;
			if (sexy) {
				SetLookFlag(m_nearPeds[i], false);
				m_lookTimer = CTimer::GetTimeInMilliseconds() + 4000;
				Say(SOUND_PED_CHAT_SEXY_MALE);
				return;
			}
		}
	}
	m_lookTimer = CTimer::GetTimeInMilliseconds() + 10000;
}

void
CPed::LookForSexyCars()
{
	if (!IsPedInControl() && GetPedState() != PED_DRIVING)
		return;
	int32 foundVehId = 0;
	uint32 bestPriceYet = 0;
	if (m_lookTimer < CTimer::GetTimeInMilliseconds()) {
		CEntity *vehicles[8];
		int16 lastVehicle;
		CWorld::FindObjectsInRange(
			CVector(GetPosition()), 10.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
		for (int16 vehId = 0; vehId < lastVehicle; vehId++) {
			CVehicle *veh = (CVehicle *)vehicles[vehId];
			if (veh != m_pMyVehicle && veh->pHandling->nMonetaryValue > bestPriceYet) {
				bestPriceYet = veh->pHandling->nMonetaryValue;
				foundVehId = vehId;
			}
		}
		if (lastVehicle > 0 && bestPriceYet > 40000)
			SetLookFlag(vehicles[foundVehId], false);
		m_lookTimer = CTimer::GetTimeInMilliseconds() + 10000;
	}
}

bool
CPed::LookForInterestingNodes()
{
	CEntity *entity;
	CPtrNode *node;
	C2dEffect *effect;
	CBaseModelInfo *model;
	bool found;
	int32 numEffects;

	if ((m_randomSeed + CTimer::GetFrameCounter()) & 7)
		return false;
	if (CTimer::GetTimeInMilliseconds() <= m_chatTimer)
		return false;
	uint32 randVal = (uint8)CGeneral::GetRandomNumber();
	effect = NULL;
	found = false;
	entity = NULL;
	int32 minX = Max(GetSectorIndexX(GetPosition().x - 15.0f), 0);
	int32 maxX = Min(GetSectorIndexX(GetPosition().x + 15.0f), NUMSECTORS_X);
	int32 minY = Max(GetSectorIndexY(GetPosition().y - 15.0f), 0);
	int32 maxY = Min(GetSectorIndexY(GetPosition().y + 15.0f), NUMSECTORS_Y);
	for (int32 curY = minY; curY <= maxY && !found; curY++) {
		for (int32 curX = minX; curX <= maxX && !found; curX++) {
			float maxDistSq = sq(8.0f);
			CSector *sector = CWorld::GetSector(curX, curY);
			node = sector->m_lists[ENTITYLIST_VEHICLES].first;
			while (node && !found) {
				entity = (CEntity *)node->item;
				node = node->next;
				model = CModelInfo::GetModelInfo(entity->GetModelIndex());
				numEffects = model->GetNum2dEffects();
				if (numEffects)
					for (int16 e = 0; e < numEffects; e++) {
						effect = model->Get2dEffect(e);
						if (effect->type == EFFECT_ATTRACTOR && effect->attractor.probability >= randVal) {
							float distSq = (entity->GetMatrix() * effect->pos - GetPosition()).MagnitudeSqr();
							if (distSq < maxDistSq) {
								found = true;
								break;
							}
						}
					}
			}
			node = sector->m_lists[ENTITYLIST_OBJECTS].first;
			while (node && !found) {
				entity = (CEntity *)node->item;
				node = node->next;
				model = CModelInfo::GetModelInfo(entity->GetModelIndex());
				numEffects = model->GetNum2dEffects();
				if (numEffects)
					for (int16 e = 0; e < numEffects; e++) {
						effect = model->Get2dEffect(e);
						if (effect->type == EFFECT_ATTRACTOR && effect->attractor.probability >= randVal) {
							float distSq = (entity->GetMatrix() * effect->pos - GetPosition()).MagnitudeSqr();
							if (distSq < maxDistSq) {
								found = true;
								break;
							}
						}
					}
			}
			node = sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP].first;
			while (node && !found) {
				entity = (CEntity *)node->item;
				node = node->next;
				model = CModelInfo::GetModelInfo(entity->GetModelIndex());
				numEffects = model->GetNum2dEffects();
				if (numEffects)
					for (int16 e = 0; e < numEffects; e++) {
						effect = model->Get2dEffect(e);
						if (effect->type == EFFECT_ATTRACTOR && effect->attractor.probability >= randVal) {
							float distSq = (entity->GetMatrix() * effect->pos - GetPosition()).MagnitudeSqr();
							if (distSq < maxDistSq) {
								found = true;
								break;
							}
						}
					}
			}
			node = sector->m_lists[ENTITYLIST_BUILDINGS].first;
			while (node && !found) {
				entity = (CEntity *)node->item;
				node = node->next;
				model = CModelInfo::GetModelInfo(entity->GetModelIndex());
				numEffects = model->GetNum2dEffects();
				if (numEffects)
					for (int16 e = 0; e < numEffects; e++) {
						effect = model->Get2dEffect(e);
						if (effect->type == EFFECT_ATTRACTOR && effect->attractor.probability >= randVal) {
							float distSq = (entity->GetMatrix() * effect->pos - GetPosition()).MagnitudeSqr();
							if (distSq < maxDistSq) {
								found = true;
								break;
							}
						}
					}
			}
		}
	}
	if (found) {
		CVector dir = entity->GetMatrix() * CVector(effect->attractor.dir) - entity->GetPosition();
		float angleToFace = CGeneral::GetRadianAngleBetweenPoints(dir.x, dir.y, 0.0f, 0.0f);
		if ((uint8)CGeneral::GetRandomNumber() > m_randomSeed) {
			CVector2D effectPos = CVector2D(entity->GetMatrix() * effect->pos);
			switch (effect->attractor.type) {
			case ATTRACTORTYPE_ICECREAM:
				SetInvestigateEvent(EVENT_ICECREAM, effectPos, 0.1f, 15000, angleToFace);
				break;
			case ATTRACTORTYPE_STARE:
				SetInvestigateEvent(EVENT_SHOPSTALL, effectPos, 1.0f,
					CGeneral::GetRandomNumberInRange(8000, 10 * effect->attractor.probability + 8500), angleToFace);
				break;
			case 2: // or another value above 1
			default: break;
			}
			return true;
		}
		m_chatTimer = CTimer::GetTimeInMilliseconds() + 2000;
		SetLookFlag(angleToFace, true);
		SetLookTimer(1000);
	}
	return false;
}

void
RemoveAnimsFromAnimationBlock(RslElementGroup *group, const char *name)
{
	CAnimBlock *block = CAnimManager::Instance()->GetAnimationBlock(name);
	for (CAnimBlendAssociation *assoc = RslAnimBlendElementGroupGetFirstAssociation(group); assoc;
		assoc = assoc->next) {
		CAnimBlendTree *tree = assoc->hierarchy;
		int32 index = tree - CAnimManager::Instance()->data->trees;
		if (index >= block->firstIndex && index < block->firstIndex + block->numAnims)
			assoc->blendDelta = -1000.0f;
	}
}

static inline int32
GetAnimIndex(CAnimBlendTree *tree)
{
	return tree - CAnimManager::Instance()->data->trees;
}

void
PlayRandomAnimationsFromAnimBlock(CPed *ped, AssocGroupId group, uint32 firstAnim, int32 numAnims)
{
	if (!ped->IsPedInControl())
		return;
	CAnimBlock *block = CAnimManager::Instance()->GetAnimationBlock(CAnimManager::Instance()->GetAnimGroupName(group));
	CAnimBlendAssociation *assoc;
	for (assoc = RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)ped->m_rslObject); assoc;
		assoc = assoc->next) {
		int32 index = GetAnimIndex(assoc->hierarchy);
		if (index >= block->firstIndex && index < block->firstIndex + block->numAnims)
			break;
	}
	if (CTimer::GetTimeInMilliseconds() > ped->m_nWaitTimer) {
		if (assoc)
			assoc->flags &= ~ASSOC_REPEAT;
	}
	if (!assoc || assoc->blendDelta < 0.0f) {
		uint32 anim;
		do
			anim = firstAnim + CGeneral::GetRandomNumberInRange(0, numAnims);
		while (assoc && assoc->animId == anim);
		assoc = ped->BlendAnimation((RslElementGroup *)ped->m_rslObject, group, (AnimationId)anim, 3.0f);
		assoc->SetFinishCallback(CPed::FinishedWaitCB, ped);
		if (assoc->flags & ASSOC_REPEAT)
			ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(3000, 8000);
		else
			ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 8000;
	}
}

void
CPed::ClearWaitState()
{
	CAnimBlendAssociation *assoc;
	switch (m_nWaitState) {
	case WAITSTATE_PLAYANIM_CHAT:
	case WAITSTATE_SIT_DOWN:
	case WAITSTATE_SIT_DOWN_RVRS:
	case WAITSTATE_SIT_UP:
	case WAITSTATE_SIT_IDLE:
	case WAITSTATE_USE_ATM:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer)
			break;
		if (GetWaitState() == WAITSTATE_USE_ATM) {
			assoc = GetAnimAssociation(GetClump(), ANIM_STD_ATM);
			if (assoc)
				assoc->blendDelta = -8.0f;
		} else if (GetWaitState() == WAITSTATE_PLAYANIM_CHAT) {
			assoc = GetAnimAssociation(GetClump(), ANIM_STD_CHAT);
			if (assoc)
				assoc->blendDelta = -8.0f;
		} else if (GetWaitState() == WAITSTATE_SIT_DOWN || GetWaitState() == WAITSTATE_SIT_DOWN_RVRS ||
			GetWaitState() == WAITSTATE_SIT_IDLE || GetWaitState() == WAITSTATE_SIT_UP) {
			if (GetWaitState() == WAITSTATE_SIT_DOWN) {
				assoc = GetAnimAssociation(GetClump(), ANIM_STD_SEAT_DOWN);
				if (assoc)
					assoc->blendDelta = -8.0f;
			} else if (GetWaitState() == WAITSTATE_SIT_IDLE) {
				assoc = GetAnimAssociation(GetClump(), ANIM_STD_SEAT_IDLE);
				if (assoc)
					assoc->blendDelta = -8.0f;
			} else if (GetWaitState() == WAITSTATE_SIT_UP) {
				assoc = GetAnimAssociation(GetClump(), ANIM_STD_SEAT_UP);
				if (assoc)
					assoc->blendDelta = -8.0f;
			}
		} else
			break;
		if (m_attractor)
			GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
		break;
	case WAITSTATE_STRIPPER: RemoveAnimsFromAnimationBlock(GetClump(), "strip"); break;
	case WAITSTATE_FAST_FALL:
		if (GetAnimAssociation(GetClump(), ANIM_STD_HIGHIMPACT_FRONT))
			SetGetUp();
		break;
	case WAITSTATE_BOMBER:
		assoc = GetAnimAssociation(GetClump(), ANIM_STD_DETONATE);
		if (assoc)
			assoc->blendDelta = -8.0f;
		break;
	case WAITSTATE_PLAYANIM_HANDSUP_SIMPLE:
		assoc = GetAnimAssociation(GetClump(), ANIM_STD_HANDSUP);
		if (assoc)
			assoc->blendDelta = -8.0f;
		break;
	}
	m_nWaitState = WAITSTATE_FALSE;
}

void
CPed::SetWaitState(eWaitState state, void *time, bool unk, bool evenWhenFighting)
{
	AnimationId waitAnim = ANIM_STD_NUM;
	CAnimBlendAssociation *animAssoc = NULL;
	if (!IsPedInControl())
		return;
	if (GetIsInWater())
		state = WAITSTATE_FALSE;
	if (m_nPedState == PED_FIGHT && !evenWhenFighting)
		return;
	if (state != m_nWaitState)
		FinishedWaitCB(NULL, this);
	switch (state) {
	case WAITSTATE_TRAFFIC_LIGHTS:
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 500;
		SetMoveState(PEDMOVE_STILL);
		break;
	case WAITSTATE_CROSS_ROAD:
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 1000;
		BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_IDLE_HBHB, 4.0f);
		break;
	case WAITSTATE_CROSS_ROAD_LOOK:
		BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_ROADCROSS, 8.0f);
		if (time)
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + *(int *)time;
		else
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(2000, 5000);
		break;
	case WAITSTATE_LOOK_PED:
	case WAITSTATE_LOOK_SHOP:
	case WAITSTATE_LOOK_ACCIDENT:
	case WAITSTATE_FACEOFF_GANG:
	case WAITSTATE_STRIPPER: break;
	case WAITSTATE_DOUBLEBACK:
		m_headingRate = 0.0f;
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 3500;
		BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_IDLE_HBHB, 4.0f);
		break;
	case WAITSTATE_HITWALL:
		m_headingRate = 2.0f;
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 5000;
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HIT_WALL, 1.0f);
		animAssoc->flags |= ASSOC_DELETEFADEDOUT | ASSOC_FADEOUTWHENDONE;
		animAssoc->SetDeleteCallback(FinishedWaitCB, this);
		if (m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER && CharCreatedBy == RANDOM_CHAR &&
			m_nPedState == PED_SEEK_CAR) {
			ClearObjective();
			RestorePreviousState();
			m_carJackTimer = CTimer::GetTimeInMilliseconds() + 30000;
		}
		break;
	case WAITSTATE_TURN180:
		m_headingRate = 0.0f;
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 5000;
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_TURN180, 4.0f);
		animAssoc->SetFinishCallback(FinishedWaitCB, this);
		break;
	case WAITSTATE_SURPRISE:
		m_headingRate = 0.0f;
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 2000;
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HIT_WALL, 4.0f);
		animAssoc->SetFinishCallback(FinishedWaitCB, this);
		break;
	case WAITSTATE_STUCK:
		SetMoveState(PEDMOVE_STILL);
		SetMoveAnim();
		m_headingRate = 0.0f;
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 5000;
		if (m_nPedState != PED_FIGHT)
			BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_IDLE_TIRED, 4.0f);
		if (m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER && CharCreatedBy == RANDOM_CHAR &&
			m_nPedState == PED_SEEK_CAR) {
			ClearObjective();
			RestorePreviousState();
			m_carJackTimer = CTimer::GetTimeInMilliseconds() + 30000;
		}
		break;
	case WAITSTATE_LOOK_ABOUT:
		SetMoveState(PEDMOVE_STILL);
		SetMoveAnim();
		m_headingRate = 0.0f;
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 5000;
		BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_IDLE_HBHB, 4.0f);
		break;
	case WAITSTATE_PLAYANIM_COWER: waitAnim = ANIM_STD_HANDSCOWER;
	case WAITSTATE_PLAYANIM_HANDSUP:
		if (waitAnim == ANIM_STD_NUM)
			waitAnim = ANIM_STD_HANDSUP;
	case WAITSTATE_PLAYANIM_HANDSCOWER:
		if (waitAnim == ANIM_STD_NUM)
			waitAnim = ANIM_STD_HANDSCOWER;
		m_headingRate = 0.0f;
		if (time)
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + *(int *)time;
		else
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 3000;
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, waitAnim, 4.0f);
		animAssoc->SetDeleteCallback(FinishedWaitCB, this);
		break;
	case WAITSTATE_PLAYANIM_DUCK: waitAnim = ANIM_STD_DUCK_DOWN;
	case WAITSTATE_PLAYANIM_TAXI:
		if (waitAnim == ANIM_STD_NUM)
			waitAnim = ANIM_STD_HAILTAXI;
	case WAITSTATE_PLAYANIM_CHAT:
		if (waitAnim == ANIM_STD_NUM)
			waitAnim = ANIM_STD_CHAT;
		if (time)
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + *(int *)time;
		else
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 3000;
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, waitAnim, 4.0f);
		animAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL;
		animAssoc->SetDeleteCallback(FinishedWaitCB, this);
		break;
	case WAITSTATE_FINISH_FLEE:
		SetMoveState(PEDMOVE_STILL);
		SetMoveAnim();
		m_headingRate = 0.0f;
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 2500;
		BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_IDLE_TIRED, 4.0f);
		break;
	case WAITSTATE_SIT_DOWN:
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_SEAT_DOWN, 4.0f);
		animAssoc->SetFinishCallback(FinishedWaitCB, this);
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 100000;
		break;
	case WAITSTATE_SIT_UP:
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_SEAT_UP, 4.0f);
		animAssoc->SetFinishCallback(FinishedWaitCB, this);
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 100000;
		break;
	case WAITSTATE_SIT_IDLE:
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_SEAT_IDLE, 128.f);
		if (time)
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + *(int *)time;
		else
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(25000.0f, 30000.0f);
		break;
	case WAITSTATE_USE_ATM:
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_ATM, 4.0f);
		animAssoc->SetFinishCallback(FinishedWaitCB, this);
		if (time)
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + *(int *)time;
		else
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 100000;
		break;
	case WAITSTATE_SUN_BATHE_IDLE:
		m_headingRate = 0.0f;
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_SUNBATHE, ANIM_SUNBATHE_IDLE, 4.0f);
		animAssoc->SetDeleteCallback(DeleteSunbatheIdleAnimCB, this);
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(50000.0f, 100000.0f);
		break;
	case WAITSTATE_FAST_FALL: SetFall(-1, ANIM_STD_HIGHIMPACT_FRONT, true); break;
	case WAITSTATE_BOMBER:
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_DETONATE, 4.0f);
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + *(int *)time;
		break;
	case WAITSTATE_GROUND_ATTACK: {
		CWeaponInfo *currentWeapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
		if (!currentWeapon)
			break;
		if (GetFireAnimGround(currentWeapon, false)) {
			animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, GetFireAnimGround(currentWeapon, false));
			if (!animAssoc) {
				m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 5000;
				AssocGroupId group = currentWeapon->m_AnimToPlay;
				animAssoc = BlendAnimation(
					(RslElementGroup *)m_rslObject, group, GetFireAnimGround(currentWeapon, false), 8.0f);
				animAssoc->SetDeleteCallback(FinishedWaitCB, this);
			}
		}
		break;
	}
	case WAITSTATE_PLAYANIM_HANDSUP_SIMPLE:
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HANDSUP, 4.0f);
		animAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		animAssoc->SetDeleteCallback(FinishedWaitCB, this);
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + *(int *)time;
		break;
	default:
		ClearWaitState();
		RestoreHeadingRate();
		return;
	}
	m_nWaitState = state;
	if (unk && animAssoc)
		animAssoc->flags |= ASSOC_REPEAT;
}

void
CPed::Wait()
{
	AnimationId mustHaveAnim = ANIM_STD_NUM;
	CAnimBlendAssociation *animAssoc;
	CPed *pedWeLook;
	if (GetPedState() == PED_DIE || GetPedState() == PED_DEAD || GetPedState() == PED_FIGHT) {
		ClearWaitState();
		RestoreHeadingRate();
		return;
	}
	switch (m_nWaitState) {
	case WAITSTATE_TRAFFIC_LIGHTS:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			if (CTrafficLights::LightForPeds() == PED_LIGHTS_WALK) {
				ClearWaitState();
				SetMoveState(PEDMOVE_WALK);
			}
		}
		break;
	case WAITSTATE_CROSS_ROAD:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			if ((~CGeneral::GetRandomNumber() & 1) && m_nWaitTimer)
				SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, NULL);
			else
				ClearWaitState();
			animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE_HBHB);
			if (animAssoc) {
				animAssoc->blendDelta = -8.0f;
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
		}
		break;
	case WAITSTATE_CROSS_ROAD_LOOK:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			ClearWaitState();
			animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_ROADCROSS);
			if (animAssoc) {
				animAssoc->blendDelta = -8.0f;
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
		}
		break;
	case WAITSTATE_DOUBLEBACK:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			ClearWaitState();
			SetMoveState(PEDMOVE_WALK);
		} else {
			uint32 timeLeft = m_nWaitTimer - CTimer::GetTimeInMilliseconds();
			if (timeLeft < 2500) {
				if (timeLeft > 2000) {
					m_nWaitTimer -= 500;
					BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
				}
			}
		}
		break;
	case WAITSTATE_HITWALL:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			ClearWaitState();
		} else {
			if (m_collidingThingTimer > CTimer::GetTimeInMilliseconds())
				m_collidingThingTimer = CTimer::GetTimeInMilliseconds() + 2500;
		}
		break;
	case WAITSTATE_TURN180:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			ClearWaitState();
			m_fRotationCur = m_fRotationCur + PI;
			if (GetPedState() == PED_INVESTIGATE)
				ClearInvestigateEvent();
		}
		if (m_collidingThingTimer > CTimer::GetTimeInMilliseconds()) {
			m_collidingThingTimer = CTimer::GetTimeInMilliseconds() + 2500;
		}
		break;
	case WAITSTATE_SURPRISE:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			if (GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_HIT_WALL)) {
				animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
				animAssoc->SetFinishCallback(FinishedWaitCB, this);
				m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 5000;
			} else {
				ClearWaitState();
			}
		}
		break;
	case WAITSTATE_LOOK_ABOUT:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			ClearWaitState();
			animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE_HBHB);
			if (animAssoc) {
				animAssoc->blendDelta = -8.0f;
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
		}
		break;
	case WAITSTATE_STUCK:
		if (CTimer::GetTimeInMilliseconds() <= m_nWaitTimer)
			break;
		if (CharCreatedBy == RANDOM_CHAR)
			ClearFollowPath();
		animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE_TIRED);
		if (!animAssoc)
			animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_TURN180);
		if (!animAssoc)
			animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_XPRESS_SCRATCH);
		if (!animAssoc)
			animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_ROADCROSS);
		if (animAssoc) {
			if (!animAssoc->HasFlag(ASSOC_PARTIAL)) {
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
				BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, 4.0f);
			} else {
				animAssoc->blendDelta = -8.0f;
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
			if (animAssoc->animId == ANIM_STD_TURN180) {
				m_fRotationCur = CGeneral::LimitRadianAngle(PI + m_fRotationCur);
				ClearWaitState();
				SetMoveState(PEDMOVE_WALK);
				SetStoredMoveState(PEDMOVE_NONE);
				m_panicCounter = 0;
				return;
			}
		}
		AnimationId animToPlay;
		animToPlay = ANIM_STD_WALK;
		switch (CGeneral::GetRandomNumber() & 3) {
		case 0: animToPlay = ANIM_STD_ROADCROSS; break;
		case 1: animToPlay = ANIM_STD_IDLE_TIRED; break;
		case 2: animToPlay = ANIM_STD_XPRESS_SCRATCH; break;
		case 3: animToPlay = ANIM_STD_TURN180; break;
		default: break;
		}
		animAssoc = BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, animToPlay, 4.0f);
		if (animToPlay == ANIM_STD_TURN180)
			animAssoc->SetFinishCallback(FinishedWaitCB, this);
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(1500, 5000);
		break;
	case WAITSTATE_PLAYANIM_HANDSUP: mustHaveAnim = ANIM_STD_HANDSUP;
	case WAITSTATE_PLAYANIM_HANDSCOWER:
		if (mustHaveAnim == ANIM_STD_NUM)
			mustHaveAnim = ANIM_STD_HANDSCOWER;
		animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, mustHaveAnim);
		if ((m_pLookTarget && m_pLookTarget->GetType() == ENTITY_TYPE_PED && !((CPed *)m_pLookTarget)->m_pPointGunAt) ||
			GetPedState() == PED_FLEE_ENTITY || GetPedState() == PED_ATTACK ||
			CTimer::GetTimeInMilliseconds() > m_nWaitTimer || !animAssoc) {
			ClearWaitState();
			m_nWaitTimer = 0;
			pedWeLook = (CPed *)m_pLookTarget;
			if (pedWeLook && pedWeLook->GetType() == ENTITY_TYPE_PED && GetPedState() != PED_FLEE_ENTITY &&
				GetPedState() != PED_ATTACK) {
				if (bCrouchWhenScared) {
					if (bIsDucking) {
						ClearDuck(false);
						SetDuck(10000, true);
					}
				} else if (m_pedStats->m_fear > 100 - pedWeLook->m_pedStats->m_temper) {
					SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, pedWeLook);
					if (GetPedState() == PED_FLEE_ENTITY || GetPedState() == PED_FLEE_POS) {
						bUsePedNodeSeek = true;
						ClearNextPathNode();
					}
					SetMoveState(PEDMOVE_RUN);
					Say(SOUND_PED_FLEE_RUN);
				} else if (!GetWeapon()->IsTypeMelee()) {
					if (!((((CPed *)m_pLookTarget)->m_nGangsThatDoNotAttack >> (m_nPedType - PEDTYPE_GANG1)) & 1)) {
						SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, m_pLookTarget);
						SetObjectiveTimer(20000);
					} else {
						SetObjective(OBJECTIVE_NONE);
						SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
					}
				} else if (m_pedStats->m_flags & STAT_GUN_PANIC) {
					SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, m_pLookTarget);
					if (GetPedState() == PED_FLEE_ENTITY || GetPedState() == PED_FLEE_POS) {
						bUsePedNodeSeek = true;
						ClearNextPathNode();
					}
					if (GetMoveState() != PEDMOVE_RUN)
						SetMoveState(PEDMOVE_RUN);
					if (m_nPedType != PEDTYPE_COP) {
						ProcessObjective();
						SetMoveState(PEDMOVE_WALK);
					}
				} else {
					SetObjective(OBJECTIVE_NONE);
					SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
				}
			}
			animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, mustHaveAnim);
			if (animAssoc) {
				animAssoc->blendDelta = -4.0f;
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
		} else if (m_pLookTarget) {
			TurnBody();
		}
		break;
	case WAITSTATE_PLAYANIM_COWER: mustHaveAnim = ANIM_STD_HANDSCOWER;
	case WAITSTATE_PLAYANIM_DUCK:
		if (mustHaveAnim == ANIM_STD_NUM)
			mustHaveAnim = ANIM_STD_DUCK_DOWN;
	case WAITSTATE_PLAYANIM_TAXI:
		if (mustHaveAnim == ANIM_STD_NUM)
			mustHaveAnim = ANIM_STD_HAILTAXI;
	case WAITSTATE_PLAYANIM_CHAT:
		if (mustHaveAnim == ANIM_STD_NUM)
			mustHaveAnim = ANIM_STD_CHAT;
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, mustHaveAnim);
			if (animAssoc) {
				animAssoc->blendDelta = -4.0f;
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
			if (m_attractor && GetObjective() == OBJECTIVE_WAIT_ON_FOOT_AT_ICE_CREAM_VAN) {
				GetPedAttractorManager()->BroadcastDeparture(this, m_attractor);
				bBoughtIceCream = true;
			}
			ClearWaitState();
		} else if (m_nWaitState == WAITSTATE_PLAYANIM_TAXI) {
			if (m_pedInObjective) {
				if (GetObjective() == OBJECTIVE_GOTO_CHAR_ON_FOOT || GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT) {
					if (m_pLookTarget)
						m_pLookTarget->CleanUpOldReference(&m_pLookTarget);
					m_pLookTarget = m_pedInObjective;
					if (m_pLookTarget)
						m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
					TurnBody();
				}
			}
		}
		break;
	case WAITSTATE_FINISH_FLEE:
		animAssoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE_TIRED);
		if (animAssoc) {
			if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
				BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, 4.0f);
				int timer = 2000;
				ClearWaitState();
				SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, &timer);
			}
		} else {
			ClearWaitState();
		}
		break;
	case WAITSTATE_SIT_DOWN:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			ClearWaitState();
			SetWaitState(WAITSTATE_SIT_IDLE, NULL);
		}
		break;
	case WAITSTATE_SIT_IDLE:
		if (bTurnedAroundOnAttractor) {
			m_fRotationCur += PI;
			m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
			m_fRotationDest = m_fRotationCur;
			bTurnedAroundOnAttractor = false;
		}
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			ClearWaitState();
			SetWaitState(WAITSTATE_SIT_UP, NULL);
		} else {
			if (GetFleeFrom() && GetFleeFrom()->GetType() == ENTITY_TYPE_VEHICLE) {
				ClearNextPathNode();
				m_threatEx = GetThreatEntity();
				bFleeWhenStanding = true;
				ClearWaitState();
				SetWaitState(WAITSTATE_SIT_UP, NULL);
			} else {
				switch ((int32)ScanForThreats()) {
				case PED_FLAG_EXPLOSION:
				case PED_FLAG_GUN:
				case PED_FLAG_DEADPEDS:
					ClearNextPathNode();
					m_threatEx = GetThreatEntity();
					bFleeWhenStanding = true;
					ClearWaitState();
					SetWaitState(WAITSTATE_SIT_UP, NULL);
					break;
				}
			}
		}
		break;
	case WAITSTATE_SIT_UP:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			if (m_attractor)
				GetPedAttractorManager()->BroadcastDeparture(this, m_attractor);
			ClearWaitState();
			if (bFleeWhenStanding) {
				if (m_threatEx) {
					SetFlee(m_threatEx, 10000);
					bFleeWhenStanding = false;
					m_threatEx = NULL;
					Say(SOUND_PED_FLEE_SPRINT);
				}
			}
		}
		break;
	case WAITSTATE_USE_ATM:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			if (m_attractor)
				GetPedAttractorManager()->BroadcastDeparture(this, m_attractor);
			ClearWaitState();
		}
		break;
	case WAITSTATE_SUN_BATHE_IDLE:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer && bCanGiveUpSunbathing) {
			ClearNextPathNode();
			bGotUpOfMyOwnAccord = true;
			SetGetUp();
			ClearWaitState();
		} else if (CWeather::Rain > 0.1f) {
			ClearNextPathNode();
			bGotUpOfMyOwnAccord = true;
			SetGetUp();
			ClearWaitState();
		} else if (CClock::GetHours() > 18 && CGeneral::GetRandomNumberInRange(0.0f, 1.0f) < 0.005f) {
			ClearNextPathNode();
			bGotUpOfMyOwnAccord = true;
			SetGetUp();
			ClearWaitState();
		} else {
			switch ((int32)ScanForThreats()) {
			case PED_FLAG_EXPLOSION:
			case PED_FLAG_GUN:
			case PED_FLAG_DEADPEDS:
				// get up in case of danger
				ClearNextPathNode();
				m_threatEx = GetThreatEntity();
				bFleeWhenStanding = true;
				SetGetUp();
				ClearWaitState();
			}
			CPlayerPed *player = FindPlayerPed();
			if (player && player->m_pMyVehicle && player->InVehicle()) {
				CVehicle *vehicle = player->m_pMyVehicle;
				// get up if the player comes towards us with a car
				CVector vehSpeedPerSec = vehicle->m_vecMoveSpeed * 50.0f;
				float timeUntilVehReachPed =
					DotProduct(GetPosition() - vehicle->GetPosition(), vehSpeedPerSec) / vehSpeedPerSec.MagnitudeSqr();
				if (timeUntilVehReachPed > 0.0f && timeUntilVehReachPed < 8.0f) {
					if ((GetPosition() - (vehicle->GetPosition() + timeUntilVehReachPed * vehSpeedPerSec)).Magnitude() <
						5.0f) {
						ClearNextPathNode();
						m_threatEx = player;
						bFleeWhenStanding = true;
						SetGetUp();
						ClearWaitState();
					}
				}
			}
		}
		break;
	case WAITSTATE_STRIPPER:
		PlayRandomAnimationsFromAnimBlock(this, ASSOCGRP_STRIP, ANIM_STRIP_A, ANIM_STRIP_G - ANIM_STRIP_A + 1);
		break;
	case WAITSTATE_BOMBER:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer)
			ClearWaitState();
		break;
	case WAITSTATE_PLAYANIM_HANDSUP_SIMPLE:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer)
			ClearWaitState();
		break;
	default: break;
	}
	if (!m_nWaitState)
		RestoreHeadingRate();
}

void
CPed::DeleteSunbatheIdleAnimCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (CTimer::GetTimeInMilliseconds() <= ped->m_nWaitTimer)
		if (!ped->bGotUpOfMyOwnAccord)
			if (!ped->bFleeWhenStanding)
				if (!ped->m_threatEx) {
					ped->ClearNextPathNode();
					ped->bFleeWhenStanding = true;
					ped->m_threatEx = FindPlayerPed();
					ped->SetGetUp();
					ped->ClearWaitState();
				}
	ped->m_nWaitTimer = 0;
	ped->RestoreHeadingRate();
	ped->Wait();
}

void
CPed::FinishedWaitCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	ped->m_nWaitTimer = 0;
	ped->RestoreHeadingRate();
	ped->Wait();
	FlushCache(0);
}

void
CPed::RestoreHeadingRate()
{
	float rate = m_pedStats->m_headingChangeRate;
	if (!IsPlayer())
		rate *= 5.0f;
	m_headingRate = rate;
}

void
CPed::RestoreHeadingRateCB(CAnimBlendAssociation *assoc, void *arg)
{
	((CPed *)arg)->m_headingRate = ((CPed *)arg)->m_pedStats->m_headingChangeRate;
}

void
CPed::FlagToDestroyWhenNextProcessed()
{
	bRemoveFromWorld = true;
	if (!InVehicle() || !m_pMyVehicle)
		return;
	if (m_pMyVehicle->pDriver == this) {
		if (GetPedState() == PED_DRIVING)
			SetPedState(PED_IDLE);
		m_pMyVehicle->SetDriverPointer(NULL);
		if (IsPlayer() && m_pMyVehicle->GetStatus() != STATUS_WRECKED)
			m_pMyVehicle->SetStatus(STATUS_ABANDONED);
	} else {
		m_pMyVehicle->RemovePassenger(this);
	}
	if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER || GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER)
		QuitEnteringCar();
	SetInVehicle(false);
	SetMyVehicle(NULL);
	if (CharCreatedBy == MISSION_CHAR)
		SetPedState(PED_DEAD);
	else
		SetPedState(PED_NONE);
	SetVehicleAnim(NULL);
}

void
CPed::SetSolicit(uint32 time)
{
	if (GetPedState() == PED_SOLICIT || !IsPedInControl() || !m_carInObjective)
		return;
	if (CharCreatedBy != MISSION_CHAR && m_carInObjective->m_nNumGettingIn == 0 &&
		CTimer::GetTimeInMilliseconds() < m_objectiveTimer) {
		if (m_vehDoor == CAR_DOOR_LF) {
			m_fRotationDest = m_carInObjective->GetForward().Heading() - HALFPI;
		} else {
			m_fRotationDest = m_carInObjective->GetForward().Heading() + HALFPI;
		}
		if (Abs(m_fRotationDest - m_fRotationCur) < HALFPI) {
			m_chatTimer = CTimer::GetTimeInMilliseconds() + time;
			if (!m_carInObjective->bIsVan)
				if (!m_carInObjective->bIsBus)
					SetVehicleAnim(
						BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_CAR_HOOKERTALK, 4.0f));
			SetPedState(PED_SOLICIT);
		}
	}
}

void
CPed::Solicit()
{
	if (m_chatTimer < CTimer::GetTimeInMilliseconds() || !m_carInObjective) {
		if (!m_carInObjective) {
			RestorePreviousState();
			RestorePreviousObjective();
			SetObjectiveTimer(10000);
		} else if (CWorld::Players[CWorld::PlayerInFocus].m_nMoney > 100) {
			SetVehicleAnim(NULL);
			SetLeader(m_carInObjective->pDriver);
			Say(SOUND_PED_SOLICIT);
		} else
			SetCarInObjective(NULL);
	} else {
		CVector diff, doorPos;
		doorPos = GetPositionToOpenCarDoor(m_carInObjective, m_vehDoor, 0.0f, this);
		Say(SOUND_PED_SOLICIT);
		if (FindPlayerVehicle() == m_carInObjective)
			FindPlayerPed()->Say(SOUND_PED_SOLICIT);
		SetMoveState(PEDMOVE_STILL);
		m_fRotationDest =
			DEGTORAD(CGeneral::GetAngleBetweenPoints(doorPos.x, doorPos.y, GetPosition().x, GetPosition().y));
		diff = GetPosition() - doorPos;
		if (m_fRotationDest > TWOPI)
			m_fRotationDest -= TWOPI;
		else if (m_fRotationDest < 0.0f)
			m_fRotationDest += TWOPI;
		if (diff.MagnitudeSqr() > 1.0f) {
			CAnimBlendAssociation *assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_CAR_HOOKERTALK);
			if (assoc) {
				assoc->blendDelta = -1000.0f;
				assoc->flags |= ASSOC_DELETEFADEDOUT;
			}
			RestorePreviousState();
			RestorePreviousObjective();
			SetObjectiveTimer(10000);
		}
	}
}

void
CPed::SetBuyIceCream()
{
	if (GetPedState() == PED_BUY_ICECREAM || !IsPedInControl())
		return;
	if (!m_carInObjective)
		return;
	SetPedState(PED_BUY_ICECREAM);
}

void
CPed::BuyIceCream()
{
	if (m_carInObjective) {
		if (m_carInObjective->pDriver && CTimer::GetTimeInMilliseconds() > m_chatTimer) {
			SetChat(m_carInObjective->pDriver, 8000);
			m_carInObjective->pDriver->SetChat(this, 8000);
			return;
		}
		SetObjective(OBJECTIVE_NONE);
		SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
	} else {
		SetObjective(OBJECTIVE_NONE);
		SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
	}
}

bool
CPed::PossiblyFindBetterPosToSeekCar(CVector *pos, CVehicle *veh)
{
	bool foundIt = false;
	CVector helperPos = GetPosition();
	helperPos.z = pos->z - 0.3f;
	CVector centre;
	CVector foundPos(pos->x, pos->y, pos->z - 0.3f);
	centre = (foundPos + helperPos) / 2.0f;
	if (CWorld::TestSphereAgainstWorld(
			centre, 0.1f, veh->IsBike() ? veh : NULL, true, true, false, false, false, false, false, true)) {
		float neededTurn[4];
		bool canHead[4];
		CVector corners[4]; // rear left, rear right, front left, front right
		CColModel *vehCol = veh->GetColModel();
		CVector *colMin = &vehCol->boundingBox.min;
		CVector *colMax = &vehCol->boundingBox.max;
		corners[0].x = colMin->x - 0.5f;
		corners[0].y = colMin->y - 0.5f;
		corners[0].z = 0.0f;
		corners[1].x = colMax->x + 0.5f;
		corners[1].y = colMin->y - 0.5f;
		corners[1].z = 0.0f;
		corners[2].x = colMin->x - 0.5f;
		corners[2].y = colMax->y + 0.5f;
		corners[2].z = 0.0f;
		corners[3].x = colMax->x + 0.5f;
		corners[3].y = colMax->y + 0.5f;
		corners[3].z = 0.0f;
		corners[0] = veh->GetMatrix() * corners[0];
		corners[1] = veh->GetMatrix() * corners[1];
		corners[2] = veh->GetMatrix() * corners[2];
		corners[3] = veh->GetMatrix() * corners[3];
		helperPos -= veh->GetPosition();
		helperPos = veh->GetMatrix() * helperPos;
		neededTurn[0] = CGeneral::LimitRadianAngle(
			Atan2(corners[0].x - helperPos.x, corners[0].y - helperPos.y) - veh->GetHeading());
		neededTurn[1] = CGeneral::LimitRadianAngle(
			Atan2(corners[1].x - helperPos.x, corners[1].y - helperPos.y) - veh->GetHeading());
		neededTurn[2] = CGeneral::LimitRadianAngle(
			Atan2(corners[2].x - helperPos.x, corners[2].y - helperPos.y) - veh->GetHeading());
		neededTurn[3] = CGeneral::LimitRadianAngle(
			Atan2(corners[3].x - helperPos.x, corners[3].y - helperPos.y) - veh->GetHeading());
		canHead[0] = neededTurn[0] <= -PI || neededTurn[0] >= -HALFPI;
		canHead[1] = neededTurn[1] <= HALFPI || neededTurn[1] >= PI;
		canHead[2] = neededTurn[2] >= 0.0f || neededTurn[2] <= -HALFPI;
		canHead[3] = neededTurn[3] <= 0.0f || neededTurn[3] >= HALFPI;
		if (GetVehDoor() == CAR_DOOR_LF || GetVehDoor() == CAR_DOOR_LR) {
			if (GetVehDoor() == CAR_DOOR_LF) {
				if (canHead[2]) {
					foundPos = corners[2];
					foundIt = true;
				} else if (canHead[0]) {
					foundPos = corners[0];
					foundIt = true;
				} else if (canHead[3]) {
					foundPos = corners[3];
					foundIt = true;
				} else if (canHead[1]) {
					foundPos = corners[1];
					foundIt = true;
				}
			} else {
				if (canHead[0]) {
					foundPos = corners[0];
					foundIt = true;
				} else if (canHead[2]) {
					foundPos = corners[2];
					foundIt = true;
				} else if (canHead[1]) {
					foundPos = corners[1];
					foundIt = true;
				} else if (canHead[3]) {
					foundPos = corners[3];
					foundIt = true;
				}
			}
		} else if (GetVehDoor() == CAR_DOOR_RF || GetVehDoor() == CAR_DOOR_RR) {
			if (GetVehDoor() == CAR_DOOR_RF) {
				if (canHead[3]) {
					foundPos = corners[3];
					foundIt = true;
				} else if (canHead[1]) {
					foundPos = corners[1];
					foundIt = true;
				} else if (canHead[2]) {
					foundPos = corners[2];
					foundIt = true;
				} else if (canHead[0]) {
					foundPos = corners[0];
					foundIt = true;
				}
			} else {
				if (canHead[1]) {
					foundPos = corners[1];
					foundIt = true;
				} else if (canHead[3]) {
					foundPos = corners[3];
					foundIt = true;
				} else if (canHead[0]) {
					foundPos = corners[0];
					foundIt = true;
				} else if (canHead[2]) {
					foundPos = corners[2];
					foundIt = true;
				}
			}
		}
	}
	if (foundIt) {
		helperPos = GetPosition() - foundPos;
		helperPos.z = 0.0f;
		if (helperPos.MagnitudeSqr() > sq(0.5f)) {
			pos->x = foundPos.x;
			pos->y = foundPos.y;
			return true;
		}
	}
	return false;
}

void
CPed::SetLeader(CPed *leader)
{
	m_leader = leader;
	if (leader) {
		leader->bIsLeader = true;
		if (m_leader)
			m_leader->RegisterReference((CEntity **)&m_leader);
	}
}

bool
CPed::CanPedJumpThis(CEntity *unused, CVector *damageNormal)
{
	CVector pos = GetPosition();
	CVector forwardOffset = GetForward();
	if (m_nSurfaceTouched == SURFACE_WATER)
		return true;
	if (damageNormal && damageNormal->z > 0.17f) {
		if (damageNormal->z > 0.9f)
			return false;
		CColModel *ourCol = CModelInfo::GetColModel(GetModelIndex());
		pos.z += ourCol->spheres->center.z - ourCol->spheres->radius * damageNormal->z;
		pos.z += 0.05f;
		float collPower = damageNormal->Magnitude2D();
		if (damageNormal->z > 0.5f) {
			float invPower = 1.0f / collPower;
			forwardOffset.x = -damageNormal->x * invPower;
			forwardOffset.y = -damageNormal->y * invPower;
			forwardOffset.z = 0.0f;
			forwardOffset += collPower * forwardOffset * ourCol->spheres->radius;
			forwardOffset *= Min(4.0f, 2.0f / collPower);
		} else
			forwardOffset += collPower * forwardOffset * ourCol->spheres->radius;
	} else
		pos.z -= 0.15f;
	CVector forwardPos = pos + forwardOffset;
	return CWorld::GetIsLineOfSightClear(pos, forwardPos, true, false, false, true, false, false, false) != 0;
}

// The way out of the water onto a ledge: the ped takes hold (257), pulls up (258), puts a knee on it (259) and stands
// up (260); 261 instead when he did not reach the ledge
static void
FinishClimbCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	ped->SetGripFromNode(PED_MID);
	ped->m_nClimbPhase = CLIMB_FINISHED;
	animAssoc->blendDelta = -1000.0f;
}

static void
ClimbStandUpCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (ped->GetPedState() != PED_UNK_44) {
		FinishClimbCB(animAssoc, ped);
		return;
	}
	ped->SetGripFromNode(PED_FOOTR);
	animAssoc->blendDelta = -1000.0f;
	CAnimBlendAssociation *newAssoc =
		ped->BlendAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_SWIM, ANIM_SWIM_CLIMB_STANDUP, 1000.0f);
	newAssoc->SetFinishCallback(FinishClimbCB, ped);
	newAssoc->speed = 1.0f;
	ped->m_nClimbPhase = CLIMB_STANDUP;
}

static void
ClimbKneeCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (ped->GetPedState() != PED_UNK_44) {
		FinishClimbCB(animAssoc, ped);
		return;
	}
	ped->SetGripFromNode(PED_LOWERLEGL);
	animAssoc->blendDelta = -1000.0f;
	CAnimBlendAssociation *newAssoc =
		ped->BlendAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_SWIM, ANIM_SWIM_CLIMB_KNEE, 1000.0f);
	newAssoc->SetFinishCallback(ClimbStandUpCB, ped);
	newAssoc->speed = 1.0f;
	ped->m_nClimbPhase = CLIMB_KNEE;
}

static void
ClimbPullUpCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (ped->GetPedState() != PED_UNK_44) {
		FinishClimbCB(animAssoc, ped);
		return;
	}
	if (ped->m_nClimbPhase != CLIMB_REACHED) {
		ped->BlendAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_SWIM, ANIM_SWIM_CLIMB_MISSED, 10.0f);
		animAssoc->SetFinishCallback(FinishClimbCB, ped);
		return;
	}
	ped->m_nClimbPhase = CLIMB_PULLUP;
	ped->bIsStanding = false;
	animAssoc->blendDelta = -1000.0f;
	animAssoc =
		ped->BlendAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_SWIM, ANIM_SWIM_CLIMB_PULLUP, 1000.0f);
	animAssoc->speed = 1.0f;
	animAssoc->SetFinishCallback(ClimbKneeCB, ped);
	DMAudio.PlayOneShot(ped->m_audioEntityId, SOUND_CAR_SPLASH, 0.0f);
}

void
CPed::StartClimb(sLedge *ledge)
{
	if (Jumping() || GetPedState() == PED_FALL || bIsLanding)
		return;
	bAffectedByGravity = false;
	bUsesCollision = false;
	m_nClimbPhase = CLIMB_START;
	SetStoredState();
	SetPedState(PED_UNK_44);
	SetGripPosition(ledge->entity, ledge->pos);
	CAnimBlendAssociation *climbAssoc =
		BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_SWIM, ANIM_SWIM_CLIMB_HOLD, 1000.0f);
	climbAssoc->SetFinishCallback(ClimbPullUpCB, this);
	climbAssoc->speed = 1.0f;
	m_fRotationDest = m_fRotationCur;
}

void
CPed::LeaveGrip()
{
	if (m_pGripEntity)
		m_pGripEntity->CleanUpOldReference(&m_pGripEntity);
	m_pGripEntity = NULL;
	bIsGripping = false;
	if (!CColStore::HasCollisionLoaded(GetPosition())) {
		bWaitsForCollision = false;
		WaitForCollision();
	}
	bAffectedByGravity = true;
	SetUsesCollision(true);
}

void
CPed::ProcessClimb()
{
	switch (m_nClimbPhase) {
	case CLIMB_START: {
		sLedge ledge;
		FindLedge(&ledge);
		//! MAYBE: a variable of its own is needed for the match
		float offset = 0.05f;
		if (ledge.found) {
			ledge.pos.z += offset;
			SetGripPosition(ledge.entity, ledge.pos);
		}
		CVector handPos;
		GetPedBoneWorldPosition(handPos, PED_HANDL);
		handPos.z += 0.3f;
		if (handPos.z > GetGripPosition().z) {
			m_nClimbPhase = CLIMB_REACHED;
			bIsGripping = true;
			SetMoveSpeed(0.0f, 0.0f, 0.0f);
			MoveNodeToGrip(PED_HANDL);
		}
		break;
	}
	case CLIMB_REACHED:
	case CLIMB_PULLUP:
	case CLIMB_KNEE:
	case CLIMB_STANDUP:
		if (GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_SWIM_CLIMB_STANDUP))
			MoveNodeToGrip(PED_FOOTR);
		else if (GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_SWIM_CLIMB_KNEE))
			MoveNodeToGrip(PED_LOWERLEGL);
		else if (!GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_SWIM_CLIMB_HOLD) &&
			!GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_SWIM_CLIMB_PULLUP)) {
			m_nClimbPhase = CLIMB_START;
			LeaveGrip();
			RestorePreviousState();
		} else
			MoveNodeToGrip(PED_HANDL);
		break;
	case CLIMB_FINISHED:
		if (!GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_SWIM_CLIMB_STANDUP)) {
			if (GetPedState() == PED_UNK_44) {
				MoveToGrip();
				bIsInWater = false;
				bIsSwimming = false;
				SwapSwimAnims();
			}
			LeaveGrip();
			RestorePreviousState();
			m_nClimbPhase = CLIMB_START;
		}
		break;
	}
}

// Weapons whose animations are ended by a jump, names ours: everything except the submachine guns 24 and 26, the sniper
// rifles and the rocket launcher
static inline uint64
IsJumpingWeapon(uint32 type)
{
	uint64 bit = (uint64)1 << type;
	return bit & 0xE3AFFFFFELL;
}

void
CPed::SetJump()
{
	if (InVehicle() || Jumping())
		return;
	if (GetIsInWater()) {
		sLedge ledge;
		FindLedge(&ledge);
		if (ledge.found)
			StartClimb(&ledge);
		return;
	}
	if (GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_JUMP_LAUNCH) ||
		GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_JUMP_LAND))
		return;
	if (m_nSurfaceTouched == SURFACE_STEEP_CLIFF && DotProduct(GetForward(), m_vecDamageNormal) < 0.0f)
		return;
	if (IsJumpingWeapon(GetWeapon()->m_eWeaponType)) {
		CAnimBlendAssociation *assoc;
		assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_ATTACK_1);
		if (assoc)
			assoc->blendDelta = -1000.0f;
		assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_ATTACK_2);
		if (assoc)
			assoc->blendDelta = -1000.0f;
		assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_ATTACK_EXTRA1);
		if (assoc)
			assoc->blendDelta = -1000.0f;
		assoc = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_ATTACK_EXTRA2);
		if (assoc)
			assoc->blendDelta = -1000.0f;
	}
	if (bIsInWater)
		bJumpsOutOfWater = true;
	else
		bJumpsOutOfWater = false;
	SetStoredState();
	SetPedState(PED_JUMP);
	CAnimBlendAssociation *jumpAssoc = AddAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_JUMP_LAUNCH);
	jumpAssoc->SetFinishCallback(FinishLaunchCB, this);
	m_fDistanceFallen = 0.0f;
	m_fRotationDest = m_fRotationCur;
}

void
CPed::FinishLaunchCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (ped->GetPedState() != PED_JUMP)
		return;
	CVector forward(ped->GetPosition() + ped->GetForward() * 0.09f);
	forward.z += CModelInfo::GetColModel(ped->GetModelIndex())->spheres[2].center.z + 0.35f;
	CEntity *obstacle;
	if (!ped->GetIsInWater()) {
		obstacle = CWorld::TestSphereAgainstWorld(forward, 0.25f, NULL, true, true, false, true, false, false);
		if (!obstacle) {
			// Forward of forward
			forward = forward + ped->GetForward() * 0.15f;
			forward.z += 0.15f;
			obstacle = CWorld::TestSphereAgainstWorld(forward, 0.25f, NULL, true, true, false, true, false, false);
		}
	} else
		obstacle = NULL;
	if (obstacle) {
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		animAssoc = ped->BlendAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_HIT_WALL, 8.0f);
		animAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
		animAssoc->SetFinishCallback(FinishHitHeadCB, ped);
		ped->bIsLanding = true;
		return;
	}
	float velocityFromAnim = 0.1f;
	CAnimBlendAssociation *sprintAssoc = ped->GetAnimAssociation((RslElementGroup *)ped->m_rslObject, ANIM_STD_RUNFAST);
	if (sprintAssoc) {
		velocityFromAnim = (0.22f - 0.17f) * sprintAssoc->blendAmount + 0.17f;
	} else {
		CAnimBlendAssociation *runAssoc = ped->GetAnimAssociation((RslElementGroup *)ped->m_rslObject, ANIM_STD_RUN);
		if (runAssoc) {
			velocityFromAnim = (0.17f - 0.1f) * runAssoc->blendAmount + velocityFromAnim;
		}
	}
	float waterForce = 1.0f;
	if (ped->bIsInWater)
		waterForce = 1.75f;
	if (ped->IsPlayer() || ped->m_pedInObjective && ped->m_pedInObjective->IsPlayer())
		ped->ApplyMoveForce(waterForce * CVector(0.0f, 0.0f, 8.5f));
	else
		ped->ApplyMoveForce(waterForce * CVector(0.0f, 0.0f, 4.5f));
	if (sq(velocityFromAnim) > ped->GetMoveSpeed().MagnitudeSqr2D() || ped->m_pCurrentPhysSurface) {
		CVector moveSpeed = ped->GetMoveSpeed();
		if (ped->m_pCurrentPhysSurface) {
			moveSpeed.x = -velocityFromAnim * Sin(ped->m_fRotationCur) + ped->m_pCurrentPhysSurface->m_vecMoveSpeed.x;
			moveSpeed.y = velocityFromAnim * Cos(ped->m_fRotationCur) + ped->m_pCurrentPhysSurface->m_vecMoveSpeed.y;
		} else if (TheCamera.Cams[0].Using3rdPersonMouseCam()) {
			float fpsAngle = ped->WorkOutHeadingForMovingFirstPerson(ped->m_fRotationCur);
			moveSpeed.x = -velocityFromAnim * Sin(fpsAngle);
			moveSpeed.y = velocityFromAnim * Cos(fpsAngle);
		} else {
			moveSpeed.x = -velocityFromAnim * Sin(ped->m_fRotationCur);
			moveSpeed.y = velocityFromAnim * Cos(ped->m_fRotationCur);
		}
		ped->SetMoveSpeed(moveSpeed);
	}
	ped->bIsStanding = false;
	ped->bIsInTheAir = true;
	animAssoc->blendDelta = -1000.0f;
	if (!ped->bJumpsOutOfWater)
		ped->AddAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_JUMP_GLIDE);
	if (ped->m_nFootprintKind) {
		CVector bloodPos(0.0f, 0.0f, 0.0f);
		RslTAnimTree *hier = GetAnimTreeFromSkinElementGroup(ped->GetClump());
		int32 idx = RslTAnimIDGetIndex(hier, ped->m_pFrames[PED_FOOTL]->nodeID);
		RslMatrix *mats = RslTAnimTreeGetMatrixArray(hier);
		RslV3TransformPoints(&bloodPos, &bloodPos, 1, &mats[idx]);
		CVector fwd = ped->GetForward();
		CVector right = ped->GetRight();
		bloodPos.z -= 0.1f;
		bloodPos += 0.2f * fwd;
		CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, &bloodPos, 0.26f * fwd.x, 0.26f * fwd.y,
			0.14f * right.x, 0.14f * right.y, 255, 255, 0, 0, 4.0f, 3000, 1.0f);
		bloodPos = CVector(0.0f, 0.0f, 0.0f);
		hier = GetAnimTreeFromSkinElementGroup(ped->GetClump());
		idx = RslTAnimIDGetIndex(hier, ped->m_pFrames[PED_FOOTR]->nodeID);
		mats = RslTAnimTreeGetMatrixArray(hier);
		RslV3TransformPoints(&bloodPos, &bloodPos, 1, &mats[idx]);
		bloodPos.z -= 0.1f;
		bloodPos += 0.2f * fwd;
		CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, &bloodPos, 0.26f * fwd.x, 0.26f * fwd.y,
			0.14f * right.x, 0.14f * right.y, 255, 255, 0, 0, 4.0f, 3000, 1.0f);
		if (ped->m_bloodyFootprintCountOrDeathTime > 40)
			ped->m_bloodyFootprintCountOrDeathTime -= 40;
		else {
			ped->m_bloodyFootprintCountOrDeathTime = 0;
			ped->m_nFootprintKind = 0;
		}
	}
}

void
CPed::FinishJumpCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	ped->bResetWalkAnims = true;
	ped->bIsLanding = false;
	animAssoc->blendDelta = -1000.0f;
}

void
CPed::FinishHitHeadCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (animAssoc) {
		animAssoc->blendDelta = -4.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
	if (ped->Jumping())
		ped->RestorePreviousState();
	ped->bIsLanding = false;
}

bool
CPed::CanPedDriveOff()
{
	if (GetPedState() != PED_DRIVING || m_lookTimer > CTimer::GetTimeInMilliseconds())
		return false;
	for (int16 i = 0; i < m_numNearPeds; i++) {
		CPed *nearPed = m_nearPeds[i];
		if (nearPed->m_nPedType == m_nPedType && nearPed->GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER &&
			nearPed->m_carInObjective == m_carInObjective) {
			m_lookTimer = CTimer::GetTimeInMilliseconds() + 1000;
			return false;
		}
	}
	return true;
}

void
CPed::SetRadioStation()
{
	CPedModelInfo *modelInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
	if (IsPlayer())
		return;
	CVehicle *veh = m_pMyVehicle;
	if (!veh || veh->pDriver != this)
		return;
	if (GetModelIndex() == MI_GANG7A || GetModelIndex() == MI_GANG7B)
		veh->m_nRadioStation = DMAudio.GetFavouriteRadioStation();
	else if ((modelInfo->radio1 == 9 || veh->m_nRadioStation != modelInfo->radio1) &&
		(modelInfo->radio2 == 9 || veh->m_nRadioStation != modelInfo->radio2)) {
		if (CGeneral::GetRandomNumberInRange(0, 2) == 0)
			m_pMyVehicle->SetRadioStation(modelInfo->radio1);
		else
			m_pMyVehicle->SetRadioStation(modelInfo->radio2);
		CVehicle *myVehicle = m_pMyVehicle;
		if (myVehicle->m_nRadioStation == 9)
			myVehicle->m_nRadioStation = CGeneral::GetRandomNumber() % 9;
	}
}

void
CPed::WarpPedIntoCar(CVehicle *car)
{
	if (GetPedState() == PED_FACE_PHONE)
		QuitEnteringCar();
	RemoveFromVehicle(PED_UNK_69);
	SetInVehicle(true);
	SetMyVehicle(car);
	SetPedState(PED_DRIVING);
	SetCarInObjective(car);
	bUsesCollision = false;
	bIsInTheAir = false;
	bVehExitWillBeInstant = true;
	if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER)
		car->SetDriver(this);
	else if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
		if (car->m_vehType == VEHICLE_TYPE_BIKE && !car->GetPassenger(0))
			car->SetPassenger(0, this);
		if (!car->GetPassenger(0))
			car->SetPassenger(0, this);
		else if (!car->GetPassenger(1))
			car->SetPassenger(1, this);
		else if (!car->GetPassenger(2))
			car->SetPassenger(2, this);
		else if (!car->GetPassenger(3))
			car->SetPassenger(3, this);
	} else
		return;
	if (IsPlayer()) {
		AudioManager.PlayerJustGotInCar();
		CCarCtrl::RegisterVehicleOfInterest(car);
	}
	if (car->pDriver && car->pDriver->IsPlayer())
		car->SetStatus(STATUS_PLAYER);
	else
		car->SetStatus(STATUS_PHYSICS);
	CWorld::Remove(this, 2);
	CVector pos = car->GetPosition();
	SetPosition(pos);
	CWorld::Add(this);
	if (car->bIsAmbulanceOnDuty) {
		car->bIsAmbulanceOnDuty = false;
		--CCarCtrl::NumAmbulancesOnDuty;
	}
	if (car->bIsFireTruckOnDuty) {
		car->bIsFireTruckOnDuty = false;
		--CCarCtrl::NumFiretrucksOnDuty;
	}
	if (!car->bEngineOn) {
		car->bEngineOn = true;
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_ENGINE_START, 1.0f);
	}
	RslAnimBlendElementGroupSetBlendDeltas((RslElementGroup *)m_rslObject, ASSOC_PARTIAL, -1000.0f);
	AddInCarAnims(car, car->pDriver == this);
	RemoveWeaponWhenEnteringVehicle();
	if (car->bIsBus)
		bRenderPedInCar = false;
}

void
CPed::WarpPedIntoCarAsPassenger(CVehicle *car, int32 seat)
{
	if (GetPedState() == PED_FACE_PHONE)
		QuitEnteringCar();
	RemoveFromVehicle(PED_UNK_69);
	SetInVehicle(true);
	SetMyVehicle(car);
	SetPedState(PED_PASSENGER);
	SetCarInObjective(car);
	bUsesCollision = false;
	bIsInTheAir = false;
	bVehExitWillBeInstant = true;
	if (car->m_vehType == VEHICLE_TYPE_BIKE) {
		if (!car->GetPassenger(0))
			car->SetPassenger(0, this);
	} else if (seat >= 0) {
		if (!car->GetPassenger(seat))
			car->SetPassenger(seat, this);
	} else if (!car->GetPassenger(0))
		car->SetPassenger(0, this);
	else if (!car->GetPassenger(1))
		car->SetPassenger(1, this);
	else if (!car->GetPassenger(2))
		car->SetPassenger(2, this);
	else if (!car->GetPassenger(3))
		car->SetPassenger(3, this);
	if (IsPlayer()) {
		AudioManager.PlayerJustGotInCar();
		CCarCtrl::RegisterVehicleOfInterest(car);
	}
	if (car->pDriver && car->pDriver->IsPlayer())
		car->SetStatus(STATUS_PLAYER);
	else
		car->SetStatus(STATUS_PHYSICS);
	CWorld::Remove(this, 2);
	CVector pos = car->GetPosition();
	SetPosition(pos);
	CWorld::Add(this);
	if (car->bIsAmbulanceOnDuty) {
		car->bIsAmbulanceOnDuty = false;
		--CCarCtrl::NumAmbulancesOnDuty;
	}
	if (car->bIsFireTruckOnDuty) {
		car->bIsFireTruckOnDuty = false;
		--CCarCtrl::NumFiretrucksOnDuty;
	}
	if (!car->bEngineOn) {
		car->bEngineOn = true;
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_ENGINE_START, 1.0f);
	}
	RslAnimBlendElementGroupSetBlendDeltas((RslElementGroup *)m_rslObject, ASSOC_PARTIAL, -1000.0f);
	AddInCarAnims(car, car->pDriver == this);
	RemoveWeaponWhenEnteringVehicle();
	if (car->bIsBus)
		bRenderPedInCar = false;
	bChangedSeat = true;
}

bool
CPed::HasAttractor() const
{
	return m_attractor != nil;
}

void
CPed::SetNewAttraction(CPedAttractor *pAttractor, const CVector &pos, float heading, float time, int32 qid)
{
	if (!m_attractor)
		m_attractor = pAttractor;
	if (pAttractor != m_attractor)
		return;
	switch (pAttractor->GetEffect()->pedattr.type) {
	case ATTRACTOR_SEAT:
		SetObjective(OBJECTIVE_GOTO_SEAT_ON_FOOT, heading, pos);
		SetObjectiveTimer(time);
		m_positionInQueue = qid;
		break;
	case ATTRACTOR_ATM:
		SetObjective(OBJECTIVE_GOTO_ATM_ON_FOOT, heading, pos);
		SetObjectiveTimer(time);
		m_positionInQueue = qid;
		break;
	case ATTRACTOR_STOP:
		SetObjective(OBJECTIVE_GOTO_BUS_STOP_ON_FOOT, heading, pos);
		SetObjectiveTimer(time);
		m_positionInQueue = qid;
		break;
	case ATTRACTOR_PIZZA:
		SetObjective(OBJECTIVE_GOTO_PIZZA_ON_FOOT, heading, pos);
		SetObjectiveTimer(time);
		m_positionInQueue = qid;
		break;
	case ATTRACTOR_SHELTER:
		SetObjective(OBJECTIVE_GOTO_SHELTER_ON_FOOT, heading, pos);
		SetObjectiveTimer(time);
		m_positionInQueue = qid;
		break;
	case ATTRACTOR_ICECREAM:
		SetObjective(OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT, heading, pos);
		SetObjectiveTimer(time);
		m_positionInQueue = qid;
		break;
	}
}

CEntity *
CPed::AttachPedToEntity(CEntity *ent, CVector offset, uint16 type, float rot, eWeaponType weapon)
{
	if (!ent)
		return NULL;
	if (InVehicle())
		return NULL;
	m_attachedTo = ent;
	m_attachedTo->RegisterReference(&m_attachedTo);
	m_vecAttachOffset = offset;
	m_attachType = type;
	m_attachRotStep = rot;
	if (IsPlayer())
		bUsesCollision = false;
	else if (ent->IsVehicle())
		m_pCollidingEntity = ent;
	if (IsPlayer()) {
		m_objective = OBJECTIVE_NONE;
		m_prevObjective = OBJECTIVE_NONE;
	}
	SetStoredState();
	SetPedState(PED_IDLE);
	BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, 1000.0f);
	if (m_storedWeapon == WEAPONTYPE_UNIDENTIFIED) {
		m_storedWeapon = GetWeapon()->m_eWeaponType;
		m_attachWepAmmo = GetWeapon()->m_nAmmoTotal;
	}
	m_weaponTypeBeforeAttachment = GetWeaponInSlot(GetWeaponSlot(weapon)).m_eWeaponType;
	uint32 ammo = GetWeaponInSlot(GetWeaponSlot(weapon)).m_nAmmoTotal;
	m_weaponAmmoBeforeAttachment = ammo;
	if (IsPlayer()) {
		CPlayerPed *player = (CPlayerPed *)this;
		player->GiveWeapon(weapon, 30000, true);
		player->m_nSelectedWepSlot = weapon;
		player->MakeChangesForNewWeapon(weapon);
		if (!player->bForcedFreeAim) {
			TheCamera.SetNewPlayerWeaponMode(CCam::MODE_HELICANNON_1STPERSON, 0, 0);
			player->SetPedState(PED_SNIPER_MODE);
		}
	} else
		GiveWeapon(weapon, 30000, true);
	SetCurrentWeapon(weapon);
	PositionAttachedPed();
	SetPointGunAt(NULL);
	if (IsPlayer() && FindPlayerPed()->bForcedFreeAim && m_attachedTo) {
		// the aim starts in front of the ped and the ped looks there
		CWeaponInfo *info = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
		CVector pos;
		GetPedBoneWorldPosition(pos, 6);
		switch (m_attachType) {
		case LOCALDIR_FRONT: pos += info->m_fRange * m_attachedTo->GetForward(); break;
		case LOCALDIR_LEFT: {
			pos += -m_attachedTo->GetRight() * info->m_fRange;
			break;
		}
		case LOCALDIR_BACK: {
			pos += -m_attachedTo->GetForward() * info->m_fRange;
			break;
		}
		case LOCALDIR_RIGHT: pos += info->m_fRange * m_attachedTo->GetRight(); break;
		}
		FindPlayerPed()->GetFreeAimTarget()->SetPosition(pos);
		CEntity *aimTarget = FindPlayerPed()->GetFreeAimTarget();
		CVector dir =
			aimTarget->GetPosition() - TheCamera.Cams[TheCamera.ActiveCam].GetFreeAimPositionAbovePlayer(this);
		float aimAngle = CGeneral::GetAngleBetweenPoints(dir.x, dir.y, 0.0f, 0.0f);
		float pedAngle = CGeneral::GetAngleBetweenPoints(GetForward().x, GetForward().y, 0.0f, 0.0f);
		float diff = CGeneral::LimitAngle(aimAngle - pedAngle);
		if (diff <= -110.0f || diff >= 110.0f) {
			dir.Normalise();
			m_fRotationCur = atan2f(-dir.x, dir.y);
			m_fRotationDest = m_fRotationCur;
		}
		CPlayerPed *player = FindPlayerPed();
		player->m_vecLastVehiclePos =
			player->m_attachedTo ? player->m_attachedTo->GetPosition() : CVector(0.0f, 0.0f, 0.0f);
	}
	return ent;
}

void
CPed::DettachPedFromEntity()
{
	CEntity *pVehicleAttachedTo = m_attachedTo;
	m_attachedTo = NULL;
	if (GetPedState() == PED_DIE) {
		m_pCollidingEntity = pVehicleAttachedTo;
		ApplyMoveForce(pVehicleAttachedTo->GetForward() * -4.0f + CVector(0.0f, 0.0f, 1.0f) * 4.0f);
		bIsStanding = false;
	} else if (GetPedState() != PED_DEAD) {
		if (GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED)
			RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nModelId);
		if (IsPlayer()) {
			RestorePreviousState();
			BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, 1000.0f);
			bUsesCollision = true;
		} else
			m_pCollidingEntity = NULL;
		if (m_storedWeapon != WEAPONTYPE_UNIDENTIFIED) {
			if (m_weaponTypeBeforeAttachment != WEAPONTYPE_UNIDENTIFIED) {
				GetWeapon()->m_eWeaponType = m_weaponTypeBeforeAttachment;
				GetWeapon()->m_nAmmoTotal = m_weaponAmmoBeforeAttachment;
				m_weaponTypeBeforeAttachment = WEAPONTYPE_UNIDENTIFIED;
				m_weaponAmmoBeforeAttachment = 0;
			} else {
				GetWeapon()->m_nAmmoInClip = 0;
				GetWeapon()->m_nAmmoTotal = 0;
			}
			SetCurrentWeapon(m_storedWeapon);
			GetWeapon()->m_nAmmoTotal = m_attachWepAmmo;
			m_storedWeapon = WEAPONTYPE_UNIDENTIFIED;
		}
		if (!IsPlayer())
			SetJump();
	}
}

void
CPed::PositionAttachedPed()
{
	if (!m_attachedTo)
		return;
	CMatrix targetMat, rotMatrix;
	targetMat = m_attachedTo->GetMatrix();
	CVector pos = Multiply3x3(m_attachedTo->GetMatrix(), m_vecAttachOffset) + m_attachedTo->GetPosition();
	targetMat.px = pos.x;
	targetMat.py = pos.y;
	targetMat.pz = pos.z;
	if (bPlaysAnim414) {
		rotMatrix.SetRotateZ(m_fRotationCur);
		switch (m_attachType) {
		case LOCALDIR_FRONT: rotMatrix.SetRotateZ(0.0f); break;
		case LOCALDIR_LEFT: rotMatrix.SetRotateZ(HALFPI); break;
		case LOCALDIR_BACK: rotMatrix.SetRotateZ(PI); break;
		case LOCALDIR_RIGHT: rotMatrix.SetRotateZ(-HALFPI); break;
		}
	} else {
		float objAngle = m_attachedTo->GetForward().Heading();
		if (!IsPlayer() || GetFight(this)->bIsHeld) {
			float targetAngle = objAngle;
			switch (m_attachType) {
			case LOCALDIR_FRONT: break;
			case LOCALDIR_LEFT: targetAngle += HALFPI; break;
			case LOCALDIR_BACK: targetAngle += PI; break;
			case LOCALDIR_RIGHT: targetAngle -= HALFPI; break;
			}
			targetAngle = CGeneral::LimitRadianAngle(targetAngle);
			m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
			float neededTurn = m_fRotationCur - targetAngle;
			if (neededTurn > PI)
				neededTurn -= TWOPI;
			else if (neededTurn < -PI)
				neededTurn += TWOPI;
			if (neededTurn > m_attachRotStep)
				m_fRotationCur = targetAngle + m_attachRotStep;
			else if (neededTurn < -m_attachRotStep)
				m_fRotationCur = targetAngle - m_attachRotStep;
			m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
		}
		rotMatrix.SetRotateZ(m_fRotationCur - objAngle);
	}
	targetMat *= rotMatrix;
	GetMatrix() = targetMat;
	if (m_attachedTo->IsVehicle() || m_attachedTo->IsObject()) {
		SetMoveSpeed(((CPhysical *)m_attachedTo)->GetMoveSpeed());
		m_vecTurnSpeed = ((CPhysical *)m_attachedTo)->m_vecTurnSpeed;
	}
}

void
CPed::Undress(char *name)
{
	int32 mi = GetModelIndex();
	CAnimBlendAssociation *pAnim = GetAnimAssociation((RslElementGroup *)m_rslObject, ANIM_STD_PHONE_OUT);
	if (pAnim)
		FinishTalkingOnMobileCB(pAnim, this);
	DeleteRslObject();
	if (IsPlayer())
		mi = MI_PLAYER;
	CModelInfo::GetModelInfo(name, &mi);
	if (IsPlayer()) {
		CStreaming::SetMissionDoesntRequireModel(GetModelIndex());
		CStreaming::SetAmbientMissionDoesntRequireModel(GetModelIndex());
	}
	m_modelIndex = mi;
	CStreaming::RequestModel(mi, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED, "Ped");
	int32 i;
	for (i = 0; name[i] != '\0'; i++)
		gPlayerModelName[i] = name[i];
	gPlayerModelName[i] = '\0';
	CWorld::Remove(this, 2);
}

// 0x4ABEB0, name ours; two model numbers were never filled in
struct sBikeSeatOffset {
	int32 model;
	float y, z;
};
extern const sBikeSeatOffset aBikeSeatOffsets[6] = { { 212, 0.16f, 0.025f }, { 205, 0.11f, 0.099f },
	{ 229, 0.11f, 0.095f }, { -968, 0.11f, 0.095f }, { -969, 0.11f, 0.095f }, { 0, 0.0f, 0.0f } };

void
CPed::Dress()
{
	int mi = GetModelIndex();
	m_modelIndex = -1;
	SetModelIndex(mi);
	SetPedState(PED_IDLE);
	SetLastPedState(PED_NONE);
	m_objective = OBJECTIVE_NONE;
	m_prevObjective = OBJECTIVE_NONE;
	SetWaitState(WAITSTATE_FALSE, NULL, false);
	CWorld::Add(this);
	RestoreHeadingRate();
}

void
CPed::Say(uint16 audio, int32 time)
{
	if (m_delayedSoundID == -1) {
		m_delayedSoundID = audio;
		m_delayedSoundTimer = CTimer::GetTimeInMilliseconds() + time;
	}
}

uint16
CPed::GetTeam()
{
	return m_nTeam;
}

void
CPed::AdjustFrontSeatPosition(CVector &pos)
{
	if (!m_pMyVehicle || m_pMyVehicle->m_vehType != VEHICLE_TYPE_BIKE)
		return;
	if (m_nPedType == PEDTYPE_SPECIAL && GetModelIndex() == MI_HMOTR) {
		pos.z += 0.11f;
		pos.y -= 0.3f;
		return;
	}
	if (IsFemale()) {
		for (int32 i = 0; i < 6; i++)
			if (aBikeSeatOffsets[i].model == m_pMyVehicle->GetModelIndex()) {
				pos.y += aBikeSeatOffsets[i].y;
				pos.z += aBikeSeatOffsets[i].z;
				return;
			}
	}
}

// a vehicle of another player in a network game ran the ped over; the force is not used
void
CPed::KillPedWithNetVehicle(CEntity *entity, float)
{
	CNetVehicle *veh = (CNetVehicle *)entity;
	bIsStanding = false;
	CVector2D speed = veh->GetState()->m_vecMoveSpeed;
	float force = speed.Magnitude();
	int32 damageDir = GetLocalDirection(speed);
	force = SQR(force * 5.0f + 1.0f) * veh->m_fMass;
	float damage = force * 0.005f;
	damage *= 3.0f;
	if (veh->m_fMass > 3000.0f)
		damage = 1000.0f;
	InflictDamage(veh, WEAPONTYPE_RAMMEDBYCAR, damage, PEDPIECE_TORSO, damageDir);
	SetFall(0, (AnimationId)(damageDir + ANIM_STD_HIGHIMPACT_FRONT), true);
	SetHeading(veh->GetHeading());
	m_getUpTimer = CTimer::GetTimeInMilliseconds() + 250;
	m_pCollidingEntity = veh;
	if (m_pCollidingEntity)
		m_pCollidingEntity->RegisterReference(&m_pCollidingEntity);
	bKnockedUpIntoAir = true;
	bCollidesWithEntities = false;

	CColModel *col = CModelInfo::ms_modelInfoPtrs[veh->GetModelIndex()]->GetColModel();
	const CVector &max = col->boundingBox.max;
	float carLength = col->boundingBox.min.y;
	float maxY = max.y;
	float carHighestZ = max.z;
	if (veh->GetForward().z < -0.2f) {
		CVector highest = veh->GetPosition() + carHighestZ * veh->GetUp() + carLength * veh->GetForward();
		carHighestZ = highest.z;
		carLength = maxY - carLength;
	} else if (veh->GetForward().z > 0.1f) {
		CVector highest = veh->GetPosition() + carHighestZ * veh->GetUp() + maxY * veh->GetForward();
		carHighestZ = highest.z;
		carLength = maxY;
		float highestZDist = carHighestZ - GetPosition().z;
		if (highestZDist > 0.0f) {
			GetMatrix().pz += highestZDist * 0.5f;
			carHighestZ += (carHighestZ - GetPosition().z) * 0.25f;
		}
	} else {
		CVector highest = veh->GetPosition() + carHighestZ * veh->GetUp();
		carHighestZ = highest.z;
		carLength = CModelInfo::ms_modelInfoPtrs[veh->GetModelIndex()]->GetColModel()->boundingBox.max.y;
	}
	float time = carLength / veh->GetMoveSpeed().Magnitude();
	float jumpSpeed = (carHighestZ - GetPosition().z) / time;
	jumpSpeed *= (CGeneral::GetRandomNumber() & 0xFF) * 0.002f + 1.5f;
	CVector newSpeed;
	newSpeed = veh->GetMoveSpeed();
	newSpeed.Normalise();
	newSpeed = newSpeed * (jumpSpeed * 0.2f);
	if (damageDir == LOCALDIR_LEFT || damageDir == LOCALDIR_RIGHT)
		newSpeed.z += jumpSpeed * 1.5f;
	else
		newSpeed.z += jumpSpeed;
	SetMoveSpeed(newSpeed);
}

void
CPed::HoldPosition()
{
	unk_78B = 2;
}

void
LoadScriptAnimBlock(int32 id)
{
	CStreaming::RequestAnim(0, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED);
	CStreaming::LoadAllRequestedModels(false);
}

void
RemoveScriptAnimBlock(int32 id)
{
}

void
CPed::NailToSubwayTracks()
{
	int32 node = gpThePaths->FindNodeClosestToCoors(GetPosition(), PATH_PED, 999999.9f, true);
	if (node < 0)
		return;
	CTrackNode *trackNode = GetNearestTrackNode(GetPosition());
	if (!trackNode)
		return;
	CVector pos = CVector(trackNode->x, trackNode->y, trackNode->z);
	if ((pos - GetPosition()).MagnitudeSqr() < gpThePaths->m_pathNodes[node].GetPosition().MagnitudeSqr()) {
		CPedPlacement::FindZCoorForPed(&pos, false);
		GetMatrix().SetTranslate(pos); // 26ba98: also resets the rotation
		SetMoveSpeed(0.0f, 0.0f, 0.0f);
		bCollidesWithEntities = 0;
		m_nSubwayNailTime = CTimer::GetTimeInMilliseconds() + 5000;
		m_bNailedToSubwayTracks = 1;
	}
}

void
CPed::FadeOutWrongAnims(RslElementGroup *clump)
{
	CAnimBlendAssociation *next = RslAnimBlendElementGroupGetFirstAssociation(clump);
	while (next) {
		CAnimBlendAssociation *assoc = next;
		next = next->next;
		switch (assoc->animId) {
		case ANIM_STD_HIGHIMPACT_FRONT:
		case ANIM_STD_HIGHIMPACT_LEFT:
		case ANIM_STD_HIGHIMPACT_BACK:
		case ANIM_STD_HIGHIMPACT_RIGHT:
		case ANIM_STD_DROWN: break;
		case ANIM_SWIM_IDLE:
		case ANIM_SWIM_WALK:
		case ANIM_SWIM_RUN:
		case ANIM_SWIM_RUNFAST:
		case ANIM_SWIM_RUNSTOP1:
		case ANIM_SWIM_RUNSTOP2:
		case ANIM_SWIM_STARTWALK:
		case ANIM_SWIM_CLIMB_HOLD:
		case ANIM_SWIM_CLIMB_PULLUP:
		case ANIM_SWIM_CLIMB_KNEE:
		case ANIM_SWIM_CLIMB_STANDUP:
			if (!GetIsInWater() && !IsPlayer()) {
				assoc->SetBlendDelta(-8.0f);
				assoc->flags |= ASSOC_DELETEFADEDOUT;
			}
			break;
		case ANIM_STD_WALK:
		case ANIM_STD_RUN:
		case ANIM_STD_RUNFAST:
		case ANIM_STD_IDLE:
		case ANIM_STD_STARTWALK:
		case ANIM_STD_RUNSTOP1:
		case ANIM_STD_RUNSTOP2:
		case ANIM_STD_FIGHT_IDLE:
			if (GetIsInWater() && !IsPlayer()) {
				assoc->SetBlendDelta(-8.0f);
				assoc->flags |= ASSOC_DELETEFADEDOUT;
			}
			break;
		default:
			if (GetIsInWater() && !assoc->HasFlag(ASSOC_SWIM)) {
				assoc->SetBlendDelta(-1000.0f);
				assoc->flags |= ASSOC_DELETEFADEDOUT;
			}
			break;
		}
	}
}

void
CPed::MapSwimAnim(RslElementGroup *clump, AssocGroupId *group, AnimationId *anim)
{
	switch (*anim) {
	case ANIM_STD_IDLE:
	case ANIM_STD_FIGHT_IDLE:
		*group = ASSOCGRP_SWIM;
		*anim = ANIM_SWIM_IDLE;
		break;
	case ANIM_STD_WALK:
		*group = ASSOCGRP_SWIM;
		*anim = ANIM_SWIM_WALK;
		break;
	case ANIM_STD_RUN:
		*group = ASSOCGRP_SWIM;
		*anim = ANIM_SWIM_RUN;
		break;
	case ANIM_STD_RUNFAST:
		*group = ASSOCGRP_SWIM;
		*anim = ANIM_SWIM_RUNFAST;
		break;
	case ANIM_STD_STARTWALK:
		*group = ASSOCGRP_SWIM;
		*anim = ANIM_SWIM_STARTWALK;
		break;
	case ANIM_STD_RUNSTOP1:
		*group = ASSOCGRP_SWIM;
		*anim = ANIM_SWIM_RUNSTOP1;
		break;
	case ANIM_STD_RUNSTOP2:
		*group = ASSOCGRP_SWIM;
		*anim = ANIM_SWIM_RUNSTOP2;
		break;
	}
}

void
CPed::UnmapSwimAnim(RslElementGroup *clump, AssocGroupId *group, AnimationId *anim)
{
	IsPlayer(); // not used
	if (!IsPlayer())
		*group = ASSOCGRP_STD;
	else
		*group = GetGroupForWeapon();
	switch (*anim) {
	case ANIM_SWIM_IDLE: *anim = ANIM_STD_IDLE; break;
	case ANIM_SWIM_WALK: *anim = ANIM_STD_WALK; break;
	case ANIM_SWIM_RUN: *anim = ANIM_STD_RUN; break;
	case ANIM_SWIM_RUNFAST: *anim = ANIM_STD_RUNFAST; break;
	case ANIM_SWIM_STARTWALK: *anim = ANIM_STD_STARTWALK; break;
	case ANIM_SWIM_RUNSTOP1:
		*group = ASSOCGRP_STD;
		*anim = ANIM_STD_RUNSTOP1;
		break;
	case ANIM_SWIM_RUNSTOP2:
		*group = ASSOCGRP_STD;
		*anim = ANIM_STD_RUNSTOP2;
		break;
	}
}

void
CPed::ResolveAnim(RslElementGroup *clump, AssocGroupId *group, AnimationId *anim)
{
	if (GetIsInWater())
		MapSwimAnim(clump, group, anim);
	if (GetPedState() == PED_FIGHT && (GetWeaponBit() & WEAPONBIT(UNARMED)) && *anim == ANIM_STD_IDLE) {
		*group = ASSOCGRP_STD;
		*anim = ANIM_STD_FIGHT_IDLE;
	}
	if (!IsPlayer() &&
		(GetWeaponBit() &
			(WEAPONBIT(SHOTGUN) | WEAPONBIT(SPAS12_SHOTGUN) | WEAPONBIT(STUBBY_SHOTGUN) | WEAPONBIT(M4) |
				WEAPONBIT(RUGER) | WEAPONBIT(M60) | WEAPONBIT(MINIGUN))) &&
		(uint32)*anim <= ANIM_STD_STARTWALK && (uint32)*anim >= ANIM_STD_WALK)
		*group = ASSOCGRP_PLAYER2ARMED;
	if (!IsPlayer() && m_nPedType != PEDTYPE_COP && (GetWeaponBit() & WEAPONBIT(COLT45)) && *anim == ANIM_STD_IDLE)
		*group = ASSOCGRP_PLAYER1ARMED;
	if (IsPlayer() && *group == ASSOCGRP_UZI && *anim == ANIM_WEAPON_FIRE &&
		(GetWeapon()->m_eWeaponType == WEAPONTYPE_SILENCED_INGRAM || GetWeapon()->m_eWeaponType == WEAPONTYPE_TEC9))
		*group = ASSOCGRP_PLAYER_TEC;
}

CAnimBlendAssociation *
CPed::BlendAnimation(RslElementGroup *clump, AssocGroupId group, AnimationId anim, float delta)
{
	FadeOutWrongAnims(clump);
	ResolveAnim(clump, &group, &anim);
	CAnimBlendAssociation *assoc = GetVehicleAnim();
	if (assoc && (assoc->animId != anim || assoc->groupId != group))
		SetVehicleAnim(nil);
	return CAnimManager::Instance()->BlendAnimation(clump, group, anim, delta);
}

CAnimBlendAssociation *
CPed::AddAnimation(RslElementGroup *clump, AssocGroupId group, AnimationId anim)
{
	FadeOutWrongAnims(clump);
	ResolveAnim(clump, &group, &anim);
	return CAnimManager::Instance()->AddAnimation(clump, group, anim);
}

CAnimBlendAssociation *
CPed::GetAnimAssociation(RslElementGroup *clump, int32 anim)
{
	AssocGroupId group = ASSOCGRP_STD;
	ResolveAnim(clump, &group, (AnimationId *)&anim);
	return RslAnimBlendElementGroupGetAssociation(clump, anim);
}

// The arguments of this one were still copied in the original, the lines themselves were not drawn any more. Name ours
static inline void
DebugLine(CVector from, CVector to)
{
}

// Something in front of the ped to jump onto: a steep wall not too far away, room above the ped, and a flat top (or a
// vehicle) behind the edge
void
CPed::FindLedge(sLedge *ledge)
{
	CColPoint point;
	float height = GetColModel()->boundingSphere.radius * 0.5f;
	CVector from = GetPosition() + GetUp() * height + GetForward() * 0.24f;
	bool miss;
	CVector dir = GetForward() * 1.5f;
	if ((miss = !CWorld::ProcessLineOfSight(
			 from, from + dir, point, ledge->entity, true, true, false, true, false, false))) {
		from = GetPosition() + GetForward() * 0.24f;
		if ((miss = !CWorld::ProcessLineOfSight(
				 from, from + dir, point, ledge->entity, true, true, false, true, false, false))) {
			ledge->found = false;
			return;
		}
	}
	CVector toWall = point.point - from;
	ledge->distance = toWall.Magnitude2D();
	toWall.Normalise();
	CVector normal = point.GetNormal();
	normal.z = 0.0f;
	normal.Normalise();
	float dot;
	{
		dot = DotProduct(-normal, toWall);
		bool facing = false;
		CVector side = CrossProduct(normal, CVector(0.0f, 0.0f, 1.0f));
		if (DotProduct(side, toWall) > 0.0f) {
			if (dot > 0.88f)
				facing = true;
		} else if (dot > 0.939f)
			facing = true;
		if (!facing) {
			ledge->found = false;
			return;
		}
	}
	if (ledge->entity->IsVehicle())
		DebugLine(from, point.point);
	else
		DebugLine(from, point.point);

	CVector above = GetUp() * 2.0f;
	if ((miss = !CWorld::GetIsLineOfSightClear(from, from + above, true, true, false, true, false, false))) {
		DebugLine(from, from + above);
		ledge->found = false;
		return;
	}
	DebugLine(from, from + above);
	dir = GetForward() * (ledge->distance + 0.1f) + from;
	CEntity *entity;
	if ((miss = !CWorld::ProcessVerticalLine(
			 above + dir, dir.z, point, entity, true, true, false, true, false, false, nil))) {
		DebugLine(above + dir, dir);
		ledge->found = false;
		return;
	}
	DebugLine(above + dir, point.point);
	if (entity == nil || !entity->IsVehicle()) {
		dot = DotProduct(point.GetNormal(), CVector(0.0f, 0.0f, 1.0f));
		if (dot < 0.866f) {
			ledge->found = false;
			return;
		}
	}
	ledge->pos = point.point;
	ledge->pos -= GetForward() * 0.1f;
	ledge->found = true;
}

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

void
CPed::Die()
{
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
		SetVehicleAnim(CAnimManager::Instance()->AddAnimation(GetClump(), ASSOCGRP_HELI, ANIM_HELI_HOLD));
		bPlaysAnim414 = true;
	}
	if (!aim) {
		if (GetVehicleAnim() && GetVehicleAnim()->animId == ANIM_HELI_AIM) {
			GetVehicleAnim()->blendDelta = -1000.0f;
			SetVehicleAnim(CAnimManager::Instance()->BlendAnimation(GetClump(), ASSOCGRP_HELI, ANIM_HELI_HOLD, 1.0f));
		}
	} else if (target) {
		CVector dir = target->GetPosition() - GetPosition();
		dir.Normalise();
		dir.z = 0.0f;
		if (GetVehicleAnim() && GetVehicleAnim()->animId == ANIM_HELI_HOLD)
			GetVehicleAnim()->blendDelta = -1000.0f;
		SetVehicleAnim(CAnimManager::Instance()->BlendAnimation(GetClump(), ASSOCGRP_HELI, ANIM_HELI_AIM, 1.0f));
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

void
CPed::SetDistanceToCountSeekDone(float distance)
{
	m_distanceToCountSeekDone = distance;
	if (gbPathSeekForAll) {
		CSeekTargetEntity target(this);
		m_seek.m_nDoneDistance = distance / target.GetRadius() * 4.0f;
	}
}

void
CPed::SetSeekTarget(CEntity *target)
{
	if (m_pSeekTarget)
		m_pSeekTarget->CleanUpOldReference(&m_pSeekTarget);
	m_pSeekTarget = target;
	if (target) {
		SetPathDirTo(target->GetPosition());
		if (m_pSeekTarget)
			m_pSeekTarget->RegisterReference(&m_pSeekTarget);
	}
	if (gbPathSeekForAll && target == NULL)
		m_seek.Clear();
}

void
CPed::SetSeekPos(const CVector &pos)
{
	m_vecSeekPos = pos;
	SetPathDirTo(pos);
	if (gbPathSeekForAll) {
		if (pos.x != 0.0f || pos.y != 0.0f) {
			CPedSeek *seek = &m_seek;
			if (seek->m_nPhase) {
				CVector nextPos = seek->GetPos();
				CVector targetPos = seek->GetTargetPos();
			}
		} else
			m_seek.Clear();
	}
}

void
CPed::SetFleeFrom(CEntity *entity)
{
	if (m_fleeFrom)
		m_fleeFrom->CleanUpOldReference(&m_fleeFrom);
	m_fleeFrom = entity;
	if (entity)
		entity->RegisterReference(&m_fleeFrom);
	if (gbPathSeekForAll && entity == NULL)
		m_seek.Clear();
}

void
CPed::SetFleeFromPos(const CVector2D &pos)
{
	m_fleeFromPos.x = pos.x;
	m_fleeFromPos.y = pos.y;
	if (gbPathSeekForAll && pos.x == 0.0f && pos.y == 0.0f)
		m_seek.Clear();
}

void
CPed::SetNextPathNode(CPathNode *node)
{
	m_pNextPathNode = node;
	if (gbPathSeekForAll && node == NULL)
		m_seek.Clear();
}

void
CPed::SetThreatEntity(CEntity *entity)
{
	if (m_threatEntity)
		m_threatEntity->CleanUpOldReference(&m_threatEntity);
	m_threatEntity = entity;
	if (entity)
		entity->RegisterReference(&m_threatEntity);
}

void
CPed::SetEventOrThreat(const CVector2D &pos)
{
	m_eventOrThreat.x = pos.x;
	m_eventOrThreat.y = pos.y;
}

void
CPed::ClearNextPathNode()
{
	m_pNextPathNode = NULL;
}

bool
CPed::HasNextPathNode()
{
	if (gbPathSeekForAll)
		return !m_seek.IsFinished();
	return m_pNextPathNode != NULL;
}

void
CPed::GetNextPathNodePos(CVector2D &pos)
{
	if (gbPathSeekForAll)
		pos = CVector2D(m_seek.GetPos());
	else
		m_pNextPathNode->GetPosition2D(pos);
}

void
CPed::GetNextPathNodePos(CVector &pos)
{
	if (gbPathSeekForAll)
		pos = m_seek.GetPos();
	else
		m_pNextPathNode->GetPosition(pos);
}

void
CPed::SetPathNodeTimer(uint32 time)
{
	m_pathNodeTimer = time;
}

uint32
CPed::GetPathNodeTimer()
{
	return m_pathNodeTimer;
}

CVector
CPed::GetFollowPathDestPos()
{
	if (gbPathSeekForAll)
		return m_seek.GetPos();
	return m_followPathDestPos;
}

void
CPed::SetFollowPathDestPos(const CVector &pos)
{
	if (!gbPathSeekForAll)
		m_followPathDestPos = pos;
}

CEntity *
CPed::GetSeekTarget()
{
	if (gbPathSeekForAll)
		return m_seek.GetTarget();
	return m_pSeekTarget;
}

CVector
CPed::GetSeekPos()
{
	if (gbPathSeekForAll)
		return m_seek.GetTargetPos();
	return m_vecSeekPos;
}

CEntity *
CPed::GetFleeFrom()
{
	if (gbPathSeekForAll)
		return m_seek.GetTarget();
	return m_fleeFrom;
}

CVector2D
CPed::GetFleeFromPos()
{
	if (gbPathSeekForAll)
		return CVector2D(m_seek.GetTargetPos());
	return m_fleeFromPos;
}

void
CPed::SetSeekPosFromTarget()
{
	if (!gbPathSeekForAll)
		m_vecSeekPos = m_pSeekTarget->GetPosition();
}

CEntity *
CPed::GetThreatEntity()
{
	return m_threatEntity;
}

CVector2D
CPed::GetEventOrThreat()
{
	return m_eventOrThreat;
}

void
CPed::SetFollowPathWalkAroundEnt(CEntity *entity)
{
	if (m_followPathWalkAroundEnt)
		m_followPathWalkAroundEnt->CleanUpOldReference(&m_followPathWalkAroundEnt);
	m_followPathWalkAroundEnt = entity;
	if (entity)
		entity->RegisterReference(&m_followPathWalkAroundEnt);
}

CEntity *
CPed::GetFollowPathWalkAroundEnt()
{
	if (gbPathSeekForAll)
		return NULL;
	return m_followPathWalkAroundEnt;
}

CVector
CPed::GetNextPathNodeOffsetPos()
{
	if (gbPathSeekForAll)
		return m_seek.GetPos();
	return CPathFind::TakeWidthIntoAccountForWandering(m_pNextPathNode, m_randomSeed);
}

CVector2D
CPed::GetFollowPathNodePos()
{
	if (gbPathSeekForAll)
		return CVector2D(m_seek.GetPos());
	return CVector2D(m_pathNodesToGo[m_nCurPathNodeId]->GetPosition());
}

void
CPed::SetSeekPosFromFollowPathNode()
{
	if (!gbPathSeekForAll) {
		CVector2D pos = GetFollowPathNodePos();
		SetSeekPos(CVector(pos.x, pos.y, GetPosition().z));
	}
}

bool
CPed::NextPathNodeCrossesRoad()
{
	if (gbPathSeekForAll)
		return m_seek.CrossesRoad();
	if (m_pLastPathNode && m_pNextPathNode && m_pLastPathNode != m_pNextPathNode &&
		gpThePaths->TestCrossesRoad(m_pLastPathNode, m_pNextPathNode))
		return true;
	return false;
}

bool
CPed::NextPathNodeHasTrafficLight()
{
	if (gbPathSeekForAll)
		return m_seek.HasTrafficLight();
	if (m_pLastPathNode && m_pNextPathNode && m_pLastPathNode != m_pNextPathNode &&
		gpThePaths->TestForPedTrafficLight(m_pLastPathNode, m_pNextPathNode))
		return true;
	return false;
}

void
CPed::SetLastPathNodeFromNext()
{
	if (!gbPathSeekForAll)
		m_pLastPathNode = m_pNextPathNode;
}

void
CPed::unk_218e38(CPathNode *node)
{
}

void
CPed::unk_218e40(CPathNode *node)
{
}

bool
CPed::IsNextPathNodeOther(CPathNode *node)
{
	if (gbPathSeekForAll)
		return false;
	if (m_pNextPathNode == NULL || m_pNextPathNode == node || m_pNextPathNode == m_pLastPathNode)
		return true;
	return false;
}

bool
CPed::FindNextWanderNode(uint8 oldDir, uint8 *newDir, bool skateable)
{
	if (gbPathSeekForAll)
		*newDir = 0;
	else {
		gpThePaths->FindNextNodeWandering(
			PATH_PED, GetPosition(), &m_pLastPathNode, &m_pNextPathNode, oldDir, newDir, skateable);
		if (!m_pNextPathNode)
			return false;
	}
	return true;
}

void
CPed::SetFollowPathAbortDist(float dist)
{
	if (gbPathSeekForAll)
		m_seek.SetDistances(dist, dist + 2.0f);
	else
		m_followPathAbortDist = dist;
}

float
CPed::GetFollowPathAbortDist()
{
	if (gbPathSeekForAll)
		return m_seek.m_nDistance;
	return m_followPathAbortDist;
}

bool
CPed::IsFollowPathFinished()
{
	if (gbPathSeekForAll)
		return m_seek.IsFinished();
	return m_nNumPathNodes == 0 || m_nCurPathNodeId >= m_nNumPathNodes || m_pathNodesToGo[m_nCurPathNodeId] == NULL;
}

void
CPed::SetFollowPathReached()
{
	if (gbPathSeekForAll)
		m_seek.SetReached();
}

void
CPed::SetSeekPosFromNextPathNode(float z)
{
	if (!gbPathSeekForAll) {
		CVector pos = GetNextPathNodeOffsetPos();
		pos.z += z;
		SetSeekPos(pos);
	}
}

void
CPed::SetPedInObjective(CPed *ped)
{
	if (gbPathSeekForAll)
		SetSeekTarget(ped);
	m_pedInObjective = ped;
}

void
CPed::SetLastPedState(PedState state)
{
	m_nLastPedState = state;
}

bool
CPed::CanBeInterrupted()
{
	bool result = false;
	if (GetPedState() != PED_FIGHT || !GetFight(this)->GetFightMove().CannotBeInterrupted())
		result = true;
	return result;
}

void
CPed::ChooseWalkAroundSide()
{
	bWalkAroundLeft = CGeneral::GetRandomNumberInRange(0, 2) == 0;
}

int32
CPed::WrapPathDir(int32 dir)
{
	if (dir >= 8)
		return 0;
	if (dir < 0)
		return 7;
	return dir;
}

void
CPed::TurnPathDir()
{
	int32 dir;
	if (bWalkAroundLeft)
		dir = WrapPathDir(m_nWalkAroundDir + 1);
	else
		dir = WrapPathDir(m_nWalkAroundDir - 1);
	m_nWalkAroundDir = dir;
}

void
CPed::TurnPathDirBack()
{
	int32 dir;
	if (bWalkAroundLeft)
		dir = WrapPathDir(m_nWalkAroundDir - 1);
	else
		dir = WrapPathDir(m_nWalkAroundDir + 1);
	m_nWalkAroundDir = dir;
}

bool
CPed::IsLyingOnGround()
{
	if (IsDead())
		return false;
	if (GetPedState() == PED_ARRESTED)
		return true;
	if (GetPedState() != PED_FALL)
		return false;
	return bFallenDown && !bGetUpAnimStarted;
}

void
CPed::SetPedState(PedState state)
{
	if (state == m_nPedState)
		return;
	switch (m_nPedState) {
	case PED_UNK_44: LeaveGrip(); break;
	case PED_FOLLOW_PATH:
		if (m_followPathTargetEnt) {
			m_followPathTargetEnt->CleanUpOldReference(&m_followPathTargetEnt);
			m_followPathTargetEnt = NULL;
		}
		ClearFollowPath();
		break;
	}
	if (state == PED_UNK_50)
		SetLastPedState(PED_UNK_50);
	if (state == PED_FIGHT)
		GetFight(this)->Start(this);
	m_nPedState = state;
	SetMoveAnim();
}

void
CPed::SetVehicleAnim(CAnimBlendAssociation *anim)
{
	m_pVehicleAnim = anim;
	if (anim) {
		m_nVehicleAnimGroup = anim->groupId;
		m_nVehicleAnimId = anim->animId;
	}
}

CAnimBlendAssociation *
CPed::GetVehicleAnim()
{
	return m_pVehicleAnim;
}

void
CPed::SetObstacle(const tPlayerTarget &target)
{
	if (m_obstacle.m_pEntity)
		m_obstacle.m_pEntity->CleanUpOldReference(&m_obstacle.m_pEntity);
	m_obstacle = target;
	if (m_obstacle.m_pEntity)
		m_obstacle.m_pEntity->RegisterReference(&m_obstacle.m_pEntity);
}

void
CPed::SetCharCreatedBy(uint32 createdBy)
{
	if (createdBy == CharCreatedBy)
		return;
	if (createdBy == MISSION_CHAR)
		CPopulation::ms_nTotalMissionPeds++;
	else if (CharCreatedBy == MISSION_CHAR)
		CPopulation::ms_nTotalMissionPeds--;
	CharCreatedBy = createdBy;
}

void
CPed::SetMyVehicle(CVehicle *vehicle)
{
	if (vehicle == m_pMyVehicle)
		return;
	CVehicle *oldVehicle = m_pMyVehicle;
	if (oldVehicle && vehicle) {
		if (oldVehicle->pDriver == this)
			oldVehicle->RemoveDriver();
		else
			oldVehicle->RemovePassenger(this);
		if (m_pMyVehicle)
			m_pMyVehicle->CleanUpOldReference((CEntity **)&m_pMyVehicle);
		m_pMyVehicle = NULL;
	}
	if (m_pMyVehicle)
		m_pMyVehicle->CleanUpOldReference((CEntity **)&m_pMyVehicle);
	m_pMyVehicle = vehicle;
	if (vehicle)
		vehicle->RegisterReference((CEntity **)&m_pMyVehicle);
}

void
CPed::SetCarInObjective(CVehicle *vehicle)
{
	if (m_carInObjective)
		m_carInObjective->CleanUpOldReference((CEntity **)&m_carInObjective);
	m_carInObjective = vehicle;
	if (vehicle)
		vehicle->RegisterReference((CEntity **)&m_carInObjective);
}

void
CPed::StopFight(CEntity *)
{
	if (!Fleeing() && !GetFight(this)->GetFightMove().bCannotBeInterrupted && GetPedState() == PED_FIGHT) {
		GetFight(this)->SetOpponent(this, nil, true);
		SetIdle();
	}
}

void
CPed::TalkInFight()
{
	if (GetFight(this)->m_opponent && GetFight(this)->m_opponent->IsPed()) {
		CPed *opponent = (CPed *)GetFight(this)->m_opponent;
		bool dead = opponent->DyingOrDead();
		if ((FindPlayerPed() == this || FindPlayerPed() == opponent) && !dead)
			Say(SOUND_PED_ATTACK);
	}
}

// A ped in a fight is put back when one of its spheres is in a wall: to the last place where the feet were free, or
// where all of it was
void
CPed::KeepFightOutOfWalls()
{
	if (m_nPedState == PED_FIGHT || GetFight(this)->m_opponent) {
		CEntity *hit = NULL;
		int32 sphere = FindCollidingSphere(&hit);
		if (hit && hit != m_pMyVehicle && m_nPedState != PED_DRIVING && !InVehicle()) {
			if (sphere >= 3) {
				if (GetFight(this)->bIsHolding)
					SetTranslateOnly(m_vecLastHoldPosOutOfWalls);
				else
					m_vecLastPosOutOfWalls = GetPosition();
			} else {
				if (GetFight(this)->bIsHolding)
					SetTranslateOnly(m_vecLastHoldPosOutOfWalls);
				else
					SetTranslateOnly(m_vecLastPosOutOfWalls);
			}
			return;
		}
	}
	m_vecLastPosOutOfWalls = GetPosition();
	m_vecLastHoldPosOutOfWalls = GetPosition();
}

CSector *
CPed::WaitForCollision()
{
	if (m_attachedTo)
		return NULL;
	return CPhysical::WaitForCollision();
}

bool
IsBikerGang(ePedType type)
{
	return type == PEDTYPE_GANG4;
}

bool
CPed::IsFreeToAttack(CPed *victim)
{
	if (m_nPedType == PEDTYPE_COP)
		return true;
	if (CharCreatedBy == MISSION_CHAR && bIsFreeToAttack)
		return true;
	bool notMelee = !GetWeapon()->IsTypeMelee();
	if (notMelee)
		return true;
	if (!victim->IsPlayer())
		return true;
	for (int i = 0; i < victim->m_numNearPeds; i++) {
		CPed *ped = victim->m_nearPeds[i];
		if (ped) {
			CVector dist = ped->GetPosition() - victim->GetPosition();
			if (dist.MagnitudeSqr() < 900.0f && ped->GetWeapon() && ped->GetWeapon()->IsTypeGun() &&
				ped->m_pPointGunAt == victim)
				return false;
		}
	}
	return true;
}

void
CPed::RemoveUnloadedAnims()
{
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend((RslElementGroup *)m_rslObject);
	CAnimBlendAssociation *assoc = (CAnimBlendAssociation *)data->link.next;
	while (assoc) {
		CAnimBlock *block = CAnimManager::Instance()->GetGroup(assoc->groupId)->animBlock;
		if (block == NULL || !block->isLoaded) {
			assoc->Remove();
			assoc = (CAnimBlendAssociation *)data->link.next;
		} else
			assoc = assoc->next;
	}
}

void
CPed::SetInVehicle(bool)
{
}

bool
CPed::IsInVehicleState()
{
	switch (GetPedState()) {
	case PED_ATTACK:
	case PED_AIM_GUN: return m_pMyVehicle && m_pMyVehicle->IsPassenger(this);
	case PED_ARRESTED: return m_objective != OBJECTIVE_LEAVE_CAR && m_objective != OBJECTIVE_LEAVE_CAR_AND_DIE;
	case PED_UNK_50:
	case PED_PASSENGER:
	case PED_DRIVING:
	case PED_DIE:
	case PED_DEAD:
	case PED_DRAG_FROM_CAR:
	case PED_EXIT_CAR:
	case PED_UNK_69: return true;
	}
	return false;
}

bool
CPed::InVehicle()
{
	bool result;
	if (m_pMyVehicle)
		result = IsInVehicleState();
	else
		result = false;
	return result;
}

bool
CPed::unk_219d80()
{
	if (CGame::nastyGame)
		return true;
	if (GetPedType() == PEDTYPE_GANG1 || GetPedType() == PEDTYPE_GANG2 || GetPedType() == PEDTYPE_GANG3 ||
		GetPedType() == PEDTYPE_GANG6 || GetPedType() == PEDTYPE_GANG7 || GetPedType() == PEDTYPE_GANG9)
		return true;
	else
		return false;
}

void
CPed::MoveToRootBone()
{
	RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject);
	int32 index = RslTAnimIDGetIndex(tree, m_pFrames[PED_MID]->nodeID);
	RslMatrix *mat = &RslTAnimTreeGetMatrixArray(tree)[index];
	CMatrix matrix(mat, false);
	CVector pos = matrix.GetPosition();
	pos.z = GetPosition().z;
	SetTranslateOnly(pos);
}

void
CPed::RemoveFromVehicle(PedState state)
{
	if (m_pMyVehicle) {
		if (m_pMyVehicle->pDriver == this) {
			m_pMyVehicle->RemoveDriver();
			CVehicleDoorInfo door(m_pMyVehicle, CAR_DOOR_LF);
		} else {
			m_pMyVehicle->RemovePassenger(this);
			if (m_pMyVehicle->GetPassenger(0) == this)
				CVehicleDoorInfo door(m_pMyVehicle, CAR_DOOR_RF);
			if (m_pMyVehicle->GetPassenger(1) == this)
				CVehicleDoorInfo door(m_pMyVehicle, CAR_DOOR_LR);
			if (m_pMyVehicle->GetPassenger(2) == this)
				CVehicleDoorInfo door(m_pMyVehicle, CAR_DOOR_RR);
		}
		SetPedState(state);
		SetMyVehicle(NULL);
	}
}

void
CPed::unk_219ff8()
{
}

AssocGroupId
CPed::GetGroupForWeapon()
{
	CWeapon *weapon = GetWeapon();
	if (weapon->GetWeaponType() == WEAPONTYPE_ROCKETLAUNCHER)
		return ASSOCGRP_PLAYERROCKET;
	if (weapon->GetWeaponType() == WEAPONTYPE_COLT45 || weapon->GetWeaponType() == WEAPONTYPE_PYTHON ||
		weapon->GetWeaponType() == WEAPONTYPE_TEC9 || weapon->GetWeaponType() == WEAPONTYPE_UZI ||
		weapon->GetWeaponType() == WEAPONTYPE_SILENCED_INGRAM || weapon->GetWeaponType() == WEAPONTYPE_MP5 ||
		weapon->GetWeaponType() == WEAPONTYPE_GOLFCLUB || weapon->GetWeaponType() == WEAPONTYPE_KATANA ||
		weapon->GetWeaponType() == WEAPONTYPE_BASEBALLBAT || weapon->GetWeaponType() == WEAPONTYPE_MACHETE)
		return ASSOCGRP_PLAYER1ARMED;
	if (weapon->GetWeaponType() == WEAPONTYPE_CHAINSAW || weapon->GetWeaponType() == WEAPONTYPE_FLAMETHROWER ||
		weapon->GetWeaponType() == WEAPONTYPE_MINIGUN)
		return ASSOCGRP_PLAYERCHAINSAW;
	if (weapon->IsType2Handed())
		return ASSOCGRP_PLAYER2ARMED;
	return ASSOCGRP_PLAYER;
}

// 0x21A0D8, between functions of CPed; here because only the police and gang cars above use it
bool
CPed::IsNotFlyingAbove(float z)
{
	if (InVehicle()) {
		CVehicle *vehicle = m_pMyVehicle;
		if (!vehicle)
			return true;
		if (vehicle->m_vehType != VEHICLE_TYPE_PLANE)
			if (vehicle->m_vehType != VEHICLE_TYPE_HELI)
				return true;
		if (GetPosition().z - z > 3.0f)
			return false;
	}
	return true;
}

// False when the other ped is in the air high above this one
bool
CPed::CanReach(CPed *other) // 0x21A158
{
	return other->IsNotFlyingAbove(GetMatrix().pz);
}

bool CPed::unk_3d4e84; // 0x3D4E84
bool CPed::bPedCheat3; // 0x3D4E90
