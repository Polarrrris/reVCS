// CPopulation. Follows Vice City; new in LCS: snow, bigger crowds during gang wars (groups of gang members in formation
// or in a circle), placing couples
#include "formats.h"
#include "notext.h"
#include "population.h"
#include "world.h"
#include "pools.h"
#include "game.h"
#include "script.h"
#include "darkel.h"
#include "gangs.h"
#include "general.h"
#include "timer.h"
#include "clock.h"
#include "camera.h"
#include "weather.h"
#include "surface.h"
#include "shadows.h"
#include "streaming.h"
#include "carctrl.h"
#include "pathfind.h"
#include "pedplacement.h"
#include "modelinfo.h"
#include "modelindices.h"
#include "visibility.h"
#include "object.h"
#include "heap.h"
#include "modelids.h"
#include "playertargets.h"
#include "pedmisc.h"
#include "pedfight.h"
#include "zones.h"
#include "inifile.h"

#define MIN_CREATION_DIST 35.0f // not for the start of the game (see GeneratePedsAtStartOfGame)
#define MAX_CREATION_DIST 60.0f
#define CREATION_RANGE 10.0f
#define OFFSCREEN_CREATION_DIST 20.0f
#define PED_REMOVE_DIST 51.0f
#define PED_REMOVE_DIST_SPECIAL 65.0f // for peds with bCullExtraFarAway

float CPopulation::PedDensityMultiplier = 1.0f;
int32 CPopulation::m_AllRandomPedsThisType = -1;
bool CPopulation::ms_bGivePedsWeapons = false;
int32 CPopulation::MaxNumberOfPedsInUse = 25; // 0x488004
int32 CPopulation::MaxNumberOfPedsInUseInterior = 30; // 0x488008
int32 unk_48800C = 0; // not used
int32 CPopulation::ms_nNumCivMale, CPopulation::ms_nNumCivFemale, CPopulation::ms_nNumCop,
	CPopulation::ms_nNumEmergency;
int32 CPopulation::ms_nNumGang1, CPopulation::ms_nNumGang2, CPopulation::ms_nNumGang3, CPopulation::ms_nNumGang4,
	CPopulation::ms_nNumGang5, CPopulation::ms_nNumGang6, CPopulation::ms_nNumGang7, CPopulation::ms_nNumGang8,
	CPopulation::ms_nNumGang9;
int32 CPopulation::ms_nNumDummy, CPopulation::ms_nTotalCivPeds, CPopulation::ms_nTotalGangPeds,
	CPopulation::ms_nTotalPeds;
bool CPopulation::bZoneChangeHasHappened;
int32 CPopulation::ms_nTotalMissionPeds, CPopulation::ms_nTotalCarPassengerPeds;
uint8 CPopulation::m_CountDownToPedsAtStart;
int32 gLastSelectedCivilianIndex;
//! GUESS: the original has the constructor of some object here that stores nothing, of which kind is not known
CVector2D unk_51CFB8;

// Zones with their own rules (new in VCS; names ours, except those of the zones)
enum { POPZONE_BEACH, POPZONE_FAIR, POPZONE_ARMYBASE };
enum { COP_LAW_119 = 6 }; // new kind of cop, model 119, name ours
static int16 NumPopulationZones = 0;
PedGroup *CPopulation::ms_pPedGroups = nil;
tPopulationZone CPopulation::aPopulationZones[24];

void
AddPopulationZone(char *name, int32 type)
{
	int16 zone = gpTheZones->FindZoneByLabelAndReturnIndex(name, ZONE_INFO);
	while (zone >= 0) {
		CPopulation::aPopulationZones[NumPopulationZones].type = type;
		CPopulation::aPopulationZones[NumPopulationZones].zone = zone;
		NumPopulationZones++;
		zone = gpTheZones->FindNextZoneByLabelAndReturnIndex(name, ZONE_INFO);
	}
}

CZone *
FindPopulationZone(const CVector &coors, int32 type)
{
	for (int32 i = 0; i < NumPopulationZones; i++)
		if (CPopulation::aPopulationZones[i].type == type) {
			CZone *zone = gpTheZones->GetInfoZone(CPopulation::aPopulationZones[i].zone);
			if (gpTheZones->PointLiesWithinZone(&coors, zone))
				return zone;
		}
	return nil;
}

// Names of the helpers are ours
inline float
GetMinCreationDist()
{
	return CPopulation::PedCreationDistMultiplier() * MIN_CREATION_DIST;
}
inline float
GetMaxCreationDist()
{
	return CPopulation::PedCreationDistMultiplier() * MAX_CREATION_DIST;
}
inline bool
IsTooCloseToCreatePed(const CVector &coors, const CVector &playerCoors)
{
	return (coors - playerCoors).Magnitude2D() < CPopulation::PedCreationDistMultiplier() * MIN_CREATION_DIST;
}
inline bool
IsTooCloseToPlayer(const CVector &coors)
{
	CVector dist = coors - FindPlayerPed()->GetPosition();
	return dist.Magnitude2D() < CPopulation::PedCreationDistMultiplier() * MIN_CREATION_DIST;
}
inline void
MovePed(CPed *ped, float x, float y, float z)
{
	ped->px = x;
	ped->py = y;
	ped->pz = z;
}
inline bool
IsPedModelLoaded(int32 model)
{
	return CModelInfo::GetModelInfo(model)->GetRslObject() != nil;
}
inline int32
GetPedTypeOfModel(int32 model)
{
	return ((CPedModelInfo *)CModelInfo::GetModelInfo(model))->m_pedType;
}

void
CPopulation::Initialise()
{
	ms_nNumCivMale = 0;
	ms_nNumCivFemale = 0;
	ms_nNumCop = 0;
	ms_nNumEmergency = 0;
	ms_nNumGang1 = 0;
	ms_nNumGang2 = 0;
	ms_nNumGang3 = 0;
	ms_nNumGang4 = 0;
	ms_nNumGang5 = 0;
	ms_nNumGang6 = 0;
	ms_nNumGang7 = 0;
	ms_nNumGang8 = 0;
	ms_nNumGang9 = 0;
	ms_nNumDummy = 0;
	ms_nTotalCarPassengerPeds = 0;
	ms_nTotalCivPeds = 0;
	ms_nTotalGangPeds = 0;
	ms_nTotalPeds = 0;
	ms_nTotalMissionPeds = 0;
	m_CountDownToPedsAtStart = 2;
	bZoneChangeHasHappened = false; // GTA III leftover
	PedDensityMultiplier = 1.0f;
	m_AllRandomPedsThisType = -1;
	memset(CPopulation::aPopulationZones, 0, sizeof(CPopulation::aPopulationZones));
	NumPopulationZones = 0;
	AddPopulationZone("BEACH1", POPZONE_BEACH);
	AddPopulationZone("BEACH2", POPZONE_BEACH);
	AddPopulationZone("BEACH3", POPZONE_BEACH);
	AddPopulationZone("FAIR", POPZONE_FAIR);
	AddPopulationZone("ARMYBAS", POPZONE_ARMYBASE);
}

void
CPopulation::Shutdown()
{
}

void
CPopulation::Update(bool addPeds)
{
	unk_2EF9E8();
	ManagePopulation();
	RemovePedsIfThePoolGetsFull();
	if (m_CountDownToPedsAtStart != 0) {
		if (--m_CountDownToPedsAtStart == 0)
			GeneratePedsAtStartOfGame();
	} else {
		ms_nTotalCivPeds = ms_nNumCivMale + ms_nNumCivFemale;
		ms_nTotalGangPeds = ms_nNumGang1 + ms_nNumGang2 + ms_nNumGang3 + ms_nNumGang4 + ms_nNumGang5 + ms_nNumGang6 +
			ms_nNumGang7 + ms_nNumGang8 + ms_nNumGang9;
		ms_nTotalPeds = ms_nTotalCivPeds + ms_nTotalGangPeds + ms_nNumCop + ms_nNumEmergency + ms_nNumDummy;
		ms_nTotalPeds -= ms_nTotalCarPassengerPeds;
		if (!CCutsceneMgr::GetProcessing() && addPeds)
			AddToPopulation(TheCamera.GenerationDistMultiplier * GetMinCreationDist(),
				TheCamera.GenerationDistMultiplier * GetMaxCreationDist(),
				PedCreationDistMultiplier() * OFFSCREEN_CREATION_DIST - CREATION_RANGE,
				PedCreationDistMultiplier() * OFFSCREEN_CREATION_DIST);
#ifdef LCS_LIBRW
		extern int32 gMorePeople; // extras/World.cpp
		for (int32 i = 0; i < gMorePeople && !CCutsceneMgr::GetProcessing() && addPeds; i++) {
			ms_nTotalPeds = ms_nNumCivMale + ms_nNumCivFemale + ms_nTotalGangPeds + ms_nNumCop + ms_nNumEmergency +
				ms_nNumDummy - ms_nTotalCarPassengerPeds;
			AddToPopulation(TheCamera.GenerationDistMultiplier * GetMinCreationDist(),
				TheCamera.GenerationDistMultiplier * GetMaxCreationDist(),
				PedCreationDistMultiplier() * OFFSCREEN_CREATION_DIST - CREATION_RANGE,
				PedCreationDistMultiplier() * OFFSCREEN_CREATION_DIST);
		}
#endif
	}
}

