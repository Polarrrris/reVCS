// CarCtrl.cpp: CCarCtrl. Functions in address order (0x212938 ... 0x21F7C0)
#include "formats.h"
#include "notext.h"
#include "carctrl.h"
#include "vehicle.h"
#include "heli.h"
#include "ped.h"
#include "world.h"
#include "timer.h"
#include "general.h"
#include "handling.h"
#include "palette.h"
#include "camera.h"
#include "game.h"
#include "garages.h"
#include "carai.h"
#include "zones.h"
#include "streaming.h"
#include "pathfind.h"
#include "pools.h"
#include "effects.h"
#include "statlines.h"
#include "modelindices.h"
#include "accident.h"
#include "fire.h"
#include "playerinfo.h"
#include "population.h"
#include "animation.h"
#include "waterlevel.h"
#include "roadblocks.h"
#include "cranes.h"
#include "cargen.h"
#include "gangs.h"
#include "inifile.h"
#include "modelids.h"
#include "newvehicles.h"
#include "heap.h"

#define DISTANCE_TO_SPAWN_ROADBLOCK_PEDS (51.0f)
#define DISTANCE_TO_SCAN_FOR_DANGER (16.0f)
#define DISTANCE_TO_SCAN_FOR_PED_DANGER (11.0f)
#define ONSCREEN_DESPAWN_RANGE (160.0f)
#define OFFSCREEN_DESPAWN_RANGE (60.0f)
#define REQUEST_ONSCREEN_DISTANCE (110.0f)
#define EXTENDED_RANGE_DESPAWN_MULTIPLIER (1.5f)

#define MAX_CARS_TO_KEEP (2)
#define ATTEMPTS_TO_FIND_NEXT_NODE (15)
#define LANE_WIDTH (5.0f)
#define PATH_LINK(i) gpThePaths->m_carPathLinks[i]
#define DISTANCE2D(a, b) Sqrt(((a).x - (b).x) * ((a).x - (b).x) + ((a).y - (b).y) * ((a).y - (b).y))

enum { PATH_DIRECTION_NONE, PATH_DIRECTION_STRAIGHT = 1, PATH_DIRECTION_RIGHT = 2, PATH_DIRECTION_LEFT = 4 };

CVehicle *apCarsToKeep[MAX_CARS_TO_KEEP];
uint32 aCarsToKeepTime[MAX_CARS_TO_KEEP];

float CCarCtrl::CarDensityMultiplier = 1.0f;
int32 CCarCtrl::NumRandomCars = 0;
int32 CCarCtrl::NumLawEnforcerCars = 0;
int32 CCarCtrl::NumMissionCars = 0;
int32 CCarCtrl::NumParkedCars = 0;
int32 CCarCtrl::NumPermanentVehicles = 0;
int32 CCarCtrl::NumAmbulancesOnDuty = 0;
int32 CCarCtrl::NumFiretrucksOnDuty = 0;
uint32 CCarCtrl::LastTimeAmbulanceCreated = 0;
uint32 CCarCtrl::LastTimeFireTruckCreated = 0;
uint32 CCarCtrl::LastTimeLawEnforcerCreated = 0;
uint8 CCarCtrl::CountDownToCarsAtStart = 0;
int32 unk_48A998 = 0; // not used
uint32 CCarCtrl::MsBeforeNextCreateCar = 0;
int32 *CCarCtrl::TotalNumOfCarsOfRating = nil;
bool CCarCtrl::bCarsGeneratedAroundCamera = false;
int32 CCarCtrl::MaxNumberOfCarsInUse = 16;
int32 CCarCtrl::MiamiViceCycle = 0;
uint32 CCarCtrl::LastTimeMiamiViceGenerated = 0;
bool CCarCtrl::bMadDriversCheat = false;

enum {
	POOR = 1,
	EXEC = 3,
	BIG = 5,
	FIRST_BOAT_RATING = 9,
	COPS = 13,
	FIRST_GANG_CAR_RATING = 14,
	COPS_BOAT = 23,
	COPS_BIKE,
	NUM_GANG_CAR_CLASSES = 9
};

bool
MayUseDisabledRoads(CVehicle *pVehicle)
{
	bool result = false;
	//! @bug compares the type with traffic classes
	if (((pVehicle->m_vehType == COPS || pVehicle->m_vehType == COPS_BIKE) &&
			CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_nWantedLevel > 0) ||
		pVehicle->bMayUseDisabledRoads)
		result = true;
	return result;
}

#ifdef LCS_LIBRW
extern int32 gMoreCars; // extras/World.cpp: SETTING_TRAFFIC over 100 %
// The original makes cars at two distances only, 40 m where nobody sees it and 110 m in front, and there is not always
// room. The additional ones come at any distance around these. -1: the original
static float gCarPlace = -1.0f;
#endif

void
CCarCtrl::GenerateRandomCars()
{
	if (CCutsceneMgr::GetRunning() || CGame::currArea == AREA_MALL) {
		CountDownToCarsAtStart = 2;
		return;
	}
	if (NumRandomCars < 30) {
		if (CountDownToCarsAtStart != 0) {
			if (--CountDownToCarsAtStart == 0) {
				for (int16 i = 0; i < 100; i++) {
					GenerateOneRandomCar();
					GenerateOneRandomCar();
					GenerateOneRandomCar();
				}
				CTheCarGenerators::GenerateEvenIfPlayerIsCloseCounter = 20;
			}
		} else {
			GenerateOneRandomCar();
			for (int32 i = 0; i < 5; i++)
				GenerateOneRandomCar();
#ifdef LCS_LIBRW
			for (int32 i = 0; i < 6 * gMoreCars; i++) {
				gCarPlace = CGeneral::GetRandomNumberInRange(0.0f, 1.0f);
				GenerateOneRandomCar();
			}
			gCarPlace = -1.0f;
#endif
		}
	}
	// about once in four seconds
	if ((CTimer::GetTimeInMilliseconds() & 0xFFFFF000) != (CTimer::GetPreviousTimeInMilliseconds() & 0xFFFFF000))
		GenerateEmergencyServicesCar();
}

static inline float
GetPositionAlongCurrentCurve(CVehicle *pVehicle)
{
	return ((float)CTimer::GetTimeInMilliseconds() - pVehicle->GetAutoPilot()->m_nTimeEnteredCurve) /
		pVehicle->GetAutoPilot()->m_nTimeToSpendOnCurrentCurve;
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline void
GetPointOnCurrentCurve(CVehicle *pVehicle, CVector *pos, CVector *dir)
{
	pVehicle->GetAutoPilot()->GetCurvePoint(GetPositionAlongCurrentCurve(pVehicle), pos, dir);
}

void
CCarCtrl::GenerateOneRandomCar()
{
	CVector spawnPosition, direction2D, direction, finalPosition, vectorBetweenNodes, directionIncludingCurve;
	CVector speedDifferenceWithTarget, distanceToTarget, moveSpeed;
	CColPoint colPoint;
	CZoneInfo zone;
	CVector vecTargetPos, vecPlayerSpeed;
	CAutoPilotNode routeCurrent, routeNext;
	int32 carClass, carModel;
	int32 curNodeId, nextNodeId;
	float positionBetweenNodes;
	float frontX, frontY, preferredDistance, angleLimit;
	int16 newLink;
	bool invertAngleLimitTest, testForCollision;
	bool bTopDownCamera = false;
	int32 numDebugCars = 0;
	bool bGenerateCops = false;
	CPlayerInfo *pPlayer = &CWorld::Players[CWorld::PlayerInFocus];
	vecTargetPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
	vecPlayerSpeed = FindPlayerSpeed();
	gpTheZones->GetZoneInfoForTimeOfDay(&vecTargetPos, &zone);
	pPlayer->m_nTrafficMultiplier = zone.carDensity * pPlayer->m_fRoadDensity;
	//! GUESS: the original has a test here that only the later passes of the compiler find to be always false, with an
	//! empty loop behind it. No instruction of it is left, so what it did is not known (debug code of another build?)
	if (Max(numDebugCars, 0) > 0)
		do {
			numDebugCars = 0;
		} while (0);
	if (NumRandomCars >= pPlayer->m_nTrafficMultiplier * CarDensityMultiplier * CIniFile::CarNumberMultiplier)
		return;
	if (NumRandomCars + NumLawEnforcerCars + NumMissionCars + NumParkedCars + NumAmbulancesOnDuty +
			NumFiretrucksOnDuty >=
		MaxNumberOfCarsInUse)
		return;
	if (cMainMemoryManager::Instance()->GetFreeMemory() < 100 * 1024)
		return;
	CPlayerPed *pPlayerPed = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
	if (pPlayerPed->m_Wanted.m_nWantedLevel > 1 &&
		NumLawEnforcerCars < pPlayerPed->m_Wanted.m_MaximumLawEnforcerVehicles &&
		pPlayerPed->m_Wanted.m_CurrentCops < pPlayerPed->m_Wanted.m_MaxCops && CGame::currArea == AREA_MAIN_MAP) {
		int32 rnd = CGeneral::GetRandomNumber() % 31;
		switch (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_nWantedLevel) {
		case 2: bGenerateCops = rnd > 15; break;
		case 3: bGenerateCops = true; break;
		case 4: bGenerateCops = true; break;
		case 5: bGenerateCops = true; break;
		case 6: bGenerateCops = true; break;
		}
	}
	if (bGenerateCops) {
		carModel = ChoosePoliceCarModel();
		if (carModel == MI_ELECTRAP)
			carClass = COPS_BIKE;
		else
			carClass = COPS;
	} else {
		int32 attempts = 0;
		for (;;) {
			carModel = ChooseModel(&zone, &carClass);
			if (carModel == -1)
				return;
			attempts++;
			if (carClass != COPS && carClass != COPS_BIKE ||
				CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_nWantedLevel <= 0)
				break;
			if (attempts >= 5)
				break;
		}
		if (carClass == COPS && ChoosePoliceCarModel() == MI_ELECTRAP) {
			carClass = COPS_BIKE;
			carModel = MI_ELECTRAP;
		}
	}
	if (carModel >= 0 && CStreaming::IsMissionModel(carModel))
		return;
	if (TheCamera.GetForward().z < -0.9f) {
		// looking down: anywhere around the player
		bTopDownCamera = true;
		frontX = frontY = 0.707f;
		invertAngleLimitTest = true;
		angleLimit = -1.0f;
		preferredDistance = OFFSCREEN_DESPAWN_RANGE - 5.0f;
	} else {
		CVehicle *pPlayerVehicle = FindPlayerVehicle();
		if (pPlayerVehicle) {
			float speedX = pPlayerVehicle->GetMoveSpeed().x;
			float speedY = pPlayerVehicle->GetMoveSpeed().y;
			float speed = Sqrt(speedX * speedX + speedY * speedY);
			if (speed > 0.4f) {
				testForCollision = false;
				frontX = speedX / speed;
				frontY = speedY / speed;
				switch (CTimer::GetFrameCounter() & 3) {
				case 0:
				case 1:
					// in a narrow angle in front of the player
					invertAngleLimitTest = true;
					angleLimit = 0.85f;
					preferredDistance = TheCamera.GenerationDistMultiplier * REQUEST_ONSCREEN_DISTANCE;
					break;
				case 2:
					invertAngleLimitTest = true;
					angleLimit = 0.707f;
					preferredDistance = TheCamera.GenerationDistMultiplier * REQUEST_ONSCREEN_DISTANCE;
					break;
				case 3:
					// close to the player, at the side
					angleLimit = 0.707f;
					invertAngleLimitTest = false;
					preferredDistance = 40.0f;
					break;
				}
			} else if (speed > 0.1f) {
				testForCollision = false;
				frontX = speedX / speed;
				frontY = speedY / speed;
				switch (CTimer::GetFrameCounter() & 3) {
				case 0:
					invertAngleLimitTest = true;
					angleLimit = 0.85f;
					preferredDistance = TheCamera.GenerationDistMultiplier * REQUEST_ONSCREEN_DISTANCE;
					break;
				case 1:
					invertAngleLimitTest = true;
					angleLimit = 0.707f;
					preferredDistance = TheCamera.GenerationDistMultiplier * REQUEST_ONSCREEN_DISTANCE;
					break;
				case 2:
				case 3:
					angleLimit = 0.707f;
					invertAngleLimitTest = false;
					preferredDistance = 40.0f;
					break;
				}
			} else {
				frontX = TheCamera.CamFrontXNorm;
				frontY = TheCamera.CamFrontYNorm;
				testForCollision = true;
				switch (CTimer::GetFrameCounter() & 1) {
				case 0:
					invertAngleLimitTest = true;
					angleLimit = 0.707f;
					preferredDistance = TheCamera.GenerationDistMultiplier * REQUEST_ONSCREEN_DISTANCE;
					break;
				case 1:
					angleLimit = 0.707f;
					invertAngleLimitTest = false;
					preferredDistance = 40.0f;
					break;
				}
			}
		} else {
			frontX = TheCamera.CamFrontXNorm;
			frontY = TheCamera.CamFrontYNorm;
			testForCollision = true;
			switch (CTimer::GetFrameCounter() & 1) {
			case 0:
				invertAngleLimitTest = true;
				angleLimit = 0.707f;
				preferredDistance = TheCamera.GenerationDistMultiplier * REQUEST_ONSCREEN_DISTANCE;
				break;
			case 1:
				angleLimit = 0.707f;
				invertAngleLimitTest = false;
				preferredDistance = 40.0f;
				break;
			}
		}
	}
#ifdef LCS_LIBRW
	if (gCarPlace >= 0.0f && !bTopDownCamera)
		preferredDistance *= preferredDistance == 40.0f ? 0.75f + 0.65f * gCarPlace : 1.0f + 0.35f * gCarPlace;
#endif
	// boats only when the node closest to the player is one of the water
	int32 playerNodeId = gpThePaths->FindNodeClosestToCoors(FindPlayerCoors(), 0,
		TheCamera.GenerationDistMultiplier * REQUEST_ONSCREEN_DISTANCE, false, false, false, 2, false);
	if (playerNodeId == -1)
		return;
	CVector2D curNodePos, nextNodePos;
	bool bWaterPath = gpThePaths->m_pathNodes[playerNodeId].bWaterPath;
	bool bPursuit = (carClass == COPS || carClass == COPS_BIKE) &&
		CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_nWantedLevel > 0;
	if (!gpThePaths->GenerateCarCreationCoors(vecTargetPos.x, vecTargetPos.y, frontX, frontY, preferredDistance,
			angleLimit, invertAngleLimitTest, &spawnPosition, &curNodeId, &nextNodeId, &positionBetweenNodes, bPursuit,
			bWaterPath))
		return;
	bool bBoatGenerated = false;
	uint8 spawnRate = Min<uint8>(
		gpThePaths->m_pathNodes[curNodeId].GetSpawnRate(), gpThePaths->m_pathNodes[nextNodeId].GetSpawnRate());
	if (!CanGenerateRandomCar(spawnPosition))
		return;
	if ((CGeneral::GetRandomNumber() & 0xF) > spawnRate)
		return;
	if (gpThePaths->m_pathNodes[curNodeId].bWaterPath) {
		if (!bGenerateBoats)
			return;
		bBoatGenerated = true;
		if (carClass == COPS || carClass == COPS_BIKE) {
			carClass = COPS_BOAT;
			carModel = MI_PREDATOR;
			if (!CStreaming::HasModelLoaded(MI_PREDATOR)) {
				CStreaming::RequestModel(MI_PREDATOR, STREAMFLAGS_DEPENDENCY, "GenerateOneRandomCar");
				return;
			}
		} else {
			int32 i = 10;
			do {
				carClass = ChooseBoatRating(&zone);
				carModel = ChooseBoatModel(carClass);
				i--;
			} while ((carModel == -1 || !CStreaming::HasModelLoaded(carModel)) && i > 0);
			if (i == 0)
				return;
		}
	}
	if (!bBoatGenerated &&
		gpTheZones->FindInformationZoneForPosition(&vecTargetPos) !=
			gpTheZones->FindInformationZoneForPosition(&spawnPosition)) {
		// the car appears in another zone than the player's: choose again
		CZoneInfo spawnZone;
		gpTheZones->GetZoneInfoForTimeOfDay(&spawnPosition, &spawnZone);
		if (bGenerateCops) {
			carModel = ChoosePoliceCarModel();
			if (carModel == MI_ELECTRAP)
				carClass = COPS_BIKE;
			else
				carClass = COPS;
		} else {
			int32 attempts = 0;
			for (;;) {
				carModel = ChooseModel(&spawnZone, &carClass);
				if (carModel == -1)
					return;
				attempts++;
				if (carClass != COPS && carClass != COPS_BIKE ||
					CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_nWantedLevel <= 0)
					break;
				if (attempts >= 5)
					break;
			}
		}
		if (carClass == COPS && ChoosePoliceCarModel() == MI_ELECTRAP) {
			carClass = COPS_BIKE;
			carModel = MI_ELECTRAP;
		}
	}
	int16 colliding = 0;
	CWorld::FindObjectsKindaColliding(
		spawnPosition, bBoatGenerated ? 40.0f : 10.0f, true, &colliding, 2, 0, false, true, true, false, false);
	if (colliding != 0)
		return;
	int16 idInNode = 0;
	while (idInNode < gpThePaths->m_pathNodes[curNodeId].numLinks &&
		gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curNodeId].firstLink + idInNode) != nextNodeId)
		idInNode++;
	idInNode += gpThePaths->m_pathNodes[curNodeId].firstLink;
	int16 connectionId = gpThePaths->m_carPathConnections[idInNode];
	int16 lanesOnCurrentRoad;
	if (PATH_LINK(connectionId).pathNodeIndex == nextNodeId)
		lanesOnCurrentRoad = PATH_LINK(connectionId).numLeftLanes;
	else
		lanesOnCurrentRoad = PATH_LINK(connectionId).numRightLanes;
	if (lanesOnCurrentRoad == 0)
		return;
	CVehicle *pVehicle;
	if (((CVehicleModelInfo *)CModelInfo::GetModelInfo(carModel))->m_vehicleType == VEHICLE_TYPE_BIKE)
		pVehicle = new CBike(carModel, RANDOM_VEHICLE);
	else if (((CVehicleModelInfo *)CModelInfo::GetModelInfo(carModel))->m_vehicleType == VEHICLE_TYPE_BICYCLE)
		pVehicle = new CBicycle(carModel, RANDOM_VEHICLE);
	else if (((CVehicleModelInfo *)CModelInfo::GetModelInfo(carModel))->m_vehicleType == VEHICLE_TYPE_JETSKI)
		pVehicle = new CBoat(carModel, RANDOM_VEHICLE);
	else if (((CVehicleModelInfo *)CModelInfo::GetModelInfo(carModel))->m_vehicleType == VEHICLE_TYPE_QUAD)
		pVehicle = new CQuad(carModel, RANDOM_VEHICLE);
	else if (((CVehicleModelInfo *)CModelInfo::GetModelInfo(carModel))->m_vehicleType == VEHICLE_TYPE_BOAT)
		pVehicle = new CBoat(carModel, RANDOM_VEHICLE);
	else
		pVehicle = new CAutomobile(carModel, RANDOM_VEHICLE, true);
	routeCurrent.m_nRouteNode = curNodeId;
	routeNext.m_nRouteNode = nextNodeId;
	switch (carClass) {
	case COPS:
		pVehicle->GetAutoPilot()->m_nTempAction = TEMPACT_NONE;
		pVehicle->GetAutoPilot()->SetStayInFastLane(true);
		if (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_nWantedLevel == 0) {
			pVehicle->GetAutoPilot()->SetCruiseSpeed((int8)(CGeneral::GetRandomNumberInRange(12.0f, 16.0f)));
			pVehicle->GetAutoPilot()->m_fMaxTrafficSpeed = pVehicle->GetAutoPilot()->GetCruiseSpeed();
			pVehicle->GetAutoPilot()->m_nCarMission = MISSION_CRUISE;
			pVehicle->GetAutoPilot()->m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		} else {
			pVehicle->GetAutoPilot()->SetCruiseSpeed((int8)(CCarAI::FindPoliceCarSpeedForWantedLevel(pVehicle)));
			pVehicle->GetAutoPilot()->m_fMaxTrafficSpeed = pVehicle->GetAutoPilot()->GetCruiseSpeed();
			pVehicle->GetAutoPilot()->m_nCarMission = CCarAI::FindPoliceCarMissionForWantedLevel(pVehicle);
			pVehicle->GetAutoPilot()->m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		}
		if (carModel == MI_FBICAR) {
			pVehicle->m_currentColour1.r = pVehicle->m_currentColour1.g = pVehicle->m_currentColour1.b = 0;
			pVehicle->m_currentColour2.r = pVehicle->m_currentColour2.g = pVehicle->m_currentColour2.b = 0;
		}
		pVehicle->bCreatedAsPoliceVehicle = true;
		break;
	case COPS_BIKE:
		pVehicle->GetAutoPilot()->m_nTempAction = TEMPACT_NONE;
		pVehicle->GetAutoPilot()->SetStayInFastLane(true);
		if (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_nWantedLevel == 0) {
			pVehicle->GetAutoPilot()->SetCruiseSpeed((int8)(CGeneral::GetRandomNumberInRange(12.0f, 16.0f)));
			pVehicle->GetAutoPilot()->m_fMaxTrafficSpeed = pVehicle->GetAutoPilot()->GetCruiseSpeed();
			pVehicle->GetAutoPilot()->m_nCarMission = MISSION_CRUISE;
			pVehicle->GetAutoPilot()->m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		} else {
			pVehicle->GetAutoPilot()->SetCruiseSpeed((int8)(CCarAI::FindPoliceCarSpeedForWantedLevel(pVehicle)));
			pVehicle->GetAutoPilot()->m_fMaxTrafficSpeed = pVehicle->GetAutoPilot()->GetCruiseSpeed();
			pVehicle->GetAutoPilot()->m_nCarMission = CCarAI::FindPoliceBikeMissionForWantedLevel(pVehicle);
			pVehicle->GetAutoPilot()->m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		}
		pVehicle->bCreatedAsPoliceVehicle = true;
		break;
	case COPS_BOAT:
		pVehicle->GetAutoPilot()->m_nTempAction = TEMPACT_NONE;
		pVehicle->GetAutoPilot()->SetCruiseSpeed((int8)(CGeneral::GetRandomNumberInRange(12.0f, 16.0f)));
		pVehicle->GetAutoPilot()->m_fMaxTrafficSpeed = pVehicle->GetAutoPilot()->GetCruiseSpeed();
		pVehicle->GetAutoPilot()->m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		pVehicle->GetAutoPilot()->m_nCarMission = CCarAI::FindPoliceBoatMissionForWantedLevel(pVehicle);
		pVehicle->bCreatedAsPoliceVehicle = true;
		break;
	default:
		pVehicle->GetAutoPilot()->m_nCruiseSpeed = CGeneral::GetRandomNumberInRange(9.0f, 14.0f);
		if (carClass == EXEC)
			pVehicle->GetAutoPilot()->m_nCruiseSpeed = CGeneral::GetRandomNumberInRange(12.0f, 18.0f);
		else if (carClass == POOR)
			pVehicle->GetAutoPilot()->m_nCruiseSpeed = CGeneral::GetRandomNumberInRange(7.0f, 10.0f);
		if (pVehicle->GetColModel()->boundingBox.max.y - pVehicle->GetColModel()->boundingBox.min.y > 10.0f ||
			carClass == BIG)
			pVehicle->GetAutoPilot()->SetCruiseSpeed((int8)(pVehicle->GetAutoPilot()->m_nCruiseSpeed * 3 / 4));
		pVehicle->GetAutoPilot()->m_fMaxTrafficSpeed = pVehicle->GetAutoPilot()->GetCruiseSpeed();
		pVehicle->GetAutoPilot()->m_nCarMission = MISSION_CRUISE;
		pVehicle->GetAutoPilot()->m_nTempAction = TEMPACT_NONE;
		pVehicle->GetAutoPilot()->m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		break;
	}
	if (pVehicle->GetModelIndex() == MI_MRWHOOP)
		pVehicle->m_bSirenOrAlarm = true;
	routeNext.m_nPathNodeInfo = connectionId;
	routeNext.m_nLane = routeCurrent.m_nLane = CGeneral::GetRandomNumber() % lanesOnCurrentRoad;
	CColModel *pColModel = CModelInfo::ms_modelInfoPtrs[pVehicle->GetModelIndex()]->GetColModel();
	float carLength = pColModel->boundingBox.max.y - pColModel->boundingBox.min.y;
	carLength = carLength * 0.5f + 1.0f;
	gpThePaths->m_pathNodes[curNodeId].GetPosition2D(curNodePos);
	gpThePaths->m_pathNodes[nextNodeId].GetPosition2D(nextNodePos);
	float distanceBetweenNodes = (curNodePos - nextNodePos).Magnitude();
	// a car that is longer than the link goes to its middle
	if (distanceBetweenNodes / 2.0f < carLength)
		positionBetweenNodes = 0.5f;
	else
		positionBetweenNodes =
			Min(Max(positionBetweenNodes, carLength / distanceBetweenNodes), 1.0f - carLength / distanceBetweenNodes);
	if (curNodeId >= nextNodeId)
		routeNext.m_nDirection = 1;
	else
		routeNext.m_nDirection = -1;
	if (gpThePaths->m_pathNodes[curNodeId].numLinks == 1) {
		// nowhere to go
		delete pVehicle;
		return;
	}
	int16 nextConnection = routeNext.m_nPathNodeInfo;
	while (nextConnection == routeNext.m_nPathNodeInfo) {
		newLink = CGeneral::GetRandomNumber() % gpThePaths->m_pathNodes[curNodeId].numLinks;
		nextConnection = gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[curNodeId].firstLink + newLink];
	}
	routeCurrent.m_nPathNodeInfo = nextConnection;
	if (gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curNodeId].firstLink + newLink) < curNodeId)
		routeCurrent.m_nDirection = -1;
	else
		routeCurrent.m_nDirection = 1;
	direction = gpThePaths->m_pathNodes[nextNodeId].GetPosition() - gpThePaths->m_pathNodes[curNodeId].GetPosition();
	CVector &dir = direction;
	direction2D = dir;
	float length = Sqrt(direction2D.x * direction2D.x + direction2D.y * direction2D.y);
	if (length == 0.0f)
		direction2D.x = 1.0f;
	else {
		direction2D.x /= length;
		direction2D.y /= length;
	}
	direction.Normalise();
	pVehicle->fx = direction.x;
	pVehicle->fy = direction.y;
	pVehicle->fz = direction.z;
	pVehicle->rx = direction2D.y;
	pVehicle->ry = -direction2D.x;
	pVehicle->rz = 0.0f;
	pVehicle->ux = 0.0f;
	pVehicle->uy = 0.0f;
	pVehicle->uz = 1.0f;
	pVehicle->SetPosition(spawnPosition);
	CAutoPilot *pilot = pVehicle->GetAutoPilot();
	pilot->SetRoute(routeCurrent, routeNext, pVehicle, false);
	GetPointOnCurrentCurve(pVehicle, &spawnPosition, &directionIncludingCurve);
	float distance = 2.0f;
	vectorBetweenNodes =
		gpThePaths->m_pathNodes[curNodeId].GetPosition() - gpThePaths->m_pathNodes[nextNodeId].GetPosition();
	finalPosition = spawnPosition + vectorBetweenNodes * (distance / vectorBetweenNodes.Magnitude());
	finalPosition.z = gpThePaths->m_pathNodes[curNodeId].GetPosition().z * (1.0f - positionBetweenNodes) +
		gpThePaths->m_pathNodes[nextNodeId].GetPosition().z * positionBetweenNodes;
	float groundZ = 1000000000.0f;
	bool groundFound = false;
	CColPoint groundPoint;
	if (bBoatGenerated) {
		float waterLevel;
		if (!CWaterLevel::GetWaterLevel(finalPosition.x, finalPosition.y, finalPosition.z, &waterLevel, true)) {
			delete pVehicle;
			return;
		}
		groundZ = waterLevel;
	} else {
		CEntity *pEntity;
		CVector position = finalPosition;
		finalPosition.z += 1.5f;
		if (CWorld::ProcessVerticalLine(
				finalPosition, 1000.0f, colPoint, pEntity, true, false, false, false, true, false, 0)) {
			groundZ = colPoint.GetPoint().z;
			groundPoint = colPoint;
			groundFound = true;
		}
		if (CWorld::ProcessVerticalLine(
				finalPosition, -1000.0f, colPoint, pEntity, true, false, false, false, true, false, 0)) {
			bool closer = Abs(colPoint.GetPoint().z - finalPosition.z) < Abs(groundZ - finalPosition.z);
			if (closer) {
				groundZ = colPoint.GetPoint().z;
				groundPoint = colPoint;
				groundFound = true;
			}
		}
		finalPosition = position;
	}
	if (groundZ == 1000000000.0f || Abs(groundZ - finalPosition.z) > 7.0f) {
		delete pVehicle;
		return;
	}
	if (CModelInfo::IsBoatModel(pVehicle->GetModelIndex())) {
		finalPosition.z = groundZ;
		pVehicle->bExtendedRange = true;
	} else
		finalPosition.z = groundZ + pVehicle->GetHeightAboveRoad();
	pVehicle->SetPosition(finalPosition);
	if (groundFound)
		pVehicle->AlignToGround(groundPoint);
	pilot->SetRoute(routeCurrent, routeNext, pVehicle, false);
	GetPointOnCurrentCurve(pVehicle, &spawnPosition, &directionIncludingCurve);
	moveSpeed = directionIncludingCurve / 60.0f;
	pVehicle->SetMoveSpeed(moveSpeed);
	speedDifferenceWithTarget = directionIncludingCurve / 60.0f - vecPlayerSpeed;
	distanceToTarget = spawnPosition - vecTargetPos;
	switch (carClass) {
	case COPS:
	case COPS_BIKE:
		if (pVehicle->GetAutoPilot()->m_nCarMission == MISSION_CRUISE)
			pVehicle->SetStatus(STATUS_SIMPLE);
		else
			pVehicle->SetStatus(STATUS_PHYSICS);
		pVehicle->ChangeLawEnforcerState(1);
		break;
	case COPS_BOAT:
		pVehicle->ChangeLawEnforcerState(1);
		pVehicle->SetStatus(STATUS_PHYSICS);
		break;
	default:
		if (bBoatGenerated)
			pVehicle->SetStatus(STATUS_PHYSICS);
		else
			pVehicle->SetStatus(STATUS_SIMPLE);
		break;
	}
	CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)pVehicle->m_rslObject, 0);
	if (pVehicle->GetIsOnScreen()) {
		float distance = (vecTargetPos - pVehicle->GetPosition()).Magnitude2D();
		float limit = TheCamera.GenerationDistMultiplier * ONSCREEN_DESPAWN_RANGE;
		if ((pVehicle->bExtendedRange ? distance > limit * EXTENDED_RANGE_DESPAWN_MULTIPLIER : distance > limit) ||
			distance < TheCamera.GenerationDistMultiplier * 100.0f) {
			delete pVehicle;
			return;
		}
		bool tooClose = (TheCamera.GetPosition() - pVehicle->GetPosition()).Magnitude2D() <
				TheCamera.GenerationDistMultiplier * 82.5f ||
			bTopDownCamera;
		if (tooClose) {
			delete pVehicle;
			return;
		}
		if (pVehicle->GetModelIndex() == MI_MARQUIS) {
			delete pVehicle;
			return;
		}
	} else {
		float distance = (vecTargetPos - pVehicle->GetPosition()).Magnitude2D();
		bool tooFar = (pVehicle->bExtendedRange ? distance > OFFSCREEN_DESPAWN_RANGE * EXTENDED_RANGE_DESPAWN_MULTIPLIER
												: distance > OFFSCREEN_DESPAWN_RANGE) &&
			!bTopDownCamera;
		if (tooFar) {
			delete pVehicle;
			return;
		}
	}
	if (testForCollision) {
		CWorld::FindObjectsKindaColliding(pVehicle->GetPosition(),
			CModelInfo::ms_modelInfoPtrs[pVehicle->GetModelIndex()]->GetColModel()->boundingSphere.radius +
				20.0f REPLAY(/ (1 + gMoreCars)),
			true, &colliding, 2, 0, false, true, false, false, false);
		if (colliding != 0) {
			delete pVehicle;
			return;
		}
	}
	float radius = CModelInfo::ms_modelInfoPtrs[pVehicle->GetModelIndex()]->GetColModel()->boundingSphere.radius;
	CWorld::FindObjectsKindaColliding(
		pVehicle->GetPosition(), radius, true, &colliding, 2, 0, false, true, true, false, false);
	if (colliding != 0) {
		delete pVehicle;
		return;
	}
	if (speedDifferenceWithTarget.x * distanceToTarget.x + speedDifferenceWithTarget.y * distanceToTarget.y < 0.0f) {
		((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))
			->AvoidSameVehicleColour(&pVehicle->m_currentColour1, &pVehicle->m_currentColour2);
		CWorld::Add(pVehicle);
		if (carClass == COPS || carClass == COPS_BIKE || carClass == COPS_BOAT)
			CCarAI::AddPoliceCarOccupants(pVehicle);
		else {
			pVehicle->SetUpDriver();
			int32 passengers = 0;
			int32 maxPassengers = pVehicle->m_nNumMaxPassengers;
			for (int32 i = 0; i < maxPassengers; i++)
				passengers += CGeneral::GetRandomNumberInRange(0.0f, 1.0f) < 0.125f ? 1 : 0;
			int32 id = pVehicle->GetModelIndex();
			if (CModelInfo::IsCarModel(id)) {
				int32 van = CAnimManager::Instance()->GetAnimationBlockIndex("van");
				if (CModelInfo::GetModelInfo(id)->GetAnimFileIndex() == van && passengers >= 1)
					passengers = 1;
			}
			if (pVehicle->m_vehType == VEHICLE_TYPE_QUAD)
				passengers = 0;
			for (int32 i = 0; i < passengers; i++) {
				pVehicle->SetupPassenger(i);
				if (pVehicle->GetPassenger(i)) {
					pVehicle->GetPassenger(i)->bCarPassenger = true;
					CPopulation::ms_nTotalCarPassengerPeds++;
				}
			}
		}
		int32 nMadDrivers;
		switch (pVehicle->GetVehicleAppearance()) {
		case VEHICLE_APPEARANCE_BIKE: nMadDrivers = 20; break;
		case VEHICLE_APPEARANCE_BOAT: nMadDrivers = 40; break;
		default: nMadDrivers = 3; break;
		}
		if ((CGeneral::GetRandomNumber() & 0x7F) < nMadDrivers || bMadDriversCheat) {
			pVehicle->SetStatus(STATUS_PHYSICS);
			pVehicle->GetAutoPilot()->m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			pVehicle->GetAutoPilot()->SetCruiseSpeed(pVehicle->GetAutoPilot()->GetCruiseSpeed() + 10);
		}
		if (carClass == COPS || carClass == COPS_BIKE)
			LastTimeLawEnforcerCreated = CTimer::GetTimeInMilliseconds();
		if (pVehicle->GetModelIndex() == MI_CADDY_VC) {
			pVehicle->SetStatus(STATUS_PHYSICS);
			pVehicle->GetAutoPilot()->m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		}
		if ((carClass == COPS || carClass == COPS_BIKE) && pVehicle->GetModelIndex() == MI_VICECHEE) {
			CRGBA grey(184, 184, 184, 255), darkBlue(28, 41, 72, 255), blue(28, 55, 111, 255), red(138, 58, 66, 255),
				green(36, 47, 43, 255);
			switch (MiamiViceCycle) {
			case 0:
				((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))
					->SetVehicleColour(blue, grey);
				break;
			case 1:
				((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))->SetVehicleColour(red, grey);
				break;
			case 2:
				((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))
					->SetVehicleColour(green, grey);
				break;
			case 3:
				((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))
					->SetVehicleColour(darkBlue, grey);
				break;
			}
		}
	} else {
		delete pVehicle;
		return;
	}
	if (base::RandomReal() >= 0.995f && CModelInfo::IsCarModel(pVehicle->GetModelIndex()) &&
		!pVehicle->bIsLawEnforcer) {
		if (CPopulation::AddDeadPedInFrontOfCar(pVehicle->GetPosition() + pVehicle->GetForward() * 6.0f, pVehicle)) {
			pVehicle->GetAutoPilot()->m_nCruiseSpeed = 0;
			pVehicle->SetMoveSpeed(0.0f, 0.0f, 0.0f);
			for (int32 i = 0; i < pVehicle->m_nNumMaxPassengers; i++) {
				CPed *pPassenger = pVehicle->GetPassenger(i);
				if (pPassenger) {
					pPassenger->SetObjective(OBJECTIVE_LEAVE_CAR, pVehicle);
					pPassenger->SetLastPedState(PED_WANDER_PATH);
					pPassenger->m_vehicleInAccident = pVehicle;
					pPassenger->bDeadPedInFrontOfCar = true;
					if (pPassenger->m_vehicleInAccident)
						pPassenger->m_vehicleInAccident->RegisterReference(
							(CEntity **)&pPassenger->m_vehicleInAccident);
				}
			}
			if (pVehicle->pDriver) {
				pVehicle->pDriver->SetObjective(OBJECTIVE_LEAVE_CAR, pVehicle);
				pVehicle->pDriver->SetLastPedState(PED_WANDER_PATH);
				pVehicle->pDriver->m_vehicleInAccident = pVehicle;
				pVehicle->pDriver->bDeadPedInFrontOfCar = true;
				if (pVehicle->pDriver->m_vehicleInAccident)
					pVehicle->pDriver->m_vehicleInAccident->RegisterReference(
						(CEntity **)&pVehicle->pDriver->m_vehicleInAccident);
			}
		}
	}
}

