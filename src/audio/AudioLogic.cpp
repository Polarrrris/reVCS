// cAudioManager: what the single things of the game sound like: start and end, entities, vehicles, pedestrians and
// what they say, player, explosions, fires, script objects, weather, front end, garages, escalators, mission audio
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "tinyxml.h"
#include "audiomanager.h"
#include "audioscriptobject.h"
#include "musicmanager.h"
#include "sampman.h"
#include "dmaudio.h"
#include "camera.h"
#include "fire.h"
#include "explosion.h"
#include "surface.h"
#include "escalator.h"
#include "garages.h"
#include "object.h"
#include "ZoneCull.h"
#include "projectileinfo.h"
#include "windmodifiers.h"
#include "watercannon.h"
#include "ped.h"
#include "playerinfo.h"
#include "timer.h"
#include "weather.h"
#include "world.h"
#include "modelinfo.h"
#include "basestring.h"
#include "messages.h"
#include "text.h"
#include "pools.h"
#include "preferences.h"
#include "game.h"
#include "pedtalk.h"
#include "netped.h"
#include "script.h"
#include "plane.h"
#include "newvehicles.h"

extern "C" void *memmove(void *dst, const void *src, size_t n);

// two sample numbers that no table has: a remainder of the comments of the player
enum { MISSION_AUDIO_PLAYER_COMMENT = 7, PLAYER_COMMENTS_START = 99998, PLAYER_COMMENTS_END = 99999 };

struct tPedCommentQuads {
	uint128 q[3];
}; // tPedComment is copied in units of 16 bytes

#define FIRST_COMMENT m_aPedCommentQueue[m_nActiveQueue][m_aPedCommentOrderList[m_nActiveQueue][0]]
#define Clamp2(v, center, radius) ((v) > (center) ? Min(v, (center) + (radius)) : Max(v, (center) - (radius)))

// 0x4CDB00, SampMan.cpp; first sample of each bank, name ours
extern uint32 gBankStartSample[] PC_NAME("BankStartOffset");

#define EVENT m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i]
#define EVENTVOL m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i]
#define PLANE_POS(plane) (CPlane::mspInst->PlanePathPosition[(plane)->m_nPlaneId])

struct tVolumePoint {
	float speed, volume;
};

extern int32 gMissionAudioKeep[MISSION_AUDIO_SLOTS];

inline bool
IsInWater(CPed *ped)
{
	return ped->bIsInWater;
} // probably an accessor of CPhysical

static inline bool
DoorFree(const CDoor &door)
{
	return door.m_nDoorState == DOORST_OPEN || door.m_nDoorState == DOORST_CLOSED;
}
static inline float
UpTilt(const CVector &a, const CVector &b)
{
	float d = a.x * b.x + a.y * b.y;
	if (d < b.z)
		d = -d;
	return d;
}
static inline CPed *
GetDriver(CVehicle *veh)
{
	return veh->pDriver;
} // to become a member of CVehicle
// CVehicle needs a GetModelIndex that returns uint32 (work/trees/vehicles has it)
static inline uint32
MODEL(CVehicle *veh)
{
	return veh->m_modelIndex;
}

static const struct {
	int32 m_nIdle, m_nRev;
} aEngineSamples[] = {
	// 0x4A9538, index is the sample bank - 4
	{ SFX_CAR_IDLE_PONTIAC, SFX_CAR_REV_PONTIAC },
	{ SFX_CAR_IDLE_PORSCHE, SFX_CAR_REV_PORSCHE },
	{ SFX_CAR_IDLE_SPIDER, SFX_CAR_REV_SPIDER },
	{ SFX_CAR_IDLE_MERC, SFX_CAR_REV_MERC },
	{ SFX_CAR_IDLE_TRUCK, SFX_CAR_REV_TRUCK },
	{ SFX_CAR_IDLE_HOTROD, SFX_CAR_REV_HOTROD },
	{ SFX_CAR_IDLE_COBRA, SFX_CAR_REV_COBRA },
	{ SFX_CAR_IDLE_PONTIAC, SFX_CAR_REV_PONTIAC },
	{ SFX_CAR_IDLE_MERC, SFX_CAR_REV_MERC },
	{ SFX_CAR_IDLE_PATHFINDER, SFX_CAR_REV_PATHFINDER },
	{ SFX_CAR_IDLE_MERC, SFX_CAR_REV_MERC },
	{ SFX_CAR_IDLE_GOLF_CART, SFX_CAR_REV_GOLF_CART },
	{ SFX_CAR_IDLE_GOLF_CART, SFX_CAR_REV_GOLF_CART },
	{ SFX_CAR_IDLE_GOLF_CART, SFX_CAR_REV_GOLF_CART },
	{ SFX_CAR_IDLE_GOLF_CART, SFX_CAR_REV_GOLF_CART },
	{ SFX_CAR_IDLE_GOLF_CART, SFX_CAR_REV_GOLF_CART },
	{ SFX_CAR_IDLE_VTWIN, SFX_CAR_REV_VTWIN },
	{ SFX_MOPED_IDLE, SFX_MOPED_REV },
	{ SFX_CAR_IDLE_HONDA250, SFX_CAR_REV_HONDA250 },
	{ SFX_CAR_IDLE_SPORTS_BIKE, SFX_CAR_REV_SPORTS_BIKE },
	{ SFX_CAR_IDLE_UNUSED, SFX_CAR_REV_HOVERCRAFT },
	{ SFX_CAR_IDLE_STREET_BIKE, SFX_CAR_REV_STREET_BIKE },
	{ SFX_CAR_IDLE_UNUSED, SFX_CAR_REV_UNUSED },
	{ SFX_CAR_IDLE_UNUSED, SFX_CAR_REV_UNUSED },
};
static uint32 freqFrontPrev = 14287; // 486568
static uint32 freqPropellerPrev = 7143;
static uint32 freqSkimmerPrev = 14287;
static uint32 prevFreqHeli = 22050; // 486574
// 486578, names ours
static float fPlaneMinVol = 70.0f, fPlaneMaxVol = 140.0f, fPlaneMinFreq = 0.8f, fPlaneMaxFreq = 1.15f,
			 fPlaneTiltFreq = 0.15f;
static bool8 bPlayerJustEnteredCar = FALSE; // 48658C
static int16 LastAccel = 0; // 48658E
static uint8 CurrentPretendGear = 1;
static int32 GearFreqAdj[] = { 6000, 6000, 3400, 1200, 0, -1000 }; // 486598
static bool8 bLostTractionLastFrame = FALSE;
static bool8 bHandbrakeOnLastFrame = FALSE;
static uint32 nCruising = 0; // 4865B4
static bool8 bAccelSampleStopped = TRUE;

void
cAudioManager::PostInitialiseGameSpecificSetup()
{
	m_nFireAudioEntity = CreateEntity(AUDIOTYPE_FIRE, &gFireManager);
	if (m_nFireAudioEntity >= 0)
		SetEntityStatus(m_nFireAudioEntity, TRUE);
	m_nCollisionEntity = CreateEntity(AUDIOTYPE_COLLISION, (void *)1);
	if (m_nCollisionEntity >= 0)
		SetEntityStatus(m_nCollisionEntity, TRUE);
	m_nFrontEndEntity = CreateEntity(AUDIOTYPE_FRONTEND, (void *)1);
	if (m_nFrontEndEntity >= 0)
		SetEntityStatus(m_nFrontEndEntity, TRUE);
	m_nProjectileEntity = CreateEntity(AUDIOTYPE_PROJECTILE, (void *)1);
	if (m_nProjectileEntity >= 0)
		SetEntityStatus(m_nProjectileEntity, TRUE);
	m_nWaterCannonEntity = CreateEntity(AUDIOTYPE_WATERCANNON, (void *)1);
	if (m_nWaterCannonEntity >= 0)
		SetEntityStatus(m_nWaterCannonEntity, TRUE);
	m_nPoliceChannelEntity = CreateEntity(AUDIOTYPE_POLICERADIO, (void *)1);
	if (m_nPoliceChannelEntity >= 0)
		SetEntityStatus(m_nPoliceChannelEntity, TRUE);
	m_nEscalatorEntity = CreateEntity(AUDIOTYPE_ESCALATOR, (void *)1);
	if (m_nEscalatorEntity >= 0)
		SetEntityStatus(m_nEscalatorEntity, TRUE);
	m_nBridgeEntity = CreateEntity(AUDIOTYPE_BRIDGE, (void *)1);
	if (m_nBridgeEntity >= 0)
		SetEntityStatus(m_nBridgeEntity, TRUE);
	for (int32 i = 0; i < MISSION_AUDIO_SLOTS; i++) {
		m_nMissionAudioSampleIndex[i] = NO_SAMPLE;
		m_nMissionAudioLoadingStatus[i] = LOADING_STATUS_NOT_LOADED;
		m_nMissionAudioPlayStatus[i] = PLAY_STATUS_STOPPED;
		m_bIsMissionAudioPlaying[i] = FALSE;
		m_bIsMissionAudioAllowedToPlay[i] = FALSE;
		m_bIsMissionAudio2D[i] = TRUE;
		m_nMissionAudioFramesToPlay[i] = 0;
		m_bIsMissionAudioPhoneCall[i] = FALSE;
		m_nMissionAudioChannel[i] = 0;
		m_nGlobalSfxVolumeMultiplier = MAX_VOLUME;
	}
	ResetAudioLogicTimers(CTimer::m_snTimeInMilliseconds);
	m_bIsPlayerShutUp = FALSE;
	m_nPlayerMood = 0;
	m_nPlayerMoodTimer = 0;
}

void
cAudioManager::PreTerminateGameSpecificShutdown()
{
	if (m_nBridgeEntity >= 0) {
		DestroyEntity(m_nBridgeEntity);
		m_nBridgeEntity = AEHANDLE_NONE;
	}
	if (m_nEscalatorEntity >= 0) {
		DestroyEntity(m_nEscalatorEntity);
		m_nEscalatorEntity = AEHANDLE_NONE;
	}
	if (m_nPoliceChannelEntity >= 0) {
		DestroyEntity(m_nPoliceChannelEntity);
		m_nPoliceChannelEntity = AEHANDLE_NONE;
	}
	if (m_nWaterCannonEntity >= 0) {
		DestroyEntity(m_nWaterCannonEntity);
		m_nWaterCannonEntity = AEHANDLE_NONE;
	}
	if (m_nFireAudioEntity >= 0) {
		DestroyEntity(m_nFireAudioEntity);
		m_nFireAudioEntity = AEHANDLE_NONE;
	}
	if (m_nCollisionEntity >= 0) {
		DestroyEntity(m_nCollisionEntity);
		m_nCollisionEntity = AEHANDLE_NONE;
	}
	if (m_nFrontEndEntity >= 0) {
		DestroyEntity(m_nFrontEndEntity);
		m_nFrontEndEntity = AEHANDLE_NONE;
	}
	if (m_nProjectileEntity >= 0) {
		DestroyEntity(m_nProjectileEntity);
		m_nProjectileEntity = AEHANDLE_NONE;
	}
}

void
cAudioManager::PostTerminateGameSpecificShutdown()
{
}

void
cAudioManager::ResetAudioLogicTimers(uint32 timer)
{
	for (uint32 i = 0; i < m_nAudioEntitiesCount; i++) {
		if (m_asAudioEntities[m_aAudioEntityOrderList[i]].m_nType == AUDIOTYPE_PHYSICAL) {
			CPed *ped = (CPed *)m_asAudioEntities[m_aAudioEntityOrderList[i]].m_pEntity;
			if (ped->IsPed()) {
				ped->m_speech.m_lastSoundStart = timer;
				ped->m_speech.m_soundStart = timer + m_anRandomTable[0] % 3000;
			}
		}
	}
	for (int16 i = 0; i < MISSION_AUDIO_SLOTS; i++)
		ClearMissionAudio(i);
	if (m_bIsSurround)
		SampleManager.StopChannel(18);
	else
		SampleManager.StopChannel(CHANNEL_POLICE_RADIO);
}

float
cAudioManager::GetDistanceSquared(const CVector &v)
{
	CVector c;
	c = v - TheCamera.GetPosition();
	float z = c.z * 0.65f;
	return SQR(c.x) + SQR(c.y) + z * z;
}

void
cAudioManager::CalculateDistance(uint8 &distCalculated, float dist)
{
	if (!distCalculated) {
		m_sQueueSample.m_fDistance = Sqrt(dist);
		distCalculated = TRUE;
	}
}

CVehicle *
cAudioManager::FindVehicleOfPlayer()
{
	CVehicle *veh = FindPlayerVehicle();
	CPlayerPed *ped = FindPlayerPed();
	if (!veh && ped) {
		if (ped->m_attachedTo)
			veh = ped->m_attachedTo->IsVehicle() ? (CVehicle *)ped->m_attachedTo : nil;
	}
	return veh;
}

void
cAudioManager::ProcessSpecial()
{
	bool8 bEngineBankInUse = FALSE;
	if (m_bIsPaused) {
		if (!m_bWasPaused) {
			if (!SampleManager.IsSampleBankLoaded(SFX_BANK_FRONT_END_MENU))
				SampleManager.LoadSampleBank(SFX_BANK_FRONT_END_MENU);
		} else {
			int32 loaded = SampleManager.IsSampleBankLoaded(SFX_BANK_FRONT_END_MENU);
			if (loaded != -1) {
				if (loaded == 0)
					SampleManager.LoadSampleBank(SFX_BANK_FRONT_END_MENU);
			}
		}
		return;
	}
	ProcessPlayerMood();
	CVehicle *remoteVehicle = CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle;
	CPlayerPed *playerPed = FindPlayerPed();
	if (!playerPed)
		return;
	if (playerPed->m_audioEntityId >= 0 && m_asAudioEntities[playerPed->m_audioEntityId].m_bIsUsed) {
		if (playerPed->m_nPedState == PED_ENTER_CAR || playerPed->m_nPedState == PED_CARJACK ||
			playerPed->InVehicle() || remoteVehicle) {
			tVehicleSampleData *data;
			if (remoteVehicle)
				data = GetVehicleSampleData(remoteVehicle->m_modelIndex);
			else {
				if (!playerPed->m_pMyVehicle)
					return;
				data = GetVehicleSampleData(playerPed->m_pMyVehicle->m_modelIndex);
			}
			int32 loaded = SampleManager.IsSampleBankLoaded(data->m_nBank);
			if (loaded == -1)
				;
			else if (loaded == 0) {
				for (uint32 i = 0; i < m_nActiveSamples; i++) {
					if (m_asActiveSamples[i].m_bIsBeingPlayed &&
						m_asActiveSamples[i].m_nBankIndex == SFX_BANK_CAR_CHAINSAW) {
						bEngineBankInUse = TRUE;
						break;
					}
				}
				if (!bEngineBankInUse) {
					if (remoteVehicle)
						SampleManager.LoadSampleBank(data->m_nBank);
					else if (playerPed->m_pMyVehicle->IsVehicle()) {
						switch (playerPed->m_pMyVehicle->m_vehType) {
						case VEHICLE_TYPE_CAR: SampleManager.LoadSampleBank(data->m_nBank); break;
						case VEHICLE_TYPE_BOAT: SampleManager.LoadSampleBank(data->m_nBank); break;
						case VEHICLE_TYPE_HELI: SampleManager.LoadSampleBank(data->m_nBank); break;
						case VEHICLE_TYPE_BIKE: SampleManager.LoadSampleBank(data->m_nBank); break;
						case VEHICLE_TYPE_QUAD: SampleManager.LoadSampleBank(data->m_nBank); break;
						}
					}
				}
			}
		} else {
			if (m_bIsSurround)
				SampleManager.StopChannel(21);
			else
				SampleManager.StopChannel(CHANNEL_PLAYER_VEHICLE_ENGINE);
		}
	}
	if (!playerPed->InVehicle()) {
		uint8 bank;
		switch (playerPed->m_nSurfaceTouched) {
		case SURFACE_GRASS: bank = SFX_BANK_FOOTSTEPS_GRASS; break;
		case SURFACE_SAND:
		case SURFACE_SAND_BEACH: bank = SFX_BANK_FOOTSTEPS_SAND; break;
		case SURFACE_GRAVEL:
		case SURFACE_MUD_DRY: bank = SFX_BANK_FOOTSTEPS_GRAVEL; break;
		case SURFACE_WOOD_CRATES:
		case SURFACE_WOOD_BENCH:
		case SURFACE_WOOD_SOLID: bank = SFX_BANK_FOOTSTEPS_WOOD; break;
		case SURFACE_CAR:
		case SURFACE_GARAGE_DOOR:
		case SURFACE_CAR_PANEL:
		case SURFACE_THICK_METAL_PLATE:
		case SURFACE_SCAFFOLD_POLE:
		case SURFACE_LAMP_POST:
		case SURFACE_FIRE_HYDRANT:
		case SURFACE_GIRDER:
		case SURFACE_METAL_CHAIN_FENCE:
		case SURFACE_CONTAINER:
		case SURFACE_NEWS_VENDOR: bank = SFX_BANK_FOOTSTEPS_METAL; break;
		case SURFACE_WATER: bank = SFX_BANK_FOOTSTEPS_WATER; break;
		default: bank = 0; break;
		}
		if (bank != 0 && m_nPlayerFootstepBank != bank) {
			if (LoadBankIfNecessary(bank))
				m_nPlayerFootstepBank = bank;
		}
	}
}

void
cAudioManager::ProcessEntity(int32 id)
{
	if (m_asAudioEntities[id].m_bStatus) {
		m_sQueueSample.m_nEntityIndex = id;
		switch (m_asAudioEntities[id].m_nType) {
		case AUDIOTYPE_PHYSICAL:
			if (!m_bIsPaused)
				ProcessPhysical(id);
			break;
		case AUDIOTYPE_EXPLOSION:
			if (!m_bIsPaused)
				ProcessExplosions(id);
			break;
		case AUDIOTYPE_FIRE:
			if (!m_bIsPaused)
				ProcessFires(id);
			break;
		case AUDIOTYPE_SCRIPTOBJECT:
			if (!m_bIsPaused)
				ProcessScriptObject(id);
			break;
		case AUDIOTYPE_WEATHER:
			if (!m_bIsPaused) {
				if (CGame::currArea == AREA_MAIN_MAP || CGame::currArea == AREA_EVERYWHERE)
					ProcessWeather(id);
			}
			break;
		case AUDIOTYPE_FRONTEND: ProcessFrontEnd(); break;
		case AUDIOTYPE_PROJECTILE:
			if (!m_bIsPaused)
				ProcessProjectiles();
			break;
		case AUDIOTYPE_ESCALATOR:
			if (!m_bIsPaused)
				ProcessEscalators();
			break;
		case AUDIOTYPE_GARAGE:
			if (!m_bIsPaused)
				ProcessGarages();
			break;
		case AUDIOTYPE_FIREHYDRANT:
			if (!m_bIsPaused)
				ProcessFireHydrant();
			break;
		case AUDIOTYPE_WATERCANNON:
			if (!m_bIsPaused)
				ProcessWaterCannon(id);
			break;
		case AUDIOTYPE_COLLISION: break;
		}
	}
}

void
cAudioManager::ProcessPhysical(int32 id)
{
	CPhysical *entity = (CPhysical *)m_asAudioEntities[id].m_pEntity;
	if (entity) {
		switch ((int32)entity->GetType()) {
		case ENTITY_TYPE_VEHICLE: ProcessVehicle((CVehicle *)entity); break;
		case ENTITY_TYPE_PED: ProcessPed(entity); break;
		case ENTITY_TYPE_7: // new in VCS
			if (entity->bIsNetVehicle)
				ProcessNetVehicle(entity);
			else
				ProcessNetPed(entity);
			break;
		}
	}
}

void
cAudioManager::ProcessVehicle(CPhysical *phys)
{
	cVehicleParams params;
	CVehicle *veh = (CVehicle *)phys;
	if (FindVehicleOfPlayer() != veh) {
		switch (CGame::currArea) {
		case AREA_MAIN_MAP:
		case AREA_MANSION:
		case AREA_MALL:
		case AREA_EVERYWHERE:
		case AREA_DIRT:
		case AREA_BLOOD:
		case AREA_OVALRING: break;
		default: return;
		}
	}
	m_sQueueSample.m_vecPos = veh->GetPosition();
	params.m_bDistanceCalculated = FALSE;
	params.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
	params.m_pVehicle = veh;
	if (veh->pHandling)
		params.m_pTransmission = &veh->pHandling->Transmission;
	else
		params.m_pTransmission = nil;
	params.m_nIndex = veh->m_modelIndex - 170;
	if (params.m_pVehicle->GetStatus() == STATUS_SIMPLE)
		params.m_fVelocityChange = params.m_pVehicle->AutoPilot.m_fMaxTrafficSpeed * 0.02f;
	else
		params.m_fVelocityChange = DotProduct(params.m_pVehicle->GetMoveSpeed(), params.m_pVehicle->GetForward());
	params.m_VehicleType = params.m_pVehicle->m_vehType;
	params.m_fWheelspinShake = params.m_pVehicle->m_fWheelspinShake;
	if (CGame::currArea == AREA_MALL && FindVehicleOfPlayer() != params.m_pVehicle) {
		ProcessVehicleOneShots(params);
		ProcessVehicleSirenOrAlarm(params);
		ProcessEngineDamage(params);
		return;
	}
	switch (params.m_VehicleType) {
	case VEHICLE_TYPE_FERRY:
		ProcessFerryNoise(params);
		ProcessVehicleOneShots(params);
		break;
	case VEHICLE_TYPE_HELI:
		ProcessCarHeli(params);
		ProcessVehicleOneShots(params);
		break;
	case VEHICLE_TYPE_PLANE:
		switch (MODEL(veh)) {
		case MI_HOVERCR:
			ProcessModelPlane(params);
			ProcessVehicleHorn(params);
			ProcessEngineDamage(params);
			ProcessVehicleOnWater(params);
			ProcessVehicleOneShots(params);
			break;
		case MI_BIPLANE:
		case MI_SKIMMER:
			ProcessCarHeli(params);
			ProcessVehicleOneShots(params);
			ProcessEngineDamage(params);
			break;
		default:
			ProcessPlane(params);
			ProcessVehicleOneShots(params);
			ProcessVehicleFlatTyre(params);
			break;
		}
		break;
	case VEHICLE_TYPE_JETSKI:
		ProcessJetskiEngine(params);
		ProcessVehicleOneShots(params);
		break;
	case VEHICLE_TYPE_BOAT:
		if (params.m_pVehicle->m_modelIndex == MI_SKIMMER)
			ProcessCarHeli(params);
		else
			ProcessBoatEngine(params);
		ProcessBoatMovingOverWater(params);
		ProcessVehicleOneShots(params);
		ProcessEngineDamage(params);
		break;
	case VEHICLE_TYPE_BICYCLE:
		UpdateGasPedalAudio(params.m_pVehicle, params.m_VehicleType);
		ProcessVehicleSkidding(params);
		ProcessVehicleHorn(params);
		if (FindPlayerVehicle() == params.m_pVehicle)
			ProcessPlayersBicycle(params);
		else
			ProcessBicycle(params);
		((CBike *)veh)->m_fVelocityChangeForAudio = params.m_fVelocityChange;
		break;
	case VEHICLE_TYPE_BIKE:
		UpdateGasPedalAudio(params.m_pVehicle, params.m_VehicleType);
		if (ProcessVehicleRoadNoise(params)) {
			if (CWeather::WetRoads > 0.0f)
				ProcessWetRoadNoise(params);
			if (params.m_pVehicle->GetStatus() != STATUS_ABANDONED)
				ProcessVehicleSkidding(params);
			ProcessVehicleHorn(params);
			ProcessVehicleSirenOrAlarm(params);
			ProcessCarBombTick(params);
			ProcessEngineDamage(params);
			ProcessVehicleEngine(params);
			ProcessVehicleFlatTyre(params);
		}
		ProcessVehicleOneShots(params);
		((CBike *)veh)->m_fVelocityChangeForAudio = params.m_fVelocityChange;
		break;
	case VEHICLE_TYPE_CAR:
	case VEHICLE_TYPE_QUAD:
		UpdateGasPedalAudio(params.m_pVehicle, params.m_VehicleType);
		switch (MODEL(veh)) {
		case (uint32)MI_RCBANDIT:
		case (uint32)MI_RCBARON:
			ProcessModelVehicle(params);
			ProcessEngineDamage(params);
			break;
		case (uint32)MI_RCRAIDER:
		case (uint32)MI_RCGOBLIN:
			ProcessModelHeliVehicle(params);
			ProcessEngineDamage(params);
			break;
		default:
			switch (params.m_pVehicle->GetVehicleAppearance()) {
			case VEHICLE_APPEARANCE_HELI:
				ProcessCarHeli(params);
				ProcessVehicleFlatTyre(params);
				ProcessEngineDamage(params);
				break;
			case VEHICLE_APPEARANCE_BOAT:
			case VEHICLE_APPEARANCE_PLANE: break;
			default:
				if (veh->m_modelIndex == MI_FORKLIFT)
					ProcessFork(params);
				if (ProcessVehicleRoadNoise(params)) {
					ProcessReverseGear(params);
					if (CWeather::WetRoads > 0.0f)
						ProcessWetRoadNoise(params);
					ProcessVehicleSkidding(params);
					ProcessVehicleFlatTyre(params);
					ProcessVehicleHorn(params);
					ProcessVehicleSirenOrAlarm(params);
					if (UsesReverseWarning(params.m_nIndex))
						ProcessVehicleReverseWarning(params);
					if (HasAirBrakes(params.m_nIndex))
						ProcessAirBrakes(params);
					ProcessCarBombTick(params);
					ProcessVehicleEngine(params);
					ProcessEngineDamage(params);
					ProcessVehicleDoors(params);
				}
				break;
			}
			break;
		}
		ProcessVehicleOneShots(params);
		((CAutomobile *)veh)->m_fVelocityChangeForAudio = params.m_fVelocityChange;
		break;
	default: break;
	}
	ProcessRainOnVehicle(params);
}

bool
cAudioManager::ProcessCarHeli(cVehicleParams &params)
{
	int16 accelerateState, brakeState;
	uint32 freq;
	uint8 vol;
	CMatrix camMatrix;
	CVector backPropellerPos, vecPosOld;
	CBoat *boat = nil;
	CAirplane *plane = nil; // the Skimmer as boat and as plane
	CAutomobile *automobile = nil;
	float propellerSpeed, tilt, cameraAngle, volumeModifier;
	bool hunter = false;
	bool isSkimmerBankLoaded = false;
	if (params.m_fDistance < 250.0f * 250.0f) {
		if (FindPlayerVehicle() == params.m_pVehicle) {
			accelerateState = Pads[0].GetAccelerate();
			brakeState = Pads[0].GetBrake();
		} else {
			accelerateState = params.m_pVehicle->m_fGasPedal * 255.0f;
			brakeState = params.m_pVehicle->m_fBrakePedal * 255.0f;
		}
		camMatrix = TheCamera;
		float dot = DotProduct(params.m_pVehicle->GetForward(), camMatrix.GetForward());
		tilt = UpTilt(params.m_pVehicle->GetUp(), CVector(0.0f, 1.0f, 0.0f));
		cameraAngle = (dot + 1.0f) * 0.5f;
		if (params.m_pVehicle->m_modelIndex == MI_SKIMMER) {
			boat = (CBoat *)params.m_pVehicle;
			propellerSpeed = boat->m_fMovingSpeed * 50.0f / 11.0f;
			isSkimmerBankLoaded = SampleManager.IsSampleBankLoaded(SFX_BANK_PLANE_SEAPLANE) == LOADING_STATUS_LOADED;
		} else if (params.m_pVehicle->m_modelIndex == MI_BIPLANE) {
			plane = (CAirplane *)params.m_pVehicle;
			propellerSpeed = plane->m_fPropSpeed * 50.0f / 11.0f;
			isSkimmerBankLoaded = SampleManager.IsSampleBankLoaded(SFX_BANK_PLANE_SEAPLANE) == LOADING_STATUS_LOADED;
		} else if (params.m_VehicleType == VEHICLE_TYPE_HELI)
			propellerSpeed = ((CAutomobile *)params.m_pVehicle)->m_aWheelSpeed[1] * 50.0f / 11.0f;
		else {
			automobile = (CAutomobile *)params.m_pVehicle;
			propellerSpeed = automobile->m_aWheelSpeed[1] * 50.0f / 11.0f;
		}
		if (propellerSpeed == 0.0f)
			return true;
		if (propellerSpeed > 1.0f)
			propellerSpeed = 1.0f;
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		if (m_sQueueSample.m_fDistance < 40.0f) {
			if (m_sQueueSample.m_fDistance < 25.0f)
				vol = 0;
			else {
				float d = propellerSpeed * 75.0f / 15.0f;
				vol = (m_sQueueSample.m_fDistance - 25.0f) * d;
			}
		} else
			vol = propellerSpeed * 75.0f;
		if (vol > 0) {
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 250.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 88;
				if (boat || plane) {
					m_sQueueSample.m_nSampleIndex = SFX_SEAPLANE_PRO1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					if (accelerateState > 0 || brakeState > 0) {
						m_sQueueSample.m_nFrequency = 4600;
						float mult = Max(accelerateState, brakeState) / 255 * 563.0f;
						m_sQueueSample.m_nFrequency += MinV<uint32>(563, tilt * mult);
					} else {
						uint32 lim = 949;
						m_sQueueSample.m_nFrequency = 3651;
						m_sQueueSample.m_nFrequency += Min<uint32>(949, tilt * 949.0f);
					}
				} else {
					m_sQueueSample.m_nSampleIndex = SFX_HELI_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_HELI_1);
				}
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_fSpeedMultiplier = 6.0f;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_bReflections = FALSE;
				m_sQueueSample.m_MaxDistance = 250.0f;
				m_sQueueSample.m_nFramesToPlay = 5;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		if (automobile)
			automobile->GetComponentWorldPosition(19, backPropellerPos);
		else if (params.m_VehicleType == VEHICLE_TYPE_HELI)
			*params.m_pVehicle *CVector(0.0f, -10.0f, 0.0f);
		else
			backPropellerPos = m_sQueueSample.m_vecPos;
		if (params.m_fDistance < 140.0f * 140.0f) {
			if (propellerSpeed < 0.4f)
				volumeModifier = 0.0f;
			else
				volumeModifier = (propellerSpeed - 0.4f) / 0.6f;
			if (!boat && !plane) {
				freq = MinV<uint32>(1300, tilt * 7000.0f);
				if (FindPlayerVehicle() == params.m_pVehicle && (accelerateState > 0 || brakeState > 0) && freq < 1300)
					freq = 1300;
				if (MODEL(params.m_pVehicle) == MI_HUNTER) {
					hunter = true;
					if (SampleManager.IsSampleBankLoaded(SFX_BANK_HELI_APACHE) != true) {
						CPlayerPed *ped = FindPlayerPed();
						if (ped && ped->m_nPedState != PED_ENTER_CAR && ped->m_nPedState != PED_CARJACK &&
							!ped->InVehicle())
							SampleManager.LoadSampleBank(SFX_BANK_HELI_APACHE);
						return true;
					}
				}
			}
			vol = (1.0f - cameraAngle) * volumeModifier * 127.0f;
			if (boat || plane) {
				if (accelerateState > 0 || brakeState > 0) {
					m_sQueueSample.m_nFrequency = 18000;
					float mult = Max(accelerateState, brakeState) / 255 * 2204.0f;
					m_sQueueSample.m_nFrequency += MinV<uint32>(2204, tilt * mult);
				} else {
					m_sQueueSample.m_nFrequency = 14287;
					uint32 lim = 3713;
					m_sQueueSample.m_nFrequency += MinV<uint32>(lim, tilt * 3713.0f);
				}
				if (propellerSpeed < 1.0f)
					m_sQueueSample.m_nFrequency =
						(m_sQueueSample.m_nFrequency >> 1) + (m_sQueueSample.m_nFrequency >> 1) * propellerSpeed;
				if (m_sQueueSample.m_nFrequency >= freqFrontPrev)
					m_sQueueSample.m_nFrequency = Min(m_sQueueSample.m_nFrequency, freqFrontPrev + 197);
				else
					m_sQueueSample.m_nFrequency = Max(m_sQueueSample.m_nFrequency, freqFrontPrev - 197);
				freqFrontPrev = m_sQueueSample.m_nFrequency;
			}
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 140.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 3;
				if (hunter) {
					m_sQueueSample.m_nSampleIndex = SFX_HELI_APACHE_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_HELI_APACHE;
					{
						uint32 f = volumeModifier * 16000.0f;
						f += 16000;
						f += freq;
						m_sQueueSample.m_nFrequency = f;
					}
				} else if (boat || plane) {
					if (isSkimmerBankLoaded) {
						m_sQueueSample.m_nSampleIndex = SFX_SKIMMER_PRO2;
						m_sQueueSample.m_nBankIndex = SFX_BANK_PLANE_SEAPLANE;
					} else
						m_sQueueSample.m_nVolume = 0;
				} else {
					m_sQueueSample.m_nSampleIndex = SFX_CAR_HELI_MAI;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					{
						uint32 f = (uint32)(volumeModifier * 16000.0f) + 16000;
						m_sQueueSample.m_nFrequency = f + freq;
					}
				}
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 0;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_fSpeedMultiplier = 6.0f;
					m_sQueueSample.m_MaxDistance = 140.0f;
					m_sQueueSample.m_nFramesToPlay = 5;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
			if (!boat && !plane && params.m_VehicleType != VEHICLE_TYPE_HELI && m_sQueueSample.m_fDistance < 30.0f &&
				automobile->bEngineOn && propellerSpeed < 1.0f) {
				vol = (1.0f - propellerSpeed * 0.5f) * 70.0f;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 30.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					if (hunter) {
						m_sQueueSample.m_nSampleIndex = SFX_HELI_APACHE_3;
						m_sQueueSample.m_nBankIndex = SFX_BANK_HELI_APACHE;
						m_sQueueSample.m_nFrequency = (uint32)(propellerSpeed * 3000.0f) + 30000;
					} else {
						m_sQueueSample.m_nSampleIndex = SFX_CAR_HELI_STA;
						m_sQueueSample.m_nBankIndex = SFX_BANK_0;
						m_sQueueSample.m_nFrequency = (uint32)(propellerSpeed * 3000.0f) + 6000;
					}
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_nCounter = 12;
					m_sQueueSample.m_nPriority = 1;
					m_sQueueSample.m_fSpeedMultiplier = 6.0f;
					m_sQueueSample.m_MaxDistance = 30.0f;
					m_sQueueSample.m_nFramesToPlay = 30;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
			vol = (cameraAngle * 0.5f + 0.5f) * volumeModifier * 127.0f;
			if (boat || plane) {
				if (accelerateState > 0 || brakeState > 0) {
					m_sQueueSample.m_nFrequency = 9000;
					float mult = Max(accelerateState, brakeState) / 255 * 1102.0f;
					m_sQueueSample.m_nFrequency += MinV<uint32>(1102, tilt * mult);
				} else {
					m_sQueueSample.m_nFrequency = 7143;
					uint32 lim = 1857;
					m_sQueueSample.m_nFrequency += Min<uint32>(1857, tilt * 1857.0f);
				}
				if (propellerSpeed < 1.0f)
					m_sQueueSample.m_nFrequency =
						(m_sQueueSample.m_nFrequency >> 1) + (m_sQueueSample.m_nFrequency >> 1) * propellerSpeed;
				if (m_sQueueSample.m_nFrequency >= freqPropellerPrev)
					m_sQueueSample.m_nFrequency = Min(m_sQueueSample.m_nFrequency, freqPropellerPrev + 98);
				else
					m_sQueueSample.m_nFrequency = Max(m_sQueueSample.m_nFrequency, freqPropellerPrev - 98);
				freqPropellerPrev = m_sQueueSample.m_nFrequency;
			}
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 140.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 1;
				if (hunter) {
					m_sQueueSample.m_nSampleIndex = SFX_HELI_APACHE_2;
					m_sQueueSample.m_nBankIndex = SFX_BANK_HELI_APACHE;
					m_sQueueSample.m_nFrequency = (uint32)(volumeModifier * 16000.0f) + 16000;
					m_sQueueSample.m_nFrequency += freq;
				} else if (boat || plane) {
					m_sQueueSample.m_nSampleIndex = SFX_SEAPLANE_PRO2;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				} else {
					m_sQueueSample.m_nSampleIndex = SFX_CAR_HELI_MAI2;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					{
						uint32 f = volumeModifier * 16000.0f;
						f += 16000;
						f += freq;
						m_sQueueSample.m_nFrequency = f;
					}
				}
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_fSpeedMultiplier = 6.0f;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_bReflections = FALSE;
				m_sQueueSample.m_MaxDistance = 140.0f;
				m_sQueueSample.m_nFramesToPlay = 5;
				AudioManager.AddSampleToRequestedQueue();
			}
			if (boat || plane) {
				if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FIXED &&
					m_sQueueSample.m_fDistance < 20.0f && propellerSpeed > 0.0f) {
					vol = propellerSpeed * 100.0f;
					m_sQueueSample.m_nVolume = ComputeVolume(vol, 20.0f, m_sQueueSample.m_fDistance);
					if (accelerateState > 0 || brakeState > 0) {
						m_sQueueSample.m_nFrequency = 18000;
						float mult = Max(accelerateState, brakeState) / 255 * 2204.0f;
						m_sQueueSample.m_nFrequency += MinV<uint32>(2204, tilt * mult);
					} else {
						uint32 lim = 3713;
						m_sQueueSample.m_nFrequency = 14287;
						m_sQueueSample.m_nFrequency += Min<uint32>(3713, tilt * 3713.0f);
					}
					if (propellerSpeed < 1.0f)
						m_sQueueSample.m_nFrequency =
							(m_sQueueSample.m_nFrequency >> 1) + (m_sQueueSample.m_nFrequency >> 1) * propellerSpeed;
					if (m_sQueueSample.m_nFrequency >= freqSkimmerPrev)
						m_sQueueSample.m_nFrequency = Min(m_sQueueSample.m_nFrequency, freqSkimmerPrev + 197);
					else
						m_sQueueSample.m_nFrequency = Max(m_sQueueSample.m_nFrequency, freqSkimmerPrev - 197);
					freqSkimmerPrev = m_sQueueSample.m_nFrequency;
					if (m_sQueueSample.m_nVolume > 0 && isSkimmerBankLoaded) {
						m_sQueueSample.m_nSampleIndex = SFX_SKIMMER_PRO3;
						m_sQueueSample.m_nBankIndex = SFX_BANK_PLANE_SEAPLANE;
						m_sQueueSample.m_nCounter = 12;
						m_sQueueSample.m_bIs2D = FALSE;
						m_sQueueSample.m_nPriority = 3;
						m_sQueueSample.m_fSpeedMultiplier = 5.0f;
						m_sQueueSample.m_MaxDistance = 20.0f;
						m_sQueueSample.m_nLoopCount = 0;
						m_sQueueSample.m_bStatic = FALSE;
						m_sQueueSample.m_nFramesToPlay = 7;
						m_sQueueSample.m_bReflections = FALSE;
						AudioManager.AddSampleToRequestedQueue();
					}
				}
			} else {
				float distanceOld = params.m_fDistance;
				vecPosOld = m_sQueueSample.m_vecPos;
				bool8 distanceCalculatedOld = params.m_bDistanceCalculated;
				m_sQueueSample.m_vecPos = backPropellerPos;
				params.m_bDistanceCalculated = FALSE;
				params.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
				m_sQueueSample.m_vecPos = vecPosOld;
				params.m_bDistanceCalculated = distanceCalculatedOld;
				params.m_fDistance = distanceOld;
			}
		}
		return true;
	}
	return false;
}