void
CPopulation::GeneratePedsAtStartOfGame()
{
	for (int16 i = 0; i < 100; i++) {
		ms_nTotalCivPeds = ms_nNumCivMale + ms_nNumCivFemale;
		ms_nTotalGangPeds = ms_nNumGang1 + ms_nNumGang2 + ms_nNumGang3 + ms_nNumGang4 + ms_nNumGang5 + ms_nNumGang6 +
			ms_nNumGang7 + ms_nNumGang8 + ms_nNumGang9;
		ms_nTotalPeds = ms_nTotalCivPeds + ms_nTotalGangPeds + ms_nNumCop + ms_nNumEmergency + ms_nNumDummy;
		ms_nTotalPeds -= ms_nTotalCarPassengerPeds;
		// The minimum distance is 10 only at the start of the game
		AddToPopulation(10.0f, PedCreationDistMultiplier() * MAX_CREATION_DIST, 10.0f,
			PedCreationDistMultiplier() * MAX_CREATION_DIST);
	}
}

inline float
PedRemoveDistSpecial()
{
	return CPopulation::PedCreationDistMultiplier() * PED_REMOVE_DIST_SPECIAL;
}
inline float
DistanceTo(const CVector &a, const CVector &b)
{
	return sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
}
inline float
CameraScaledRemoveDist()
{
	return TheCamera.GenerationDistMultiplier * PED_REMOVE_DIST;
}

void
CPopulation::ManagePopulation()
{
	uint16 frameMod32 = CTimer::m_FrameCounter & 31;
	int32 i;
	//! MAYBE: tempDist is used for the dummies as well, so the match needs it
	float dist, tempDist;
	CPool<CPed, CPlayerPed> *pedPool = CPools::GetPedPool();
	CPool<CDummy> *dummyPool = CPools::GetDummyPool();
	CPool<CObject, CCutsceneObject> *objectPool = CPools::GetObjectPool();
	CVector playerPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
	//! GUESS: the last one is unused, inferred from the size of the frame
	CVector vecDist, vecDist2, unk_30;

	// Delete temporary objects when they are too far away and turn the others into dummies (lamp posts and so on)
	int32 poolSize = objectPool->GetSize();
	for (i = frameMod32 * poolSize / 32; i < poolSize * (frameMod32 + 1) / 32; i++) {
		CObject *obj = objectPool->GetSlot(i);
		if (obj && obj->CanBeDeleted()) {
			vecDist = obj->GetPosition() - playerPos;
			dist = vecDist.Magnitude();
			tempDist = dist;
			vecDist2 = obj->m_objectMatrix.GetPosition() - playerPos;
			float dist2 = vecDist2.Magnitude();
			if (obj->ObjectCreatedBy == TEMP_OBJECT) {
				if (obj->GetModelIndex() == gpModelIndices->MI_ROADWORKBARRIER1 ||
					obj->GetModelIndex() == gpModelIndices->MI_BEACHBALL && !obj->IsProjectile()) {
					if (dist > 120.0f) {
						CWorld::Remove(obj);
						delete obj;
					}
				} else if (tempDist > 51.0f || tempDist > 20.0f && !obj->GetIsOnScreen() ||
					CTimer::GetTimeInMilliseconds() > obj->m_nEndOfLifeTime) {
					CWorld::Remove(obj);
					delete obj;
				}
			} else if (dist > 80.0f && dist2 > 80.0f) {
				if (obj->ObjectCreatedBy != CUTSCENE_OBJECT && TestRoomForDummyObject(obj))
					ConvertToDummyObject(obj);
			}
		}
	}

	// Dummies have no collision, so they are turned back into objects when the player comes near
	poolSize = dummyPool->GetSize();
	for (i = frameMod32 * poolSize / 32; i < poolSize * (frameMod32 + 1) / 32; i++) {
		CDummy *dummy = dummyPool->GetSlot(i);
		if (dummy) {
			vecDist = dummy->GetPosition() - playerPos;
			tempDist = vecDist.Magnitude();
			if (tempDist < 80.0f)
				ConvertToRealObject((CDummyObject *)dummy);
		}
	}

	i = pedPool->GetSize();
	while (i--) {
		CPed *ped = pedPool->GetSlot(i);
		if (ped && !ped->IsPlayer() && ped->CanBeDeleted() && !ped->InVehicle()) {
			int32 timeSinceDeath = CTimer::GetTimeInMilliseconds() - ped->m_bloodyFootprintCountOrDeathTime;
			if (ped->m_nPedState == PED_DEAD &&
				(timeSinceDeath > 30000 || CDarkel::FrenzyOnGoing() && timeSinceDeath > 15000))
				ped->bFadeOut = true;
			if (ped->bFadeOut &&
				CVisibilityComponents::GetElementGroupAlpha((RslElementGroup *)ped->m_rslObject) == 0) {
				RemovePed(ped);
				continue;
			}

			bool farAway = false;
			float distToPed = DistanceTo(ped->GetPosition(), playerPos);
			int32 pedType = ped->m_nPedType;
			if (pedType < PEDTYPE_GANG1)
				goto notGang;
			if (pedType <= PEDTYPE_GANG9)
				distToPed -= 30.0f;
			else
			notGang:
				if (ped->bDeadPedInFrontOfCar == true && ped->m_vehicleInAccident)
					distToPed = 0.0f;

			if (TheCamera.GenerationDistMultiplier * PedRemoveDistSpecial() < distToPed)
				farAway = true;
			else if ((!ped->bCullExtraFarAway && PedCreationDistMultiplier() * CameraScaledRemoveDist() < distToPed))
				farAway = true;
			else if (PedCreationDistMultiplier() * OFFSCREEN_CREATION_DIST < distToPed) {
				if (CTimer::GetTimeInMilliseconds() > ped->m_nExtendedRangeTimer && !ped->GetIsOnScreen()) {
					if (TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_SNIPER &&
						TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_SNIPER_RUNABOUT &&
						TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_CAMERA &&
						TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_47 &&
						!TheCamera.Cams[TheCamera.ActiveCam].LookingLeft &&
						!TheCamera.Cams[TheCamera.ActiveCam].LookingRight &&
						!TheCamera.Cams[TheCamera.ActiveCam].LookingBehind)
						farAway = true;
				}
			} else
				ped->m_nExtendedRangeTimer = ped->m_nPedType == PEDTYPE_COP ? CTimer::GetTimeInMilliseconds() + 10000
																			: CTimer::GetTimeInMilliseconds() + 4000;

			if (ped->bRemoveFromWorld == true)
				farAway = false;
			if (!farAway)
				continue;

			if (ped->m_nPedState == PED_DEAD && !ped->bFadeOut) {
				CVector pedPos = ped->GetPosition();
				float angle = (uint8)CGeneral::GetRandomNumber() * (3.14f / 128.0f);
				switch (CGeneral::GetRandomNumber() % 3) {
				case 0:
					CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpOutline1Tex, &pedPos, 0.9f * cosf(angle),
						0.9f * sinf(angle), 0.9f * sinf(angle), -0.9f * cosf(angle), 255, 255, 255, 255, 4.0f, 40000,
						1.0f);
					break;
				case 1:
					CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpOutline2Tex, &pedPos, 0.9f * cosf(angle),
						0.9f * sinf(angle), 0.9f * sinf(angle), -0.9f * cosf(angle), 255, 255, 255, 255, 4.0f, 40000,
						1.0f);
					break;
				case 2:
					CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpOutline3Tex, &pedPos, 0.9f * cosf(angle),
						0.9f * sinf(angle), 0.9f * sinf(angle), -0.9f * cosf(angle), 255, 255, 255, 255, 4.0f, 40000,
						1.0f);
					break;
				}
			}
			if (ped->GetModelIndex() != (uint32)-1 && ped->GetIsOnScreen())
				ped->bFadeOut = true;
			else
				RemovePed(ped);
		}
	}
}

void
CPopulation::RemovePedsIfThePoolGetsFull()
{
	if ((CTimer::GetFrameCounter() & 7) == 4) {
		CPool<CPed, CPlayerPed> *pedPool = CPools::GetPedPool();
		if (pedPool->GetNoOfFreeSpaces() < 8) {
			CPed *closestPed = nil;
			float closestDist = 10000000.0f;
			int32 i = pedPool->GetSize();
			while (i--) {
				CPed *ped = pedPool->GetSlot(i);
				if (ped && ped->CanBeDeleted()) {
					float dist = (TheCamera.GetPosition() - ped->GetPosition()).Magnitude();
					if (dist < closestDist) {
						closestDist = dist;
						closestPed = ped;
					}
				}
			}
			if (closestPed) {
				CWorld::Remove(closestPed);
				delete closestPed;
			}
		}
	}
}

void
CPopulation::ConvertAllObjectsToDummyObjects()
{
	int32 i = CPools::GetObjectPool()->GetSize();
	while (i--) {
		CObject *obj = CPools::GetObjectPool()->GetSlot(i);
		if (obj && obj->CanBeDeleted())
			ConvertToDummyObject(obj);
	}
}

void
CPopulation::ConvertToRealObject(CDummyObject *dummy)
{
	if (!TestSafeForRealObject(dummy))
		return;
	CObject *obj = new CObject(dummy);
	if (obj == nil)
		return;
	CWorld::Remove(dummy, 2);
	delete dummy;
	CWorld::Add(obj);

	if (IsGlass(obj->GetModelIndex()) &&
		!((CSimpleModelInfo *)CModelInfo::GetModelInfo(obj->GetModelIndex()))->IsArtistGlass())
		obj->bIsVisible = false;
	else if (IsBuoyModel(obj->GetModelIndex())) {
		obj->SetIsStatic(false);
		obj->SetMoveSpeed(0.0f, 0.0f, -0.001f);
		obj->bTouchingWater = true;
		obj->AddToMovingList();
	}
}

