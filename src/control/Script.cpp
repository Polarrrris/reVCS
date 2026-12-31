// The mission scripts: the interpreter, the lists of cleanup and checks, the helpers of the commands. The commands
// themselves are in Commands*.cpp, one method each; the table that leads to them is in ScriptTable.cpp
#include "formats.h"
#include "tinyxml.h"
#include "commands.h"
#include "script.h"
#include "world.h"
#include "pools.h"
#include "timer.h"
#include "zones.h"
#include "camera.h"
#include "timecycle.h"
#include "weather.h"
#include "streaming.h"
#include "hud.h"
#include "text.h"
#include "heap.h"
#include "coronas.h"
#include "dmaudio.h"
#include "specialfx.h"
#include "population.h"
#include "carctrl.h"
#include "roadblocks.h"
#include "colstore.h"
#include "filemgr.h"
#include "routenode.h"
#include "onscreentimer.h"
#include "messages.h"
#include "genericgamestorage.h"
#include "cranes.h"
#include "entityext.h"
#include "general.h"
#include "modelinfo.h"
#include "ped.h"
#include "autopilot.h"
#include "modelindices.h"
#include "clock.h"
#include "vehicle.h"
#include "animation.h"
#include "remote.h"
#include "audiomanager.h"
#include "object.h"
#include "playerinfo.h"
#include "projectileinfo.h"
#include "collective.h"
#include "debug.h"
#include "memorycard.h"
#include "render.h"

#define ANGLED_AREA_MARGIN 0.2f // name ours
#define DEFAULT_SCREEN_WIDTH 640.0f
#define DEFAULT_SCREEN_HEIGHT 448.0f

extern int16 nThreatReactionRangeMultiplier, nEnterCarRangeMultiplier;
extern float gParticleValue556; // 0x489EC4, name ours: script command 0x556, 0.1 or 1.0
extern CPad Pads[2];
extern const tScriptCommand ScriptCommands[]; // ScriptTable.cpp

int32 gUnk487414 = 0; // 0x487414, name ours
// initialised data (0x3CF0F0)
int32 gScriptsFile = -1;
uint8 *CTheScripts::ScriptSpace = nil;
uint16 *CTheScripts::SavedVarIndices = nil;
bool gPlayerWasted = false; // 0x487424, name ours
uint8 gbPrintRequests = false;
int32 CTheScripts::NextProcessId = 1;
// 0x3D9BF0
int32 CTheScripts::aIslands[2]; // 0x4CD330, name ours: set by command 3FE and cleared, nobody reads them any more
int32 CTheScripts::StoreVehicleIndex;
uint8 CTheScripts::StoreVehicleWasRandom;
uint8 CTheScripts::bPlayerHasMetDebbieHarry;
CRunningScript *CTheScripts::pActiveScripts;
CRunningScript *CTheScripts::pIdleScripts;
int32 CTheScripts::NumSavedVars;
uint32 CTheScripts::FSDestroyedFlag;
uint32 CTheScripts::OnAMissionFlag;
uint32 CTheScripts::LastMissionPassedTime;
int32 CTheScripts::LastRandomPedId;
int16 CTheScripts::FirstMissionVar;
int16 CTheScripts::NumMissionVars;
uint16 CTheScripts::NumberOfUsedObjects;
uint32 CTheScripts::MainScriptSize;
int32 CTheScripts::MissionScriptSize;
uint8 CTheScripts::bUsingAMultiScriptFile;
uint8 CTheScripts::bAlreadyRunningAMissionScript;
uint32 CTheScripts::LargestMissionScriptSize;
int16 CTheScripts::NumberOfMissionScripts;
int16 CTheScripts::NumberOfExclusiveMissionScripts;
uint8 CTheScripts::FailCurrentMission;
uint32 CTheScripts::CountdownToMakePlayerUnsafe;
uint8 CTheScripts::RiotIntensity;
uint8 CTheScripts::bPlayerIsInTheStadium;
uint8 CTheScripts::DbgFlag;
uint16 CTheScripts::NumberOfIntroTextLinesThisFrame;
uint8 CTheScripts::UseTextCommands;
uint16 CTheScripts::NumberOfIntroRectanglesThisFrame;
CRunningScript *CTheScripts::pCurrent;
int32 tScriptCorona::NextId; // 0x4CD408
//! GUESS: nobody reads it any more, only its three zeros are certain
CVector gUnk50C960 = CVector(0.0f, 0.0f, 0.0f);
// 0x50C970
CMissionCleanup CTheScripts::MissionCleanUp;
CStuckCarCheck CTheScripts::StuckCars;
script_sphere_struct CTheScripts::ScriptSphereArray[MAX_NUM_SCRIPT_SPHERES];
intro_text_line CTheScripts::IntroTextLines[MAX_NUM_INTRO_TEXT_LINES];
intro_script_rectangle CTheScripts::IntroRectangles[MAX_NUM_INTRO_RECTANGLES];
CSprite2d CTheScripts::ScriptSprites[MAX_NUM_SCRIPT_SRPITES];
cSList<tScriptCorona> CTheScripts::mCoronas;
int32 ScriptParams[32]; // 0x50DEF8
// 0x72A990
tUsedObject CTheScripts::UsedObjectArray[MAX_NUM_USED_OBJECTS];
CUpsideDownCarCheck CTheScripts::UpsideDownCars;
CRunningScript CTheScripts::ScriptsArray[MAX_NUM_SCRIPTS];
int32 CTheScripts::MultiScriptArray[MAX_NUM_MISSION_SCRIPTS];
tBuildingSwap CTheScripts::BuildingSwapArray[MAX_NUM_BUILDING_SWAPS];
CEntity *CTheScripts::InvisibilitySettingArray[MAX_NUM_INVISIBILITY_SETTINGS];
int32 CTheScripts::NumberOfWeaponsToReturn; // 0x740C08, behind CTheScripts::StoredWeapons, name ours

CMissionCleanup::CMissionCleanup() { Init(); }

void
CMissionCleanup::Init()
{
	m_nCount = 0;
	for (uint16 i = 0; i < MAX_CLEANUP; i++) {
		m_sEntities[i].type = CLEANUP_UNUSED;
		m_sEntities[i].id = 0;
	}
}

cleanup_entity_struct *
CMissionCleanup::FindFree(CRunningScript *script)
{
	cleanup_entity_struct *entity = m_sEntities;
	for (uint16 i = 0; i < MAX_CLEANUP; i++, entity++)
		if (entity->type == CLEANUP_UNUSED)
			return entity;
	return nil;
}

void
CMissionCleanup::CheckIfCollisionHasLoadedForMissionObjects(CRunningScript *script)
{
	cleanup_entity_struct *entity = m_sEntities;
	for (uint16 i = 0; i < MAX_CLEANUP; i++, entity++) {
		if (entity->type == CLEANUP_UNUSED)
			continue;
		switch (entity->type) {
		case CLEANUP_CAR: {
			CVehicle *vehicle = CPools::GetVehiclePool()->GetAt(entity->id);
			if (vehicle) {
				eLevelName level = gpTheZones->GetLevelFromPosition(&vehicle->GetPosition());
				if (CColStore::HasCollisionLoaded(level != LEVEL_GENERIC ? level : CGame::currLevel)) {
					if (vehicle->bIsStaticWaitingForCollision != 0) {
						vehicle->bIsStaticWaitingForCollision = false;
						if (!vehicle->GetIsStatic())
							vehicle->AddToMovingList();
					}
				} else if (vehicle->bIsStaticWaitingForCollision == 0 && vehicle->m_vehType != VEHICLE_TYPE_HELI &&
					vehicle->m_vehType != VEHICLE_TYPE_PLANE &&
					vehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_HELI &&
					vehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_BOAT &&
					vehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_PLANE) {
					if (!vehicle->GetIsStatic())
						vehicle->RemoveFromMovingList();
					vehicle->bIsStaticWaitingForCollision = true;
				}
			}
			break;
		}
		case CLEANUP_CHAR: {
			CPed *ped = CPools::GetPedPool()->GetAt(entity->id);
			if (ped) {
				eLevelName level = gpTheZones->GetLevelFromPosition(&ped->GetPosition());
				if (level == LEVEL_GENERIC)
					level = CGame::currLevel;
				if (ped->bIsStaticWaitingForCollision != 0) {
					if ((ped->m_attachedTo && !ped->m_attachedTo->GetIsStatic()) ||
						CColStore::HasCollisionLoaded(level)) {
						ped->bIsStaticWaitingForCollision = false;
						if (!ped->GetIsStatic())
							ped->AddToMovingList();
					}
				} else if ((!ped->m_attachedTo || ped->m_attachedTo->GetIsStatic()) &&
					!CColStore::HasCollisionLoaded(level)) {
					if (!ped->GetIsStatic())
						ped->RemoveFromMovingList();
					ped->bIsStaticWaitingForCollision = true;
				}
			}
			break;
		}
		case CLEANUP_OBJECT: {
			CObject *object = CPools::GetObjectPool()->GetAt(entity->id);
			if (object) {
				eLevelName level = gpTheZones->GetLevelFromPosition(&object->GetPosition());
				if (CColStore::HasCollisionLoaded(level != LEVEL_GENERIC ? level : CGame::currLevel)) {
					if (object->bIsStaticWaitingForCollision != 0) {
						object->bIsStaticWaitingForCollision = false;
						if (!object->GetIsStatic())
							object->AddToMovingList();
					}
				} else {
					if (!object->GetIsStatic())
						object->RemoveFromMovingList();
					object->bIsStaticWaitingForCollision = true;
				}
			}
			break;
		}
		}
	}
}

void
CMissionCleanup::AddEntityToList(int32 id, uint8 type, CRunningScript *script)
{
	cleanup_entity_struct *pNew = FindFree(script);
	if (!pNew)
		return;
	pNew->id = id;
	pNew->type = type;
	m_nCount++;
}

void
CMissionCleanup::RemoveEntityFromList(int32 id, uint8 type, CRunningScript *script, bool bKeepStatic)
{
	cleanup_entity_struct *entity = m_sEntities;
	for (uint16 i = 0; i < MAX_CLEANUP; i++, entity++) {
		if (entity->type == type && entity->id == id) {
			if (entity->type != CLEANUP_UNUSED) {
				switch (entity->type) {
				case CLEANUP_CAR: {
					CVehicle *vehicle = CPools::GetVehiclePool()->GetAt(entity->id);
					if (vehicle && vehicle->bIsStaticWaitingForCollision != 0) {
						vehicle->bIsStaticWaitingForCollision = false;
						if (!vehicle->GetIsStatic() && !bKeepStatic)
							vehicle->AddToMovingList();
					}
					break;
				}
				case CLEANUP_CHAR: {
					CPed *ped = CPools::GetPedPool()->GetAt(entity->id);
					if (ped && ped->bIsStaticWaitingForCollision != 0) {
						ped->bIsStaticWaitingForCollision = false;
						if (!ped->GetIsStatic() && !bKeepStatic)
							ped->AddToMovingList();
					}
					break;
				}
				case CLEANUP_OBJECT: {
					CObject *object = CPools::GetObjectPool()->GetAt(entity->id);
					if (object && object->bIsStaticWaitingForCollision != 0) {
						object->bIsStaticWaitingForCollision = false;
						if (!object->GetIsStatic() && !bKeepStatic)
							object->AddToMovingList();
					}
					break;
				}
				}
			}
			entity->id = 0;
			entity->type = CLEANUP_UNUSED;
			m_nCount--;
		}
	}
}

void
CMissionCleanup::Process(CRunningScript *script, bool bKeepExtraColour)
{
	uint16 i;
	CTheScripts::aIslands[0] = 0;
	CTheScripts::aIslands[1] = 0;
	nEnterCarRangeMultiplier = 1;
	CPopulation::m_AllRandomPedsThisType = -1;
	nThreatReactionRangeMultiplier = 1;
	CPopulation::PedDensityMultiplier = 1.0f;
	CCarCtrl::CarDensityMultiplier = 1.0f;
	FindPlayerPed()->m_Wanted.m_fCrimeSensitivity = 1.0f;
	CRoadBlocks::ClearScriptRoadBlocks();
	CRouteNode::Initialise();
	if (!FindPlayerInfo()->m_pRemoteVehicle)
		TheCamera.Restore();
	TheCamera.SetWideScreenOff();
	CHud::Instance()->SetFreezeDuration(0);
	CHud::Instance()->SetFreezeState(0);
	if (CGame::currArea == AREA_MAIN_MAP || bKeepExtraColour)
		pTimeCycle->StopExtraColour(false);
	for (i = 0; i < MISSION_AUDIO_SLOTS; i++)
		DMAudio.ClearMissionAudio(i);
	CWeather::ReleaseWeather();
	CStreaming::Enable();
	if (CHud::Instance()->GetItemToFlash() != ITEM_HEALTH && CHud::Instance()->GetItemToFlash() != ITEM_ARMOUR)
		CHud::Instance()->SetItemToFlash(-1);
	CHud::Instance()->SetHelpMessage(nil, false, false, true);
	CUserDisplay::OnscnTimer.m_bDisabled = false;
	gParticleValue556 = 1.0f;
	CWorld::Players[0].m_pPed->m_Wanted.m_bIgnoredByCops = false;
	CWorld::Players[0].m_pPed->m_Wanted.m_bIgnoredByEveryone = false;
	CWorld::Players[0].MakePlayerSafe(false);
	CWorld::Players[0].m_pPed->m_nFadeDrunkenness = 1;
	CWorld::Players[0].m_pPed->m_nDrunkCountdown = 0;
	CPad::GetPad(0)->SetDrunkInputDelay(0);
	CWorld::Players[0].m_bDriveByAllowed = true;
	CPad::GetPad(0)->m_fLeftStickMultiplier = 1.05f;
	CPad::GetPad(0)->m_fRightStickMultiplier = 0.5f;
	DMAudio.ShutUpPlayerTalking(0);
	CTheScripts::StoreVehicleIndex = -1;
	CTheScripts::StoreVehicleWasRandom = true;
	CVehicle::bDisableRemoteDetonation = false;
	CVehicle::bDisableRemoteDetonationOnContact = false;
	CTheScripts::RiotIntensity = 0; // 3d9bfd
	CTheScripts::UpsideDownCars.Init();
	CTheScripts::StuckCars.Init();
	CProjectileInfo::RemoveAllProjectiles();
	cleanup_entity_struct *entity = m_sEntities;
	for (i = 0; i < MAX_CLEANUP; i++, entity++) {
		if (entity->type == CLEANUP_UNUSED)
			continue;
		switch (entity->type) {
		case CLEANUP_CAR: {
			CVehicle *vehicle = CPools::GetVehiclePool()->GetAt(entity->id);
			if (vehicle)
				CTheScripts::CleanUpThisVehicle(vehicle);
			break;
		}
		case CLEANUP_CHAR: {
			CPed *ped = CPools::GetPedPool()->GetAt(entity->id);
			if (ped)
				CTheScripts::CleanUpThisPed(ped, false, script);
			break;
		}
		case CLEANUP_OBJECT: {
			CObject *object = CPools::GetObjectPool()->GetAt(entity->id);
			if (object)
				CTheScripts::CleanUpThisObject(object);
			break;
		}
		}
		RemoveEntityFromList(entity->id, entity->type, script, false);
	}
	for (int i = 1; i < CStreaming::GetNumInfos(); i++)
		if (CStreaming::IsMissionModel(i))
			CStreaming::SetMissionDoesntRequireModel(i);
}