void
cAudioManager::ProcessRainOnVehicle(cVehicleParams &params)
{
	if (params.m_fDistance < 22.0f * 22.0f && CWeather::Rain > 0.01f &&
		(!CCullZones::CamNoRain() || !CCullZones::PlayerNoRain())) {
		params.m_pVehicle->m_bRainAudioCounter++;
		if (params.m_pVehicle->m_bRainAudioCounter > 1) {
			params.m_pVehicle->m_bRainAudioCounter = 0;
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			uint8 vol = CWeather::Rain * 30.0f;
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 22.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = params.m_pVehicle->m_bRainSamplesCounter++;
				if (params.m_pVehicle->m_bRainSamplesCounter > 4)
					params.m_pVehicle->m_bRainSamplesCounter = 68;
				m_sQueueSample.m_nSampleIndex = (m_anRandomTable[1] & 3) + SFX_CAR_RAIN_1;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 9;
				m_sQueueSample.m_nFrequency = m_anRandomTable[1] % 4000 + 28000;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 22.0f;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
	}
}

bool
cAudioManager::ProcessReverseGear(cVehicleParams &params)
{
	float modificator;
	if (params.m_fDistance < 30.0f * 30.0f) {
		if (MODEL(params.m_pVehicle) == MI_CADDY_VC)
			return true;
		if (params.m_pVehicle->bEngineOn &&
			(params.m_pVehicle->m_fGasPedal < 0.0f || params.m_pVehicle->m_nCurrentGear == 0)) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			CAutomobile *automobile = (CAutomobile *)params.m_pVehicle;
			if (automobile->m_nDriveWheelsOnGround > 0) {
				float maxVelocity = params.m_pTransmission->fMaxReverseVelocity;
				modificator = params.m_fVelocityChange / maxVelocity;
			} else {
				if (automobile->m_nDriveWheelsOnGroundPrev > 0)
					automobile->m_fGasPedalAudio *= 0.4f;
				modificator = automobile->m_fGasPedalAudio;
			}
			if (modificator < 0.0f)
				modificator = -modificator;
			uint8 vol = modificator * 24.0f;
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 30.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				if (params.m_pVehicle->m_fGasPedal < 0.0f) {
					m_sQueueSample.m_nCounter = 61;
					m_sQueueSample.m_nSampleIndex = SFX_REVERSE_GEAR;
				} else {
					m_sQueueSample.m_nCounter = 62;
					m_sQueueSample.m_nSampleIndex = SFX_REVERSE_GEAR_2;
				}
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_nFrequency = (uint32)(modificator * 6000.0f) + 7000;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_fSpeedMultiplier = 3.0f;
				m_sQueueSample.m_MaxDistance = 30.0f;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 5;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

void
cAudioManager::ProcessModelHeliVehicle(cVehicleParams &params)
{
	bool isPlayerVeh;
	uint16 accelerateState, brakeState;
	uint32 freq;
	if (params.m_fDistance < 35.0f * 35.0f) {
		if (SampleManager.IsSampleBankLoaded(SFX_BANK_RC_HELI) != LOADING_STATUS_LOADED)
			return;
		if (FindPlayerVehicle() == params.m_pVehicle)
			isPlayerVeh = true;
		else if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle != nil)
			isPlayerVeh = true;
		else
			isPlayerVeh = false;
		if (isPlayerVeh) {
			accelerateState = Pads[0].GetAccelerate();
			brakeState = Pads[0].GetBrake();
			int16 gunUpDown = Pads[0].GetCarGunUpDown();
			if (gunUpDown < 0)
				gunUpDown = -gunUpDown;
			accelerateState = MaxV<int32>(accelerateState, gunUpDown * 2);
		} else {
			accelerateState = params.m_pVehicle->m_fGasPedal * 255.0f;
			brakeState = params.m_pVehicle->m_fBrakePedal * 255.0f;
		}
		freq = 5 * Max(accelerateState, brakeState) + 22050;
		if (isPlayerVeh) {
			if (freq > prevFreqHeli)
				freq = Min(freq, prevFreqHeli + 30);
			else
				freq = Max(freq, prevFreqHeli - 30);
		}
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume = ComputeVolume(70, 35.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 2;
			m_sQueueSample.m_nSampleIndex = SFX_CAR_RC_HELI;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_MaxDistance = 35.0f;
			m_sQueueSample.m_nBankIndex = SFX_BANK_RC_HELI;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_nFrequency = freq;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_nFramesToPlay = 4;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		if (isPlayerVeh)
			prevFreqHeli = freq;
	}
}

static float fAudioWheelSpinLimit = 1.0f; // 4865BC (another variable of this name is at 48A18C)
static uint32 nWheelSpinFreq = 2500; // 4865C0
static uint32 nBikeLeanFreq = 5000; // 4865C4
bool8 HornPattern[8][44] = {
	// 0x4865C8
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
		0, 0, 0, 0, 0, 0 },
	{ 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 0, 0 },
	{ 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 0, 0 },
	{ 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
		1, 1, 1, 1, 0, 0 },
	{ 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0 },
	{ 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 1, 1,
		1, 1, 1, 1, 0, 0 },
	{ 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		1, 1, 1, 1, 0, 0 },
};

static float fPlaneVolRange = fPlaneMaxVol - fPlaneMinVol; // 4E71B4
static float fPlaneFreqRange = fPlaneMaxFreq - fPlaneMinFreq; // 4E71B8

// The RC plane: volume and frequency follow the propeller and the tilt
void
cAudioManager::ProcessModelPlane(cVehicleParams &params)
{
	CPad *pad = CPad::GetPad(0);
	if (params.m_fDistance < 50.0f * 50.0f) {
		CAirplane *plane = (CAirplane *)params.m_pVehicle;
		if (plane->GetStatus() != STATUS_WRECKED) {
			float tilt = MaxF(MinF(Abs(plane->m_fYawInput / 1.5f), 1.0f), 0.0f);
			int16 accelerate, brake;
			if (FindPlayerVehicle() == params.m_pVehicle) {
				if (params.m_fVelocityChange < 0.001f) {
					brake = 0;
					accelerate = pad->GetAccelerate() - pad->GetBrake();
				} else {
					brake = pad->GetBrake();
					accelerate = pad->GetAccelerate();
				}
			} else {
				if (params.m_fVelocityChange < 0.001f) {
					brake = 0;
					accelerate = plane->m_fGasPedal - plane->m_fBrakePedal;
				} else {
					brake = plane->m_fBrakePedal;
					accelerate = plane->m_fGasPedal;
				}
			}
			float pedal = 0.0f;
			if (accelerate > 0)
				pedal = 0.1f;
			if (brake > 0)
				pedal = -0.05f;
			float speed = MaxF(MinF(plane->m_fPropSpeed * 50.0f / 17.0f, 1.0f), 0.0f);
			float vol = fPlaneMinVol + speed * fPlaneVolRange;
			float freq = fPlaneMinFreq + speed * fPlaneFreqRange + tilt * fPlaneTiltFreq + pedal;
			if (plane->m_fEngineSoundFreq < 0.0f)
				plane->m_fEngineSoundFreq = freq;
			if (plane->m_fEngineSoundFreq <= freq)
				freq = MinF(plane->m_fEngineSoundFreq + 0.0026666662f, freq);
			else
				freq = MaxF(plane->m_fEngineSoundFreq - 0.0026666662f, freq);
			if (freq < fPlaneMinFreq)
				freq = fPlaneMinFreq;
			plane->m_fEngineSoundFreq = freq;
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 50.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				if (m_sQueueSample.m_nVolume > 127)
					m_sQueueSample.m_nVolume = 127;
				m_sQueueSample.m_nFrequency = freq * 12000.0f;
				m_sQueueSample.m_MaxDistance = 50.0f;
				m_sQueueSample.m_nCounter = 40;
				m_sQueueSample.m_nSampleIndex = SFX_CAR_REV_PONTIAC;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_fSpeedMultiplier = 2.0f;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 7;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
	}
}

void
cAudioManager::ProcessModelVehicle(cVehicleParams &params)
{
	CMatrix camMatrix;
	int16 accelerateState, brakeState;
	bool isPlayerVeh, vehSlowdown;
	int32 vol;
	uint32 freq;
	float speed;
	if (params.m_fDistance < 35.0f * 35.0f) {
		if (SampleManager.IsSampleBankLoaded(SFX_BANK_RC) != true)
			return;
		uint32 modelIndex = MODEL(params.m_pVehicle);
		if (FindPlayerVehicle() == params.m_pVehicle)
			isPlayerVeh = true;
		else if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle != nil)
			isPlayerVeh = true;
		else
			isPlayerVeh = false;
		if (modelIndex == MI_RCBANDIT) {
			if (((CAutomobile *)params.m_pVehicle)->m_nDriveWheelsOnGround != 0) {
				speed = Abs(params.m_fVelocityChange);
				uint8 v = speed * 381.0f;
				vol = MinV<int32>(127, v);
				freq = (uint32)(speed * 8000.0f) + 14000;
			} else {
				vol = 127;
				freq = 25000;
			}
			if (params.m_fWheelspinShake > 0.3f && params.m_pVehicle->m_fBrakePedal == 1.0f &&
				params.m_pVehicle->m_fGasPedal == 1.0f) {
				uint8 v = ((CAutomobile *)params.m_pVehicle)->m_fGasPedalAudio * 381.0f;
				vol = MinV<int32>(127, v);
				freq = (uint32)(((CAutomobile *)params.m_pVehicle)->m_fGasPedalAudio * 8000.0f) + 14000;
			}
			if (isPlayerVeh) {
				if (vol > params.m_pVehicle->m_nEngineSoundVolume)
					vol = Min(vol, params.m_pVehicle->m_nEngineSoundVolume + 7);
				else
					vol = Max(vol, params.m_pVehicle->m_nEngineSoundVolume - 7);
				if (freq > params.m_pVehicle->m_nEngineSoundFreq)
					freq = Min(freq, (uint32)params.m_pVehicle->m_nEngineSoundFreq + 800);
				else
					freq = Max(freq, (uint32)params.m_pVehicle->m_nEngineSoundFreq - 800);
			}
			if (vol > 0) {
				CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 35.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = 2;
					m_sQueueSample.m_nSampleIndex = SFX_CAR_RC_REV;
					m_sQueueSample.m_nBankIndex = SFX_BANK_RC;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 3;
					m_sQueueSample.m_nFrequency = freq;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 3.0f;
					m_sQueueSample.m_MaxDistance = 35.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 4;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
			if (isPlayerVeh) {
				params.m_pVehicle->m_nEngineSoundVolume = vol;
				params.m_pVehicle->m_nEngineSoundFreq = freq;
			}
		} else if (params.m_pVehicle) {
			if (isPlayerVeh) {
				accelerateState = Pads[0].GetAccelerate();
				brakeState = Pads[0].GetBrake();
			} else {
				accelerateState = params.m_pVehicle->m_fGasPedal * 255.0f;
				brakeState = params.m_pVehicle->m_fBrakePedal * 255.0f;
			}
			int32 state = Max(accelerateState, brakeState);
			speed = Abs(params.m_fVelocityChange);
			camMatrix = TheCamera;
			CVector up(0.0f, 1.0f, 0.0f);
			float tilt = params.m_pVehicle->GetUp().x * up.x + params.m_pVehicle->GetUp().y * up.y;
			if (tilt < up.z)
				tilt = -tilt;
			if (state > 0) {
				float mult = 127 * state / 255 * 3.0f;
				vol = MinV<int32>(127, speed * mult);
				freq = 8000 * state / 255 + 14000;
				float mult2 = freq * 3.0f;
				freq = MinV<int32>(22000, speed * mult2);
				vehSlowdown = false;
			} else {
				vol = 127;
				freq = 18000;
				vehSlowdown = true;
			}
			if (isPlayerVeh && !vehSlowdown) {
				if (vol > params.m_pVehicle->m_nEngineSoundVolume)
					vol = Min(vol, params.m_pVehicle->m_nEngineSoundVolume + 7);
				else
					vol = Max(vol, params.m_pVehicle->m_nEngineSoundVolume - 7);
				if (freq > params.m_pVehicle->m_nEngineSoundFreq)
					freq = Min(freq, (uint32)params.m_pVehicle->m_nEngineSoundFreq + 800);
				else
					freq = Max(freq, (uint32)params.m_pVehicle->m_nEngineSoundFreq - 800);
			}
			if (!vehSlowdown)
				freq += (uint32)(tilt * 8000.0f);
			if (params.m_pVehicle->bIsDrowning)
				vol >>= 2;
			if (vol > 0) {
				CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 35.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					if (vehSlowdown) {
						m_sQueueSample.m_nCounter = 0;
						m_sQueueSample.m_nSampleIndex = SFX_CAR_RC_IDLE;
						m_sQueueSample.m_nFramesToPlay = 6;
					} else {
						m_sQueueSample.m_nCounter = 2;
						m_sQueueSample.m_nSampleIndex = SFX_CAR_RC_REV;
						m_sQueueSample.m_nFramesToPlay = 4;
					}
					m_sQueueSample.m_nBankIndex = SFX_BANK_RC;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 3;
					m_sQueueSample.m_nFrequency = freq;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 3.0f;
					m_sQueueSample.m_MaxDistance = 35.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
			if (isPlayerVeh && vehSlowdown) {
				params.m_pVehicle->m_nEngineSoundVolume = vol;
				params.m_pVehicle->m_nEngineSoundFreq = freq;
			}
		}
	}
}

bool
cAudioManager::ProcessVehicleFlatTyre(cVehicleParams &params)
{
	uint8 i;
	bool wheelBurst = false;
	if (params.m_fDistance < 30.0f * 30.0f) {
		switch (params.m_VehicleType) {
		case VEHICLE_TYPE_CAR:
		case VEHICLE_TYPE_QUAD:
			for (i = 0; i < 4; i++) {
				if (((CAutomobile *)params.m_pVehicle)->Damage.GetWheelStatus(i) == WHEEL_STATUS_BURST &&
					((CAutomobile *)params.m_pVehicle)->m_aWheelTimer[i] > 0.0f) {
					wheelBurst = true;
					break;
				}
			}
			if (!wheelBurst)
				return true;
			break;
		case VEHICLE_TYPE_BIKE:
			for (i = 0; i < 2; i++) {
				if (((CBike *)params.m_pVehicle)->m_wheelStatus[i] == WHEEL_STATUS_BURST &&
					((CBike *)params.m_pVehicle)->m_aWheelTimer[i] > 0.0f) {
					wheelBurst = true;
					break;
				}
			}
			if (!wheelBurst)
				return true;
			break;
		default: return true;
		}
		float modifier = Min(1.0f, Abs(params.m_fVelocityChange) / (0.3f * params.m_pTransmission->fMaxVelocity));
		if (modifier > 0.01f) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			uint8 vol = modifier * 100.0f;
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 30.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nCounter = 95;
				m_sQueueSample.m_nPriority = 5;
				m_sQueueSample.m_nSampleIndex = SFX_TYRE_BURST_L;
				m_sQueueSample.m_nFrequency = (uint32)(modifier * 5500.0f) + 8000;
				m_sQueueSample.m_MaxDistance = 30.0f;
				m_sQueueSample.m_fSpeedMultiplier = 2.0f;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_nFramesToPlay = 3;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessVehicleRoadNoise(cVehicleParams &params)
{
	return true;
}

bool
cAudioManager::ProcessWetRoadNoise(cVehicleParams &params)
{
	uint8 wheelsOnGround;
	if (params.m_fDistance < 25.0f * 25.0f) {
		switch (params.m_VehicleType) {
		case VEHICLE_TYPE_CAR:
		case VEHICLE_TYPE_QUAD: wheelsOnGround = ((CAutomobile *)params.m_pVehicle)->m_nWheelsOnGround; break;
		case VEHICLE_TYPE_BIKE: wheelsOnGround = ((CBike *)params.m_pVehicle)->m_nWheelsOnGround; break;
		default: wheelsOnGround = 4; break;
		}
		if (params.m_pTransmission != nil && wheelsOnGround > 0) {
			float velChange = Abs(params.m_fVelocityChange);
			if (velChange > 0.0f) {
				CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
				float relativeVelocity = Min(1.0f, velChange / (params.m_pTransmission->fMaxVelocity * 0.5f));
				float wetness = CWeather::WetRoads * 50.0f;
				uint8 vol = relativeVelocity * wetness;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 25.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					float multiplier = m_sQueueSample.m_fDistance / 25.0f * 0.5f;
					m_sQueueSample.m_nCounter = 1;
					m_sQueueSample.m_nSampleIndex = SFX_ROAD_NOISE;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 3;
					uint32 freq = SampleManager.GetSampleBaseFrequency(SFX_ROAD_NOISE);
					m_sQueueSample.m_nFrequency = freq + (uint32)(multiplier * freq);
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 6.0f;
					m_sQueueSample.m_MaxDistance = 25.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 4;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessVehicleEngine(cVehicleParams &params)
{
	CVehicle *playerVehicle = FindPlayerVehicle();
	if (playerVehicle == params.m_pVehicle && playerVehicle && playerVehicle->m_vehType == VEHICLE_TYPE_BICYCLE)
		return false;
	bool isGolfCart = false, isMoped = false;
	float modificator;
	uint32 freq;
	float traction = 0.0f;
	uint8 currentGear, vol, wheelsOnGround, wheelsOnGroundPrev;
	float *gasPedalAudioPtr;
	tWheelState *wheelState;
	if (params.m_fDistance < 37.0f * 37.0f || FindVehicleOfPlayer() == params.m_pVehicle) {
		if (FindPlayerVehicle() == params.m_pVehicle && params.m_pVehicle->GetStatus() == STATUS_WRECKED) {
			if (m_bIsSurround)
				SampleManager.StopChannel(21);
			else
				SampleManager.StopChannel(43);
			return true;
		}
		if (params.m_pVehicle->bEngineOn) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			if (FindPlayerVehicle() == params.m_pVehicle && MODEL(params.m_pVehicle) != MI_CADDY_VC) {
				if (SampleManager.IsSampleBankLoaded(GetVehicleSampleData(params.m_pVehicle->m_modelIndex)->m_nBank) ==
					true)
					ProcessPlayersVehicleEngine(params, params.m_pVehicle);
				return true;
			}
			if (params.m_pTransmission) {
				switch (MODEL(params.m_pVehicle)) {
				case MI_FAGGIO:
				case (uint32)MI_SCOOTER_968:
				case (uint32)MI_SCOOTER_969:
					isMoped = true;
					currentGear = params.m_pTransmission->nNumberOfGears;
					break;
				case (uint32)MI_CADDY_VC:
				case MI_BAGGAGE:
				case MI_CADDY:
				case MI_BOBO:
					isGolfCart = true;
					currentGear = params.m_pTransmission->nNumberOfGears;
					break;
				default: currentGear = params.m_pVehicle->m_nCurrentGear; break;
				}
				switch (params.m_VehicleType) {
				case VEHICLE_TYPE_CAR:
				case VEHICLE_TYPE_QUAD:
					wheelsOnGround = ((CAutomobile *)params.m_pVehicle)->m_nDriveWheelsOnGround;
					gasPedalAudioPtr = &((CAutomobile *)params.m_pVehicle)->m_fGasPedalAudio;
					wheelsOnGroundPrev = ((CAutomobile *)params.m_pVehicle)->m_nDriveWheelsOnGroundPrev;
					wheelState = ((CAutomobile *)params.m_pVehicle)->m_aWheelState;
					break;
				case VEHICLE_TYPE_BIKE:
					wheelsOnGround = ((CBike *)params.m_pVehicle)->m_nDriveWheelsOnGround;
					gasPedalAudioPtr = &((CBike *)params.m_pVehicle)->m_fGasPedalAudio;
					wheelsOnGroundPrev = ((CBike *)params.m_pVehicle)->m_nDriveWheelsOnGroundPrev;
					wheelState = ((CBike *)params.m_pVehicle)->m_aWheelState;
					break;
				default: return true;
				}
				if (wheelsOnGround > 0) {
					if (params.m_pVehicle->bIsHandbrakeOn && (!isMoped || !isGolfCart)) {
						if (params.m_fVelocityChange == 0.0f)
							traction = 0.9f;
					} else if (params.m_pVehicle->GetStatus() == STATUS_SIMPLE || isMoped || isGolfCart)
						traction = 0.0f;
					else {
						switch (params.m_pTransmission->nDriveType) {
						case 'R':
							if (params.m_VehicleType == VEHICLE_TYPE_BIKE) {
								if (wheelState[1] == WHEEL_STATE_SPINNING)
									traction += 0.2f;
							} else {
								if (wheelState[1] == WHEEL_STATE_SPINNING)
									traction += 0.1f;
								if (wheelState[3] == WHEEL_STATE_SPINNING)
									traction += 0.1f;
							}
							break;
						case 'F':
							if (params.m_VehicleType == VEHICLE_TYPE_BIKE) {
								if (wheelState[0] == WHEEL_STATE_SPINNING)
									traction += 0.2f;
							} else {
								if (wheelState[0] == WHEEL_STATE_SPINNING)
									traction += 0.1f;
								if (wheelState[2] == WHEEL_STATE_SPINNING)
									traction += 0.1f;
							}
							break;
						case '4':
							if (params.m_VehicleType == VEHICLE_TYPE_BIKE) {
								for (uint8 i = 0; i < 2; i++)
									if (wheelState[i] == WHEEL_STATE_SPINNING)
										traction += 0.1f;
							} else {
								for (uint8 i = 0; i < 4; i++)
									if (wheelState[i] == WHEEL_STATE_SPINNING)
										traction += 0.05f;
							}
							break;
						}
					}
					if (params.m_pTransmission->fMaxVelocity > 0.0f) {
						if (isMoped || isGolfCart)
							modificator =
								Min(1.0f, Abs(params.m_fVelocityChange / params.m_pTransmission->fMaxVelocity));
						else if (currentGear != 0) {
							float shift = params.m_pTransmission->Gears[currentGear].fShiftDownVelocity;
							modificator = MinF(
								(params.m_fVelocityChange - shift) / params.m_pTransmission->fMaxVelocity * 2.5f, 1.0f);
							if (traction == 0.0f && params.m_pVehicle->GetStatus() != STATUS_SIMPLE &&
								params.m_fVelocityChange < params.m_pTransmission->Gears[1].fShiftUpVelocity)
								traction = 0.7f;
							modificator = (1.0f - traction) * modificator + traction * *gasPedalAudioPtr * 0.95f;
						} else {
							float shift = params.m_pTransmission->Gears[0].fShiftDownVelocity;
							modificator = MinF(1.0f -
									Abs((params.m_fVelocityChange - shift) /
										params.m_pTransmission->fMaxReverseVelocity),
								1.0f);
						}
					} else
						modificator = 0.0f;
				} else {
					if (wheelsOnGroundPrev > 0)
						*gasPedalAudioPtr *= 0.4f;
					modificator = *gasPedalAudioPtr;
				}
				if (currentGear == 0 && wheelsOnGround > 0) {
					if (params.m_VehicleType == VEHICLE_TYPE_BIKE)
						freq = 22050;
					else
						freq = (uint32)(modificator * 13000.0f) + 14000;
				} else {
					freq = (uint32)(modificator * 18000.0f) + 14000;
					freq += currentGear * 1200;
				}
				if (modificator < 0.75f)
					vol = modificator * 20.0f + 90.0f;
				else
					vol = 105;
			} else {
				modificator = 0.0f;
				vol = 90;
			}
			if (params.m_pVehicle->bIsDrowning)
				vol >>= 2;
			if (isGolfCart) {
				vol = modificator * 100.0f;
				freq = (uint32)(modificator * 2130.0f) + 4270;
				m_sQueueSample.m_nCounter = 2;
			}
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 37.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				if (!isGolfCart) {
					CBaseModelInfo *mi = CModelInfo::GetModelInfo(params.m_pVehicle->m_modelIndex);
					uint32 bank = SampleData(mi)->m_nBank - 4;
					if (params.m_pVehicle->GetStatus() == STATUS_SIMPLE) {
						if (modificator < 0.02f) {
							m_sQueueSample.m_nSampleIndex = aEngineSamples[bank].m_nIdle;
							freq = (uint32)(modificator * 10000.0f) + 22050;
							m_sQueueSample.m_nCounter = 52;
						} else {
							m_sQueueSample.m_nSampleIndex = SampleData(mi)->m_nAccelerationSampleIndex;
							m_sQueueSample.m_nCounter = 2;
						}
					} else {
						if (params.m_pVehicle->m_fGasPedal < 0.02f) {
							m_sQueueSample.m_nSampleIndex = aEngineSamples[bank].m_nIdle;
							freq = (uint32)(modificator * 10000.0f) + 22050;
							m_sQueueSample.m_nCounter = 52;
						} else {
							m_sQueueSample.m_nSampleIndex = SampleData(mi)->m_nAccelerationSampleIndex;
							m_sQueueSample.m_nCounter = 2;
						}
					}
				}
				if (isGolfCart) {
					if (FindVehicleOfPlayer() == params.m_pVehicle) {
						m_sQueueSample.m_nSampleIndex = SFX_CAR_AFTER_ACCEL_12;
						m_sQueueSample.m_nBankIndex = SFX_BANK_GOLF_CART;
					} else {
						m_sQueueSample.m_nBankIndex = SFX_BANK_0;
						m_sQueueSample.m_nSampleIndex = SFX_CAR_REV_GOLF_CART;
					}
					m_sQueueSample.m_nFrequency = freq + 20 * m_sQueueSample.m_nEntityIndex % 100;
				} else {
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = freq + 100 * m_sQueueSample.m_nEntityIndex % 1000;
				}
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_bIs2D = FALSE;
				if (m_sQueueSample.m_nSampleIndex == SFX_CAR_IDLE_TRUCK ||
					m_sQueueSample.m_nSampleIndex == SFX_CAR_REV_TRUCK)
					m_sQueueSample.m_nFrequency >>= 1;
				m_sQueueSample.m_fSpeedMultiplier = 6.0f;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_MaxDistance = 37.0f;
				m_sQueueSample.m_nFramesToPlay = 8;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

void
cAudioManager::UpdateGasPedalAudio(CVehicle *veh, int32 vehType)
{
	float gasPedal = Abs(veh->m_fGasPedal);
	float *gasPedalAudioPtr;
	switch (vehType) {
	case VEHICLE_TYPE_CAR:
	case VEHICLE_TYPE_QUAD: gasPedalAudioPtr = &((CAutomobile *)veh)->m_fGasPedalAudio; break;
	case VEHICLE_TYPE_BIKE:
	case VEHICLE_TYPE_BICYCLE: gasPedalAudioPtr = &((CBike *)veh)->m_fGasPedalAudio; break;
	default: return;
	}
	if (*gasPedalAudioPtr < gasPedal)
		*gasPedalAudioPtr = Min(*gasPedalAudioPtr + 0.09f, gasPedal);
	else
		*gasPedalAudioPtr = Max(*gasPedalAudioPtr - 0.07f, gasPedal);
}

void
cAudioManager::PlayerJustGotInCar()
{
	if (m_bIsInitialised)
		bPlayerJustEnteredCar = TRUE;
}

void
cAudioManager::PlayerJustLeftCar()
{
}

void
cAudioManager::AddPlayerCarSample(
	uint8 emittingVolume, uint32 freq, uint32 sample, uint8 bank, uint8 counter, uint8 bLooping, cVehicleParams &params)
{
	m_sQueueSample.m_nVolume = ComputeVolume(emittingVolume, 37.0f, m_sQueueSample.m_fDistance);
	if (params.m_fDistance >= 37.0f * 37.0f)
		m_sQueueSample.m_nVolume = 0;
	m_sQueueSample.m_nCounter = counter;
	m_sQueueSample.m_nSampleIndex = sample;
	m_sQueueSample.m_nBankIndex = bank;
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_nPriority = 0;
	m_sQueueSample.m_nFrequency = freq;
	if (bLooping) {
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_nFramesToPlay = 8;
	} else
		m_sQueueSample.m_nLoopCount = 1;
	m_sQueueSample.m_fSpeedMultiplier = 6.0f;
	m_sQueueSample.m_MaxDistance = 37.0f;
	m_sQueueSample.m_bStatic = FALSE;
	m_sQueueSample.m_bReflections = FALSE;
	AudioManager.AddSampleToRequestedQueue();
}

void
cAudioManager::ProcessCesna(cVehicleParams &params)
{
	if (params.m_fDistance < 200.0f * 200.0f) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume = ComputeVolume(80, 200.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_MaxDistance = 200.0f;
			m_sQueueSample.m_nCounter = 52;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_nSampleIndex = SFX_CAR_IDLE_UNUSED;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_nFrequency = 12500;
			m_sQueueSample.m_nFramesToPlay = 8;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_bReflections = FALSE;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			AudioManager.AddSampleToRequestedQueue();
		}
		if (params.m_fDistance < 90.0f * 90.0f) {
			m_sQueueSample.m_nVolume = ComputeVolume(80, 90.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 2;
				m_sQueueSample.m_nSampleIndex = SFX_CAR_IDLE_UNUSED;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_nFrequency = 25000;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 4;
				m_sQueueSample.m_MaxDistance = 90.0f;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
	}
}

// a maximum of references with the result in a local (name ours): the original keeps currentGear in memory for it
void
cAudioManager::ProcessPlayersVehicleEngine(cVehicleParams &params, CVehicle *veh)
{
	int32 accelerateState;
	int32 brakeState;
	bool slowingDown;
	uint8 channelUsed;
	bool lostTraction;
	CVehicle *vehicle;
	float *gasPedalAudioPtr;
	uint32 freq;
	int32 frontRearPan;
	uint8 currentGear;
	uint32 baseSample;
	int32 freqModifier, wheelSpinFreq;
	bool processedAccelSampleStopped = false;
	CVector pos;
	uint32 wheelsOnGroundPrev;
	bool isMoped = false;
	int32 nChannel = 43;
	bool isGolfCart = false;
	int32 bank;
	char buf[100];
	uint8 vol, wheelsOnGround, engineSoundType;
	if (m_bIsSurround)
		nChannel = 21;
	float velocityChangeForAudio, gasPedalAudio, time;
	if (bPlayerJustEnteredCar) {
		bPlayerJustEnteredCar = FALSE;
		LastAccel = 0;
		CurrentPretendGear = 1;
		bHandbrakeOnLastFrame = FALSE;
		bLostTractionLastFrame = FALSE;
		nCruising = 0;
		bAccelSampleStopped = TRUE;
	}
	if (MusicManager.PlayerInCar() && GetDriver(params.m_pVehicle) == FindPlayerPed()) {
		accelerateState = Pads[0].GetAccelerate();
		brakeState = Pads[0].GetBrake();
	} else {
		accelerateState = 0;
		brakeState = 0;
	}
	slowingDown = false;
	if (params.m_fVelocityChange < -0.001f)
		slowingDown = true;
	channelUsed = SampleManager.GetChannelUsedFlag(nChannel);
	gasPedalAudio = MaxF(
		MinF((params.m_fVelocityChange + params.m_fVelocityChange) / params.m_pTransmission->fMaxVelocity, 1.0f), 0.0f);
	switch (MODEL(params.m_pVehicle)) {
	case MI_BAGGAGE:
	case MI_CADDY:
	case MI_BOBO:
	case MI_FAGGIO:
	case (uint32)MI_SCOOTER_968:
	case (uint32)MI_SCOOTER_969:
		CurrentPretendGear = params.m_pTransmission->nNumberOfGears;
		currentGear = CurrentPretendGear;
		if (params.m_pVehicle->bIsHandbrakeOn) {
			nCruising = 0;
			LastAccel = 0;
			accelerateState = 0;
			brakeState = 0;
		} else
			nCruising = 1;
		isMoped = true;
		break;
	default: currentGear = params.m_pVehicle->m_nCurrentGear; break;
	}
	switch (params.m_VehicleType) {
	case VEHICLE_TYPE_CAR:
	case VEHICLE_TYPE_QUAD:
		wheelsOnGround = ((CAutomobile *)params.m_pVehicle)->m_nDriveWheelsOnGround;
		wheelsOnGroundPrev = ((CAutomobile *)params.m_pVehicle)->m_nDriveWheelsOnGroundPrev;
		gasPedalAudioPtr = &((CAutomobile *)params.m_pVehicle)->m_fGasPedalAudio;
		velocityChangeForAudio = ((CAutomobile *)params.m_pVehicle)->m_fVelocityChangeForAudio;
		break;
	case VEHICLE_TYPE_BIKE:
		wheelsOnGround = ((CBike *)params.m_pVehicle)->m_nDriveWheelsOnGround;
		wheelsOnGroundPrev = ((CBike *)params.m_pVehicle)->m_nDriveWheelsOnGroundPrev;
		velocityChangeForAudio = ((CBike *)params.m_pVehicle)->m_fVelocityChangeForAudio;
		gasPedalAudioPtr = &((CBike *)params.m_pVehicle)->m_fGasPedalAudio;
		break;
	default: return;
	}
	vehicle = params.m_pVehicle;
	if (vehicle->m_modelIndex == MI_BAGGAGE || vehicle->m_modelIndex == MI_CADDY)
		isGolfCart = true;
	if (params.m_fVelocityChange != 0.0f) {
		time = vehicle->m_vecMoveSpeed.z / params.m_fVelocityChange;
		if (time > 0.0f)
			freqModifier = -(int32)(uint32)(MinF(0.2f, time) * 15000.0f);
		else
			freqModifier = (uint32)(MaxF(-0.2f, time) * -15000.0f);
		if (slowingDown)
			freqModifier = -freqModifier;
	} else
		freqModifier = 0;
	lostTraction = false;
	if (params.m_fWheelspinShake > fAudioWheelSpinLimit)
		lostTraction = true;
	float spin = MinF(fAudioWheelSpinLimit, params.m_fWheelspinShake);
	wheelSpinFreq = (uint32)(nWheelSpinFreq * (spin / fAudioWheelSpinLimit));
	lostTraction = false;
	if (params.m_fWheelspinShake > fAudioWheelSpinLimit)
		lostTraction = true;
	if (params.m_VehicleType == VEHICLE_TYPE_BIKE) {
		if (((CBike *)params.m_pVehicle)->bExtraSpeed)
			freqModifier += 1400;
		freqModifier +=
			(int32)(nBikeLeanFreq * Abs(Sin(((CBike *)params.m_pVehicle)->GetRideAnimData()->m_fLeanLRAngle)));
	}
	engineSoundType = SampleData(CModelInfo::GetModelInfo(params.m_pVehicle->m_modelIndex))->m_nBank;
	bank = engineSoundType - 4;
	sprintf(buf, "Bank %d Vehicle Index = %i\n", engineSoundType, params.m_nIndex);
	baseSample = gBankStartSample[engineSoundType] - gBankStartSample[4];
	if (accelerateState > 0) {
		if (nCruising > 0) {
		PlayCruising:
			bAccelSampleStopped = TRUE;
			if (!isMoped &&
				(accelerateState < 150 || wheelsOnGround == 0 || brakeState > 0 || params.m_pVehicle->bIsHandbrakeOn ||
					lostTraction || currentGear < params.m_pTransmission->nNumberOfGears - 1))
				nCruising = 0;
			else {
				if (accelerateState < 220 || params.m_fVelocityChange + 0.001f < velocityChangeForAudio) {
					if (nCruising > 3)
						nCruising--;
				} else if (nCruising < 800)
					nCruising++;
				freq = 22050;
				if (isGolfCart)
					freq = 4270;
				if (isGolfCart)
					freq = freq + params.m_fVelocityChange * 3000.0f;
				else
					freq += freqModifier + wheelSpinFreq;
				freq += nCruising * 27;
				AddPlayerCarSample(127, engineSoundType == SFX_BANK_TRUCK ? freq >> 1 : freq,
					baseSample + SFX_CAR_AFTER_ACCEL_1, engineSoundType, 64, TRUE, params);
			}
		} else {
			//! MAYBE: how the tests for it are nested is chosen for the match
			bool stuckInSand;
			if (params.m_VehicleType == VEHICLE_TYPE_CAR) {
				if (((CAutomobile *)params.m_pVehicle)->bStuckInSand)
					stuckInSand = true;
				else
					stuckInSand = false;
			} else
				stuckInSand = false;
			if (accelerateState < 150 || wheelsOnGround == 0 || params.m_pVehicle->bIsHandbrakeOn || lostTraction ||
				(currentGear < 2 && params.m_fVelocityChange - velocityChangeForAudio < 0.01f) || brakeState > 0) {
				if (((wheelsOnGround == 0 || params.m_pVehicle->bIsHandbrakeOn || lostTraction) && !stuckInSand) ||
					brakeState > 0) {
					if ((wheelsOnGround == 0 && wheelsOnGroundPrev != 0) ||
						(((params.m_pVehicle->bIsHandbrakeOn && !bHandbrakeOnLastFrame) ||
							 (lostTraction && !bLostTractionLastFrame)) &&
							wheelsOnGround != 0))
						*gasPedalAudioPtr *= 0.6f;
					freqModifier = 0;
					wheelSpinFreq = 0;
					if (engineSoundType == 22 || engineSoundType == 23)
						freq = (uint32)(*gasPedalAudioPtr * 15000.0f) + 14000;
					else
						freq = (uint32)(*gasPedalAudioPtr * 25000.0f) + 14000;
					vol = (int32)(*gasPedalAudioPtr * 25.0f) + 80;
				} else {
					freq = (uint32)(gasPedalAudio * 8000.0f) + 16000;
					*gasPedalAudioPtr = gasPedalAudio;
					vol = (int32)(gasPedalAudio * 25.0f) + 80;
				}
				if (isGolfCart) {
					vol = gasPedalAudio * 100.0f;
					freq = (uint32)(gasPedalAudio * 2130.0f) + 4270;
				}
				freq += freqModifier;
				freq += wheelSpinFreq;
				if (engineSoundType == SFX_BANK_TRUCK)
					freq >>= 1;
				if (channelUsed) {
					SampleManager.StopChannel(nChannel);
					bAccelSampleStopped = TRUE;
				}
				if (params.m_pVehicle->bIsDrowning)
					vol /= 4;
				AddPlayerCarSample(vol, freq, aEngineSamples[bank].m_nRev, SFX_BANK_0, 2, TRUE, params);
			} else {
				TranslateEntity(&m_sQueueSample.m_vecPos, &pos);
				int32 pan = ComputePan(37.0f, &pos);
				if (m_bIsSurround)
					frontRearPan = ComputeFrontRearMix(37.0f, &pos);
				if (bAccelSampleStopped) {
					if (CurrentPretendGear != 1 || currentGear != 2)
						CurrentPretendGear = Max<int32>(1, currentGear - 1);
					processedAccelSampleStopped = true;
					bAccelSampleStopped = FALSE;
				}
				if (!channelUsed) {
					if (!processedAccelSampleStopped) {
						if (CurrentPretendGear < params.m_pTransmission->nNumberOfGears - 1)
							CurrentPretendGear++;
						else {
							nCruising = 1;
							params.m_pVehicle->bAudioChangingGear = TRUE;
							goto PlayCruising;
						}
					}
					params.m_pVehicle->bAudioChangingGear = TRUE;
					SampleManager.InitialiseChannel(nChannel, baseSample + SFX_CAR_ACCEL_1, engineSoundType, 0, 0);
				}
				vol = ComputeVolume(127, 37.0f, m_sQueueSample.m_fDistance);
				SampleManager.SetChannelVolume(nChannel, vol, false);
				SampleManager.SetChannelPan(nChannel, pan);
				if (m_bIsSurround)
					SampleManager.SetChannelFRMix(nChannel, frontRearPan);
				if (engineSoundType == SFX_BANK_TRUCK) {
					int32 baseFreq = wheelSpinFreq + 22050;
					freq = (freqModifier + baseFreq + GearFreqAdj[CurrentPretendGear]) >> 1;
				} else if (engineSoundType == 15) {
					int32 baseFreq = wheelSpinFreq + 4270;
					freq = freqModifier + baseFreq + GearFreqAdj[CurrentPretendGear];
				} else {
					int32 baseFreq = wheelSpinFreq + 22050;
					freq = freqModifier + baseFreq + GearFreqAdj[CurrentPretendGear];
				}
				SampleManager.SetChannelFrequency(nChannel, freq);
				if (!channelUsed)
					SampleManager.StartChannel(nChannel);
			}
		}
	} else {
		if (slowingDown) {
			if (channelUsed) {
				SampleManager.StopChannel(nChannel);
				bAccelSampleStopped = TRUE;
			}
			if (wheelsOnGround == 0 || params.m_pVehicle->bIsHandbrakeOn || lostTraction)
				gasPedalAudio = *gasPedalAudioPtr;
			else if (params.m_VehicleType == VEHICLE_TYPE_BIKE)
				gasPedalAudio = 0.0f;
			else
				gasPedalAudio = Min(1.0f, params.m_fVelocityChange / params.m_pTransmission->fMaxReverseVelocity);
			if (gasPedalAudio < 0.0f)
				gasPedalAudio = 0.0f;
			*gasPedalAudioPtr = gasPedalAudio;
		} else if (LastAccel > 0) {
			if (channelUsed) {
				SampleManager.StopChannel(nChannel);
				bAccelSampleStopped = TRUE;
			}
			nCruising = 0;
			if (wheelsOnGround == 0 || params.m_pVehicle->bIsHandbrakeOn || lostTraction ||
				(params.m_fVelocityChange < 0.01f && *gasPedalAudioPtr > 0.2f)) {
				if (MODEL(params.m_pVehicle) == MI_FAGGIO || MODEL(params.m_pVehicle) == MI_SCOOTER_968 ||
					MODEL(params.m_pVehicle) == MI_SCOOTER_969 || MODEL(params.m_pVehicle) == MI_BAGGAGE ||
					MODEL(params.m_pVehicle) == MI_CADDY || MODEL(params.m_pVehicle) == MI_BOBO)
					gasPedalAudio = 0.0f;
				else {
					*gasPedalAudioPtr *= 0.6f;
					gasPedalAudio = *gasPedalAudioPtr;
				}
			}
			if (gasPedalAudio > 0.05f) {
				float relative = (gasPedalAudio - 0.05f) / 0.95f;
				freq = (uint32)(relative * 5000.0f) + 19000;
				vol = (int32)(relative * 25.0f) + 40;
				if (params.m_pVehicle->bIsDrowning)
					vol >>= 2;
				if (engineSoundType == SFX_BANK_TRUCK)
					freq >>= 1;
				AddPlayerCarSample(
					vol, freq, baseSample + SFX_CAR_FINGER_OFF_ACCEL_1, engineSoundType, 63, FALSE, params);
			}
		}
		freq = (uint32)(gasPedalAudio * 10000.0f) + 22050;
		vol = 127 - (int32)(gasPedalAudio * 40.0f);
		if (isGolfCart) {
			freq = (uint32)(gasPedalAudio * 2000.0f) + 6000;
			vol = 40 - (int32)(gasPedalAudio * 20.0f);
		}
		if (engineSoundType == SFX_BANK_TRUCK)
			freq >>= 1;
		if (params.m_pVehicle->bIsDrowning)
			vol >>= 2;
		AddPlayerCarSample(vol, freq, aEngineSamples[bank].m_nIdle, SFX_BANK_0, 52, TRUE, params);
		CurrentPretendGear = MaxRef<uint8>(currentGear, 1);
	}
	LastAccel = accelerateState;
	bHandbrakeOnLastFrame = params.m_pVehicle->bIsHandbrakeOn;
	bLostTractionLastFrame = lostTraction;
}

bool
cAudioManager::ProcessVehicleSkidding(cVehicleParams &params)
{
	uint8 numWheels, wheelsOnGround;
	float gasPedalAudio, newSkidVal = 0.0f, skidVal = 0.0f;
	tWheelState *wheelStateArr;
	if (params.m_fDistance < 40.0f * 40.0f) {
		switch (params.m_VehicleType) {
		case VEHICLE_TYPE_CAR:
		case VEHICLE_TYPE_QUAD: {
			CAutomobile *automobile = (CAutomobile *)params.m_pVehicle;
			numWheels = 4;
			wheelStateArr = automobile->m_aWheelState;
			wheelsOnGround = automobile->m_nWheelsOnGround;
			gasPedalAudio = automobile->m_fGasPedalAudio;
			break;
		}
		case VEHICLE_TYPE_BIKE:
		case VEHICLE_TYPE_BICYCLE: {
			CBike *bike = (CBike *)params.m_pVehicle;
			numWheels = 2;
			wheelStateArr = bike->m_aWheelState;
			wheelsOnGround = bike->m_nWheelsOnGround;
			gasPedalAudio = bike->m_fGasPedalAudio;
			break;
		}
		default: return true;
		}
		if (wheelsOnGround > 0) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			for (uint8 i = 0; i < numWheels; i++) {
				if (wheelStateArr[i] == WHEEL_STATE_NORMAL)
					continue;
				cTransmission *transmission = params.m_pTransmission;
				switch (transmission->nDriveType) {
				case 'R':
					if (i == 1 || i == 3)
						newSkidVal = GetVehicleDriveWheelSkidValue(
							params.m_pVehicle, wheelStateArr[i], gasPedalAudio, transmission, params.m_fVelocityChange);
					else
						newSkidVal = GetVehicleNonDriveWheelSkidValue(
							params.m_pVehicle, wheelStateArr[i], transmission, params.m_fVelocityChange);
					break;
				case 'F':
					if (i == 0 || i == 2)
						newSkidVal = GetVehicleDriveWheelSkidValue(
							params.m_pVehicle, wheelStateArr[i], gasPedalAudio, transmission, params.m_fVelocityChange);
					else
						newSkidVal = GetVehicleNonDriveWheelSkidValue(
							params.m_pVehicle, wheelStateArr[i], transmission, params.m_fVelocityChange);
					break;
				case '4':
					newSkidVal = GetVehicleDriveWheelSkidValue(
						params.m_pVehicle, wheelStateArr[i], gasPedalAudio, transmission, params.m_fVelocityChange);
					break;
				default: break;
				}
				if (newSkidVal > skidVal)
					skidVal = newSkidVal;
			}
			if (skidVal > 0.0f) {
				uint8 vol = skidVal * 55.0f;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 40.0f, m_sQueueSample.m_fDistance);
				int32 volume = vol = m_sQueueSample.m_nVolume;
				if (vol > 0) {
					m_sQueueSample.m_nCounter = 3;
					switch (params.m_pVehicle->m_nSurfaceTouched) {
					case SURFACE_GRASS:
					case SURFACE_HEDGE:
						m_sQueueSample.m_nSampleIndex = SFX_RAIN;
						m_sQueueSample.m_nFrequency = skidVal * 13000.0f + 35000.0f;
						m_sQueueSample.m_nVolume >>= 2;
						if (m_sQueueSample.m_nVolume == 0)
							return true;
						break;
					case SURFACE_GRAVEL:
					case SURFACE_MUD_DRY:
					case SURFACE_SAND:
					case SURFACE_WATER:
					case SURFACE_SAND_BEACH:
						m_sQueueSample.m_nSampleIndex = SFX_GRAVEL_SKID;
						m_sQueueSample.m_nFrequency = skidVal * 3000.0f + 5000.0f;
						break;
					default:
						m_sQueueSample.m_nSampleIndex = SFX_SKID;
						m_sQueueSample.m_nFrequency = skidVal * 5000.0f + 11000.0f;
						if (params.m_VehicleType == VEHICLE_TYPE_BIKE)
							m_sQueueSample.m_nFrequency += 2000;
						break;
					}
					if (params.m_VehicleType == VEHICLE_TYPE_BICYCLE) {
						m_sQueueSample.m_nSampleIndex = SFX_RAIN;
						m_sQueueSample.m_nVolume = volume >> 2;
						if (params.m_pVehicle->m_nSurfaceTouched == SURFACE_GRASS)
							m_sQueueSample.m_nVolume >>= 1;
					}
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 8;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 3.0f;
					m_sQueueSample.m_MaxDistance = 40.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 3;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

//! GUESS: nobody reads these two places any more, only their values are certain
CVector gUnk4E71C0[2] = { CVector(-1042.546f, 88.794f, 11.324f), CVector(-1004.476f, 181.697f, 11.324f) };

static inline CVector
GetTurnSpeed(CVehicle *veh)
{
	return veh->GetTurnSpeed();
}
float
cAudioManager::GetVehicleDriveWheelSkidValue(
	CVehicle *veh, tWheelState wheelState, float gasPedalAudio, cTransmission *transmission, float velocityChange)
{
	float relativeVelChange = 0.0f;
	switch (wheelState) {
	case WHEEL_STATE_SPINNING:
		if (gasPedalAudio > 0.4f) {
			relativeVelChange = (gasPedalAudio - 0.4f) * 1.6666666f;
			relativeVelChange *= 0.75f;
		}
		break;
	case WHEEL_STATE_FIXED: {
		if (gasPedalAudio > 0.4f)
			gasPedalAudio = (gasPedalAudio - 0.4f) * 1.6666666f;
		velocityChange = Abs(velocityChange);
		if (velocityChange > 0.04f)
			relativeVelChange = Min(1.0f, velocityChange / transmission->fMaxVelocity);
		if (gasPedalAudio > relativeVelChange)
			relativeVelChange = gasPedalAudio;
		break;
	}
	case WHEEL_STATE_SKIDDING: relativeVelChange = Min(1.0f, Abs(velocityChange) / transmission->fMaxVelocity); break;
	default: break;
	}
	return Max(relativeVelChange, Min(1.0f, Abs(GetTurnSpeed(veh).z) * 20.0f));
}

float
cAudioManager::GetVehicleNonDriveWheelSkidValue(
	CVehicle *veh, tWheelState wheelState, cTransmission *transmission, float velocityChange)
{
	float relativeVelChange = 0.0f;
	if (wheelState == WHEEL_STATE_SKIDDING)
		relativeVelChange = Min(1.0f, Abs(velocityChange) / transmission->fMaxVelocity);
	return Max(relativeVelChange, Min(1.0f, Abs(GetTurnSpeed(veh).z) * 20.0f));
}

bool
cAudioManager::ProcessVehicleHorn(cVehicleParams &params)
{
	if (params.m_fDistance < 40.0f * 40.0f) {
		if (params.m_pVehicle->m_bSirenOrAlarm && UsesSirenSwitching(params))
			return true;
		if (params.m_pVehicle->m_modelIndex == MI_MRWHOOP)
			return true;
		if (params.m_pVehicle->IsAlarmOn())
			return true;
		if (params.m_VehicleType == VEHICLE_TYPE_BICYCLE)
			return true;
		if (params.m_pVehicle->m_nCarHornTimer > 0) {
			if (params.m_pVehicle->GetStatus() != STATUS_PLAYER) {
				if (params.m_pVehicle->m_nCarHornTimer > 44)
					params.m_pVehicle->m_nCarHornTimer = 44;
				if (params.m_pVehicle->m_nCarHornTimer == 44)
					params.m_pVehicle->m_nCarHornPattern = (m_sQueueSample.m_nEntityIndex + m_FrameCounter) % 8;
				if (!HornPattern[params.m_pVehicle->m_nCarHornPattern][44 - params.m_pVehicle->m_nCarHornTimer])
					return true;
			}
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume =
				ComputeVolume(params.m_pVehicle->bIsDrowning ? 20 : 80, 40.0f, m_sQueueSample.m_fDistance);
			CBaseModelInfo *mi = CModelInfo::GetModelInfo(params.m_pVehicle->m_modelIndex);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 4;
				if (params.m_VehicleType == VEHICLE_TYPE_BICYCLE) {
					m_sQueueSample.m_nSampleIndex = SFX_CAR_IDLE_UNUSED;
					m_sQueueSample.m_nFrequency = 22000;
					m_sQueueSample.m_nLoopCount = 1;
					m_sQueueSample.m_nFramesToPlay = 0;
				} else {
					m_sQueueSample.m_nFramesToPlay = 4;
					m_sQueueSample.m_nSampleIndex = SampleData(mi)->m_nHornSample;
					m_sQueueSample.m_nFrequency = SampleData(mi)->m_nHornFrequency;
					m_sQueueSample.m_nLoopCount = 0;
				}
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 2;
				m_sQueueSample.m_fSpeedMultiplier = 5.0f;
				m_sQueueSample.m_MaxDistance = 40.0f;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::UsesSiren(const cVehicleParams &params)
{
	return params.m_pVehicle->UsesSiren() != false;
}

bool
cAudioManager::UsesSirenSwitching(const cVehicleParams &params)
{
	if (params.m_nIndex == 194 - 170 || params.m_nIndex == 244 - 170)
		return false;
	return params.m_pVehicle->UsesSiren() != false;
}

bool
cAudioManager::ProcessVehicleSirenOrAlarm(cVehicleParams &params)
{
	if (params.m_pVehicle->GetStatus() == STATUS_WRECKED)
		return false;
	if (CWorld::GetClosestSirenVehicle(0) != params.m_pVehicle && FindPlayerVehicle() != params.m_pVehicle)
		return false;
	CBaseModelInfo *mi = CModelInfo::GetModelInfo(params.m_pVehicle->m_modelIndex);
	if (params.m_fDistance < 110.0f * 110.0f) {
		if (!params.m_pVehicle->m_bSirenOrAlarm && !params.m_pVehicle->IsAlarmOn())
			return true;
		if (params.m_pVehicle->IsAlarmOn()) {
			uint32 time = CTimer::GetTimeInMilliseconds();
			if (time > params.m_pVehicle->m_nCarHornTimer)
				params.m_pVehicle->m_nCarHornTimer = time + 750;
			if (params.m_pVehicle->m_nCarHornTimer < time + 375)
				return true;
		}
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume =
			ComputeVolume(params.m_pVehicle->bIsDrowning ? 20 : 80, 110.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 5;
			if (UsesSiren(params)) {
				if (params.m_pVehicle->GetStatus() == STATUS_ABANDONED)
					return true;
				if (params.m_pVehicle->m_nCarHornTimer > 0 && params.m_nIndex != 194 - 170 &&
					params.m_nIndex != 244 - 170) {
					m_sQueueSample.m_nSampleIndex = SFX_SIREN_FAST;
					if (params.m_nIndex == 193 - 170)
						m_sQueueSample.m_nFrequency = 12668;
					else
						m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SIREN_FAST);
					m_sQueueSample.m_nCounter = 60;
				} else if (params.m_nIndex == 204 - 170) {
					m_sQueueSample.m_nSampleIndex = SFX_POLICE_SIREN_SLOW;
					m_sQueueSample.m_nFrequency = 11440;
				} else {
					m_sQueueSample.m_nSampleIndex = SampleData(mi)->m_nSirenOrAlarmSample;
					m_sQueueSample.m_nFrequency = SampleData(mi)->m_nSirenOrAlarmFrequency;
				}
			} else {
				m_sQueueSample.m_nSampleIndex = SampleData(mi)->m_nHornSample;
				m_sQueueSample.m_nFrequency = SampleData(mi)->m_nHornFrequency;
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_MaxDistance = 110.0f;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::UsesReverseWarning(uint32 model)
{
	switch (model) {
	case 194 - 170:
	case 216 - 170:
	case 220 - 170:
	case 237 - 170:
	case 241 - 170:
	case (uint32)(-999 - 170):
	case (uint32)(-966 - 170): return true;
	default: return false;
	}
}

bool
cAudioManager::ProcessVehicleReverseWarning(cVehicleParams &params)
{
	if (params.m_fDistance < 50.0f * 50.0f) {
		if (params.m_pVehicle->bEngineOn && params.m_pVehicle->m_fGasPedal < 0.0f) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume =
				ComputeVolume(params.m_pVehicle->bIsDrowning ? 15 : 60, 50.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 12;
				m_sQueueSample.m_nSampleIndex = SFX_REVERSE_WARNING;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 2;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_REVERSE_WARNING) +
					(100 * m_sQueueSample.m_nEntityIndex & 1023);
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_fSpeedMultiplier = 3.0f;
				m_sQueueSample.m_MaxDistance = 50.0f;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 3;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessVehicleDoors(cVehicleParams &params)
{
	if (params.m_fDistance < 40.0f * 40.0f) {
		CAutomobile *automobile = (CAutomobile *)params.m_pVehicle;
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		for (uint8 i = 0; i < 6; i++) {
			if ((uint8)automobile->Damage.GetDoorStatus(i) == DOOR_STATUS_SWINGING) {
				if (DoorFree(automobile->Doors[i])) {
					float velocity = Abs(automobile->Doors[i].m_fAngVel);
					if (velocity > 0.0035f) {
						if (velocity > 0.3f)
							velocity = 0.3f;
						uint8 vol = velocity * (100.0f / 0.3f);
						m_sQueueSample.m_nVolume = ComputeVolume(vol, 40.0f, m_sQueueSample.m_fDistance);
						if (m_sQueueSample.m_nVolume > 0) {
							m_sQueueSample.m_nCounter = i + 6;
							m_sQueueSample.m_nSampleIndex = m_anRandomTable[1] % 4 + SFX_COL_CAR_PANEL_1;
							m_sQueueSample.m_nFrequency =
								SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex) +
								RandomDisplacement(1000);
							m_sQueueSample.m_nBankIndex = SFX_BANK_0;
							m_sQueueSample.m_MaxDistance = 40.0f;
							m_sQueueSample.m_nPriority = 10;
							m_sQueueSample.m_bIs2D = FALSE;
							m_sQueueSample.m_fSpeedMultiplier = 1.0f;
							m_sQueueSample.m_nLoopCount = 1;
							m_sQueueSample.m_bStatic = TRUE;
							m_sQueueSample.m_bReflections = TRUE;
							AudioManager.AddSampleToRequestedQueue();
						}
					}
				}
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessAirBrakes(cVehicleParams &params)
{
	if (params.m_fDistance < 30.0f * 30.0f) {
		CAutomobile *automobile = (CAutomobile *)params.m_pVehicle;
		if (automobile->bEngineOn &&
			((automobile->m_fVelocityChangeForAudio >= 0.025f && params.m_fVelocityChange < 0.025f) ||
				(automobile->m_fVelocityChangeForAudio <= -0.025f && params.m_fVelocityChange > -0.025f))) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			uint8 rand = m_anRandomTable[0] % 10 + 70;
			m_sQueueSample.m_nVolume = ComputeVolume(rand, 30.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 13;
				m_sQueueSample.m_nSampleIndex = SFX_AIR_BRAKES;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_AIR_BRAKES);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency / 16);
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 10;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 30.0f;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::HasAirBrakes(uint32 model)
{
	switch (model) {
	case MI_HFYBE:
	case MI_BMYBE:
	case MI_BMOBE:
	case MI_BFYPR:
	case MI_WMOBE:
	case MI_WFYLG:
	case -999 - 170:
	case -966 - 170: return true;
	default: return false;
	}
}

bool
cAudioManager::ProcessEngineDamage(cVehicleParams &params)
{
	uint8 vol;
	if (params.m_fDistance < 30.0f * 30.0f) {
		if (MODEL(params.m_pVehicle) == MI_CADDY_VC)
			return true;
		if (params.m_pVehicle->GetStatus() == STATUS_WRECKED)
			return true;
		float health = params.m_pVehicle->m_fHealth;
		if (health >= 390.0f)
			return true;
		if (health < 250.0f) {
			m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
			m_sQueueSample.m_nPriority = 7;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE);
			vol = 60;
		} else {
			vol = 30;
			m_sQueueSample.m_nSampleIndex = SFX_PALM_TREE_LO;
			m_sQueueSample.m_nPriority = 7;
			m_sQueueSample.m_nFrequency = 27000;
		}
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		if (params.m_pVehicle->bIsDrowning)
			vol >>= 2;
		m_sQueueSample.m_nVolume = ComputeVolume(vol, 30.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 28;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessCarBombTick(cVehicleParams &params)
{
	uint32 bombType;
	if (params.m_fDistance < 40.0f * 40.0f) {
		CVehicle *vehicle = params.m_pVehicle;
		if (vehicle->bEngineOn) {
			switch (params.m_VehicleType) {
			case VEHICLE_TYPE_BIKE: bombType = ((CBike *)vehicle)->m_bombType; break;
			case VEHICLE_TYPE_CAR:
			case VEHICLE_TYPE_QUAD: bombType = ((CAutomobile *)vehicle)->m_bombType; break;
			default: return true;
			}
			if (bombType == CARBOMB_TIMEDACTIVE) {
				CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
				m_sQueueSample.m_nVolume = ComputeVolume(60, 40.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = 35;
					m_sQueueSample.m_nSampleIndex = SFX_COUNTDOWN;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 0;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_COUNTDOWN);
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_MaxDistance = 40.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 3;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

// The volume lives in memory in ProcessVehicleOneShots, so the original limits it through a reference
// min.s; with ?: the operands are swapped
static inline float
LimitVolume(float limit, const uint8 &vol)
{
	float v = vol;
	return MinOp(limit, v);
}

void
cAudioManager::ProcessVehicleOneShots(cVehicleParams &params)
{
	cPedParams pedParams;
	static uint8 WaveIndex = 41; // 486728
	static uint8 GunIndex = 53;
	static uint32 WaterFallFrame = 0; // 48672C
	static uint8 HeliIndex = 0; // 486730
	static uint8 JumpIndex = 82;
	static uint8 TyreIndex = 91;
	float maxDist, eventRelVol, eventVol;
	bool bLoop, stereo;
	uint8 vol;
	CBaseModelInfo *mi = CModelInfo::GetModelInfo(params.m_pVehicle->m_modelIndex);
	for (uint16 i = 0; i < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; i++) {
		stereo = false;
		m_sQueueSample.m_bReflections = FALSE;
		bLoop = false;
		switch (EVENT) {
		case SOUND_HELI_BLADE: {
			float bladeVol = ((CAutomobile *)params.m_pVehicle)->m_aWheelSpeed[1] * 50.0f / 11.0f;
			if (bladeVol < 0.2f || bladeVol == 1.0f)
				continue;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			maxDist = 35.0f * 35.0f;
			vol = (1.0f - bladeVol) * 70.0f;
			m_sQueueSample.m_nSampleIndex = SFX_CAR_HELI_ROT;
			m_sQueueSample.m_nCounter = HeliIndex + 89;
			if (HeliIndex == 1)
				HeliIndex = 0;
			else
				HeliIndex++;
			m_sQueueSample.m_nFrequency = (uint32)(bladeVol * 8000.0f) + 16000;
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_MaxDistance = 35.0f;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			break;
		}
		case SOUND_CAR_WINDSHIELD_CRACK:
			vol = m_anRandomTable[1] % 30 + 80;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = SFX_GLASS_CRACK;
			maxDist = 40.0f * 40.0f;
			m_sQueueSample.m_nCounter = 68;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GLASS_CRACK);
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_MaxDistance = 40.0f;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			break;
		case SOUND_CAR_DOOR_OPEN_BONNET:
		case SOUND_CAR_DOOR_OPEN_BUMPER:
		case SOUND_CAR_DOOR_OPEN_FRONT_LEFT:
		case SOUND_CAR_DOOR_OPEN_FRONT_RIGHT:
		case SOUND_CAR_DOOR_OPEN_BACK_LEFT:
		case SOUND_CAR_DOOR_OPEN_BACK_RIGHT:
			vol = m_anRandomTable[1] % 10 + 117;
			maxDist = 50.0f * 50.0f;
			switch (SampleData(mi)->m_bDoorType) {
			case 0: m_sQueueSample.m_nSampleIndex = SFX_OLD_CAR_DOOR_OPEN; break;
			case 2: m_sQueueSample.m_nSampleIndex = SFX_TRUCK_DOOR_OPEN; break;
			case 3: m_sQueueSample.m_nSampleIndex = SFX_AIR_BRAKES; break;
			default: m_sQueueSample.m_nSampleIndex = SFX_NEW_CAR_DOOR_OPEN; break;
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = EVENT + 10;
			if (params.m_pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI)
				m_sQueueSample.m_nFrequency = 23459;
			else
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_MaxDistance = 50.0f;
			m_sQueueSample.m_bReflections = TRUE;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			break;
		case SOUND_CAR_DOOR_CLOSE_BONNET:
		case SOUND_CAR_DOOR_CLOSE_BUMPER:
		case SOUND_CAR_DOOR_CLOSE_FRONT_LEFT:
		case SOUND_CAR_DOOR_CLOSE_FRONT_RIGHT:
		case SOUND_CAR_DOOR_CLOSE_BACK_LEFT:
		case SOUND_CAR_DOOR_CLOSE_BACK_RIGHT:
			vol = m_anRandomTable[2] % 5 + 122;
			maxDist = 50.0f * 50.0f;
			switch (SampleData(mi)->m_bDoorType) {
			case 0: m_sQueueSample.m_nSampleIndex = SFX_OLD_CAR_DOOR_CLOSE; break;
			case 2: m_sQueueSample.m_nSampleIndex = SFX_TRUCK_DOOR_CLOSE; break;
			case 3: m_sQueueSample.m_nSampleIndex = SFX_AIR_BRAKES; break;
			default: m_sQueueSample.m_nSampleIndex = SFX_NEW_CAR_DOOR_CLOSE; break;
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = EVENT + 22;
			if (params.m_pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI)
				m_sQueueSample.m_nFrequency = 28062;
			else
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_MaxDistance = 50.0f;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_CAR_ENGINE_START:
			if (params.m_pVehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_CAR)
				continue;
			if (MODEL(params.m_pVehicle) == MI_CADDY_VC)
				continue;
			vol = 60;
			m_sQueueSample.m_nSampleIndex = SFX_CAR_STARTER;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 33;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_STARTER);
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			maxDist = 30.0f * 30.0f;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_MaxDistance = 30.0f;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_WEAPON_HIT_VEHICLE:
			m_sQueueSample.m_nSampleIndex =
				m_anRandomTable[m_sQueueSample.m_nEntityIndex % (int32)ARRAY_SIZE(m_anRandomTable)] % 6 +
				SFX_BULLET_CAR_1;
			m_sQueueSample.m_nCounter = 34;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_nPriority = 7;
			m_sQueueSample.m_MaxDistance = 40.0f;
			maxDist = 40.0f * 40.0f;
			vol = m_anRandomTable[3] % 20 + 90;
			break;
		case SOUND_BOMB_TIMED_ACTIVATED:
		case SOUND_91:
		case SOUND_BOMB_ONIGNITION_ACTIVATED:
		case SOUND_BOMB_TICK:
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = SFX_ARM_BOMB;
			maxDist = 50.0f * 50.0f;
			m_sQueueSample.m_nCounter = 36;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_ARM_BOMB);
			m_sQueueSample.m_nPriority = 0;
			m_sQueueSample.m_MaxDistance = 50.0f;
			m_sQueueSample.m_bReflections = TRUE;
			vol = 50;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			break;
		case SOUND_CAR_LIGHT_BREAK:
			m_sQueueSample.m_nCounter = 37;
			m_sQueueSample.m_nSampleIndex = SFX_GLASS_SHARD_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = 9 * SampleManager.GetSampleBaseFrequency(SFX_GLASS_SHARD_1) / 10;
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 3);
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_nPriority = 5;
			maxDist = 30.0f * 30.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = m_anRandomTable[4] % 10 + 30;
			break;
		case SOUND_PLANE_ON_GROUND:
			maxDist = 180.0f * 180.0f;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_LAND_WHEELS;
			m_sQueueSample.m_nCounter = 81;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_JUMBO_LAND_WHEELS);
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 180.0f;
			vol = m_anRandomTable[4] % 25 + 75;
			break;
		case SOUND_CAR_JERK:
			m_sQueueSample.m_nSampleIndex = SFX_SHAG_SUSPENSION;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 87;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SHAG_SUSPENSION);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 3);
			maxDist = 35.0f * 35.0f;
			m_sQueueSample.m_MaxDistance = 35.0f;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_nPriority = 5;
			vol = m_anRandomTable[1] % 15 + 55;
			break;
		case SOUND_CAR_HYDRAULIC_1:
		case SOUND_CAR_HYDRAULIC_2:
			if (EVENT == SOUND_CAR_HYDRAULIC_1)
				m_sQueueSample.m_nFrequency = 15600;
			else
				m_sQueueSample.m_nFrequency = 13118;
			m_sQueueSample.m_nSampleIndex = SFX_SUSPENSION_FAST_MOVE;
			m_sQueueSample.m_nCounter = 51;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			maxDist = 35.0f * 35.0f;
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 3);
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 35.0f;
			m_sQueueSample.m_nPriority = 5;
			vol = m_anRandomTable[0] % 15 + 55;
			break;
		case SOUND_CAR_HYDRAULIC_3:
			maxDist = 35.0f * 35.0f;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = SFX_SUSPENSION_SLOW_MOVE_LOOP;
			m_sQueueSample.m_nCounter = 86;
			bLoop = true;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SUSPENSION_FAST_MOVE);
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_MaxDistance = 35.0f;
			m_sQueueSample.m_nFramesToPlay = 7;
			vol = m_anRandomTable[0] % 15 + 55;
			break;
		case SOUND_WATER_FALL:
			if (m_FrameCounter <= WaterFallFrame)
				continue;
			maxDist = 40.0f * 40.0f;
			WaterFallFrame = m_FrameCounter + 6;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = SFX_SPLASH_1;
			m_sQueueSample.m_nCounter = 15;
			m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 16000;
			m_sQueueSample.m_MaxDistance = 40.0f;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			vol = m_anRandomTable[4] % 20 + 90;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_CAR_BOMB_TICK:
			m_sQueueSample.m_nSampleIndex = SFX_BOMB_BEEP;
			m_sQueueSample.m_nCounter = 80;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_BOMB_BEEP);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = 60;
			m_sQueueSample.m_bReflections = TRUE;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			maxDist = 30.0f * 30.0f;
			break;
		case SOUND_CAR_SPLASH:
			if (EVENTVOL > 150.0f) {
			} else
				continue;
			if (EVENTVOL > 800.0f)
				EVENTVOL = 800.0f;
			eventRelVol = (EVENTVOL - 150.0f) / 650.0f;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = (m_anRandomTable[0] & 1) + SFX_BOAT_SPLASH_1;
			m_sQueueSample.m_nCounter = WaveIndex++;
			if (WaveIndex > 46)
				WaveIndex = 41;
			m_sQueueSample.m_nFrequency = (uint32)(eventRelVol * 7000.0f) + 6000;
			vol = eventRelVol * 35.0f;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			maxDist = 60.0f * 60.0f;
			break;
		case SOUND_CAR_JUMP:
		case SOUND_CAR_JUMP_2: {
			maxDist = 25.0f * 25.0f;
			if (EVENT == SOUND_CAR_JUMP_2) {
				m_sQueueSample.m_nSampleIndex = SFX_TYRE_BURST_B;
				vol = (int32)(60.0f * EVENTVOL) * 2;
				vol = LimitVolume(50.0f, vol);
			} else {
				m_sQueueSample.m_nSampleIndex = SFX_TYRE_BUMP;
				vol = (int32)(100.0f * EVENTVOL) * 4;
				vol = LimitVolume(40.0f, vol);
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = JumpIndex++;
			if (JumpIndex > 85)
				JumpIndex = 82;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TYRE_BUMP);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			if (params.m_VehicleType == VEHICLE_TYPE_BIKE)
				m_sQueueSample.m_nFrequency *= 2;
			m_sQueueSample.m_nPriority = 6;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = 25.0f;
			break;
		}
		case SOUND_CAR_TYRE_POP:
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = SFX_TYRE_BURST;
			m_sQueueSample.m_nCounter = TyreIndex++;
			if (TyreIndex > 94)
				TyreIndex = 91;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TYRE_BURST);
			m_sQueueSample.m_nFrequency += RandomDisplacement(2000);
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 45.0f;
			m_sQueueSample.m_nPriority = 2;
			maxDist = 45.0f * 45.0f;
			vol = m_anRandomTable[4] % 10 + 117;
			break;
		case SOUND_WEAPON_SHOT_FIRED:
			switch (MODEL(params.m_pVehicle)) {
			case MI_POLMAV:
			case MI_HUNTER:
			case (uint32)MI_SEASPAR_VC:
			case (uint32)MI_SPARROW_VC:
			case (uint32)MI_VCNMAV_VC:
			case (uint32)MI_MAVERICK_VC: {
				if (MODEL(params.m_pVehicle) != MI_HUNTER || CPad::GetPad(0)->GetHandBrake() ||
					FindVehicleOfPlayer() != params.m_pVehicle) {
					m_sQueueSample.m_nSampleIndex = SFX_M60_LEFT;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				} else {
					m_sQueueSample.m_nSampleIndex = SFX_ROCKET_LEFT;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				}
				vol = 127;
				maxDist = 120.0f * 120.0f;
				m_sQueueSample.m_nCounter = GunIndex++;
				if (GunIndex > 58)
					GunIndex = 53;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_M60_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
				m_sQueueSample.m_MaxDistance = 120.0f;
				m_sQueueSample.m_nPriority = 2;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			}
			default:
				vol = m_anRandomTable[2] % 7 + 120;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nSampleIndex = SFX_UZI_LEFT;
				maxDist = 120.0f * 120.0f;
				m_sQueueSample.m_nCounter = GunIndex++;
				if (GunIndex > 58)
					GunIndex = 53;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_UZI_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_MaxDistance = 120.0f;
				m_sQueueSample.m_bReflections = TRUE;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				break;
			}
			break;
		case SOUND_TRAIN_DOOR_CLOSE:
		case SOUND_TRAIN_DOOR_OPEN:
			m_sQueueSample.m_nCounter = 59;
			m_sQueueSample.m_nSampleIndex = SFX_AIR_BRAKES;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 11025;
			maxDist = 35.0f * 35.0f;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 5.0f;
			m_sQueueSample.m_MaxDistance = 35.0f;
			vol = m_anRandomTable[1] % 20 + 70;
			break;
		case SOUND_SPLATTER:
			m_sQueueSample.m_nSampleIndex = EVENTVOL + SFX_PED_CRUNCH_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 48;
			m_sQueueSample.m_nFrequency = RandomDisplacement(6000) + 16000;
			maxDist = 40.0f * 40.0f;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_MaxDistance = 40.0f;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			vol = m_anRandomTable[4] % 20 + 55;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_CAR_PED_COLLISION: {
			eventVol = Min(20.0f, EVENTVOL);
			eventVol /= 20.0f;
			uint8 v = eventVol * 127.0f;
			vol = Min(127, 3 * v >> 1);
			if (vol == 0)
				continue;
			m_sQueueSample.m_nCounter = 50;
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
			maxDist = 40.0f * 40.0f;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_FIGHT_1);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			m_sQueueSample.m_MaxDistance = 40.0f;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			break;
		}
		case SOUND_PED_HELI_PLAYER_FOUND:
			pedParams.m_bDistanceCalculated = params.m_bDistanceCalculated;
			pedParams.m_fDistance = params.m_fDistance;
			SetupPedComments(pedParams, SOUND_PED_HELI_PLAYER_FOUND);
			continue;
		case SOUND_PED_VCPA_PLAYER_FOUND:
			pedParams.m_bDistanceCalculated = params.m_bDistanceCalculated;
			pedParams.m_fDistance = params.m_fDistance;
			SetupPedComments(pedParams, SOUND_PED_VCPA_PLAYER_FOUND);
			continue;
		case SOUND_CAR_TANK_TURRET_ROTATE: {
			float turretVol = EVENTVOL;
			if (turretVol > 0.0384f)
				turretVol = 0.0384f;
			m_sQueueSample.m_nSampleIndex = SFX_TANK_TURRET;
			m_sQueueSample.m_nCounter = 79;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			float relVol = turretVol * 26.041666f;
			m_sQueueSample.m_nFrequency = (uint32)(relVol * 3000.0f) + 9000;
			bLoop = true;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			maxDist = 40.0f * 40.0f;
			vol = (int32)(relVol * 37.0f) + 90;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_MaxDistance = 40.0f;
			break;
		}
		default: continue;
		}
		if (params.m_fDistance < maxDist) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				if (bLoop) {
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_bStatic = FALSE;
				} else {
					m_sQueueSample.m_nLoopCount = 1;
					m_sQueueSample.m_bStatic = TRUE;
				}
				if (stereo) {
					if (m_sQueueSample.m_fDistance < 0.2f * m_sQueueSample.m_MaxDistance) {
						m_sQueueSample.m_nPan = 0;
						m_sQueueSample.m_bIs2D = TRUE;
					} else {
						stereo = false;
						m_sQueueSample.m_bIs2D = FALSE;
					}
				} else
					m_sQueueSample.m_bIs2D = FALSE;
				AudioManager.AddSampleToRequestedQueue();
				if (stereo) {
					m_sQueueSample.m_nPan = 127;
					m_sQueueSample.m_nSampleIndex++;
					m_sQueueSample.m_nCounter = GunIndex++;
					if (GunIndex > 58)
						GunIndex = 53;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
	}
}

bool
cAudioManager::ProcessFerryNoise(cVehicleParams &params)
{
	if (params.m_fDistance < 70.0f * 70.0f) {
		if (params.m_fVelocityChange > 0.0f) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			if (params.m_fDistance < 70.0f * 70.0f) {
				float multiplier = (70.0f * 70.0f - params.m_fDistance) / (70.0f * 70.0f);
				m_sQueueSample.m_nVolume = multiplier * 30.0f;
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nSampleIndex = SFX_BOAT_WATER_LOOP;
					m_sQueueSample.m_nCounter = 33;
					m_sQueueSample.m_nPriority = 5;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_BOAT_WATER_LOOP) +
						100 * m_sQueueSample.m_nEntityIndex % 987;
					m_sQueueSample.m_fSpeedMultiplier = 6.0f;
					m_sQueueSample.m_MaxDistance = 70.0f;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 3;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
					m_sQueueSample.m_nFrequency = 12000;
					m_sQueueSample.m_bReflections = FALSE;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nPriority = 3;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_nCounter = 40;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nSampleIndex = SFX_BOAT_V12_LOOP;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_MaxDistance = 120.0f;
					m_sQueueSample.m_nFramesToPlay = 7;
					m_sQueueSample.m_nVolume = multiplier * 45.0f;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessBoatEngine(cVehicleParams &params)
{
	uint32 baseFreq;
	float padRelativeAccelerate, freqModificator, volModificator;
	uint8 baseVol;
	bool isV12 = false, isPlayerVeh;
	if (params.m_fDistance < 120.0f * 120.0f) {
		if (params.m_pVehicle->GetStatus() == STATUS_WRECKED)
			return true;
		uint32 modelIndex = MODEL(params.m_pVehicle);
		switch (modelIndex) {
		case MI_MARQUIS:
		case MI_TROPIC:
			baseFreq = 1782;
			freqModificator = 463.0f;
			volModificator = 30.0f;
			baseVol = 75;
			break;
		case MI_REEFER:
			baseFreq = 3775;
			freqModificator = 715.0f;
			baseVol = 0;
			volModificator = 105.0f;
			break;
		case MI_SPEEDER2:
		case MI_SPEEDER:
		case MI_PREDATOR:
		case MI_YOLA:
		case MI_DINGHY:
		case MI_RIO:
		case MI_SQUALO:
		case MI_JETMAX:
		case MI_SCARAB:
		case MI_COASTG:
		case (uint32)MI_DINGHY_VC:
			baseFreq = 9000;
			freqModificator = 6000.0f;
			volModificator = 30.0f;
			isV12 = true;
			baseVol = 75;
			break;
		default: return true;
		}
		CBoat *boat = (CBoat *)params.m_pVehicle;
		if (!boat)
			return false;
		if (boat->m_nEngineSoundFreq == 0)
			boat->m_nEngineSoundFreq = baseFreq;
		if (FindPlayerVehicle() == params.m_pVehicle) {
			int32 accelerateState = Pads[0].GetAccelerate(), brakeState = Pads[0].GetBrake();
			padRelativeAccelerate =
				(int16)((int16)accelerateState > (int16)brakeState ? accelerateState : brakeState) / 255.0f;
			isPlayerVeh = true;
		} else {
			isPlayerVeh = false;
			padRelativeAccelerate = Max(Abs(boat->m_fGasPedal), Abs(boat->m_fBrakePedal));
		}
		uint32 freq = baseFreq + (uint32)(padRelativeAccelerate * freqModificator);
		int32 vol = baseVol + (uint8)(padRelativeAccelerate * volModificator);
		if (!boat->bPropellerInWater)
			freq = 9 * freq >> 3;
		if (isPlayerVeh) {
			if (freq > boat->m_nEngineSoundFreq) {
				if (isV12)
					freq = Min(freq, (uint32)boat->m_nEngineSoundFreq + 100);
				else
					freq = Min(freq, (uint32)boat->m_nEngineSoundFreq + 15);
			} else {
				if (isV12)
					freq = Max(freq, (uint32)boat->m_nEngineSoundFreq - 100);
				else
					freq = Max(freq, (uint32)boat->m_nEngineSoundFreq - 15);
			}
			if (vol > boat->m_nEngineSoundVolume)
				vol = Min(vol, boat->m_nEngineSoundVolume + 3);
			else
				vol = Max(vol, boat->m_nEngineSoundVolume - 3);
		}
		float speed = boat->GetMoveSpeed().Magnitude2D();
		if (vol > 0 &&
			(isPlayerVeh || boat->AreThereAnyPassengers() || (boat->pDriver && boat->pDriver->bIsVisible != false))) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 120.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				if (m_sQueueSample.m_nVolume > MAX_VOLUME)
					m_sQueueSample.m_nVolume = MAX_VOLUME;
				if (!isPlayerVeh && speed < 0.01f)
					m_sQueueSample.m_nVolume >>= 2;
				m_sQueueSample.m_nFrequency = freq;
				m_sQueueSample.m_nCounter = 40;
				if (isV12)
					m_sQueueSample.m_nSampleIndex = SFX_BOAT_V12_LOOP;
				else
					m_sQueueSample.m_nSampleIndex = SFX_BOAT_CRUISER_LOOP;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 2.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				m_sQueueSample.m_nFramesToPlay = 7;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		if (modelIndex == MI_REEFER) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(80, 120.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0 && (isPlayerVeh || boat->AreThereAnyPassengers() || boat->pDriver)) {
				m_sQueueSample.m_nFrequency = 6000;
				m_sQueueSample.m_nCounter = 39;
				m_sQueueSample.m_nSampleIndex = SFX_FISHING_BOAT_IDLE;
				m_sQueueSample.m_nFrequency += (m_sQueueSample.m_nEntityIndex * 65536) % 1000;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_fSpeedMultiplier = 2.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				m_sQueueSample.m_nFramesToPlay = 7;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		if (isPlayerVeh) {
			boat->m_nEngineSoundVolume = vol;
			boat->m_nEngineSoundFreq = freq;
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessJetskiEngine(cVehicleParams &params)
{
	static uint32 LastFreq = 5000; // 486734
	static uint8 LastVol = 0; // 486738
	uint32 freq;
	int32 vol;
	bool isPlayerVeh;
	if (params.m_fDistance < 120.0f * 120.0f) {
		CBoat *boat = (CBoat *)params.m_pVehicle;
		if (boat->GetStatus() == STATUS_WRECKED)
			return true;
		if (!boat->pDriver)
			return false;
		float freqModificator = 3000.0f, volModificator = 27.0f;
		if (!boat)
			return false;
		CVehicle *playerVehicle = FindPlayerVehicle();
		if (playerVehicle == params.m_pVehicle) {
			float relativeSpeed = playerVehicle->GetMoveSpeed().Magnitude();
			if (relativeSpeed > 1.0f)
				relativeSpeed = 1.0f;
			freq = (uint32)(relativeSpeed * freqModificator) + 5000;
			vol = (uint8)(relativeSpeed * volModificator) + 100;
			if (boat->m_fLeanUDInput > 0.5f)
				freq += 500;
			int32 accelerateState = Pads[0].GetAccelerate(), brakeState = Pads[0].GetBrake();
			float padRelativeAccelerate =
				(int16)((int16)accelerateState > (int16)brakeState ? accelerateState : brakeState) / 255.0f;
			isPlayerVeh = true;
		} else {
			isPlayerVeh = false;
			float relativeSpeed = Max(Abs(boat->m_fGasPedal), Abs(boat->m_fBrakePedal));
			freq = (uint32)(relativeSpeed * freqModificator) + 5000;
			vol = (uint8)(relativeSpeed * volModificator) + 100;
		}
		int32 extraFreq = boat->m_boat_unused3 < 5 ? 0 : 1500;
		if (isPlayerVeh) {
			if (freq > LastFreq)
				freq = Min(freq, LastFreq + 25);
			else
				freq = Max(freq, LastFreq - 100);
			if (vol > LastVol)
				vol = Min(vol, LastVol + 3);
			else
				vol = Max(vol, LastVol - 3);
		}
		if (vol > 0 &&
			(isPlayerVeh || boat->AreThereAnyPassengers() || (boat->pDriver && boat->pDriver->bIsVisible != false))) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 120.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nVolume += 50;
				if (m_sQueueSample.m_nVolume > MAX_VOLUME)
					m_sQueueSample.m_nVolume = MAX_VOLUME;
				m_sQueueSample.m_nFrequency = freq + extraFreq;
				m_sQueueSample.m_nCounter = 40;
				m_sQueueSample.m_nSampleIndex = SFX_BOAT_CRUISER_LOOP;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 2.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				m_sQueueSample.m_nFramesToPlay = 7;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		if (isPlayerVeh) {
			LastVol = vol;
			LastFreq = freq;
		}
		return true;
	}
	return false;
}
static uint8 gJumboVolOffsetPercentage = 0; // 486739

bool
cAudioManager::ProcessBoatMovingOverWater(cVehicleParams &params)
{
	if (params.m_fDistance < 50.0f * 50.0f) {
		CBoat *boat = (CBoat *)params.m_pVehicle;
		float velocityChange = Abs(params.m_fVelocityChange);
		if (velocityChange > 0.0005f && boat->bBoatInWater) {
			{
				float multiplier = (Min(0.75f, velocityChange) - 0.0005f) * 1.3342229f;
				CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
				uint8 vol = multiplier * 30.0f;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 50.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = 38;
					m_sQueueSample.m_nSampleIndex = SFX_BOAT_WATER_LOOP;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 3;
					m_sQueueSample.m_nFrequency = (uint32)(multiplier * 6050.0f) + 16000;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_MaxDistance = 50.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 6;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessVehicleOnWater(cVehicleParams &params)
{
	if (params.m_fDistance < 50.0f * 50.0f) {
		float velocityChange = Abs(params.m_fVelocityChange);
		if (velocityChange > 0.0005f && params.m_pVehicle->bTouchesWater) {
			{
				float multiplier = (Min(0.75f, velocityChange) - 0.0005f) * 1.3342229f;
				multiplier += multiplier;
				CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
				uint8 vol = multiplier * 30.0f;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 50.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > MAX_VOLUME)
					m_sQueueSample.m_nVolume = MAX_VOLUME;
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = 38;
					m_sQueueSample.m_nSampleIndex = SFX_BOAT_WATER_LOOP;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 3;
					m_sQueueSample.m_nFrequency = (uint32)(multiplier * 6050.0f) + 16000;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_MaxDistance = 50.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 6;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

void
cAudioManager::ProcessPlane(cVehicleParams &params)
{
	switch (params.m_nIndex + 170) {
	case 280: ProcessJumbo(params); break;
	case (uint32)-962: ProcessCesna(params); break;
	default: break;
	}
}

void
DoJumboVolOffset()
{
	if (!(AudioManager.m_FrameCounter % (AudioManager.m_anRandomTable[0] % 6 + 3)))
		gJumboVolOffsetPercentage = AudioManager.m_anRandomTable[1] % 60;
}

void
cAudioManager::ProcessJumbo(cVehicleParams &params)
{
	if (params.m_fDistance < 440.0f * 440.0f) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		CPlane *plane = (CPlane *)params.m_pVehicle;
		DoJumboVolOffset();
		float position = PLANE_POS(plane);
		if (position > CPlane::mspInst->TakeOffPoint) {
			if (position > CPlane::mspInst->TakeOffPoint + 300.0f) {
				if (position > CPlane::mspInst->LandingPoint - 350.0f) {
					if (position > CPlane::mspInst->LandingPoint) {
						if (plane->m_fSpeed > 0.103344f)
							ProcessJumboDecel(plane);
						else
							ProcessJumboTaxi();
					} else
						ProcessJumboLanding(plane);
				} else
					ProcessJumboFlying();
			} else
				ProcessJumboTakeOff(plane);
		} else if (plane->m_fSpeed > 0.103344f)
			ProcessJumboAccel(plane);
		else
			ProcessJumboTaxi();
	}
}

void
cAudioManager::ProcessJumboTaxi()
{
	if (SetupJumboFlySound(20))
		if (SetupJumboTaxiSound(75))
			SetupJumboWhineSound(18, 29500);
}

void
cAudioManager::ProcessJumboAccel(CPlane *plane)
{
	if (SetupJumboFlySound(20)) {
		float modificator = Min(1.0f, (plane->m_fSpeed - 0.103344f) * 1.6760077f);
		if (SetupJumboRumbleSound(127.0f * modificator) && SetupJumboTaxiSound((1.0f - modificator) * 75.0f)) {
			uint8 vol;
			uint32 engineFreq;
			if (modificator >= 0.2f) {
				vol = 127;
				modificator = 1.0f;
				engineFreq = 22050;
			} else {
				modificator *= 5.0f;
				vol = 127.0f * modificator;
				engineFreq = (uint32)(modificator * 6050.0f) + 16000;
			}
			SetupJumboEngineSound(vol, engineFreq);
			SetupJumboWhineSound(18, (uint32)(modificator * 14600.0f) + 29500);
		}
	}
}

void
cAudioManager::ProcessJumboTakeOff(CPlane *plane)
{
	float modificator = (PLANE_POS(plane) - CPlane::mspInst->TakeOffPoint) / 300.0f;
	float invModificator = 1.0f - modificator;
	if (SetupJumboFlySound((int32)(modificator * 107.0f) + 20))
		if (SetupJumboRumbleSound(invModificator * 127.0f))
			if (SetupJumboEngineSound(127, 22050))
				SetupJumboWhineSound(invModificator * 18.0f, 44100);
}

void
cAudioManager::ProcessJumboFlying()
{
	if (SetupJumboFlySound(127))
		SetupJumboEngineSound(63, 22050);
}

void
cAudioManager::ProcessJumboLanding(CPlane *plane)
{
	float modificator = (CPlane::mspInst->LandingPoint - PLANE_POS(plane)) / 350.0f;
	if (SetupJumboFlySound((int32)(modificator * 107.0f) + 20)) {
		if (SetupJumboTaxiSound((1.0f - modificator) * 75.0f)) {
			SetupJumboEngineSound(127, 22050);
			uint32 freq = (uint32)(modificator * 14600.0f) + 29500;
			SetupJumboWhineSound((1.0f - modificator) * 18.0f, freq);
		}
	}
}

void
cAudioManager::ProcessJumboDecel(CPlane *plane)
{
	if (SetupJumboFlySound(20) && SetupJumboTaxiSound(75)) {
		float modificator = Min(1.0f, (plane->m_fSpeed - 0.103344f) * 1.6760077f);
		SetupJumboEngineSound(127.0f * modificator, (uint32)(modificator * 6050.0f) + 16000);
		SetupJumboWhineSound(18, 29500);
	}
}

bool
cAudioManager::SetupJumboTaxiSound(uint8 vol)
{
	if (m_sQueueSample.m_fDistance < 180.0f) {
		float ratio = m_sQueueSample.m_fDistance / 180.0f;
		vol = (vol >> 1) + (int32)(ratio * (vol >> 1));
		if (ratio < 0.7f)
			vol -= vol * gJumboVolOffsetPercentage / 100;
		m_sQueueSample.m_nVolume = ComputeVolume(vol, 180.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 1;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_TAXI;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_nFrequency = GetJumboTaxiFreq();
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 180.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 4;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::SetupJumboWhineSound(uint8 emittingVol, uint32 freq)
{
	if (m_sQueueSample.m_fDistance < 170.0f) {
		m_sQueueSample.m_nVolume = ComputeVolume(emittingVol, 170.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 2;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_WHINE;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_nFrequency = freq;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 170.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 4;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::SetupJumboEngineSound(uint8 vol, uint32 freq)
{
	if (m_sQueueSample.m_fDistance < 180.0f) {
		uint8 emittingVol = vol - vol * gJumboVolOffsetPercentage / 100;
		m_sQueueSample.m_nVolume = ComputeVolume(emittingVol, 180.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 3;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_ENGINE;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_nFrequency = freq;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 180.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 4;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::SetupJumboFlySound(uint8 emittingVol)
{
	if (m_sQueueSample.m_fDistance < 440.0f) {
		m_sQueueSample.m_nVolume = ComputeVolume(emittingVol, 440.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 0;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_DIST_FLY;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_JUMBO_DIST_FLY);
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 440.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::SetupJumboRumbleSound(uint8 emittingVol)
{
	if (m_sQueueSample.m_fDistance < 240.0f) {
		m_sQueueSample.m_nVolume = ComputeVolume(emittingVol, 240.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 5;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_RUMBLE;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = TRUE;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_JUMBO_RUMBLE);
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 240.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 12;
			m_sQueueSample.m_nPan = 0;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
			m_sQueueSample.m_nCounter = 6;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_RUMBLE;
			m_sQueueSample.m_nFrequency += 200;
			m_sQueueSample.m_nPan = 127;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

int32
cAudioManager::GetJumboTaxiFreq()
{
	float ratio = m_sQueueSample.m_fDistance / 180.0f;
	return (uint32)(ratio * 10950.0f) + 22050;
}

bool
cAudioManager::ProcessFork(cVehicleParams &params)
{
	if (!((CAutomobile *)params.m_pVehicle)->m_bForkMoving)
		return false;
	CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	if (m_sQueueSample.m_fDistance < 40.0f) {
		m_sQueueSample.m_nVolume = ComputeVolume(60, 40.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nFrequency = 5000;
			m_sQueueSample.m_nCounter = 40;
			m_sQueueSample.m_nSampleIndex = SFX_BOAT_CRUISER_LOOP;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = 120.0f;
			m_sQueueSample.m_nFramesToPlay = 7;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

// peds of other players: entity type 7
void
cAudioManager::ProcessNetPed(CPhysical *ped)
{
	cNetPedParams params;
	m_sQueueSample.m_vecPos = ped->GetPosition();
	params.m_bDistanceCalculated = FALSE;
	params.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
	params.m_pPed = (CNetPed *)ped;
	ProcessNetPedOneShots(params);
}

// a copy of ProcessPedOneShots for the weapons, steps and blows. Only the first sound of the frame is played: the
// queueing stands behind the loop
void
cAudioManager::ProcessNetPedOneShots(cNetPedParams &params)
{
	static uint8 iSound = 21;
	uint8 vol;
	float maxDistSquared;
	uint8 narrowSoundRange;
	bool stereo;
	uint32 soundParams;
	uint16 i;
	for (i = 0; i < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; i++) {
		narrowSoundRange = FALSE;
		stereo = false;
		m_sQueueSample.m_bReflections = FALSE;
		switch (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i]) {
		case SOUND_WEAPON_SHOT_FIRED:
			if (!params.m_pPed->m_nWeaponType)
				continue;
			switch (params.m_pPed->m_nWeaponType) {
			case WEAPONTYPE_PYTHON:
				m_sQueueSample.m_nSampleIndex = SFX_PYTHON_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_PYTHON_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = 127;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_COLT45:
				m_sQueueSample.m_nSampleIndex = SFX_COLT45_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_COLT45_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[1] % 10 + 105;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_ROCKET:
			case WEAPONTYPE_ROCKETLAUNCHER:
				m_sQueueSample.m_nSampleIndex = SFX_ROCKET_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_ROCKET_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 1;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[0] % 20 + 95;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_FLAMETHROWER:
				m_sQueueSample.m_nSampleIndex = SFX_FLAMETHROWER;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = 9;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_FLAMETHROWER) +
					(10 * m_sQueueSample.m_nEntityIndex & 2047);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_MaxDistance = 60.0f;
				vol = 105;
				maxDistSquared = 60.0f * 60.0f;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nFramesToPlay = 6;
				m_sQueueSample.m_bStatic = FALSE;
				stereo = false;
				break;
			case WEAPONTYPE_M60:
			case WEAPONTYPE_HELICANNON:
				m_sQueueSample.m_nSampleIndex = SFX_M60_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_M60_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = 127;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_MP5:
				m_sQueueSample.m_nSampleIndex = SFX_MP5_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_MP5_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 113;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_TEC9:
				m_sQueueSample.m_nSampleIndex = SFX_TEC_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = RandomDisplacement(500) + 17000;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 85;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_SILENCED_INGRAM:
				m_sQueueSample.m_nSampleIndex = SFX_TEC_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 34000;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 85;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_RUGER:
				m_sQueueSample.m_nSampleIndex = SFX_RUGER_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_RUGER_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 105;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_M4:
				m_sQueueSample.m_nSampleIndex = SFX_RUGER_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 43150;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 105;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_MINIGUN:
				m_sQueueSample.m_nSampleIndex = SFX_UZI_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_UZI_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 113;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_SNIPERRIFLE:
			case WEAPONTYPE_LASERSCOPE:
				m_sQueueSample.m_nSampleIndex = SFX_SNIPER_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				if (params.m_pPed->m_nWeaponType == WEAPONTYPE_SNIPERRIFLE)
					m_sQueueSample.m_nFrequency = 25472;
				else
					m_sQueueSample.m_nFrequency = 20182;
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[4] % 10 + 115;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = FALSE;
				stereo = true;
				break;
			case WEAPONTYPE_SPAS12_SHOTGUN:
				m_sQueueSample.m_nSampleIndex = SFX_SPAS12_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SPAS12_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[2] % 10 + 115;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_SHOTGUN:
			case WEAPONTYPE_STUBBY_SHOTGUN:
				m_sQueueSample.m_nSampleIndex = SFX_SPAS12_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SPAS12_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[2] % 10 + 115;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = false;
				break;
			default: continue;
			}
			break;
		case SOUND_WEAPON_CHAINSAW_MADECONTACT:
			if (!SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW)) {
				SampleManager.LoadSampleBank(SFX_BANK_CAR_CHAINSAW);
				continue;
			}
			m_sQueueSample.m_nSampleIndex = SFX_CAR_CHAINSAW_ATTACK;
			m_sQueueSample.m_nBankIndex = SFX_BANK_CAR_CHAINSAW;
			m_sQueueSample.m_nCounter = 68;
			m_sQueueSample.m_nFrequency = RandomDisplacement(500) + 22000;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			vol = 100;
			maxDistSquared = 60.0f * 60.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_CHAINSAW_ATTACK:
			if (!SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW)) {
				SampleManager.LoadSampleBank(SFX_BANK_CAR_CHAINSAW);
				continue;
			}
			m_sQueueSample.m_nSampleIndex = SFX_CAR_CHAINSAW_ATTACK;
			m_sQueueSample.m_nBankIndex = SFX_BANK_CAR_CHAINSAW;
			m_sQueueSample.m_nCounter = 68;
			m_sQueueSample.m_nFrequency = 27000;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			vol = 100;
			maxDistSquared = 60.0f * 60.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_CHAINSAW_IDLE:
			if (!SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW)) {
				SampleManager.LoadSampleBank(SFX_BANK_CAR_CHAINSAW);
				continue;
			}
			m_sQueueSample.m_nSampleIndex = SFX_CAR_CHAINSAW_IDLE;
			m_sQueueSample.m_nBankIndex = SFX_BANK_CAR_CHAINSAW;
			m_sQueueSample.m_nCounter = 70;
			m_sQueueSample.m_nFrequency = 27000;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 50.0f;
			vol = 100;
			maxDistSquared = 50.0f * 50.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_RELOAD:
			switch ((uint32)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i]) {
			case WEAPONTYPE_COLT45:
			case WEAPONTYPE_PYTHON:
				m_sQueueSample.m_nSampleIndex = SFX_PISTOL_RELOAD;
				narrowSoundRange = TRUE;
				vol = 75;
				m_sQueueSample.m_nCounter = iSound++;
				m_sQueueSample.m_nFrequency =
					SampleManager.GetSampleBaseFrequency(SFX_PISTOL_RELOAD) + RandomDisplacement(300);
				break;
			case WEAPONTYPE_TEC9:
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_SILENCED_INGRAM:
			case WEAPONTYPE_MP5:
			case WEAPONTYPE_M4:
			case WEAPONTYPE_M60:
			case WEAPONTYPE_HELICANNON:
				m_sQueueSample.m_nSampleIndex = SFX_AK47_RELOAD;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nCounter = iSound++;
				vol = 75;
				m_sQueueSample.m_nFrequency = 39243;
				break;
			case WEAPONTYPE_SHOTGUN:
			case WEAPONTYPE_SPAS12_SHOTGUN:
			case WEAPONTYPE_STUBBY_SHOTGUN:
			case WEAPONTYPE_RUGER:
				m_sQueueSample.m_nSampleIndex = SFX_AK47_RELOAD;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nCounter = iSound++;
				vol = 75;
				m_sQueueSample.m_nFrequency = 30290;
				break;
			case WEAPONTYPE_ROCKET:
			case WEAPONTYPE_ROCKETLAUNCHER:
				m_sQueueSample.m_nSampleIndex = SFX_ROCKET_RELOAD;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nCounter = iSound++;
				vol = 75;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_ROCKET_RELOAD);
				break;
			case WEAPONTYPE_SNIPERRIFLE:
			case WEAPONTYPE_LASERSCOPE:
				m_sQueueSample.m_nSampleIndex = SFX_RIFLE_RELOAD;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nCounter = iSound++;
				vol = 75;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_RIFLE_RELOAD);
				break;
			default: continue;
			}
			m_sQueueSample.m_nFrequency += RandomDisplacement(300);
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_STEP_START:
		case SOUND_STEP_END:
			if (params.m_pPed->GetState()->m_nPedState == PED_JUMP ||
				params.m_pPed->GetState()->m_nPedState == PED_FALL)
				continue;
			vol = m_anRandomTable[3] % 15 + 80;
			maxDistSquared = 20.0f * 20.0f;
			switch (params.m_pPed->GetState()->m_nSurfaceTouched) {
			case SURFACE_GRASS:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_GRASS) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[1] % 4 + SFX_FOOTSTEP_GRASS_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_GRASS;
				} else {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + SFX_FOOTSTEP_CONCRETE_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				}
				break;
			case SURFACE_HEDGE:
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 3 + SFX_COL_VEG_1;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				break;
			case SURFACE_SAND:
			case SURFACE_SAND_BEACH:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_SAND) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 4 + SFX_FOOTSTEP_SAND_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_SAND;
				} else {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + SFX_FOOTSTEP_CONCRETE_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				}
				break;
			case SURFACE_GRAVEL:
			case SURFACE_MUD_DRY:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_GRAVEL) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 5 + SFX_FOOTSTEP_GRAVEL_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_GRAVEL;
				} else {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + SFX_FOOTSTEP_CONCRETE_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				}
				break;
			case SURFACE_WOOD_CRATES:
			case SURFACE_WOOD_BENCH:
			case SURFACE_WOOD_SOLID:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_WOOD) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + SFX_FOOTSTEP_WOOD_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_WOOD;
				} else {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + SFX_FOOTSTEP_CONCRETE_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				}
				break;
			case SURFACE_CAR:
			case SURFACE_GARAGE_DOOR:
			case SURFACE_CAR_PANEL:
			case SURFACE_THICK_METAL_PLATE:
			case SURFACE_SCAFFOLD_POLE:
			case SURFACE_LAMP_POST:
			case SURFACE_FIRE_HYDRANT:
			case SURFACE_GIRDER:
			case SURFACE_METAL_CHAIN_FENCE:
			case SURFACE_CONTAINER:
			case SURFACE_NEWS_VENDOR:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_METAL) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[0] % 5 + SFX_FOOTSTEP_METAL_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_METAL;
				} else {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + SFX_FOOTSTEP_CONCRETE_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				}
				break;
			case SURFACE_WATER:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_WATER) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 4 + SFX_FOOTSTEP_WATER_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_WATER;
				} else {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + SFX_FOOTSTEP_CONCRETE_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				}
				break;
			default:
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + SFX_FOOTSTEP_CONCRETE_1;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				break;
			}
			m_sQueueSample.m_nCounter =
				m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] - SOUND_STEP_START + 1;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency / 17);
			switch (params.m_pPed->GetState()->m_nMoveState) {
			case PEDMOVE_WALK:
			case PEDMOVE_THROWN:
				m_sQueueSample.m_nFrequency = 9 * m_sQueueSample.m_nFrequency / 10;
				vol >>= 2;
				break;
			case PEDMOVE_RUN:
				m_sQueueSample.m_nFrequency = 11 * m_sQueueSample.m_nFrequency / 10;
				vol >>= 1;
				break;
			case PEDMOVE_SPRINT: m_sQueueSample.m_nFrequency = 12 * m_sQueueSample.m_nFrequency / 10; break;
			default: break;
			}
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 20.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_WEAPON_BAT_ATTACK:
		case SOUND_WEAPON_KNIFE_ATTACK:
			soundParams = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			if ((uint8)soundParams == ENTITY_TYPE_PED) {
				switch (soundParams >> 8) {
				case WEAPONTYPE_SCREWDRIVER:
				case WEAPONTYPE_KNIFE:
				case WEAPONTYPE_CLEAVER:
				case WEAPONTYPE_MACHETE:
				case WEAPONTYPE_KATANA:
					if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_WEAPON_KNIFE_ATTACK)
						m_sQueueSample.m_nSampleIndex = SFX_KNIFE_SLASH;
					else
						m_sQueueSample.m_nSampleIndex = SFX_KNIFE_STAB;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
					m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
					break;
				case WEAPONTYPE_HAMMER:
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 2 + SFX_HAMMER_HIT_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
					m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
					break;
				default:
					m_sQueueSample.m_nSampleIndex = SFX_BAT_HIT_LEFT;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = RandomDisplacement(2000) + 22000;
					stereo = true;
					break;
				}
			} else {
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 4 + SFX_COL_CAR_PANEL_1;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			}
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = m_anRandomTable[2] % 20 + 100;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_FIGHT_37:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_38:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_39:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_40:
		case SOUND_187:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_2;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_41:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_2;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_42:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_2;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_43:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_4;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_44:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_4;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_45:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_4;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_46:
		case SOUND_188:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_5;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_47:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_5;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_48:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_5;
			m_sQueueSample.m_nFrequency = 20000;
		AddFightSound:
			soundParams = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			if ((uint8)soundParams == ENTITY_TYPE_PED) {
				if (soundParams >> 8 == WEAPONTYPE_BRASSKNUCKLE)
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 2 + SFX_HAMMER_HIT_1;
			} else {
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 4 + SFX_COL_CAR_PANEL_1;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = m_anRandomTable[3] % 26 + 100;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		default: continue;
		}
		break;
	}
	if (narrowSoundRange && iSound > 60)
		iSound = 21;
	if (params.m_fDistance < maxDistSquared) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			if (stereo) {
				if (m_sQueueSample.m_fDistance < 0.2f * m_sQueueSample.m_MaxDistance) {
					m_sQueueSample.m_bIs2D = TRUE;
					m_sQueueSample.m_nPan = 0;
				} else
					stereo = false;
			}
			AudioManager.AddSampleToRequestedQueue();
			if (stereo) {
				m_sQueueSample.m_nPan = 127;
				m_sQueueSample.m_nSampleIndex++;
				if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_WEAPON_SHOT_FIRED &&
					params.m_pPed->m_nWeaponType == WEAPONTYPE_FLAMETHROWER)
					m_sQueueSample.m_nCounter++;
				else {
					m_sQueueSample.m_nCounter = iSound++;
					if (iSound > 60)
						iSound = 21;
				}
				AudioManager.AddSampleToRequestedQueue();
			}
		}
	}
}

void
cAudioManager::ProcessPed(CPhysical *ped)
{
	cPedParams params;
	m_sQueueSample.m_vecPos = ped->GetPosition();
	params.m_bDistanceCalculated = FALSE;
	params.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
	params.m_pPed = (CPed *)ped;
	ProcessPedOneShots(params);
}

int32 unk_48673C = 0; // not used

void
cAudioManager::ProcessPedOneShots(cPedParams &params)
{
	static uint8 iSound = 21;
	static uint32 iSplashFrame = 0;
	uint8 vol;
	float maxDistSquared;
	uint8 narrowSoundRange;
	bool stereo;
	CWeapon *weapon = nil;
	uint32 soundParams;
	for (uint16 i = 0; i < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; i++) {
		narrowSoundRange = FALSE;
		stereo = false;
		m_sQueueSample.m_bReflections = FALSE;
		// the last argument of PlayOneShot is a factor of the frequency
		float slowness = 1.0f / m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afFrequencyFactor[i];
		switch (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i]) {
		case SOUND_FRONTEND_HURRICANE: {
			if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] > 800.0f)
				m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] = 800.0f;
			float factor = (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] - 150.0f) / 650.0f;
			m_sQueueSample.m_nSampleIndex = SFX_HURRICANE_SPLASH;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nFrequency = factor * 4000.0f + 20000.0f;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			vol = factor * 60.0f;
			maxDistSquared = 60.0f * 60.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_nFramesToPlay = 5;
			stereo = false;
			break;
		}
		case SOUND_CAR_SPLASH:
			m_sQueueSample.m_nSampleIndex = SFX_FOOTSTEP_WATER;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			m_sQueueSample.m_nFrequency = 14000;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			vol = 60;
			maxDistSquared = 60.0f * 60.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_nFramesToPlay = 0;
			break;
		case SOUND_SHIRT_WIND_FLAP:
			if (!params.m_pPed->IsPlayer() || !params.m_pPed->m_pMyVehicle)
				continue;
			if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] > 0.0f) {
				if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] > 1.0f)
					m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] = 1.0f;
				vol = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] * 90.0f;
			} else
				continue;
			switch (params.m_pPed->m_pMyVehicle->GetModelIndex()) {
			case MI_ANGEL:
			case MI_FREEWAY:
				m_sQueueSample.m_nSampleIndex = SFX_CAR_WIND_17;
				m_sQueueSample.m_nBankIndex = SFX_BANK_VTWIN;
				break;
			case MI_PCJ600:
				m_sQueueSample.m_nSampleIndex = SFX_CAR_WIND_20;
				m_sQueueSample.m_nBankIndex = SFX_BANK_SPORTS_BIKE;
				break;
			case MI_SANCHEZ:
				m_sQueueSample.m_nSampleIndex = SFX_CAR_WIND_19;
				m_sQueueSample.m_nBankIndex = SFX_BANK_HONDA250;
				break;
			case MI_FAGGIO:
			case MI_SCOOTER_968:
			case MI_SCOOTER_969:
				m_sQueueSample.m_nSampleIndex = SFX_CAR_WIND_18;
				m_sQueueSample.m_nBankIndex = SFX_BANK_MOPED;
				break;
			default: continue;
			}
			m_sQueueSample.m_nCounter = 71;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 15.0f;
			maxDistSquared = 15.0f * 15.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_MINIGUN_ATTACK:
			m_sQueueSample.m_nSampleIndex = SFX_MINIGUN_FIRE_RIGHT;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 68;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_MINIGUN_FIRE_RIGHT);
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 150.0f;
			vol = 127;
			maxDistSquared = 150.0f * 150.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_MINIGUN_2:
			m_sQueueSample.m_nSampleIndex = SFX_MINIGUN_FIRE_LEFT;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 69;
			m_sQueueSample.m_nFrequency = 18569;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 150.0f;
			vol = 127.0f * m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			maxDistSquared = 150.0f * 150.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_MINIGUN_3:
			m_sQueueSample.m_nSampleIndex = SFX_MINIGUN_STOP;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_MINIGUN_STOP);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 150.0f;
			vol = 127;
			maxDistSquared = 150.0f * 150.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_GOLF_CLUB_SWING:
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nSampleIndex = SFX_GOLF_CLUB_SWING;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GOLF_CLUB_SWING);
			m_sQueueSample.m_nPriority = 0;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 100.0f;
			vol = 127;
			maxDistSquared = 100.0f * 100.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = FALSE;
			break;
		case SOUND_SKATING: {
			uint8 volume = (uint32)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			uint32 kind = (uint32)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] >> 8;
			m_sQueueSample.m_nSampleIndex = (m_anRandomTable[3] & 1) + SFX_SKATE_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nFrequency = m_anRandomTable[1] % 1000 + 17000;
			if (kind == 2)
				m_sQueueSample.m_nFrequency = 3 * m_sQueueSample.m_nFrequency >> 2;
			m_sQueueSample.m_nPriority = 6;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 20.0f;
			vol = m_anRandomTable[2] % 20 + 70;
			vol = vol * volume / (uint32)MAX_VOLUME;
			maxDistSquared = 20.0f * 20.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		}
		case SOUND_STEP_START:
		case SOUND_STEP_END:
		case SOUND_FALL_LAND:
		case SOUND_FALL_COLLAPSE:
			if (params.m_pPed->bIsInTheAir)
				continue;
			vol = m_anRandomTable[3] % 15 + 80;
			if (FindPlayerPed() != m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_pEntity)
				vol >>= 1;
			maxDistSquared = 20.0f * 20.0f;
			switch (params.m_pPed->m_nSurfaceTouched) {
			case SURFACE_GRASS:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_GRASS) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[1] % 4 + SFX_FOOTSTEP_GRASS_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_GRASS;
					break;
				}
				goto concrete;
			case SURFACE_HEDGE:
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 3 + SFX_COL_VEG_1;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				break;
			case SURFACE_SAND:
			case SURFACE_SAND_BEACH:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_SAND) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 4 + SFX_FOOTSTEP_SAND_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_SAND;
					break;
				}
				goto concrete;
			case SURFACE_GRAVEL:
			case SURFACE_MUD_DRY:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_GRAVEL) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 5 + SFX_FOOTSTEP_GRAVEL_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_GRAVEL;
					break;
				}
				goto concrete;
			case SURFACE_WOOD_CRATES:
			case SURFACE_WOOD_BENCH:
			case SURFACE_WOOD_SOLID:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_WOOD) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + SFX_FOOTSTEP_WOOD_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_WOOD;
					break;
				}
				goto concrete;
			case SURFACE_CAR:
			case SURFACE_GARAGE_DOOR:
			case SURFACE_CAR_PANEL:
			case SURFACE_THICK_METAL_PLATE:
			case SURFACE_SCAFFOLD_POLE:
			case SURFACE_LAMP_POST:
			case SURFACE_FIRE_HYDRANT:
			case SURFACE_GIRDER:
			case SURFACE_METAL_CHAIN_FENCE:
			case SURFACE_CONTAINER:
			case SURFACE_NEWS_VENDOR:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_METAL) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[0] % 5 + SFX_FOOTSTEP_METAL_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_METAL;
					break;
				}
				goto concrete;
			case SURFACE_WATER:
				vol = m_anRandomTable[3] % 15 + 30;
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_WATER) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 4 + SFX_FOOTSTEP_WATER_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_WATER;
					break;
				}
				goto concrete;
			default:
			concrete:
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + SFX_FOOTSTEP_CONCRETE_1;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				break;
			}
			m_sQueueSample.m_nCounter =
				m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] - SOUND_STEP_START + 1;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency / 17);
			switch (params.m_pPed->m_nMoveState) {
			case PEDMOVE_WALK:
			case PEDMOVE_THROWN:
				m_sQueueSample.m_nFrequency = 9 * m_sQueueSample.m_nFrequency / 10;
				vol >>= 2;
				break;
			case PEDMOVE_RUN:
				m_sQueueSample.m_nFrequency = 11 * m_sQueueSample.m_nFrequency / 10;
				vol >>= 1;
				break;
			case PEDMOVE_SPRINT: m_sQueueSample.m_nFrequency = 12 * m_sQueueSample.m_nFrequency / 10; break;
			default: break;
			}
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 20.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_WEAPON_AK47_BULLET_ECHO: {
			uint32 weaponType = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			switch (weaponType) {
			case WEAPONTYPE_SPAS12_SHOTGUN: m_sQueueSample.m_nSampleIndex = SFX_SPAS12_TAIL_LEFT; break;
			case WEAPONTYPE_M60:
			case WEAPONTYPE_HELICANNON: m_sQueueSample.m_nSampleIndex = SFX_SPAS12_TAIL_LEFT; break;
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_MP5: m_sQueueSample.m_nSampleIndex = SFX_UZI_END_LEFT; break;
			case WEAPONTYPE_TEC9:
			case WEAPONTYPE_SILENCED_INGRAM: m_sQueueSample.m_nSampleIndex = SFX_TEC_TAIL; break;
			case WEAPONTYPE_M4:
			case WEAPONTYPE_RUGER:
			case WEAPONTYPE_SNIPERRIFLE:
			case WEAPONTYPE_LASERSCOPE: m_sQueueSample.m_nSampleIndex = SFX_RUGER_TAIL; break;
			default: continue;
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			switch (weaponType) {
			case WEAPONTYPE_SILENCED_INGRAM: m_sQueueSample.m_nFrequency = 26000; break;
			case WEAPONTYPE_TEC9: m_sQueueSample.m_nFrequency = 13000; break;
			case WEAPONTYPE_M4: m_sQueueSample.m_nFrequency = 15600; break;
			case WEAPONTYPE_LASERSCOPE: m_sQueueSample.m_nFrequency = 7904; break;
			case WEAPONTYPE_SNIPERRIFLE: m_sQueueSample.m_nFrequency = 9959; break;
			default:
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
				break;
			}
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 120.0f;
			vol = m_anRandomTable[4] % 10 + 95;
			maxDistSquared = 120.0f * 120.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		}
		case SOUND_WEAPON_FLAMETHROWER_FIRE:
			m_sQueueSample.m_nSampleIndex = SFX_FLAMETHROWER_START_LEFT;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_FLAMETHROWER_START_LEFT);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			vol = 85;
			maxDistSquared = 60.0f * 60.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			stereo = true;
			break;
		case SOUND_WEAPON_SHOT_FIRED:
			weapon = params.m_pPed->GetWeapon();
			if (!weapon)
				continue;
			switch (weapon->m_eWeaponType) {
			case WEAPONTYPE_PYTHON:
				m_sQueueSample.m_nSampleIndex = SFX_PYTHON_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_PYTHON_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = 127;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_COLT45:
				m_sQueueSample.m_nSampleIndex = SFX_COLT45_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_COLT45_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[1] % 10 + 105;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_ROCKET:
			case WEAPONTYPE_ROCKETLAUNCHER:
				m_sQueueSample.m_nSampleIndex = SFX_ROCKET_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_ROCKET_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 1;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[0] % 20 + 95;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_FLAMETHROWER:
				m_sQueueSample.m_nSampleIndex = SFX_FLAMETHROWER;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = 9;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_FLAMETHROWER) +
					(10 * m_sQueueSample.m_nEntityIndex & 2047);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_MaxDistance = 60.0f;
				vol = 105;
				maxDistSquared = 60.0f * 60.0f;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nFramesToPlay = 6;
				m_sQueueSample.m_bStatic = FALSE;
				stereo = true;
				break;
			case WEAPONTYPE_M60:
			case WEAPONTYPE_HELICANNON:
				m_sQueueSample.m_nSampleIndex = SFX_M60_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_M60_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = 127;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_MP5:
				m_sQueueSample.m_nSampleIndex = SFX_MP5_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_MP5_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 113;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_TEC9:
				m_sQueueSample.m_nSampleIndex = SFX_TEC_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = RandomDisplacement(500) + 17000;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 85;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_SILENCED_INGRAM:
				m_sQueueSample.m_nSampleIndex = SFX_TEC_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 34000;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 85;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_RUGER:
				m_sQueueSample.m_nSampleIndex = SFX_RUGER_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_RUGER_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 105;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_M4:
				m_sQueueSample.m_nSampleIndex = SFX_RUGER_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 43150;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 105;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_MINIGUN:
				m_sQueueSample.m_nSampleIndex = SFX_UZI_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_UZI_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 113;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_SNIPERRIFLE:
			case WEAPONTYPE_LASERSCOPE:
				m_sQueueSample.m_nSampleIndex = SFX_SNIPER_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				if (weapon->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE)
					m_sQueueSample.m_nFrequency = 25472;
				else
					m_sQueueSample.m_nFrequency = 20182;
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[4] % 10 + 115;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_SHOTGUN:
				m_sQueueSample.m_nSampleIndex = SFX_SHOTGUN_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SHOTGUN_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[2] % 10 + 115;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = false;
				break;
			case WEAPONTYPE_SPAS12_SHOTGUN:
			case WEAPONTYPE_STUBBY_SHOTGUN:
				m_sQueueSample.m_nSampleIndex = SFX_SPAS12_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SPAS12_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[2] % 10 + 115;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			default: continue;
			}
			break;
		case SOUND_WEAPON_RELOAD:
			switch ((uint32)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i]) {
			case WEAPONTYPE_COLT45:
			case WEAPONTYPE_PYTHON:
				m_sQueueSample.m_nSampleIndex = SFX_PISTOL_RELOAD;
				narrowSoundRange = TRUE;
				vol = 75;
				m_sQueueSample.m_nCounter = iSound++;
				m_sQueueSample.m_nFrequency =
					SampleManager.GetSampleBaseFrequency(SFX_PISTOL_RELOAD) + RandomDisplacement(300);
				break;
			case WEAPONTYPE_TEC9:
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_SILENCED_INGRAM:
			case WEAPONTYPE_MP5:
			case WEAPONTYPE_M4:
			case WEAPONTYPE_M60:
			case WEAPONTYPE_HELICANNON:
				m_sQueueSample.m_nSampleIndex = SFX_AK47_RELOAD;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nCounter = iSound++;
				vol = 75;
				m_sQueueSample.m_nFrequency = 39243;
				break;
			case WEAPONTYPE_SHOTGUN:
			case WEAPONTYPE_SPAS12_SHOTGUN:
			case WEAPONTYPE_STUBBY_SHOTGUN:
			case WEAPONTYPE_RUGER:
				m_sQueueSample.m_nSampleIndex = SFX_AK47_RELOAD;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nCounter = iSound++;
				vol = 75;
				m_sQueueSample.m_nFrequency = 30290;
				break;
			case WEAPONTYPE_ROCKET:
			case WEAPONTYPE_ROCKETLAUNCHER:
				m_sQueueSample.m_nSampleIndex = SFX_ROCKET_RELOAD;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nCounter = iSound++;
				vol = 75;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_ROCKET_RELOAD);
				break;
			case WEAPONTYPE_SNIPERRIFLE:
			case WEAPONTYPE_LASERSCOPE:
				m_sQueueSample.m_nSampleIndex = SFX_RIFLE_RELOAD;
				narrowSoundRange = TRUE;
				m_sQueueSample.m_nCounter = iSound++;
				vol = 75;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_RIFLE_RELOAD);
				break;
			default: continue;
			}
			m_sQueueSample.m_nFrequency += RandomDisplacement(300);
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_WEAPON_HIT_PED:
			m_sQueueSample.m_nSampleIndex = SFX_BULLET_PED;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_BULLET_PED);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 3);
			m_sQueueSample.m_nPriority = 7;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = m_anRandomTable[0] % 20 + 90;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			break;
		case SOUND_WEAPON_CHAINSAW_MADECONTACT:
			if (FindVehicleOfPlayer())
				continue;
			if (!SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW)) {
				SampleManager.LoadSampleBank(SFX_BANK_CAR_CHAINSAW);
				continue;
			}
			if (SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW) == LOADING_STATUS_LOADING)
				continue;
			if ((uint32)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] != ENTITY_TYPE_PED)
				ReportCollision(params.m_pPed, params.m_pPed, 6, 1, 0.0f, 0.09f);
			m_sQueueSample.m_nSampleIndex = SFX_CAR_CHAINSAW_ATTACK;
			m_sQueueSample.m_nBankIndex = SFX_BANK_CAR_CHAINSAW;
			m_sQueueSample.m_nCounter = 68;
			m_sQueueSample.m_nFrequency = RandomDisplacement(500) + 22000;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			vol = 100;
			maxDistSquared = 60.0f * 60.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_CHAINSAW_ATTACK:
			if (FindVehicleOfPlayer())
				continue;
			if (!SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW)) {
				SampleManager.LoadSampleBank(SFX_BANK_CAR_CHAINSAW);
				continue;
			}
			if (SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW) == LOADING_STATUS_LOADING)
				continue;
			m_sQueueSample.m_nSampleIndex = SFX_CAR_CHAINSAW_ATTACK;
			m_sQueueSample.m_nBankIndex = SFX_BANK_CAR_CHAINSAW;
			m_sQueueSample.m_nCounter = 68;
			m_sQueueSample.m_nFrequency = 27000;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			vol = 100;
			maxDistSquared = 60.0f * 60.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_CHAINSAW_IDLE:
			if (FindVehicleOfPlayer())
				continue;
			if (IsInWater(params.m_pPed))
				continue;
			if (!SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW)) {
				SampleManager.LoadSampleBank(SFX_BANK_CAR_CHAINSAW);
				continue;
			}
			if (SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW) == LOADING_STATUS_LOADING)
				continue;
			m_sQueueSample.m_nSampleIndex = SFX_CAR_CHAINSAW_IDLE;
			m_sQueueSample.m_nBankIndex = SFX_BANK_CAR_CHAINSAW;
			m_sQueueSample.m_nCounter = 70;
			m_sQueueSample.m_nFrequency = 27000;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 50.0f;
			vol = 100;
			maxDistSquared = 50.0f * 50.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_BICYCLE_HIT:
			vol = 127;
			maxDistSquared = 40.0f * 40.0f;
			m_sQueueSample.m_nSampleIndex = SFX_BICYCLE_CRASH;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 72;
			m_sQueueSample.m_nFrequency = 18000;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 40.0f;
			break;
		case SOUND_WEAPON_BAT_ATTACK:
		case SOUND_WEAPON_KNIFE_ATTACK:
			soundParams = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			if ((uint8)soundParams == ENTITY_TYPE_PED) {
				switch (soundParams >> 8) {
				case WEAPONTYPE_SCREWDRIVER:
				case WEAPONTYPE_KNIFE:
				case WEAPONTYPE_CLEAVER:
				case WEAPONTYPE_MACHETE:
				case WEAPONTYPE_KATANA:
					if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_WEAPON_KNIFE_ATTACK)
						m_sQueueSample.m_nSampleIndex = SFX_KNIFE_SLASH;
					else
						m_sQueueSample.m_nSampleIndex = SFX_KNIFE_STAB;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
					m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
					break;
				case WEAPONTYPE_HAMMER:
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 2 + SFX_HAMMER_HIT_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
					m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
					break;
				default:
					m_sQueueSample.m_nSampleIndex = SFX_BAT_HIT_LEFT;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = RandomDisplacement(2000) + 22000;
					stereo = true;
					break;
				}
			} else {
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 4 + SFX_COL_CAR_PANEL_1;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			}
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = m_anRandomTable[2] % 20 + 100;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_FIGHT_37:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_38:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_39:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_40:
		case SOUND_187:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_2;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_41:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_2;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_42:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_2;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_43:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_4;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_44:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_4;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_45:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_4;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_46:
		case SOUND_188:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_5;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_47:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_5;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_48:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_5;
			m_sQueueSample.m_nFrequency = 20000;
		AddFightSound:
			soundParams = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			if ((uint8)soundParams != ENTITY_TYPE_PED) {
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 4 + SFX_COL_CAR_PANEL_1;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = m_anRandomTable[3] % 26 + 100;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_MALE_PAIN_21:
			SetUpPedOneShot(SFX_MALE_PAIN_21, iSound, vol, maxDistSquared, narrowSoundRange);
			break;
		case SOUND_MALE_PAIN_25:
			SetUpPedOneShot(SFX_MALE_PAIN_25, iSound, vol, maxDistSquared, narrowSoundRange);
			break;
		case SOUND_MALE_PAIN_01:
			SetUpPedOneShot(SFX_MALE_PAIN_01, iSound, vol, maxDistSquared, narrowSoundRange);
			break;
		case SOUND_MALE_PAIN_04:
			SetUpPedOneShot(SFX_MALE_PAIN_04, iSound, vol, maxDistSquared, narrowSoundRange);
			break;
		case SOUND_MALE_PAIN_07:
			SetUpPedOneShot(SFX_MALE_PAIN_07, iSound, vol, maxDistSquared, narrowSoundRange);
			break;
		case SOUND_MALE_PAIN_08:
			SetUpPedOneShot(SFX_MALE_PAIN_08, iSound, vol, maxDistSquared, narrowSoundRange);
			break;
		case SOUND_MALE_PAIN_13:
			SetUpPedOneShot(SFX_MALE_PAIN_13, iSound, vol, maxDistSquared, narrowSoundRange);
			break;
		case SOUND_MALE_PAIN_49:
			SetUpPedOneShot(SFX_MALE_PAIN_49, iSound, vol, maxDistSquared, narrowSoundRange);
			break;
		case SOUND_FEMALE_PAIN_01:
			SetUpPedOneShot(SFX_FEMALE_PAIN_01, iSound, vol, maxDistSquared, narrowSoundRange);
			break;
		case SOUND_FEMALE_PAIN_03:
			SetUpPedOneShot(SFX_FEMALE_PAIN_03, iSound, vol, maxDistSquared, narrowSoundRange);
			break;
		case SOUND_FEMALE_PAIN_08:
			SetUpPedOneShot(SFX_FEMALE_PAIN_08, iSound, vol, maxDistSquared, narrowSoundRange);
			break;
		case SOUND_FEMALE_PAIN_33:
			SetUpPedOneShot(SFX_FEMALE_PAIN_33, iSound, vol, maxDistSquared, narrowSoundRange);
			break;
		case SOUND_FEMALE_PAIN_30:
			SetUpPedOneShot(SFX_FEMALE_PAIN_30, iSound, vol, maxDistSquared, narrowSoundRange);
			break;
		case SOUND_FEMALE_PAIN_28:
			SetUpPedOneShot(SFX_FEMALE_PAIN_28, iSound, vol, maxDistSquared, narrowSoundRange);
			break;
		case SOUND_FEMALE_PAIN_24:
			SetUpPedOneShot(SFX_FEMALE_PAIN_24, iSound, vol, maxDistSquared, narrowSoundRange);
			break;
		case SOUND_FEMALE_PAIN_19:
			SetUpPedOneShot(SFX_FEMALE_PAIN_19, iSound, vol, maxDistSquared, narrowSoundRange);
			break;
		case SOUND_BAT_HIT_11:
			SetUpPedOneShot(SFX_BAT_HIT_11, iSound, vol, maxDistSquared, narrowSoundRange, 16500, 127, L"BH1");
			break;
		case SOUND_BAT_HIT_12:
			SetUpPedOneShot(SFX_BAT_HIT_12, iSound, vol, maxDistSquared, narrowSoundRange, 16500, 127, L"BH2");
			break;
		case SOUND_DYN_HITS_BODY:
			SetUpPedOneShot(SFX_DYN_HITS_BODY, iSound, vol, maxDistSquared, narrowSoundRange, 22000, 127, L"DYN");
			break;
		case SOUND_KICK:
			SetUpPedOneShot(SFX_KICK, iSound, vol, maxDistSquared, narrowSoundRange, 22000, 127, L"KCK");
			break;
		case SOUND_KICK_BODY:
			SetUpPedOneShot(SFX_KICK_BODY, iSound, vol, maxDistSquared, narrowSoundRange, 22000, 127, L"KB1");
			break;
		case SOUND_PUNCH_13:
			SetUpPedOneShot(SFX_PUNCH_13, iSound, vol, maxDistSquared, narrowSoundRange, 22000, 127, L"PN1");
			break;
		case SOUND_PUNCH_14:
			SetUpPedOneShot(SFX_PUNCH_14, iSound, vol, maxDistSquared, narrowSoundRange, 20000, 127, L"PN2");
			break;
		case SOUND_STOMP:
			SetUpPedOneShot(SFX_STOMP, iSound, vol, maxDistSquared, narrowSoundRange, 22000, 127, L"ST1");
			break;
		case SOUND_WEAPON_WHOOSH:
			SetUpPedOneShot(SFX_WEAPON_WHOOSH, iSound, vol, maxDistSquared, narrowSoundRange, 18500, 127, L"WWH");
			break;
		case SOUND_ARM_BREAK:
			SetUpPedOneShot(SFX_ARM_BREAK, iSound, vol, maxDistSquared, narrowSoundRange, 22050, 127, L"NBR");
			break;
		case SOUND_KNIFE_STAB:
			SetUpPedOneShot(SFX_KNIFE_STAB, iSound, vol, maxDistSquared, narrowSoundRange,
				SampleManager.GetSampleBaseFrequency(SFX_KNIFE_STAB), 127, L"KST");
			break;
		case SOUND_KNIFE_SWING:
			SetUpPedOneShot(SFX_KNIFE_SWING, iSound, vol, maxDistSquared, narrowSoundRange,
				SampleManager.GetSampleBaseFrequency(SFX_KNIFE_SWING), 127, L"KSW");
			break;
		case SOUND_KNIFE_SLASH:
			SetUpPedOneShot(SFX_KNIFE_SLASH, iSound, vol, maxDistSquared, narrowSoundRange,
				SampleManager.GetSampleBaseFrequency(SFX_KNIFE_SLASH), 127, L"KSL");
			break;
		case SOUND_SPLASH:
			if (m_FrameCounter <= iSplashFrame)
				continue;
			iSplashFrame = m_FrameCounter + 6;
			m_sQueueSample.m_nSampleIndex = SFX_SPLASH_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nFrequency = RandomDisplacement(1400) + 20000;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 40.0f;
			vol = m_anRandomTable[2] % 30 + 70;
			maxDistSquared = 40.0f * 40.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_PED_CRUNCH:
			m_sQueueSample.m_nSampleIndex = SFX_PED_CRUNCH_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 48;
			m_sQueueSample.m_nFrequency = RandomDisplacement(6000) + 16000;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 40.0f;
			vol = m_anRandomTable[4] % 20 + 55;
			maxDistSquared = 40.0f * 40.0f;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_MELEE_ATTACK_START:
			soundParams = (uint32)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] >> 8;
			switch (soundParams) {
			case WEAPONTYPE_SCREWDRIVER:
			case WEAPONTYPE_KNIFE:
			case WEAPONTYPE_CLEAVER:
			case WEAPONTYPE_MACHETE:
			case WEAPONTYPE_KATANA: m_sQueueSample.m_nSampleIndex = SFX_KNIFE_SWING; break;
			default: m_sQueueSample.m_nSampleIndex = SFX_GOLF_CLUB_SWING; break;
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = TRUE;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			if (soundParams == WEAPONTYPE_UNARMED || soundParams == WEAPONTYPE_BRASSKNUCKLE)
				vol = m_anRandomTable[1] % 10 + 35;
			else
				vol = m_anRandomTable[2] % 20 + 70;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		default: SetupPedComments(params, m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i]); continue;
		}
		m_sQueueSample.m_nFrequency = m_sQueueSample.m_nFrequency / slowness;
		if (narrowSoundRange && iSound > 60)
			iSound = 21;
		if (params.m_fDistance < maxDistSquared) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				if (stereo) {
					if (m_sQueueSample.m_fDistance < 0.2f * m_sQueueSample.m_MaxDistance) {
						m_sQueueSample.m_bIs2D = TRUE;
						m_sQueueSample.m_nPan = 0;
					} else
						stereo = false;
				}
				AudioManager.AddSampleToRequestedQueue();
				if (stereo) {
					m_sQueueSample.m_nPan = 127;
					m_sQueueSample.m_nSampleIndex++;
					if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_WEAPON_SHOT_FIRED &&
						weapon->m_eWeaponType == WEAPONTYPE_FLAMETHROWER)
						m_sQueueSample.m_nCounter++;
					else {
						m_sQueueSample.m_nCounter = iSound++;
						if (iSound > 60)
							iSound = 21;
					}
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
	}
}