int32
CCarCtrl::ChooseCarRating(CZoneInfo *pZoneInfo)
{
	int32 rnd = CGeneral::GetRandomNumberInRange(0, pZoneInfo->carThreshold[FIRST_BOAT_RATING - 1]);
	int32 i;
	for (i = 0; i < FIRST_BOAT_RATING - 1; i++) {
		if (rnd < pZoneInfo->carThreshold[i])
			return i;
	}
	return i;
}

int32
CCarCtrl::ChooseBoatRating(CZoneInfo *pZoneInfo)
{
	int32 rnd = CGeneral::GetRandomNumberInRange(
		pZoneInfo->carThreshold[FIRST_BOAT_RATING - 1], pZoneInfo->carThreshold[NUM_CAR_CLASSES - 1]);
	int32 i;
	for (i = FIRST_BOAT_RATING; i < NUM_CAR_CLASSES - 1; i++) {
		if (rnd < pZoneInfo->carThreshold[i])
			return i;
	}
	return i;
}

int32
CCarCtrl::ChooseModel(CZoneInfo *pZone, int32 *pClass)
{
	int32 model;
	int32 i = 10;
	//! GUESS: an empty macro (debug output of another build?): the original has a barrier for the scheduler here
	do {
	} while (0);
	int32 rnd = CGeneral::GetRandomNumberInRange(0, 1000); // once for all attempts
	do {
		if (rnd < pZone->copThreshold) {
			model = ChoosePoliceCarModel();
			if (model == MI_ELECTRAP)
				*pClass = COPS_BIKE;
			else
				*pClass = COPS;
			continue;
		}
		int32 j;
		for (j = 0; j < NUM_GANG_CAR_CLASSES; j++) {
			if (rnd < pZone->gangThreshold[j]) {
				*pClass = j + FIRST_GANG_CAR_RATING;
				model = ChooseGangCarModel(j);
				break;
			}
		}
		if (j != NUM_GANG_CAR_CLASSES)
			continue;
		*pClass = ChooseCarRating(pZone);
		model = ChooseCarModel(*pClass);
	} while (--i > 0 && (model == -1 || !CStreaming::HasModelLoaded(model)));
	if (i == 0)
		return -1;
	CBaseModelInfo *mi = CModelInfo::GetModelInfo(model);
	if (mi == nil || mi->GetColModel() == nil || mi->GetColModel()->boundingSphere.radius > 20.0f)
		//! FAKE: `return -1` as above does not match
		goto noModel;
	return model;
noModel:
	return -1;
}

int32
CCarCtrl::ChooseCarModel(int32 vehclass)
{
	++NumRequestsOfCarRating[vehclass];
	if (NumOfLoadedCarsOfRating[vehclass] == 0)
		return -1;
	int32 rnd = CGeneral::GetRandomNumberInRange(0, CarFreqArrays[vehclass][NumOfLoadedCarsOfRating[vehclass] - 1]);
	int32 index = 0;
	while (rnd > CarFreqArrays[vehclass][index])
		index++;
	return LoadedCarsArray[vehclass][index];
}

int32
CCarCtrl::ChooseCarModelToLoad(int32 rating)
{
	return CarArrays[rating][CGeneral::GetRandomNumberInRange(0, TotalNumOfCarsOfRating[rating])];
}

int32
CCarCtrl::ChooseBoatModel(int32 rating)
{
	++NumRequestsOfCarRating[rating];
	return ChooseCarModel(rating);
}

int32
CCarCtrl::ChoosePoliceCarModel()
{
	if (FindPlayerPed()->m_Wanted.AreMiamiViceRequired() &&
		CTimer::GetTimeInMilliseconds() > LastTimeMiamiViceGenerated + 120000 &&
		CStreaming::HasModelLoaded(MI_VICECHEE)) {
		switch (MiamiViceCycle) {
		case 0:
		case 1:
		case 2:
		case 3:
			if (CStreaming::HasModelLoaded(MI_VICE1) && CStreaming::HasModelLoaded(MI_VICE2))
				return MI_VICECHEE;
			break;
		}
	}
	if (FindPlayerPed()->m_Wanted.AreSwatRequired() && CStreaming::HasModelLoaded(MI_ENFORCER) &&
		CStreaming::HasModelLoaded(MI_SWAT))
		return CGeneral::GetRandomNumberInRange(0, 3) != 2 ? MI_POLICE : MI_ENFORCER;
	if (FindPlayerPed()->m_Wanted.AreFbiRequired() && CStreaming::HasModelLoaded(MI_FBICAR) &&
		CStreaming::HasModelLoaded(MI_FBI))
		return MI_FBICAR;
	if (FindPlayerPed()->m_Wanted.AreArmyRequired() && CStreaming::HasModelLoaded(MI_RHINO) &&
		CStreaming::HasModelLoaded(MI_BARRACKS) && CStreaming::HasModelLoaded(MI_ARMY))
		return CGeneral::GetRandomNumberInRange(0, 2) ? MI_RHINO : MI_BARRACKS;
	if (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_nWantedLevel < 2 &&
		CStreaming::HasModelLoaded(MI_ELECTRAP) && CStreaming::HasModelLoaded(MI_BCOP)) {
		if (CGeneral::GetRandomNumberInRange(0, 3) == 2)
			return MI_ELECTRAP;
	}
	return MI_POLICE;
}

int32
CCarCtrl::ChooseGangCarModel(int32 gang)
{
	if (!CStreaming::HasModelLoaded(CGangs::Gang[gang].m_nPedModel1MI) ||
		!CStreaming::HasModelLoaded(CGangs::Gang[gang].m_nPedModel2MI))
		return -1;
	return CGangs::GetGangVehicleModel(gang);
}

void
CCarCtrl::AddToLoadedVehicleArray(int32 mi, int32 rating, int32 freq)
{
	LoadedCarsArray[rating][NumOfLoadedCarsOfRating[rating]] = mi;
	CarFreqArrays[rating][NumOfLoadedCarsOfRating[rating]] = freq;
	if (NumOfLoadedCarsOfRating[rating])
		CarFreqArrays[rating][NumOfLoadedCarsOfRating[rating]] +=
			CarFreqArrays[rating][NumOfLoadedCarsOfRating[rating] - 1];
	NumOfLoadedCarsOfRating[rating]++;
}

void
CCarCtrl::RemoveFromLoadedVehicleArray(int32 mi, int32 rating)
{
	int32 index = 0;
	while (LoadedCarsArray[rating][index] != -1) {
		if (LoadedCarsArray[rating][index] == mi)
			break;
		index++;
	}
	int32 freq = CarFreqArrays[rating][index];
	if (index > 0)
		freq -= CarFreqArrays[rating][index - 1];
	while (LoadedCarsArray[rating][index + 1] != -1) {
		LoadedCarsArray[rating][index] = LoadedCarsArray[rating][index + 1];
		CarFreqArrays[rating][index] = CarFreqArrays[rating][index + 1] - freq;
		index++;
	}
	--NumOfLoadedCarsOfRating[rating];
}

void
CCarCtrl::RemoveDistantCars()
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 i = pool->GetSize();
	while (i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (pVehicle == nil)
			continue;
		PossiblyRemoveVehicle(pVehicle);
		if (pVehicle->bCreateRoadBlockPeds) {
			CVector playerPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
			if (Sqrt(SQR(pVehicle->px - playerPos.x) + SQR(pVehicle->py - playerPos.y)) <
				DISTANCE_TO_SPAWN_ROADBLOCK_PEDS) {
				CRoadBlocks::GenerateRoadBlockCopsForCar(pVehicle, pVehicle->m_nRoadblockType);
				pVehicle->bCreateRoadBlockPeds = false;
			}
		}
	}
}

void
CCarCtrl::RemoveCarsIfThePoolGetsFull()
{
	if ((CTimer::GetFrameCounter() & 7) != 2)
		return;
	CVehiclePool *pool = CPools::GetVehiclePool();
	if (pool->GetNoOfFreeSpaces() >= 8)
		return;
	int32 i = pool->GetSize();
	float md = 10000000.0f;
	CVehicle *pClosestVehicle = nil;
	//! MAYBE: while (i--) does not match
	if (i--) {
		const CMatrix &matrix = TheCamera.GetMatrix();
		do {
			CVehicle *pVehicle = pool->GetSlot(i);
			if (pVehicle == nil)
				continue;
			if (IsThisVehicleInteresting(pVehicle) || pVehicle->bIsLocked)
				continue;
			if (!pVehicle->CanBeDeleted() || CCranes::IsThisCarBeingTargettedByAnyCrane(pVehicle))
				continue;
			float distance = (matrix.GetPosition() - pVehicle->GetPosition()).Magnitude();
			if (distance < md) {
				md = distance;
				pClosestVehicle = pVehicle;
			}
		} while (i--);
	}
	if (pClosestVehicle) {
		CWorld::Remove(pClosestVehicle);
		delete pClosestVehicle;
	}
}

//! FAKE: at two places in PossiblyRemoveVehicle the branches to the removals take their delay slots from the target, as
//! after the block of its own of such a macro; name ours
#define REMOVE_VEHICLE(vehicle) \
	do { \
		CWorld::Remove(vehicle); \
		delete vehicle; \
	} while (0)