void
CUpsideDownCarCheck::Init()
{
	for (uint16 i = 0; i < MAX_UPSIDEDOWN_CAR_CHECKS; i++) {
		m_sCars[i].m_nVehicleIndex = -1;
		m_sCars[i].m_nUpsideDownTimer = 0;
	}
}

bool
CUpsideDownCarCheck::IsCarUpsideDown(int32 id, CRunningScript *script)
{
	CVehicle *vehicle = CPools::GetVehiclePool()->GetAt(id);
	CVector up = vehicle->GetUp();
	if (up.z <= -0.97f && vehicle->GetMoveSpeed().Magnitude() < 0.01f && vehicle->GetTurnSpeed().Magnitude() < 0.02f)
		return true;
	return false;
}

void
CUpsideDownCarCheck::UpdateTimers(CRunningScript *script)
{
	uint32 timeStep = CTimer::GetTimeStepInMilliseconds();
	for (uint16 i = 0; i < MAX_UPSIDEDOWN_CAR_CHECKS; i++) {
		CVehicle *vehicle = CPools::GetVehiclePool()->GetAt(m_sCars[i].m_nVehicleIndex);
		if (vehicle) {
			if (IsCarUpsideDown(m_sCars[i].m_nVehicleIndex, script))
				m_sCars[i].m_nUpsideDownTimer += timeStep;
			else
				m_sCars[i].m_nUpsideDownTimer = 0;
		} else {
			m_sCars[i].m_nVehicleIndex = -1;
			m_sCars[i].m_nUpsideDownTimer = 0;
		}
	}
}

void
CUpsideDownCarCheck::AddCarToCheck(int32 id, CRunningScript *script)
{
	uint16 index;
	// the original has this loop without a body, probably a check of the debug build
	for (index = 0; index < MAX_UPSIDEDOWN_CAR_CHECKS;)
		index++;
	index = 0;
	while (index < MAX_UPSIDEDOWN_CAR_CHECKS && m_sCars[index].m_nVehicleIndex >= 0)
		index++;
	m_sCars[index].m_nVehicleIndex = id;
	m_sCars[index].m_nUpsideDownTimer = 0;
}

void
CUpsideDownCarCheck::RemoveCarFromCheck(int32 id)
{
	for (uint16 i = 0; i < MAX_UPSIDEDOWN_CAR_CHECKS; i++) {
		if (m_sCars[i].m_nVehicleIndex == id) {
			m_sCars[i].m_nVehicleIndex = -1;
			m_sCars[i].m_nUpsideDownTimer = 0;
		}
	}
}

bool
CUpsideDownCarCheck::HasCarBeenUpsideDownForAWhile(int32 id, CRunningScript *script)
{
	for (uint16 i = 0; i < MAX_UPSIDEDOWN_CAR_CHECKS; i++)
		if (m_sCars[i].m_nVehicleIndex == id) {
			if (m_sCars[i].m_nUpsideDownTimer > 1000)
				return true;
			return false;
		}
	return false;
}

void
CStuckCarCheck::Init()
{
	for (uint16 i = 0; i < MAX_STUCK_CAR_CHECKS; i++) {
		float farAway = -5000.0f;
		m_sCars[i].m_nVehicleIndex = -1;
		m_sCars[i].m_vecPos = CVector(farAway, farAway, farAway);
		m_sCars[i].m_nLastCheck = -1;
		m_sCars[i].m_fRadius = 0.0f;
		m_sCars[i].m_nStuckTime = 0;
		m_sCars[i].m_bStuck = false;
	}
}

void
CStuckCarCheck::Process()
{
	uint32 timer = CTimer::GetTimeInMilliseconds();
	for (uint32 i = 0; i < MAX_STUCK_CAR_CHECKS; i++) {
		if (m_sCars[i].m_nVehicleIndex >= 0 && timer > m_sCars[i].m_nLastCheck + m_sCars[i].m_nStuckTime) {
			CVehicle *vehicle = CPools::GetVehiclePool()->GetAt(m_sCars[i].m_nVehicleIndex);
			CVector diff;
			if (vehicle) {
				const CVector &pos = vehicle->GetPosition();
				diff = pos - m_sCars[i].m_vecPos;
				if (diff.Magnitude() < m_sCars[i].m_fRadius)
					m_sCars[i].m_bStuck = true;
				else
					m_sCars[i].m_bStuck = false;
				m_sCars[i].m_vecPos = pos;
				m_sCars[i].m_nLastCheck = timer;
			} else
				m_sCars[i].Reset();
		}
	}
}

void
CStuckCarCheck::AddCarToCheck(int32 id, float radius, uint32 time, CRunningScript *script)
{
	CVehicle *vehicle = CPools::GetVehiclePool()->GetAt(id);
	if (!vehicle)
		return;
	uint16 index = 0;
	while (index < MAX_STUCK_CAR_CHECKS)
		index++;
	index = 0;
	while (index < MAX_STUCK_CAR_CHECKS && m_sCars[index].m_nVehicleIndex >= 0)
		index++;
	m_sCars[index].m_nVehicleIndex = id;
	m_sCars[index].m_vecPos = vehicle->GetPosition();
	m_sCars[index].m_nLastCheck = CTimer::GetTimeInMilliseconds();
	m_sCars[index].m_fRadius = radius;
	m_sCars[index].m_nStuckTime = time;
	m_sCars[index].m_bStuck = false;
}

void
CStuckCarCheck::RemoveCarFromCheck(int32 id)
{
	for (uint16 i = 0; i < MAX_STUCK_CAR_CHECKS; i++)
		if (m_sCars[i].m_nVehicleIndex == id)
			m_sCars[i].Reset();
}

bool
CStuckCarCheck::HasCarBeenStuckForAWhile(int32 id, CRunningScript *script)
{
	for (uint16 i = 0; i < MAX_STUCK_CAR_CHECKS; i++)
		if (m_sCars[i].m_nVehicleIndex == id) {
			if (m_sCars[i].m_bStuck)
				return true;
			return false;
		}
	return false;
}

int32
CRunningScript::CollectParameters(uint32 *pIp, int count, int32 *params)
{
	while (count--) {
		uint32 ip = *pIp;
		int32 type = CTheScripts::Read1UByteFromScript(pIp);
		switch (type) {
		case ARGUMENT_END: return count;
		case ARGUMENT_INT_ZERO: *params = 0; break;
		case ARGUMENT_FLOAT_ZERO: *(float *)params = 0.0f; break;
		case ARGUMENT_INT8: *params = CTheScripts::Read1ByteFromScript(pIp); break;
		case ARGUMENT_INT16: *params = CTheScripts::Read2BytesFromScript(pIp); break;
		case ARGUMENT_FLOAT_1BYTE: *params = CTheScripts::Read1UByteFromScript(pIp) << 24; break;
		case ARGUMENT_FLOAT_2BYTES: *params = CTheScripts::Read2UBytesFromScript(pIp) << 16; break;
		case ARGUMENT_FLOAT_3BYTES: {
			int32 low = CTheScripts::Read1UByteFromScript(pIp) << 8;
			*params = low | CTheScripts::Read2UBytesFromScript(pIp) << 16;
			break;
		}
		case ARGUMENT_INT32:
		case ARGUMENT_FLOAT: *params = CTheScripts::Read4BytesFromScript(pIp); break;
		case ARGUMENT_STRING: // the place of the text in the script
			*params = *pIp;
			*pIp += strlen((char *)&CTheScripts::ScriptSpace[*pIp]) + 1;
			break;
		default:
			*pIp = ip;
			*params = *GetPointerToScriptVariable(pIp, 0);
			break;
		}
		params++;
	}
	return 0;
}

int32
CRunningScript::CollectNextParameterWithoutIncreasingPC(uint32 ip)
{
	uint32 start = ip;
	int32 type = CTheScripts::Read1UByteFromScript(&ip);
	switch (type) {
	case ARGUMENT_INT_ZERO: return 0;
	case ARGUMENT_FLOAT_ZERO: {
		float zero = 0.0f;
		return *(int32 *)&zero;
	}
	case ARGUMENT_INT8: return CTheScripts::Read1ByteFromScript(&ip);
	case ARGUMENT_INT16: return CTheScripts::Read2BytesFromScript(&ip);
	case ARGUMENT_FLOAT_1BYTE: return CTheScripts::Read1UByteFromScript(&ip) << 24;
	case ARGUMENT_FLOAT_2BYTES: return CTheScripts::Read2UBytesFromScript(&ip) << 16;
	case ARGUMENT_FLOAT_3BYTES: {
		int32 low = CTheScripts::Read1UByteFromScript(&ip) << 8;
		return low | CTheScripts::Read2UBytesFromScript(&ip) << 16;
	}
	case ARGUMENT_INT32:
	case ARGUMENT_FLOAT: return CTheScripts::Read4BytesFromScript(&ip);
	}
	ip = start;
	return *GetPointerToScriptVariable(&ip, 0);
}

void
CRunningScript::StoreParameters(uint32 *pIp, int16 number)
{
	for (int i = 0; i < number; i++)
		*GetPointerToScriptVariable(pIp, 0) = ScriptParams[i];
}

// pointer to the variable whose description stands at *pIp
static inline int32
GetLocalsStart(CRunningScript *script, int32 type)
{
	return script->m_nLocalsPointer - type;
}

int32
CRunningScript::GetScriptOffset(void *p)
{
// only names of zones and scripts come here. They may lie further away than 32 bits can say: a copy beside the heap of
// the game, one for each name
#ifdef LCS_64
	static char names[1025][12]; // the last one stays empty
	for (int32 i = *(const char *)p ? 0 : 1024; i < 1025; i++) {
		if (names[i][0] == '\0')
			strncpy(names[i], (const char *)p, 11);
		if (strncmp(names[i], (const char *)p, 11) == 0)
			return (uint8 *)names[i] - CTheScripts::ScriptSpace;
	}
	return 0;
#else
	return (uint8 *)p - CTheScripts::ScriptSpace;
#endif
}

int32 *
GetPointerToScriptVariable(CRunningScript *script, uint32 *pIp)
{
	// what a wrong index of an array leads to, new in VCS; name ours
	static int32 gInvalidScriptVariable; // 0x50C140
	int32 size, element;
	int32 type = CTheScripts::Read1UByteFromScript(pIp);
	if (type < ARGUMENT_GLOBAL) {
		int32 index;
		if (type < ARGUMENT_LOCAL_ARRAY) {
			if (type < ARGUMENT_LOCAL)
				index = type + (LOCAL_TIMERS_START - ARGUMENT_TIMER);
			else
				index = type + GetLocalsStart(script, ARGUMENT_LOCAL);
		} else {
			element = CTheScripts::Read1UByteFromScript(pIp) + script->m_nLocalsPointer;
			size = CTheScripts::Read1UByteFromScript(pIp);
			element = script->m_anLocalVariables[element];
			if (element < 0 || element >= size)
				return &gInvalidScriptVariable;
			index = type + GetLocalsStart(script, ARGUMENT_LOCAL_ARRAY) + element;
		}
		return &script->m_anLocalVariables[index];
	}
	int32 index = CTheScripts::Read1UByteFromScript(pIp);
	if (type < ARGUMENT_GLOBAL_ARRAY)
		index += (type - ARGUMENT_GLOBAL) << 8;
	else {
		element = CTheScripts::Read1UByteFromScript(pIp) + script->m_nLocalsPointer;
		size = CTheScripts::Read1UByteFromScript(pIp);
		element = script->m_anLocalVariables[element];
		if (element < 0 || element >= size)
			return &gInvalidScriptVariable;
		index += ((type - ARGUMENT_GLOBAL_ARRAY) << 8) + element;
	}
	return (int32 *)&CTheScripts::ScriptSpace[index * 4];
}

int32 *
CRunningScript::GetPointerToScriptVariable(uint32 *pIp, uint8 type)
{
	return ::GetPointerToScriptVariable(this, pIp);
}

int32
CTheScripts::GetSaveVarIndex(int32 var)
{
	for (int32 i = 0; i < NumSavedVars; i++)
		if (SavedVarIndices[i] == var)
			return i;
	return -1;
}

