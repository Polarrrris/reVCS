// What the files with the script commands (Commands*.cpp) have in common
#ifndef _COMMANDS_H
#define _COMMANDS_H
#include "navarrow.h"
#include "3dmarkers.h"
#include "animation.h"
#include "audiomanager.h"
#include "autopilot.h"
#include "bridge.h"
#include "bulletinfo.h"
#include "camera.h"
#include "carai.h"
#include "carctrl.h"
#include "cargen.h"
#include "clock.h"
#include "collision.h"
#include "colstore.h"
#include "coronas.h"
#include "cranes.h"
#include "credits.h"
#include "damagemanager.h"
#include "darkel.h"
#include "debug.h"
#include "dmaudio.h"
#include "entityext.h"
#include "explosion.h"
#include "filemgr.h"
#include "fire.h"
#include "frontend.h"
#include "game.h"
#include "gamelogic.h"
#include "gangs.h"
#include "garages.h"
#include "general.h"
#include "genericgamestorage.h"
#include "glass.h"
#include "handling.h"
#include "heap.h"
#include "hud.h"
#include "math_vu.h"
#include "memorycard.h"
#include "messages.h"
#include "modelindices.h"
#include "modelinfo.h"
#include "musicmanager.h"
#include "object.h"
#include "onscreentimer.h"
#include "pad.h"
#include "particle.h"
#include "particleobject.h"
#include "pathfind.h"
#include "pedattractor.h"
#include "ped.h"
#include "pedtype.h"
#include "phones.h"
#include "pickups.h"
#include "playerinfo.h"
#include "pointlights.h"
#include "pools.h"
#include "population.h"
#include "radar.h"
#include "remote.h"
#include "render.h"
#include "restart.h"
#include "roadblocks.h"
#include "routenode.h"
#include "rubbish.h"
#include "scriptcommands.h"
#include "script.h"
#include "collective.h"
#include "shadows.h"
#include "specialfx.h"
#include "statlines.h"
#include "stats.h"
#include "streaming.h"
#include "text.h"
#include "timecycle.h"
#include "timer.h"
#include "usertracks.h"
#include "heli.h"
#include "plane.h"
#include "newvehicles.h"
#include "vehicle.h"
#include "visibility.h"
#include "wanted.h"
#include "waterlevel.h"
#include "weapon.h"
#include "weather.h"
#include "world.h"
#include "worldstream.h"
#include "zones.h"
#include "ropes.h"

#define PICKUP_PLACEMENT_OFFSET 0.5f
#define PED_FIND_Z_OFFSET 5.0f
#define COP_PED_FIND_Z_OFFSET 10.0f
#define GAME_SPEED_TO_METERS_PER_SECOND 50.0f
#define METERS_PER_SECOND_TO_GAME_SPEED 0.02f
#define PED_FEET_OFFSET 1.04f	// from the middle of a ped to its feet, name ours
#define FEET_IN_METER 3.3333333f

// Models of the peds with a class of their own, numbers of VCS, names ours
enum { PEDMODEL_COP = 8, PEDMODEL_SWAT = 9, PEDMODEL_FBI = 10, PEDMODEL_ARMY = 11, PEDMODEL_MEDIC = 12, PEDMODEL_FIREMAN = 13, PEDMODEL_MALE01 = 14, PEDMODEL_COP2 = 119 };
enum { VEHMODEL_PREDATOR = 219 };

enum { ASSOC_SCRIPTED = 0x40000 };	// flag of CAnimBlendAssociation, name ours: played by the script
bool IsVehicleNilOrWrecked(CVehicle *pVehicle);	// 0x3D0370, name ours
void SetCarCoordinates(CRunningScript *script, CVehicle *pVehicle, float x, float y, float z, bool bDontAddHeight);	// 0x3D0C80, name ours
void InitMissionChar(CPed *pPed);	// 0x412088, name ours
void SetCharCoordinates(CRunningScript *script, CPed *pPed, float x, float y, float z, const char *scriptName, bool bDontAddHeight);	// 0x4126B0, name ours

extern int16 nThreatReactionRangeMultiplier, nEnterCarRangeMultiplier;
extern int32 gIslands[2];
extern CPad Pads[2];
extern CVector vecHunterGunPos;
extern uint8 unk_3D8BA3 PC_NAME("_ZN12CMenuManager10unk_3d8ba3E"), unk_3D8BA4 PC_NAME("gbMenuActive");
extern CVector vecUnk_3DBBF0;
extern int32 unk_3CF0EC;
extern bool gDeveloperFlag;
extern bool gbEmergencyVehiclesEnabled;

class CSetPieces { public: static void AddOne(uint8 type, CVector2D areaMin, CVector2D areaMax, CVector2D spawnCar1, CVector2D dirCar1, CVector2D spawnCar2, CVector2D dirCar2); };

inline void BeforeScriptFade() {}	// name ours
void LoadSplash(const char *name);
void RemoveAnimBlockReference(int32 block);
void LoadScriptAnimBlock(int32 block);
void RemoveScriptAnimBlock(int32 block);
void ClearMultiplayerSplashScreen();
bool IsPedPointerValid(CPed *ped);

// Height of a position from the script: a height of -100 or below -250 means "on the ground"; name ours
inline float GetGroundZ(float x, float y, float z)
{
	if(z == MAP_Z_NONE || z <= MAP_Z_LOW_LIMIT)
		z = CWorld::FindGroundZForCoord(x, y);
	return z;
}

inline CPlayerInfo *FindPlayerInfo() { return &CWorld::Players[CWorld::PlayerInFocus]; }	// name ours

// Like CPed::IsPedInControl, but with the driving and dying states taken out one by one, name ours
static inline bool IsPedFreeToAct_(CPed *pPed)
{
	if(pPed->m_nPedState >= 4 && pPed->m_nPedState != 36){
		if(pPed->m_nPedState < 40)
			return false;
	}
	if(pPed->m_nPedState >= 43){
		if(pPed->m_nPedState < 49)
			return false;
	}
	if(pPed->m_nPedState >= 52){
		if(pPed->m_nPedState < 66)
			return false;
	}
	return !pPed->bIsInTheAir && !pPed->bIsLanding && pPed->m_fHealth > 0.0f;
}
// name ours; an inline function in the original too (SetCharHeading)
inline CVehicle *GetVehicleOfPed(CPed *pPed)
{
	if(pPed->InVehicle())
		return pPed->m_pMyVehicle;
	return nil;
}
#endif