void
CCarCtrl::PossiblyRemoveVehicle(CVehicle *pVehicle)
{
	//! @bug vecPlayerPos is set in the block below only, but used outside of it
	CVector vecPlayerPos, pos;
	PC_ONLY(vecPlayerPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);)
	if (!IsThisVehicleInteresting(pVehicle) && !pVehicle->bIsLocked && pVehicle->CanBeDeleted() &&
		!CCranes::IsThisCarBeingTargettedByAnyCrane(pVehicle)) {
		if (pVehicle->bFadeOut &&
			CVisibilityComponents::GetElementGroupAlpha((RslElementGroup *)pVehicle->m_rslObject) == 0) {
			CWorld::Remove(pVehicle);
			delete pVehicle;
			return;
		}
		vecPlayerPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
		float distanceToPlayer = DISTANCE2D(pVehicle->GetPosition(), vecPlayerPos);
		float threshold;
		if (pVehicle->GetIsOnScreen() || TheCamera.Cams[TheCamera.ActiveCam].LookingLeft ||
			TheCamera.Cams[TheCamera.ActiveCam].LookingRight || TheCamera.Cams[TheCamera.ActiveCam].LookingBehind ||
			TheCamera.GetLookDirection() == 0 || pVehicle->VehicleCreatedBy == PARKED_VEHICLE ||
			pVehicle->GetModelIndex() == MI_AMBULAN || pVehicle->GetModelIndex() == MI_FIRETRUCK ||
			pVehicle->bIsCarParkVehicle || CTimer::GetTimeInMilliseconds() < pVehicle->m_nSetPieceExtendedRangeTime)
			threshold = ONSCREEN_DESPAWN_RANGE * TheCamera.GenerationDistMultiplier;
		else
			threshold = OFFSCREEN_DESPAWN_RANGE;
		if (TheCamera.GetForward().z < -0.9f)
			threshold = 70.0f;
		if (pVehicle->bExtendedRange)
			threshold *= EXTENDED_RANGE_DESPAWN_MULTIPLIER;
		if (distanceToPlayer > threshold) {
			pos = pVehicle->GetPosition();
			if (!CGarages::IsPointWithinHideOutGarage(pos)) {
				if (pVehicle->GetIsOnScreen())
					pVehicle->bFadeOut = true;
				else {
					REMOVE_VEHICLE(pVehicle);
				}
				return;
			}
		}
	}
	if ((pVehicle->GetStatus() == STATUS_SIMPLE ||
			pVehicle->GetStatus() == STATUS_PHYSICS &&
				(pVehicle->GetAutoPilot()->m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS ||
					pVehicle->GetAutoPilot()->m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS)) &&
		CTimer::GetTimeInMilliseconds() - pVehicle->GetAutoPilot()->m_nTimeToStartMission > 5000 &&
		CTimer::GetTimeInMilliseconds() > pVehicle->m_nSetPieceExtendedRangeTime && !pVehicle->GetIsOnScreen()) {
		CVector dist = pVehicle->GetPosition() - vecPlayerPos;
		if (dist.Magnitude2D() > 22.0f && !IsThisVehicleInteresting(pVehicle) && !pVehicle->bIsLocked &&
			pVehicle->CanBeDeleted() && !CTrafficLights::ShouldCarStopForLight(pVehicle, true) &&
			!CTrafficLights::ShouldCarStopForBridge(pVehicle)) {
			pos = pVehicle->GetPosition();
			if (!CGarages::IsPointWithinHideOutGarage(pos)) {
				REMOVE_VEHICLE(pVehicle);
				return;
			}
		}
	}
	if (pVehicle->GetStatus() == STATUS_WRECKED) {
		if (pVehicle->m_nTimeOfDeath != 0) {
			if (CTimer::GetTimeInMilliseconds() > pVehicle->m_nTimeOfDeath + 60000 &&
				CTimer::GetTimeInMilliseconds() > pVehicle->m_nSetPieceExtendedRangeTime &&
				!pVehicle->GetIsOnScreen()) {
				CVector dist = pVehicle->GetPosition() - vecPlayerPos;
				if (dist.MagnitudeSqr() > SQR(6.5f)) {
					pos = pVehicle->GetPosition();
					if (!CGarages::IsPointWithinHideOutGarage(pos)) {
						CWorld::Remove(pVehicle);
						delete pVehicle;
					}
				}
			}
		}
	}
}

int32
CCarCtrl::CountCarsOfType(int32 mi)
{
	int32 total = 0;
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 i = pool->GetSize();
	while (i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (pVehicle == nil)
			continue;
		if (pVehicle->GetModelIndex() == mi)
			total++;
	}
	return total;
}

void
CCarCtrl::UpdateCarOnRails(CVehicle *pVehicle, bool updateTime)
{
	CVector positionIncludingCurve, directionIncludingCurve;
	if (updateTime)
		pVehicle->GetAutoPilot()->UpdateTimeEnteredCurve();
	if (pVehicle->GetAutoPilot()->m_nTempAction == TEMPACT_WAIT) {
		pVehicle->SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
		pVehicle->GetAutoPilot()->ModifySpeed(0.0f);
		if (CTimer::GetTimeInMilliseconds() > pVehicle->GetAutoPilot()->m_nTimeTempAction) {
			pVehicle->GetAutoPilot()->m_nTempAction = TEMPACT_NONE;
			pVehicle->GetAutoPilot()->m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
			pVehicle->GetAutoPilot()->m_nTimeToStartMission = CTimer::GetTimeInMilliseconds();
		}
		return;
	}
	if ((float)(int64)CTimer::GetTimeInMilliseconds() >=
		(float)(pVehicle->GetAutoPilot()->m_nTimeEnteredCurve + pVehicle->GetAutoPilot()->m_nTimeToSpendOnCurrentCurve))
		PickNextNodeAccordingStrategy(pVehicle, 2, 1, false);
	pVehicle->GetAutoPilot()->m_fCurveProgress = pVehicle->GetAutoPilot()->GetCurveProgress();
	SlowCarOnRailsDownForTrafficAndLights(pVehicle);
	if (pVehicle->GetStatus() == STATUS_PHYSICS)
		return;
	GetPointOnCurrentCurve(pVehicle, &positionIncludingCurve, &directionIncludingCurve);
	positionIncludingCurve.z = 15.0f;
	DragCarToPoint(pVehicle, &positionIncludingCurve);
	directionIncludingCurve *= 1.0f / 60.0f;
	pVehicle->SetMoveSpeed(directionIncludingCurve);
}

static inline float
GetCruiseSpeed(CVehicle *pVehicle)
{
	return pVehicle->GetAutoPilot()->m_nCruiseSpeed * pVehicle->GetAutoPilot()->m_fCruiseSpeedMultiplier;
}

float
CCarCtrl::FindMaximumSpeedForThisCarInTraffic(CVehicle *pVehicle)
{
	if (pVehicle->GetAutoPilot()->m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS ||
		pVehicle->GetAutoPilot()->m_nDrivingStyle == DRIVINGSTYLE_PLOUGH_THROUGH)
		return GetCruiseSpeed(pVehicle);
	float left = pVehicle->GetPosition().x - DISTANCE_TO_SCAN_FOR_DANGER;
	float top = pVehicle->GetPosition().y - DISTANCE_TO_SCAN_FOR_DANGER;
	float right = pVehicle->GetPosition().x + DISTANCE_TO_SCAN_FOR_DANGER;
	float bottom = pVehicle->GetPosition().y + DISTANCE_TO_SCAN_FOR_DANGER;
	int32 xstart = Max(CWorld::SectorIndexX(left), 0);
	int32 ystart = Max(CWorld::SectorIndexY(top), 0);
	int32 xend = Min(CWorld::SectorIndexX(right), NUMSECTORS_X - 1);
	int32 yend = Min(CWorld::SectorIndexY(bottom), NUMSECTORS_Y - 1);

	CWorld::AdvanceCurrentScanCode();

	float maxSpeed = GetCruiseSpeed(pVehicle);
	for (int32 y = ystart; y <= yend; y++) {
		for (int32 x = xstart; x <= xend; x++) {
			CSector *s = CWorld::GetSector(x, y);
			SlowCarDownForCarsSectorList(s->m_lists[ENTITYLIST_VEHICLES], pVehicle, left, top, right, bottom, &maxSpeed,
				GetCruiseSpeed(pVehicle));
			SlowCarDownForCarsSectorList(s->m_lists[ENTITYLIST_VEHICLES_OVERLAP], pVehicle, left, top, right, bottom,
				&maxSpeed, GetCruiseSpeed(pVehicle));
			SlowCarDownForCarsSectorList(s->m_lists[ENTITYLIST_TYPE_7], pVehicle, left, top, right, bottom, &maxSpeed,
				pVehicle->GetAutoPilot()->GetCruiseSpeed());
			SlowCarDownForPedsSectorList(
				s->m_lists[ENTITYLIST_PEDS], pVehicle, left, top, right, bottom, &maxSpeed, GetCruiseSpeed(pVehicle));
			SlowCarDownForPedsSectorList(s->m_lists[ENTITYLIST_PEDS_OVERLAP], pVehicle, left, top, right, bottom,
				&maxSpeed, GetCruiseSpeed(pVehicle));
		}
	}
	pVehicle->bWarnedPeds = true;
	if (pVehicle->GetAutoPilot()->m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS ||
		pVehicle->GetAutoPilot()->m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS)
		return maxSpeed;
	return (maxSpeed + GetCruiseSpeed(pVehicle)) / 2.0f;
}

void
CCarCtrl::ScanForPedDanger(CVehicle *pVehicle)
{
	uint8 storedSlowDownFlag = pVehicle->GetAutoPilot()->m_bSlowedDownBecauseOfPeds;
	float left = pVehicle->GetPosition().x - DISTANCE_TO_SCAN_FOR_PED_DANGER;
	float top = pVehicle->GetPosition().y - DISTANCE_TO_SCAN_FOR_PED_DANGER;
	float right = pVehicle->GetPosition().x + DISTANCE_TO_SCAN_FOR_PED_DANGER;
	float bottom = pVehicle->GetPosition().y + DISTANCE_TO_SCAN_FOR_PED_DANGER;
	int32 xstart = Max(CWorld::SectorIndexX(left), 0);
	int32 ystart = Max(CWorld::SectorIndexY(top), 0);
	int32 xend = Min(CWorld::SectorIndexX(right), NUMSECTORS_X - 1);
	int32 yend = Min(CWorld::SectorIndexY(bottom), NUMSECTORS_Y - 1);

	CWorld::AdvanceCurrentScanCode();

	float maxSpeed = pVehicle->GetAutoPilot()->m_nCruiseSpeed;
	for (int32 y = ystart; y <= yend; y++) {
		for (int32 x = xstart; x <= xend; x++) {
			CSector *s = CWorld::GetSector(x, y);
			SlowCarDownForPedsSectorList(s->m_lists[ENTITYLIST_PEDS], pVehicle, left, top, right, bottom, &maxSpeed,
				pVehicle->GetAutoPilot()->m_nCruiseSpeed);
			SlowCarDownForPedsSectorList(s->m_lists[ENTITYLIST_PEDS_OVERLAP], pVehicle, left, top, right, bottom,
				&maxSpeed, pVehicle->GetAutoPilot()->m_nCruiseSpeed);
		}
	}
	pVehicle->bWarnedPeds = true;
	pVehicle->GetAutoPilot()->m_bSlowedDownBecauseOfPeds = storedSlowDownFlag;
}

void
CCarCtrl::SlowCarOnRailsDownForTrafficAndLights(CVehicle *pVehicle)
{
	float maxSpeed;
	if (CTrafficLights::ShouldCarStopForLight(pVehicle, false) || CTrafficLights::ShouldCarStopForBridge(pVehicle)) {
		CCarAI::CarHasReasonToStop(pVehicle);
		maxSpeed = 0.0f;
	} else {
		int32 ref = CPools::GetVehicleRef(pVehicle);
		if (CTimer::GetFrameCounter() % 3 != ref % 3) // every car only in one of three frames
			return;
		maxSpeed = FindMaximumSpeedForThisCarInTraffic(pVehicle);
	}
	float curSpeed = pVehicle->GetAutoPilot()->m_fMaxTrafficSpeed;
	if (maxSpeed < curSpeed) {
		if (curSpeed != 0.0f) {
			if (curSpeed < 0.1f) {
				if (curSpeed != 0.0f)
					pVehicle->GetAutoPilot()->ModifySpeed(0.0f);
			} else
				pVehicle->GetAutoPilot()->ModifySpeed(MaxF(maxSpeed, curSpeed - 0.7f * CTimer::GetTimeStep()));
		}
	} else if (maxSpeed > curSpeed)
		pVehicle->GetAutoPilot()->ModifySpeed(MinF(maxSpeed, curSpeed + 0.05f * CTimer::GetTimeStep()));
}

template<class T> static inline void
Normalise2D(T &v)
{
	float length = Sqrt(v.x * v.x + v.y * v.y);
	if (length != 0.0f) {
		v.x /= length;
		v.y /= length;
	} else
		v.x = 1.0f;
}

void
CCarCtrl::SlowCarDownForPedsSectorList(CPtrList &lst, CVehicle *pVehicle, float x_inf, float y_inf, float x_sup,
	float y_sup, float *pSpeed, float curSpeed)
{
	CVector vecToPed;
	float frontOffset = pVehicle->GetColModel()->boundingBox.max.y;
	for (CPtrNode *pNode = lst.first; pNode;) {
		CPed *pPed = (CPed *)pNode->item;
		pNode = pNode->next;
		float stepSpeed = 0.1f;
		float slowDownDist = 10.0f;
		if (pPed->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		if (!pPed->bUsesCollision)
			continue;
		pPed->m_scanCode = CWorld::GetCurrentScanCode();
		CVector vecPedPos = pPed->GetPosition();
		if (vecPedPos.x > x_inf && vecPedPos.x < x_sup && vecPedPos.y > y_inf && vecPedPos.y < y_sup &&
			Abs(vecPedPos.z - pVehicle->GetPosition().z) < 4.0f) {
			vecToPed = vecPedPos - pVehicle->GetPosition();
			float dotDirection = DotProduct(pVehicle->GetForward(), vecToPed);
			float dotVelocity = DotProduct(pVehicle->GetForward(), pVehicle->GetMoveSpeed());
			// if already run him over, don't care
			if (dotDirection > frontOffset) {
				// if car isn't projected to hit a ped in 4 seconds, don't care
				if (dotDirection - frontOffset < 200.0f * dotVelocity) {
					float sidewaysDistance = Abs(DotProduct(pVehicle->GetRight(), vecToPed));
					float sideLength = pVehicle->GetColModel()->boundingBox.max.x;
					if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE)
						sideLength *= 1.6f;
					if (sidewaysDistance <= sideLength + 0.5f) {
						if (pPed->IsPed()) {
							if (pPed->m_nPedState != PED_STEP_AWAY && pPed->m_nPedState != PED_DIVE_AWAY) {
								if (dotDirection - frontOffset < 50.0f * dotVelocity) {
									// very close, time to evade
									if (pVehicle->GetModelIndex() == MI_RCBANDIT) {
										if (dotDirection - frontOffset < 25.0f * dotVelocity)
											pPed->SetEvasiveStep(pVehicle, 0);
									} else if (dotVelocity > 0.3f) {
										if (sidewaysDistance <= sideLength + 0.1f)
											pPed->SetEvasiveDive(pVehicle, 0);
										else
											pPed->SetEvasiveStep(pVehicle, 0);
									} else if (dotVelocity > stepSpeed && pPed->m_nPedState != PED_FIGHT) {
										if (sidewaysDistance <= sideLength + -0.5f)
											pPed->SetEvasiveDive(pVehicle, 0);
										else
											pPed->SetEvasiveStep(pVehicle, 0);
									}
								} else {
									// relatively safe but annoying
									if (pVehicle->GetStatus() == STATUS_PLAYER &&
										pPed->m_nPedState != PED_FLEE_ENTITY && pPed->CharCreatedBy == RANDOM_CHAR) {
										float angleCarToPed = atan2f(pPed->GetPosition().x - pVehicle->GetPosition().x,
											pVehicle->GetPosition().y - pPed->GetPosition().y);
										angleCarToPed = CGeneral::LimitRadianAngle(angleCarToPed);
										pPed->m_fRotationCur = CGeneral::LimitRadianAngle(pPed->m_fRotationCur);
										float visibilityAngle = Abs(angleCarToPed - pPed->m_fRotationCur);
										if (visibilityAngle > PI)
											visibilityAngle = TWOPI - visibilityAngle;
										if (visibilityAngle < HALFPI || pVehicle->m_nCarHornTimer) {
											// if ped sees the danger or if car horn is on
											pPed->SetFlee(pVehicle, 2000);
											pPed->bUsePedNodeSeek = false;
											pPed->SetMoveState(PEDMOVE_RUN);
										}
									} else {
										CPlayerPed *pPlayerPed = (CPlayerPed *)pPed;
										if (pPlayerPed->IsPlayer() && dotDirection < frontOffset + 3.0f &&
											pPlayerPed->IsPedInControl() && pPlayerPed->m_fMoveSpeed < 1.0f &&
											!pPlayerPed->bIsLooking &&
											CTimer::GetTimeInMilliseconds() > pPlayerPed->m_lookTimer) {
											pPlayerPed->AnnoyPlayerPed(false);
											pPlayerPed->SetLookFlag(pVehicle, true, false);
											pPlayerPed->SetLookTimer(1500);
											if (pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED ||
												pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT ||
												pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_COLT45 ||
												pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_UZI)
												pPlayerPed->bShakeFist = true;
										}
									}
								}
							}
						}
						// ped stuff done, now vehicle stuff
						if (dotDirection - frontOffset < slowDownDist) {
							if (pVehicle->GetAutoPilot()->m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS ||
								pVehicle->GetAutoPilot()->m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS ||
								pVehicle->GetAutoPilot()->m_nDrivingStyle == DRIVINGSTYLE_SLOW_DOWN_FOR_CARS) {
								*pSpeed = Min(*pSpeed, Max(0.0f, dotDirection - frontOffset - 1.0f) / 10.0f * curSpeed);
								pVehicle->GetAutoPilot()->SetSlowedDownBecauseOfPeds(true);
								if (dotDirection - frontOffset < 2.0f) {
									pVehicle->GetAutoPilot()->m_nTempAction = TEMPACT_WAIT;
									pVehicle->GetAutoPilot()->m_nTimeTempAction =
										CTimer::GetTimeInMilliseconds() + 3000;
								}
							}
						}
					}
				}
			}
		}
	}
}