void
cAudioManager::SetPedTalkingStatus(CPed *ped, uint8 status)
{
	if (ped)
		ped->m_speech.m_canTalk = status;
}

void
cAudioManager::SetPlayerStatusComments(int32 state)
{
	m_bPlayerStatusComments = state;
}
void
cAudioManager::KeepMissionAudio(int32 slot)
{
	gMissionAudioKeep[slot] = 1;
}

uint32
cAudioManager::GetRadioPosition()
{
	if (MusicManager.m_bHasSavedRadioPosition) {
		if (!MusicManager.IsChannelPlaying(23))
			return MusicManager.m_nSavedRadioPosition;
		MusicManager.m_bHasSavedRadioPosition = FALSE;
		//! @bug no value is returned
		PC_ONLY(return 0;)
	} else
		return SampleManager.GetStreamedFilePosition();
}

void
cAudioManager::SetPedVoice(int32 pedHandle, int32 voice)
{
	CPools::GetPedPool()->GetAt(pedHandle)->m_nVoice = voice;
}

int32
cAudioManager::unk_1C20D8()
{
	return 0;
}
void
cAudioManager::unk_1C20E0()
{
}

void
cAudioManager::SetPlayersMood(uint8 mood, uint32 time)
{
	if (!m_bIsInitialised)
		return;
	if (mood < MAX_PLAYER_MOODS) {
		m_nPlayerMood = mood;
		m_nPlayerMoodTimer = CTimer::GetTimeInMilliseconds() + time;
	}
}