void
CRunningScript::Init()
{
	sprintf(m_abScriptName, "id%02i", m_nId);
	prev = nil;
	next = nil;
	m_nIp = 0;
	for (uint16 i = 0; i < MAX_STACK_DEPTH; i++)
		m_anStack[i] = 0;
	m_nStackPointer = 0;
	m_nWakeTime = 0;
	m_bIsActive = false;
	m_bCondResult = false;
	m_bIsMissionScript = false;
	m_bSkipWakeTime = false;
	for (uint16 i = 0; i < LOCAL_TIMERS_START + NUM_TIMERS; i++)
		m_anLocalVariables[i] = 0;
	m_nLocalsPointer = 0;
	m_nAndOrState = ANDOR_NONE;
	m_bNotFlag = false;
	m_bDeatharrestEnabled = true;
	m_bDeatharrestExecuted = false;
	m_bMissionFlag = false;
}

void
CTheScripts::Shutdown()
{
	if (gScriptsFile != -1) {
		CFileMgr::CloseFile(gScriptsFile);
		gScriptsFile = -1;
	}
	uint8 *space = ScriptSpace;
	if (space) {
		cMainMemoryManager::Instance()->Free(space);
		FSDestroyedFlag = 0;
		OnAMissionFlag = 0;
		ScriptSpace = nil;
	}
}

// name ours; the name of the block is not used in the release
inline void *
AllocateNamed(uint32 size, const char *name)
{
	return cMainMemoryManager::Instance()->Allocate(size);
}

int32
CTheScripts::Init(bool loading)
{
	int i, j;
	int32 result = 0;
	pActiveScripts = pIdleScripts = nil;
	for (i = 0; i < MAX_NUM_SCRIPTS; i++) {
		ScriptsArray[i].Init();
		ScriptsArray[i].AddScriptToList(&pIdleScripts);
	}
	MissionCleanUp.Init();
	UpsideDownCars.Init();
	StuckCars.Init();
	MusicManager.ClearAmbientZones();
	StoreVehicleIndex = -1;
	StoreVehicleWasRandom = true;
	OnAMissionFlag = 0;
	LastMissionPassedTime = -1;
	FSDestroyedFlag = 0;
	LastRandomPedId = -1;
	for (i = 0; i < MAX_NUM_USED_OBJECTS; i++) {
		for (j = 0; j < USED_OBJECT_NAME_LENGTH; j++)
			UsedObjectArray[i].name[j] = 0;
		UsedObjectArray[i].index = 0;
	}
	NumberOfUsedObjects = 0;
	//! GUESS: an empty macro (debug output of another build?): the original has a barrier for the scheduler here
	do {
	} while (0);
	if (ScriptSpace)
		Shutdown();
	CFileMgr::SetDir("RUNDATA");
	uint32 file = CFileMgr::OpenFile("main.scm", "rb");
	CFileMgr::Read(file, (char *)&MainScriptSize, sizeof(MainScriptSize));
	MissionScriptSize = 0;
	CFileMgr::Read(file, (char *)&MissionScriptSize, sizeof(MissionScriptSize));
	cSmallHeap::msInstance.InitialiseOnce();
	ScriptSpace = (uint8 *)AllocateNamed(MainScriptSize + MissionScriptSize, "ScriptSpace");
	memset(ScriptSpace, 0, MainScriptSize + MissionScriptSize);
	CFileMgr::Read(file, (char *)ScriptSpace, MainScriptSize);
	gScriptsFile = file;
	CFileMgr::SetDir("");
	ReadObjectNamesFromScript(nil);
	UpdateObjectIndices(nil);
	bUsingAMultiScriptFile = true;
	bAlreadyRunningAMissionScript = false;
	for (i = 0; i < MAX_NUM_MISSION_SCRIPTS; i++)
		MultiScriptArray[i] = 0;
	LargestMissionScriptSize = 0;
	NumberOfMissionScripts = 0;
	NumberOfExclusiveMissionScripts = 0;
	ReadMultiScriptFileOffsetsFromScript();
	FailCurrentMission = 0;
	CountdownToMakePlayerUnsafe = 0;
	bPlayerHasMetDebbieHarry = false; // 3d9c3c
	RiotIntensity = 0;
	bPlayerIsInTheStadium = false;
	DbgFlag = false;
	for (i = 0; i < MAX_NUM_SCRIPT_SPHERES; i++) {
		ScriptSphereArray[i].m_bInUse = false;
		ScriptSphereArray[i].m_Index = 1;
		ScriptSphereArray[i].m_Id = 0;
		ScriptSphereArray[i].m_vecCenter = CVector(0.0f, 0.0f, 0.0f);
		ScriptSphereArray[i].m_fRadius = 0.0f;
		ScriptSphereArray[i].m_nType = 9;
	}
	for (i = 0; i < MAX_NUM_INTRO_TEXT_LINES; i++) {
		IntroTextLines[i].m_fScaleX = 0.48f;
		IntroTextLines[i].m_fScaleY = 1.12f;
		IntroTextLines[i].m_sColor = CRGBA(225, 225, 225, 255);
		IntroTextLines[i].m_bJustify = false;
		IntroTextLines[i].m_bRightJustify = false;
		IntroTextLines[i].m_bCentered = false;
		IntroTextLines[i].m_bBackground = false;
		IntroTextLines[i].m_bBackgroundOnly = false;
		IntroTextLines[i].m_fWrapX = 478.0f;
		IntroTextLines[i].m_fCenterSize = 640.0f;
		IntroTextLines[i].m_sBackgroundColor = CRGBA(128, 128, 128, 128);
		IntroTextLines[i].m_bTextProportional = true;
		IntroTextLines[i].m_bTextBeforeFade = false;
		IntroTextLines[i].m_nFont = FONT_STANDARD;
		IntroTextLines[i].m_fAtX = 0.0f;
		IntroTextLines[i].m_fAtY = 0.0f;
		for (j = 0; j < SCRIPT_TEXT_MAX_LENGTH; j++)
			IntroTextLines[i].m_Text[j] = 0;
	}
	NumberOfIntroTextLinesThisFrame = 0;
	UseTextCommands = 0;
	for (i = 0; i < MAX_NUM_INTRO_RECTANGLES; i++) {
		IntroRectangles[i].m_bIsUsed = false;
		IntroRectangles[i].m_bBeforeFade = false;
		IntroRectangles[i].m_nTextureId = -1;
		IntroRectangles[i].m_sRect.left = 0.0f;
		IntroRectangles[i].m_sRect.bottom = 0.0f;
		IntroRectangles[i].m_sRect.right = 0.0f;
		IntroRectangles[i].m_sRect.top = 0.0f;
		IntroRectangles[i].m_sColor = CRGBA(255, 255, 255, 255);
	}
	NumberOfIntroRectanglesThisFrame = 0;
	for (i = 0; i < MAX_NUM_BUILDING_SWAPS; i++) {
		BuildingSwapArray[i].m_pBuilding = nil;
		BuildingSwapArray[i].m_nNewModel = -1;
		BuildingSwapArray[i].m_nOldModel = -1;
	}
	for (i = 0; i < MAX_NUM_INVISIBILITY_SETTINGS; i++)
		InvisibilitySettingArray[i] = nil;
	if (loading) {
		result = GenericLoad();
	}
	CTheScripts::aIslands[0] = 0;
	CTheScripts::aIslands[1] = 0;
	return result;
}

void
CRunningScript::RemoveScriptFromList(CRunningScript **list)
{
	if (prev)
		prev->next = next;
	else
		*list = next;
	if (next)
		next->prev = prev;
}

void
CRunningScript::AddScriptToList(CRunningScript **list)
{
	next = *list;
	prev = nil;
	if (*list)
		(*list)->prev = this;
	*list = this;
}

CRunningScript *
CTheScripts::StartNewScript(int32 ip)
{
	CRunningScript *pNew = pIdleScripts;
	pNew->RemoveScriptFromList(&pIdleScripts);
	pNew->m_nId = NextProcessId++;
	pNew->Init();
	pNew->SetIP(ip);
	pNew->AddScriptToList(&pActiveScripts);
	pNew->m_bIsActive = true;
	return pNew;
}

void
CTheScripts::Process()
{
	uint16 i, j;
	if (!ScriptSpace)
		return;
	uint32 timeStep = CTimer::GetTimeStepInMilliseconds();
	UpsideDownCars.UpdateTimers(nil);
	StuckCars.Process();
	MissionCleanUp.CheckIfCollisionHasLoadedForMissionObjects(nil);
	DrawScriptSpheres();
	if (FailCurrentMission)
		--FailCurrentMission;
	for (i = 0; i < MAX_NUM_INTRO_TEXT_LINES; i++) {
		IntroTextLines[i].m_fScaleX = 0.48f;
		IntroTextLines[i].m_fScaleY = 1.12f;
		IntroTextLines[i].m_sColor = CRGBA(225, 225, 225, 255);
		IntroTextLines[i].m_bJustify = false;
		IntroTextLines[i].m_bRightJustify = false;
		IntroTextLines[i].m_bCentered = false;
		IntroTextLines[i].m_bBackground = false;
		IntroTextLines[i].m_bBackgroundOnly = false;
		IntroTextLines[i].m_fWrapX = 478.0f;
		IntroTextLines[i].m_fCenterSize = 640.0f;
		IntroTextLines[i].m_sBackgroundColor = CRGBA(128, 128, 128, 128);
		IntroTextLines[i].m_bTextProportional = true;
		IntroTextLines[i].m_bTextBeforeFade = false;
		IntroTextLines[i].m_nFont = FONT_STANDARD;
		IntroTextLines[i].m_fAtX = 0.0f;
		IntroTextLines[i].m_fAtY = 0.0f;
		for (j = 0; j < SCRIPT_TEXT_MAX_LENGTH; j++)
			IntroTextLines[i].m_Text[j] = 0;
	}
	NumberOfIntroTextLinesThisFrame = 0;
	for (i = 0; i < MAX_NUM_INTRO_RECTANGLES; i++) {
		IntroRectangles[i].m_bIsUsed = false;
		IntroRectangles[i].m_bBeforeFade = false;
	}
	NumberOfIntroRectanglesThisFrame = 0;
	gbPrintRequests = true;
	CRunningScript *script = pActiveScripts;
	while (script != nil) {
		CRunningScript *next = script->GetNext();
		script->UpdateTimers(timeStep);
		script->Process();
		script = next;
		if (script && !script->m_bIsActive)
			script = nil;
	}
	gbPrintRequests = false;
	for (cSList<tScriptCorona>::iterator it = mCoronas.begin(); it != mCoronas.end(); ++it) {
		tScriptCorona *corona = *it;
		CCoronas::RegisterCorona((uint32)corona, corona->r, corona->g, corona->b, 255,
			CVector(corona->x, corona->y, corona->z), -corona->size, 450.0f, corona->type, corona->flare, 1, 0, 0, 0.0f,
			false, 1.5f);
	}
	DbgFlag = false;
}

void
CTheScripts::StartTestScript()
{
	StartNewScript(0);
}

bool
CTheScripts::IsPlayerOnAMission()
{
	if (OnAMissionFlag && *(int32 *)&ScriptSpace[OnAMissionFlag] == 1)
		return true;
	return false;
}

CTheScripts::sStoredWeapons CTheScripts::StoredWeapons;

void
CTheScripts::StoreWeaponsAfterDeath()
{
	CPlayerPed *pPlayer = FindPlayerPed();
	CTheScripts::StoredWeapons.nCount = 0;
	for (int32 i = 0; i < 10; i++) {
		CWeapon *pWeapon = &pPlayer->m_weapons[i];
		if (pWeapon->m_eWeaponType != WEAPONTYPE_UNARMED && pWeapon->m_nAmmoTotal > 0) {
			CTheScripts::StoredWeapons.aTypes[CTheScripts::StoredWeapons.nCount] = pWeapon->m_eWeaponType;
			CTheScripts::StoredWeapons.aAmmo[CTheScripts::StoredWeapons.nCount] = pWeapon->m_nAmmoTotal;
			CTheScripts::StoredWeapons.nCount++;
		}
	}
}

void
CTheScripts::RestoreWeaponsAfterDeath()
{
	CPlayerPed *pPlayer = FindPlayerPed();
	for (int32 i = 0; i < CTheScripts::StoredWeapons.nCount; i++) {
		int32 mi = CWeaponInfo::GetWeaponInfo((eWeaponType)CTheScripts::StoredWeapons.aTypes[i])->m_nModelId;
		int32 flags = CStreaming::GetModelFlags(mi);
		CStreaming::RequestModel(mi, STREAMFLAGS_DONT_REMOVE);
		CStreaming::LoadAllRequestedModels(false);
		if (CWeaponInfo::GetWeaponInfo((eWeaponType)CTheScripts::StoredWeapons.aTypes[i])->m_nModel2Id != -1) {
			CStreaming::RequestModel(
				CWeaponInfo::GetWeaponInfo((eWeaponType)CTheScripts::StoredWeapons.aTypes[i])->m_nModel2Id, 0);
			CStreaming::LoadAllRequestedModels(false);
		}
		if (!(flags & STREAMFLAGS_DONT_REMOVE))
			CStreaming::SetModelIsDeletable(mi);
		pPlayer->GiveWeapon(
			(eWeaponType)CTheScripts::StoredWeapons.aTypes[i], CTheScripts::StoredWeapons.aAmmo[i], true);
	}
	CTheScripts::StoredWeapons.nCount = 0;
}

void
CRunningScript::Process()
{
	CTheScripts::pCurrent = this;
	if (m_bIsMissionScript)
		DoDeatharrestCheck();
	if (m_bMissionFlag && CTheScripts::FailCurrentMission == 1 && m_nStackPointer == 1)
		m_nIp = m_anStack[--m_nStackPointer];
	if (CTimer::GetTimeInMilliseconds() >= m_nWakeTime) {
		while (!ProcessOneCommand())
			;
		return;
	}
	if (m_bSkipWakeTime && Pads[0].GetCrossJustDown_()) {
		m_nWakeTime = 0;
		for (int16 i = 0; i < NUMBIGMESSAGES; i++)
			if (CMessages::BIGMessages[i].m_Stack[0].m_pText)
				CMessages::BIGMessages[i].m_Stack[0].m_nStartTime = 0;
		if (CMessages::BriefMessages[0].m_pText)
			CMessages::BriefMessages[0].m_nStartTime = 0;
	}
}