void
CCarCtrl::SlowCarDownForCarsSectorList(CPtrList &lst, CVehicle *pVehicle, float x_inf, float y_inf, float x_sup,
	float y_sup, float *pSpeed, float curSpeed)
{
	for (CPtrNode *pNode = lst.first; pNode;) {
		CVehicle *pTestVehicle = (CVehicle *)pNode->item;
		pNode = pNode->next;
		if (pTestVehicle == pVehicle)
			continue;
		if (pTestVehicle->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		if (!pTestVehicle->bUsesCollision)
			continue;
		pTestVehicle->m_scanCode = CWorld::GetCurrentScanCode();
		CVector boundCenter = pTestVehicle->GetBoundCentre();
		if (boundCenter.x > x_inf && boundCenter.x < x_sup && boundCenter.y > y_inf && boundCenter.y < y_sup) {
			if (Abs(boundCenter.z - pVehicle->GetPosition().z) < 5.0f)
				SlowCarDownForOtherCar(pTestVehicle, pVehicle, pSpeed, curSpeed);
		}
	}
}

void
CCarCtrl::SlowCarDownForOtherCar(CEntity *pOtherEntity, CVehicle *pVehicle, float *pSpeed, float curSpeed)
{
	CVector forwardA, forwardB;
	forwardA.x = pVehicle->GetForward().x;
	forwardA.y = pVehicle->GetForward().y;
	Normalise2D(forwardA);
	if ((pOtherEntity->GetPosition().x - pVehicle->GetPosition().x) * forwardA.x +
			(pOtherEntity->GetPosition().y - pVehicle->GetPosition().y) * forwardA.y <
		0.0f)
		return;
	CVehicle *pOtherVehicle = (CVehicle *)pOtherEntity;
	float otherX = 60.0f * pOtherVehicle->GetMoveSpeed().x;
	float otherY = 60.0f * pOtherVehicle->GetMoveSpeed().y;
	float speedX = forwardA.x * curSpeed;
	float speedY = forwardA.y * curSpeed;
	forwardA.z = 0.0f;
	forwardB = CVector(pOtherEntity->fx, pOtherEntity->fy, 0.0f);
	Normalise2D(forwardB);
	float projectionX = otherX - speedX;
	float projectionY = otherY - speedY;
	float proximityA =
		TestCollisionBetween2MovingRects(pOtherVehicle, pVehicle, projectionX, projectionY, &forwardA, &forwardB, 0);
	float proximityB =
		TestCollisionBetween2MovingRects(pVehicle, pOtherVehicle, -projectionX, -projectionY, &forwardB, &forwardA, 1);
	proximityA = Min(proximityA, proximityB);
	if (proximityA >= 0.0f && proximityA < 1.5f) {
		proximityA = Max(0.0f, (proximityA - 0.2f) / 1.3f);
		pVehicle->GetAutoPilot()->SetSlowedDownBecauseOfCars(true);
		*pSpeed = Min(*pSpeed, proximityA * curSpeed);
	}
	if (proximityA >= 0.0f && proximityA < 0.5f && pOtherEntity->IsVehicle() &&
		CTimer::GetTimeInMilliseconds() - pVehicle->GetAutoPilot()->m_nTimeToStartMission > 15000 &&
		CTimer::GetTimeInMilliseconds() - pOtherVehicle->GetAutoPilot()->m_nTimeToStartMission > 15000) {
		// if cars are standing for 15 seconds, annoy one of them and make it avoid cars
		float dot = pVehicle->GetForward().x * pOtherVehicle->GetForward().x +
			pVehicle->GetForward().y * pOtherVehicle->GetForward().y;
		if (pOtherEntity != FindPlayerVehicle() && dot < -0.5f && pVehicle < pOtherVehicle) {
			*pSpeed = Max(*pSpeed, curSpeed / 5.0f);
			if (pVehicle->GetStatus() == STATUS_SIMPLE) {
				pVehicle->SetStatus(STATUS_PHYSICS);
				SwitchVehicleToRealPhysics(pVehicle);
			}
			pVehicle->GetAutoPilot()->m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			pVehicle->GetAutoPilot()->m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 1000;
		}
	}
}

float
CCarCtrl::TestCollisionBetween2MovingRects(CVehicle *pVehicleA, CVehicle *pVehicleB, float projectionX,
	float projectionY, CVector *pForwardA, CVector *pForwardB, uint8 id)
{
	float distX = pVehicleA->GetPosition().x - pVehicleB->GetPosition().x;
	float distY = pVehicleA->GetPosition().y - pVehicleB->GetPosition().y;
	CVector2D testedOffset;
	float lenB = pVehicleB->GetColModel()->boundingBox.max.y;
	float widthB = pVehicleB->GetColModel()->boundingBox.max.x;
	float backLenB = -pVehicleB->GetColModel()->boundingBox.min.y;
	float lenA = pVehicleA->GetColModel()->boundingBox.max.y;
	float widthA = pVehicleA->GetColModel()->boundingBox.max.x;
	float backLenA = -pVehicleA->GetColModel()->boundingBox.min.y;
	float proximity = 1.0f;
	for (int16 i = 0; i < 4; i++) {
		switch (i) {
		case 0: // front right corner
			testedOffset.x = distX + lenA * pForwardB->x + widthA * pForwardB->y;
			testedOffset.y = distY + lenA * pForwardB->y - widthA * pForwardB->x;
			break;
		case 1: // front left corner
			testedOffset.x = distX + lenA * pForwardB->x - widthA * pForwardB->y;
			testedOffset.y = distY + lenA * pForwardB->y + widthA * pForwardB->x;
			break;
		case 2: // rear right corner
			testedOffset.x = distX - backLenA * pForwardB->x + widthA * pForwardB->y;
			testedOffset.y = distY - backLenA * pForwardB->y - widthA * pForwardB->x;
			break;
		case 3: // rear left corner
			testedOffset.x = distX - backLenA * pForwardB->x - widthA * pForwardB->y;
			testedOffset.y = distY - backLenA * pForwardB->y + widthA * pForwardB->x;
			break;
		}
		// testing width collision
		float baseWidthProximity = 0.0f;
		float fullWidthProximity = 1.0f;
		float distance = testedOffset.x * pForwardA->y - testedOffset.y * pForwardA->x;
		float projection = projectionX * pForwardA->y - projectionY * pForwardA->x;
		if (distance > widthB) {
			if (projection < 0.0f) {
				float proximityWidth = (widthB - distance) / projection;
				if (proximityWidth < 1.0f) {
					baseWidthProximity = proximityWidth;
					proximityWidth = proximityWidth - (widthB + widthB) / projection;
					if (proximityWidth < 1.0f)
						fullWidthProximity = proximityWidth;
				} else
					baseWidthProximity = 1.0f;
			} else
				baseWidthProximity = 1.0f;
		} else if (distance < -widthB) {
			if (projection > 0.0f) {
				float proximityWidth = -(distance + widthB) / projection;
				if (proximityWidth < 1.0f) {
					baseWidthProximity = proximityWidth;
					proximityWidth = proximityWidth + (widthB + widthB) / projection;
					if (proximityWidth < 1.0f)
						fullWidthProximity = proximityWidth;
				} else
					baseWidthProximity = 1.0f;
			} else
				baseWidthProximity = 1.0f;
		} else if (projection > 0.0f)
			fullWidthProximity = (widthB - distance) / projection;
		else if (projection < 0.0f)
			fullWidthProximity = -(widthB + distance) / projection;
		// testing length collision
		float baseLengthProximity = 0.0f;
		float fullLengthProximity = 1.0f;
		distance = testedOffset.x * pForwardA->x + testedOffset.y * pForwardA->y;
		projection = projectionX * pForwardA->x + projectionY * pForwardA->y;
		if (distance > lenB) {
			if (projection < 0.0f) {
				float proximityLength = (lenB - distance) / projection;
				if (proximityLength < 1.0f) {
					baseLengthProximity = proximityLength;
					proximityLength = proximityLength - (lenB + backLenB) / projection;
					if (proximityLength < 1.0f)
						fullLengthProximity = proximityLength;
				} else
					baseLengthProximity = 1.0f;
			} else
				baseLengthProximity = 1.0f;
		} else if (distance < -backLenB) {
			if (projection > 0.0f) {
				float proximityLength = -(distance + backLenB) / projection;
				if (proximityLength < 1.0f) {
					baseLengthProximity = proximityLength;
					proximityLength = proximityLength + (lenB + backLenB) / projection;
					if (proximityLength < 1.0f)
						fullLengthProximity = proximityLength;
				} else
					baseLengthProximity = 1.0f;
			} else
				baseLengthProximity = 1.0f;
		} else if (projection > 0.0f)
			fullLengthProximity = (lenB - distance) / projection;
		else if (projection < 0.0f)
			fullLengthProximity = -(backLenB + distance) / projection;
		float baseProximity = Max(baseWidthProximity, baseLengthProximity);
		if (baseProximity < fullWidthProximity && baseProximity < fullLengthProximity)
			proximity = Min(proximity, baseProximity);
	}
	return proximity;
}

float
CCarCtrl::FindAngleToWeaveThroughTraffic(
	CVehicle *pVehicle, CPhysical *pTarget, float angleToTarget, float angleForward)
{
	float distanceToTest = MinF(2.0f, pVehicle->GetMoveSpeed().Magnitude2D() / 0.4f + 1.0f) * 12.0f;
	float left = pVehicle->GetPosition().x - distanceToTest;
	float top = pVehicle->GetPosition().y - distanceToTest;
	float right = pVehicle->GetPosition().x + distanceToTest;
	float bottom = pVehicle->GetPosition().y + distanceToTest;
	int32 xstart = Max(CWorld::SectorIndexX(left), 0);
	int32 ystart = Max(CWorld::SectorIndexY(top), 0);
	int32 xend = Min(CWorld::SectorIndexX(right), NUMSECTORS_X - 1);
	int32 yend = Min(CWorld::SectorIndexY(bottom), NUMSECTORS_Y - 1);

	float angleToWeaveLeft, angleToWeaveRight;
	angleToWeaveLeft = angleToWeaveRight = angleToTarget;

	if (CWorld::ms_nCurrentScanCode < 65535)
		CWorld::ms_nCurrentScanCode++;
	else {
		CWorld::ClearScanCodes();
		//! GUESS: an empty macro (debug output of another build?): the original has a barrier here
		do {
		} while (0);
		CWorld::ms_nCurrentScanCode = 1;
	}

	float angleDiffFromActualToTarget = angleForward - angleToTarget;
	float angleToWeaveLeftLastIteration = -9999.9f;
	float angleToWeaveRightLastIteration = -9999.9f;
	if (angleToWeaveLeftLastIteration != angleToWeaveLeft || angleToWeaveRightLastIteration != angleToWeaveRight)
		while (true) {
			angleToWeaveLeftLastIteration = angleToWeaveLeft;
			angleToWeaveRightLastIteration = angleToWeaveRight;
			for (int32 y = ystart; y <= yend; y++) {
				for (int32 x = xstart; x <= xend; x++) {
					CSector *s = CWorld::GetSector(x, y);
					WeaveThroughCarsSectorList(s->m_lists[ENTITYLIST_VEHICLES], pVehicle, pTarget, left, top, right,
						bottom, &angleToWeaveLeft, &angleToWeaveRight);
					WeaveThroughCarsSectorList(s->m_lists[ENTITYLIST_VEHICLES_OVERLAP], pVehicle, pTarget, left, top,
						right, bottom, &angleToWeaveLeft, &angleToWeaveRight);
					WeaveThroughPedsSectorList(s->m_lists[ENTITYLIST_PEDS], pVehicle, pTarget, left, top, right, bottom,
						&angleToWeaveLeft, &angleToWeaveRight);
					WeaveThroughPedsSectorList(s->m_lists[ENTITYLIST_PEDS_OVERLAP], pVehicle, pTarget, left, top, right,
						bottom, &angleToWeaveLeft, &angleToWeaveRight);
					WeaveThroughObjectsSectorList(s->m_lists[ENTITYLIST_OBJECTS], pVehicle, left, top, right, bottom,
						&angleToWeaveLeft, &angleToWeaveRight);
					WeaveThroughObjectsSectorList(s->m_lists[ENTITYLIST_OBJECTS_OVERLAP], pVehicle, left, top, right,
						bottom, &angleToWeaveLeft, &angleToWeaveRight);
				}
				//! FAKE: only one of the two is copied before the comparison
			}
			float newRight = angleToWeaveRight;
			if (angleToWeaveLeftLastIteration == angleToWeaveLeft && angleToWeaveRightLastIteration == newRight)
				break;
		}
	angleToTarget =
		CGeneral::LimitRadianAngle(angleToTarget + CGeneral::LimitRadianAngle(angleDiffFromActualToTarget) / 2.0f);
	float angleDiffLeft = angleToWeaveLeft - angleToTarget;
	float angleDiffRight = angleToWeaveRight - angleToTarget;
	float absLeft = Abs(CGeneral::LimitRadianAngle(angleDiffLeft));
	float absRight = Abs(CGeneral::LimitRadianAngle(angleDiffRight));
	if (absLeft > HALFPI && absRight > HALFPI)
		return angleToTarget;
	if (Abs(absLeft - absRight) < 0.08f)
		return angleToWeaveRight;
	return absLeft < absRight ? angleToWeaveLeft : angleToWeaveRight;
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline float
VerticalDistance(const CVector &a, const CVector &b)
{
	return Abs(a.z - b.z);
}

void
CCarCtrl::WeaveThroughCarsSectorList(CPtrList &lst, CVehicle *pVehicle, CPhysical *pTarget, float x_inf, float y_inf,
	float x_sup, float y_sup, float *pAngleToWeaveLeft, float *pAngleToWeaveRight)
{
	for (CPtrNode *pNode = lst.first; pNode;) {
		CVehicle *pTestVehicle = (CVehicle *)pNode->item;
		pNode = pNode->next;
		if (pTestVehicle->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		if (!pTestVehicle->bUsesCollision)
			continue;
		if (pTestVehicle == pTarget)
			continue;
		pTestVehicle->m_scanCode = CWorld::GetCurrentScanCode();
		if (pTestVehicle->GetBoundCentre().x > x_inf && pTestVehicle->GetBoundCentre().x < x_sup &&
			pTestVehicle->GetBoundCentre().y > y_inf && pTestVehicle->GetBoundCentre().y < y_sup &&
			VerticalDistance(pTestVehicle->GetPosition(), pVehicle->GetPosition()) < 4.0f) {
			if (pTestVehicle != pVehicle && (!pVehicle->bPartOfConvoy || !pTestVehicle->bPartOfConvoy))
				WeaveForOtherCar(pTestVehicle, pVehicle, pAngleToWeaveLeft, pAngleToWeaveRight);
		}
	}
}

void
CCarCtrl::WeaveThroughPedsSectorList(CPtrList &lst, CVehicle *pVehicle, CPhysical *pTarget, float x_inf, float y_inf,
	float x_sup, float y_sup, float *pAngleToWeaveLeft, float *pAngleToWeaveRight)
{
	for (CPtrNode *pNode = lst.first; pNode;) {
		CPed *pPed = (CPed *)pNode->item;
		pNode = pNode->next;
		if (pPed->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		if (!pPed->bUsesCollision)
			continue;
		if (pPed == pTarget)
			continue;
		pPed->m_scanCode = CWorld::GetCurrentScanCode();
		if (pPed->GetPosition().x > x_inf && pPed->GetPosition().x < x_sup && pPed->GetPosition().y > y_inf &&
			pPed->GetPosition().y < y_sup && Abs(pPed->GetPosition().z - pVehicle->GetPosition().z) < 4.0f) {
			if (pPed->m_pCurSurface != pVehicle && pPed->m_attachedTo != pVehicle)
				WeaveForPed(pPed, pVehicle, pAngleToWeaveLeft, pAngleToWeaveRight);
		}
	}
}

void
CCarCtrl::WeaveThroughObjectsSectorList(CPtrList &lst, CVehicle *pVehicle, float x_inf, float y_inf, float x_sup,
	float y_sup, float *pAngleToWeaveLeft, float *pAngleToWeaveRight)
{
	for (CPtrNode *pNode = lst.first; pNode;) {
		CObject *pObject = (CObject *)pNode->item;
		pNode = pNode->next;
		if (pObject->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		if (!pObject->bUsesCollision)
			continue;
		pObject->m_scanCode = CWorld::GetCurrentScanCode();
		bool weave = pObject->GetPosition().x > x_inf && pObject->GetPosition().x < x_sup &&
			pObject->GetPosition().y > y_inf && pObject->GetPosition().y < y_sup &&
			Abs(pObject->GetPosition().z - pVehicle->GetPosition().z) < 8.0f && pObject->GetUp().z > 0.9f;
		if (weave)
			WeaveForObject(pObject, pVehicle, pAngleToWeaveLeft, pAngleToWeaveRight);
	}
}

bool
CCarCtrl::PickNextNodeAccordingStrategy(CVehicle *pVehicle, int32 from, int32 to, bool followPath)
{
	CAutoPilotNode node;
	bool result = false;
	pVehicle->GetAutoPilot()->m_nCruiseSpeedMultiplierType =
		gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_aRoute[ROUTE_NEXT].m_nRouteNode].speedLimit;
	if (followPath)
		result = PickNextNodeToFollowPath(pVehicle, from, &node);
	else {
		switch (pVehicle->GetAutoPilot()->GetCarMission()) {
		case MISSION_RAMPLAYER_FARAWAY:
		case MISSION_BLOCKPLAYER_FARAWAY:
			PickNextNodeToChaseCar(pVehicle, from, FindPlayerCoors().x, FindPlayerCoors().y, &node);
			break;
		case MISSION_RAMCAR_FARAWAY:
		case MISSION_BLOCKCAR_FARAWAY:
			if (pVehicle->GetAutoPilot()->m_pTargetCar)
				PickNextNodeToChaseCar(pVehicle, from, pVehicle->GetAutoPilot()->m_pTargetCar->GetPosition().x,
					pVehicle->GetAutoPilot()->m_pTargetCar->GetPosition().y, &node);
			break;
		case MISSION_GOTOCOORDS:
		case MISSION_GOTOCOORDS_ACCURATE: result = PickNextNodeToFollowPath(pVehicle, from, &node); break;
		default: PickNextNodeRandomly(pVehicle, from, &node); break;
		}
	}
	switch (to) {
	case 0: pVehicle->GetAutoPilot()->SetNextNode(node, pVehicle, followPath); break;
	case 3:
		pVehicle->AutoPilot.m_aRoute[ROUTE_AFTERNEXT] = node;
		pVehicle->GetAutoPilot()->CalculateCurve();
		pVehicle->GetAutoPilot()->CalculateCurveTime();
		break;
	case 1:
	case 2:
		pVehicle->GetAutoPilot()->AdvanceRoute();
		pVehicle->AutoPilot.m_aRoute[ROUTE_AFTERNEXT] = node;
		pVehicle->GetAutoPilot()->CalculateCurve();
		pVehicle->GetAutoPilot()->CalculateCurveTime();
		break;
	}
	return result;
}

void
CCarCtrl::PickNextNodeRandomly(CVehicle *pVehicle, int32 from, CAutoPilotNode *pNode)
{
	if (pVehicle->m_nRouteSeed != 0) {
		CGeneral::SetRandomSeed(pVehicle->m_nRouteSeed);
		pVehicle->m_nRouteSeed++;
	}
	bool isOnOneWayRoad;
	int32 prevNode, curNode;
	CAutoPilotNode &previous = pVehicle->GetAutoPilot()->GetRouteNode(from);
	CAutoPilotNode &current = pVehicle->GetAutoPilot()->GetRouteNode(from + 1);
	curNode = current.m_nRouteNode;
	prevNode = previous.m_nRouteNode;
	int32 curLink = current.m_nPathNodeInfo;
	*pNode = current;
	uint8 totalLinks = gpThePaths->m_pathNodes[curNode].numLinks;
	int8 lanes;
	if (PATH_LINK(curLink).pathNodeIndex == curNode) {
		lanes = PATH_LINK(curLink).numLeftLanes;
		isOnOneWayRoad = PATH_LINK(curLink).numRightLanes == 0;
	} else {
		lanes = PATH_LINK(curLink).numRightLanes;
		isOnOneWayRoad = PATH_LINK(curLink).numLeftLanes == 0;
	}
	uint8 allowedDirections = PATH_DIRECTION_NONE;
	if (current.m_nLane == 0) // we are always allowed to turn left from the leftmost lane
		allowedDirections |= PATH_DIRECTION_LEFT;
	if (current.m_nLane == lanes - 1) // and right from the rightmost lane
		allowedDirections |= PATH_DIRECTION_RIGHT;
	if (lanes < 3 ||
		allowedDirections == PATH_DIRECTION_NONE) // straight on small roads or from one of the middle lanes
		allowedDirections |= PATH_DIRECTION_STRAIGHT;
	int16 nextLink;
	int32 linkId;
	uint8 direction = 0;
	int16 attempt = 0;
	bool goingAgainstOneWayRoad = true;
	bool nextNodeIsOneWayRoad = true;
	for (; attempt < ATTEMPTS_TO_FIND_NEXT_NODE; attempt++) {
		if (!(prevNode == pNode->m_nRouteNode || !(direction & allowedDirections) ||
				(gpThePaths->m_pathNodes[pNode->m_nRouteNode].bDeadEnd &&
					!gpThePaths->m_pathNodes[prevNode].bDeadEnd) ||
				(gpThePaths->m_pathNodes[pNode->m_nRouteNode].bDisabled &&
					!gpThePaths->m_pathNodes[prevNode].bDisabled) ||
				(pVehicle->GetAutoPilot()->m_bStayInCurrentLevel &&
					gpThePaths->m_pathNodes[pNode->m_nRouteNode].bBetweenLevels &&
					!gpThePaths->m_pathNodes[prevNode].bBetweenLevels) ||
				goingAgainstOneWayRoad || (isOnOneWayRoad && nextNodeIsOneWayRoad)))
			break;
		nextLink = CGeneral::GetRandomNumber() % totalLinks;
		pNode->m_nRouteNode = gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curNode].firstLink + nextLink);
		direction = FindPathDirection(prevNode, current.m_nRouteNode, pNode->m_nRouteNode);
		linkId = gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[curNode].firstLink + nextLink];
		if (PATH_LINK(linkId).pathNodeIndex == curNode) {
			goingAgainstOneWayRoad = PATH_LINK(linkId).HasNoRightLanes();
			nextNodeIsOneWayRoad = PATH_LINK(linkId).HasNoLeftLanes();
		} else {
			goingAgainstOneWayRoad = PATH_LINK(linkId).HasNoLeftLanes();
			nextNodeIsOneWayRoad = PATH_LINK(linkId).HasNoRightLanes();
		}
	}
	if (attempt >= ATTEMPTS_TO_FIND_NEXT_NODE) {
		// if we failed 15 times, then remove dead end, one way road and current lane limitations
		for (attempt = 0; attempt == 0 ||
			(attempt < ATTEMPTS_TO_FIND_NEXT_NODE &&
				(prevNode == pNode->m_nRouteNode ||
					(gpThePaths->m_pathNodes[pNode->m_nRouteNode].bDisabled &&
						!gpThePaths->m_pathNodes[prevNode].bDisabled) ||
					(pVehicle->GetAutoPilot()->m_bStayInCurrentLevel &&
						gpThePaths->m_pathNodes[pNode->m_nRouteNode].bBetweenLevels &&
						!gpThePaths->m_pathNodes[prevNode].bBetweenLevels) ||
					goingAgainstOneWayRoad));
			attempt++) {
			nextLink = CGeneral::GetRandomNumber() % totalLinks;
			pNode->m_nRouteNode = gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curNode].firstLink + nextLink);
			linkId = gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[curNode].firstLink + nextLink];
			if (PATH_LINK(linkId).pathNodeIndex == curNode)
				goingAgainstOneWayRoad = PATH_LINK(linkId).HasNoRightLanes();
			else
				goingAgainstOneWayRoad = PATH_LINK(linkId).HasNoLeftLanes();
		}
	}
	if (attempt >= ATTEMPTS_TO_FIND_NEXT_NODE) {
		// if we failed again, remove the U-turn limitation and remove randomness
		for (nextLink = 0; nextLink < totalLinks; nextLink++) {
			pNode->m_nRouteNode = gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curNode].firstLink + nextLink);
			linkId = gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[curNode].firstLink + nextLink];
			if (PATH_LINK(linkId).pathNodeIndex == curNode) {
				goingAgainstOneWayRoad = false;
				if (PATH_LINK(linkId).numRightLanes == 0)
					goingAgainstOneWayRoad = true;
			} else {
				goingAgainstOneWayRoad = false;
				if (PATH_LINK(linkId).numLeftLanes == 0)
					goingAgainstOneWayRoad = true;
			}
			if (!goingAgainstOneWayRoad &&
				(!gpThePaths->m_pathNodes[pNode->m_nRouteNode].bDisabled ||
					gpThePaths->m_pathNodes[prevNode].bDisabled) &&
				(!pVehicle->GetAutoPilot()->m_bStayInCurrentLevel ||
					!gpThePaths->m_pathNodes[pNode->m_nRouteNode].bBetweenLevels ||
					gpThePaths->m_pathNodes[prevNode].bBetweenLevels))
				break;
		}
		if (nextLink >= totalLinks) {
			pNode->m_nRouteNode = prevNode;
			nextLink = 0;
		}
	}
	if (prevNode == pNode->m_nRouteNode) {
		// we can no longer shift the vehicle without physics if we have to turn it around
		pVehicle->SetStatus(STATUS_PHYSICS);
		SwitchVehicleToRealPhysics(pVehicle);
	}
	pNode->m_nPathNodeInfo = gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[curNode].firstLink + nextLink];
	if (curNode < pNode->m_nRouteNode) {
		pNode->m_nDirection = -1;
		lanes = gpThePaths->m_carPathLinks[pNode->m_nPathNodeInfo].numRightLanes;
	} else {
		pNode->m_nDirection = 1;
		lanes = gpThePaths->m_carPathLinks[pNode->m_nPathNodeInfo].numLeftLanes;
	}
	if (lanes < 0)
		pNode->m_nLane = current.m_nLane;
	else {
		if ((CGeneral::GetRandomNumber() & 0x600) == 0) {
			// 25% chance the vehicle will try to switch lane
			CVector2D posCur, posNext;
			gpThePaths->m_pathNodes[current.m_nRouteNode].GetPosition2D(posCur);
			gpThePaths->m_pathNodes[pNode->m_nRouteNode].GetPosition2D(posNext);
			CVector2D dist(posNext.x - posCur.x, posNext.y - posCur.y);
			if (dist.MagnitudeSqr() < 14.0f * 14.0f) {
			} else {
				if (CGeneral::GetRandomNumberInRange(0, 2) == 0)
					pNode->m_nLane++;
				else
					pNode->m_nLane--;
			}
		}
		int32 lane = pNode->m_nLane;
		int32 lastLane = lanes - 1;
		lane = lane < lastLane ? lane : lastLane;
		pNode->m_nLane = Max(lane, 0);
	}
	if (pVehicle->GetAutoPilot()->m_bStayInFastLane)
		pNode->m_nLane = 0;
}

uint8
CCarCtrl::FindPathDirection(int32 prevNode, int32 curNode, int32 nextNode)
{
	CVector2D cur, prev, next;
	gpThePaths->m_pathNodes[curNode].GetPosition2D(cur);
	gpThePaths->m_pathNodes[nextNode].GetPosition2D(next);
	gpThePaths->m_pathNodes[prevNode].GetPosition2D(prev);
	float prevToCurX = cur.x - prev.x;
	float prevToCurY = cur.y - prev.y;
	float curToNextX = next.x - cur.x;
	float curToNextY = next.y - cur.y;
	float dist = Sqrt(prevToCurX * prevToCurX + prevToCurY * prevToCurY);
	if (dist == 0.0f)
		return PATH_DIRECTION_NONE;
	prevToCurX /= dist;
	prevToCurY /= dist;
	dist = Sqrt(curToNextX * curToNextX + curToNextY * curToNextY);
	if (dist == 0.0f)
		return PATH_DIRECTION_NONE;
	curToNextX /= dist;
	curToNextY /= dist;
	float sinDirection = prevToCurX * curToNextY - prevToCurY * curToNextX;
	if (sinDirection > 0.77f)
		return PATH_DIRECTION_LEFT;
	if (sinDirection < -0.77f)
		return PATH_DIRECTION_RIGHT;
	return PATH_DIRECTION_STRAIGHT;
}

// gives the lane of the next link and the time that the vehicle needs for the curve