void
cAudioManager::ProcessPlayerMood()
{
	uint32 curTime = CTimer::GetTimeInMilliseconds();
	if (m_nPlayerMoodTimer > curTime)
		return;
	CPlayerPed *playerPed = FindPlayerPed();
	if (!playerPed)
		return;
	if (playerPed->m_Wanted.m_nWantedLevel > 3)
		m_nPlayerMood = PLAYER_MOOD_ANGRY;
	else if (playerPed->m_Wanted.m_nWantedLevel > 1)
		m_nPlayerMood = PLAYER_MOOD_PISSED_OFF;
	else if (CTheScripts::LastMissionPassedTime != -1) {
		if (curTime >= CTheScripts::LastMissionPassedTime) {
			if (curTime < CTheScripts::LastMissionPassedTime + 180000)
				m_nPlayerMood = PLAYER_MOOD_WISECRACKING;
			else
				m_nPlayerMood = PLAYER_MOOD_CALM;
		} else
			CTheScripts::LastMissionPassedTime = curTime;
	} else
		m_nPlayerMood = PLAYER_MOOD_CALM;
}

void
cAudioManager::SetupPedComments(cPedParams &params, uint16 sound)
{
	CPed *ped = params.m_pPed;
	uint8 vol;
	float maxDistSquared;
	tPedComment pedComment;
	if (ped) {
		if (!ped->m_speech.m_canTalk)
			return;
		m_bGenericSfx = FALSE;
		pedComment.m_nSampleIndex = GetPedCommentSfx(params.m_pPed, sound);
		if (pedComment.m_nSampleIndex == NO_SAMPLE)
			return;
		maxDistSquared = 40.0f * 40.0f;
	} else {
		m_bGenericSfx = TRUE;
		switch (sound) {
		case SOUND_INJURED_PED_MALE_OUCH:
			maxDistSquared = 40.0f * 40.0f;
			pedComment.m_nSampleIndex =
				m_anRandomTable[m_sQueueSample.m_nEntityIndex & 3] % 51 + SFX_COMMENT_MALE_PAIN_01;
			break;
		case SOUND_INJURED_PED_FEMALE:
			maxDistSquared = 40.0f * 40.0f;
			pedComment.m_nSampleIndex =
				m_anRandomTable[m_sQueueSample.m_nEntityIndex & 3] % 34 + SFX_COMMENT_FEMALE_PAIN_01;
			break;
		default: return;
		}
	}
	if (params.m_fDistance < maxDistSquared || sound == SOUND_PED_158) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		if (CWorld::GetIsLineOfSightClear(
				TheCamera.GetPosition(), m_sQueueSample.m_vecPos, true, false, false, false, false, false))
			vol = MAX_VOLUME;
		else
			vol = 31;
		m_sQueueSample.m_nVolume = ComputeVolume(vol, 40.0f, m_sQueueSample.m_fDistance);
		pedComment.m_nLoadingTimeout = 10;
		if (sound == SOUND_PED_158) { // heard at the camera, at any distance
			m_sQueueSample.m_nVolume = MAX_VOLUME;
			m_sQueueSample.m_fDistance = 1.0f;
			pedComment.m_vecPos = TheCamera.GetPosition();
		}
		if (m_sQueueSample.m_nVolume > 0) {
			pedComment.m_nEntityIndex = m_sQueueSample.m_nEntityIndex;
			pedComment.m_vecPos = m_sQueueSample.m_vecPos;
			pedComment.m_fDistance = m_sQueueSample.m_fDistance;
			pedComment.m_nVolume = m_sQueueSample.m_nVolume;
			pedComment.m_nSound = sound;
			switch (sound) {
			case SOUND_PED_DAMAGE:
			case SOUND_PED_HIT:
			case SOUND_PED_LAND: pedComment.m_bIsPainOrLanding = 1; break;
			default: pedComment.m_bIsPainOrLanding = 0; break;
			}
			m_sPedComments.Add(&pedComment);
		}
	}
}