void
CPopulation::ConvertToDummyObject(CObject *obj)
{
	CDummyObject *dummy = new CDummyObject(obj);
	dummy->GetMatrix() = obj->m_objectMatrix;
	dummy->GetMatrix().UpdateRW();
	dummy->UpdateRslNode();
	if (IsGlass(obj->GetModelIndex()) &&
		!((CSimpleModelInfo *)CModelInfo::GetModelInfo(obj->GetModelIndex()))->IsArtistGlass())
		dummy->bIsVisible = false;
	CWorld::Remove(obj, 2);
	delete obj;
	CWorld::Add(dummy);
}

bool
CPopulation::TestRoomForDummyObject(CObject *obj)
{
	CVector pos = obj->m_objectMatrix.GetPosition();
	int16 numColliding;
	CWorld::FindObjectsKindaColliding(
		pos, obj->GetBoundRadius(), false, &numColliding, 2, nil, false, true, true, false, false);
	return numColliding == 0;
}

bool
CPopulation::TestSafeForRealObject(CDummyObject *dummy)
{
	CColModel *dummyCol = dummy->GetColModel();
	float radius = dummyCol->boundingSphere.radius;
	int32 minX = Max(CWorld::SectorIndexX(dummy->GetPosition().x - radius), 0);
	int32 minY = Max(CWorld::SectorIndexY(dummy->GetPosition().y - radius), 0);
	//! @bug one too many, as in Vice City
	int32 maxX = Min(CWorld::SectorIndexX(dummy->GetPosition().x + radius), NUMSECTORS_X);
	int32 maxY = Min(CWorld::SectorIndexY(dummy->GetPosition().y + radius), NUMSECTORS_Y);
	float colRadius = dummy->GetBoundRadius();
	CVector colCentre;
	dummy->GetBoundCentre(colCentre);

	static CColPoint aTempColPoints[MAX_COLLISION_POINTS];

	for (int32 y = minY; y <= maxY; y++)
		for (int32 x = minX; x <= maxX; x++) {
			CSector *sector = CWorld::GetSector(x, y);
			CPtrNode *node = sector->m_lists[ENTITYLIST_VEHICLES].first;
			while (node) {
				CVehicle *veh = (CVehicle *)node->item;
				node = node->next;
				if (veh->m_scanCode != CWorld::GetCurrentScanCode() && veh->GetIsTouching(colCentre, colRadius)) {
					veh->m_scanCode = CWorld::GetCurrentScanCode();
					if (CCollision::ProcessColModels(dummy->GetMatrix(), *dummyCol, veh->GetMatrix(),
							*veh->GetColModel(), aTempColPoints, nil, nil) > 0)
						return false;
				}
			}
			node = sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP].first;
			while (node) {
				CVehicle *veh = (CVehicle *)node->item;
				node = node->next;
				if (veh->m_scanCode != CWorld::GetCurrentScanCode() && veh->GetIsTouching(colCentre, colRadius)) {
					veh->m_scanCode = CWorld::GetCurrentScanCode();
					if (CCollision::ProcessColModels(dummy->GetMatrix(), *dummyCol, veh->GetMatrix(),
							*veh->GetColModel(), aTempColPoints, nil, nil) > 0)
						return false;
				}
			}
		}
	return true;
}

// name ours; the same in Camera.cpp
//! MAYBE: this helper and the next two are ours, whether the original had them is not known
inline float
RandomInRange(const float &low, float high)
{
	return low + (high - low) * base::RandomReal();
}

inline void
GetNodePosition(const CPathNode *node, CVector &pos)
{
	pos.x = node->x / 8.0f;
	pos.y = node->y / 8.0f;
	pos.z = node->GetZ();
}

inline const tPlayerTargetList &
GetPedTargets(CPlayerTargets *targets)
{
	targets->Compact(&targets->m_lists[CPlayerTargets::PEDS]);
	return targets->m_lists[CPlayerTargets::PEDS];
}

