// CProjectileInfo: thrown grenades and rockets on their way
#pragma once
#include "ped.h"
#include "projectile.h"
#define NUM_PROJECTILES 32
class CProjectileInfo;
// in front of the class: the original reads the members with lwl/lwr (alignment of an incomplete class)
extern CProjectileInfo gaProjectileInfo[NUM_PROJECTILES];
class CProjectileInfo {
public: // size 0x30 ok
	eWeaponType m_eWeaponType; // 0x00 ok
	CEntity *m_pSource; // 0x04 ok
	uint32 m_nExplosionTime; // 0x08 ok
	bool m_bInUse;  // 0x0C ok
	CVector m_vecPos; // 0x10 ok
	bool m_bQuadDamage;  // 0x20 ok, last argument of CExplosion::AddExplosion for grenades
	// 0x24 ok, -1: thrown in the game itself; RemoveDetonatorProjectiles(int32) compares it, name ours
	int32 m_nPlayerId;
	static CProjectile *ms_apProjectile[NUM_PROJECTILES];
	static void Initialise();
	static void Shutdown();
	static CProjectileInfo *GetProjectileInfo(int32);
	static int8 AddProjectile(CEntity *, eWeaponType, CVector, float, bool);
	static int8 CreateProjectile(
		eWeaponType, CEntity *, CMatrix &, CVector &, bool, uint32, float, uint8, bool, bool, int32);
	static void RemoveDetonatorProjectiles(int32);
	static void RemoveProjectile(int32 id, bool explode); // new in VCS
	static void RemoveProjectile(CProjectileInfo *, CProjectile *, bool explode);
	static void RemoveNotAdd(CEntity *, eWeaponType, CVector);
	static void Update();
	static void RemoveAllProjectiles();
	static bool RemoveIfThisIsAProjectile(CObject *, bool explode = false); // the second parameter is new in VCS
	// 0x180568, new: from one position to another
	static int8 AddProjectile(CEntity *source, eWeaponType type, CVector from, CVector to, float speed, bool value);
};