uint32
cAudioManager::GetPedCommentSfx(CPed *ped, uint16 sound)
{
	if (ped->m_nPedState == PED_FALL) {
		switch (sound) {
		case SOUND_PED_DAMAGE:
		case SOUND_PED_HIT:
		case SOUND_PED_LAND: break;
		default: return NO_SAMPLE;
		}
	}
	if (ped->m_getUpTimer == -1 || CTimer::m_snTimeInMilliseconds < ped->m_getUpTimer) {
		switch (sound) {
		case SOUND_PED_DAMAGE:
		case SOUND_PED_HIT:
		case SOUND_PED_LAND: break;
		default: return NO_SAMPLE;
		}
	}
	if (ped->IsPlayer())
		return GetPlayerTalkSfx(ped, sound);
	if (ped->m_nVoice != -1) {
		if (ped->m_nVoice != 0 && ped->CharCreatedBy == MISSION_CHAR)
			return GetCharacterTalkSfx(ped, sound);
	}
	uint32 sfx = PedTalk.GetTalkSfx(ped, sound);
	if (sfx != NO_SAMPLE)
		return sfx;
	int32 variant;
	switch (ped->GetModelIndex()) {
	case MI_PLAYER: return GetPlayerTalkSfx(ped, sound);
	case MI_WFYPR: return GetGenericFemaleTalkSfx(ped, sound);
	case MI_GANG3A: return PedTalk.GetGang3ATalkSfx(ped, sound);
	case MI_GANG3B: return PedTalk.GetGang3BTalkSfx(ped, sound);
	case MI_GAYBIA: return PedTalk.GetGaybiaTalkSfx(ped, sound);
	case MI_GAYBIB: return PedTalk.GetGaybibTalkSfx(ped, sound);
	case MI_PHCOL2:
	case MI_LOUB:
	case MI_LOUM: return PedTalk.GetLouTalkSfx(ped, sound);
	case MI_BRYB:
	case MI_BRYE: return PedTalk.GetBryTalkSfx(ped, sound);
	case MI_COP: {
		variant = m_sQueueSample.m_nEntityIndex % 5;
		switch (variant) {
		case 0: return PedTalk.GetCopATalkSfx(ped, sound);
		case 1: return PedTalk.GetCopBTalkSfx(ped, sound);
		case 2: return PedTalk.GetCopCTalkSfx(ped, sound);
		case 3: return PedTalk.GetCopDTalkSfx(ped, sound);
		case 4: return PedTalk.GetCopETalkSfx(ped, sound);
		default: return NO_SAMPLE;
		}
	}
	case MI_SWAT: {
		variant = m_sQueueSample.m_nEntityIndex % 2;
		switch (variant) {
		case 0: return PedTalk.GetSwatATalkSfx(ped, sound);
		case 1: return PedTalk.GetSwatBTalkSfx(ped, sound);
		default: return NO_SAMPLE;
		}
	}
	case MI_MEDIC: {
		variant = m_sQueueSample.m_nEntityIndex % 2;
		switch (variant) {
		case 0: return PedTalk.GetMedicATalkSfx(ped, sound);
		case 1: return PedTalk.GetMedicBTalkSfx(ped, sound);
		default: return NO_SAMPLE;
		}
	}
	case MI_HITMAN: {
		variant = m_sQueueSample.m_nEntityIndex % 2;
		switch (variant) {
		case 0: return PedTalk.GetHitmanATalkSfx(ped, sound);
		case 1: return PedTalk.GetHitmanBTalkSfx(ped, sound);
		default: return NO_SAMPLE;
		}
	}
	case MI_ROBBER: {
		variant = m_sQueueSample.m_nEntityIndex % 2;
		switch (variant) {
		case 0: return PedTalk.GetRobberATalkSfx(ped, sound);
		case 1: return PedTalk.GetRobberBTalkSfx(ped, sound);
		default: return NO_SAMPLE;
		}
	}
	case MI_SHOPKPR: {
		variant = m_sQueueSample.m_nEntityIndex % 4;
		switch (variant) {
		case 0: return PedTalk.GetShopkprATalkSfx(ped, sound);
		case 1: return PedTalk.GetShopkprBTalkSfx(ped, sound);
		case 2: return PedTalk.GetShopkprCTalkSfx(ped, sound);
		case 3: return PedTalk.GetShopkprDTalkSfx(ped, sound);
		default: return NO_SAMPLE;
		}
	}
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
}

uint32
cAudioManager::GetPlayerTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	if (m_bIsPlayerShutUp)
		return NO_SAMPLE;
	if (sound == SOUND_PED_ATTACK) {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
	}
	if (sound == SOUND_PED_ON_FIRE) {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 8)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
	}
	if (sound == SOUND_PED_SOLICIT) {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
	}
	if (sound == SOUND_PED_CAR_JACKING) {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
	}
	if (sound == SOUND_PED_CAR_JACKED) {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 2)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
	}
	if (sound >= SOUND_PED_CRASH_VEHICLE && sound <= SOUND_PED_ANNOYED_DRIVER) {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
	}
	if (sound == SOUND_PED_PLAYER_FARFROMCOPS) {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
	}
	if (sound == SOUND_PED_BURNING) {
		GetPhrase(sfx, ped->m_lastComment, 3279, 19);
		return sfx;
	}
	switch (m_bPlayerStatusComments) {
	case 0:
		switch (m_nPlayerMood) {
		case PLAYER_MOOD_PISSED_OFF: return PedTalk.GetPlayerPissedOff0TalkSfx(ped, sound);
		case PLAYER_MOOD_ANGRY: return PedTalk.GetPlayerAngry0TalkSfx(ped, sound);
		case PLAYER_MOOD_WISECRACKING: return PedTalk.GetPlayerWisecracking0TalkSfx(ped, sound);
		case PLAYER_MOOD_CALM:
		default: return PedTalk.GetPlayerCalm0TalkSfx(ped, sound);
		}
	case 1:
		switch (m_nPlayerMood) {
		case PLAYER_MOOD_PISSED_OFF: return PedTalk.GetPlayerPissedOff1TalkSfx(ped, sound);
		case PLAYER_MOOD_ANGRY: return PedTalk.GetPlayerAngry1TalkSfx(ped, sound);
		case PLAYER_MOOD_WISECRACKING: return PedTalk.GetPlayerWisecracking1TalkSfx(ped, sound);
		case PLAYER_MOOD_CALM:
		default: return PedTalk.GetPlayerCalm1TalkSfx(ped, sound);
		}
	case 2:
		switch (m_nPlayerMood) {
		case PLAYER_MOOD_PISSED_OFF: return PedTalk.GetPlayerPissedOff2TalkSfx(ped, sound);
		case PLAYER_MOOD_ANGRY: return PedTalk.GetPlayerAngry2TalkSfx(ped, sound);
		case PLAYER_MOOD_WISECRACKING: return PedTalk.GetPlayerWisecracking2TalkSfx(ped, sound);
		case PLAYER_MOOD_CALM:
		default: return PedTalk.GetPlayerCalm2TalkSfx(ped, sound);
		}
	default: return NO_SAMPLE;
	}
}