// Returns true when a ped was added
bool
CPopulation::AddToPopulation(float minDist, float maxDist, float minDistOffScreen, float maxDistOffScreen)
{
	if (cMainMemoryManager::Instance()->GetFreeMemory() < 100 * 1024)
		return false;
	CVector playerCentreOfWorld;
	CVector generatedCoors;
	CZoneInfo zoneInfo;
	int32 pedTypeToAdd;
	int32 modelToAdd;
	int32 man = -1, woman = -1;
	//! GUESS: both are unused, inferred from the size of the frame
	CVector unk_90, unk_A0;
	CPed *gangLeader = nil;
	bool addCop = false;
	// name ours: set at random when the player sits in a vehicle; then a policeman is always added
	bool copsForVehicle = false;
	bool isSecurityGuard = false;
	CPlayerInfo *playerInfo = &CWorld::Players[CWorld::PlayerInFocus];
	playerCentreOfWorld = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
	bool atFair = FindPopulationZone(playerCentreOfWorld, POPZONE_FAIR) != nil;
	gpTheZones->GetZoneInfoForTimeOfDay(&playerCentreOfWorld, &zoneInfo);

	if (FindPlayerPed()->m_Wanted.m_nWantedLevel > 2) {
		if (CGame::currArea == AREA_MAIN_MAP && (CGeneral::GetRandomNumber() & 0x1F) == 0)
			copsForVehicle = FindPlayerVehicle() != nil;
		uint8 maxCops;
		if (CGame::currArea == AREA_MAIN_MAP)
			maxCops = playerInfo->m_pPed->m_Wanted.m_MaxCops;
		else
			maxCops = playerInfo->m_pPed->m_Wanted.m_MaxCops * 1.6f;
		if (ms_nNumCop < maxCops || copsForVehicle)
			if ((!playerInfo->m_pPed->InVehicle() &&
					(CCarCtrl::NumLawEnforcerCars >= playerInfo->m_pPed->m_Wanted.m_MaximumLawEnforcerVehicles ||
						CCarCtrl::NumRandomCars >= playerInfo->m_nTrafficMultiplier * CCarCtrl::CarDensityMultiplier ||
						CCarCtrl::NumRandomCars + CCarCtrl::NumLawEnforcerCars + CCarCtrl::NumMissionCars +
								CCarCtrl::NumParkedCars + CCarCtrl::NumAmbulancesOnDuty +
								CCarCtrl::NumFiretrucksOnDuty >=
							CCarCtrl::MaxNumberOfCarsInUse)) ||
				copsForVehicle) {
				addCop = true;
				minDist = PedCreationDistMultiplier() * MIN_CREATION_DIST;
				maxDist = PedCreationDistMultiplier() * MAX_CREATION_DIST;
			}
	}

	float missionAndWeatherMult = -0.8f * sqrtf(CWeather::Rain) + 1.0f;
	// Taxi side mission
	if (CTheScripts::IsPlayerOnAMission()) {
		CPed *player = FindPlayerPed();
		if (player && player->InVehicle() && player->m_pMyVehicle &&
			(player->m_pMyVehicle->CEntity::GetModelIndex() == MI_TAXI ||
				player->m_pMyVehicle->CEntity::GetModelIndex() == MI_CABBIE ||
				player->m_pMyVehicle->CEntity::GetModelIndex() == MI_BORGNINE ||
				player->m_pMyVehicle->CEntity::GetModelIndex() == MI_KAUFMAN))
			missionAndWeatherMult = 1.0f;
	}
	if (CDarkel::FrenzyOnGoing())
		missionAndWeatherMult = 1.0f;

	int32 maxPeds;
	float numberMult = CIniFile::PedNumberMultiplier;
	if (atFair) {
		numberMult *= 2.0f;
		numberMult = MinF(numberMult, 1.0f);
		maxPeds = MaxNumberOfPedsInUseInterior;
	} else
		maxPeds = CGame::currArea == AREA_MAIN_MAP ? MaxNumberOfPedsInUse : MaxNumberOfPedsInUseInterior;
	if (CDarkel::FrenzyOnGoing())
		numberMult = 1.0f;
	maxPeds = MinF((zoneInfo.pedDensity + zoneInfo.carDensity) * playerInfo->m_fRoadDensity * PedDensityMultiplier *
			numberMult * missionAndWeatherMult,
		maxPeds);
	if (ms_nTotalPeds >= maxPeds && !addCop)
		return false;

	int32 i;
	uint16 decisionThreshold = CGeneral::GetRandomNumberInRange(0, 1000);
	if (decisionThreshold < zoneInfo.copPedThreshold || addCop) {
		pedTypeToAdd = PEDTYPE_COP;
		modelToAdd = ChoosePolicePedOccupation();
	} else {
		bool atArmyBase = FindPopulationZone(playerCentreOfWorld, POPZONE_ARMYBASE) != nil;
		for (i = 0; i < NUM_GANGS; i++) {
			if (decisionThreshold < zoneInfo.gangPedThreshold[i]) {
				if (CGeneral::GetRandomNumberInRange(0, 2) != 0 || atArmyBase || zoneInfo.gangPedThreshold[i] == 1000) {
					pedTypeToAdd = PEDTYPE_GANG1 + i;
					isSecurityGuard = IsSecurityGuard((ePedType)pedTypeToAdd);
				} else
					i = NUM_GANGS;
				break;
			}
		}
		if (i == NUM_GANGS || isSecurityGuard) {
			if (!isSecurityGuard && base::RandomReal() > 0.95f) {
				ChooseCivilianCoupleOccupations(zoneInfo.pedGroup, man, woman);
				if (man == -1 || woman == -1)
					return false;
				pedTypeToAdd = GetPedTypeOfModel(man);
			} else {
				if (isSecurityGuard)
					modelToAdd = ChooseGangOccupation(pedTypeToAdd - PEDTYPE_GANG1);
				else
					modelToAdd = ChooseCivilianOccupation(zoneInfo.pedGroup);
				if (modelToAdd == (uint32)-1)
					return false;
				pedTypeToAdd = GetPedTypeOfModel(modelToAdd);
			}
		}
	}
	if (!addCop && m_AllRandomPedsThisType > 0)
		pedTypeToAdd = m_AllRandomPedsThisType;

	int32 pedAmount;
	if (pedTypeToAdd >= PEDTYPE_GANG1 && pedTypeToAdd <= PEDTYPE_GANG9 && !isSecurityGuard)
		pedAmount = ComputeRandomisedGangSize();
	else
		pedAmount = 1;
	float minCreationDist = minDist;
	float maxCreationDist = maxDist;
	if (pedTypeToAdd >= PEDTYPE_GANG1 && pedTypeToAdd <= PEDTYPE_GANG9 && !isSecurityGuard) {
		minCreationDist += CGeneral::GetRandomNumberInRange(30.0f, 60.0f);
		maxCreationDist += CGeneral::GetRandomNumberInRange(30.0f, 60.0f);
	}

	int32 node1, node2;
	float randomPos;
	if (!gpThePaths->GeneratePedCreationCoors(playerCentreOfWorld,
			FindPopulationZone(playerCentreOfWorld, POPZONE_BEACH) || atFair, minCreationDist, maxCreationDist,
			minDistOffScreen, maxDistOffScreen, &generatedCoors, &node1, &node2, &randomPos, nil))
		return false;
	// The ped appears in another zone than the one the player is in: choose again with its thresholds
	if (m_AllRandomPedsThisType <= 0 &&
		gpTheZones->FindInformationZoneForPosition(&playerCentreOfWorld) !=
			gpTheZones->FindInformationZoneForPosition(&generatedCoors)) {
		if (!isSecurityGuard) {
			CZoneInfo pedZoneInfo;
			gpTheZones->GetZoneInfoForTimeOfDay(&generatedCoors, &pedZoneInfo);
			for (i = 0; i < NUM_GANGS; i++) {
				if (decisionThreshold < pedZoneInfo.gangPedThreshold[i]) {
					if (CGeneral::GetRandomNumberInRange(0, 2) != 0 || pedZoneInfo.gangPedThreshold[i] == 1000) {
						pedTypeToAdd = PEDTYPE_GANG1 + i;
						isSecurityGuard = IsSecurityGuard((ePedType)pedTypeToAdd);
					} else
						i = NUM_GANGS;
					break;
				}
			}
		}
		if (i == NUM_GANGS || isSecurityGuard) {
			if (!isSecurityGuard && base::RandomReal() > 0.95f) {
				ChooseCivilianCoupleOccupations(zoneInfo.pedGroup, man, woman);
				if (man == -1 || woman == -1)
					return false;
				pedTypeToAdd = GetPedTypeOfModel(man);
			} else {
				if (isSecurityGuard)
					modelToAdd = ChooseGangOccupation(pedTypeToAdd - PEDTYPE_GANG1);
				else
					modelToAdd = ChooseCivilianOccupation(zoneInfo.pedGroup);
				if (modelToAdd == (uint32)-1)
					return false;
				pedTypeToAdd = GetPedTypeOfModel(modelToAdd);
			}
		}
	}
	CPathFind::TakeWidthIntoAccountForCoors(&gpThePaths->m_pathNodes[node1], &gpThePaths->m_pathNodes[node2],
		CGeneral::GetRandomNumber(), &generatedCoors.x, &generatedCoors.y);
	if (CGame::currArea == AREA_MALL &&
		(pedTypeToAdd == PEDTYPE_CIVMALE || pedTypeToAdd == PEDTYPE_CIVFEMALE || pedTypeToAdd == PEDTYPE_CRIMINAL) &&
		base::RandomReal() > 0.5f) {
		PlaceMallPedsAsStationaryGroup(generatedCoors, zoneInfo.pedGroup);
		return false;
	}

	if (pedTypeToAdd >= PEDTYPE_GANG1 && pedTypeToAdd <= PEDTYPE_GANG9 && !isSecurityGuard) {
		// Not more gang members near the player than the script allows
		if (FindPlayerPed()) {
			if (CGangs::GetGangInfo(pedTypeToAdd - PEDTYPE_GANG1)->m_nMaxNear != 0 && !CDarkel::FrenzyOnGoing()) {
				float radiusSq = CGangs::GetGangInfo(pedTypeToAdd - PEDTYPE_GANG1)->m_nMaxNearRadius *
					CGangs::GetGangInfo(pedTypeToAdd - PEDTYPE_GANG1)->m_nMaxNearRadius;
				int32 numNear = 0;
				tPlayerTargetList targets = GetPedTargets(FindPlayerPed()->GetTargets());
				for (int32 i = 0; i < targets.m_count; i++) {
					CPed *ped = static_cast<CPed *>(targets.m_targets[i].m_pEntity);
					if (ped->m_nPedType >= PEDTYPE_GANG1)
						if (ped->m_nPedType <= PEDTYPE_GANG9)
							numNear += (ped->GetPosition() - generatedCoors).MagnitudeSqr() <= radiusSq;
					if (numNear >= CGangs::GetGangInfo(pedTypeToAdd - PEDTYPE_GANG1)->m_nMaxNear)
						return false;
				}
			}
		}
		PlaceGangMembers((ePedType)pedTypeToAdd, pedAmount, generatedCoors);
		return false;
	}
	if (man > -1 && woman > -1) {
		PlaceCouple(PEDTYPE_CIVMALE, man, PEDTYPE_CIVFEMALE, woman, generatedCoors);
		return false;
	}

	for (int32 i = 0; i < pedAmount; i++) {
		if (pedTypeToAdd == PEDTYPE_COP) {
			if (modelToAdd == COP_STREET) {
				if (!CStreaming::HasModelLoaded(MI_COP))
					return false;
			} else if (modelToAdd == COP_LAW_119) {
				if (!CStreaming::HasModelLoaded(MI_BCOP))
					return false;
			} else if (modelToAdd == COP_FBI) {
				if (!CStreaming::HasModelLoaded(MI_FBI) ||
					!CStreaming::HasModelLoaded(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_MP5)->m_nModelId))
					return false;
			} else if (modelToAdd == COP_SWAT) {
				if (!CStreaming::HasModelLoaded(MI_SWAT) ||
					!CStreaming::HasModelLoaded(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_UZI)->m_nModelId))
					return false;
			} else if (modelToAdd == COP_ARMY) {
				if (!CStreaming::HasModelLoaded(MI_ARMY) ||
					!CStreaming::HasModelLoaded(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_MP5)->m_nModelId) ||
					!CStreaming::HasModelLoaded(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_GRENADE)->m_nModelId))
					return false;
			}
		} else if (!IsPedModelLoaded(modelToAdd))
			return false;
		generatedCoors.z += 0.7f;

		if (i < pedAmount) {
			CGeneral::GetRandomNumber();
			if (gangLeader) { // left over from GTA III, no group gets here any more
				float offsetMax = i * 0.75f;
				offsetMax += 0.75f;
				float offsetMin = i * 0.75f;
				float xOffset = RandomInRange(offsetMin, offsetMax);
				float yOffset = RandomInRange(offsetMin, offsetMax);
				if (CGeneral::GetRandomNumber() & 1)
					xOffset = -xOffset;
				if (CGeneral::GetRandomNumber() & 1)
					yOffset = -yOffset;
				generatedCoors.x = gangLeader->GetPosition().x + xOffset;
				generatedCoors.y = gangLeader->GetPosition().y + yOffset;
			}
		}
		if (!CPedPlacement::IsPositionClearForPed(generatedCoors, -1.0f, -1, nil))
			return false;
		if (i + 1 < pedAmount) {
			bool foundGround;
			float groundZ = CWorld::FindGroundZFor3DCoord(
								generatedCoors.x, generatedCoors.y, generatedCoors.z + 2.0f, &foundGround) +
				0.7f;
			if (!foundGround)
				return false;
			generatedCoors.z = Max(generatedCoors.z, groundZ);
		}
		bool surfaceAndDistIsOk = true;
		if (TheCamera.IsSphereVisible(generatedCoors, 2.0f) &&
			IsTooCloseToCreatePed(generatedCoors, playerCentreOfWorld))
			surfaceAndDistIsOk = false;
		// Skaters only on tarmac and pavement
		if (((CPedModelInfo *)CModelInfo::GetModelInfo(modelToAdd))->m_pedStatType == PEDSTAT_SKATER)
			surfaceAndDistIsOk = IsSkateable(generatedCoors);
		if (!surfaceAndDistIsOk)
			return false;

		CPed *newPed = AddPed((ePedType)pedTypeToAdd, modelToAdd, generatedCoors, 0, true);
		if (copsForVehicle && newPed->m_nPedType == PEDTYPE_COP)
			((CCopPed *)newPed)->m_bThrowsSpikeTrap = true;

		bool gonnaSunbathe = false;
		if (IsSunbather(modelToAdd)) {
			CColPoint foundCol;
			CEntity *foundEnt = nil;
			CWorld::ProcessVerticalLine(generatedCoors + CVector(0.0f, 0.0f, 2.0f), generatedCoors.z - 2.0f, foundCol,
				foundEnt, true, false, false, false, false, false, nil);
			if (foundEnt &&
				(foundCol.surfaceB.type == SURFACE_CONCRETE_BEACH || foundCol.surfaceB.type == SURFACE_SAND) &&
				CClock::GetHours() >= 10 && CClock::GetHours() <= 18 && CWeather::Rain == 0.0f) {
				CEntity *obstacles[2] = { nil, nil };
				gonnaSunbathe = true;
				if (CPedPlacement::IsPositionClearForPed(generatedCoors, 3.0f, 2, obstacles))
					for (int32 j = 0; j < 2; j++)
						if (obstacles[j] && obstacles[j] != newPed)
							gonnaSunbathe = false;
			}
		}
		if (gonnaSunbathe) {
			newPed->m_fRotationCur = newPed->m_fRotationDest = CGeneral::GetRandomNumberInRange(0.0f, 1.0f) * TWOPI;
			if (CGeneral::GetRandomOneInTwo()) // chose the kind of the sunbathing in Vice City, both the same here
				newPed->SetWaitState(WAITSTATE_SUN_BATHE_IDLE, nil);
			else
				newPed->SetWaitState(WAITSTATE_SUN_BATHE_IDLE, nil);
		} else {
			newPed->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
			// A skater without a way for skaters is removed again
			if (((CPedModelInfo *)CModelInfo::GetModelInfo(newPed->CEntity::GetModelIndex()))->m_pedStatType ==
				PEDSTAT_SKATER) {
				CPathNode *node = newPed->m_pNextPathNode;
				CVector nextPos;
				if (node)
					GetNodePosition(node, nextPos);
				if (!node || !IsSkateable(nextPos)) {
					CWorld::Remove(newPed);
					delete newPed;
					return false;
				}
			}
		}

		if (i != 0) {
			newPed->SetLeader(gangLeader);
			newPed->SetPedState(PED_UNKNOWN);
			gangLeader->SetPedState(PED_UNKNOWN);
		} else
			gangLeader = newPed;
		CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)newPed->m_rslObject, 0);
		if (i + 1 > pedAmount || pedAmount <= 1)
			return true;
	}
	return false;
}

