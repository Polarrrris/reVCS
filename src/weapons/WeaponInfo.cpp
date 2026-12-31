// The table of the weapons
#include "formats.h"
#include "weapon.h"

extern CWeaponTables *gpWeaponTables;

// by weapon type, name ours: from the hand to the part that hits
extern const CVector aStrikeWeaponOffset[WEAPONTYPE_TOTALWEAPONS] = {
	// 0x7124F0
	CVector(0.0f, 0.0f, 0.0f), // unarmed
	CVector(0.0f, 0.01f, 0.0f), // brass knuckles
	CVector(0.0f, 0.1f, 0.0f), // screwdriver
	CVector(0.0f, 0.7f, 0.3f), // golf club
	CVector(0.0f, 0.5f, 0.2f), // nightstick
	CVector(0.0f, 0.1f, 0.0f), // knife
	CVector(0.0f, 0.5f, 0.2f), // baseball bat
	CVector(0.0f, 0.4f, 0.1f), // hammer
	CVector(0.0f, 0.4f, 0.2f), // cleaver
	CVector(0.0f, 0.4f, 0.2f), // machete
	CVector(0.0f, 0.6f, 0.3f), // katana
	CVector(0.0f, 0.8f, 0.3f), // chainsaw
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
	CVector(0.0f, 0.0f, 0.0f),
};

CWeaponTables *gpWeaponTables; // 0x3D9B48

// clang-format off
int32 CWeaponInfo::ms_aMaxAmmoForWeapon[WEAPONTYPE_TOTALWEAPONS] = {
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
};	// 0x48A4C0
uint16 CWeaponInfo::ms_aReloadSampleTime[WEAPONTYPE_TOTALWEAPONS] = {
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 250, 250, 150, 650, 150, 400, 400, 400, 400, 400, 250,
	423, 423, 400, 0, 300, 300, 0, 0, 0, 0
};	// 0x48A560
void
SetWeaponTables(CWeaponTables *tables)
{
	gpWeaponTables = tables;
} // 0x34F2E0

CWeaponInfo *
CWeaponInfo::GetWeaponInfo(eWeaponType weaponType) // 0x34F2F0
{
	return &gpWeaponTables->info[weaponType];
}