uint32
cAudioManager::GetGenericMaleTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	m_bGenericSfx = TRUE;
	switch (sound) {
	case SOUND_PED_BULLET_HIT:
	case SOUND_PED_DEFEND: GetPhrase(sfx, ped->m_lastComment, 2544, 51); break;
	case SOUND_PED_DEATH: GetPhrase(sfx, ped->m_lastComment, 2516, 28); break;
	case SOUND_PED_BURNING: GetPhrase(sfx, ped->m_lastComment, 2595, 21); break;
	case SOUND_PED_FLEE_SPRINT: GetPhrase(sfx, ped->m_lastComment, 2616, 23); break;
	default: return NO_SAMPLE;
	}
	return sfx;
}

uint32
cAudioManager::GetGenericFemaleTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	m_bGenericSfx = TRUE;
	switch (sound) {
	case SOUND_PED_BULLET_HIT:
	case SOUND_PED_DEFEND: GetPhrase(sfx, ped->m_lastComment, 1517, 34); break;
	case SOUND_PED_DEATH: GetPhrase(sfx, ped->m_lastComment, 1501, 16); break;
	case SOUND_PED_BURNING: GetPhrase(sfx, ped->m_lastComment, 1551, 11); break;
	case SOUND_PED_FLEE_SPRINT: GetPhrase(sfx, ped->m_lastComment, 1562, 13); break;
	case SOUND_PED_PLAYER_BEFORESEX: GetPhrase(sfx, ped->m_lastComment, 1575, 11); break;
	default: return NO_SAMPLE;
	}
	return sfx;
}

void
cPedComments::Add(tPedComment *com)
{
	uint8 index;
	if (m_nPedCommentCount[m_nActiveQueue] < NUM_PED_COMMENTS_SLOTS)
		index = m_nPedCommentCount[m_nActiveQueue]++;
	else {
		index = m_aPedCommentOrderList[m_nActiveQueue][NUM_PED_COMMENTS_SLOTS - 1];
		if (m_aPedCommentQueue[m_nActiveQueue][index].m_nVolume > com->m_nVolume)
			return;
	}
	*(tPedCommentQuads *)&m_aPedCommentQueue[m_nActiveQueue][index] = *(tPedCommentQuads *)com;
	uint8 i;
	for (i = 0; i < index; i++) {
		if (m_aPedCommentQueue[m_nActiveQueue][m_aPedCommentOrderList[m_nActiveQueue][i]].m_nVolume <
			m_aPedCommentQueue[m_nActiveQueue][index].m_nVolume) {
			memmove(&m_aPedCommentOrderList[m_nActiveQueue][i + 1], &m_aPedCommentOrderList[m_nActiveQueue][i],
				NUM_PED_COMMENTS_SLOTS - 1 - i);
			break;
		}
	}
	m_aPedCommentOrderList[m_nActiveQueue][i] = index;
}

void
cPedComments::Process()
{
	static uint8 counter = 0;
	static uint32 prevSamples[10] = { NO_SAMPLE, NO_SAMPLE, NO_SAMPLE, NO_SAMPLE, NO_SAMPLE, NO_SAMPLE, NO_SAMPLE,
		NO_SAMPLE, NO_SAMPLE, NO_SAMPLE };
	uint32 sampleIndex;
	uint8 queue, loaded, i;
	bool isPlayerComment;
	if (AudioManager.m_bIsPaused)
		return;
	if (m_nPedCommentCount[m_nActiveQueue]) {
		sampleIndex = FIRST_COMMENT.m_nSampleIndex;
		uint32 sound = FIRST_COMMENT.m_nSound;
		if (!FIRST_COMMENT.m_bIsPainOrLanding) {
			for (i = 0; i < 10; i++) {
				if (prevSamples[(counter + 1 + i) % 10] == sampleIndex) {
					FIRST_COMMENT.m_nLoadingTimeout = -1;
					goto PedCommentAlreadyAdded;
				}
			}
		}
		if (sampleIndex >= PLAYER_COMMENTS_START && sampleIndex <= PLAYER_COMMENTS_END) {
			loaded = SampleManager.IsMissionAudioLoaded(MISSION_AUDIO_PLAYER_COMMENT, sampleIndex);
			isPlayerComment = true;
		} else {
			loaded = SampleManager.IsPedCommentLoaded(sampleIndex);
			isPlayerComment = false;
		}
		switch (loaded) {
		case LOADING_STATUS_NOT_LOADED:
			if (isPlayerComment)
				SampleManager.LoadMissionAudio(MISSION_AUDIO_PLAYER_COMMENT, sampleIndex);
			else
				SampleManager.LoadPedComment(sampleIndex);
			break;
		case LOADING_STATUS_LOADED:
			AudioManager.m_sQueueSample.m_nEntityIndex = FIRST_COMMENT.m_nEntityIndex;
			AudioManager.m_sQueueSample.m_nCounter = 0;
			AudioManager.m_sQueueSample.m_nSampleIndex = sampleIndex;
			AudioManager.m_sQueueSample.m_nBankIndex = SFX_BANK_PED_COMMENTS;
			AudioManager.m_sQueueSample.m_nPriority = 3;
			AudioManager.m_sQueueSample.m_nVolume = FIRST_COMMENT.m_nVolume;
			AudioManager.m_sQueueSample.m_fDistance = FIRST_COMMENT.m_fDistance;
			AudioManager.m_sQueueSample.m_nLoopCount = 1;
			AudioManager.m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			AudioManager.m_sQueueSample.m_MaxDistance = 40.0f;
			if (sound == SOUND_PED_158)
				AudioManager.m_sQueueSample.m_MaxDistance = 100.0f;
			AudioManager.m_sQueueSample.m_bStatic = TRUE;
			AudioManager.m_sQueueSample.m_vecPos = FIRST_COMMENT.m_vecPos;
			AudioManager.m_sQueueSample.m_bReflections = TRUE;
			AudioManager.m_sQueueSample.m_bIs2D = FALSE;
			AudioManager.m_sQueueSample.m_nFrequency =
				SampleManager.GetSampleBaseFrequency(AudioManager.m_sQueueSample.m_nSampleIndex) +
				AudioManager.RandomDisplacement(750);
			FIRST_COMMENT.m_nLoadingTimeout = -1;
			if (!FIRST_COMMENT.m_bIsPainOrLanding) {
				prevSamples[counter] = sampleIndex;
				if (++counter == 10)
					counter = 0;
			}
			AudioManager.AddSampleToRequestedQueue();
			break;
		case LOADING_STATUS_LOADING: break;
		default: break;
		}
	}
PedCommentAlreadyAdded:
	if (m_nActiveQueue == 0) {
		m_nActiveQueue = 1;
		queue = 0;
	} else {
		m_nActiveQueue = 0;
		queue = 1;
	}
	for (i = 0; i < m_nPedCommentCount[queue]; i++) {
		if (m_aPedCommentQueue[queue][m_aPedCommentOrderList[queue][i]].m_nLoadingTimeout > 0) {
			m_aPedCommentQueue[queue][m_aPedCommentOrderList[queue][i]].m_nLoadingTimeout--;
			Add(&m_aPedCommentQueue[queue][m_aPedCommentOrderList[queue][i]]);
		}
	}
	for (i = 0; i < NUM_PED_COMMENTS_SLOTS; i++)
		m_aPedCommentOrderList[queue][i] = NUM_PED_COMMENTS_SLOTS;
	m_nPedCommentCount[queue] = 0;
}