CPed *
CPopulation::AddPed(ePedType pedType, uint32 miOrCopType, const CVector &coors, int32 modifier, bool)
{
	CPed *ped;
	int32 value; // weapon or random number
	switch (pedType) {
	case PEDTYPE_CIVMALE:
	case PEDTYPE_CIVFEMALE: {
		ped = new CCivilianPed(pedType, miOrCopType);
		ped->SetPosition(coors);
		ped->SetOrientation(0.0f, 0.0f, 0.0f);
		CWorld::Add(ped);
		if (ms_bGivePedsWeapons) {
			switch (CGeneral::GetRandomNumber() & 3) {
			case 0: value = WEAPONTYPE_COLT45; break;
			case 1: value = WEAPONTYPE_NIGHTSTICK; break;
			case 2: value = WEAPONTYPE_GOLFCLUB; break;
			case 3: value = WEAPONTYPE_TEC9; break;
			default: break;
			}
			if (value != WEAPONTYPE_UNARMED) {
				ped->GiveDelayedWeapon((eWeaponType)value, 25001);
				ped->SetCurrentWeapon(CWeaponInfo::GetWeaponInfo((eWeaponType)value)->m_nWeaponSlot);
			}
		}
		return ped;
	}
	case PEDTYPE_COP: {
		ped = new CCopPed((eCopType)miOrCopType, modifier);
		ped->SetPosition(coors);
		ped->SetOrientation(0.0f, 0.0f, 0.0f);
		CWorld::Add(ped);
		return ped;
	}
	case PEDTYPE_EMERGENCY: {
		ped = new CEmergencyPed(PEDTYPE_EMERGENCY);
		ped->SetPosition(coors);
		ped->SetOrientation(0.0f, 0.0f, 0.0f);
		CWorld::Add(ped);
		return ped;
	}
	case PEDTYPE_FIREMAN: {
		ped = new CEmergencyPed(PEDTYPE_FIREMAN);
		ped->SetPosition(coors);
		ped->SetOrientation(0.0f, 0.0f, 0.0f);
		CWorld::Add(ped);
		return ped;
	}
	case PEDTYPE_GANG1:
	case PEDTYPE_GANG2:
	case PEDTYPE_GANG3:
	case PEDTYPE_GANG4:
	case PEDTYPE_GANG5:
	case PEDTYPE_GANG6:
	case PEDTYPE_GANG7:
	case PEDTYPE_GANG8:
	case PEDTYPE_GANG9: {
		ped = new CCivilianPed(pedType, miOrCopType);
		ped->SetPosition(coors);
		ped->SetOrientation(0.0f, 0.0f, 0.0f);
		CWorld::Add(ped);
		eWeaponType weapon;
		value = CGeneral::GetRandomNumberInRange(0, 100);
		if (value < 50)
			weapon = (eWeaponType)CGangs::GetGangWeapon1(pedType - PEDTYPE_GANG1);
		else
			weapon = (eWeaponType)CGangs::GetGangWeapon2(pedType - PEDTYPE_GANG1);
		ped->GiveDelayedWeapon(weapon, 25001);
		ped->SetCurrentWeapon(CWeaponInfo::GetWeaponInfo(weapon)->m_nWeaponSlot);
		return ped;
	}
	case PEDTYPE_CRIMINAL:
	case PEDTYPE_PROSTITUTE: {
		ped = new CCivilianPed(pedType, miOrCopType);
		ped->SetPosition(coors);
		ped->SetOrientation(0.0f, 0.0f, 0.0f);
		CWorld::Add(ped);
		if (ms_bGivePedsWeapons && pedType == PEDTYPE_PROSTITUTE) {
			ped->GiveDelayedWeapon(WEAPONTYPE_COLT45, 25001);
			ped->SetCurrentWeapon(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_COLT45)->m_nWeaponSlot);
		}
		return ped;
	}
	default: Error("Unknown ped type, AddPed, Population.cpp (%d)\n", pedType); return nil;
	}
}

CPed *
CPopulation::AddDeadPedInFrontOfCar(const CVector &pos, CVehicle *culprit)
{
	if (TheCamera.IsSphereVisible(pos, 2.0f) && IsTooCloseToCreatePed(pos, FindPlayerPed()->GetPosition()))
		return nil;
	bool found;
	float z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, &found) + 1.0f;
	if (!found)
		return nil;
	z = Max(pos.z, z);

	// Any of the ordinary ped models that is loaded
	bool loaded = false;
	bool startedAgain = true; // so the search never starts again at the first model
	int32 model = CGeneral::GetRandomNumberInRange(0, 57) + MI_MALE01;
	while (!loaded) {
		model++;
		if (model == MI_WMYLG) {
			if (startedAgain == true)
				return nil;
			model = MI_MALE01;
			startedAgain = true;
		}
		if (CModelInfo::GetModelInfo(model) && CModelInfo::GetModelInfo(model)->GetRslObject())
			loaded = true;
	}
	CPed *ped = AddPed(PEDTYPE_CIVMALE, model, CVector(pos.x, pos.y, z), 0, true);
	ped->SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f);
	ped->m_nPedMoney = 0;
	ped->bDeadPedInFrontOfCar = true;
	ped->m_vehicleInAccident = culprit;
	if (culprit)
		culprit->RegisterReference((CEntity **)&ped->m_vehicleInAccident);
	CEntity *entities[3] = { nil, nil, nil };
	if (!CPedPlacement::IsPositionClearForPed(pos, 2.0f, 3, entities)) {
		for (int32 i = 0; i < 3; i++)
			if (entities[i] && entities[i] != culprit && entities[i] != ped) {
				RemovePed(ped);
				return nil;
			}
	}
	CColPoint colPoints[MAX_COLLISION_POINTS];
	if (CCollision::ProcessColModels(culprit->GetMatrix(), *culprit->GetColModel(), ped->GetMatrix(),
			*ped->GetColModel(), colPoints, nil, nil)) {
		RemovePed(ped);
		return nil;
	}
	CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)ped->m_rslObject, 0);
	return ped;
}

inline void
StopFighting(CPed *ped) // name ours
{
	ped->SetPedState(PED_IDLE);
	GetFight(ped)->SetOpponent(ped, nil, true);
	GetFight(ped)->SetSpecialMove(SPECIALMOVE_IDLE, ped, false);
}

void
CPopulation::RemovePed(CPed *ped)
{
	// Those who fight with the ped stop
	if (ped->m_nPedState == PED_FIGHT) {
		int32 i = CPools::GetPedPool()->GetSize();
		while (i--) {
			CPed *other = CPools::GetPedPool()->GetSlot(i);
			if (other && other->m_nPedState == PED_FIGHT && other != ped && GetFight(other)->m_opponent == ped)
				StopFighting(other);
		}
		StopFighting(ped);
	}
	ped->m_seek.Clear();
	CWorld::Remove(ped);
	delete ped;
}

int32
CPopulation::ChoosePolicePedOccupation()
{
	CGeneral::GetRandomNumber();
	return COP_STREET;
}

int32
CPopulation::ChooseCivilianOccupation(int32 group)
{
	if (CWeather::Rain > 0.1f) {
		int32 model;
		int32 i = 0;
		while (i < 8) {
			i++;
			gLastSelectedCivilianIndex = CGeneral::GetRandomNumberInRange(0, NUMMODELSPERPEDGROUP);
			model = GetModelOfPedGroup(group, gLastSelectedCivilianIndex);
			if (!IsSunbather(model))
				break;
		}
		return model;
	}
	gLastSelectedCivilianIndex = CGeneral::GetRandomNumberInRange(0, NUMMODELSPERPEDGROUP);
	return GetModelOfPedGroup(group, gLastSelectedCivilianIndex);
}