PC_ONLY(bool SkipNilHandle(CRunningScript *script, int32 command);)
int32
CRunningScript::ProcessOneCommand()
{
	int32 command = CTheScripts::Read2BytesFromScript(&m_nIp);
	if (command & 0x8000)
		m_bNotFlag = true;
	else
		m_bNotFlag = false;
	command &= 0x7FFF;
	// a handle that names nothing: the original uses the nil pointer (src/skel/NilHandles.cpp)
	PC_ONLY(if (SkipNilHandle(this, command)) return 0;)
	tScriptCommand handler = ScriptCommands[command];
	int8 result = -1;
	if (handler)
		result = (this->*handler)(command);
	return result;
}

void
CRunningScript::ReturnFromGosubOrFunction()
{
	m_nIp = m_anStack[--m_nStackPointer];
	if (!(m_nIp & 0x800000)) // a function call: the upper bits describe it
		return;
	if (m_nIp & 0x400000)
		m_bCondResult = !m_bCondResult;
	uint32 ip = m_nIp;
	uint32 codeSize = ip >> 24; // of what follows the call in the script
	m_nIp = ip & 0x3FFFFF;
	int32 firstReturnValue = CTheScripts::Read1UByteFromScript(&m_nIp);
	int32 numReturnValues = CTheScripts::Read1UByteFromScript(&m_nIp);
	int32 numLocals = CTheScripts::Read1UByteFromScript(&m_nIp);
	int32 *values = &m_anLocalVariables[m_nLocalsPointer + firstReturnValue];
	for (int i = 0; i < numReturnValues; i++)
		ScriptParams[i] = values[i];
	m_nIp += codeSize;
	m_nLocalsPointer -= numLocals;
	StoreParameters(&m_nIp, numReturnValues);
}

int32
CTheScripts::GetNewUniqueScriptSphereIndex(int32 index)
{
	if (ScriptSphereArray[index].m_Index < 0xFFFE)
		ScriptSphereArray[index].m_Index++;
	else
		ScriptSphereArray[index].m_Index = 1;
	return index | ScriptSphereArray[index].m_Index << 16;
}

int32
CTheScripts::GetActualScriptSphereIndex(int32 index, CRunningScript *script)
{
	//! MAYBE: taken before the test for -1, needed for the match
	uint16 i = index;
	if (index != -1) {
		if ((uint32)index >> 16 == ScriptSphereArray[i].m_Index)
			return i;
		return -1;
	}
	return -1;
}

// 0x4AE4C0, names ours
static const struct tSphereColour {
	uint8 r, g, b, a;
} gSphereColour6 = { 237, 130, 180, 255 }, gSphereColour7 = { 30, 255, 255, 255 },
  gSphereColour = { 255, 255, 128, 255 };

void
CTheScripts::DrawScriptSpheres()
{
	for (uint32 i = 0; i < MAX_NUM_SCRIPT_SPHERES; i++) {
		if (!ScriptSphereArray[i].m_bInUse)
			continue;
		if (ScriptSphereArray[i].m_nType == 6)
			C3dMarkers::PlaceMarkerSet(ScriptSphereArray[i].m_Id, ScriptSphereArray[i].m_nType,
				ScriptSphereArray[i].m_vecCenter, ScriptSphereArray[i].m_fRadius, gSphereColour6.r, gSphereColour6.g,
				gSphereColour6.b, 228, 2048, 0.1f, 0);
		else if (ScriptSphereArray[i].m_nType == 7)
			C3dMarkers::PlaceMarker(ScriptSphereArray[i].m_Id, ScriptSphereArray[i].m_nType,
				ScriptSphereArray[i].m_vecCenter, ScriptSphereArray[i].m_fRadius, gSphereColour7.r, gSphereColour7.g,
				gSphereColour7.b, 228, 1024, 0.1f, 0, nil, 0.0f, false, false);
		else
			C3dMarkers::PlaceMarker(ScriptSphereArray[i].m_Id, ScriptSphereArray[i].m_nType,
				ScriptSphereArray[i].m_vecCenter, ScriptSphereArray[i].m_fRadius, gSphereColour.r, gSphereColour.g,
				gSphereColour.b, 228, 2048, 0.1f, 0, nil, 0.0f, false, false);
	}
}

int32
CTheScripts::AddScriptSphere(uint32 id, CVector pos, float radius, uint8 type, CRunningScript *script)
{
	uint32 i = 0;
	while (ScriptSphereArray[i].m_bInUse && i < MAX_NUM_SCRIPT_SPHERES)
		i++;
	// as in Vice City there is no test for a full array
	ScriptSphereArray[i].m_bInUse = true;
	ScriptSphereArray[i].m_Id = id + i; // new in LCS: + i
	ScriptSphereArray[i].m_vecCenter = pos;
	ScriptSphereArray[i].m_fRadius = radius;
	ScriptSphereArray[i].m_nType = type;
	return GetNewUniqueScriptSphereIndex(i);
}

void
CTheScripts::RemoveScriptSphere(int32 index, CRunningScript *script)
{
	index = GetActualScriptSphereIndex(index, script);
	if (index == -1)
		return;
	ScriptSphereArray[index].m_bInUse = false;
	ScriptSphereArray[index].m_Id = 0;
}

void
CTheScripts::SwapNearestBuildingModel(
	float x, float y, float z, float radius, int32 mi1, int32 mi2, CRunningScript *script)
{
	CEntity *apEntities[16];
	CVector entityPos;
	CVector dir;
	int16 total;
	z = GetGroundZ(x, y, z);
	float min_dist = 2.0f * radius;
	CEntity *pClosestEntity = nil;
	if (mi1 < 0)
		mi1 = UsedObjectArray[-mi1].index;
	if (mi2 < 0)
		mi2 = UsedObjectArray[-mi2].index;
	CWorld::FindObjectsOfTypeInRange(
		mi1, CVector(x, y, z), radius, true, &total, 16, apEntities, true, false, false, false, false);
	if (total == 0)
		CWorld::FindObjectsOfTypeInRangeSectorList(
			mi1, CWorld::GetBigBuildingList(LEVEL_GENERIC), CVector(x, y, z), radius, true, &total, 16, apEntities);
	if (total == 0)
		CWorld::FindObjectsOfTypeInRangeSectorList(mi1,
			CWorld::GetBigBuildingList((int16)gpTheZones->GetLevelFromPosition(&CVector(x, y, z))), CVector(x, y, z),
			radius, true, &total, 16, apEntities);
	for (uint16 i = 0; i < total; i++) {
		entityPos = apEntities[i]->GetPosition();
		dir = entityPos - CVector(x, y, z);
		float dist = dir.Magnitude();
		if (dist < min_dist) {
			min_dist = dist;
			pClosestEntity = apEntities[i];
		}
	}
	if (pClosestEntity) {
		((CBuilding *)pClosestEntity)->ReplaceWithNewModel(mi2);
		AddToBuildingSwapArray((CBuilding *)pClosestEntity, mi1, mi2, script);
	}
}

void
CTheScripts::AddToBuildingSwapArray(CBuilding *building, int32 old_model, int32 new_model, CRunningScript *script)
{
	uint16 i = 0;
	bool found = false;
	while (i < MAX_NUM_BUILDING_SWAPS && !found) {
		if (BuildingSwapArray[i].m_pBuilding == building)
			found = true;
		else
			i++;
	}
	if (found) {
		if (new_model == BuildingSwapArray[i].m_nOldModel) {
			BuildingSwapArray[i].m_pBuilding = nil;
			BuildingSwapArray[i].m_nOldModel = BuildingSwapArray[i].m_nNewModel = -1;
		} else
			BuildingSwapArray[i].m_nNewModel = new_model;
	} else {
		i = 0;
		while (i < MAX_NUM_BUILDING_SWAPS && !found) {
			if (BuildingSwapArray[i].m_pBuilding == nil)
				found = true;
			else
				i++;
		}
		if (found) {
			BuildingSwapArray[i].m_pBuilding = building;
			BuildingSwapArray[i].m_nNewModel = new_model;
			BuildingSwapArray[i].m_nOldModel = old_model;
		}
	}
}

void
CTheScripts::AddToInvisibilitySwapArray(CEntity *entity, bool remove, CRunningScript *script)
{
	uint16 i = 0;
	bool found = false;
	while (i < MAX_NUM_INVISIBILITY_SETTINGS && !found) {
		if (InvisibilitySettingArray[i] == entity)
			found = true;
		else
			i++;
	}
	if (found) {
		if (remove)
			InvisibilitySettingArray[i] = nil;
	} else if (!remove) {
		i = 0;
		while (i < MAX_NUM_INVISIBILITY_SETTINGS && !found) {
			if (InvisibilitySettingArray[i] == nil)
				found = true;
			else
				i++;
		}
		if (found)
			InvisibilitySettingArray[i] = entity;
	}
}

void
CTheScripts::UndoBuildingSwaps(bool) // parameter not used; the caller passes 0
{
	for (uint16 i = 0; i < MAX_NUM_BUILDING_SWAPS; i++) {
		if (BuildingSwapArray[i].m_pBuilding) {
			BuildingSwapArray[i].m_pBuilding->ReplaceWithNewModel(BuildingSwapArray[i].m_nOldModel);
			BuildingSwapArray[i].m_pBuilding = nil;
			BuildingSwapArray[i].m_nOldModel = BuildingSwapArray[i].m_nNewModel = -1;
		}
	}
}

void
CTheScripts::UndoEntityInvisibilitySettings()
{
	for (uint16 i = 0; i < MAX_NUM_INVISIBILITY_SETTINGS; i++) {
		if (InvisibilitySettingArray[i]) {
			InvisibilitySettingArray[i]->bIsVisible = true;
			InvisibilitySettingArray[i] = nil;
		}
	}
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)

uint32
CRunningScript::CollectLocateParameters(uint32 *pIp, bool b3D)
{
	CollectParameters(pIp, 1);
	uint32 id;
	if (CTheScripts::ScriptSpace[*pIp] < ARGUMENT_LOCAL)
		id = (uint32)this + *pIp;
	else {
		uint32 ip = *pIp;
		id = (uint32)GetPointerToScriptVariable(&ip, 0);
	}
	if (b3D)
		CollectParameters(pIp, 7, &ScriptParams[1]);
	else
		CollectParameters(pIp, 5, &ScriptParams[1]);
	return id;
}

// 0x256C20, name ours: is a ped inside a box given by one corner, the ends of its two sides and a height
void
CRunningScript::CharInAngledAreaCheckCommand(int32 command, uint32 *pIp)
{
	CollectParameters(&m_nIp, 9);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed == nil)
		return;
	CVector pos = pPed->GetPosition();
	bool result = true;
	float margin = ANGLED_AREA_MARGIN;
	float x = GET_FLOAT_PARAM(1);
	float y = GET_FLOAT_PARAM(2);
	float side1X = GET_FLOAT_PARAM(4) - x;
	float side1Y = GET_FLOAT_PARAM(5) - y;
	float side2X = GET_FLOAT_PARAM(6) - x;
	float side2Y = GET_FLOAT_PARAM(7) - y;
	float bottom = GET_FLOAT_PARAM(3);
	float top = GET_FLOAT_PARAM(8);
	top += bottom;
	float length1 = Sqrt(side1X * side1X + side1Y * side1Y);
	float length2 = Sqrt(side2X * side2X + side2Y * side2Y);
	side1X /= length1;
	side1Y /= length1;
	side2X /= length2;
	side2Y /= length2;
	if (pos.z < bottom - margin)
		result = false;
	if (pos.z > top + margin)
		result = false;
	if (result) {
		float dx = pos.x - x;
		float dy = pos.y - y;
		float along = dx * side1X + dy * side1Y;
		if (along < -margin)
			result = false;
		if (along > length1 + margin)
			result = false;
		if (result) {
			along = dx * side2X + dy * side2Y;
			if (along < -margin)
				result = false;
			if (along > length2 + margin)
				result = false;
		}
	}
	UpdateCompareFlag(result != false);
}

void
CRunningScript::LocateCharCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, result, decided = false;
	int32 debug;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_3D: b3D = true; break;
	default: b3D = false; break;
	}
	uint32 id = CollectLocateParameters(pIp, b3D);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed == nil)
		return;
	if (pPed->InVehicle() && pPed->m_pMyVehicle)
		pos = pPed->m_pMyVehicle->GetPosition();
	else
		pos = pPed->GetPosition();
	switch (command) {
	case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_3D:
		if (!CTheScripts::IsPedStopped(pPed, this)) {
			result = false;
			decided = true;
		}
		break;
	case COMMAND_LOCATE_CHAR_ANY_MEANS_2D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_2D:
	case COMMAND_LOCATE_CHAR_IN_CAR_2D:
	case COMMAND_LOCATE_CHAR_ANY_MEANS_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_3D:
	default: break;
	}
	X = GET_FLOAT_PARAM(1);
	Y = GET_FLOAT_PARAM(2);
	if (b3D) {
		Z = GET_FLOAT_PARAM(3);
		Z = GetGroundZ(X, Y, Z);
		dX = GET_FLOAT_PARAM(4);
		dY = GET_FLOAT_PARAM(5);
		dZ = GET_FLOAT_PARAM(6);
		debug = ScriptParams[7];
	} else {
		dX = GET_FLOAT_PARAM(3);
		dY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	if (!decided) {
		result = false;
		bool in_area;
		if (b3D)
			in_area = X - dX <= pos.x && pos.x <= X + dX && Y - dY <= pos.y && pos.y <= Y + dY && Z - dZ <= pos.z &&
				pos.z <= Z + dZ;
		else
			in_area = X - dX <= pos.x && pos.x <= X + dX && Y - dY <= pos.y && pos.y <= Y + dY;
		if (in_area) {
			switch (command) {
			case COMMAND_LOCATE_CHAR_ANY_MEANS_2D:
			case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_2D:
			case COMMAND_LOCATE_CHAR_ANY_MEANS_3D:
			case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_3D: result = true; break;
			case COMMAND_LOCATE_CHAR_ON_FOOT_2D:
			case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_2D:
			case COMMAND_LOCATE_CHAR_ON_FOOT_3D:
			case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_3D: result = pPed->InVehicle() == false; break;
			case COMMAND_LOCATE_CHAR_IN_CAR_2D:
			case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_2D:
			case COMMAND_LOCATE_CHAR_IN_CAR_3D:
			case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_3D: result = pPed->InVehicle() != false; break;
			default: break;
			}
		}
	}
	UpdateCompareFlag(result != false);
	if (debug) {
		if (b3D) {
			Z = GetGroundZ(X, Y, Z);
			CTheScripts::HighlightImportantArea(id, X - dX, Y - dY, X + dX, Y + dY, Z);
		} else
			CTheScripts::HighlightImportantArea(id, X - dX, Y - dY, X + dX, Y + dY, MAP_Z_NONE);
	}
}