void
cAudioManager::ProcessExplosions(int32)
{
	uint32 type;
	float distSquared, maxDistSquared;
	for (uint8 i = 0; i < 48; i++) {
		if (CExplosion::DoesExplosionMakeSound(i) && CExplosion::GetExplosionActiveCounter(i) == 1) {
			CExplosion::ResetExplosionActiveCounter(i);
			type = CExplosion::GetExplosionType(i);
			switch (type) {
			case EXPLOSION_GRENADE:
			case EXPLOSION_ROCKET:
			case 9:
			case 10:
				m_sQueueSample.m_MaxDistance = 200.0f;
				maxDistSquared = 200.0f * 200.0f;
				m_sQueueSample.m_nSampleIndex = SFX_EXPLOSION_1;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 19000;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bReflections = TRUE;
				break;
			case 8:
			case 11:
				m_sQueueSample.m_MaxDistance = 200.0f;
				maxDistSquared = 200.0f * 200.0f;
				m_sQueueSample.m_nSampleIndex = SFX_ROCKET_LEFT;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 12347;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bReflections = TRUE;
				break;
			case EXPLOSION_MOLOTOV:
				m_sQueueSample.m_MaxDistance = 150.0f;
				maxDistSquared = 150.0f * 150.0f;
				m_sQueueSample.m_nSampleIndex = SFX_EXPLOSION_3;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 19000;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bReflections = FALSE;
				break;
			default:
				m_sQueueSample.m_MaxDistance = 200.0f;
				maxDistSquared = 200.0f * 200.0f;
				m_sQueueSample.m_nSampleIndex = SFX_EXPLOSION_1;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 19500;
				if (type == EXPLOSION_HELI)
					m_sQueueSample.m_nFrequency = 8 * m_sQueueSample.m_nFrequency / 10;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				break;
			}
			m_sQueueSample.m_vecPos = *CExplosion::GetExplosionPosition(i);
			distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
			if (distSquared < maxDistSquared) {
				m_sQueueSample.m_fDistance = Sqrt(distSquared);
				m_sQueueSample.m_nVolume =
					ComputeVolume(MAX_VOLUME, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = i;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 1;
					m_sQueueSample.m_bStatic = TRUE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
	}
}

void
cAudioManager::ProcessFires(int32)
{
	bool distCalculated = false;
	uint8 vol;
	CEntity *entity;
	float distSquared, maxDistSquared;
	for (uint8 i = 0; i < 40; i++) {
		if (gFireManager.m_aFires[i].m_bIsOngoing && gFireManager.m_aFires[i].m_bAudioSet) {
			entity = gFireManager.m_aFires[i].m_pEntity;
			if (!entity) {
				m_sQueueSample.m_MaxDistance = 80.0f;
				vol = 80;
				maxDistSquared = 80.0f * 80.0f;
				m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE);
				m_sQueueSample.m_nFrequency += i * (m_sQueueSample.m_nFrequency >> 8);
				m_sQueueSample.m_nPriority = 8;
			} else {
				switch (entity->GetType()) {
				case ENTITY_TYPE_BUILDING:
					m_sQueueSample.m_MaxDistance = 80.0f;
					m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
					m_sQueueSample.m_nFrequency = 8 * SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE) / 10;
					maxDistSquared = 80.0f * 80.0f;
					vol = 100;
					m_sQueueSample.m_nFrequency += i * (m_sQueueSample.m_nFrequency >> 8);
					m_sQueueSample.m_nPriority = 6;
					break;
				case ENTITY_TYPE_PED:
					m_sQueueSample.m_MaxDistance = 25.0f;
					m_sQueueSample.m_nSampleIndex = SFX_PED_ON_FIRE;
					maxDistSquared = 25.0f * 25.0f;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_PED_ON_FIRE);
					m_sQueueSample.m_nPriority = 10;
					vol = 60;
					m_sQueueSample.m_nFrequency += i * (m_sQueueSample.m_nFrequency >> 8);
					break;
				default:
					m_sQueueSample.m_MaxDistance = 80.0f;
					m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE);
					m_sQueueSample.m_nPriority = 8;
					vol = 80;
					maxDistSquared = 80.0f * 80.0f;
					m_sQueueSample.m_nFrequency += i * (m_sQueueSample.m_nFrequency >> 8);
					break;
				}
			}
			m_sQueueSample.m_vecPos = gFireManager.m_aFires[i].m_vecPos;
			distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
			// like this in the original: only the first audible fire of a frame
			if (distSquared < maxDistSquared && !distCalculated) {
				m_sQueueSample.m_fDistance = Sqrt(distSquared);
				m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = i;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_nFramesToPlay = 10;
					distCalculated = true;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
			if (gFireManager.m_aFires[i].m_bExtinguishedWithWater) {
				gFireManager.m_aFires[i].m_bExtinguishedWithWater = FALSE;
				vol = 400.0f * gFireManager.m_aFires[i].m_fWaterExtinguishCountdown;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nSampleIndex = SFX_JUMBO_TAXI;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_nFrequency = 23000;
					m_sQueueSample.m_nFrequency += i * (m_sQueueSample.m_nFrequency >> 8);
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_nPriority = 9;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_bReflections = FALSE;
					m_sQueueSample.m_nCounter = i + 40;
					m_sQueueSample.m_nFramesToPlay = 20;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
	}
}

void
cAudioManager::ProcessWaterCannon(int32)
{
	float distSquared;
	for (uint8 i = 0; i < 3; i++) {
		if (CWaterCannons::IsActive(i)) {
			int16 current = CWaterCannons::aCannons[i].m_nCur;
			m_sQueueSample.m_vecPos = CWaterCannons::aCannons[i].m_avecPos[current];
			distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
			if (distSquared < 60.0f * 60.0f) {
				m_sQueueSample.m_fDistance = Sqrt(distSquared);
				m_sQueueSample.m_nVolume = ComputeVolume(100, 60.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_MaxDistance = 60.0f;
					m_sQueueSample.m_nSampleIndex = SFX_HOSE;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = 15591;
					m_sQueueSample.m_nPriority = 5;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_nCounter = i;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_bReflections = FALSE;
					m_sQueueSample.m_nFramesToPlay = 8;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
	}
}

void
cAudioManager::ProcessScriptObject(int32 id)
{
	cAudioScriptObject *entity = (cAudioScriptObject *)m_asAudioEntities[id].m_pEntity;
	if (entity) {
		m_sQueueSample.m_vecPos = entity->Posn;
		if (m_asAudioEntities[id].m_AudioEvents == 1)
			ProcessOneShotScriptObject(m_asAudioEntities[id].m_awAudioEvent[0]);
		else
			ProcessLoopingScriptObject(entity->AudioId);
	}
}

// The numbers are those of eScriptSounds up to 34; the later ones differ from Vice City
void
cAudioManager::ProcessOneShotScriptObject(uint8 sound)
{
	float maxDistSquared;
	CPlayerPed *playerPed;
	uint8 vol;
	bool stereo = false;
	static uint8 iSound = 0;
	switch (sound) {
	case SCRIPT_SOUND_CRATE_SMASH:
		m_sQueueSample.m_MaxDistance = 40.0f;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_CRATE_SMASH;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CRATE_SMASH);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_CAR_CRASH:
		m_sQueueSample.m_MaxDistance = 40.0f;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_COL_CAR_3;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_COL_CAR_3);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_GARAGE_DOOR_HIT:
		m_sQueueSample.m_MaxDistance = 40.0f;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_COL_GARAGE_DOOR_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_COL_GARAGE_DOOR_1);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_GATE_HIT:
		m_sQueueSample.m_MaxDistance = 40.0f;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_COL_GATE;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_COL_GATE);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_VEGETATION_1:
		m_sQueueSample.m_MaxDistance = 40.0f;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_COL_VEG_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_COL_VEG_1);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_VEGETATION_2:
		m_sQueueSample.m_MaxDistance = 40.0f;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_COL_VEG_2;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_COL_VEG_2);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_VEGETATION_3:
		m_sQueueSample.m_MaxDistance = 40.0f;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_COL_VEG_3;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_COL_VEG_3);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_VEGETATION_4:
		m_sQueueSample.m_MaxDistance = 40.0f;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_COL_VEG_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_COL_VEG_1);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_VEGETATION_5:
		m_sQueueSample.m_MaxDistance = 40.0f;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_COL_VEG_2;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_COL_VEG_2);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_PISTOL_RELOAD:
		m_sQueueSample.m_nSampleIndex = SFX_PISTOL_RELOAD;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_PISTOL_RELOAD) + RandomDisplacement(300);
		m_sQueueSample.m_nFrequency += RandomDisplacement(300);
		m_sQueueSample.m_nPriority = 5;
		m_sQueueSample.m_MaxDistance = 30.0f;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = 75;
		maxDistSquared = 30.0f * 30.0f;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bStatic = TRUE;
		m_sQueueSample.m_bReflections = TRUE;
		break;
	case SCRIPT_SOUND_AK47_RELOAD:
		m_sQueueSample.m_nSampleIndex = SFX_AK47_RELOAD;
		m_sQueueSample.m_nFrequency = 39243;
		m_sQueueSample.m_nFrequency += RandomDisplacement(300);
		m_sQueueSample.m_nPriority = 5;
		m_sQueueSample.m_MaxDistance = 30.0f;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = 75;
		maxDistSquared = 30.0f * 30.0f;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bStatic = TRUE;
		m_sQueueSample.m_bReflections = TRUE;
		break;
	case SCRIPT_SOUND_38:
		m_sQueueSample.m_nSampleIndex = SFX_SCRIPT_SOUND_38;
		m_sQueueSample.m_nFrequency = 16000;
		m_sQueueSample.m_nFrequency += RandomDisplacement(300);
		m_sQueueSample.m_MaxDistance = 50.0f;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nPriority = 0;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = 127;
		maxDistSquared = 50.0f * 50.0f;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bStatic = TRUE;
		m_sQueueSample.m_bReflections = TRUE;
		break;
	case SCRIPT_SOUND_GLASS_SMASH:
		m_sQueueSample.m_nSampleIndex = SFX_GLASS_SMASH;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GLASS_SMASH);
		m_sQueueSample.m_MaxDistance = 50.0f;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nPriority = 0;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = 127;
		maxDistSquared = 50.0f * 50.0f;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bStatic = TRUE;
		m_sQueueSample.m_bReflections = TRUE;
		break;
	case SCRIPT_SOUND_OBJECT_DUST:
		// not twice at the same place within 0.4 seconds
		if (CTimer::m_snTimeInMilliseconds < m_nNextRepeatTime && m_vecLastRepeatPos == m_sQueueSample.m_vecPos)
			return;
		m_nNextRepeatTime = CTimer::m_snTimeInMilliseconds + 400;
		m_vecLastRepeatPos = m_sQueueSample.m_vecPos;
		m_sQueueSample.m_nSampleIndex = SFX_OBJECT_DUST;
		m_sQueueSample.m_nFrequency = 16000;
		m_sQueueSample.m_nFrequency += RandomDisplacement(300);
		m_sQueueSample.m_MaxDistance = 50.0f;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nPriority = 0;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = 75;
		maxDistSquared = 50.0f * 50.0f;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bStatic = TRUE;
		m_sQueueSample.m_bReflections = TRUE;
		break;
	case SCRIPT_SOUND_39:
		m_sQueueSample.m_nSampleIndex = SFX_SCRIPT_SOUND_39;
		m_sQueueSample.m_nFrequency = 22050;
		m_sQueueSample.m_nFrequency += RandomDisplacement(300);
		m_sQueueSample.m_MaxDistance = 50.0f;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nPriority = 0;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = 75;
		maxDistSquared = 50.0f * 50.0f;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bStatic = TRUE;
		m_sQueueSample.m_bReflections = TRUE;
		break;
	case SCRIPT_SOUND_SEAPLANE_LOW_FUEL:
		if (SampleManager.IsSampleBankLoaded(SFX_BANK_PLANE_SEAPLANE) != LOADING_STATUS_LOADED)
			return;
		m_sQueueSample.m_MaxDistance = 1000.0f;
		m_sQueueSample.m_nSampleIndex = SFX_SEAPLANE_LOW;
		m_sQueueSample.m_nBankIndex = SFX_BANK_PLANE_SEAPLANE;
		//! @bug probably: 35 is the number of the bank; as a sample it is SFX_BULLET_WALL_3
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_BANK_PLANE_SEAPLANE);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = TRUE;
		m_sQueueSample.m_bReflections = FALSE;
		vol = 100;
		maxDistSquared = 1000.0f * 1000.0f;
		break;
	case SCRIPT_SOUND_ANDY_SNIPER_SHOT:
		m_sQueueSample.m_nSampleIndex = SFX_SNIPER_LEFT;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 25472;
		m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_MaxDistance = 120.0f;
		vol = m_anRandomTable[4] % 10 + 115;
		maxDistSquared = 120.0f * 120.0f;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bStatic = TRUE;
		m_sQueueSample.m_bReflections = FALSE;
		stereo = true;
		break;
	case SCRIPT_SOUND_WILLIE_CARD_SWIPE:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_BOMB_BEEP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_52:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_CAR_IDLE_UNUSED;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_53:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_CAR_IDLE_UNUSED;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_54:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_CAR_IDLE_UNUSED;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_COLT45_1:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_COLT45_LEFT;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_BANK_ALARM_LOOP:
		m_sQueueSample.m_MaxDistance = 80.0f;
		m_sQueueSample.m_nSampleIndex = SFX_SHOP_BELL;
		m_sQueueSample.m_nFrequency = 14000;
		vol = 90;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		maxDistSquared = 80.0f * 80.0f;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_COLT45_2:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_COLT45_LEFT;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_66:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_CAR_IDLE_UNUSED;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_68:
		m_sQueueSample.m_MaxDistance = 70.0f;
		m_sQueueSample.m_nSampleIndex = SFX_SCRIPT_SOUND_68;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 100;
		maxDistSquared = 70.0f * 70.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_GATE_STOP_CLUNK:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_GATE_STOP_CLUNK;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 50;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_BOX_DESTROYED_1:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = SFX_WOODEN_BOX_SMASH;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = RandomDisplacement(1500) + 18600;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 20 + 80;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_BOX_DESTROYED_2:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = SFX_CARDBOARD_BOX_SMASH;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = RandomDisplacement(1500) + 18600;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 20 + 80;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_METAL_COLLISION:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 4 + SFX_COL_CAR_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
		m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 30 + 70;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_TIRE_COLLISION:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = SFX_TYRE_BUMP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TYRE_BUMP);
		m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 30 + 60;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_HIT_BALL:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = SFX_CAR_IDLE_UNUSED;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_IDLE_UNUSED);
		m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
		m_sQueueSample.m_nPriority = 5;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 30 + 60;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_GUNSHELL_DROP:
		playerPed = FindPlayerPed();
		if (playerPed) {
			switch (playerPed->m_nSurfaceTouched) {
			case SURFACE_WATER: return;
			case SURFACE_GRASS:
			case SURFACE_GRAVEL:
			case SURFACE_MUD_DRY:
			case SURFACE_TRANSPARENT_CLOTH:
			case SURFACE_PED:
			case SURFACE_SAND:
			case SURFACE_RUBBER:
			case SURFACE_HEDGE:
			case SURFACE_SAND_BEACH: goto softGround;
			default: break;
			}
		}
		m_sQueueSample.m_nSampleIndex = SFX_BULLET_SHELL_HIT_GROUND_1;
		m_sQueueSample.m_nFrequency = RandomDisplacement(1500) + 30000;
		m_sQueueSample.m_nPriority = 15;
		goto footstep;
	case SCRIPT_SOUND_GUNSHELL_DROP_SOFT:
	softGround:
		m_sQueueSample.m_nSampleIndex = SFX_BULLET_SHELL_HIT_GROUND_2;
		m_sQueueSample.m_nFrequency = RandomDisplacement(600) + 10600;
		m_sQueueSample.m_nPriority = 18;
	footstep:
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_MaxDistance = 10.0f;
		maxDistSquared = 10.0f * 10.0f;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 7 + 10;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_SHOOTING_RANGE_TARGET_HIT:
	case SCRIPT_SOUND_BULLET_HIT_GROUND_1:
	case SCRIPT_SOUND_BULLET_HIT_GROUND_2:
	case SCRIPT_SOUND_BULLET_HIT_GROUND_3:
		m_sQueueSample.m_MaxDistance = 35.0f;
		maxDistSquared = 35.0f * 35.0f;
		m_sQueueSample.m_nSampleIndex = m_anRandomTable[iSound % 5] % 3 + SFX_BULLET_WALL_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
		m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
		m_sQueueSample.m_nPriority = 9;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 20 + 90;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_PAYPHONE_RINGING:
		m_sQueueSample.m_MaxDistance = 80.0f;
		maxDistSquared = 80.0f * 80.0f;
		m_sQueueSample.m_nSampleIndex = SFX_MOBILE_RING;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_MOBILE_RING);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		vol = 80;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_GLASS_BREAK_L:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = SFX_GLASS_SMASH;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GLASS_SMASH);
		m_sQueueSample.m_nPriority = 3;
		vol = 70;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_GLASS_BREAK_S:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = SFX_GLASS_SMASH;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GLASS_SMASH);
		m_sQueueSample.m_nPriority = 3;
		vol = 60;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_GLASS_CRACK:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = SFX_GLASS_CRACK;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GLASS_CRACK);
		m_sQueueSample.m_nPriority = 3;
		vol = 70;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_GLASS_LIGHT_BREAK:
		m_sQueueSample.m_MaxDistance = 55.0f;
		maxDistSquared = 55.0f * 55.0f;
		m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 4 + SFX_GLASS_SHARD_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = RandomDisplacement(2000) + 19000;
		m_sQueueSample.m_nPriority = 9;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = RandomDisplacement(11) + 80;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_MALE_AMBULANCE_OUCH: {
		cPedParams male;
		male.m_pPed = nil;
		male.m_bDistanceCalculated = FALSE;
		male.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
		SetupPedComments(male, SOUND_INJURED_PED_MALE_OUCH);
	}
		return;
	case SCRIPT_SOUND_FEMALE_AMBULANCE_OUCH: {
		cPedParams female;
		female.m_pPed = nil;
		female.m_bDistanceCalculated = FALSE;
		female.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
		SetupPedComments(female, SOUND_INJURED_PED_FEMALE);
	}
		return;
	case SCRIPT_SOUND_POLICE_CELL_DOOR_CLUNK:
		m_sQueueSample.m_MaxDistance = 40.0f;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_COL_GATE;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 10600;
		m_sQueueSample.m_nFrequency += RandomDisplacement(331);
		vol = 60;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_GARAGE_DOOR_CLUNK:
		m_sQueueSample.m_MaxDistance = 80.0f;
		maxDistSquared = 80.0f * 80.0f;
		m_sQueueSample.m_nSampleIndex = SFX_COL_CAR_PANEL_2;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 22000;
		m_sQueueSample.m_nFrequency += RandomDisplacement(687);
		vol = 60;
		m_sQueueSample.m_nPriority = 4;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	default: return;
	}
	float distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (distSquared < maxDistSquared) {
		m_sQueueSample.m_fDistance = Sqrt(distSquared);
		m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = iSound++;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bStatic = TRUE;
			if (stereo) {
				m_sQueueSample.m_bIs2D = TRUE;
				m_sQueueSample.m_nPan = 0;
			}
			AudioManager.AddSampleToRequestedQueue(1);
		}
		if (stereo) {
			m_sQueueSample.m_nSampleIndex++;
			m_sQueueSample.m_nPan = 127;
			AudioManager.AddSampleToRequestedQueue(1);
		}
	}
}

void
cAudioManager::ProcessLoopingScriptObject(uint8 sound)
{
	uint8 vol;
	float maxDistSquared;
	switch (sound) {
	case SCRIPT_SOUND_HOVERCRAFT_LOOP:
		m_sQueueSample.m_MaxDistance = 40.0f;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_CAR_REV_HOVERCRAFT;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 28159;
		vol = 35;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		m_sQueueSample.m_nFramesToPlay = 0;
		m_sQueueSample.m_vecPos = TheCamera.GetPosition();
		break;
	case SCRIPT_SOUND_FIRE_LOOP:
		m_sQueueSample.m_MaxDistance = 40.0f;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE);
		vol = 90;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_nFramesToPlay = 2;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_CUTTING_RIGGING_LOOP:
		m_sQueueSample.m_MaxDistance = 40.0f;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_CUTTING_RIGGING;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CUTTING_RIGGING);
		vol = 90;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_nFramesToPlay = 2;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_SNORING_LOOP:
		m_sQueueSample.m_MaxDistance = 6.0f;
		m_sQueueSample.m_nSampleIndex = SFX_BUILDING_SNORE;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_SNORING;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_BUILDING_SNORE);
		m_sQueueSample.m_nPriority = 6;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 3.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		return;
	case SCRIPT_SOUND_BANK_ALARM_LOOP:
		m_sQueueSample.m_MaxDistance = 80.0f;
		maxDistSquared = 80.0f * 80.0f;
		m_sQueueSample.m_nSampleIndex = SFX_SHOP_BELL;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SHOP_BELL);
		vol = 90;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_nFramesToPlay = 0;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_POLICE_CELL_DOOR_SLIDING_LOOP:
	case SCRIPT_SOUND_GARAGE_DOOR_SLIDING_LOOP:
		m_sQueueSample.m_MaxDistance = 80.0f;
		maxDistSquared = 80.0f * 80.0f;
		m_sQueueSample.m_nSampleIndex = SFX_GARAGE_DOOR_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GARAGE_DOOR_LOOP);
		vol = 127;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_SHOOTING_RANGE_TARGET_MOVING_LOOP:
		m_sQueueSample.m_MaxDistance = 40.0f;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_TANK_TURRET;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TANK_TURRET);
		vol = 60;
		m_sQueueSample.m_nPriority = 4;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_NEW_WATERFALL:
		m_sQueueSample.m_MaxDistance = 80.0f;
		maxDistSquared = 80.0f * 80.0f;
		m_sQueueSample.m_nSampleIndex = SFX_BOAT_WATER_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20812;
		vol = 30;
		m_sQueueSample.m_nPriority = 4;
		m_sQueueSample.m_nFramesToPlay = 9;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	default: return;
	}
	float distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (distSquared < maxDistSquared) {
		m_sQueueSample.m_fDistance = Sqrt(distSquared);
		m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 0;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue(1);
		}
	}
}

void
cAudioManager::ProcessWeather(int32 id)
{
	float x, y, modifier, wind;
	static uint8 iSound = 0;
	if (m_asAudioEntities[id].m_AudioEvents > 0 && m_asAudioEntities[id].m_awAudioEvent[0] == SOUND_LIGHTNING) {
		if (m_asAudioEntities[id].m_afVolume[0] < 10.0f) {
			m_sQueueSample.m_nSampleIndex = SFX_EXPLOSION_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = RandomDisplacement(700) + 3500;
			m_sQueueSample.m_nVolume = (int32)(m_asAudioEntities[id].m_afVolume[0] * 2.0f) + 65;
		} else {
			m_sQueueSample.m_nSampleIndex = SFX_EXPLOSION_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = RandomDisplacement(700) + 3500;
			m_sQueueSample.m_nVolume = (int32)((m_asAudioEntities[id].m_afVolume[0] - 10.0f) * 3.0f) + 80;
		}
		if (TheCamera.SoundDistUp < 20.0f)
			m_sQueueSample.m_nVolume >>= 1;
		if (iSound == 4)
			iSound = 0;
		m_sQueueSample.m_nCounter = iSound++;
		m_sQueueSample.m_bIs2D = TRUE;
		m_sQueueSample.m_nPan = m_anRandomTable[2] % 16 + 55;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_nPriority = 0;
		m_sQueueSample.m_bReflections = FALSE;
		m_sQueueSample.m_bStatic = TRUE;
		AudioManager.AddSampleToRequestedQueue();
	}
	if (CWeather::Rain > 0.0f && (!CCullZones::CamNoRain() || !CCullZones::PlayerNoRain())) {
		m_sQueueSample.m_nSampleIndex = SFX_RAIN;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_RAIN);
		m_sQueueSample.m_nVolume = 25.0f * CWeather::Rain;
		m_sQueueSample.m_nCounter = 4;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_nPan = 63;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		m_sQueueSample.m_bIs2D = TRUE;
		m_sQueueSample.m_nFramesToPlay = 30;
		AudioManager.AddSampleToRequestedQueue();
	}
	x = 0.0f;
	y = 0.0f;
	CWindModifiers::FindWindModifier(TheCamera.GetPosition(), &x, &y);
	if (x < 0.0f)
		x = -x;
	if (y < 0.0f)
		y = -y;
	if (y < x)
		modifier = x;
	else
		modifier = y;
	modifier *= 10.0f;
	if (modifier > 1.0f)
		modifier = 1.0f;
	if (CWeather::Wind < modifier)
		wind = modifier;
	else
		wind = CWeather::Wind;
	if (wind > 0.0f && CObject::fDistToNearestTree < 75.0f) {
		m_sQueueSample.m_nSampleIndex = SFX_PALM_TREE_LO;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_PALM_TREE_LO);
		float treeWind = wind / 75.0f;
		m_sQueueSample.m_nVolume =
			treeWind * ((75.0f - CObject::fDistToNearestTree) * (m_anRandomTable[1] % 10 + 45.0f));
		m_sQueueSample.m_bReflections = FALSE;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_nCounter = 5;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_bIs2D = TRUE;
		m_sQueueSample.m_nFramesToPlay = 7;
		m_sQueueSample.m_nPan = 63;
		AudioManager.AddSampleToRequestedQueue();
		CObject::fDistToNearestTree = 999999.9f;
	}
}

void
cAudioManager::ProcessFrontEnd()
{
	static uint8 iSound = 0;
	static uint32 cPickupNextFrame = 0;
	static uint32 cPartMisComNextFrame = 0;
	static uint32 radioDial = 236;
	for (uint8 i = 0; i < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; i++) {
		bool processedPickup = false, processedMission = false, stereo = false, center = false, menu = false,
			 staticFreq = false;
		switch (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i]) {
		case SOUND_RADIO_CHANGE:
			if (m_anRandomTable[1] & 1)
				m_sQueueSample.m_nSampleIndex = radioDial + SFX_AK47_LEFT;
			else
				m_sQueueSample.m_nSampleIndex = radioDial + SFX_AK47_RELOAD;
			if (m_sQueueSample.m_nSampleIndex > SFX_RADIO_DIAL_3)
				m_sQueueSample.m_nSampleIndex -= 3;
			radioDial = m_sQueueSample.m_nSampleIndex;
			break;
		case SOUND_BULLETTRACE_1:
		case SOUND_BULLETTRACE_2: m_sQueueSample.m_nSampleIndex = (m_anRandomTable[0] & 1) + SFX_BULLET_PASS_1; break;
		case SOUND_FRONTEND_RADIO_TURN_OFF:
		case SOUND_FRONTEND_RADIO_TURN_ON: m_sQueueSample.m_nSampleIndex = SFX_RADIO_CLICK; break;
		case SOUND_PICKUP_BONUS:
		case SOUND_FRONTEND_MENU_STARTING:
		case SOUND_HUD:
			m_sQueueSample.m_nSampleIndex = SFX_INFO_LEFT;
			stereo = true;
			center = false;
			break;
		case SOUND_RACE_START_GO:
			m_sQueueSample.m_nSampleIndex = SFX_GO_LEFT;
			stereo = true;
			center = true;
			break;
		case SOUND_RACE_START_3:
		case SOUND_RACE_START_2:
		case SOUND_RACE_START_1:
		case SOUND_PART_MISSION_COMPLETE:
			m_sQueueSample.m_nSampleIndex = SFX_PART_MISSION_COMPLETE_LEFT;
			stereo = true;
			center = true;
			processedMission = true;
			break;
		case SOUND_CLOCK_TICK:
			m_sQueueSample.m_nSampleIndex = SFX_TIMER;
			MusicManager.m_bClockTickPlaying = 1;
			break;
		case SOUND_GARAGE_BOMB1_SET:
		case SOUND_GARAGE_BOMB2_SET:
		case SOUND_GARAGE_BOMB3_SET:
		case SOUND_PICKUP_WEAPON_BOUGHT:
		case SOUND_PICKUP_WEAPON:
			processedPickup = true;
			stereo = true;
			center = true;
			m_sQueueSample.m_nSampleIndex = SFX_WEAPON_LEFT;
			break;
		case SOUND_PICKUP_HIDDEN_PACKAGE:
		case SOUND_PICKUP_PACMAN_PILL:
		case SOUND_PICKUP_PACMAN_PACKAGE:
		case SOUND_PICKUP_FLOAT_PACKAGE:
			m_sQueueSample.m_nSampleIndex = SFX_PART_MISSION_COMPLETE_LEFT;
			processedPickup = true;
			stereo = true;
			center = true;
			break;
		case SOUND_80:
			processedPickup = true;
			stereo = true;
			center = true;
			m_sQueueSample.m_nSampleIndex = SFX_WEAPON_LEFT;
			staticFreq = true;
			break;
		case SOUND_GARAGE_NO_MONEY:
		case SOUND_GARAGE_BAD_VEHICLE:
		case SOUND_GARAGE_BOMB_ALREADY_SET:
			stereo = true;
			center = true;
			staticFreq = true;
			m_sQueueSample.m_nSampleIndex = SFX_WEAPON_LEFT;
			break;
		case SOUND_GARAGE_OPENING:
		case SOUND_71:
		case SOUND_GARAGE_VEHICLE_DECLINED:
		case SOUND_GARAGE_VEHICLE_ACCEPTED:
			m_sQueueSample.m_nSampleIndex = SFX_MONEY_LEFT;
			processedPickup = true;
			stereo = true;
			break;
		case SOUND_PICKUP_HEALTH:
		case SOUND_81:
		case SOUND_PICKUP_ADRENALINE:
			m_sQueueSample.m_nSampleIndex = SFX_MONEY_LEFT;
			processedPickup = true;
			stereo = true;
			break;
		case SOUND_PICKUP_ARMOUR:
		case SOUND_PICKUP_MONEY:
		case SOUND_EVIDENCE_PICKUP:
		case SOUND_UNLOAD_GOLD:
			m_sQueueSample.m_nSampleIndex = SFX_MONEY_LEFT;
			processedPickup = true;
			stereo = true;
			break;
		case SOUND_BEEP:
			m_sQueueSample.m_nSampleIndex = SFX_BEEP;
			stereo = false;
			center = false;
			staticFreq = false;
			break;
		case SOUND_PAGER:
			m_sQueueSample.m_nSampleIndex = SFX_PAGER;
			stereo = false;
			center = false;
			staticFreq = false;
			break;
		case SOUND_FRONTEND_HIGHLIGHT_OPTION:
			m_sQueueSample.m_nSampleIndex = SFX_FE_SELECT;
			stereo = false;
			menu = true;
			break;
		case SOUND_FRONTEND_ENTER_OR_ADJUST:
			m_sQueueSample.m_nSampleIndex = SFX_FE_HIGHLIGHT;
			stereo = false;
			menu = true;
			break;
		case SOUND_FRONTEND_BACK:
			stereo = false;
			menu = true;
			m_sQueueSample.m_nSampleIndex = SFX_FE_BACK;
			break;
		case SOUND_FRONTEND_FAIL:
			stereo = true;
			menu = true;
			m_sQueueSample.m_nSampleIndex = SFX_FE_ERROR_LEFT;
			break;
		case SOUND_FRONTEND_AUDIO_TEST:
			m_sQueueSample.m_nSampleIndex = m_anRandomTable[0] % 3 + SFX_FE_NOISE_BURST_1;
			menu = true;
			break;
		case SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM: m_sQueueSample.m_nSampleIndex = SFX_ERROR_FIRE_RIFLE; break;
		case SOUND_WEAPON_ROCKET_SHOT_NO_ZOOM: m_sQueueSample.m_nSampleIndex = SFX_ERROR_FIRE_ROCKET_LAUNCHER; break;
		case SOUND_AMMUNATION_IMRAN_ARM_BOMB: m_sQueueSample.m_nSampleIndex = SFX_ARM_BOMB; break;
		default: continue;
		}
		if (processedPickup) {
			if (m_FrameCounter <= cPickupNextFrame)
				continue;
			cPickupNextFrame = m_FrameCounter + 5;
		} else if (processedMission) {
			if (m_FrameCounter <= cPartMisComNextFrame)
				continue;
			cPartMisComNextFrame = m_FrameCounter + 5;
		}
		if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_FRONTEND_RADIO_TURN_OFF)
			m_sQueueSample.m_nFrequency = 28509;
		else if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_FRONTEND_RADIO_TURN_ON)
			m_sQueueSample.m_nFrequency = 32000;
		else if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_BULLETTRACE_1 ||
			m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_BULLETTRACE_2) {
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
		} else if (staticFreq)
			m_sQueueSample.m_nFrequency = 5382;
		else {
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			if (m_sQueueSample.m_nSampleIndex >= SFX_RADIO_DIAL_1 && m_sQueueSample.m_nSampleIndex <= SFX_RADIO_DIAL_3)
				m_sQueueSample.m_nFrequency += RandomDisplacement(1500);
		}
		if (m_sQueueSample.m_nSampleIndex >= SFX_RADIO_DIAL_1 && m_sQueueSample.m_nSampleIndex <= SFX_RADIO_DIAL_3)
			m_sQueueSample.m_nVolume = 103;
		else
			m_sQueueSample.m_nVolume = MAX_VOLUME;
		if (m_sQueueSample.m_nSampleIndex == SFX_UNUSED_180 && CWeather::Wind > 1.0f)
			m_sQueueSample.m_nVolume = m_sQueueSample.m_nVolume * (CWeather::Wind - 1.0f);
		m_sQueueSample.m_nCounter = iSound++;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_bStatic = TRUE;
		if (menu)
			m_sQueueSample.m_nBankIndex = SFX_BANK_FRONT_END_MENU;
		else
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nPriority = 0;
		m_sQueueSample.m_bIs2D = TRUE;
		if (stereo) {
			m_sQueueSample.m_nPan = 0;
			m_sQueueSample.m_fDistance = 1.0f;
		} else {
			if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_BULLETTRACE_1) {
				m_sQueueSample.m_nPan = 20;
				m_sQueueSample.m_nVolume = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
				m_sQueueSample.m_nPriority = 10;
				m_sQueueSample.m_fDistance = 100.0f;
			} else if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_BULLETTRACE_2) {
				m_sQueueSample.m_nPan = 107;
				m_sQueueSample.m_nVolume = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
				m_sQueueSample.m_nPriority = 10;
				m_sQueueSample.m_fDistance = 100.0f;
			} else {
				m_sQueueSample.m_fDistance = 1.0f;
				m_sQueueSample.m_nPan = 63;
			}
		}
		m_sQueueSample.m_bReflections = FALSE;
		AudioManager.AddSampleToRequestedQueue();
		uint32 sample = m_sQueueSample.m_nSampleIndex;
		if (stereo) {
			m_sQueueSample.m_nSampleIndex = sample + SFX_AK47_LEFT;
			m_sQueueSample.m_nCounter = iSound++;
			m_sQueueSample.m_nPan = 127 - m_sQueueSample.m_nPan;
			AudioManager.AddSampleToRequestedQueue();
		}
		if (center) {
			m_sQueueSample.m_nSampleIndex = sample - 1;
			m_sQueueSample.m_nCounter = iSound++;
			m_sQueueSample.m_nPan = 63;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			AudioManager.AddSampleToRequestedQueue();
		}
	}
}

// The two are the common part of many one shot sounds of ProcessPedOneShots
void
cAudioManager::SetUpPedOneShot(uint32 sample, uint8 &counter, uint8 &vol, float &maxDistSquared, uint8 &unk)
{
	m_sQueueSample.m_nSampleIndex = sample;
	m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	m_sQueueSample.m_nFrequency = 12000;
	m_sQueueSample.m_nCounter = counter++;
	unk = 1;
	m_sQueueSample.m_nPriority = 2;
	m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	m_sQueueSample.m_MaxDistance = 30.0f;
	vol = m_anRandomTable[3] % 26 + 100;
	maxDistSquared = 30.0f * 30.0f;
	m_sQueueSample.m_nLoopCount = 1;
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_bStatic = TRUE;
	m_sQueueSample.m_bReflections = TRUE;
}

void
cAudioManager::SetUpPedOneShot(uint32 sample, uint8 &counter, uint8 &vol, float &maxDistSquared, uint8 &unk,
	uint32 frequency, uint8 volume, const wchar_t *name)
{
	m_sQueueSample.m_nSampleIndex = sample;
	m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	m_sQueueSample.m_nFrequency = frequency;
	m_sQueueSample.m_nCounter = counter++;
	unk = 1;
	m_sQueueSample.m_nPriority = 2;
	m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	m_sQueueSample.m_MaxDistance = 30.0f;
	if (volume)
		vol = volume;
	else
		vol = 100;
	maxDistSquared = 30.0f * 30.0f;
	m_sQueueSample.m_nLoopCount = 1;
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_bStatic = TRUE;
	m_sQueueSample.m_bReflections = TRUE;
}

