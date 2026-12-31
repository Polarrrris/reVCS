// CGangs
#pragma once
#include "types.h"
#include "zones.h"
#include "pedtype.h"
#include "streaming.h"
class CGangInfo {
public: // size 0x1C ok
	int32 m_nVehicleMI; // 0x00 ok
	int32 m_nPedModel1MI, m_nPedModel2MI; // 0x04 ok
	int8 m_nPedModelOverride; // 0x0C ok
	int8 m_nAccuracy; // 0x0D new, 60 at first, 0 to 100 (command 0x4FC)
	int8 m_nDropWeaponChance; // 0x0E new, 100 at first, percentage (command 0x547)
	int32 m_Weapon1, m_Weapon2; // 0x10 ok
	uint16 m_nMaxNearRadius, m_nMaxNear; // 0x18 new, not set by the constructor (command 0x4FF)
	CGangInfo();
};
class CGangs {
public:
	static void Initialise();
	static CGangInfo Gang[NUM_GANGS];
	static bool GangAttackWithCops[NUM_GANGS];
	static bool HaveGangModelsLoaded(int32 gang);
	static CGangInfo *GetGangInfo(int32 gang) { return Gang + gang; }
	static int32 ChooseGangPedModel(int16 gang);
	static void SetGangPedModels(int16 gang, int32 mi1, int32 mi2);
	static void SetGangVehicleModel(int16 gang, int32 mi);
	static void SetGangWeapons(int16 gang, int32 weapon1, int32 weapon2);
	static void SetAccuracy(int16 gang, uint8 value); // 0x365A20, new, names ours
	static void SetDropWeaponChance(int16 gang, float value); // 0x365A60, new
	static void SetMaxNear(int16 gang, uint16 value1, uint16 value2); // 0x365B18, new
	static bool GetWillAttackPlayerWithCops(ePedType type);
	static void SetWillAttackPlayerWithCops(ePedType type, bool will);
	static int32 GetGangVehicleModel(int32 gang) { return Gang[gang].m_nVehicleMI; }
	static int32 GetGangWeapon1(int32 gang) { return Gang[gang].m_Weapon1; }
	static int32 GetGangWeapon2(int32 gang) { return Gang[gang].m_Weapon2; }
	static int32 GetGangPedModel1(int32 gang) { return Gang[gang].m_nPedModel1MI; }
	static int32 GetGangPedModel2(int32 gang) { return Gang[gang].m_nPedModel2MI; }
};
inline bool
CGangs::HaveGangModelsLoaded(int32 gang)
{
	CGangInfo *info = &Gang[gang];
	return CStreaming::HasModelLoaded(info->m_nPedModel1MI) && CStreaming::HasModelLoaded(info->m_nPedModel2MI);
}