void
CRunningScript::LocateCharCharCommand(int32 command, uint32 *pIp)
{
	CVector pos, target;
	bool b3D, result;
	int32 debug;
	float dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CHAR_3D: b3D = true; break;
	default: b3D = false; break;
	}
	if (b3D)
		CollectParameters(pIp, 6);
	else
		CollectParameters(pIp, 5);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	if (pPed->InVehicle() && pPed->m_pMyVehicle)
		pos = pPed->m_pMyVehicle->GetPosition();
	else
		pos = pPed->GetPosition();
	if (pTarget->InVehicle() && pTarget->m_pMyVehicle)
		target = pTarget->m_pMyVehicle->GetPosition();
	else
		target = pTarget->GetPosition();
	dX = GET_FLOAT_PARAM(2);
	dY = GET_FLOAT_PARAM(3);
	if (b3D) {
		dZ = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	} else
		debug = ScriptParams[4];
	result = false;
	bool in_area;
	if (b3D)
		in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
			pos.y <= target.y + dY && target.z - dZ <= pos.z && pos.z <= target.z + dZ;
	else
		in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y && pos.y <= target.y + dY;
	if (in_area) {
		switch (command) {
		case COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_2D:
		case COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_3D: result = true; break;
		case COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_2D:
		case COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_3D: result = pPed->InVehicle() == false; break;
		case COMMAND_LOCATE_CHAR_IN_CAR_CHAR_2D:
		case COMMAND_LOCATE_CHAR_IN_CAR_CHAR_3D: result = pPed->InVehicle() != false; break;
		default: break;
		}
	}
	UpdateCompareFlag(result != false);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea((uint32)this + (uint32)pTarget + m_nIp, target.x - dX, target.y - dY,
				target.x + dX, target.y + dY, target.z);
		else
			CTheScripts::HighlightImportantArea((uint32)this + (uint32)pTarget + m_nIp, target.x - dX, target.y - dY,
				target.x + dX, target.y + dY, MAP_Z_NONE);
	}
}

void
CRunningScript::LocateCharCarCommand(int32 command, uint32 *pIp)
{
	CVector pos, target;
	bool b3D, result;
	int32 debug;
	float dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CAR_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CAR_3D: b3D = true; break;
	default: b3D = false; break;
	}
	if (b3D)
		CollectParameters(pIp, 6);
	else
		CollectParameters(pIp, 5);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CVehicle *pTarget = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	if (pPed->InVehicle() && pPed->m_pMyVehicle)
		pos = pPed->m_pMyVehicle->GetPosition();
	else
		pos = pPed->GetPosition();
	target = pTarget->GetPosition();
	dX = GET_FLOAT_PARAM(2);
	dY = GET_FLOAT_PARAM(3);
	if (b3D) {
		dZ = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	} else
		debug = ScriptParams[4];
	result = false;
	bool in_area;
	if (b3D)
		in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
			pos.y <= target.y + dY && target.z - dZ <= pos.z && pos.z <= target.z + dZ;
	else
		in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y && pos.y <= target.y + dY;
	if (in_area) {
		switch (command) {
		case COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_2D:
		case COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_3D: result = true; break;
		case COMMAND_LOCATE_CHAR_ON_FOOT_CAR_2D:
		case COMMAND_LOCATE_CHAR_ON_FOOT_CAR_3D: result = pPed->InVehicle() == false; break;
		case COMMAND_LOCATE_CHAR_IN_CAR_CAR_2D:
		case COMMAND_LOCATE_CHAR_IN_CAR_CAR_3D: result = pPed->InVehicle() != false; break;
		default: break;
		}
	}
	UpdateCompareFlag(result != false);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea((uint32)this + (uint32)pTarget + m_nIp, target.x - dX, target.y - dY,
				target.x + dX, target.y + dY, target.z);
		else
			CTheScripts::HighlightImportantArea((uint32)this + (uint32)pTarget + m_nIp, target.x - dX, target.y - dY,
				target.x + dX, target.y + dY, MAP_Z_NONE);
	}
}

void
CRunningScript::LocateCharObjectCommand(int32 command, uint32 *pIp)
{
	CVector pos, target;
	bool b3D, result;
	int32 debug;
	float dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_3D: b3D = true; break;
	default: b3D = false; break;
	}
	if (b3D)
		CollectParameters(pIp, 6);
	else
		CollectParameters(pIp, 5);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CObject *pTarget = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
	if (pPed->InVehicle() && pPed->m_pMyVehicle)
		pos = pPed->m_pMyVehicle->GetPosition();
	else
		pos = pPed->GetPosition();
	target = pTarget->GetPosition();
	dX = GET_FLOAT_PARAM(2);
	dY = GET_FLOAT_PARAM(3);
	if (b3D) {
		dZ = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	} else
		debug = ScriptParams[4];
	result = false;
	bool in_area;
	if (b3D)
		in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
			pos.y <= target.y + dY && target.z - dZ <= pos.z && pos.z <= target.z + dZ;
	else
		in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y && pos.y <= target.y + dY;
	if (in_area) {
		switch (command) {
		case COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_2D:
		case COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_3D: result = true; break;
		case COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_2D:
		case COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_3D: result = pPed->InVehicle() == false; break;
		case COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_2D:
		case COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_3D: result = pPed->InVehicle() != false; break;
		default: break;
		}
	}
	UpdateCompareFlag(result != false);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea((uint32)this + (uint32)pTarget + m_nIp, target.x - dX, target.y - dY,
				target.x + dX, target.y + dY, target.z);
		else
			CTheScripts::HighlightImportantArea((uint32)this + (uint32)pTarget + m_nIp, target.x - dX, target.y - dY,
				target.x + dX, target.y + dY, MAP_Z_NONE);
	}
}

void
CRunningScript::LocateCarCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, result, decided = false;
	int32 debug;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_CAR_3D:
	case COMMAND_LOCATE_STOPPED_CAR_3D: b3D = true; break;
	default: b3D = false; break;
	}
	uint32 id = CollectLocateParameters(pIp, b3D);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	switch (command) {
	case COMMAND_LOCATE_STOPPED_CAR_2D:
	case COMMAND_LOCATE_STOPPED_CAR_3D:
		if (!CTheScripts::IsVehicleStopped(pVehicle, this)) {
			result = false;
			decided = true;
		}
		break;
	case COMMAND_LOCATE_CAR_2D:
	case COMMAND_LOCATE_CAR_3D:
	default: break;
	}
	X = GET_FLOAT_PARAM(1);
	Y = GET_FLOAT_PARAM(2);
	if (b3D) {
		Z = GET_FLOAT_PARAM(3);
		dX = GET_FLOAT_PARAM(4);
		dY = GET_FLOAT_PARAM(5);
		dZ = GET_FLOAT_PARAM(6);
		debug = ScriptParams[7];
	} else {
		dX = GET_FLOAT_PARAM(3);
		dY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	if (!decided) {
		pos = pVehicle->GetPosition();
		result = false;
		if (b3D) {
			if (X - dX <= pos.x && pos.x <= X + dX && Y - dY <= pos.y && pos.y <= Y + dY && Z - dZ <= pos.z &&
				pos.z <= Z + dZ)
				result = true;
		} else {
			if (X - dX <= pos.x && pos.x <= X + dX && Y - dY <= pos.y && pos.y <= Y + dY)
				result = true;
		}
	}
	UpdateCompareFlag(result != false);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(id, X - dX, Y - dY, X + dX, Y + dY, Z);
		else
			CTheScripts::HighlightImportantArea(id, X - dX, Y - dY, X + dX, Y + dY, MAP_Z_NONE);
	}
}

void
CRunningScript::LocateObjectCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, result;
	int32 debug;
	float X, Y, Z, dX, dY, dZ;
	b3D = command == COMMAND_LOCATE_OBJECT_3D;
	uint32 id = CollectLocateParameters(pIp, b3D);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	X = GET_FLOAT_PARAM(1);
	Y = GET_FLOAT_PARAM(2);
	if (b3D) {
		Z = GET_FLOAT_PARAM(3);
		dX = GET_FLOAT_PARAM(4);
		dY = GET_FLOAT_PARAM(5);
		dZ = GET_FLOAT_PARAM(6);
		debug = ScriptParams[7];
	} else {
		dX = GET_FLOAT_PARAM(3);
		dY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	pos = pObject->GetPosition();
	result = false;
	if (b3D) {
		if (X - dX <= pos.x && pos.x <= X + dX && Y - dY <= pos.y && pos.y <= Y + dY && Z - dZ <= pos.z &&
			pos.z <= Z + dZ)
			result = true;
	} else {
		if (X - dX <= pos.x && pos.x <= X + dX && Y - dY <= pos.y && pos.y <= Y + dY)
			result = true;
	}
	UpdateCompareFlag(result != false);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(id, X - dX, Y - dY, X + dX, Y + dY, Z);
		else
			CTheScripts::HighlightImportantArea(id, X - dX, Y - dY, X + dX, Y + dY, MAP_Z_NONE);
	}
}

void
CRunningScript::CharInAreaCheckCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, result, decided = false;
	int32 debug;
	float infX, infY, infZ, supX, supY, supZ;
	switch (command) {
	case COMMAND_IS_CHAR_IN_AREA_3D:
	case COMMAND_IS_CHAR_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_CHAR_IN_AREA_IN_CAR_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_3D: b3D = true; break;
	default: b3D = false; break;
	}
	uint32 id = CollectLocateParameters(pIp, b3D);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed->InVehicle() && pPed->m_pMyVehicle)
		pos = pPed->m_pMyVehicle->GetPosition();
	else
		pos = pPed->GetPosition();
	switch (command) {
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_2D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_3D:
		if (!CTheScripts::IsPedStopped(pPed, this)) {
			result = false;
			decided = true;
		}
		break;
	case COMMAND_IS_CHAR_IN_AREA_2D:
	case COMMAND_IS_CHAR_IN_AREA_3D:
	case COMMAND_IS_CHAR_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_CHAR_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_CHAR_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_CHAR_IN_AREA_IN_CAR_3D:
	default: break;
	}
	infX = GET_FLOAT_PARAM(1);
	infY = GET_FLOAT_PARAM(2);
	if (b3D) {
		infZ = GET_FLOAT_PARAM(3);
		supX = GET_FLOAT_PARAM(4);
		supY = GET_FLOAT_PARAM(5);
		supZ = GET_FLOAT_PARAM(6);
		if (infZ > supZ) {
			float tmp = infZ;
			infZ = supZ;
			supZ = tmp;
		}
		debug = ScriptParams[7];
	} else {
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	if (infX > supX) {
		float tmp = infX;
		infX = supX;
		supX = tmp;
	}
	if (infY > supY) {
		float tmp = infY;
		infY = supY;
		supY = tmp;
	}
	if (!decided) {
		result = false;
		bool in_area;
		if (b3D)
			in_area =
				infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY && infZ <= pos.z && pos.z <= supZ;
		else
			in_area = infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY;
		if (in_area) {
			switch (command) {
			case COMMAND_IS_CHAR_IN_AREA_2D:
			case COMMAND_IS_CHAR_IN_AREA_3D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_2D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_3D: result = true; break;
			case COMMAND_IS_CHAR_IN_AREA_ON_FOOT_2D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_2D:
			case COMMAND_IS_CHAR_IN_AREA_ON_FOOT_3D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_3D: result = pPed->InVehicle() == false; break;
			case COMMAND_IS_CHAR_IN_AREA_IN_CAR_2D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_2D:
			case COMMAND_IS_CHAR_IN_AREA_IN_CAR_3D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_3D: result = pPed->InVehicle() != false; break;
			default: break;
			}
		}
	}
	UpdateCompareFlag(result != false);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(id, infX, infY, supX, supY, (infZ + supZ) * 0.5f);
		else
			CTheScripts::HighlightImportantArea(id, infX, infY, supX, supY, MAP_Z_NONE);
	}
}

void
CRunningScript::CarInAreaCheckCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, result, decided = false;
	int32 debug;
	float infX, infY, infZ, supX, supY, supZ;
	switch (command) {
	case COMMAND_IS_CAR_IN_AREA_3D:
	case COMMAND_IS_CAR_STOPPED_IN_AREA_3D: b3D = true; break;
	default: b3D = false; break;
	}
	uint32 id = CollectLocateParameters(pIp, b3D);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	switch (command) {
	case COMMAND_IS_CAR_STOPPED_IN_AREA_2D:
	case COMMAND_IS_CAR_STOPPED_IN_AREA_3D:
		if (!CTheScripts::IsVehicleStopped(pVehicle, this)) {
			result = false;
			decided = true;
		}
		break;
	case COMMAND_IS_CAR_IN_AREA_2D:
	case COMMAND_IS_CAR_IN_AREA_3D:
	default: break;
	}
	infX = GET_FLOAT_PARAM(1);
	infY = GET_FLOAT_PARAM(2);
	if (b3D) {
		infZ = GET_FLOAT_PARAM(3);
		supX = GET_FLOAT_PARAM(4);
		supY = GET_FLOAT_PARAM(5);
		supZ = GET_FLOAT_PARAM(6);
		if (infZ > supZ) {
			float tmp = infZ;
			infZ = supZ;
			supZ = tmp;
		}
		debug = ScriptParams[7];
	} else {
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	if (infX > supX) {
		float tmp = infX;
		infX = supX;
		supX = tmp;
	}
	if (infY > supY) {
		float tmp = infY;
		infY = supY;
		supY = tmp;
	}
	if (!decided) {
		pos = pVehicle->GetPosition();
		result = false;
		if (b3D) {
			if (infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY && infZ <= pos.z && pos.z <= supZ)
				result = true;
		} else {
			if (infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY)
				result = true;
		}
	}
	UpdateCompareFlag(result != false);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(id, infX, infY, supX, supY, (infZ + supZ) * 0.5f);
		else
			CTheScripts::HighlightImportantArea(id, infX, infY, supX, supY, MAP_Z_NONE);
	}
}

