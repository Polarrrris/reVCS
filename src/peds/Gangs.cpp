// Gangs.cpp
#include "gangs.h"
#include "general.h"
#include "weapon.h"

CGangInfo CGangs::Gang[NUM_GANGS];
bool CGangs::GangAttackWithCops[NUM_GANGS] = { false };

void
CGangs::SetWillAttackPlayerWithCops(ePedType type, bool will)
{
	if (type >= PEDTYPE_GANG1 && type <= PEDTYPE_GANG9)
		GangAttackWithCops[type - PEDTYPE_GANG1] = will;
}

bool
CGangs::GetWillAttackPlayerWithCops(ePedType type)
{
	if (type < PEDTYPE_GANG1 || type > PEDTYPE_GANG9)
		return false;
	return GangAttackWithCops[type - PEDTYPE_GANG1];
}

CGangInfo::CGangInfo()
	: m_nVehicleMI(-1), m_nPedModel1MI(-1), m_nPedModel2MI(-1), m_nPedModelOverride(-1), m_nAccuracy(60),
	  m_nDropWeaponChance(100), m_Weapon1(WEAPONTYPE_UNARMED), m_Weapon2(WEAPONTYPE_UNARMED)
{
}

void
CGangs::Initialise()
{
	SetGangPedModels(0, 91, 92);
	SetGangPedModels(1, 93, 94);
	SetGangPedModels(2, 95, 96);
	SetGangPedModels(3, 97, 98);
	SetGangPedModels(4, 99, 100);
	SetGangPedModels(5, 101, 102);
	SetGangPedModels(6, 103, 104);
	SetGangPedModels(7, 105, 106);
	SetGangPedModels(8, 107, 108);
	SetGangVehicleModel(0, 267);
	SetGangVehicleModel(1, 265);
	SetGangVehicleModel(2, 269);
	SetGangVehicleModel(3, 171);
	SetGangVehicleModel(4, 174);
	SetGangVehicleModel(5, 231);
	SetGangVehicleModel(6, 171);
	SetGangVehicleModel(7, 184);
	SetGangVehicleModel(8, 171);
}

void
CGangs::SetGangVehicleModel(int16 gang, int32 mi)
{
	GetGangInfo(gang)->m_nVehicleMI = mi;
}

void
CGangs::SetGangPedModels(int16 gang, int32 mi1, int32 mi2)
{
	GetGangInfo(gang)->m_nPedModel1MI = mi1;
	GetGangInfo(gang)->m_nPedModel2MI = mi2;
}

void
CGangs::SetGangWeapons(int16 gang, int32 weapon1, int32 weapon2)
{
	CGangInfo *info = GetGangInfo(gang);
	info->m_Weapon1 = weapon1;
	info->m_Weapon2 = weapon2;
}

void
CGangs::SetAccuracy(int16 gang, uint8 value)
{
	GetGangInfo(gang)->m_nAccuracy = MinV2(value, 100);
}

void
CGangs::SetDropWeaponChance(int16 gang, float value)
{
	GetGangInfo(gang)->m_nDropWeaponChance = value * 100.0f;
}

int32
CGangs::ChooseGangPedModel(int16 gang)
{
	CGangInfo *info = GetGangInfo(gang);
	if (info->m_nPedModelOverride == -1 && CGeneral::GetRandomNumberInRange(0, 2) != 0)
		return info->m_nPedModel2MI;
	else
		return info->m_nPedModel1MI;
}

void
CGangs::SetMaxNear(int16 gang, uint16 value1, uint16 value2)
{
	CGangInfo *info = GetGangInfo(gang);
	info->m_nMaxNearRadius = value1;
	info->m_nMaxNear = value2;
}