void
CCarCtrl::PickNextNodeToChaseCar(CVehicle *pVehicle, int32 from, float targetX, float targetY, CAutoPilotNode *pNode)
{
	if (pVehicle->m_nRouteSeed != 0) {
		CGeneral::SetRandomSeed(pVehicle->m_nRouteSeed);
		pVehicle->m_nRouteSeed++;
	}
	int32 prevNode, curNode;
	CAutoPilotNode &previous = pVehicle->GetAutoPilot()->GetRouteNode(from);
	CAutoPilotNode &current = pVehicle->GetAutoPilot()->GetRouteNode(from + 1);
	curNode = current.m_nRouteNode;
	prevNode = previous.m_nRouteNode;
	CPathNode *pTargetNode[2];
	int16 numNodes;
	float distanceToTargetNode;
	gpThePaths->DoPathSearch(0, gpThePaths->m_pathNodes[curNode].GetPosition(), curNode,
		CVector(targetX, targetY, 0.0f), pTargetNode, &numNodes, 2, pVehicle, &distanceToTargetNode, 100.0f, -1,
		MayUseDisabledRoads(pVehicle));
	int32 newNextNode;
	int16 nextLink;
	if ((numNodes == 1 || numNodes == 2) && pTargetNode[0] != &gpThePaths->m_pathNodes[curNode]) {
		newNextNode = pTargetNode[0] - gpThePaths->m_pathNodes;
		for (nextLink = 0;
			gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curNode].firstLink + nextLink) != newNextNode; nextLink++)
			;
	} else if (numNodes == 2 && pTargetNode[1] != &gpThePaths->m_pathNodes[curNode]) {
		newNextNode = pTargetNode[1] - gpThePaths->m_pathNodes;
		for (nextLink = 0;
			gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curNode].firstLink + nextLink) != newNextNode; nextLink++)
			;
	} else {
		float angleToTarget =
			CGeneral::GetATanOfXY(targetX - pVehicle->GetPosition().x, targetY - pVehicle->GetPosition().y);
		int32 numLinks = gpThePaths->m_pathNodes[curNode].numLinks;
		nextLink = 0;
		newNextNode = 0;
		float lowestAngleChange = 10.0f;
		for (int16 i = 0; i < numLinks; i++) {
			int32 conNode = gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curNode].firstLink + i);
			if (conNode == prevNode && numLinks > 1)
				continue;
			CVector2D posCur, posCon;
			gpThePaths->m_pathNodes[conNode].GetPosition2D(posCon);
			gpThePaths->m_pathNodes[curNode].GetPosition2D(posCur);
			float angle = CGeneral::GetATanOfXY(posCon.x - posCur.x, posCon.y - posCur.y);
			angle = CGeneral::LimitRadianAngle(angle - angleToTarget);
			angle = Abs(angle);
			if (angle <= lowestAngleChange) {
				nextLink = i;
				lowestAngleChange = angle;
				newNextNode = conNode;
			}
		}
	}
	pNode->m_nRouteNode = newNextNode;
	pNode->m_nPathNodeInfo = gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[curNode].firstLink + nextLink];
	int8 lanesOnNextNode;
	if (curNode < pNode->m_nRouteNode) {
		pNode->m_nDirection = -1;
		lanesOnNextNode = PATH_LINK(pNode->m_nPathNodeInfo).numLeftLanes;
	} else {
		pNode->m_nDirection = 1;
		lanesOnNextNode = PATH_LINK(pNode->m_nPathNodeInfo).numRightLanes;
	}
	if (lanesOnNextNode < 0)
		pNode->m_nLane = current.m_nLane;
	else {
		CVector2D posNext = PATH_LINK(pNode->m_nPathNodeInfo).GetPosition();
		CVector2D posCurrent = PATH_LINK(current.m_nPathNodeInfo).GetPosition();
		CVector2D dist = posNext - posCurrent;
		if (dist.MagnitudeSqr() > 7.0f * 7.0f) {
			// 25% chance the vehicle will try to switch lane, but not when it follows a car from far away
			if (pVehicle->GetAutoPilot()->m_nCarMission != MISSION_RAMPLAYER_FARAWAY &&
				pVehicle->GetAutoPilot()->m_nCarMission != MISSION_BLOCKPLAYER_FARAWAY &&
				pVehicle->GetAutoPilot()->m_nCarMission != MISSION_RAMCAR_FARAWAY &&
				pVehicle->GetAutoPilot()->m_nCarMission != MISSION_BLOCKCAR_FARAWAY &&
				(CGeneral::GetRandomNumber() & 0x600) == 0) {
				if (CGeneral::GetRandomNumberInRange(0, 2) == 0)
					pNode->m_nLane++;
				else
					pNode->m_nLane--;
			}
		}
		int32 lane = pNode->m_nLane;
		int32 lastLane = lanesOnNextNode - 1;
		lane = lane < lastLane ? lane : lastLane;
		pNode->m_nLane = Max(lane, 0);
	}
	if (pVehicle->GetAutoPilot()->m_bStayInFastLane)
		pNode->m_nLane = 0;
}

// The neighbour of pNode that lies most nearly in the given direction, nil if all lie behind; name ours
CPathNode *
FindNodeInDirection(CPathNode *pNode, CVector direction, CPathNode *pExcludedNode)
{
	CPathNode *pBestNode = nil;
	float bestDot = -1.0f;
	direction.z = 0.0f;
	direction.Normalise();
	for (int32 i = 0; i < pNode->numLinks; i++) {
		CPathNode *pCandidate = &gpThePaths->m_pathNodes[gpThePaths->ConnectedNode(pNode->firstLink + i)];
		if (pCandidate == pExcludedNode)
			continue;
		CVector dirToCandidate = pCandidate->GetPosition() - pNode->GetPosition();
		dirToCandidate.z = 0.0f;
		dirToCandidate.Normalise();
		float dot = DotProduct(dirToCandidate, direction);
		if (dot > bestDot) {
			bestDot = dot;
			pBestNode = pCandidate;
		}
	}
	return pBestNode;
}

bool
CCarCtrl::PickNextNodeToFollowPath(CVehicle *pVehicle, int32 from, CAutoPilotNode *pNode)
{
	if (pVehicle->m_nRouteSeed != 0) {
		CGeneral::SetRandomSeed(pVehicle->m_nRouteSeed);
		pVehicle->m_nRouteSeed++;
	}
	CAutoPilotNode &previous = pVehicle->GetAutoPilot()->GetRouteNode(from);
	CAutoPilotNode &current = pVehicle->GetAutoPilot()->GetRouteNode(from + 1);
	int32 curNode = current.m_nRouteNode;
	if (pVehicle->GetAutoPilot()->GetPathFindNodesCount() == 0) {
		int16 numNodes = 0;
		gpThePaths->DoPathSearch(0, pVehicle->GetPosition(), curNode, pVehicle->GetAutoPilot()->GetDestinationCoors(),
			pVehicle->GetAutoPilot()->m_aPathFindNodesInfo, &numNodes, NUM_PATH_NODES_IN_AUTOPILOT, pVehicle, 0, 100.0f,
			-1, MayUseDisabledRoads(pVehicle));
		if (numNodes >= 0 &&
			pVehicle->GetAutoPilot()->m_aPathFindNodesInfo[0] - gpThePaths->m_pathNodes == previous.m_nRouteNode)
			numNodes = 0; // do not turn around
		int32 num = numNodes;
		pVehicle->GetAutoPilot()->m_nPathFindNodesCount = num;
		if (num <= 0) {
			CVector direction = gpThePaths->m_pathNodes[current.m_nRouteNode].GetPosition() -
				gpThePaths->m_pathNodes[previous.m_nRouteNode].GetPosition();
			CPathNode *pNextNode = FindNodeInDirection(&gpThePaths->m_pathNodes[current.m_nRouteNode], direction,
				&gpThePaths->m_pathNodes[previous.m_nRouteNode]);
			if (pNextNode == nil) {
				*pNode = current;
				pVehicle->GetAutoPilot()->m_nPathFindNodesCount = 0;
				return true;
			}
			pVehicle->GetAutoPilot()->m_aPathFindNodesInfo[0] = pNextNode;
			pVehicle->GetAutoPilot()->m_nPathFindNodesCount = 1;
		}
	}
	pNode->m_nRouteNode = pVehicle->GetAutoPilot()->m_aPathFindNodesInfo[0] - gpThePaths->m_pathNodes;
	while (current.m_nRouteNode == pNode->m_nRouteNode && pVehicle->GetAutoPilot()->GetPathFindNodesCount() > 0) {
		pVehicle->GetAutoPilot()->RemoveOnePathNode();
		pNode->m_nRouteNode = pVehicle->GetAutoPilot()->m_aPathFindNodesInfo[0] - gpThePaths->m_pathNodes;
	}
	if (pVehicle->GetAutoPilot()->GetPathFindNodesCount() == 0 || current.m_nRouteNode == pNode->m_nRouteNode) {
		pVehicle->GetAutoPilot()->m_nPathFindNodesCount = 0;
		return true;
	}
	pVehicle->GetAutoPilot()->RemoveOnePathNode();
	int16 nextLink;
	for (nextLink = 0; gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[current.m_nRouteNode].firstLink + nextLink) !=
			pNode->m_nRouteNode &&
		nextLink < 25;
		nextLink++)
		;
	if (nextLink == 25) {
		pVehicle->GetAutoPilot()->m_nPathFindNodesCount = 0;
		return true;
	}
	pNode->m_nPathNodeInfo =
		gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[current.m_nRouteNode].firstLink + nextLink];
	int8 lanesOnNextNode;
	if (curNode < pNode->m_nRouteNode) {
		pNode->m_nDirection = -1;
		lanesOnNextNode = PATH_LINK(pNode->m_nPathNodeInfo).numLeftLanes;
	} else {
		pNode->m_nDirection = 1;
		lanesOnNextNode = PATH_LINK(pNode->m_nPathNodeInfo).numRightLanes;
	}
	if (lanesOnNextNode < 0)
		pNode->m_nLane = current.m_nLane;
	else {
		CVector2D posNext = PATH_LINK(pNode->m_nPathNodeInfo).GetPosition();
		CVector2D posCurrent = PATH_LINK(current.m_nPathNodeInfo).GetPosition();
		CVector2D dist = posNext - posCurrent;
		if (dist.MagnitudeSqr() > 7.0f * 7.0f && (CGeneral::GetRandomNumber() & 0x600) == 0) {
			if (CGeneral::GetRandomNumberInRange(0, 2) == 0)
				pNode->m_nLane++;
			else
				pNode->m_nLane--;
		}
		int32 lane = pNode->m_nLane;
		int32 lastLane = lanesOnNextNode - 1;
		lane = lane < lastLane ? lane : lastLane;
		pNode->m_nLane = Max(lane, 0);
	}
	if (pVehicle->GetAutoPilot()->m_bStayInFastLane)
		pNode->m_nLane = 0;
	return false;
}

void
CCarCtrl::Init()
{
	CarDensityMultiplier = 1.0f;
	NumLawEnforcerCars = NumRandomCars = 0;
	NumMissionCars = 0;
	NumParkedCars = 0;
	NumPermanentVehicles = 0;
	NumAmbulancesOnDuty = 0;
	NumFiretrucksOnDuty = 0;
	LastTimeAmbulanceCreated = 0;
	LastTimeFireTruckCreated = 0;
	bCarsGeneratedAroundCamera = false;
	CountDownToCarsAtStart = 2;
	int32 i, j;
	for (i = 0; i < MAX_CARS_TO_KEEP; i++)
		apCarsToKeep[i] = 0;
	for (i = 0; i < NUM_CLASSES; i++) {
		for (j = 0; j < MAX_CAR_MODELS_IN_ARRAY; j++)
			LoadedCarsArray[i][j] = -1;
		NumRequestsOfCarRating[i] = 0;
	}
}

void
CCarCtrl::ReInit()
{
	CarDensityMultiplier = 1.0f;
	NumLawEnforcerCars = NumRandomCars = 0;
	NumMissionCars = 0;
	NumParkedCars = 0;
	NumPermanentVehicles = 0;
	NumAmbulancesOnDuty = 0;
	NumFiretrucksOnDuty = 0;
	CountDownToCarsAtStart = 2;
	for (int32 i = 0; i < MAX_CARS_TO_KEEP; i++)
		apCarsToKeep[i] = 0;
	for (int32 i = 0; i < NUM_CLASSES; i++)
		NumRequestsOfCarRating[i] = 0;
}

void
CCarCtrl::DragCarToPoint(CVehicle *pVehicle, CVector *pPoint)
{
	CVector posTarget, midPos, forward, pos;
	CColPoint point;
	CVector testPoint, up;
	CEntity *pRoadObject;
	forward = pVehicle->GetForward();
	float behindX = pVehicle->GetPosition().x - 1.5f * forward.x;
	float behindY = pVehicle->GetPosition().y - 1.5f * forward.y;
	posTarget.x = pPoint->x;
	posTarget.y = pPoint->y;
	float dx = posTarget.x - behindX;
	float dy = posTarget.y - behindY;
	float scale = RecipSqrt(3.0f, dx * dx + dy * dy);
	midPos.x = posTarget.x + (behindX - posTarget.x) * scale;
	midPos.y = posTarget.y + (behindY - posTarget.y) * scale;
	posTarget.z = pVehicle->GetPosition().z - 3.0f;
	testPoint = posTarget;
	//! MAYBE: what follows a hit is written out in both branches, needed for the match
	testPoint.z = pVehicle->GetPosition().z + 3.0f;
	if (!CCollision::IsStoredPolyStillValidVerticalLine(testPoint, posTarget.z, point, &pVehicle->m_aCollPolys[0])) {
		posTarget.z = pVehicle->GetPosition().z - 2.0f;
		testPoint.z = pVehicle->GetPosition().z + 1.5f;
		if (CWorld::ProcessVerticalLine(testPoint, posTarget.z, point, pRoadObject, true, false, false, false, false,
				false, &pVehicle->m_aCollPolys[0])) {
			pVehicle->m_pCurGroundEntity = pRoadObject;
			posTarget.z = point.GetPoint().z;
			if (ThisRoadObjectCouldMove(pRoadObject->GetModelIndex()))
				pVehicle->m_aCollPolys[0].valid = false;
		} else {
			testPoint.z = pVehicle->GetPosition().z + 3.0f;
			posTarget.z = pVehicle->GetPosition().z - 3.0f;
			if (CWorld::ProcessVerticalLine(testPoint, posTarget.z, point, pRoadObject, true, false, false, false,
					false, false, &pVehicle->m_aCollPolys[0])) {
				pVehicle->m_pCurGroundEntity = pRoadObject;
				posTarget.z = point.GetPoint().z;
				if (ThisRoadObjectCouldMove(pRoadObject->GetModelIndex()))
					pVehicle->m_aCollPolys[0].valid = false;
			} else
				posTarget.z = pVehicle->m_fMapObjectHeightAhead;
		}
	} else
		posTarget.z = point.GetPoint().z;
	pVehicle->m_fMapObjectHeightAhead = posTarget.z;
	midPos.z = pVehicle->GetPosition().z - 3.0f;
	testPoint = midPos;
	testPoint.z = pVehicle->GetPosition().z + 3.0f;
	if (!CCollision::IsStoredPolyStillValidVerticalLine(testPoint, midPos.z, point, &pVehicle->m_aCollPolys[1])) {
		midPos.z = pVehicle->GetPosition().z - 2.0f;
		testPoint.z = pVehicle->GetPosition().z + 1.5f;
		if (CWorld::ProcessVerticalLine(testPoint, midPos.z, point, pRoadObject, true, false, false, false, false,
				false, &pVehicle->m_aCollPolys[1])) {
			midPos.z = point.GetPoint().z;
			pVehicle->m_pCurGroundEntity = pRoadObject;
			if (ThisRoadObjectCouldMove(pRoadObject->GetModelIndex()))
				pVehicle->m_aCollPolys[1].valid = false;
		} else {
			midPos.z = pVehicle->GetPosition().z - 3.0f;
			testPoint.z = pVehicle->GetPosition().z + 3.0f;
			if (CWorld::ProcessVerticalLine(testPoint, midPos.z, point, pRoadObject, true, false, false, false, false,
					false, &pVehicle->m_aCollPolys[1])) {
				midPos.z = point.GetPoint().z;
				pVehicle->m_pCurGroundEntity = pRoadObject;
				if (ThisRoadObjectCouldMove(pRoadObject->GetModelIndex()))
					pVehicle->m_aCollPolys[1].valid = false;
			} else
				midPos.z = pVehicle->m_fMapObjectHeightBehind;
		}
	} else
		midPos.z = point.GetPoint().z;
	pVehicle->m_fMapObjectHeightBehind = midPos.z;
	float angleZ = Atan((posTarget.z - midPos.z) / 3.0f);
	float cosZ = Cos(angleZ);
	float sinZ = Sin(angleZ);
	pVehicle->rx = (posTarget.y - midPos.y) / 3.0f;
	pVehicle->ry = -(posTarget.x - midPos.x) / 3.0f;
	pVehicle->rz = 0.0f;
	pVehicle->fx = -cosZ * pVehicle->ry;
	pVehicle->fy = cosZ * pVehicle->rx;
	pVehicle->fz = sinZ;
	up = CrossProduct(pVehicle->GetRight(), pVehicle->GetForward());
	pVehicle->ux = up.x;
	pVehicle->uy = up.y;
	pVehicle->uz = up.z;
	pos = (posTarget + midPos) / 2.0f;
	pos.z += pVehicle->GetHeightAboveRoad();
	pVehicle->SetPosition(pos);
}

float
CCarCtrl::FindSpeedMultiplier(float angleChange, float minAngle, float maxAngle, float coef)
{
	angleChange = CGeneral::LimitRadianAngle(angleChange);
	float n = Max(0.0f, Abs(angleChange) - minAngle);
	float d = maxAngle - minAngle;
	float mult = 1.0f - n / d * (1.0f - coef);
	if (n > d)
		mult = coef;
	return mult;
}

void
CCarCtrl::SteerAICarWithPhysics(CVehicle *pVehicle)
{
	float swerve = 0.0f;
	float accel = 0.0f;
	float brake = 0.0f;
	bool handbrake;
	switch (pVehicle->AutoPilot.GetTempAction()) {
	case TEMPACT_WAIT:
		handbrake = false;
		accel = 0.0f;
		swerve = 0.0f;
		brake = 0.2f;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.GetTimeTempAction()) {
			pVehicle->AutoPilot.SetTempAction(TEMPACT_NONE);
			pVehicle->AutoPilot.SetAntiReverseTimer(CTimer::GetTimeInMilliseconds());
			pVehicle->AutoPilot.SetTimeToStartMission(CTimer::GetTimeInMilliseconds());
		}
		break;
	case TEMPACT_REVERSE:
		SteerAICarWithPhysics_OnlyMission(pVehicle, &swerve, &accel, &brake, &handbrake);
		handbrake = false;
		swerve = -swerve;
		if (DotProduct(pVehicle->GetMoveSpeed(), pVehicle->GetForward()) > 0.04f) {
			accel = 0.0f;
			brake = 0.5f;
		} else {
			accel = -0.5f;
			brake = 0.0f;
		}
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.GetTimeTempAction()) {
			pVehicle->AutoPilot.SetTempAction(TEMPACT_NONE);
			if (pVehicle->VehicleCreatedBy == MISSION_VEHICLE &&
				pVehicle->AutoPilot.GetDrivingStyle() == DRIVINGSTYLE_STOP_FOR_CARS)
				pVehicle->AutoPilot.SetDrivingStyle(DRIVINGSTYLE_AVOID_CARS);
		}
		break;
	case TEMPACT_HANDBRAKETURNLEFT:
		handbrake = true;
		swerve = 1.0f;
		accel = 0.0f;
		brake = 0.0f;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.GetTimeTempAction())
			pVehicle->AutoPilot.SetTempAction(TEMPACT_NONE);
		break;
	case TEMPACT_HANDBRAKETURNRIGHT:
		handbrake = true;
		swerve = -1.0f;
		accel = 0.0f;
		brake = 0.0f;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.GetTimeTempAction())
			pVehicle->AutoPilot.SetTempAction(TEMPACT_NONE);
		break;
	case TEMPACT_HANDBRAKESTRAIGHT:
		handbrake = true;
		swerve = 0.0f;
		accel = 0.0f;
		brake = 0.0f;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.GetTimeTempAction())
			pVehicle->AutoPilot.SetTempAction(TEMPACT_NONE);
		break;
	case TEMPACT_TURNLEFT:
		handbrake = false;
		swerve = 1.0f;
		accel = 1.0f;
		brake = 0.0f;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.GetTimeTempAction())
			pVehicle->AutoPilot.SetTempAction(TEMPACT_NONE);
		break;
	case TEMPACT_TURNRIGHT:
		handbrake = false;
		swerve = -1.0f;
		accel = 1.0f;
		brake = 0.0f;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.GetTimeTempAction())
			pVehicle->AutoPilot.SetTempAction(TEMPACT_NONE);
		break;
	case TEMPACT_GOFORWARD:
		handbrake = false;
		swerve = 0.0f;
		accel = 0.5f;
		brake = 0.0f;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.GetTimeTempAction())
			pVehicle->AutoPilot.SetTempAction(TEMPACT_NONE);
		break;
	case TEMPACT_SWERVELEFT:
	case TEMPACT_SWERVERIGHT:
		handbrake = false;
		swerve = -0.15f;
		if (pVehicle->AutoPilot.GetTempAction() == TEMPACT_SWERVERIGHT)
			swerve = 0.15f;
		accel = 0.0f;
		brake = 0.001f;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.GetTimeTempAction() - 1000)
			swerve = -swerve;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.GetTimeTempAction())
			pVehicle->AutoPilot.SetTempAction(TEMPACT_NONE);
		break;
	default: SteerAICarWithPhysics_OnlyMission(pVehicle, &swerve, &accel, &brake, &handbrake); break;
	}
	pVehicle->m_fSteerAngle = swerve;
	pVehicle->SetHandbrake(handbrake);
	pVehicle->m_fGasPedal = accel;
	pVehicle->m_fBrakePedal = brake;
}