void
CRunningScript::ObjectInAreaCheckCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, result;
	int32 debug;
	float infX, infY, infZ, supX, supY, supZ;
	b3D = command == COMMAND_IS_OBJECT_IN_AREA_3D;
	uint32 id = CollectLocateParameters(pIp, b3D);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	infX = GET_FLOAT_PARAM(1);
	infY = GET_FLOAT_PARAM(2);
	if (b3D) {
		infZ = GET_FLOAT_PARAM(3);
		supX = GET_FLOAT_PARAM(4);
		supY = GET_FLOAT_PARAM(5);
		supZ = GET_FLOAT_PARAM(6);
		if (infZ > supZ) {
			float tmp = infZ;
			infZ = supZ;
			supZ = tmp;
		}
		debug = ScriptParams[7];
	} else {
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	if (infX > supX) {
		float tmp = infX;
		infX = supX;
		supX = tmp;
	}
	if (infY > supY) {
		float tmp = infY;
		infY = supY;
		supY = tmp;
	}
	pos = pObject->GetPosition();
	result = false;
	if (b3D) {
		if (infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY && infZ <= pos.z && pos.z <= supZ)
			result = true;
	} else {
		if (infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY)
			result = true;
	}
	UpdateCompareFlag(result != false);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(id, infX, infY, supX, supY, (infZ + supZ) * 0.5f);
		else
			CTheScripts::HighlightImportantArea(id, infX, infY, supX, supY, MAP_Z_NONE);
	}
}

void
CRunningScript::DoDeatharrestCheck()
{
	if (!m_bDeatharrestEnabled || CTheScripts::OnAMissionFlag == 0 ||
		*(int32 *)&CTheScripts::ScriptSpace[CTheScripts::OnAMissionFlag] != 1)
		return;
	if (!CWorld::Players[CWorld::PlayerInFocus].IsRestartingAfterDeath() &&
		!CWorld::Players[CWorld::PlayerInFocus].IsRestartingAfterArrest())
		return;
	while (m_nStackPointer > 1)
		--m_nStackPointer;
	ReturnFromGosubOrFunction();
	m_nLocalsPointer = 0;
	CMessages::ClearSmallMessagesOnly();
	*(int32 *)&CTheScripts::ScriptSpace[CTheScripts::OnAMissionFlag] = 0;
	m_bDeatharrestExecuted = true;
	m_nWakeTime = 0;
}

int16
CRunningScript::GetPadState(uint16 pad, uint16 button)
{
	CPad *pPad = CPad::GetPad(pad);
	switch (button) {
	case 0: return pPad->GetLeftStickX();
	case 1: return pPad->GetLeftStickY();
	case 2: return pPad->NewState.RightStickX;
	case 3: return pPad->NewState.RightStickY;
	case 4: return pPad->NewState.LeftShoulder1;
	case 5: return pPad->NewState.LeftShoulder2;
	case 6: return pPad->NewState.RightShoulder1;
	case 7: return pPad->NewState.RightShoulder2;
	case 8: return pPad->GetDPadUp();
	case 9: return pPad->GetDPadDown();
	case 10: return pPad->GetDPadLeft();
	case 11: return pPad->GetDPadRight();
	case 12: return pPad->NewState.Start;
	case 13: return pPad->NewState.Select;
	case 14: return pPad->NewState.Square;
	case 15: return pPad->NewState.Triangle;
	case 16: return pPad->NewState.Cross;
	case 17: return pPad->NewState.Circle;
	case 18: return pPad->NewState.LeftShock;
	case 19: return pPad->NewState.RightShock;
	default: break;
	}
	return 0;
}

bool
CRunningScript::CheckDamagedWeaponType(int32 actual, int32 type)
{
	if (actual == -1)
		return false;
	if (type == WEAPONTYPE_ANYMELEE) {
		if (actual >= WEAPONTYPE_UNARMED) {
			if (actual <= WEAPONTYPE_CHAINSAW)
				return true;
			if (actual < WEAPONTYPE_ANYMELEE)
				return false;
		}
	} else if (type == WEAPONTYPE_ANYWEAPON) {
		switch (actual) {
		case WEAPONTYPE_UNARMED:
		case WEAPONTYPE_BRASSKNUCKLE:
		case WEAPONTYPE_SCREWDRIVER:
		case WEAPONTYPE_GOLFCLUB:
		case WEAPONTYPE_NIGHTSTICK:
		case WEAPONTYPE_KNIFE:
		case WEAPONTYPE_BASEBALLBAT:
		case WEAPONTYPE_HAMMER:
		case WEAPONTYPE_CLEAVER:
		case WEAPONTYPE_MACHETE:
		case WEAPONTYPE_KATANA:
		case WEAPONTYPE_CHAINSAW:
		case WEAPONTYPE_GRENADE:
		case WEAPONTYPE_DETONATOR_GRENADE:
		case WEAPONTYPE_LANDMINE:
		case WEAPONTYPE_NAVALMINE:
		case WEAPONTYPE_TEARGAS:
		case WEAPONTYPE_MOLOTOV:
		case WEAPONTYPE_ROCKET:
		case WEAPONTYPE_COLT45:
		case WEAPONTYPE_PYTHON:
		case WEAPONTYPE_SHOTGUN:
		case WEAPONTYPE_SPAS12_SHOTGUN:
		case WEAPONTYPE_STUBBY_SHOTGUN:
		case WEAPONTYPE_TEC9:
		case WEAPONTYPE_UZI:
		case WEAPONTYPE_SILENCED_INGRAM:
		case WEAPONTYPE_MP5:
		case WEAPONTYPE_M4:
		case WEAPONTYPE_RUGER:
		case WEAPONTYPE_SNIPERRIFLE:
		case WEAPONTYPE_LASERSCOPE:
		case WEAPONTYPE_ROCKETLAUNCHER:
		case WEAPONTYPE_FLAMETHROWER:
		case WEAPONTYPE_M60:
		case WEAPONTYPE_MINIGUN:
		case WEAPONTYPE_DETONATOR:
		case WEAPONTYPE_HELICANNON:
		case WEAPONTYPE_BINOCULARS:
		case WEAPONTYPE_CAMERA:
		case WEAPONTYPE_EXPLOSION:
		case WEAPONTYPE_UZI_DRIVEBY: return true;
		case WEAPONTYPE_HEALTH:
		case WEAPONTYPE_ARMOUR:
		case WEAPONTYPE_RAMMEDBYCAR:
		case WEAPONTYPE_RUNOVERBYCAR:
		case WEAPONTYPE_DROWNING:
		case WEAPONTYPE_FALL:
		case WEAPONTYPE_UNIDENTIFIED: return false;
		}
	}
	return false;
}

void
CRunningScript::LocateCollectiveCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, decided = false;
	bool result; // never set to true in the original
	int32 debug;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_COLL_ANY_MEANS_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_COLL_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_COLL_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_COLL_IN_CAR_2D: b3D = false; break;
	default: b3D = true; break;
	}
	uint32 id = CollectLocateParameters(pIp, b3D);
#ifndef LCS_64
	X = *(float *)ScriptParams[1]; // the & is missing in the original
	Y = *(float *)ScriptParams[2];
#else
	X = GET_FLOAT_PARAM(1);
	Y = GET_FLOAT_PARAM(2);
#endif
	if (b3D) {
		Z = GET_FLOAT_PARAM(3);
		dX = GET_FLOAT_PARAM(4);
		dY = GET_FLOAT_PARAM(5);
		dZ = GET_FLOAT_PARAM(6);
		debug = ScriptParams[7];
	} else {
		dX = GET_FLOAT_PARAM(3);
		dY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	CCollectives *pCollectives = CCollectives::GetInstance();
	int32 numPeds = pCollectives->GetNumPeds(ScriptParams[0]);
	for (int32 i = 0; i < numPeds; i++) {
		CEntity *pEntity = pCollectives->GetPed(ScriptParams[0], i);
		if (pEntity->IsPed()) {
			CPed *pPed = (CPed *)pEntity;
			if (pPed->InVehicle())
				pos = pPed->m_pMyVehicle->GetPosition();
			else
				pos = pPed->GetPosition();
			switch (command) {
			case COMMAND_LOCATE_STOPPED_COLL_ANY_MEANS_2D:
			case COMMAND_LOCATE_STOPPED_COLL_ON_FOOT_2D:
			case COMMAND_LOCATE_STOPPED_COLL_IN_CAR_2D:
				if (!CTheScripts::IsPedStopped(pPed, this)) {
					result = false;
					decided = true;
				}
				break;
			case COMMAND_LOCATE_COLL_ANY_MEANS_2D:
			case COMMAND_LOCATE_COLL_ON_FOOT_2D:
			case COMMAND_LOCATE_COLL_IN_CAR_2D:
			default: break;
			}
			if (decided)
				continue;
			bool in_area;
			if (b3D)
				in_area = X - dX <= pos.x && pos.x <= X + dX && Y - dY <= pos.y && pos.y <= Y + dY && Z - dZ <= pos.z &&
					pos.z <= Z + dZ;
			else
				in_area = X - dX <= pos.x && pos.x <= X + dX && Y - dY <= pos.y && pos.y <= Y + dY;
			bool success = false;
			if (in_area) {
				switch (command) {
				case COMMAND_LOCATE_COLL_ANY_MEANS_2D:
				case COMMAND_LOCATE_STOPPED_COLL_ANY_MEANS_2D: success = true; break;
				case COMMAND_LOCATE_COLL_ON_FOOT_2D:
				case COMMAND_LOCATE_STOPPED_COLL_ON_FOOT_2D: success = pPed->InVehicle() == false; break;
				case COMMAND_LOCATE_COLL_IN_CAR_2D:
				case COMMAND_LOCATE_STOPPED_COLL_IN_CAR_2D: success = pPed->InVehicle() != false; break;
				default: break;
				}
			}
			if (!success)
				result = false;
		}
	}
	UpdateCompareFlag(result != false);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(id, X - dX, Y - dY, X + dX, Y + dY, Z);
		else
			CTheScripts::HighlightImportantArea(id, X - dX, Y - dY, X + dX, Y + dY, MAP_Z_NONE);
	}
}

void
CRunningScript::LocateCollectiveCharCommand(int32 command, uint32 *pIp)
{
	CVector pos, target;
	bool b3D, result;
	int32 debug;
	float dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_COLL_ANY_MEANS_CHAR_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_CHAR_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_CHAR_2D: b3D = false; break;
	default: b3D = true; break;
	}
	if (b3D)
		CollectParameters(pIp, 6);
	else
		CollectParameters(pIp, 5);
	CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	if (pTarget->InVehicle())
		target = pTarget->m_pMyVehicle->GetPosition();
	else
		target = pTarget->GetPosition();
	dX = GET_FLOAT_PARAM(2);
	dY = GET_FLOAT_PARAM(3);
	if (b3D) {
		dZ = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	} else
		debug = ScriptParams[4];
	result = true;
	CCollectives *pCollectives = CCollectives::GetInstance();
	int32 numPeds = pCollectives->GetNumPeds(ScriptParams[0]);
	for (uint16 i = 0; i < numPeds && result; i++) {
		CEntity *pEntity = pCollectives->GetPed(ScriptParams[0], i);
		if (pEntity->IsPed()) {
			CPed *pPed = (CPed *)pEntity;
			if (pPed->InVehicle())
				pos = pPed->m_pMyVehicle->GetPosition();
			else
				pos = pPed->GetPosition();
			bool in_area;
			if (b3D)
				in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
					pos.y <= target.y + dY && target.z - dZ <= pos.z && pos.z <= target.z + dZ;
			else
				in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
					pos.y <= target.y + dY;
			bool success = false;
			if (in_area) {
				switch (command) {
				case COMMAND_LOCATE_COLL_ANY_MEANS_CHAR_2D: success = true; break;
				case COMMAND_LOCATE_COLL_ON_FOOT_CHAR_2D:
					if (!pPed->InVehicle())
						success = true;
					break;
				case COMMAND_LOCATE_COLL_IN_CAR_CHAR_2D:
					if (pPed->InVehicle())
						success = true;
					break;
				default: break;
				}
			}
			if (!success)
				result = false;
		}
	}
	UpdateCompareFlag(result != false);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(
				(uint32)this + m_nIp, target.x - dX, target.y - dY, target.x + dX, target.y + dY, target.z);
		else
			CTheScripts::HighlightImportantArea(
				(uint32)this + m_nIp, target.x - dX, target.y - dY, target.x + dX, target.y + dY, MAP_Z_NONE);
	}
}