int32
CPopulation::ChooseNextCivilianOccupation(int32 group)
{
	if (CWeather::Rain > 0.1f) {
		int32 model;
		int32 i = 0;
		while (i < NUMMODELSPERPEDGROUP) {
			if (++gLastSelectedCivilianIndex >= NUMMODELSPERPEDGROUP)
				gLastSelectedCivilianIndex = 0;
			i++;
			model = GetModelOfPedGroup(group, gLastSelectedCivilianIndex);
			if (!IsSunbather(model))
				break;
		}
		return model;
	}
	if (++gLastSelectedCivilianIndex >= NUMMODELSPERPEDGROUP)
		gLastSelectedCivilianIndex = 0;
	return GetModelOfPedGroup(group, gLastSelectedCivilianIndex);
}

void
CPopulation::ChooseCivilianCoupleOccupations(int32 group, int32 &man, int32 &woman)
{
	man = -1;
	woman = -1;
	for (int32 i = 0; man <= -1 && i < 8; i++) {
		int32 model = GetModelOfPedGroup(group, CGeneral::GetRandomNumberInRange(0, NUMMODELSPERPEDGROUP));
		if (man == -1 && IsMale(model) && GetPedTypeOfModel(model) == PEDTYPE_CIVMALE)
			man = model;
	}
	if (man == -1)
		return;
	for (int32 i = 0; i < NUMMODELSPERPEDGROUP; i++) {
		int32 model = GetModelOfPedGroup(group, i);
		if (IsFemale(model) && GetPedTypeOfModel(model) == PEDTYPE_CIVFEMALE) {
			CPedModelInfo *manInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(man);
			CPedModelInfo *womanInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(model);
			// Both skate or none of them
			if (manInfo && womanInfo) {
				if (manInfo->m_pedStatType != PEDSTAT_SKATER && womanInfo->m_pedStatType != PEDSTAT_SKATER) {
					woman = model;
					break;
				}
				if (manInfo->m_pedStatType == PEDSTAT_SKATER && womanInfo->m_pedStatType == PEDSTAT_SKATER) {
					woman = model;
					break;
				}
			}
		}
	}
}

bool
CPopulation::IsMale(int32 model)
{
	if (model >= MI_HFOST && model <= MI_HFORI || model == MI_HFYPR || model == MI_HFOTR || model == MI_HMOCA ||
		model == MI_BMODK || model == MI_BFOST || model == MI_BMYST || model == MI_BFORI || model == MI_BMYRI ||
		model == MI_BFYBE || model == MI_BFOBE || model == MI_BMOBE || model == MI_BMYBU || model == MI_BFYPR ||
		model == MI_BFOTR || model == MI_WMYCR || model == MI_WFOST || model == MI_WMOST || model == MI_WFYRI ||
		model == MI_WMYRI || model == MI_WFYBE || model == MI_WMYBE || model == MI_WMOGO)
		return true;
	return false;
}

bool
CPopulation::IsFemale(int32 model)
{
	if (model >= MI_HFYBE && model <= MI_HFYCG || model == MI_HMOTR || model == MI_HMYAP || model == MI_BMYCR ||
		model == MI_BFYST || model == MI_BMOST || model == MI_BFYRI || model == MI_BMYBE || model == MI_BMOTR ||
		model == MI_BMYPI || model == MI_BMYBB || model == MI_WFYST || model == MI_WMYST || model == MI_WFORI ||
		model == MI_WMORI || model == MI_WFOBE || model == MI_WMOBE || model == MI_WMYCW || model == MI_WFOGO ||
		model == MI_WFYLG)
		return true;
	return false;
}

bool
CPopulation::IsSecurityGuard(ePedType pedType)
{
	return pedType == PEDTYPE_GANG5;
}

bool
CPopulation::IsSkateable(const CVector &pos)
{
	CColPoint foundCol;
	CEntity *foundEnt = nil;
	CWorld::ProcessVerticalLine(pos + CVector(0.0f, 0.0f, 2.0f), pos.z - 2.0f, foundCol, foundEnt, true, false, false,
		false, false, false, nil);
	if (!foundEnt || !IsSkateable(foundCol.GetSurfaceB()))
		return false;
	return true;
}

bool
CPopulation::IsSkateable(uint8 surface)
{
	if (surface == SURFACE_TARMAC)
		return true;
	if (surface == SURFACE_PAVEMENT)
		return true;
	return false;
}

int32
CPopulation::ChooseGangOccupation(int32 gang)
{
	return CGangs::ChooseGangPedModel(gang);
}

CPed *
CPopulation::AddPedInCar(CVehicle *car, bool isDriver)
{
	bool modelIsLoaded = true;
	int32 defaultModel = MI_MALE01;
	int32 miamiViceIndex = 0;
	bool isGangMember = false;
	int32 pedType;
	int32 model; // eCopType, model index or nothing, depends on the ped type
	CVector pos;
	CZoneInfo zoneInfo;
	CVector playerCoors = FindPlayerCoors();
	pos = car->GetPosition();
	gpTheZones->GetZoneInfoForTimeOfDay(&playerCoors, &zoneInfo);

	switch ((uint32)car->GetModelIndex()) {
	case MI_POLICE:
	case MI_PREDATOR:
	case MI_POLMAV: // police helicopter
		pedType = PEDTYPE_COP;
		model = COP_STREET;
		break;
	case MI_ELECTRAP:
		pedType = PEDTYPE_COP;
		model = COP_LAW_119;
		break;
	case MI_ENFORCER:
		pedType = PEDTYPE_COP;
		model = COP_SWAT;
		break;
	case MI_FBICAR:
		pedType = PEDTYPE_COP;
		model = COP_FBI;
		break;
	case MI_RHINO:
	case MI_BARRACKS:
		pedType = PEDTYPE_COP;
		model = COP_ARMY;
		break;
	case MI_AMBULAN:
		pedType = PEDTYPE_EMERGENCY;
		model = 0;
		break;
	case MI_FIRETRUCK:
		pedType = PEDTYPE_FIREMAN;
		model = 0;
		break;
	case (uint32)MI_VICECHEE:
		if (car->bIsLawEnforcer) {
			pedType = PEDTYPE_COP;
			model = COP_MIAMIVICE;
			if (isDriver)
				miamiViceIndex = 2 * CCarCtrl::MiamiViceCycle;
			else
				miamiViceIndex = 2 * CCarCtrl::MiamiViceCycle + 1;
			break;
		}
		goto choose;
	case MI_TAXI:
	case MI_CABBIE:
	case (uint32)MI_BORGNINE:
	case (uint32)MI_KAUFMAN:
		if (isDriver) {
			model = MI_HMOCA;
			pedType = PEDTYPE_CIVMALE;
			break;
		}
		// fall through
	default:
	choose:
		modelIsLoaded = false;
		int32 gang;
		for (gang = 0; gang < NUM_GANGS; gang++)
			if (car->GetModelIndex() == CGangs::GetGangVehicleModel(gang)) {
				model = ChooseGangOccupation(gang);
				pedType = gang + PEDTYPE_GANG1;
				isGangMember = true;
				break;
			}
		if (gang == NUM_GANGS) {
			CVehicleModelInfo *carModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(car->GetModelIndex());
			model = ChooseCivilianOccupation(zoneInfo.pedGroup);
			int32 i;
			for (i = 15; i != -1; i--) {
				if (IsPedModelLoaded(model)) {
					bool notForWomen = (car->GetModelIndex() == MI_ANGEL || car->GetModelIndex() == MI_FREEWAY) &&
						GetPedTypeOfModel(model) == PEDTYPE_CIVFEMALE;
					if (!notForWomen && !car->IsPassenger(model) && !car->IsDriver(model) &&
						((CPedModelInfo *)CModelInfo::GetModelInfo(model))->m_carsCanDrive &
							(1 << carModel->m_vehicleClass))
						break;
				}
				model = ChooseNextCivilianOccupation(zoneInfo.pedGroup);
			}
			if (i == -1)
				model = defaultModel;
			pedType = GetPedTypeOfModel(model);
		}
		break;
	}
	if (!modelIsLoaded && !IsPedModelLoaded(model)) {
		model = MI_MALE01;
		pedType = GetPedTypeOfModel(model);
	}

	CPed *ped = AddPed((ePedType)pedType, model, pos, miamiViceIndex, true);
	ped->bUsesCollision = false;
	if (ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED)
		ped->RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType)->m_nModelId);
	if (isGangMember)
		ped->bGonnaKillTheCarJacker = true;
	return ped;
}

bool
CPopulation::unk_2EF9E8()
{
	return true;
}