void
cAudioManager::ProcessProjectiles()
{
	uint8 vol;
	float maxDistSquared;
	for (uint8 i = 0; i < 32; i++) {
		if (CProjectileInfo::GetProjectileInfo(i)->m_bInUse) {
			switch (CProjectileInfo::GetProjectileInfo(i)->m_eWeaponType) {
			case WEAPONTYPE_ROCKET:
				m_sQueueSample.m_MaxDistance = 90.0f;
				maxDistSquared = 90.0f * 90.0f;
				m_sQueueSample.m_nSampleIndex = SFX_ROCKET_FLY;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_ROCKET_FLY);
				vol = 127;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_nFramesToPlay = 3;
				break;
			case WEAPONTYPE_MOLOTOV:
				m_sQueueSample.m_MaxDistance = 30.0f;
				maxDistSquared = 30.0f * 30.0f;
				m_sQueueSample.m_nSampleIndex = SFX_PED_ON_FIRE;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nFrequency = 32 * SampleManager.GetSampleBaseFrequency(SFX_PED_ON_FIRE) / 25;
				vol = 50;
				m_sQueueSample.m_nPriority = 7;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_nFramesToPlay = 3;
				break;
			case WEAPONTYPE_TEARGAS:
				m_sQueueSample.m_MaxDistance = 40.0f;
				maxDistSquared = 40.0f * 40.0f;
				m_sQueueSample.m_nSampleIndex = SFX_PALM_TREE_LO;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nFrequency = 13879 + i * 10;
				vol = 80;
				m_sQueueSample.m_nPriority = 7;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_nFramesToPlay = 3;
				break;
			default: continue;
			}
			m_sQueueSample.m_vecPos = CProjectileInfo::ms_apProjectile[i]->GetPosition();
			float distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
			if (distSquared < maxDistSquared) {
				m_sQueueSample.m_fDistance = Sqrt(distSquared);
				m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = i;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
	}
}

void
cAudioManager::ProcessEscalators()
{
	for (uint8 i = 0; i < CEscalators::NumEscalators; i++) {
		if (!CEscalators::aEscalators[i].m_bIsActive)
			continue;
		m_sQueueSample.m_vecPos = CEscalators::aEscalators[i].m_midPoint;
		float distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
		if (distSquared < 30.0f * 30.0f) {
			m_sQueueSample.m_fDistance = Sqrt(distSquared);
			m_sQueueSample.m_nVolume = ComputeVolume(26, 30.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nSampleIndex = SFX_BOAT_V12_LOOP;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nFrequency = i * 50 % 250 + 3973;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 3.0f;
				m_sQueueSample.m_MaxDistance = 30.0f;
				m_sQueueSample.m_nCounter = i;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_bReflections = FALSE;
				m_sQueueSample.m_nFramesToPlay = 5;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
	}
}

void
cAudioManager::ProcessGarages()
{
	float distSquared;
	bool8 distCalculated;
	uint8 state;
	uint32 sampleIndex;
	static uint8 iSound = 32;
	//! FAKE: both are set again at the door, no reason seen
	bool8 isStatic = TRUE, reflections = TRUE;
	for (uint8 i = 0; i < CGarages::NumGarages; i++) {
		CGarage &garage = CGarages::aGarages[i];
		if (garage.m_eGarageType == GARAGE_NONE)
			continue;
		if (garage.m_pDoor1)
			m_sQueueSample.m_vecPos = garage.m_pDoor1->GetPosition();
		else if (garage.m_pDoor2)
			m_sQueueSample.m_vecPos = garage.m_pDoor2->GetPosition();
		else
			continue;
		distCalculated = FALSE;
		distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
		if (distSquared < 80.0f * 80.0f) {
			state = CGarages::aGarages[i].m_eGarageState;
			if (state == GS_OPENING || state == GS_CLOSING || state == GS_AFTERDROPOFF) {
				CalculateDistance(distCalculated, distSquared);
				m_sQueueSample.m_nVolume = ComputeVolume(127, 80.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					if (CGarages::aGarages[i].m_eGarageType == GARAGE_CRUSHER) {
						if (CGarages::aGarages[i].m_eGarageState == GS_AFTERDROPOFF) {
							if (m_FrameCounter & 1) {
								if (m_anRandomTable[1] & 1)
									m_sQueueSample.m_nSampleIndex = (m_anRandomTable[2] & 3) + SFX_COL_CAR_1;
								else
									m_sQueueSample.m_nSampleIndex = (m_anRandomTable[2] & 3) + SFX_COL_CAR_PANEL_1;
								m_sQueueSample.m_nFrequency =
									SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex) >> 1;
								m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
								m_sQueueSample.m_nLoopCount = 1;
								m_sQueueSample.m_bStatic = TRUE;
								m_sQueueSample.m_nCounter = iSound++;
								if (iSound < 32)
									iSound = 32;
							} else
								goto CheckGarageEvents;
						} else {
							m_sQueueSample.m_nCounter = i;
							m_sQueueSample.m_nLoopCount = 0;
							m_sQueueSample.m_nFramesToPlay = 3;
							m_sQueueSample.m_nSampleIndex = SFX_FISHING_BOAT_IDLE;
							m_sQueueSample.m_nFrequency = 6543;
							m_sQueueSample.m_bStatic = FALSE;
						}
					} else {
						m_sQueueSample.m_nCounter = i;
						m_sQueueSample.m_nSampleIndex = SFX_GARAGE_DOOR_LOOP;
						m_sQueueSample.m_nFrequency = 13961;
						m_sQueueSample.m_nLoopCount = 0;
						m_sQueueSample.m_nFramesToPlay = 3;
						m_sQueueSample.m_bStatic = FALSE;
					}
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_nPriority = 3;
					m_sQueueSample.m_bReflections = FALSE;
					m_sQueueSample.m_MaxDistance = 80.0f;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
	CheckGarageEvents:
		for (uint8 j = 0; j < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; j++) {
			switch (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[j]) {
			case SOUND_GARAGE_DOOR_CLOSED:
			case SOUND_GARAGE_DOOR_OPENED:
				if (distSquared >= 80.0f * 80.0f)
					break;
				CalculateDistance(distCalculated, distSquared);
				m_sQueueSample.m_nVolume = ComputeVolume(60, 80.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					if (CGarages::aGarages[i].m_eGarageType == GARAGE_CRUSHER) {
						m_sQueueSample.m_nSampleIndex = SFX_COL_CAR_PANEL_2;
						m_sQueueSample.m_nFrequency = 6735;
					} else if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[j] ==
						SOUND_GARAGE_DOOR_OPENED) {
						m_sQueueSample.m_nFrequency = 22000;
						m_sQueueSample.m_nSampleIndex = SFX_COL_CAR_PANEL_2;
					} else {
						m_sQueueSample.m_nSampleIndex = SFX_COL_GARAGE_DOOR_1;
						m_sQueueSample.m_nFrequency = 18000;
					}
					isStatic = TRUE;
					uint32 priority = 4;
					m_sQueueSample.m_bStatic = isStatic;
					m_sQueueSample.m_MaxDistance = 80.0f;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_fSpeedMultiplier = 0.0f;
					m_sQueueSample.m_nPriority = priority;
					reflections = TRUE;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 1;
					m_sQueueSample.m_nCounter = iSound++;
					if (iSound < 32)
						iSound = 32;
					m_sQueueSample.m_bReflections = reflections;
					AudioManager.AddSampleToRequestedQueue();
				}
				break;
			default: break;
			}
		}
	}
}

void
cAudioManager::ProcessFireHydrant()
{
	bool8 distCalculated = FALSE;
	float distSquared;
	m_sQueueSample.m_vecPos = ((CEntity *)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_pEntity)->GetPosition();
	distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (distSquared < 35.0f * 35.0f) {
		CalculateDistance(distCalculated, distSquared);
		m_sQueueSample.m_nVolume = ComputeVolume(40, 35.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 0;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_TAXI;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 4;
			m_sQueueSample.m_nFrequency = 15591;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = 35.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
	}
}

// ---- mission audio ----

// The five slots. Names ours
uint8 g_bMissionAudioLoadFailed[MISSION_AUDIO_SLOTS] = { FALSE, FALSE, FALSE, FALSE, FALSE };
extern int32 gMissionAudioLoaded[MISSION_AUDIO_SLOTS];
extern int32 gMissionAudioReserved[MISSION_AUDIO_SLOTS];
extern int32 gMissionAudioPed[MISSION_AUDIO_SLOTS];
extern char *gMissionAudioTextKey[MISSION_AUDIO_SLOTS];
extern int32 gMissionAudioTotalLength;
extern int32 gMissionAudioDuck[MISSION_AUDIO_SLOTS];
extern int32 gMissionAudioLength[MISSION_AUDIO_SLOTS];
extern int32 gMissionAudioReleasePending[MISSION_AUDIO_SLOTS];
extern uint32 *gMissionAudioLookupTable; // SampMan.cpp

// AUDIO/M_LOOKUP.BIN holds the keys of the names; a name that is not in it plays "RENC1AA"
uint32
FindMissionAudioSfx(const char *name)
{
	int32 i = 0;
	base::cStringT<char> str(name, strlen(name));
	strupr(str.m_data);
	uint32 key = CKeyGen::GetKey(str.m_data);
	for (; i < gNumMissionAudioSamples; i++) {
		if (gMissionAudioLookupTable[i] == key) {
			i += SAMPLEBANK_END - 1;
			return i;
		}
	}
	str = "RENC1AA";
	int32 j = 0;
	key = CKeyGen::GetKey(str.m_data);
	for (; j < gNumMissionAudioSamples; j++) {
		if (gMissionAudioLookupTable[j] == key) {
			j += SAMPLEBANK_END - 1;
			return j;
		}
	}
	return NO_SAMPLE;
}

bool8
cAudioManager::MissionScriptAudioUsesPoliceChannel(uint32)
{
	return FALSE;
}

void
cAudioManager::PreloadMissionAudioWithSpeaker(uint8 slot, char *name, int32 pedHandle, char *textKey)
{
	if (slot < MISSION_AUDIO_SLOTS) {
		gMissionAudioPed[slot] = pedHandle;
		gMissionAudioTextKey[slot] = textKey;
		gMissionAudioKeep[slot] = 0;
		gMissionAudioDuck[slot] = 1;
		gMissionAudioReleasePending[slot] = 0;
		PreloadMissionAudio(slot, name);
	}
}

void
cAudioManager::PreloadMissionAudio(uint8 slot, char *name)
{
	if (m_bIsInitialised && slot < MISSION_AUDIO_SLOTS) {
		uint32 sfx = FindMissionAudioSfx(name);
		SetMissionAudioLoaded(slot, SampleManager.GetSampleLength(sfx));
		if (sfx != NO_SAMPLE) {
			m_nMissionAudioSampleIndex[slot] = sfx;
			m_nMissionAudioLoadingStatus[slot] = LOADING_STATUS_NOT_LOADED;
			m_nMissionAudioPlayStatus[slot] = PLAY_STATUS_STOPPED;
			m_bIsMissionAudioPlaying[slot] = FALSE;
			m_nMissionAudioFramesToPlay[slot] =
				m_nTimeSpent * SampleManager.GetSampleLength(sfx) / SampleManager.GetSampleBaseFrequency(sfx);
			m_nMissionAudioFramesToPlay[slot] = 11 * m_nMissionAudioFramesToPlay[slot] / 10;
			m_bIsMissionAudioAllowedToPlay[slot] = FALSE;
			m_bIsMissionAudio2D[slot] = TRUE;
			g_bMissionAudioLoadFailed[slot] = FALSE;
		}
	}
}

int32
cAudioManager::ReserveMissionAudioSlot()
{
	for (int32 i = 0; i < MISSION_AUDIO_SLOTS; i++) {
		if (gMissionAudioReserved[i] == 0) {
			gMissionAudioReserved[i] = 1;
			return i;
		}
	}
	return -1;
}

int32
cAudioManager::GetNumReservedMissionAudioSlots()
{
	int32 num = 0;
	for (int32 i = 0; i < MISSION_AUDIO_SLOTS; i++)
		if (gMissionAudioReserved[i] == 1)
			num++;
	return num;
}

void
cAudioManager::SetMissionAudioLoaded(uint8 slot, uint32 length)
{
	if (slot < MISSION_AUDIO_SLOTS) {
		gMissionAudioTotalLength += length;
		gMissionAudioLength[slot] = length;
		gMissionAudioLoaded[slot] = 1;
	}
}

void
cAudioManager::ReleaseMissionAudioSlot(uint8 slot)
{
	if (slot < MISSION_AUDIO_SLOTS && gMissionAudioLoaded[slot] && !gMissionAudioReleasePending[slot]) {
		if (m_nMissionAudioLoadingStatus[slot] == LOADING_STATUS_LOADING)
			gMissionAudioReleasePending[slot] = 1;
		else
			ResetMissionAudioSlot(slot);
	}
}

void
cAudioManager::ResetMissionAudioSlot(uint8 slot)
{
	gMissionAudioTotalLength -= gMissionAudioLength[slot];
	gMissionAudioLength[slot] = 0;
	gMissionAudioLoaded[slot] = 0;
	gMissionAudioPed[slot] = -1;
	gMissionAudioReserved[slot] = 0;
	gMissionAudioDuck[slot] = 1;
	gMissionAudioTextKey[slot] = nil;
	gMissionAudioKeep[slot] = 0;
	gMissionAudioReleasePending[slot] = 0;
	m_nMissionAudioSampleIndex[slot] = NO_SAMPLE;
}

bool
cAudioManager::ReleasesMissionAudioSlotItself(uint8 slot)
{
	if (gMissionAudioKeep[slot] == 0) {
		if (gMissionAudioPed[slot] != -1 || gMissionAudioTextKey[slot] != nil)
			return true;
	}
	return false;
}

uint8
cAudioManager::GetMissionAudioLoadingStatus(uint8 slot)
{
	if (m_bIsInitialised && slot < MISSION_AUDIO_SLOTS) {
		ProcessMissionAudioSlot(slot);
		return m_nMissionAudioLoadingStatus[slot];
	}
	return LOADING_STATUS_LOADED;
}

void
cAudioManager::SetMissionAudioLocation(uint8 slot, float x, float y, float z)
{
	if (m_bIsInitialised && slot < MISSION_AUDIO_SLOTS) {
		m_bIsMissionAudio2D[slot] = FALSE;
		m_vecMissionAudioPosition[slot].x = x;
		m_vecMissionAudioPosition[slot].y = y;
		m_vecMissionAudioPosition[slot].z = z;
	}
}

int32
cAudioManager::GetMissionAudioLength(uint8 slot)
{
	if (m_bIsInitialised && slot < MISSION_AUDIO_SLOTS) {
		uint32 sample = m_nMissionAudioSampleIndex[slot];
		float length = SampleManager.GetSampleLength(sample);
		length -= 48.0f;
		length /= SampleManager.GetSampleBaseFrequency(sample);
		length *= 1000.0f;
		return length;
	}
	return 0;
}

void
cAudioManager::PlayLoadedMissionAudio(uint8 slot, int32 duck)
{
	if (m_bIsInitialised && slot < MISSION_AUDIO_SLOTS && m_nMissionAudioSampleIndex[slot] != NO_SAMPLE &&
		m_nMissionAudioLoadingStatus[slot] == LOADING_STATUS_LOADED &&
		m_nMissionAudioPlayStatus[slot] != PLAY_STATUS_PLAYING) {
		unk_2 ^= 1;
		m_nMissionAudioChannel[slot] = slot;
		m_nMissionAudioPlayStatus[slot] = PLAY_STATUS_STOPPED;
		m_bIsMissionAudioAllowedToPlay[slot] = TRUE;
		gMissionAudioDuck[slot] = duck;
		if (gMissionAudioTextKey[slot]) {
			if (cPreferences::Instance()->GetSubtitles())
				CMessages::AddMessageJumpQ(
					TheText.Get(gMissionAudioTextKey[slot]), GetMissionAudioLength(slot), 1, 0, 1);
			else
				CMessages::AddToPreviousBriefArray(
					TheText.Get(gMissionAudioTextKey[slot]), -1, -1, -1, -1, -1, -1, nil);
		}
		uint32 sample = m_nMissionAudioSampleIndex[slot];
		m_bIsMissionAudioPlaying[slot] = FALSE;
		m_nMissionAudioFramesToPlay[slot] =
			m_nTimeSpent * SampleManager.GetSampleLength(sample) / SampleManager.GetSampleBaseFrequency(sample);
		m_nMissionAudioFramesToPlay[slot] = 11 * m_nMissionAudioFramesToPlay[slot] / 10;
	}
}

void
cAudioManager::StopMissionAudioOfPed(CPed *ped)
{
	int8 slot = -1;
	for (int32 i = 0; i < MISSION_AUDIO_SLOTS; i++) {
		if (gMissionAudioPed[i] != -1 && CPools::ms_pPedPool->GetAt(gMissionAudioPed[i]) == ped) {
			slot = i;
			break;
		}
	}
	if (slot != -1) {
		if (gMissionAudioTextKey[slot])
			CMessages::ClearThisPrint(TheText.Get(gMissionAudioTextKey[slot]));
		ClearMissionAudio(slot);
		ReleaseMissionAudioSlot(slot);
	}
}

bool
cAudioManager::ShouldDuckMissionAudio(uint8 slot)
{
	if (MusicManager.m_bClockTickPlaying)
		return true;
	if (IsMissionAudioSamplePlaying(slot) && IsMissionAudioDucking(slot) && SampleManager.m_nEffectsVolume)
		return true;
	return false;
}

int32
cAudioManager::IsMissionAudioDucking(uint8 slot)
{
	return gMissionAudioDuck[slot];
}

bool
cAudioManager::IsMissionAudioSampleFinished(uint8 slot)
{
	if (m_bIsInitialised) {
		if (slot < MISSION_AUDIO_SLOTS)
			return m_nMissionAudioPlayStatus[slot] == PLAY_STATUS_FINISHED;
		return true;
	}
	static uint32 cPretendFrame[MISSION_AUDIO_SLOTS] = { 1, 1 };
	return cPretendFrame[slot]++ % 64 == 0;
}

bool8
cAudioManager::IsMissionAudioSamplePlaying(uint8 slot)
{
	if (m_bIsInitialised) {
		if (slot < MISSION_AUDIO_SLOTS)
			return m_nMissionAudioPlayStatus[slot] == PLAY_STATUS_PLAYING;
		return TRUE;
	}
	static uint32 cPretendFrame[MISSION_AUDIO_SLOTS] = { 1, 1 };
	return cPretendFrame[slot]++ % 64 != 0;
}

void
cAudioManager::ClearMissionAudio(uint8 slot)
{
	if (m_bIsInitialised && slot < MISSION_AUDIO_SLOTS) {
		m_nMissionAudioSampleIndex[slot] = NO_SAMPLE;
		m_nMissionAudioLoadingStatus[slot] = LOADING_STATUS_NOT_LOADED;
		m_nMissionAudioPlayStatus[slot] = PLAY_STATUS_STOPPED;
		m_bIsMissionAudioPlaying[slot] = FALSE;
		m_bIsMissionAudioAllowedToPlay[slot] = FALSE;
		m_bIsMissionAudio2D[slot] = TRUE;
		m_nMissionAudioFramesToPlay[slot] = 0;
		m_bIsMissionAudioPhoneCall[slot] = FALSE;
		uint8 channel = m_nMissionAudioChannel[slot];
		if (m_bIsSurround)
			SampleManager.StopChannel(channel + CHANNEL_DTS_MISSION_AUDIO_1);
		else
			SampleManager.StopChannel(channel + CHANNEL_MISSION_AUDIO_1);
	}
}

void
cAudioManager::ProcessMissionAudio()
{
	if (!m_bIsInitialised)
		return;
	for (uint8 i = 0; i < MISSION_AUDIO_SLOTS; i++)
		ProcessMissionAudioSlot(i);
	if (m_bIsMissionAudioPhoneCall[0] || m_bIsMissionAudioPhoneCall[1])
		m_nGlobalSfxVolumeMultiplier = 64;
	else if (m_nGlobalSfxVolumeMultiplier < MAX_VOLUME) {
		m_nGlobalSfxVolumeMultiplier += 5;
		if (m_nGlobalSfxVolumeMultiplier > MAX_VOLUME)
			m_nGlobalSfxVolumeMultiplier = MAX_VOLUME;
	}
}

void
cAudioManager::ProcessMissionAudioSlot(uint8 slot)
{
	static uint8 nCheckPlayingDelay[MISSION_AUDIO_SLOTS] = { 0, 0, 0, 0, 0 };
	static uint8 nFramesUntilFailedLoad[MISSION_AUDIO_SLOTS] = { 0, 0, 0, 0, 0 };
	static uint8 nFramesForPretendPlaying[MISSION_AUDIO_SLOTS] = { 0, 0, 0, 0, 0 };
	uint8 index = m_nMissionAudioChannel[slot];
	bool finished = false;
	uint8 channel, vol;
	uint32 pan;
	float distSquared;
	CVector vec;
	if (gMissionAudioReleasePending[slot] && m_nMissionAudioLoadingStatus[slot] != LOADING_STATUS_LOADING)
		ResetMissionAudioSlot(slot);
	if (m_nMissionAudioSampleIndex[slot] == NO_SAMPLE && m_nMissionAudioLoadingStatus[slot] != LOADING_STATUS_LOADING)
		return;
	switch (m_nMissionAudioLoadingStatus[slot]) {
	case LOADING_STATUS_NOT_LOADED:
		if (SampleManager.LoadMissionAudio(slot, m_nMissionAudioSampleIndex[slot])) {
			m_nMissionAudioLoadingStatus[slot] = LOADING_STATUS_LOADING;
			nFramesUntilFailedLoad[slot] = 0;
		}
		return;
	case LOADING_STATUS_LOADING:
		if (SampleManager.IsMissionAudioLoaded(slot, m_nMissionAudioSampleIndex[slot]) != LOADING_STATUS_LOADED) {
			nFramesUntilFailedLoad[slot]++;
			SampleManager.LoadMissionAudio(slot, m_nMissionAudioSampleIndex[slot]);
			return;
		}
		m_nMissionAudioLoadingStatus[slot] = LOADING_STATUS_LOADED;
		if (gMissionAudioReleasePending[slot])
			return;
	case LOADING_STATUS_LOADED: break;
	default: return;
	}
	if (!m_bIsMissionAudioAllowedToPlay[slot])
		return;
	channel = CHANNEL_MISSION_AUDIO_1;
	if (m_bIsSurround)
		channel = CHANNEL_DTS_MISSION_AUDIO_1;
	if (g_bMissionAudioLoadFailed[slot]) {
		if (m_bTimerJustReset) {
			ClearMissionAudio(slot);
			if (m_bIsSurround)
				SampleManager.StopChannel(CHANNEL_DTS_POLICE_RADIO);
			else
				SampleManager.StopChannel(CHANNEL_POLICE_RADIO);
			SampleManager.StopChannel(channel + index);
			nCheckPlayingDelay[slot] = 0;
			nFramesUntilFailedLoad[slot] = 0;
			nFramesForPretendPlaying[slot] = 0;
		} else if (!m_bIsPaused) {
			if (++nFramesForPretendPlaying[slot] >= 90) {
				m_nMissionAudioPlayStatus[slot] = PLAY_STATUS_FINISHED;
				m_bIsMissionAudioAllowedToPlay[slot] = FALSE;
				if (ReleasesMissionAudioSlotItself(slot))
					ReleaseMissionAudioSlot(slot);
			} else
				m_nMissionAudioPlayStatus[slot] = PLAY_STATUS_PLAYING;
		}
		return;
	}
	uint8 status = m_nMissionAudioPlayStatus[slot];
	if (status == PLAY_STATUS_STOPPED) {
		SampleManager.InitialiseChannel(
			channel + index, m_nMissionAudioSampleIndex[slot], SFX_BANK_MISSION_AUDIO, 1, 0);
		if (m_bIsPaused)
			SampleManager.SetChannelFrequency(channel + index, 0);
		else
			SampleManager.SetChannelFrequency(
				channel + index, SampleManager.GetSampleBaseFrequency(m_nMissionAudioSampleIndex[slot]));
		if (m_bIsMissionAudio2D[slot]) {
			SampleManager.SetChannelVolume(channel + index, MAX_VOLUME, false);
			SampleManager.SetChannelPan(channel + index, 63);
			SampleManager.SetChannelPan(channel + index, 63);
		} else {
			distSquared = GetDistanceSquared(m_vecMissionAudioPosition[slot]);
			if (distSquared < 80.0f * 80.0f) {
				vol = ComputeVolume(MAX_VOLUME, 80.0f, Sqrt(distSquared));
				TranslateEntity(&m_vecMissionAudioPosition[slot], &vec);
				pan = ComputePan(80.0f, &vec);
			} else {
				vol = 0;
				pan = 63;
			}
			SampleManager.SetChannelVolume(channel + index, vol, false);
			SampleManager.SetChannelPan(channel + index, pan);
		}
		SampleManager.StartChannel(channel + index);
		m_nMissionAudioPlayStatus[slot] = PLAY_STATUS_PLAYING;
		nCheckPlayingDelay[slot] = 30;
	} else if (status == PLAY_STATUS_PLAYING) {
		if (m_bTimerJustReset) {
			ClearMissionAudio(slot);
			if (m_bIsSurround)
				SampleManager.StopChannel(CHANNEL_DTS_POLICE_RADIO);
			else
				SampleManager.StopChannel(CHANNEL_POLICE_RADIO);
			SampleManager.StopChannel(channel + index);
			return;
		}
		if (MissionScriptAudioUsesPoliceChannel(m_nMissionAudioSampleIndex[slot])) {
			if (m_bIsPaused)
				return;
			if (nCheckPlayingDelay[slot]) {
				nCheckPlayingDelay[slot]--;
				return;
			}
			if (g_bMissionAudioLoadFailed[slot]) {
				if (m_nMissionAudioFramesToPlay[slot]-- == 0)
					finished = true;
				else
					finished = false;
			} else {
				if (GetMissionScriptPoliceAudioPlayingStatus() == PLAY_STATUS_FINISHED)
					finished = true;
				else
					finished = false;
			}
			if (finished) {
				m_nMissionAudioPlayStatus[slot] = PLAY_STATUS_FINISHED;
				if (m_bIsSurround)
					SampleManager.StopChannel(CHANNEL_DTS_POLICE_RADIO);
				else
					SampleManager.StopChannel(CHANNEL_POLICE_RADIO);
				m_nMissionAudioFramesToPlay[slot] = 0;
			}
		} else if (m_bIsMissionAudioPlaying[slot]) {
			if (g_bMissionAudioLoadFailed[slot]) {
				if (!m_bIsPaused) {
					if (m_nMissionAudioFramesToPlay[slot]-- == 0)
						finished = true;
					else
						finished = false;
				}
			} else {
				if (SampleManager.GetChannelUsedFlag(channel + index) == 0)
					finished = true;
				else
					finished = false;
			}
			if (finished) {
				m_nMissionAudioPlayStatus[slot] = PLAY_STATUS_FINISHED;
				m_bIsMissionAudioAllowedToPlay[slot] = FALSE;
				SampleManager.StopChannel(channel + index);
				m_nMissionAudioFramesToPlay[slot] = 0;
				if (ReleasesMissionAudioSlotItself(slot))
					ReleaseMissionAudioSlot(slot);
			} else if (m_bIsPaused)
				SampleManager.SetChannelFrequency(channel + index, 0);
			else {
				SampleManager.SetChannelFrequency(
					channel + index, SampleManager.GetSampleBaseFrequency(m_nMissionAudioSampleIndex[slot]));
				if (TheCamera.m_bMusicFading)
					SampleManager.SetChannelVolume(channel + index, MAX_VOLUME, false);
				if (!m_bIsMissionAudio2D[slot]) {
					distSquared = GetDistanceSquared(m_vecMissionAudioPosition[slot]);
					if (distSquared < 80.0f * 80.0f) {
						vol = ComputeVolume(MAX_VOLUME, 80.0f, Sqrt(distSquared));
						TranslateEntity(&m_vecMissionAudioPosition[slot], &vec);
						pan = ComputePan(80.0f, &vec);
					} else {
						vol = 0;
						pan = 63;
					}
					SampleManager.SetChannelVolume(channel + index, vol, false);
					SampleManager.SetChannelPan(channel + index, pan);
				}
			}
		} else if (!m_bIsPaused) {
			if (nCheckPlayingDelay[slot]-- != 0) {
				if (!SampleManager.GetChannelUsedFlag(channel + index))
					return;
				nCheckPlayingDelay[slot] = 0;
				m_bIsMissionAudioPlaying[slot] = TRUE;
			} else
				m_bIsMissionAudioPlaying[slot] = TRUE;
		}
	}
}

// Bicycles, new in VCS (names ours).
static float fWheelMinVol = 2.0f; // 4867B8
static float fChainMinVol = -10.0f; // 4867BC
static float fWheelSlowFreq = 0.95f; // 4867C0
static float fWheelMinFreq = 1.05f; // 4867C4
static float fWheelLeanFreq = 0.2f; // 4867C8
static float fChainMinFreq = 0.4f; // 4867CC
static float fChainMaxFreq = 1.1f; // 4867D0
float unk_4867D4 = 0.12f; // not used
float unk_4867D8 = 0.1f; // not used
static float fChainVolBase = 25.0f; // 4867DC
static float fWheelSpeedFreq = fWheelMinFreq - fWheelSlowFreq; // 4E71E0
static float fChainSpeedFreq = fChainMaxFreq - fChainMinFreq; // 4E71E4

void
cAudioManager::ProcessBicycle(cVehicleParams &params)
{
	static bool8 wasPedalling = FALSE; // 4867E0
	if ((float)DoubleAbs(params.m_fVelocityChange) < 0.01f)
		return;
	CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	float speed = MaxF(0.0f, MinF(1.0f, Abs(params.m_fVelocityChange / params.m_pTransmission->fMaxVelocity)));
	float wheels = ((CBike *)params.m_pVehicle)->m_nWheelsOnGround;
	float vol = speed * (wheels * 0.25f) * 20.0f + fWheelMinVol;
	float freq = fWheelMinFreq + speed * fWheelSpeedFreq + fWheelSpeedFreq * wheels * 0.125f;
	freq *= fWheelLeanFreq * Abs(Sin(((CBike *)params.m_pVehicle)->GetRideAnimData()->m_fLeanLRAngle)) + 1.0f;
	bool8 isPedalling;
	float pedalVol;
	if (((CBicycle *)params.m_pVehicle)->m_bFootDown) {
		pedalVol = GetPedalVolume(speed);
		isPedalling = TRUE;
	} else {
		pedalVol = 0.0f;
		isPedalling = FALSE;
	}
	float chainVol = GetChainVolume(pedalVol) * 20.0f + fChainVolBase + fChainMinVol;
	float chainFreq = fChainMinFreq + speed * fChainSpeedFreq;
	if (vol < 0.0f)
		vol = 0.0f;
	m_sQueueSample.m_nVolume = ComputeVolume(vol, 50.0f, m_sQueueSample.m_fDistance);
	m_sQueueSample.m_nPan = 63;
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nCounter = 38;
		m_sQueueSample.m_nSampleIndex = SFX_BICYCLE_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFrequency = freq * 18000.0f;
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_MaxDistance = 50.0f;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_nFramesToPlay = 6;
		m_sQueueSample.m_bReflections = FALSE;
		AudioManager.AddSampleToRequestedQueue();
	}
	if (chainVol < 0.0f)
		chainVol = 0.0f;
	m_sQueueSample.m_nVolume = ComputeVolume(chainVol, 50.0f, m_sQueueSample.m_fDistance);
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nCounter = 38;
		m_sQueueSample.m_nSampleIndex = SFX_BICYCLE_CHAIN_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFrequency = chainFreq * 22000.0f;
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_MaxDistance = 50.0f;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_nFramesToPlay = 6;
		m_sQueueSample.m_bReflections = FALSE;
		AudioManager.AddSampleToRequestedQueue();
	}
	if (!isPedalling && wasPedalling) {
		m_sQueueSample.m_nVolume = ComputeVolume(vol * 0.5f, 50.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 38;
			m_sQueueSample.m_nSampleIndex = SFX_BICYCLE_CRASH;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_nFrequency = 12000;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = 50.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 6;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
	}
	wasPedalling = isPedalling;
}

void
cAudioManager::ProcessPlayersBicycle(cVehicleParams &params)
{
	static bool8 wasPedalling = FALSE; // 4867E1
	static float prevPedalTime = 0.0f; // 4867E4
	static float volBoost = 0.0f; // 4867E8
	if ((float)DoubleAbs(params.m_fVelocityChange) < 0.01f)
		return;
	CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	CBicycle *bicycle = (CBicycle *)params.m_pVehicle;
	if (bicycle->m_fPedalSpeed > 5.0f && bicycle->m_fCrankAngle * prevPedalTime < 7.0f && volBoost == 0.0f)
		volBoost = 6.0f;
	volBoost = MaxF(volBoost - 0.7f, 0.0f);
	float speed = MaxF(0.0f, MinF(1.0f, Abs(params.m_fVelocityChange / params.m_pTransmission->fMaxVelocity)));
	float wheels = ((CBike *)params.m_pVehicle)->m_nWheelsOnGround;
	float vol = speed * (wheels / 4.0f) * 20.0f + fWheelMinVol;
	vol += volBoost * 2.0f;
	float freq = fWheelMinFreq + speed * fWheelSpeedFreq + fWheelSpeedFreq * wheels * 0.125f;
	freq *= fWheelLeanFreq * Abs(Sin(((CBike *)params.m_pVehicle)->GetRideAnimData()->m_fLeanLRAngle)) + 1.0f;
	bool8 isPedalling;
	float pedalVol;
	if (((CBicycle *)params.m_pVehicle)->m_bFootDown) {
		pedalVol = GetPedalVolume(speed);
		isPedalling = TRUE;
	} else {
		pedalVol = 0.0f;
		isPedalling = FALSE;
	}
	float chainVol = GetChainVolume(pedalVol) * 20.0f + fChainVolBase + fChainMinVol;
	float chainFreq = fChainMinFreq + speed * fChainSpeedFreq;
	if (vol < 0.0f)
		vol = 0.0f;
	m_sQueueSample.m_nVolume = ComputeVolume(vol, 50.0f, m_sQueueSample.m_fDistance);
	m_sQueueSample.m_nPan = 63;
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nCounter = 38;
		m_sQueueSample.m_nSampleIndex = SFX_BICYCLE_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFrequency = freq * 18000.0f;
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_MaxDistance = 50.0f;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_nFramesToPlay = 6;
		m_sQueueSample.m_bReflections = FALSE;
		AudioManager.AddSampleToRequestedQueue();
	}
	if (chainVol < 0.0f)
		chainVol = 0.0f;
	m_sQueueSample.m_nVolume = ComputeVolume(chainVol, 50.0f, m_sQueueSample.m_fDistance);
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nCounter = 38;
		m_sQueueSample.m_nSampleIndex = SFX_BICYCLE_CHAIN_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFrequency = chainFreq * 22000.0f;
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_MaxDistance = 50.0f;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_nFramesToPlay = 6;
		m_sQueueSample.m_bReflections = FALSE;
		AudioManager.AddSampleToRequestedQueue();
	}
	if (!isPedalling && wasPedalling) {
		m_sQueueSample.m_nVolume = ComputeVolume(vol * 0.5f, 50.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 38;
			m_sQueueSample.m_nSampleIndex = SFX_BICYCLE_CRASH;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_nFrequency = 12000;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = 50.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 6;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
	}
	prevPedalTime = ((CBicycle *)params.m_pVehicle)->m_fCrankAngle;
	wasPedalling = isPedalling;
}

// 4867F0
static tVolumePoint aPedalVolume[5] = { { 0.0f, 0.0f }, { 0.1f, 0.3f }, { 0.2f, 0.45f }, { 0.5f, 0.85f },
	{ 1.0001f, 1.0f } };

float
cAudioManager::GetPedalVolume(float speed)
{
	int16 i;
	for (i = 0; i < 5; i++)
		if (speed < aPedalVolume[i].speed)
			break;
	if (speed > 1.0f || i == 5)
		return aPedalVolume[4].volume;
	if (speed < 0.0f || i == 0)
		return aPedalVolume[0].volume;
	float f = (speed - aPedalVolume[i - 1].speed) / (aPedalVolume[i].speed - aPedalVolume[i - 1].speed);
	return aPedalVolume[i - 1].volume + f * (aPedalVolume[i].volume - aPedalVolume[i - 1].volume);
}

float
cAudioManager::GetChainVolume(float speed)
{
	if (speed >= 0.000007079f)
		return -0.2f;
	return -5.15f;
}

uint32
cAudioManager::GetCharacterTalkSfx(CPed *ped, uint16 sound)
{
	switch (ped->m_nVoice) {
	case 1: return NO_SAMPLE;
	case 2: return PedTalk.GetCharacter2TalkSfx(ped, sound);
	case 3: return PedTalk.GetCharacter3TalkSfx(ped, sound);
	case 4: return PedTalk.GetCharacter4TalkSfx(ped, sound);
	case 5: return PedTalk.GetCharacter5TalkSfx(ped, sound);
	case 6: return PedTalk.GetCharacter6TalkSfx(ped, sound);
	case 7: return PedTalk.GetCharacter7TalkSfx(ped, sound);
	case 8: return PedTalk.GetCharacter8TalkSfx(ped, sound);
	case 9: return PedTalk.GetCharacter9TalkSfx(ped, sound);
	case 10: return PedTalk.GetCharacter10TalkSfx(ped, sound);
	case 11: return PedTalk.GetCharacter11TalkSfx(ped, sound);
	case 12: return PedTalk.GetCharacter12TalkSfx(ped, sound);
	case 13: return PedTalk.GetCharacter13TalkSfx(ped, sound);
	case 14: return PedTalk.GetCharacter14TalkSfx(ped, sound);
	case 15: return PedTalk.GetCharacter15TalkSfx(ped, sound);
	case 16: return PedTalk.GetCharacter16TalkSfx(ped, sound);
	case 17: return PedTalk.GetCharacter17TalkSfx(ped, sound);
	case 18: return PedTalk.GetCharacter18TalkSfx(ped, sound);
	case 19: return PedTalk.GetCharacter19TalkSfx(ped, sound);
	case 20: return PedTalk.GetCharacter20TalkSfx(ped, sound);
	case 21: return PedTalk.GetCharacter21TalkSfx(ped, sound);
	case 22: return PedTalk.GetCharacter22TalkSfx(ped, sound);
	case 23: return PedTalk.GetCharacter23TalkSfx(ped, sound);
	case 24: return PedTalk.GetCharacter24TalkSfx(ped, sound);
	case 25: return PedTalk.GetCharacter25TalkSfx(ped, sound);
	case 26: return PedTalk.GetCharacter26TalkSfx(ped, sound);
	case 27: return PedTalk.GetCharacter27TalkSfx(ped, sound);
	case 28: return PedTalk.GetCharacter28TalkSfx(ped, sound);
	case 29: return PedTalk.GetCharacter29TalkSfx(ped, sound);
	} // no return value for other numbers in the original either
	PC_ONLY(return 0;)
}

void
cAudioManager::GetPhrase(uint32 &phrase, uint32 &prevPhrase, uint32 sample, uint32 maxOffset)
{
	if (maxOffset == 0)
		phrase = NO_SAMPLE;
	else {
		phrase = sample + m_anRandomTable[m_sQueueSample.m_nEntityIndex & 3] % maxOffset;
		if (phrase == prevPhrase && ++phrase >= sample + maxOffset)
			phrase = sample;
	}
	prevPhrase = phrase;
}

extern "C" float sinf(float x);