void
CCarCtrl::SteerAICarWithPhysics_OnlyMission(
	CVehicle *pVehicle, float *pSwerve, float *pAccel, float *pBrake, bool *pHandbrake)
{
	switch (pVehicle->GetAutoPilot()->m_nCarMission) {
	case MISSION_RAMPLAYER_CLOSE: {
		CVector targetPos = FindPlayerCoors();
		if (FindPlayerVehicle()) {
			if (pVehicle->m_randomSeed & 1 &&
				DotProduct(FindPlayerVehicle()->GetForward(), pVehicle->GetForward()) > 0.5f) {
				float targetWidth = FindPlayerVehicle()->GetColModel()->boundingBox.max.x;
				float ownWidth = pVehicle->GetColModel()->boundingBox.max.x;
				if (pVehicle->m_randomSeed & 2) {
					targetPos.x += FindPlayerVehicle()->GetRight().x * (targetWidth + ownWidth - 0.2f);
					targetPos.y += FindPlayerVehicle()->GetRight().y * (targetWidth + ownWidth - 0.2f);
				} else {
					targetPos.x -= FindPlayerVehicle()->GetRight().x * (targetWidth + ownWidth - 0.2f);
					targetPos.y -= FindPlayerVehicle()->GetRight().y * (targetWidth + ownWidth - 0.2f);
				}
				CVector speedDiff = FindPlayerVehicle()->GetMoveSpeed() - pVehicle->GetMoveSpeed();
				float dx = pVehicle->GetPosition().x - targetPos.x;
				float dy = pVehicle->GetPosition().y - targetPos.y;
				if (Sqrt(dx * dx + dy * dy) < 12.0f * speedDiff.Magnitude() + 2.0f &&
					pVehicle->GetAutoPilot()->m_nTempAction == TEMPACT_NONE) {
					if (pVehicle->m_randomSeed & 2)
						pVehicle->GetAutoPilot()->m_nTempAction = TEMPACT_TURNLEFT;
					else
						pVehicle->GetAutoPilot()->m_nTempAction = TEMPACT_TURNRIGHT;
					pVehicle->GetAutoPilot()->m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 250;
				}
			} else {
				//! @bug the random part is lost and -128 has become unsigned
				targetPos.x += FindPlayerVehicle()->GetRight().x * 0.00625f * (uint32)-128;
				targetPos.y += FindPlayerVehicle()->GetRight().y * 0.00625f * (uint32)-128;
			}
		}
		SteerAICarWithPhysicsHeadingForTarget(
			pVehicle, FindPlayerVehicle(), targetPos.x, targetPos.y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	}
	case MISSION_RAMCAR_CLOSE:
		if (pVehicle->GetAutoPilot()->m_pTargetCar)
			SteerAICarWithPhysicsHeadingForTarget(pVehicle, pVehicle->GetAutoPilot()->m_pTargetCar,
				pVehicle->GetAutoPilot()->m_pTargetCar->GetPosition().x,
				pVehicle->GetAutoPilot()->m_pTargetCar->GetPosition().y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_BLOCKPLAYER_CLOSE:
		SteerAICarWithPhysicsTryingToBlockTarget(pVehicle, FindPlayerCoors().x, FindPlayerCoors().y,
			FindPlayerSpeed().x, FindPlayerSpeed().y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_BLOCKCAR_CLOSE:
		if (pVehicle->GetAutoPilot()->m_pTargetCar)
			SteerAICarWithPhysicsTryingToBlockTarget(pVehicle, pVehicle->GetAutoPilot()->m_pTargetCar->GetPosition().x,
				pVehicle->GetAutoPilot()->m_pTargetCar->GetPosition().y,
				pVehicle->GetAutoPilot()->m_pTargetCar->GetMoveSpeed().x,
				pVehicle->GetAutoPilot()->m_pTargetCar->GetMoveSpeed().y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_BLOCKPLAYER_HANDBRAKESTOP:
		SteerAICarWithPhysicsTryingToBlockTarget_Stop(pVehicle, FindPlayerCoors().x, FindPlayerCoors().y,
			FindPlayerSpeed().x, FindPlayerSpeed().y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_BLOCKCAR_HANDBRAKESTOP:
		if (pVehicle->GetAutoPilot()->m_pTargetCar)
			SteerAICarWithPhysicsTryingToBlockTarget_Stop(pVehicle,
				pVehicle->GetAutoPilot()->m_pTargetCar->GetPosition().x,
				pVehicle->GetAutoPilot()->m_pTargetCar->GetPosition().y,
				pVehicle->GetAutoPilot()->m_pTargetCar->GetMoveSpeed().x,
				pVehicle->GetAutoPilot()->m_pTargetCar->GetMoveSpeed().y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_GOTOCOORDS_STRAIGHT:
	case MISSION_GOTO_COORDS_STRAIGHT_ACCURATE:
		SteerAICarWithPhysicsHeadingForTarget(pVehicle, 0, pVehicle->AutoPilot.m_vecDestinationCoors.x,
			pVehicle->AutoPilot.m_vecDestinationCoors.y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_NONE:
		*pSwerve = 0.0f;
		*pAccel = 0.0f;
		*pHandbrake = true;
		*pBrake = 0.5f;
		return;
	case MISSION_EMERGENCYVEHICLE_STOP:
	case MISSION_STOP_FOREVER:
		*pSwerve = 0.0f;
		*pAccel = 0.0f;
		*pHandbrake = true;
		*pBrake = 0.5f;
		return;
	case MISSION_CRUISE:
		if (CTrafficLights::ShouldCarStopForBridge(pVehicle)) {
			*pAccel = 0.0f;
			*pHandbrake = true;
			*pBrake = 1.0f;
			return;
		}
		if (pVehicle->GetAutoPilot()->m_bIgnorePathfinding) {
			*pSwerve = 0.0f;
			*pAccel = 1.0f;
			*pHandbrake = false;
			*pBrake = 0.0f;
		} else
			SteerAICarWithPhysicsFollowPath(pVehicle, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_RAMPLAYER_FARAWAY:
	case MISSION_BLOCKPLAYER_FARAWAY:
	case MISSION_GOTOCOORDS:
	case MISSION_GOTOCOORDS_ACCURATE:
	case MISSION_RAMCAR_FARAWAY:
	case MISSION_BLOCKCAR_FARAWAY:
		if (pVehicle->GetAutoPilot()->m_bIgnorePathfinding) {
			*pSwerve = 0.0f;
			*pAccel = 1.0f;
			*pHandbrake = false;
			*pBrake = 0.0f;
		} else
			SteerAICarWithPhysicsFollowPath(pVehicle, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_HELI_FLYTOCOORS: SteerAIHeliTowardsTargetCoors((CAutomobile *)pVehicle); return;
	case MISSION_PLANE_FLYTOCOORS: SteerAIPlaneTowardsTargetCoors((CAutomobile *)pVehicle); return;
	case MISSION_GOTOCOORDS_ASTHECROWSWIMS:
		SteerAIBoatWithPhysicsHeadingForTarget(pVehicle, pVehicle->AutoPilot.m_vecDestinationCoors.x,
			pVehicle->AutoPilot.m_vecDestinationCoors.y, pSwerve, pAccel, pBrake);
		*pHandbrake = false;
		return;
	case MISSION_ATTACKPLAYER:
		SteerAIBoatWithPhysicsAttackingPlayer(pVehicle, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_1:
		SteerAICarWithPhysicsHeadingForTarget(pVehicle, 0, pVehicle->AutoPilot.m_vecDestinationCoors.x,
			pVehicle->AutoPilot.m_vecDestinationCoors.y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_2:
		SteerAICarWithPhysicsHeadingForTarget(
			pVehicle, 0, FindPlayerCoors().x, FindPlayerCoors().y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_BLOCKPLAYER_FORWARDANDBACK:
		SteerAICarBlockingPlayerForwardAndBack(pVehicle, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_HELI_ATTACKTARGETCAR: SteerAIHeliAttackingTargetCar((CAutomobile *)pVehicle); return;
	case MISSION_HELI_FLEEPLAYER: SteerAIHeliFleeingPlayer((CAutomobile *)pVehicle); return;
	case MISSION_PLANE_FLYPAST: return;
	}
}

float
CCarCtrl::FindMaxSteerAngle(CVehicle *pVehicle)
{
	float maxAngle = 0.7f;
	if (pVehicle->GetModelIndex() != MI_ENFORCER)
		maxAngle = 0.5f;
	return maxAngle;
}

void
CCarCtrl::SteerAICarWithPhysicsFollowPath(
	CVehicle *pVehicle, float *pSwerve, float *pAccel, float *pBrake, bool *pHandbrake)
{
	float forwardX = pVehicle->GetForward().x;
	float forwardY = pVehicle->GetForward().y;
	float length = Sqrt(forwardX * forwardX + forwardY * forwardY);
	if (length != 0.0f) {
		forwardX /= length;
		forwardY /= length;
	} else
		forwardX = 1.0f;
	CAutoPilotNode current = pVehicle->GetAutoPilot()->m_aRoute[ROUTE_CURRENT];
	CAutoPilotNode next = pVehicle->GetAutoPilot()->m_aRoute[ROUTE_NEXT];
	int8 currentDirX, currentDirY, nextDirX, nextDirY;
	PATH_LINK(current.m_nPathNodeInfo).GetDirection(&currentDirX, &currentDirY);
	float currentDirection = current.m_nDirection / 100.0f;
	float currentPathLinkForwardX = currentDirX * currentDirection;
	float currentPathLinkForwardY = currentDirY * currentDirection;
	PATH_LINK(next.m_nPathNodeInfo).GetDirection(&nextDirX, &nextDirY);
	float nextDirection = next.m_nDirection / 100.0f;
	float nextPathLinkForwardX = nextDirX * nextDirection;
	float nextPathLinkForwardY = nextDirY * nextDirection;
	float currentLaneOffset = (current.m_nLane + PATH_LINK(current.m_nPathNodeInfo).OneWayLaneOffset()) * LANE_WIDTH;
	float nextLaneOffset = (next.m_nLane + PATH_LINK(next.m_nPathNodeInfo).OneWayLaneOffset()) * LANE_WIDTH;
	CVector2D positionOnCurrentLink;
	{
		CVector linkPosition = PATH_LINK(current.m_nPathNodeInfo).GetPosition();
		positionOnCurrentLink.x = linkPosition.x + currentPathLinkForwardY * currentLaneOffset;
		positionOnCurrentLink.y = linkPosition.y + -currentPathLinkForwardX * currentLaneOffset;
	}
	CVector2D positionOnNextLink;
	{
		CVector linkPosition = PATH_LINK(next.m_nPathNodeInfo).GetPosition();
		positionOnNextLink.x = linkPosition.x + nextPathLinkForwardY * nextLaneOffset;
		positionOnNextLink.y = linkPosition.y + -nextPathLinkForwardX * nextLaneOffset;
	}
	float distX = pVehicle->GetPosition().x - positionOnCurrentLink.x;
	float distY = pVehicle->GetPosition().y - positionOnCurrentLink.y;
	float distanceToNextNode = Sqrt(distX * distX + distY * distY);
	CVector2D between = positionOnNextLink - positionOnCurrentLink;
	float distanceBetweenNodes = between.Magnitude();
	float dp = between.x * distX + between.y * distY;
	if (distanceToNextNode < 5.0f || (dp > 0.0f && distanceToNextNode < 8.0f) ||
		dp / (distanceToNextNode * distanceBetweenNodes) > 0.7f || next.m_nPathNodeInfo == current.m_nPathNodeInfo) {
		if (PickNextNodeAccordingStrategy(pVehicle, 2, 2, false)) {
			switch (pVehicle->GetAutoPilot()->m_nCarMission) {
			case MISSION_GOTOCOORDS:
				pVehicle->GetAutoPilot()->m_nCarMission = MISSION_GOTOCOORDS_STRAIGHT;
				SteerAICarWithPhysicsHeadingForTarget(pVehicle, 0, pVehicle->AutoPilot.m_vecDestinationCoors.x,
					pVehicle->AutoPilot.m_vecDestinationCoors.y, pSwerve, pAccel, pBrake, pHandbrake);
				return;
			case MISSION_GOTOCOORDS_ACCURATE:
				pVehicle->GetAutoPilot()->m_nCarMission = MISSION_GOTO_COORDS_STRAIGHT_ACCURATE;
				SteerAICarWithPhysicsHeadingForTarget(pVehicle, 0, pVehicle->AutoPilot.m_vecDestinationCoors.x,
					pVehicle->AutoPilot.m_vecDestinationCoors.y, pSwerve, pAccel, pBrake, pHandbrake);
				return;
			}
			//! @bug the route has advanced in the other case too
			current = pVehicle->GetAutoPilot()->m_aRoute[ROUTE_CURRENT];
			next = pVehicle->GetAutoPilot()->m_aRoute[ROUTE_NEXT];
		}
		currentLaneOffset = (current.m_nLane + PATH_LINK(current.m_nPathNodeInfo).OneWayLaneOffset()) * LANE_WIDTH;
		distX = positionOnCurrentLink.x - pVehicle->GetPosition().x;
		distY = positionOnCurrentLink.y - pVehicle->GetPosition().y;
		distanceToNextNode = Sqrt(distX * distX + distY * distY);
		PATH_LINK(current.m_nPathNodeInfo).GetDirection(&currentDirX, &currentDirY);
		float currentDirection = current.m_nDirection / 100.0f;
		currentPathLinkForwardX = currentDirX * currentDirection;
		currentPathLinkForwardY = currentDirY * currentDirection;
		PATH_LINK(next.m_nPathNodeInfo).GetDirection(&nextDirX, &nextDirY);
		float nextDirection = next.m_nDirection / 100.0f;
		nextPathLinkForwardX = nextDirX * nextDirection;
		nextPathLinkForwardY = nextDirY * nextDirection;
	}
	CVector projectedPosition(positionOnCurrentLink.x - currentPathLinkForwardX * distanceToNextNode * 0.4f,
		positionOnCurrentLink.y - currentPathLinkForwardY * distanceToNextNode * 0.4f, 0.0f);
	if (distanceToNextNode > 40.0f)
		projectedPosition = CVector(positionOnCurrentLink.x, positionOnCurrentLink.y, 0.0f);
	float angleCurrentLink = CGeneral::GetATanOfXY(
		projectedPosition.x - pVehicle->GetPosition().x, projectedPosition.y - pVehicle->GetPosition().y);
	float angleForward = CGeneral::GetATanOfXY(forwardX, forwardY);
	if (pVehicle->GetAutoPilot()->m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS)
		angleCurrentLink = FindAngleToWeaveThroughTraffic(pVehicle, 0, angleCurrentLink, angleForward);
	float steerAngle = CGeneral::LimitRadianAngle(angleCurrentLink - angleForward);
	float maxAngle = FindMaxSteerAngle(pVehicle);
	if (steerAngle < -maxAngle)
		steerAngle = -maxAngle;
	if (steerAngle > maxAngle)
		steerAngle = maxAngle;
	if (pVehicle->GetMoveSpeed().Magnitude() > 0.45f) {
		if (steerAngle < -0.2f)
			steerAngle = -0.2f;
		if (steerAngle > 0.2f)
			steerAngle = 0.2f;
	}
	float currentForwardSpeed = DotProduct(pVehicle->GetMoveSpeed(), pVehicle->GetForward());
	currentForwardSpeed *= 60.0f;
	float speedStyleMultiplier = 1.0f;
	switch (pVehicle->GetAutoPilot()->m_nDrivingStyle) {
	case DRIVINGSTYLE_STOP_FOR_CARS:
	case DRIVINGSTYLE_SLOW_DOWN_FOR_CARS:
	case DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS:
		if (pVehicle->GetAutoPilot()->m_nCruiseSpeed != 0)
			speedStyleMultiplier =
				FindMaximumSpeedForThisCarInTraffic(pVehicle) / pVehicle->GetAutoPilot()->m_nCruiseSpeed;
		else
			speedStyleMultiplier = FindMaximumSpeedForThisCarInTraffic(pVehicle);
		break;
	}
	switch (pVehicle->GetAutoPilot()->m_nDrivingStyle) {
	case DRIVINGSTYLE_STOP_FOR_CARS:
	case DRIVINGSTYLE_SLOW_DOWN_FOR_CARS:
		if (CTrafficLights::ShouldCarStopForLight(pVehicle, false)) {
			CCarAI::CarHasReasonToStop(pVehicle);
			speedStyleMultiplier = 0.0f;
		}
		break;
	}
	if (CTrafficLights::ShouldCarStopForBridge(pVehicle)) {
		CCarAI::CarHasReasonToStop(pVehicle);
		speedStyleMultiplier = 0.0f;
	}
	currentLaneOffset = (current.m_nLane + PATH_LINK(current.m_nPathNodeInfo).OneWayLaneOffset()) * LANE_WIDTH;
	float trajectoryX = positionOnCurrentLink.x - pVehicle->GetPosition().x;
	float trajectoryY = positionOnCurrentLink.y - pVehicle->GetPosition().y;
	float speedAngleMultiplier =
		FindSpeedMultiplier(CGeneral::GetATanOfXY(trajectoryX, trajectoryY) - angleForward, 0.4f, 1.2f, 0.4f);
	float angleCurrent = CGeneral::GetATanOfXY(currentPathLinkForwardX, currentPathLinkForwardY);
	float speedNodesMultiplier = FindSpeedMultiplier(
		angleCurrent - CGeneral::GetATanOfXY(nextPathLinkForwardX, nextPathLinkForwardY), 0.1f, 1.2f, 0.4f);
	if (distanceToNextNode > 40.0f || pVehicle->GetAutoPilot()->m_nCruiseSpeed < 12)
		speedNodesMultiplier = 1.0f;
	else
		speedNodesMultiplier = 1.0f - (1.0f - speedNodesMultiplier) * (1.0f - distanceToNextNode / 40.0f);
	speedAngleMultiplier = Min(Min(speedAngleMultiplier, speedNodesMultiplier), speedStyleMultiplier);
	float speed = pVehicle->GetAutoPilot()->m_nCruiseSpeed * speedAngleMultiplier;
	float speedDifference = speed - currentForwardSpeed;
	*pBrake = 0.0f;
	if (speed < 0.05f && speedDifference < 0.03f) {
		*pBrake = 1.0f;
		*pAccel = 0.0f;
	} else if (speedDifference > 0.0f) {
		if (currentForwardSpeed < 2.0f)
			*pAccel = MinF(speedDifference * 0.25f, 1.0f);
		else
			*pAccel = MinF(speedDifference * 0.125f, 1.0f);
	} else {
		*pAccel = 0.0f;
		*pBrake = MinF(-speedDifference * 0.05f, 0.5f);
	}
	*pSwerve = steerAngle;
	*pHandbrake = false;
}

void
CCarCtrl::SteerAICarWithPhysicsHeadingForTarget(CVehicle *pVehicle, CPhysical *pTarget, float targetX, float targetY,
	float *pSwerve, float *pAccel, float *pBrake, bool *pHandbrake)
{
	*pHandbrake = false;
	float forwardX = pVehicle->GetForward().x;
	float forwardY = pVehicle->GetForward().y;
	float length = Sqrt(forwardX * forwardX + forwardY * forwardY);
	if (length != 0.0f) {
		forwardX /= length;
		forwardY /= length;
	} else
		forwardX = 1.0f;
	float angleToTarget =
		CGeneral::GetATanOfXY(targetX - pVehicle->GetPosition().x, targetY - pVehicle->GetPosition().y);
	float angleForward = CGeneral::GetATanOfXY(forwardX, forwardY);
	if (pVehicle->GetAutoPilot()->GetDrivingStyle() == DRIVINGSTYLE_AVOID_CARS)
		angleToTarget = FindAngleToWeaveThroughTraffic(pVehicle, pTarget, angleToTarget, angleForward);
	float steerAngle = CGeneral::LimitRadianAngle(angleToTarget - angleForward);
	if (pVehicle->GetMoveSpeed().Magnitude() > 0.3f && Abs(steerAngle) > 0.7f)
		*pHandbrake = true;
	float maxAngle = FindMaxSteerAngle(pVehicle);
	if (steerAngle < -maxAngle)
		steerAngle = -maxAngle;
	if (steerAngle > maxAngle)
		steerAngle = maxAngle;
	float speedMultiplier = FindSpeedMultiplier(
		CGeneral::GetATanOfXY(targetX - pVehicle->GetPosition().x, targetY - pVehicle->GetPosition().y) - angleForward,
		0.4f, 1.2f, 0.4f);
	CVector speed = pVehicle->GetMoveSpeed();
	float currentSpeed = speed.Magnitude() * 60.0f;
	float speedDiff = pVehicle->GetAutoPilot()->GetCruiseSpeed() * speedMultiplier - currentSpeed;
	*pBrake = 0.0f;
	if (speedDiff > 0.0f) {
		if (currentSpeed < 25.0f)
			*pAccel = MinF(speedDiff * 0.1f, 1.0f);
		else
			*pAccel = 1.0f;
	} else {
		*pAccel = 0.0f;
		*pBrake = MinF(-speedDiff * 0.05f, 0.5f);
	}
	*pSwerve = steerAngle;
}

void
CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget(CVehicle *pVehicle, float targetX, float targetY, float targetSpeedX,
	float targetSpeedY, float *pSwerve, float *pAccel, float *pBrake, bool *pHandbrake)
{
	float trajectoryLen = Sqrt(targetSpeedX * targetSpeedX + targetSpeedY * targetSpeedY);
	if (trajectoryLen > 0.13f) {
		float scale = 0.13f / trajectoryLen;
		targetSpeedX *= scale;
		targetSpeedY *= scale;
	}
	float x = targetX + targetSpeedX * 60.0f;
	float y = targetY + targetSpeedY * 60.0f;
	pVehicle->GetAutoPilot()->m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	SteerAICarWithPhysicsHeadingForTarget(pVehicle, 0, x, y, pSwerve, pAccel, pBrake, pHandbrake);
	x -= pVehicle->GetPosition().x;
	y -= pVehicle->GetPosition().y;
	if (x * x + y * y < 5.0f * 5.0f) {
		if (pVehicle->GetAutoPilot()->m_nCarMission == MISSION_BLOCKCAR_CLOSE)
			pVehicle->GetAutoPilot()->m_nCarMission = MISSION_BLOCKCAR_HANDBRAKESTOP;
		else
			pVehicle->GetAutoPilot()->m_nCarMission = MISSION_BLOCKPLAYER_HANDBRAKESTOP;
	}
}

void
CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget_Stop(CVehicle *pVehicle, float targetX, float targetY,
	float targetSpeedX, float targetSpeedY, float *pSwerve, float *pAccel, float *pBrake, bool *pHandbrake)
{
	*pSwerve = 0.0f;
	*pAccel = 0.0f;
	*pBrake = 1.0f;
	*pHandbrake = true;
	float dx = pVehicle->GetPosition().x - targetX;
	float dy = pVehicle->GetPosition().y - targetY;
	float distanceSqr = dx * dx + dy * dy;
	if (distanceSqr > 10.0f * 10.0f) {
		if (pVehicle->GetAutoPilot()->m_nCarMission == MISSION_BLOCKCAR_HANDBRAKESTOP)
			pVehicle->GetAutoPilot()->m_nCarMission = MISSION_BLOCKCAR_CLOSE;
		else
			pVehicle->GetAutoPilot()->m_nCarMission = MISSION_BLOCKPLAYER_CLOSE;
	} else if (pVehicle->GetAutoPilot()->m_nCarMission == MISSION_BLOCKCAR_HANDBRAKESTOP) {
		if (pVehicle->GetMoveSpeed().x * pVehicle->GetMoveSpeed().x +
					pVehicle->GetMoveSpeed().y * pVehicle->GetMoveSpeed().y <
				0.01f * 0.01f &&
			targetSpeedX * targetSpeedX + targetSpeedY * targetSpeedY < 0.02f * 0.02f && pVehicle->bIsLawEnforcer) {
			CCarAI::TellOccupantsToLeaveCar(pVehicle);
			pVehicle->GetAutoPilot()->m_nCruiseSpeed = 0;
			pVehicle->GetAutoPilot()->m_nCarMission = MISSION_NONE;
		}
	} else {
		if (FindPlayerVehicle() && FindPlayerVehicle()->GetMoveSpeed().Magnitude() < 0.05f)
			pVehicle->m_nTimeBlocked += CTimer::GetTimeStep() * 16.666666f;
		else
			pVehicle->m_nTimeBlocked = 0;
		if (FindPlayerVehicle() == 0 || FindPlayerVehicle()->IsUpsideDown() ||
			(FindPlayerVehicle()->GetMoveSpeed().Magnitude() < 0.05f && pVehicle->m_nTimeBlocked > 2500)) {
			if (pVehicle->bIsLawEnforcer && distanceSqr < 10.0f * 10.0f) {
				CCarAI::TellOccupantsToLeaveCar(pVehicle);
				pVehicle->GetAutoPilot()->m_nCruiseSpeed = 0;
				pVehicle->GetAutoPilot()->m_nCarMission = MISSION_NONE;
			}
		}
	}
}

void
CCarCtrl::SteerAICarBlockingPlayerForwardAndBack(
	CVehicle *pVehicle, float *pSwerve, float *pAccel, float *pBrake, bool *pHandbrake)
{
	*pSwerve = 0.0f;
	*pHandbrake = false;
	CVector right, player, forward;
	player = FindPlayerSpeed();
	player += FindPlayerEntity()->GetForward() * 0.1f;
	player.z = 0.0f;
	right = pVehicle->GetRight();
	right.z = 0.0f;
	right.Normalise();
	forward = pVehicle->GetForward();
	forward.z = 0.0f;
	forward.Normalise();
	float dpDiffAndRight = DotProduct(FindPlayerCoors() - pVehicle->GetPosition(), right);
	float dpPlayerAndRight = DotProduct(player, right);
	if (dpPlayerAndRight == 0.0f)
		dpPlayerAndRight = 0.01f;
	float time = -dpDiffAndRight / dpPlayerAndRight;
	if (time < 0.0f) {
		*pAccel = 0.0f;
		*pBrake = 0.0f;
		return;
	}
	float distance =
		DotProduct(FindPlayerCoors() - pVehicle->GetPosition(), forward) + time * DotProduct(player, forward);
	float dpSpeedAndForward = DotProduct(pVehicle->GetMoveSpeed(), forward);
	distance -= dpSpeedAndForward * time;
	if (distance > 0.0f) {
		*pAccel = MinF(distance * 0.1f, 1.0f);
		*pBrake = 0.0f;
	} else if (dpSpeedAndForward > 0.0f) {
		*pAccel = 0.0f;
		*pBrake = MinF(-distance * 0.1f, 1.0f);
		if (*pBrake > 0.95f)
			*pHandbrake = true;
	} else {
		*pAccel = MaxF(distance * 0.1f, -1.0f);
		*pBrake = 0.0f;
	}
}

void
CCarCtrl::SteerAIBoatWithPhysicsHeadingForTarget(
	CVehicle *pVehicle, float targetX, float targetY, float *pSwerve, float *pAccel, float *pBrake)
{
	float forwardX = pVehicle->GetForward().x;
	float forwardY = pVehicle->GetForward().y;
	float length = Sqrt(forwardX * forwardX + forwardY * forwardY);
	if (length != 0.0f) {
		forwardX /= length;
		forwardY /= length;
	} else
		forwardX = 1.0f;
	float angleToTarget =
		CGeneral::GetATanOfXY(targetX - pVehicle->GetPosition().x, targetY - pVehicle->GetPosition().y);
	float angleForward = CGeneral::GetATanOfXY(forwardX, forwardY);
	float steerAngle = CGeneral::LimitRadianAngle(angleToTarget - angleForward);
	if (steerAngle < -0.5f)
		steerAngle = -0.5f;
	if (steerAngle > 0.5f)
		steerAngle = 0.5f;
	CVector speed = pVehicle->GetMoveSpeed();
	speed.z = 0.0f;
	float speedTarget = pVehicle->GetAutoPilot()->m_nCruiseSpeed;
	float speedDiff = speedTarget - speed.Magnitude() * 60.0f;
	if (speedDiff <= 0.0f) {
		*pAccel = -0.1f;
		if (speedDiff < -5.0f)
			*pAccel = -0.2f;
		steerAngle = -steerAngle;
	} else if (speedDiff / speedTarget > 0.25f)
		*pAccel = 1.0f;
	else
		*pAccel = 1.0f - (0.25f - speedDiff / speedTarget) * 4.0f;
	*pBrake = 0.0f;
	*pSwerve = steerAngle;
}

void
CCarCtrl::SteerAIBoatWithPhysicsAttackingPlayer(
	CVehicle *pVehicle, float *pSwerve, float *pAccel, float *pBrake, bool *pHandbrake)
{
	CVector speed;
	float distanceToPlayer = (FindPlayerCoors() - pVehicle->GetPosition()).Magnitude();
	float projection = Min(distanceToPlayer / 20.0f, 2.0f);
	float forwardX = pVehicle->GetForward().x;
	float forwardY = pVehicle->GetForward().y;
	float length = sqrtf(forwardX * forwardX + forwardY * forwardY);
	if (length != 0.0f) {
		forwardX /= length;
		forwardY /= length;
	} else
		forwardX = 1.0f;
	float targetX = FindPlayerCoors().x + FindPlayerSpeed().x * projection * 60.0f;
	float targetY = FindPlayerCoors().y + FindPlayerSpeed().y * projection * 60.0f;
	float angleToTarget =
		CGeneral::GetATanOfXY(targetX - pVehicle->GetPosition().x, targetY - pVehicle->GetPosition().y);
	float angleForward = CGeneral::GetATanOfXY(forwardX, forwardY);
	float steerAngle = CGeneral::LimitRadianAngle(angleToTarget - angleForward);
	speed = pVehicle->GetMoveSpeed();
	speed.z = 0.0f;
	float speedTarget = pVehicle->GetAutoPilot()->m_nCruiseSpeed;
	float speedDiff = speedTarget - speed.Magnitude() * 60.0f;
	if (speedDiff <= 0.0f) {
		*pAccel = -0.1f;
		if (speedDiff < -5.0f)
			*pAccel = -0.2f;
	} else if (speedDiff / speedTarget > 0.25f)
		*pAccel = 1.0f;
	else
		*pAccel = 1.0f - (0.25f - speedDiff / speedTarget) * 4.0f;
	*pBrake = 0.0f;
	*pSwerve = steerAngle;
	*pHandbrake = false;
	if (pVehicle->GetModelIndex() == MI_PREDATOR && distanceToPlayer < 40.0f && steerAngle < 0.15f)
		pVehicle->FireFixedMachineGuns();
}

void
CCarCtrl::SteerAIHeliTowardsTargetCoors(CAutomobile *pHeli)
{
	CVector up, forward, right;
	if (pHeli->m_aWheelSpeed[1] < 0.22f)
		pHeli->m_aWheelSpeed[1] += 0.001f;
	if (pHeli->m_aWheelSpeed[1] < 0.15f)
		return;
	float toTargetX = pHeli->GetAutoPilot()->GetDestinationCoors().x - pHeli->px;
	float toTargetY = pHeli->GetAutoPilot()->GetDestinationCoors().y - pHeli->py;
	float distanceToTarget = Sqrt(toTargetX * toTargetX + toTargetY * toTargetY);
	float speed = pHeli->GetAutoPilot()->m_nCruiseSpeed * 0.01f;
	if (distanceToTarget > 100.0f)
		;
	else if (distanceToTarget > 75.0f)
		speed *= 0.7f;
	else if (distanceToTarget > 10.0f)
		speed *= 0.4f;
	else
		speed *= 0.2f;
	if (distanceToTarget != 0.0f) {
		toTargetX /= distanceToTarget;
		toTargetY /= distanceToTarget;
	} else
		toTargetX = 1.0f;
	float speedTargetX = toTargetX * speed;
	float speedTargetY = toTargetY * speed;
	float resistance = Pow(0.997f, CTimer::GetTimeStep());
	CVector speedNow = pHeli->GetMoveSpeed();
	speedNow.x *= resistance;
	speedNow.y *= resistance;
	float changeX = speedTargetX - speedNow.x;
	float changeY = speedTargetY - speedNow.y;
	float changeLength = Sqrt(changeX * changeX + changeY * changeY);
	if (changeLength == 0.0f)
		changeX = 1.0f;
	else {
		changeX /= changeLength;
		changeY /= changeLength;
	}
	float maxChange = CTimer::GetTimeStep() * 0.002f;
	if (distanceToTarget < 5.0f)
		maxChange /= 5.0f;
	if (changeLength < maxChange) {
		speedNow.x = speedTargetX;
		speedNow.y = speedTargetY;
	} else {
		speedNow.x += changeX * maxChange;
		speedNow.y += changeY * maxChange;
	}
	pHeli->px += speedNow.x * CTimer::GetTimeStep();
	pHeli->py += speedNow.y * CTimer::GetTimeStep();
	float targetZ = pHeli->GetAutoPilot()->GetDestinationCoors().z;
	if (CTimer::GetTimeInMilliseconds() & 0x800) // switch every 2 seconds
		targetZ += 2.0f;
	float speedTargetZ = (targetZ - pHeli->pz) * 0.01f;
	float changeZ = speedTargetZ - speedNow.z;
	float maxChangeZ = CTimer::GetTimeStep() * 0.001f;
	if (!pHeli->bHeliDestroyed) {
		if (Abs(changeZ) < maxChangeZ)
			speedNow.z = speedTargetZ;
		else if (changeZ < 0.0f)
			speedNow.z -= maxChangeZ;
		else
			speedNow.z += maxChangeZ * 1.5f;
	}
	pHeli->pz += speedNow.z * CTimer::GetTimeStep();
	pHeli->SetMoveSpeed(speedNow);
	pHeli->m_vecTurnSpeed.z *= Pow(0.99f, CTimer::GetTimeStep());
	float turnSpeedTarget;
	if (distanceToTarget < 8.0f && pHeli->m_fHeliOrientation < 0.0f)
		turnSpeedTarget = 0.0f;
	else {
		float angleTarget = CGeneral::GetATanOfXY(toTargetX, toTargetY) + PI;
		if (pHeli->m_fHeliOrientation >= 0.0f)
			angleTarget = pHeli->m_fHeliOrientation;
		float angleDiff = CGeneral::LimitRadianAngle(angleTarget - pHeli->m_fOrientation);
		if (Abs(angleDiff) > 0.4f) {
			if (angleDiff < 0.0f)
				turnSpeedTarget = -0.03f;
			else
				turnSpeedTarget = 0.03f;
		} else
			turnSpeedTarget = 0.0f;
	}
	float turnChange = turnSpeedTarget - pHeli->m_vecTurnSpeed.z;
	float maxTurnChange = CTimer::GetTimeStep() * 0.0002f;
	if (Abs(turnChange) < maxTurnChange)
		pHeli->m_vecTurnSpeed.z = turnSpeedTarget;
	else if (turnChange < 0.0f)
		pHeli->m_vecTurnSpeed.z -= maxTurnChange;
	else
		pHeli->m_vecTurnSpeed.z += maxTurnChange;
	pHeli->m_fOrientation =
		CGeneral::LimitRadianAngle(pHeli->m_fOrientation + CTimer::GetTimeStep() * pHeli->m_vecTurnSpeed.z);
	if (pHeli->bHeliMinimumTilt) {
		up.x = pHeli->GetMoveSpeed().x * 0.5f;
		up.y = pHeli->GetMoveSpeed().y * 0.5f;
	} else {
		up.x = pHeli->GetMoveSpeed().x * 3.0f;
		up.y = pHeli->GetMoveSpeed().y * 3.0f;
	}
	up.z = 1.0f;
	up.Normalise();
	forward.x = Cos(pHeli->m_fOrientation);
	forward.y = Sin(pHeli->m_fOrientation);
	forward.z = 0.0f;
	right = CrossProduct(up, forward);
	forward = CrossProduct(up, right);
	pHeli->rx = right.x;
	pHeli->ry = right.y;
	pHeli->rz = right.z;
	pHeli->fx = forward.x;
	pHeli->fy = forward.y;
	pHeli->fz = forward.z;
	pHeli->ux = up.x;
	pHeli->uy = up.y;
	pHeli->uz = up.z;
}

void
CCarCtrl::SteerAIPlaneTowardsTargetCoors(CAutomobile *pPlane)
{
	const CVector &target = pPlane->AutoPilot.m_vecDestinationCoors;
	float toTargetX = target.x - pPlane->GetPosition().x;
	float toTargetY = target.y - pPlane->GetPosition().y;
	float forwardZ = RecipSqrt(target.z - pPlane->GetPosition().z, toTargetX * toTargetX + toTargetY * toTargetY);
	if (forwardZ < -0.3f)
		forwardZ = -0.3f;
	if (forwardZ > 0.3f)
		forwardZ = 0.3f;
	float angle = CGeneral::GetATanOfXY(toTargetX, toTargetY);
	while (angle > TWOPI)
		angle -= TWOPI;
	float difference = CGeneral::LimitRadianAngle(angle - pPlane->m_fOrientation);
	float steer = difference > 0.0f ? 0.04f : -0.04f;
	if (Abs(difference) < 0.2f)
		steer *= 5.0f * Abs(difference);
	pPlane->m_fPlaneSteer *= Pow(0.96f, CTimer::GetTimeStep());
	float steerChange = steer - pPlane->m_fPlaneSteer;
	float maxChange = CTimer::GetTimeStep() * 0.003f;
	if (Abs(steerChange) < maxChange)
		pPlane->m_fPlaneSteer = steer;
	else if (steerChange < 0.0f)
		pPlane->m_fPlaneSteer -= maxChange;
	else
		pPlane->m_fPlaneSteer += maxChange;
	pPlane->m_fOrientation += CTimer::GetTimeStep() * pPlane->m_fPlaneSteer;
	CVector up(0.0f, 0.0f, 1.0f);
	up.Normalise();
	CVector forward;
	forward.x = Cos(pPlane->m_fOrientation);
	forward.y = Sin(pPlane->m_fOrientation);
	forward.z = forwardZ;
	forward.Normalise();
	CVector right;
	right = CrossProduct(up, forward);
	right.z -= 5.0f * pPlane->m_fPlaneSteer;
	right.Normalise();
	up = CrossProduct(forward, right);
	up.Normalise();
	right = CrossProduct(forward, up);
	pPlane->rx = right.x;
	pPlane->ry = right.y;
	pPlane->rz = right.z;
	pPlane->fx = forward.x;
	pPlane->fy = forward.y;
	pPlane->fz = forward.z;
	pPlane->ux = up.x;
	pPlane->uy = up.y;
	pPlane->uz = up.z;
	float newSplit = 1.0f - Pow(0.95f, CTimer::GetTimeStep());
	float oldSplit = 1.0f - newSplit;
	float speed = pPlane->GetAutoPilot()->m_nCruiseSpeed * 0.01f;
	CVector speedNow;
	speedNow.x = forward.x * speed * newSplit + pPlane->GetMoveSpeed().x * oldSplit;
	speedNow.y = forward.y * speed * newSplit + pPlane->GetMoveSpeed().y * oldSplit;
	speedNow.z = forward.z * speed * newSplit + pPlane->GetMoveSpeed().z * oldSplit;
	pPlane->SetMoveSpeed(speedNow);
	pPlane->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
}

void
CCarCtrl::RegisterVehicleOfInterest(CVehicle *pVehicle)
{
	int16 i;
	for (i = 0; i < MAX_CARS_TO_KEEP; i++) {
		if (pVehicle == apCarsToKeep[i]) {
			aCarsToKeepTime[i] = CTimer::GetTimeInMilliseconds();
			return;
		}
	}
	for (i = 0; i < MAX_CARS_TO_KEEP; i++) {
		if (apCarsToKeep[i] == 0) {
			apCarsToKeep[i] = pVehicle;
			aCarsToKeepTime[i] = CTimer::GetTimeInMilliseconds();
			return;
		}
	}
	uint32 oldestTime = 0xFFFFFFFF;
	int32 oldestIndex = 0;
	for (i = 0; i < MAX_CARS_TO_KEEP; i++) {
		if (apCarsToKeep[i] && aCarsToKeepTime[i] < oldestTime) {
			oldestIndex = i;
			oldestTime = aCarsToKeepTime[i];
		}
	}
	apCarsToKeep[oldestIndex] = pVehicle;
	aCarsToKeepTime[oldestIndex] = CTimer::GetTimeInMilliseconds();
}

bool
CCarCtrl::IsThisVehicleInteresting(CVehicle *pVehicle)
{
	for (int16 i = 0; i < MAX_CARS_TO_KEEP; i++) {
		if (apCarsToKeep[i] == pVehicle)
			return true;
	}
	return false;
}

void
CCarCtrl::RemoveFromInterestingVehicleList(CVehicle *pVehicle)
{
	for (int16 i = 0; i < MAX_CARS_TO_KEEP; i++) {
		if (apCarsToKeep[i] == pVehicle)
			apCarsToKeep[i] = 0;
	}
}

void
CCarCtrl::ClearInterestingVehicleList()
{
	for (int32 i = 0; i < MAX_CARS_TO_KEEP; i++)
		apCarsToKeep[i] = 0;
}

void
CCarCtrl::SwitchVehicleToRealPhysics(CVehicle *pVehicle)
{
	pVehicle->GetAutoPilot()->m_nCarMission = MISSION_CRUISE;
	pVehicle->GetAutoPilot()->m_nTempAction = TEMPACT_NONE;
	pVehicle->GetAutoPilot()->m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	pVehicle->GetAutoPilot()->m_nTimeToStartMission = CTimer::GetTimeInMilliseconds();
}

void
CCarCtrl::JoinCarWithRoadSystem(CVehicle *pVehicle)
{
	CAutoPilotNode current, next;
	int32 nodeId = gpThePaths->FindNodeClosestToCoorsFavourDirection(
		pVehicle->GetPosition(), 0, pVehicle->GetForward().x, pVehicle->GetForward().y);
	CVector2D posNode, posOther;
	float minDistance = 999999.9f;
	int32 prevNodeId = -1;
	int32 numLinks = gpThePaths->m_pathNodes[nodeId].numLinks;
	gpThePaths->m_pathNodes[nodeId].GetPosition2D(posNode);
	for (int16 i = 0; i < numLinks; i++) {
		int32 candidateId = gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[nodeId].firstLink + i);
		//! @bug overwrites the position of the closest node and compares with a position that is not set yet
		gpThePaths->m_pathNodes[candidateId].GetPosition2D(posNode);
		float distance = (posOther - posNode).Magnitude();
		if (distance < minDistance) {
			minDistance = distance;
			prevNodeId = candidateId;
		}
	}
	if (prevNodeId >= 0) {
		float forwardX = pVehicle->GetForward().x;
		float forwardY = pVehicle->GetForward().y;
		if (forwardX == 0.0f && forwardY == 0.0f)
			forwardX = 1.0f;
		gpThePaths->m_pathNodes[prevNodeId].GetPosition2D(posOther);
		if (forwardX * (posNode.x - posOther.x) + forwardY * (posNode.y - posOther.y) < 0.0f) {
			int32 tmp = prevNodeId;
			prevNodeId = nodeId;
			nodeId = tmp;
		}
		current.m_nRouteNode = prevNodeId;
		next.m_nRouteNode = nodeId;
		pVehicle->AutoPilot.SetPathFindNodesCount(0);
		FindLinksToGoWithTheseNodes(pVehicle, &current, &next);
		current.m_nLane = next.m_nLane = 0;
	}
	pVehicle->GetAutoPilot()->SetRoute(current, next, pVehicle, false);
}

bool
CCarCtrl::JoinCarWithRoadSystemGotoCoors(CVehicle *pVehicle, CVector vecTarget, bool isProperNow)
{
	CAutoPilotNode current, next;
	pVehicle->GetAutoPilot()->SetDestinationCoors(pVehicle, vecTarget);
	if (pVehicle->GetAutoPilot()->m_bIgnorePathfinding)
		return true;
	const CVector &target = pVehicle->GetAutoPilot()->m_vecDestinationCoors;
	CVector dist = target - pVehicle->GetPosition();
	if (dist.MagnitudeSqr2D() < SQR(pVehicle->GetAutoPilot()->m_nSwitchDistance))
		return true;
	int16 numNodes = pVehicle->GetAutoPilot()->m_nPathFindNodesCount;
	gpThePaths->DoPathSearch(0, pVehicle->GetPosition(), -1, vecTarget, pVehicle->GetAutoPilot()->m_aPathFindNodesInfo,
		&numNodes, NUM_PATH_NODES_IN_AUTOPILOT, pVehicle, 0, 100.0f, -1, MayUseDisabledRoads(pVehicle));
	gpThePaths->RemoveBadStartNode(pVehicle->GetPosition(), pVehicle->GetAutoPilot()->m_aPathFindNodesInfo, &numNodes);
	int32 num = numNodes;
	pVehicle->GetAutoPilot()->m_nPathFindNodesCount = num;
	if (num >= 2) {
		current.m_nRouteNode = pVehicle->GetAutoPilot()->m_aPathFindNodesInfo[0] - gpThePaths->m_pathNodes;
		pVehicle->GetAutoPilot()->RemoveOnePathNode();
		next.m_nRouteNode = pVehicle->GetAutoPilot()->m_aPathFindNodesInfo[0] - gpThePaths->m_pathNodes;
		pVehicle->GetAutoPilot()->RemoveOnePathNode();
		FindLinksToGoWithTheseNodes(pVehicle, &current, &next);
		current.m_nLane = next.m_nLane = 0;
		pVehicle->GetAutoPilot()->SetRoute(current, next, pVehicle, true);
		return false;
	}
	return true;
}

void
CCarCtrl::FindLinksToGoWithTheseNodes(CVehicle *pVehicle, CAutoPilotNode *pCurrent, CAutoPilotNode *pNext)
{
	if (pVehicle->m_nRouteSeed != 0) {
		CGeneral::SetRandomSeed(pVehicle->m_nRouteSeed);
		pVehicle->m_nRouteSeed++;
	}
	int16 nextLink;
	for (nextLink = 0; nextLink < 12; nextLink++) {
		if (gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[pCurrent->m_nRouteNode].firstLink + nextLink) ==
			pNext->m_nRouteNode)
			break;
	}
	pNext->m_nPathNodeInfo =
		gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[pCurrent->m_nRouteNode].firstLink + nextLink];
	if (pCurrent->m_nRouteNode < pNext->m_nRouteNode)
		pNext->m_nDirection = -1;
	else
		pNext->m_nDirection = 1;
	int32 curLink;
	int32 curConnection;
	if (gpThePaths->m_pathNodes[pCurrent->m_nRouteNode].numLinks == 1) {
		curLink = 0;
		curConnection = gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[pCurrent->m_nRouteNode].firstLink];
	} else {
		float minDistance = 999999.9f;
		curLink = -1;
		for (int32 i = 0; i < gpThePaths->m_pathNodes[pCurrent->m_nRouteNode].numLinks; i++) {
			int32 node =
				gpThePaths->m_connections[gpThePaths->m_pathNodes[pCurrent->m_nRouteNode].firstLink + i] & 0x3FFF;
			if (node != pNext->m_nRouteNode) {
				CVector posCur = gpThePaths->m_pathNodes[pCurrent->m_nRouteNode].GetPosition();
				CVector posNode = gpThePaths->m_pathNodes[node].GetPosition();
				float distance = CCollision::DistToLine(&posCur, &posNode, &pVehicle->GetPosition());
				if (distance < minDistance) {
					minDistance = distance;
					curLink = i;
				}
			}
		}
		curConnection =
			gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[pCurrent->m_nRouteNode].firstLink + curLink];
	}
	pCurrent->m_nPathNodeInfo = curConnection;
	if (gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[pCurrent->m_nRouteNode].firstLink + curLink) <
		pCurrent->m_nRouteNode)
		pCurrent->m_nDirection = -1;
	else
		pCurrent->m_nDirection = 1;
}

void
CCarCtrl::GenerateEmergencyServicesCar()
{
	float distance;
	if (FindPlayerPed()->m_Wanted.m_nWantedLevel > 3)
		return;
	if (CGame::currArea != AREA_MAIN_MAP)
		return;
	if (TheCamera.m_WideScreenOn)
		return;
	if (NumRandomCars + NumLawEnforcerCars + NumMissionCars + NumParkedCars + NumAmbulancesOnDuty +
			NumFiretrucksOnDuty >
		MaxNumberOfCarsInUse)
		return;
	if (NumAmbulancesOnDuty == 0 && gbEmergencyVehiclesEnabled) {
		if (gAccidentManager.CountActiveAccidents() >= 2) {
			distance = 30.0f;
			CAccident *pNearestAccident = gAccidentManager.FindNearestAccident(FindPlayerCoors(), &distance);
			if (pNearestAccident && CountCarsOfType(MI_AMBULAN) < 2 &&
				CTimer::GetTimeInMilliseconds() > LastTimeAmbulanceCreated + 30000) {
				CStreaming::RequestModel(MI_AMBULAN, STREAMFLAGS_DEPENDENCY, "GenerateEmergencyServicesCar");
				CStreaming::RequestModel(MI_MEDIC, STREAMFLAGS_DONT_REMOVE, "GenerateEmergencyServicesCar");
				if (CStreaming::HasModelLoaded(MI_AMBULAN) && CStreaming::HasModelLoaded(MI_MEDIC)) {
					if (GenerateOneEmergencyServicesCar(MI_AMBULAN, pNearestAccident->m_pVictim->GetPosition()))
						LastTimeAmbulanceCreated = CTimer::GetTimeInMilliseconds();
				}
			}
		} else if (!CStreaming::HasModelLoaded(MI_AMBULAN))
			CStreaming::SetModelIsDeletable(MI_MEDIC);
	}
	if (NumFiretrucksOnDuty == 0 && gbEmergencyVehiclesEnabled) {
		if (gFireManager.m_nTotalFires >= 3 && gFireManager.IsAnyEntityOnFire()) {
			distance = 30.0f;
			CFire *pNearestFire = gFireManager.FindNearestFire(FindPlayerCoors(), &distance, true);
			if (pNearestFire && CTimer::GetTimeInMilliseconds() > LastTimeFireTruckCreated + 35000 &&
				CountCarsOfType(MI_FIRETRUCK) < 2) {
				CStreaming::RequestModel(MI_FIRETRUCK, STREAMFLAGS_DEPENDENCY, "GenerateEmergencyServicesCar");
				CStreaming::RequestModel(MI_FIREMAN, STREAMFLAGS_DONT_REMOVE, "GenerateEmergencyServicesCar");
				if (CStreaming::HasModelLoaded(MI_FIRETRUCK) && CStreaming::HasModelLoaded(MI_FIREMAN)) {
					if (GenerateOneEmergencyServicesCar(MI_FIRETRUCK, pNearestFire->m_vecPos))
						LastTimeFireTruckCreated = CTimer::GetTimeInMilliseconds();
				}
			}
		} else if (!CStreaming::HasModelLoaded(MI_FIRETRUCK))
			CStreaming::SetModelIsDeletable(MI_FIREMAN);
	}
}

bool
CCarCtrl::GenerateOneEmergencyServicesCar(uint32 mi, CVector vecPos)
{
	CColPoint colPoint;
	CVector direction, spawnPos;
	CVector moveSpeed(0.0f, 0.0f, 0.0f), speed;
	CVector playerPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
	int32 curNode, nextNode;
	float posBetweenNodes;
	int16 colliding[2];
	CEntity *pEntity;
	bool created = false;
	int16 attempts = 0;
	while (!created && attempts < 5) {
		if (gpThePaths->GenerateCarCreationCoors(playerPos.x, playerPos.y, 0.707f, 0.707f, REQUEST_ONSCREEN_DISTANCE,
				-1.0f, true, &spawnPos, &curNode, &nextNode, &posBetweenNodes, false, false)) {
			if (!gpThePaths->m_pathNodes[curNode].bWaterPath) {
				CWorld::FindObjectsKindaColliding(
					spawnPos, 10.0f, true, colliding, 2, 0, false, true, true, false, false);
				if (colliding[0] == 0)
					created = true;
			}
		}
		attempts++;
	}
	if (attempts < 5) {
		CAutomobile *pVehicle = new CAutomobile(mi, RANDOM_VEHICLE, true);
		pVehicle->GetAutoPilot()->SetDestinationCoors(pVehicle, vecPos);
		pVehicle->SetPosition(spawnPos);
		if (JoinCarWithRoadSystemGotoCoors(pVehicle, pVehicle->GetAutoPilot()->m_vecDestinationCoors, false))
			pVehicle->GetAutoPilot()->m_nCarMission = MISSION_GOTOCOORDS_STRAIGHT;
		else
			pVehicle->GetAutoPilot()->m_nCarMission = MISSION_GOTOCOORDS;
		pVehicle->GetAutoPilot()->SetCruiseSpeed(25);
		pVehicle->GetAutoPilot()->m_fMaxTrafficSpeed = pVehicle->GetAutoPilot()->GetCruiseSpeed();
		pVehicle->GetAutoPilot()->m_nTempAction = TEMPACT_NONE;
		pVehicle->GetAutoPilot()->m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		direction = pVehicle->GetAutoPilot()->m_vecDestinationCoors - spawnPos;
		float length = Sqrt(direction.x * direction.x + direction.y * direction.y);
		if (length == 0.0f)
			direction.x = 1.0f;
		else {
			direction.x /= length;
			direction.y /= length;
		}
		pVehicle->fx = direction.x;
		pVehicle->fy = direction.y;
		pVehicle->fz = 0.0f;
		pVehicle->rx = direction.y;
		pVehicle->ry = -direction.x;
		pVehicle->rz = 0.0f;
		pVehicle->ux = 0.0f;
		pVehicle->uy = 0.0f;
		pVehicle->uz = 1.0f;
		spawnPos.z = CVector(gpThePaths->m_pathNodes[curNode].GetX(), gpThePaths->m_pathNodes[curNode].GetY(),
						 gpThePaths->m_pathNodes[curNode].GetZ())
						 .z *
				(1.0f - posBetweenNodes) +
			CVector(gpThePaths->m_pathNodes[nextNode].GetX(), gpThePaths->m_pathNodes[nextNode].GetY(),
				gpThePaths->m_pathNodes[nextNode].GetZ())
					.z *
				posBetweenNodes;
		float groundZ = 1000000000.0f;
		if (CWorld::ProcessVerticalLine(
				spawnPos, 1000.0f, colPoint, pEntity, true, false, false, false, true, false, 0))
			groundZ = colPoint.point.z;
		if (CWorld::ProcessVerticalLine(
				spawnPos, -1000.0f, colPoint, pEntity, true, false, false, false, true, false, 0)) {
			bool closer = Abs(colPoint.point.z - spawnPos.z) < Abs(groundZ - spawnPos.z);
			if (closer)
				groundZ = colPoint.point.z;
		}
		if (groundZ == 1000000000.0f) {
			delete pVehicle;
			return false;
		}
		spawnPos.z = groundZ + pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
		pVehicle->SetPosition(spawnPos);
		speed = moveSpeed / 60.0f;
		pVehicle->SetMoveSpeed(speed);
		pVehicle->SetStatus(STATUS_PHYSICS);
		CWorld::Add(pVehicle);
		switch (mi) {
		case MI_AMBULAN:
			pVehicle->bIsAmbulanceOnDuty = true;
			NumAmbulancesOnDuty++;
			CCarAI::AddAmbulanceOccupants(pVehicle);
			break;
		case MI_FIRETRUCK:
			pVehicle->bIsFireTruckOnDuty = true;
			NumFiretrucksOnDuty++;
			CCarAI::AddFiretruckOccupants(pVehicle);
			break;
		}
		pVehicle->m_bSirenOrAlarm = true;
		return true;
	}
	return false;
}

void
CCarCtrl::UpdateCarCount(CVehicle *pVehicle, uint8 remove)
{
	if (!remove) {
		switch (pVehicle->VehicleCreatedBy) {
		case RANDOM_VEHICLE:
			if (pVehicle->bIsLawEnforcer)
				NumLawEnforcerCars++;
			NumRandomCars++;
			break;
		case MISSION_VEHICLE: NumMissionCars++; break;
		case PARKED_VEHICLE: NumParkedCars++; break;
		case PERMANENT_VEHICLE: NumPermanentVehicles++; break;
		}
	} else {
		switch (pVehicle->VehicleCreatedBy) {
		case RANDOM_VEHICLE:
			if (pVehicle->bIsLawEnforcer) {
				NumLawEnforcerCars--;
				if (NumLawEnforcerCars < 0)
					NumLawEnforcerCars = 0;
			}
			NumRandomCars--;
			if (NumRandomCars < 0)
				NumRandomCars = 0;
			break;
		case MISSION_VEHICLE:
			NumMissionCars--;
			if (NumMissionCars < 0)
				NumMissionCars = 0;
			break;
		case PARKED_VEHICLE:
			NumParkedCars--;
			if (NumParkedCars < 0)
				NumParkedCars = 0;
			break;
		case PERMANENT_VEHICLE:
			NumPermanentVehicles--;
			if (NumPermanentVehicles < 0)
				NumPermanentVehicles = 0;
			break;
		}
	}
}

bool
CCarCtrl::ThisRoadObjectCouldMove(uint32 mi)
{
	return false;
}

bool
CCarCtrl::MapCouldMoveInThisArea(float x, float y)
{
	return false;
}

bool
CanGenerateRandomCar(const CVector &position)
{
	//! GUESS: unused, inferred from the size of the frame
	CVector unused;
	return true;
}

// Two settings of the multiplayer scripts that nothing reads
int32 gMaxAmbientCars = 20; // 0x48A9B8
bool gbScriptControlsMpCarLimit = false; // 0x48A9BC
bool CCarCtrl::bGenerateBoats = true;

// 43c948
void
SetMaxAmbientCars(int32 number)
{
	gMaxAmbientCars = number;
}

// 43c958
void
SetScriptControlsMpCarLimit(bool on)
{
	gbScriptControlsMpCarLimit = on;
}

// the copies of the two functions of CAutoPilot that the calls above need: only visible here, or the compiler expands
// them
#include "autopilotinl.h"

inline void
CCarCtrl::WeaveForOtherCar(
	CEntity *pOtherEntity, CVehicle *pVehicle, float *pAngleToWeaveLeft, float *pAngleToWeaveRight)
{
	CVehicle *pOtherCar = (CVehicle *)pOtherEntity;
	if (pVehicle->GetAutoPilot()->m_nCarMission == MISSION_RAMPLAYER_CLOSE && pOtherEntity == FindPlayerVehicle())
		return;
	if (pVehicle->GetAutoPilot()->m_nCarMission == MISSION_RAMCAR_CLOSE &&
		pOtherEntity == pVehicle->GetAutoPilot()->m_pTargetCar)
		return;
	float dx = pOtherCar->GetPosition().x - pVehicle->GetPosition().x;
	float dy = pOtherCar->GetPosition().y - pVehicle->GetPosition().y;
	float angleBetweenVehicles = CGeneral::GetATanOfXY(dx, dy);
	float distance = Sqrt(dx * dx + dy * dy);
	if (distance < 1.0f)
		return;
	if ((dx * (pVehicle->GetMoveSpeed().x - pOtherCar->GetMoveSpeed().x) +
			dy * (pVehicle->GetMoveSpeed().y - pOtherCar->GetMoveSpeed().y)) *
				110.0f -
			pOtherCar->GetColModel()->boundingSphere.radius - pVehicle->GetColModel()->boundingSphere.radius <
		distance)
		return;
	float forwardX = pVehicle->GetForward().x;
	float forwardY = pVehicle->GetForward().y;
	float length = Sqrt(forwardX * forwardX + forwardY * forwardY);
	if (length != 0.0f) {
		forwardX /= length;
		forwardY /= length;
	} else
		forwardX = 1.0f;
	float angleDiff = angleBetweenVehicles - CGeneral::GetATanOfXY(forwardX, forwardY);
	CVector &maxA = pOtherCar->GetColModel()->boundingBox.max;
	float widthProjection = Abs(Cos(angleDiff) * maxA.x);
	CVector &maxB = pOtherCar->GetColModel()->boundingBox.max;
	float lenProjection = Abs(Sin(angleDiff) * maxB.y);
	float widthToEvade =
		2.0f * (widthProjection + lenProjection) + 1.2f * 2.0f * pVehicle->GetColModel()->boundingBox.max.x;
	float lengthToEvade = widthToEvade / distance;
	float diffToLeftAngle = CGeneral::LimitRadianAngle(angleBetweenVehicles - *pAngleToWeaveLeft);
	diffToLeftAngle = Abs(diffToLeftAngle);
	lengthToEvade /= 2.0f;
	if (diffToLeftAngle < lengthToEvade)
		*pAngleToWeaveLeft = CGeneral::LimitRadianAngle(angleBetweenVehicles - lengthToEvade);
	float diffToRightAngle = CGeneral::LimitRadianAngle(angleBetweenVehicles - *pAngleToWeaveRight);
	diffToRightAngle = Abs(diffToRightAngle);
	if (diffToRightAngle < lengthToEvade)
		*pAngleToWeaveRight = CGeneral::LimitRadianAngle(angleBetweenVehicles + lengthToEvade);
}

inline void
CCarCtrl::WeaveForPed(CEntity *pOtherEntity, CVehicle *pVehicle, float *pAngleToWeaveLeft, float *pAngleToWeaveRight)
{
	if (pVehicle->GetAutoPilot()->m_nCarMission == MISSION_RAMPLAYER_CLOSE && pOtherEntity == FindPlayerPed())
		return;
	CPed *pPed = (CPed *)pOtherEntity;
	float dx = pPed->GetPosition().x - pVehicle->GetPosition().x;
	float dy = pPed->GetPosition().y - pVehicle->GetPosition().y;
	float angleBetweenVehicleAndPed = CGeneral::GetATanOfXY(dx, dy);
	float distance = Sqrt(dx * dx + dy * dy);
	float lengthToEvade = 0.8f;
	lengthToEvade += 1.2f * 2.0f * pVehicle->GetColModel()->boundingBox.max.x;
	lengthToEvade /= distance;
	float diffToLeftAngle = CGeneral::LimitRadianAngle(angleBetweenVehicleAndPed - *pAngleToWeaveLeft);
	diffToLeftAngle = Abs(diffToLeftAngle);
	lengthToEvade /= 2.0f;
	if (diffToLeftAngle < lengthToEvade)
		*pAngleToWeaveLeft = CGeneral::LimitRadianAngle(angleBetweenVehicleAndPed - lengthToEvade);
	float diffToRightAngle = CGeneral::LimitRadianAngle(angleBetweenVehicleAndPed - *pAngleToWeaveRight);
	diffToRightAngle = Abs(diffToRightAngle);
	if (diffToRightAngle < lengthToEvade)
		*pAngleToWeaveRight = CGeneral::LimitRadianAngle(angleBetweenVehicleAndPed + lengthToEvade);
}

inline void
CCarCtrl::WeaveForObject(CEntity *pOtherEntity, CVehicle *pVehicle, float *pAngleToWeaveLeft, float *pAngleToWeaveRight)
{
	int16 model = pOtherEntity->GetModelIndex();
	CVector2D coef; // how far the pole is from the origin of the model
	if (model == gpModelIndices->MI_TRAFFICLIGHTS) {
		coef.x = 2.957f;
		coef.y = 0.147f;
	} else if (model == gpModelIndices->MI_SINGLESTREETLIGHTS1) {
		coef.x = 0.744f;
		coef.y = 0.0f;
	} else if (model == gpModelIndices->MI_SINGLESTREETLIGHTS2) {
		coef.x = 0.043f;
		coef.y = 0.0f;
	} else if (model == gpModelIndices->MI_SINGLESTREETLIGHTS3) {
		coef.x = 1.143f;
		coef.y = 0.145f;
	} else if (model == gpModelIndices->MI_DOUBLESTREETLIGHTS) {
		coef.x = 0.0f;
		coef.y = -0.048f;
	} else if (IsTreeModel(model)) {
		coef.x = 0.0f;
		coef.y = 0.0f;
	} else
		return;
	CObject *pObject = (CObject *)pOtherEntity;
	CVector pos = pObject->GetPosition();
	pos.x += coef.y * pObject->GetForward().x + coef.x * pObject->GetRight().x;
	pos.y += coef.y * pObject->GetForward().y + coef.x * pObject->GetRight().y;
	float dx = pos.x - pVehicle->GetPosition().x;
	float dy = pos.y - pVehicle->GetPosition().y;
	float angleBetweenVehicleAndObject = CGeneral::GetATanOfXY(dx, dy);
	float distance = Sqrt(dx * dx + dy * dy);
	float lengthToEvade = 0.3f;
	lengthToEvade += 1.2f * 2.0f * pVehicle->GetColModel()->boundingBox.max.x;
	lengthToEvade /= distance;
	float diffToLeftAngle = CGeneral::LimitRadianAngle(angleBetweenVehicleAndObject - *pAngleToWeaveLeft);
	diffToLeftAngle = Abs(diffToLeftAngle);
	lengthToEvade /= 2.0f;
	if (diffToLeftAngle < lengthToEvade)
		*pAngleToWeaveLeft = CGeneral::LimitRadianAngle(angleBetweenVehicleAndObject - lengthToEvade);
	float diffToRightAngle = CGeneral::LimitRadianAngle(angleBetweenVehicleAndObject - *pAngleToWeaveRight);
	diffToRightAngle = Abs(diffToRightAngle);
	if (diffToRightAngle < lengthToEvade)
		*pAngleToWeaveRight = CGeneral::LimitRadianAngle(angleBetweenVehicleAndObject + lengthToEvade);
}

int32 (*CCarCtrl::CarArrays)[25]; // 0x3D9B98
int32 CCarCtrl::NumRequestsOfCarRating[13]; // 0x661960
int32 CCarCtrl::NumOfLoadedCarsOfRating[13]; // 0x667258
int32 CCarCtrl::CarFreqArrays[13][25]; // 0x667288
int32 CCarCtrl::LoadedCarsArray[13][25]; // 0x6676D8

void
CCarCtrl::SteerAIHeliAttackingTargetCar(CAutomobile *pVehicle)
{
	CHeli *pHeli = (CHeli *)pVehicle;
	float dx = pHeli->GetAutoPilot()->m_pTargetCar->GetPosition().x - pHeli->GetPosition().x;
	float dy = pHeli->GetAutoPilot()->m_pTargetCar->GetPosition().y - pHeli->GetPosition().y;
	float angle = atan2f(dy, dx);
	if (angle < 0.0f)
		angle += TWOPI;
	CEntity *pTarget = pHeli->GetAutoPilot()->m_pTargetCar;
	float distance = Sqrt(SQR(pTarget->GetPosition().x - pHeli->GetPosition().x) +
		SQR(pTarget->GetPosition().y - pHeli->GetPosition().y));
	CPed *pPed = (CPed *)pTarget;
	if (!pTarget->IsPed())
		pPed = nil;
	if (pPed && pPed->GetIsInWater())
		pHeli->m_fTargetHeight = pPed->GetPosition().z + 3.0f;
	else
		pHeli->m_fTargetHeight = MaxF(9.0f, pHeli->GetAutoPilot()->m_pTargetCar->GetPosition().z);
	if (distance > 50.0f)
		pHeli->m_fTargetHeight = MaxF(25.0f, pHeli->m_fTargetHeight);
	pHeli->GetAutoPilot()->SetDestinationCoors(pHeli, pHeli->GetAutoPilot()->m_pTargetCar->GetPosition());
	SteerAIHeliToHeading(pHeli, true, angle, distance);
	if (pHeli->m_fHealth < 230.0f)
		pHeli->GetAutoPilot()->SetCarMission(MISSION_HELI_FLEEPLAYER);
}

void
CCarCtrl::SteerAIHeliToHeading(CAutomobile *pVehicle, bool bGoToDestination, float angle, float distance)
{
	CHeli *pHeli = (CHeli *)pVehicle;
	bool bSideways = false;
	if (pHeli->GetAutoPilot()->GetCarMission() == MISSION_31 && distance < pHeli->GetAutoPilot()->m_nHoverDistance &&
		pHeli->GetMoveSpeed().Magnitude2D() < 0.01f) {
		angle += HALFPI;
		bSideways = true;
	}

	// look for obstacles twice a second
	if ((CTimer::GetTimeInMilliseconds() + pHeli->m_randomSeed) % 500 <
		(CTimer::GetPreviousTimeInMilliseconds() + pHeli->m_randomSeed) % 500) {
		CColPoint point;
		CEntity *pEntity;
		pHeli->m_fFlyHeight = pHeli->m_fTargetHeight;
		CVector start = pHeli->GetPosition() + pHeli->GetMoveSpeed() * 50.0f;
		CVector direction(Cos(angle), Sin(angle), -1.0f);
		direction.Normalise();
		CVector end = start + direction * 60.0f;
		if (CWorld::ProcessLineOfSight(
				start, end, point, pEntity, true, false, false, false, false, false, false, true)) {
			if (bSideways)
				pHeli->m_fFlyHeight = Max(pHeli->m_fFlyHeight, point.point.z + pHeli->m_fMinHeightAboveGround * 0.5f);
			else
				pHeli->m_fFlyHeight = Max(pHeli->m_fFlyHeight, point.point.z + pHeli->m_fMinHeightAboveGround);
		}
		direction = CVector(Cos(angle), Sin(angle), 0.0f);
		CVector speed2D = pHeli->GetMoveSpeed();
		speed2D.z = 0.0f;
		float speed = speed2D.Magnitude2D();
		float range;
		if (pHeli->bFliesAsRCHeli)
			range = speed * 100.0f + 5.0f;
		else
			range = speed * 100.0f + 30.0f;
		pHeli->m_bObstacleAhead = true;
		end = start + direction * range;
		if (CWorld::ProcessLineOfSight(
				start, end, point, pEntity, true, false, false, false, false, false, false, true)) {
			// something ahead: which side is free?
			CVector right = pHeli->GetRight();
			right.z = 0.0f;
			float distanceLeft = 1000.0f;
			float distanceRight = 1000.0f;
			right.Normalise();
			start = pHeli->GetPosition() + right * 10.0f;
			end = start + direction * range;
			if (CWorld::ProcessLineOfSight(
					pHeli->GetPosition(), start, point, pEntity, true, false, false, false, false, false, false, true))
				distanceRight = 0.0f;
			else if (CWorld::ProcessLineOfSight(
						 start, end, point, pEntity, true, false, false, false, false, false, false, true))
				distanceRight = (point.point - start).Magnitude();
			start = pHeli->GetPosition() - right * 10.0f;
			end = start + direction * range;
			if (CWorld::ProcessLineOfSight(
					pHeli->GetPosition(), start, point, pEntity, true, false, false, false, false, false, false, true))
				distanceLeft = 0.0f;
			else if (CWorld::ProcessLineOfSight(
						 start, end, point, pEntity, true, false, false, false, false, false, false, true))
				distanceLeft = (point.point - start).Magnitude();
			if (distanceRight < distanceLeft)
				pHeli->m_fRollInput = 0.5f;
			else
				pHeli->m_fRollInput = -0.5f;
		} else {
			pHeli->m_bObstacleAhead = false;
			pHeli->m_fRollInput = 0.0f;
		}
	}
	if (pHeli->GetAutoPilot()->GetCarMission() == MISSION_36) {
		pHeli->m_bObstacleAhead = false;
		pHeli->m_fRollInput = 0.0f;
	}

	float heading = atan2f(pHeli->GetForward().y, pHeli->GetForward().x);
	if (heading < 0.0f)
		heading += TWOPI;

	float heightDiff = pHeli->m_fFlyHeight - (pHeli->GetPosition().z + pHeli->GetMoveSpeed().z * 100.0f);
	pHeli->m_fThrottleInput = 0.0f;
	pHeli->m_fThrottleInput = heightDiff * (heightDiff > 0.0f ? 0.2f : 0.5f);
	pHeli->m_fThrottleInput += ((base::Random() & 0xF) - 7.0f) * 0.002f;
	float excess = pHeli->m_fThrottleInput - 0.5f;
	pHeli->m_fThrottleInput = MaxF(MinF(1.0f, pHeli->m_fThrottleInput), -0.3f);

	float turn = angle - heading;
	while (turn > PI)
		turn -= TWOPI;
	while (turn < -PI)
		turn += TWOPI;
	pHeli->m_fYawInput = MaxF(MinF(1.0f, turn * -2.0f), -1.0f);

	if (distance > 60.0f || !bGoToDestination)
		pHeli->m_fPitchInput = -0.8f;
	else {
		CVector future = pHeli->GetPosition() + pHeli->GetMoveSpeed() * 50.0f;
		CVector toDestination = future - pHeli->AutoPilot.m_vecDestinationCoors;
		toDestination.z = 0.0f;
		float distanceLeft = toDestination.Magnitude2D() - pHeli->GetAutoPilot()->m_nHoverDistance;
		float hoverDistance;
		if (distanceLeft < 0.0f)
			hoverDistance = 0.0f;
		else {
			hoverDistance = pHeli->GetAutoPilot()->m_nHoverDistance;
			pHeli->m_fPitchInput = distanceLeft * -0.8f / (30.0f - hoverDistance);
		}
		//! GUESS: no instruction of this is left in the original, and the result was not used; but hoverDistance has a
		//! register of its own, which it only gets when something still reads it after the if
		if (distance < hoverDistance)
			hoverDistance = distance;
	}
	if (pHeli->m_fPitchInput < 0.0f) {
		float angleDiff = heading - angle;
		while (angleDiff < -PI)
			angleDiff += TWOPI;
		while (angleDiff > PI)
			angleDiff -= TWOPI;
		angleDiff = AbsRef(angleDiff);
		pHeli->m_fPitchInput *= MaxF(1.0f - angleDiff * (1.0f / (0.15f * PI)), 0.0f);
		if (angleDiff > HALFPI && DotProduct(pHeli->GetMoveSpeed(), pHeli->GetForward()) > 0.0f)
			pHeli->m_fPitchInput = 0.3f;
	}
	if (excess > 0.0f)
		pHeli->m_fPitchInput *= 1.0f - MinF(1.0f, excess);
	if (pHeli->m_fPitchInput < 0.0f) {
		float speed = DotProduct(pHeli->GetMoveSpeed(), pHeli->GetForward()) * 60.0f;
		pHeli->m_fPitchInput =
			MaxF(-MaxF(MinF((pHeli->GetAutoPilot()->m_nCruiseSpeed - speed) * 0.1f, 1.0f), 0.0f), pHeli->m_fPitchInput);
	}
	if (pHeli->m_bObstacleAhead) {
		CVector forward = pHeli->GetForward();
		forward.z = 0.0f;
		forward.Normalise();
		pHeli->m_fPitchInput = 2.0f * DotProduct(forward, pHeli->GetMoveSpeed());
	}
	pHeli->m_fPitchInput = MaxF(MinF(1.0f, pHeli->m_fPitchInput), -1.0f);
}

void
CCarCtrl::SteerAIHeliFleeingPlayer(CAutomobile *pHeli)
{
	float angle = CGeneral::GetATanOfXY(
		FindPlayerCoors().x - pHeli->GetPosition().x, FindPlayerCoors().y - pHeli->GetPosition().y);
	SteerAIHeliToHeading(pHeli, false, angle + PI, 1000.0f);
}