void
CPopulation::UpdatePedCount(ePedType pedType, uint8 decrease)
{
	if (!decrease) {
		switch (pedType) {
		case PEDTYPE_PLAYER1:
		case PEDTYPE_PLAYER2:
		case PEDTYPE_PLAYER3:
		case PEDTYPE_PLAYER4:
		case PEDTYPE_UNUSED1:
		case PEDTYPE_SPECIAL: return;
		case PEDTYPE_COP: ms_nNumCop++; break;
		case PEDTYPE_EMERGENCY:
		case PEDTYPE_FIREMAN: ms_nNumEmergency++; break;
		case PEDTYPE_GANG1: ms_nNumGang1++; break;
		case PEDTYPE_GANG2: ms_nNumGang2++; break;
		case PEDTYPE_GANG3: ms_nNumGang3++; break;
		case PEDTYPE_GANG4: ms_nNumGang4++; break;
		case PEDTYPE_GANG5: ms_nNumGang5++; break;
		case PEDTYPE_GANG6: ms_nNumGang6++; break;
		case PEDTYPE_GANG7: ms_nNumGang7++; break;
		case PEDTYPE_GANG8: ms_nNumGang8++; break;
		case PEDTYPE_GANG9: ms_nNumGang9++; break;
		case PEDTYPE_CIVMALE:
		case PEDTYPE_CRIMINAL: ms_nNumCivMale++; break;
		case PEDTYPE_CIVFEMALE:
		case PEDTYPE_PROSTITUTE: ms_nNumCivFemale++; break;
		case PEDTYPE_UNUSED2: ms_nNumDummy++; break;
		default: Error("Unknown ped type, UpdatePedCount, Population.cpp"); break;
		}
	} else {
		switch (pedType) {
		case PEDTYPE_PLAYER1:
		case PEDTYPE_PLAYER2:
		case PEDTYPE_PLAYER3:
		case PEDTYPE_PLAYER4:
		case PEDTYPE_UNUSED1:
		case PEDTYPE_SPECIAL: return;
		case PEDTYPE_COP: ms_nNumCop--; break;
		case PEDTYPE_EMERGENCY:
		case PEDTYPE_FIREMAN: ms_nNumEmergency--; break;
		case PEDTYPE_GANG1: ms_nNumGang1--; break;
		case PEDTYPE_GANG2: ms_nNumGang2--; break;
		case PEDTYPE_GANG3: ms_nNumGang3--; break;
		case PEDTYPE_GANG4: ms_nNumGang4--; break;
		case PEDTYPE_GANG5: ms_nNumGang5--; break;
		case PEDTYPE_GANG6: ms_nNumGang6--; break;
		case PEDTYPE_GANG7: ms_nNumGang7--; break;
		case PEDTYPE_GANG8: ms_nNumGang8--; break;
		case PEDTYPE_GANG9: ms_nNumGang9--; break;
		case PEDTYPE_CIVMALE:
		case PEDTYPE_CRIMINAL: ms_nNumCivMale--; break;
		case PEDTYPE_CIVFEMALE:
		case PEDTYPE_PROSTITUTE: ms_nNumCivFemale--; break;
		case PEDTYPE_UNUSED2: ms_nNumDummy--; break;
		default: Error("Unknown ped type, UpdatePedCount, Population.cpp"); break;
		}
	}
}

void
CPopulation::MoveCarsAndPedsOutOfAbandonedZones()
{
}

float
CPopulation::PedCreationDistMultiplier()
{
	float mult;
	if (FindPlayerVehicle() == nil)
		mult = 1.0f;
	else {
		float speed = sqrtf(FindPlayerVehicle()->GetMoveSpeed().x * FindPlayerVehicle()->GetMoveSpeed().x +
			FindPlayerVehicle()->GetMoveSpeed().y * FindPlayerVehicle()->GetMoveSpeed().y);
		mult = MinF(MaxF(speed - 0.1f + 1.0f, 1.0f), 1.5f);
	}
	return mult;
}

bool
CPopulation::IsSunbather(int32)
{
	return false;
}

bool
CPopulation::CanSolicitPlayerOnFoot(int32 model)
{
	return false;
}

bool
CPopulation::CanSolicitPlayerInCar(int32 model)
{
	if (model == MI_HFYPR || model == MI_BFYPR || model == MI_WFYPR)
		return true;
	return false;
}

bool
CPopulation::CanJeerAtStripper(int32)
{
	return false;
}

int32
CPopulation::ComputeRandomisedGangSize()
{
	return CGeneral::GetRandomNumberInRange(2, 4);
}

void
CPopulation::PlaceGangMembers(ePedType pedType, int32 pedAmount, const CVector &coors)
{
	if (base::RandomReal() < 0.333f)
		PlaceGangMembersInFormation(pedType, pedAmount, coors);
	else
		PlaceGangMembersInCircle(pedType, pedAmount, coors);
}

// Names ours
inline void
SetGangAccuracy(CPed *ped, CGangInfo *gang)
{
	ped->m_wepAccuracy = MinF((uint8)gang->m_nAccuracy * 1.25f, 100.0f);
}

void
CPopulation::PlaceGangMembersInFormation(ePedType pedType, int32 pedAmount, const CVector &coors)
{
	if (TheCamera.IsSphereVisible(coors, 3.0f) &&
		(coors - FindPlayerPed()->GetPosition()).Magnitude2D() < GetMinCreationDist())
		return;
	if (!CPedPlacement::IsPositionClearForPed(coors, 3.0f, -1, nil))
		return;
	bool found;
	float z = CWorld::FindGroundZFor3DCoord(coors.x, coors.y, coors.z + 1.0f, &found) + 1.0f;
	if (!found)
		return;
	z = Max(coors.z, z);
	int32 model = ChooseGangOccupation(pedType - PEDTYPE_GANG1);
	if (!IsPedModelLoaded(model))
		return;
	CPed *leader = AddPed(pedType, model, CVector(coors.x, coors.y, z), 0, true);
	if (leader == nil)
		return;
	leader->SetObjective(OBJECTIVE_NONE);
	leader->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
	leader->bIsLeader = true;
	leader->m_wepAccuracy = Min(100.0f, (uint8)CGangs::GetGangInfo(pedType - PEDTYPE_GANG1)->m_nAccuracy * 1.25f);
	if (CGangs::GetWillAttackPlayerWithCops(pedType))
		leader->bCanAttackPlayerWithCops = true;

	CPed *peds[4];
	int32 i;
	int32 numPeds = 1;
	peds[0] = leader;
	for (i = 1; i < pedAmount; i++) {
		int32 pedModel = ChooseGangOccupation(pedType - PEDTYPE_GANG1);
		if (IsPedModelLoaded(pedModel)) {
			CPed *ped = AddPed(pedType, pedModel, CVector(coors.x, coors.y, z), 0, true);
			if (ped) {
				ped->SetObjective(OBJECTIVE_FOLLOW_CHAR_IN_FORMATION, leader);
				ped->SetFormation((eFormation)i);
				ped->m_wepAccuracy =
					Min(100.0f, (uint8)CGangs::GetGangInfo(pedType - PEDTYPE_GANG1)->m_nAccuracy * 1.25f);
				CVector pos = ped->GetFormationPosition();
				bool foundGround;
				float pedZ = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, &foundGround) + 1.0f;
				pedZ = Max(pos.z, pedZ);
				if (!foundGround || Abs(pedZ - leader->GetPosition().z) > 1.0f ||
					!CWorld::GetIsLineOfSightClear(CVector(pos.x, pos.y, pedZ), leader->GetPosition(), true, false,
						false, false, false, false, false, false))
					RemovePed(ped);
				else {
					MovePed(ped, pos.x, pos.y, pedZ);
					peds[numPeds++] = ped;
					if (CGangs::GetWillAttackPlayerWithCops(pedType))
						ped->bCanAttackPlayerWithCops = true;
					CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)ped->m_rslObject, 0);
				}
			}
		}
	}
	if (numPeds < 2) {
		for (i = 0; i < numPeds; i++)
			RemovePed(peds[i]);
	} else {
		for (i = 1; i < numPeds; i++)
			peds[i]->SetLeader(peds[0]);
	}
}

// Not the function of CGeneral: the difference of the limits is computed at run time
inline float
GetRandomNumberInRange(const float &low, const float &high)
{
	return low + (high - low) * base::RandomReal();
}

