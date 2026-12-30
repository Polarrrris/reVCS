// Small classes that CarCtrl.cpp needs. Only the members used there; to be moved to own headers when their files are
// written
#pragma once
#include "vehicle.h"
#include "streaming.h"
#include "roadblocks.h"
#include "cranes.h"
#include "cargen.h"
#include "curves.h"
#include "gangs.h"
inline bool
CGangs::HaveGangModelsLoaded(int32 gang)
{
	CGangInfo *info = &Gang[gang];
	return CStreaming::HasModelLoaded(info->m_nPedModel1MI) && CStreaming::HasModelLoaded(info->m_nPedModel2MI);
}
CEntity *FindPlayerEntity();
extern bool gbEmergencyVehiclesEnabled;
class CIniFile {
public:
	static float PedNumberMultiplier, CarNumberMultiplier;
}; // 0x3D9214, name as in Vice City
bool CanGenerateRandomCar(const CVector &position); // 0x43C938, not in the tables: name ours, always true
void SetMaxAmbientCars(int32 number); // 0x43C948, name of the Lua binding, the only caller
void SetScriptControlsMpCarLimit(bool on); // 0x43C958, likewise
bool MayUseDisabledRoads(CVehicle *pVehicle); // 0x4300E0, name ours