void
CRunningScript::LocateCollectiveCarCommand(int32 command, uint32 *pIp)
{
	CVector pos, target;
	bool b3D, result;
	int32 debug;
	float dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_COLL_ANY_MEANS_CAR_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_CAR_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_CAR_2D: b3D = false; break;
	default: b3D = true; break;
	}
	if (b3D)
		CollectParameters(pIp, 6);
	else
		CollectParameters(pIp, 5);
	CVehicle *pTarget = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	target = pTarget->GetPosition();
	dX = GET_FLOAT_PARAM(2);
	dY = GET_FLOAT_PARAM(3);
	if (b3D) {
		dZ = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	} else
		debug = ScriptParams[4];
	result = true;
	CCollectives *pCollectives = CCollectives::GetInstance();
	int32 numPeds = pCollectives->GetNumPeds(ScriptParams[0]);
	//! @bug every second ped is left out
	for (uint16 i = 0; i < numPeds && result; i += 2) {
		CEntity *pEntity = pCollectives->GetPed(ScriptParams[0], i);
		if (pEntity->IsPed()) {
			CPed *pPed = (CPed *)pEntity;
			if (pPed->InVehicle())
				pos = pPed->m_pMyVehicle->GetPosition();
			else
				pos = pPed->GetPosition();
			bool in_area;
			if (b3D)
				in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
					pos.y <= target.y + dY && target.z - dZ <= pos.z && pos.z <= target.z + dZ;
			else
				in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
					pos.y <= target.y + dY;
			bool success = false;
			if (in_area) {
				switch (command) {
				case COMMAND_LOCATE_COLL_ANY_MEANS_CAR_2D: success = true; break;
				case COMMAND_LOCATE_COLL_ON_FOOT_CAR_2D:
					if (!pPed->InVehicle())
						success = true;
					break;
				case COMMAND_LOCATE_COLL_IN_CAR_CAR_2D:
					if (pPed->InVehicle())
						success = true;
					break;
				default: break;
				}
			}
			if (!success)
				result = false;
		}
	}
	UpdateCompareFlag(result != false);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(
				(uint32)this + m_nIp, target.x - dX, target.y - dY, target.x + dX, target.y + dY, target.z);
		else
			CTheScripts::HighlightImportantArea(
				(uint32)this + m_nIp, target.x - dX, target.y - dY, target.x + dX, target.y + dY, MAP_Z_NONE);
	}
}

void
CRunningScript::CollectiveInAreaCheckCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, result, decided = false;
	int32 debug;
	float infX, infY, infZ, supX, supY, supZ;
	switch (command) {
	case COMMAND_IS_COLL_IN_AREA_2D:
	case COMMAND_IS_COLL_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_COLL_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_IN_CAR_2D: b3D = false; break;
	default: b3D = true; break;
	}
	if (b3D)
		CollectParameters(pIp, 8);
	else
		CollectParameters(pIp, 6);
	infX = GET_FLOAT_PARAM(1);
	infY = GET_FLOAT_PARAM(2);
	if (b3D) {
		infZ = GET_FLOAT_PARAM(3);
		supX = GET_FLOAT_PARAM(4);
		supY = GET_FLOAT_PARAM(5);
		supZ = GET_FLOAT_PARAM(6);
		if (infZ > supZ) {
			float tmp = infZ;
			infZ = supZ;
			supZ = tmp;
		}
		debug = ScriptParams[7];
	} else {
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	if (infX > supX) {
		float tmp = infX;
		infX = supX;
		supX = tmp;
	}
	if (infY > supY) {
		float tmp = infY;
		infY = supY;
		supY = tmp;
	}
	result = true;
	CCollectives *pCollectives = CCollectives::GetInstance();
	int32 numPeds = pCollectives->GetNumPeds(ScriptParams[0]);
	//! @bug every second ped is left out
	for (uint16 i = 0; i < numPeds && result; i += 2) {
		CEntity *pEntity = pCollectives->GetPed(ScriptParams[0], i);
		if (pEntity->IsPed()) {
			CPed *pPed = (CPed *)pEntity;
			if (pPed->InVehicle())
				pos = pPed->m_pMyVehicle->GetPosition();
			else
				pos = pPed->GetPosition();
			switch (command) {
			case COMMAND_IS_COLL_STOPPED_IN_AREA_2D:
			case COMMAND_IS_COLL_STOPPED_IN_AREA_ON_FOOT_2D:
			case COMMAND_IS_COLL_STOPPED_IN_AREA_IN_CAR_2D:
				if (!CTheScripts::IsPedStopped(pPed, this)) {
					result = false;
					decided = true;
				}
				break;
			case COMMAND_IS_COLL_IN_AREA_2D:
			case COMMAND_IS_COLL_IN_AREA_ON_FOOT_2D:
			case COMMAND_IS_COLL_IN_AREA_IN_CAR_2D:
			default: break;
			}
			if (decided)
				continue;
			bool in_area;
			if (b3D)
				in_area =
					infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY && infZ <= pos.z && pos.z <= supZ;
			else
				in_area = infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY;
			bool success = false;
			if (in_area) {
				switch (command) {
				case COMMAND_IS_COLL_IN_AREA_2D:
				case COMMAND_IS_COLL_STOPPED_IN_AREA_2D: success = true; break;
				case COMMAND_IS_COLL_IN_AREA_ON_FOOT_2D:
				case COMMAND_IS_COLL_STOPPED_IN_AREA_ON_FOOT_2D: success = pPed->InVehicle() == false; break;
				case COMMAND_IS_COLL_IN_AREA_IN_CAR_2D:
				case COMMAND_IS_COLL_STOPPED_IN_AREA_IN_CAR_2D: success = pPed->InVehicle() != false; break;
				default: break;
				}
			}
			if (!success)
				result = false;
		}
	}
	UpdateCompareFlag(result != false);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea((uint32)this + m_nIp, infX, infY, supX, supY, (infZ + supZ) * 0.5f);
		else
			CTheScripts::HighlightImportantArea((uint32)this + m_nIp, infX, infY, supX, supY, MAP_Z_NONE);
	}
}

// Saved games: a block is written field by field, unaligned
#define WriteSaveBuf(buf, value) \
	{ \
		*(__typeof__(value) *)(buf) = (value); \
		(buf) += sizeof(value); \
	}
#define WriteSaveHeader(buf, a, b, c, d, size) \
	{ \
		WriteSaveBuf(buf, (char)a); \
		WriteSaveBuf(buf, (char)b); \
		WriteSaveBuf(buf, (char)c); \
		WriteSaveBuf(buf, (char)d); \
		WriteSaveBuf(buf, size); \
	}
// a script in a saved game has the size of the original, with two pointers of 4 bytes; loading leaves them out
#ifdef LCS_64
enum { SAVED_SCRIPT_SIZE = 0x218 };
typedef char
	check_saved_script[(sizeof(CRunningScript) - offsetof(CRunningScript, m_nId) >= SAVED_SCRIPT_SIZE - 8) ? 1 : -1]
	__attribute__((unused));
#else
#define SAVED_SCRIPT_SIZE sizeof(CRunningScript)
#endif
void
CTheScripts::SaveAllScripts(uint8 *data, uint32 *size)
{
	const uint8 *p = &ScriptSpace[3];
	uint32 varSpace = p[0];
	varSpace |= p[1] << 8;
	varSpace |= p[2] << 16;
	varSpace |= (int8)p[3] << 24;
	uint32 runningScripts = 0;
	uint32 i, type;
	CRunningScript *pScript;
	for (pScript = pActiveScripts; pScript; pScript = pScript->GetNext())
		runningScripts++;
	uint32 total = SAVED_SCRIPT_SIZE * runningScripts + varSpace;
	total += SCRIPT_SAVE_SIZE;
	*size = total;
	uint8 *buf = data;
	WriteSaveHeader(buf, 'S', 'C', 'R', '\0', total - SAVE_HEADER_SIZE);
	WriteSaveBuf(buf, varSpace);
	for (i = 0; i < varSpace; i++)
		WriteSaveBuf(buf, ScriptSpace[i]);
	WriteSaveBuf(buf, SCRIPT_DATA_SIZE);
	WriteSaveBuf(buf, OnAMissionFlag);
	WriteSaveBuf(buf, LastMissionPassedTime);
	for (i = 0; i < MAX_NUM_BUILDING_SWAPS; i++) {
		CBuilding *pBuilding = BuildingSwapArray[i].m_pBuilding;
		uint32 handle;
		if (pBuilding) {
			if (pBuilding->GetIsATreadable()) {
				type = 1;
				handle = ((CPool<CTreadable> *)CPools::GetTreadablePool())
							 ->GetEntryIndex((CTreadable *)BuildingSwapArray[i].m_pBuilding) +
					1;
			} else {
				type = 2;
				handle = CPools::ms_pBuildingPool->GetEntryIndex(BuildingSwapArray[i].m_pBuilding) + 1;
			}
		} else {
			type = 0;
			handle = 0;
		}
		WriteSaveBuf(buf, type);
		WriteSaveBuf(buf, handle);
		WriteSaveBuf(buf, BuildingSwapArray[i].m_nNewModel);
		WriteSaveBuf(buf, BuildingSwapArray[i].m_nOldModel);
	}
	for (i = 0; i < MAX_NUM_INVISIBILITY_SETTINGS; i++) {
		CEntity *pEntity = InvisibilitySettingArray[i];
		uint32 handle;
		if (pEntity) {
			if (pEntity->IsBuilding()) {
				if (((CBuilding *)pEntity)->GetIsATreadable()) {
					type = 1;
					handle = ((CPool<CTreadable> *)CPools::GetTreadablePool())
								 ->GetEntryIndex((CTreadable *)InvisibilitySettingArray[i]) +
						1;
				} else {
					type = 2;
					handle = CPools::ms_pBuildingPool->GetEntryIndex((CBuilding *)InvisibilitySettingArray[i]) + 1;
				}
			} else if (pEntity->IsObject()) {
				type = 3;
				handle = CPools::GetObjectPool()->GetEntryIndex((CObject *)pEntity) + 1;
			} else if (pEntity->IsDummy()) {
				type = 4;
				handle = CPools::GetDummyPool()->GetEntryIndex((CDummy *)pEntity) + 1;
			}
		} else {
			type = 0;
			handle = 0;
		}
		WriteSaveBuf(buf, type);
		WriteSaveBuf(buf, handle);
	}
	WriteSaveBuf(buf, bUsingAMultiScriptFile);
	WriteSaveBuf(buf, bPlayerHasMetDebbieHarry);
	WriteSaveBuf(buf, (uint16)0);
	WriteSaveBuf(buf, MainScriptSize);
	WriteSaveBuf(buf, LargestMissionScriptSize);
	WriteSaveBuf(buf, NumberOfMissionScripts);
	WriteSaveBuf(buf, NumberOfExclusiveMissionScripts);
	WriteSaveBuf(buf, runningScripts);
	for (pScript = pActiveScripts; pScript; pScript = pScript->GetNext()) {
#ifdef LCS_64
		WriteSaveBuf(buf, (uint32)0);
		WriteSaveBuf(buf, (uint32)0);
		for (uint32 j = 0; j < SAVED_SCRIPT_SIZE - 8; j++)
			WriteSaveBuf(buf, ((uint8 *)&pScript->m_nId)[j]);
#else
		for (uint32 j = 0; j < sizeof(CRunningScript); j++)
			WriteSaveBuf(buf, ((uint8 *)pScript)[j]);
#endif
	}
}

// Only the variables that the script lists as saved come back, the others become 0
bool
CTheScripts::LoadAllScripts(uint8 *buf, uint32 size)
{
	buf += SAVE_HEADER_SIZE;
	uint32 varSpace = *(uint32 *)buf;
	buf += sizeof(uint32);
	if (ScriptSpace[0] != buf[0] || ScriptSpace[4] != buf[4]) {
		return false;
	}
	for (uint32 i = 0; i < varSpace; i += 4) {
		if (i < 8 || GetSaveVarIndex(i) != -1)
			memcpy(&ScriptSpace[i], buf, 4);
		else
			memset(&ScriptSpace[i], 0, 4);
		buf += 4;
	}
	return true;
}

void
CTheScripts::ClearSpaceForMissionEntity(const CVector &pos, CEntity *pEntity, CRunningScript *script)
{
	static CColPoint aTempColPoints[32];
	CEntity *aEntities[16];
	CColPoint aLinePoints[4];
	float aLineDists[4];
	float radius = pEntity->GetBoundRadius();
	int16 entities = 0;
	CWorld::FindObjectsKindaColliding(pos, radius, false, &entities, 16, aEntities, false, true, true, false, false);
	if (entities <= 0)
		return;
	uint16 i;
	CEntity *pFound;
	for (i = 0; i < entities; i++) {
		pFound = aEntities[i];
		if (pFound != pEntity && pFound->GetType() == ENTITY_TYPE_PED && ((CPed *)pFound)->InVehicle())
			aEntities[i] = nil;
	}
	for (i = 0; i < entities; i++) {
		pFound = aEntities[i];
		if (pFound == pEntity || pFound == nil)
			continue;
		int32 cols;
		if (CModelInfo::GetModelInfo(pEntity->GetModelIndex())->GetColModel()->numLines > 0) {
			for (uint16 j = 0; j < 4; j++)
				aLineDists[j] = 1.0f;
			cols = CCollision::ProcessColModels(*pEntity, *pEntity->GetColModel(), *pFound, *pFound->GetColModel(),
				aTempColPoints, aLinePoints, aLineDists);
		} else
			cols = CCollision::ProcessColModels(
				*pEntity, *pEntity->GetColModel(), *pFound, *pFound->GetColModel(), aTempColPoints, nil, nil);
		if (cols <= 0)
			continue;
		switch (pFound->GetType()) {
		case ENTITY_TYPE_VEHICLE: {
			CVehicle *pVehicle = (CVehicle *)pFound;
			if (pVehicle->bIsLocked || !pVehicle->CanBeDeleted())
				break;
			if (pVehicle->pDriver) {
				CPopulation::RemovePed(pVehicle->pDriver);
				pVehicle->SetDriverPointer(nil);
			}
			for (int32 i = 0; i < pVehicle->m_nNumMaxPassengers; i++) {
				if (pVehicle->GetPassenger(i)) {
					CPopulation::RemovePed(pVehicle->GetPassenger(i));
					pVehicle->SetPassenger(i, nil);
				}
			}
			CCarCtrl::RemoveFromInterestingVehicleList(pVehicle);
			CWorld::Remove(pVehicle);
			delete pVehicle;
			break;
		}
		case ENTITY_TYPE_PED: {
			CPed *pPed = (CPed *)pFound;
			if (pPed->IsPlayer() || !pPed->CanBeDeleted())
				break;
			CPopulation::RemovePed(pPed);
			break;
		}
		default: break;
		}
	}
}