void
CPopulation::PlaceGangMembersInCircle(ePedType pedType, int32 pedAmount, const CVector &coors)
{
	if (pedAmount < 2)
		return;
	float angle = TWOPI / pedAmount;
	float radius = sqrtf(0.5f / (1.0f - cosf(angle))); // neighbours stand one metre apart
	if (TheCamera.IsSphereVisible(coors, radius) &&
		(coors - FindPlayerPed()->GetPosition()).Magnitude2D() < GetMinCreationDist())
		return;
	if (!CPedPlacement::IsPositionClearForPed(coors, radius, -1, nil))
		return;

	bool isBikerGang = IsBikerGang(pedType);
	CPed *peds[4];
	int32 i;
	CVector firstPos;
	int32 numPeds = 0;
	for (i = 0; i < pedAmount; i++) {
		float angleOffset = angle * GetRandomNumberInRange(-0.2f, 0.2f);
		float radiusOffset;
		if (isBikerGang)
			radiusOffset = radius * GetRandomNumberInRange(0.2f, 0.4f);
		else
			radiusOffset = radius * GetRandomNumberInRange(-0.2f, 0.2f);
		float pedAngle = angle * i + angleOffset;
		float cosAngle = cosf(pedAngle);
		float pedRadius = radius + radiusOffset;
		float dx = pedRadius * cosAngle;
		float dy = pedRadius * sinf(pedAngle);
		bool found;
		float z = CWorld::FindGroundZFor3DCoord(coors.x + dx, coors.y + dy, coors.z + 1.0f, &found) + 1.0f;
		if (!found)
			continue;
		CVector pos(coors.x + dx, coors.y + dy, Max(coors.z, z));
		if (i == 0)
			firstPos = pos;
		int32 model = ChooseGangOccupation(pedType - PEDTYPE_GANG1);
		if (!IsPedModelLoaded(model))
			continue;

		CEntity *obstacles[4];
		int32 k;
		for (k = 0; k < 4; k++)
			obstacles[k] = nil;
		CPedPlacement::IsPositionClearForPed(pos, CModelInfo::GetColModel(model)->boundingSphere.radius, 4, obstacles);
		bool blocked = false;
		for (int32 j = 0; j < 4; j++)
			if (obstacles[j]) {
				CEntity *obstacle = obstacles[j];
				bool isOneOfUs = false;
				for (k = 0; k < numPeds; k++)
					if (obstacle == peds[k]) {
						isOneOfUs = true;
						break;
					}
				if (!isOneOfUs) {
					blocked = true;
					break;
				}
			}
		bool canSeeFirst;
		if (i == 0)
			canSeeFirst = true;
		else
			canSeeFirst =
				CWorld::GetIsLineOfSightClear(pos, firstPos, true, false, false, false, false, false, false, false);
		bool sameHeight;
		if (i == 0)
			sameHeight = true;
		else
			sameHeight = Abs(pos.z - firstPos.z) < 1.0f;
		if (!blocked && canSeeFirst && sameHeight) {
			CPed *ped = AddPed(pedType, model, pos, 0, true);
			if (ped) {
				peds[numPeds++] = ped;
				ped->m_fRotationDest = ped->m_fRotationCur =
					CGeneral::GetRadianAngleBetweenPoints(coors.x, coors.y, pos.x, pos.y);
				SetGangAccuracy(ped, CGangs::GetGangInfo(pedType - PEDTYPE_GANG1));
				if (CGangs::GetWillAttackPlayerWithCops(pedType))
					ped->bCanAttackPlayerWithCops = true;
				CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)ped->m_rslObject, 0);
			} else
				RemovePed(ped);
		}
	}

	bool alone = numPeds < 2;
	if (alone) {
		for (i = 0; i < numPeds; i++)
			RemovePed(peds[i]);
		return;
	} else {
		// They talk in pairs; with an odd number one of them faces the first
		for (i = 0; i < numPeds / 2; i++) {
			if (!isBikerGang) {
				int32 next = i + 1;
				peds[i]->SetChat(peds[numPeds - next], 100000);
				peds[numPeds - next]->SetChat(peds[i], 100000);
			} else if (i == 0)
				peds[0]->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
		}
		if (numPeds & 1) {
			CPed *ped = peds[(numPeds - 1) / 2];
			ped->SetHeading(CGeneral::GetRadianAngleBetweenPoints(
				ped->GetPosition().x, ped->GetPosition().y, peds[0]->GetPosition().x, peds[0]->GetPosition().y));
			ped->SetPedState(PED_UNKNOWN);
		}
	}
	if (!alone) {
		peds[0]->bIsLeader = true;
		for (i = 1; i < numPeds; i++)
			peds[i]->SetLeader(peds[0]);
	}
}

// Groups of peds that stand together and talk, in the shopping mall
void
CPopulation::PlaceMallPedsAsStationaryGroup(const CVector &coors, int32 group)
{
	if (CGame::currArea != AREA_MALL)
		return;
	int32 numPeds = CGeneral::GetRandomNumberInRange(0, 4) + 3;
	float angleStep = TWOPI / numPeds;
	float circleRadius = sqrtf(0.5f / (1.0f - cosf(angleStep)));
	if (TheCamera.IsSphereVisible(coors, circleRadius) &&
		(coors - FindPlayerPed()->GetPosition()).Magnitude2D() < PedCreationDistMultiplier() * MIN_CREATION_DIST)
		return;
	if (!CPedPlacement::IsPositionClearForPed(coors, circleRadius, -1, nil))
		return;
	CVector leaderPos;
	CPed *createdPeds[8];
	int32 numCreated = 0;
	int32 j, k;
	int32 i;
	for (i = 0; i < numPeds; i++) {
		bool foundGround;
		float angleOffset = angleStep * CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);
		float radiusOffset = circleRadius * CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);
		float angle = angleStep * i + angleOffset;
		float dist = circleRadius + radiusOffset;
		float xOffset = dist * cosf(angle);
		float yOffset = dist * sinf(angle);
		float groundZ =
			CWorld::FindGroundZFor3DCoord(coors.x + xOffset, coors.y + yOffset, coors.z + 1.0f, &foundGround) + 1.0f;
		if (!foundGround)
			continue;
		CVector finalPos(coors.x + xOffset, coors.y + yOffset, Max(coors.z, groundZ));
		if (i == 0)
			leaderPos = finalPos;
		int32 model = ChooseCivilianOccupation(group);
		ePedType pedType = (ePedType)GetPedTypeOfModel(model);
		if (!IsPedModelLoaded(model))
			continue;
		CEntity *obstacles[8];
		for (k = 0; k < 8; k++)
			obstacles[k] = nil;
		CPedPlacement::IsPositionClearForPed(
			finalPos, CModelInfo::GetColModel(model)->boundingSphere.radius, 8, obstacles);
		bool foundObstacle = false;
		for (j = 0; j < 8; j++) {
			CEntity *obstacle = obstacles[j];
			if (obstacle) {
				bool isMember = false;
				for (k = 0; k < numCreated; k++)
					if (obstacle == createdPeds[k]) {
						isMember = true;
						break;
					}
				if (!isMember) {
					foundObstacle = true;
					break;
				}
			}
		}
		bool canSeeLeader;
		if (i == 0)
			canSeeLeader = true;
		else
			canSeeLeader = CWorld::GetIsLineOfSightClear(
				finalPos, leaderPos, true, false, false, false, false, false, false, false);
		bool sameHeight;
		if (i == 0)
			sameHeight = true;
		else
			sameHeight = Abs(finalPos.z - leaderPos.z) < 1.0f;
		if (!foundObstacle && canSeeLeader && sameHeight) {
			CPed *newPed = AddPed(pedType, model, finalPos, 0, true);
			if (newPed) {
				createdPeds[numCreated++] = newPed;
				float heading = CGeneral::GetRadianAngleBetweenPoints(coors.x, coors.y, finalPos.x, finalPos.y);
				newPed->m_fearFlags = 0;
				newPed->m_fRotationCur = heading;
				newPed->m_fRotationDest = heading;
				CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)newPed->m_rslObject, 0);
			} else
				RemovePed(nil);
		}
	}
	if (numCreated < 7) { // always so, there are not more than six
		for (i = 0; i < numCreated; i++)
			RemovePed(createdPeds[i]);
	} else {
		for (i = 0; i < numCreated / 2; i++) {
			createdPeds[i]->SetChat(createdPeds[numCreated - 1 - i], 100000);
			createdPeds[numCreated - 1 - i]->SetChat(createdPeds[i], 100000);
		}
		if (numCreated % 2 != 0) {
			CPed *middle = createdPeds[(numCreated - 1) / 2];
			middle->SetHeading(CGeneral::GetRadianAngleBetweenPoints(middle->GetPosition().x, middle->GetPosition().y,
				createdPeds[0]->GetPosition().x, createdPeds[0]->GetPosition().y));
			middle->SetPedState(PED_UNKNOWN);
		}
		if (numCreated >= 2) {
			createdPeds[0]->bIsLeader = true;
			for (i = 1; i < numCreated; i++)
				createdPeds[i]->SetLeader(createdPeds[0]);
		}
	}
}

void
CPopulation::PlaceCouple(ePedType manType, int32 man, ePedType womanType, int32 woman, CVector coors)
{
	if (manType != PEDTYPE_CIVMALE || womanType != PEDTYPE_CIVFEMALE)
		return;
	if (TheCamera.IsSphereVisible(coors, 1.5f) && IsTooCloseToCreatePed(coors, FindPlayerPed()->GetPosition()))
		return;
	if (!CPedPlacement::IsPositionClearForPed(coors, CModelInfo::GetColModel(man)->boundingSphere.radius, -1, nil))
		return;
	bool found;
	float z = coors.z;
	float groundZ = CWorld::FindGroundZFor3DCoord(coors.x, coors.y, z + 1.0f, &found) + 1.0f;
	if (!found)
		return;
	z = Max(z, groundZ);
	if (!IsPedModelLoaded(man))
		return;
	CPed *manPed = AddPed(manType, man, CVector(coors.x, coors.y, z), 0, true);
	if (manPed == nil)
		return;
	manPed->SetObjective(OBJECTIVE_NONE);
	manPed->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
	manPed->bIsLeader = true;
	CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)manPed->m_rslObject, 0);
	if (!IsPedModelLoaded(woman))
		return;
	CPed *womanPed = AddPed(womanType, woman, CVector(coors.x, coors.y, z), 0, true);
	if (womanPed == nil)
		return;
	womanPed->SetObjective(OBJECTIVE_FOLLOW_CHAR_IN_FORMATION, manPed);
	womanPed->SetFormation(FORMATION_RIGHT);
	CVector pos = womanPed->GetFormationPosition();
	bool foundGround;
	float womanZ = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, &foundGround) + 1.0f;
	if (!foundGround) {
		RemovePed(manPed);
		RemovePed(womanPed);
		return;
	}
	womanZ = Max(pos.z, womanZ);
	MovePed(womanPed, pos.x, pos.y, womanZ);
	CEntity *obstacles[3] = { nil, nil, nil };
	CPedPlacement::IsPositionClearForPed(pos, CModelInfo::GetColModel(woman)->boundingSphere.radius, 3, obstacles);
	for (int32 i = 0; i < 3; i++)
		if (obstacles[i] && obstacles[i] != manPed && obstacles[i] != womanPed) {
			RemovePed(manPed);
			RemovePed(womanPed);
			return;
		}
	CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)womanPed->m_rslObject, 0);
}

int32 CPopulation::NumMiamiViceCops; // 0x3D7CF0