void
CTheScripts::HighlightImportantArea(uint32 id, float x1, float y1, float x2, float y2, float z)
{
	float infX, infY, supX, supY;
	if (x1 > x2) {
		infX = x2;
		supX = x1;
	} else {
		infX = x1;
		supX = x2;
	}
	if (y1 > y2) {
		infY = y2;
		supY = y1;
	} else {
		infY = y1;
		supY = y2;
	}
	CVector center;
	center.x = (infX + supX) * 0.5f;
	center.y = (infY + supY) * 0.5f;
	if (z == MAP_Z_NONE || z <= MAP_Z_LOW_LIMIT)
		z = CWorld::FindGroundZForCoord(center.x, center.y) + 2.0f;
	center.z = z;
	CShadows::RenderIndicatorShadow(id, 2, nil, &center, supX - center.x, 0.0f, 0.0f, center.y - supY, 0);
}

// name ours: an inline function gives other code
#define ADD_PED_TO_COLLECTIVE(id, ped) \
	if (!(ped)->IsPlayer() && (ped)->CharCreatedBy != MISSION_CHAR && (ped)->m_nPedType != PEDTYPE_COP) { \
		if (!CCollectives::GetInstance()->AddPed(id, ped)) \
			return false; \
	}

// Only peds that no mission uses, no player and no police. Stops when the collective is full
bool
CTheScripts::AddPedsInAreaToCollective(int32 id, float x, float y, float z, float radius, CRunningScript *script)
{
	int16 numFound;
	CEntity *pEntities[64];
	CWorld::FindObjectsInRange(
		CVector(x, y, z), radius, true, &numFound, 64, pEntities, false, true, true, false, false);
	for (uint32 i = 0; i < numFound; i++) {
		CEntity *pEntity = pEntities[i];
		switch (pEntity->GetType()) {
		case ENTITY_TYPE_VEHICLE: {
			CPed *pPed;
			CVehicle *pVehicle = (CVehicle *)pEntity;
			if (pVehicle->pDriver) {
				pPed = pVehicle->pDriver;
				ADD_PED_TO_COLLECTIVE(id, pPed);
			}
			for (uint32 j = 0; j < pVehicle->m_nNumMaxPassengers; j++) {
				if (pVehicle->GetPassenger(j)) {
					pPed = pVehicle->GetPassenger(j);
					ADD_PED_TO_COLLECTIVE(id, pPed);
				}
			}
			break;
		}
		case ENTITY_TYPE_PED: ADD_PED_TO_COLLECTIVE(id, (CPed *)pEntity); break;
		default: break;
		}
	}
	return true;
}

bool
CTheScripts::AddPedsInVehicleToCollective(int32 id, int32 vehicle, CRunningScript *script)
{
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(vehicle);
	CPed *pPed;
	if (pVehicle->pDriver) {
		pPed = pVehicle->pDriver;
		ADD_PED_TO_COLLECTIVE(id, pPed);
	}
	for (uint32 i = 0; i < pVehicle->m_nNumMaxPassengers; i++) {
		if (pVehicle->GetPassenger(i)) {
			pPed = pVehicle->GetPassenger(i);
			ADD_PED_TO_COLLECTIVE(id, pPed);
		}
	}
	return true;
}

bool
CTheScripts::IsPedStopped(CPed *pPed, CRunningScript *script)
{
	if (pPed->InVehicle() && pPed->m_pMyVehicle) {
		if (pPed->m_pMyVehicle->m_fDistanceTravelled <= CTimer::GetTimeStep() * 0.01f)
			return true;
	} else if ((pPed->m_nMoveState == PEDMOVE_NONE || pPed->m_nMoveState == PEDMOVE_STILL) &&
		pPed->m_nPedState != PED_FIGHT && !pPed->bIsInTheAir && !pPed->bIsLanding && pPed->bIsStanding &&
		pPed->m_vecAnimMoveDelta.x == 0.0f && pPed->m_vecAnimMoveDelta.y == 0.0f)
		return true;
	return false;
}

bool
CTheScripts::IsVehicleStopped(CVehicle *pVehicle, CRunningScript *script)
{
	return pVehicle->m_fDistanceTravelled <= CTimer::GetTimeStep() * 0.01f;
}

void
CTheScripts::RemoveThisPed(CPed *pPed)
{
	if (pPed == nil)
		return;
	if (pPed->InVehicle()) {
		if (pPed->m_pMyVehicle && pPed->m_pMyVehicle->pDriver == pPed) {
			pPed->m_pMyVehicle->SetStatus(STATUS_ABANDONED);
			if (pPed->m_pMyVehicle->m_nDoorLock == CARLOCK_LOCKED_INITIALLY)
				pPed->m_pMyVehicle->m_nDoorLock = CARLOCK_UNLOCKED;
			if (pPed->m_nPedType == PEDTYPE_COP && pPed->m_pMyVehicle->IsLawEnforcementVehicle())
				pPed->m_pMyVehicle->ChangeLawEnforcerState(false);
		}
		pPed->RemoveFromVehicle(PED_IDLE);
	}
	CWorld::RemoveReferencesToDeletedObject(pPed);
	if (!pPed->GetIsStatic())
		pPed->RemoveFromMovingList();
	delete pPed;
}

void
CTheScripts::CleanUpThisPed(CPed *pPed, bool bKeepPath, CRunningScript *script)
{
	if (pPed == nil)
		return;
	if (pPed->CharCreatedBy != MISSION_CHAR)
		return;
	pPed->SetCharCreatedBy(RANDOM_CHAR);
	if (pPed->m_nPedType == PEDTYPE_PROSTITUTE)
		pPed->m_objectiveTimer = CTimer::GetTimeInMilliseconds() + 30000;
	if (pPed->InVehicle() && pPed->m_pMyVehicle) {
		if (pPed == pPed->m_pMyVehicle->pDriver) {
			if (pPed->m_pMyVehicle->m_vehType == VEHICLE_TYPE_CAR) {
				CCarCtrl::JoinCarWithRoadSystem(pPed->m_pMyVehicle);
				pPed->m_pMyVehicle->GetAutoPilot()->SetCarMission(MISSION_CRUISE);
			}
		} else if (pPed->m_pMyVehicle->m_vehType == VEHICLE_TYPE_CAR) {
			if ((pPed->m_fHealth < 1.0f && !pPed->IsPedHeadAbovePos(-0.3f)) || pPed->bBodyPartJustCameOff) {
				pPed->SetObjective(OBJECTIVE_LEAVE_CAR_AND_DIE, pPed->m_pMyVehicle);
				pPed->bWanderPathAfterExitingCar = false;
			} else {
				pPed->SetObjective(OBJECTIVE_LEAVE_CAR, pPed->m_pMyVehicle);
				pPed->bWanderPathAfterExitingCar = true;
			}
		}
	}
	bool flees = false;
	PedState state = PED_NONE;
	eMoveState ms = PEDMOVE_NONE;
	if (pPed->GetPedState() == PED_FLEE_POS || pPed->GetPedState() == PED_FLEE_ENTITY) {
		ms = pPed->m_nMoveState;
		state = pPed->GetPedState();
		flees = true;
	}
	if (!pPed->bAttacksPlayerNearCops)
		pPed->ClearObjective();
	pPed->SetWaitState(WAITSTATE_FALSE, nil, false);
	pPed->SetRespondsToThreats(true);
	pPed->bScriptObjectiveCompleted = false;
	pPed->bKindaStayInSamePlace = false;
	pPed->ClearLeader();
	pPed->bNeverEverTargetThisPed = false;
	pPed->m_fMaxHealth = 100.0f;
	pPed->m_fHealth = 100.0f;
	if (pPed->IsPedInControl() && !bKeepPath)
		pPed->SetWanderPath(CGeneral::GetRandomNumber() & 7);
	if (flees) {
		pPed->SetPedState(state);
		pPed->SetMoveState(ms);
	}
}

void
CTheScripts::CleanUpThisVehicle(CVehicle *pVehicle)
{
	if (pVehicle == nil)
		return;
	if (pVehicle->VehicleCreatedBy != MISSION_VEHICLE)
		return;
	pVehicle->bIsLocked = false;
	CCarCtrl::RemoveFromInterestingVehicleList(pVehicle);
	pVehicle->VehicleCreatedBy = RANDOM_VEHICLE;
	++CCarCtrl::NumRandomCars;
	--CCarCtrl::NumMissionCars;
}

void
CTheScripts::CleanUpThisObject(CObject *pObject)
{
	if (pObject == nil)
		return;
	if (pObject->ObjectCreatedBy != MISSION_OBJECT)
		return;
	pObject->ObjectCreatedBy = TEMP_OBJECT;
	pObject->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 20000000;
	pObject->m_nRefModelIndex = -1;
	pObject->bUseVehicleColours = false;
	++CObject::nNoTempObjects;
}

void
CTheScripts::ReadObjectNamesFromScript(CRunningScript *script)
{
	uint32 ip = GetSizeOfVariableSpace();
	ip += 8;
	NumSavedVars = Read4BytesFromScript(&ip);
	SavedVarIndices = (uint16 *)&ScriptSpace[ip];
	ip += NumSavedVars * sizeof(uint16);
	NumberOfUsedObjects = Read2BytesFromScript(&ip);
	ip += 2;
	for (uint16 i = 0; i < NumberOfUsedObjects; i++) {
		for (uint16 j = 0; j < USED_OBJECT_NAME_LENGTH; j++) {
			char c = Read1ByteFromScript(&ip);
			UsedObjectArray[i].name[j] = c;
		}
		UsedObjectArray[i].index = 0;
	}
}

void
CTheScripts::UpdateObjectIndices(CRunningScript *script)
{
	for (uint16 i = 1; i < NumberOfUsedObjects; i++) {
		UsedObjectArray[i].index = -1;
		CModelInfo::GetModelInfo(UsedObjectArray[i].name, (int *)&UsedObjectArray[i].index);
	}
}

void
CTheScripts::ReadMultiScriptFileOffsetsFromScript()
{
	uint32 ip = GetSizeOfVariableSpace();
	ip += 3;
	ip = Read4BytesFromScript(&ip);
	ip += 8;
	FirstMissionVar = Read2BytesFromScript(&ip);
	NumMissionVars = Read2BytesFromScript(&ip);
	LargestMissionScriptSize = Read4BytesFromScript(&ip);
	NumberOfMissionScripts = Read2BytesFromScript(&ip);
	NumberOfExclusiveMissionScripts = Read2BytesFromScript(&ip);
	for (uint16 i = 0; i < NumberOfMissionScripts; i++)
		MultiScriptArray[i] = Read4BytesFromScript(&ip);
}

bool
CRunningScript::ThisIsAValidRandomCop(uint32 mi, int cop, int swat, int fbi, int army, int miami)
{
	switch (mi) {
	case MI_COP:
	case 119:
		if (cop)
			return true;
		break;
	case MI_SWAT:
		if (swat)
			return true;
		break;
	case MI_FBI:
		if (fbi)
			return true;
		break;
	case MI_ARMY:
		if (army)
			return true;
		break;
	case 117:
	case 118:
		if (miami)
			return true;
		break;
	}
	return false;
}

bool
CRunningScript::ThisIsAValidRandomPed(uint32 pedtype, int civ, int gang, int criminal)
{
	switch (pedtype) {
	case PEDTYPE_CIVMALE:
	case PEDTYPE_CIVFEMALE:
		if (civ)
			return true;
		break;
	case PEDTYPE_GANG1:
	case PEDTYPE_GANG2:
	case PEDTYPE_GANG3:
	case PEDTYPE_GANG4:
	case PEDTYPE_GANG5:
	case PEDTYPE_GANG6:
	case PEDTYPE_GANG7:
	case PEDTYPE_GANG8:
	case PEDTYPE_GANG9:
		if (gang)
			return true;
		break;
	case PEDTYPE_CRIMINAL:
	case PEDTYPE_PROSTITUTE:
		if (criminal)
			return true;
		break;
	}
	return false;
}

//@@1000
// Like CPed::IsPedInControl, but with the driving and dying states taken out one by one, name ours

// 0x25B6C8, name ours: distances of a point to the four edges of the screen (left, right, bottom, top); false and zeros
// if it is not on the screen or something is between it and the camera
bool
CRunningScript::GetDistancesToScreenEdges(const CVector &pos, float *left, float *right, float *bottom, float *top)
{
	CColPoint point;
	CVector screen, unused;
	float w, h;
	CEntity *pEntity;
	*left = 0.0f;
	*right = 0.0f;
	*bottom = 0.0f;
	*top = 0.0f;
	if (CSprite::CalcScreenCoors(pos, &screen, &w, &h, false) && screen.x > 0.01f * DEFAULT_SCREEN_WIDTH &&
		screen.x < 0.99f * DEFAULT_SCREEN_WIDTH && screen.y > 0.01f * DEFAULT_SCREEN_HEIGHT &&
		screen.y < 0.99f * DEFAULT_SCREEN_HEIGHT) {
		*left = screen.x;
		*right = DEFAULT_SCREEN_WIDTH - screen.x;
		*bottom = DEFAULT_SCREEN_HEIGHT - screen.y;
		*top = screen.y;
		if (!CWorld::ProcessLineOfSight(TheCamera.GetPosition() + 2.0f * TheCamera.GetForward(), pos, point, pEntity,
				true, true, true, true, true, true, false, false, false))
			return true;
	}
	return false;
}

bool
CMissionCleanup::Contains(int32 id, uint8 type) // new, name ours: the destructor of CPed asks
{
	cleanup_entity_struct *entity = m_sEntities;
	for (uint16 i = 0; i < MAX_CLEANUP; i++, entity++)
		if (entity->type == type && entity->id == id)
			return true;
	return false;
}
