// Weapon types, CWeaponInfo and CWeapon
#pragma once
#include "vector.h"
#include "collision.h"
#include "animation.h"
class CEntity;
class CPhysical;
class CVehicle;
class CPed;
// numbers checked in WeaponCheat1 to 3, IsType2Handed, WeaponForModel, InflictDamage; three new types: 14, 15 and 38
enum eWeaponType {
	WEAPONTYPE_UNARMED,
	WEAPONTYPE_BRASSKNUCKLE,
	WEAPONTYPE_SCREWDRIVER,
	WEAPONTYPE_GOLFCLUB,
	WEAPONTYPE_NIGHTSTICK,
	WEAPONTYPE_KNIFE,
	WEAPONTYPE_BASEBALLBAT,
	WEAPONTYPE_HAMMER,
	WEAPONTYPE_CLEAVER,
	WEAPONTYPE_MACHETE,
	WEAPONTYPE_KATANA,
	WEAPONTYPE_CHAINSAW,
	WEAPONTYPE_GRENADE,
	WEAPONTYPE_DETONATOR_GRENADE,
	WEAPONTYPE_LANDMINE,
	WEAPONTYPE_NAVALMINE,
	WEAPONTYPE_TEARGAS,
	WEAPONTYPE_MOLOTOV,
	WEAPONTYPE_ROCKET,
	WEAPONTYPE_COLT45,
	WEAPONTYPE_PYTHON,
	WEAPONTYPE_SHOTGUN,
	WEAPONTYPE_SPAS12_SHOTGUN,
	WEAPONTYPE_STUBBY_SHOTGUN,
	WEAPONTYPE_TEC9,
	WEAPONTYPE_UZI,
	WEAPONTYPE_SILENCED_INGRAM,
	WEAPONTYPE_MP5,
	WEAPONTYPE_M4,
	WEAPONTYPE_RUGER,
	WEAPONTYPE_SNIPERRIFLE,
	WEAPONTYPE_LASERSCOPE,
	WEAPONTYPE_ROCKETLAUNCHER,
	WEAPONTYPE_FLAMETHROWER,
	WEAPONTYPE_M60,
	WEAPONTYPE_MINIGUN,
	WEAPONTYPE_DETONATOR,
	WEAPONTYPE_HELICANNON,
	WEAPONTYPE_BINOCULARS,
	WEAPONTYPE_CAMERA,
	WEAPONTYPE_TOTALWEAPONS = 40,
	WEAPONTYPE_HEALTH = 40,
	WEAPONTYPE_ARMOUR,
	WEAPONTYPE_RAMMEDBYCAR,
	WEAPONTYPE_RUNOVERBYCAR,
	WEAPONTYPE_EXPLOSION,
	WEAPONTYPE_UZI_DRIVEBY,
	WEAPONTYPE_DROWNING,
	WEAPONTYPE_FALL,
	WEAPONTYPE_UNIDENTIFIED,
	WEAPONTYPE_ANYMELEE,
	WEAPONTYPE_ANYWEAPON,
	WEAPONTYPE_NECK_SNAP =
		53 // new, name ours: the kill of a move that ends in SPECIALMOVE_DIE (CStats::AnotherNeckSnap)
};
enum {
	WEAPONSLOT_UNARMED,
	WEAPONSLOT_MELEE,
	WEAPONSLOT_PROJECTILE,
	WEAPONSLOT_HANDGUN,
	WEAPONSLOT_SHOTGUN,
	WEAPONSLOT_SUBMACHINEGUN,
	WEAPONSLOT_RIFLE,
	WEAPONSLOT_HEAVY,
	WEAPONSLOT_SNIPER,
	WEAPONSLOT_OTHER,
	TOTAL_WEAPON_SLOTS
};
enum eWeaponFire {
	WEAPON_FIRE_MELEE,
	WEAPON_FIRE_INSTANT_HIT,
	WEAPON_FIRE_PROJECTILE,
	WEAPON_FIRE_AREA_EFFECT,
	WEAPON_FIRE_CAMERA
};
enum eWeaponState {
	WEAPONSTATE_READY,
	WEAPONSTATE_FIRING,
	WEAPONSTATE_RELOADING,
	WEAPONSTATE_OUT_OF_AMMO,
	WEAPONSTATE_MELEE_MADECONTACT
};
enum {
	WEAPONFLAG_USE_GRAVITY = 1,
	WEAPONFLAG_SLOWS_DOWN = 1 << 1,
	WEAPONFLAG_DISSIPATES = 1 << 2,
	WEAPONFLAG_RAND_SPEED = 1 << 3,
	WEAPONFLAG_EXPANDS = 1 << 4,
	WEAPONFLAG_EXPLODES = 1 << 5,
	WEAPONFLAG_CANAIM = 1 << 6,
	WEAPONFLAG_CANAIM_WITHARM = 1 << 7,
	WEAPONFLAG_1ST_PERSON = 1 << 8,
	WEAPONFLAG_HEAVY = 1 << 9,
	WEAPONFLAG_THROW = 1 << 10,
	WEAPONFLAG_RELOAD_LOOP2START = 1 << 11,
	WEAPONFLAG_USE_2ND = 1 << 12,
	WEAPONFLAG_GROUND_2ND = 1 << 13,
	WEAPONFLAG_FINISH_3RD = 1 << 14,
	WEAPONFLAG_RELOAD = 1 << 15,
	WEAPONFLAG_FIGHTMODE = 1 << 16,
	WEAPONFLAG_CROUCHFIRE = 1 << 17,
	WEAPONFLAG_COP3_RD = 1 << 18,
	WEAPONFLAG_GROUND_3RD = 1 << 19,
	WEAPONFLAG_PARTIALATTACK = 1 << 20,
	WEAPONFLAG_ANIMDETONATE = 1 << 21
};
// size 0x70 ok; the flags are the first member in VCS, so 0x04 to 0x28 are 4 bytes further than in LCS
class CWeaponInfo {
public:
	uint32 m_Flags;   // 0x00 ok (IsFlagSet 0x476098)
	eWeaponFire m_eWeaponFire; // 0x04 ok
	float m_fRange;   // 0x08 ok
	uint32 m_nFiringRate;  // 0x0C ok
	uint32 m_nReload;  // 0x10 ok
	int32 m_nAmountofAmmunition; // 0x14 ok
	int32 m_nDamage;  // 0x18 ok, signed in FightStrike
	float m_fSpeed;   // 0x1C ok
	float m_fRadius;  // 0x20 ok
	float m_fLifespan;  // 0x24
	float m_fSpread;  // 0x28 ok
	CVector m_vecFireOffset; // 0x30
	CVector GetFireOffset() { return m_vecFireOffset; } // by value: CWeapon::FireInstantHitFromCar, name ours
	// read before the next argument is computed: CWeapon::FireInstantHitFromCar, name ours
	float GetRange() { return m_fRange; }
	// the same: the calls of TestSphereAgainstWorld in CWeapon::FireMelee, name ours
	float GetRadius() { return m_fRadius; }
	AssocGroupId m_AnimToPlay; // 0x40
	float m_fAnimLoopStart;  // 0x44
	float m_fAnimLoopEnd;  // 0x48
	float m_fAnimFrameFire;  // 0x4C
	float m_fAnim2LoopStart; // 0x50
	float m_fAnim2LoopEnd;  // 0x54
	float m_fAnim2FrameFire; // 0x58
	float m_fAnimBreakout;  // 0x5C
	int32 m_nModelId;  // 0x60 ok
	int32 m_nModel2Id;  // 0x64 ok
	uint32 m_nWeaponSlot;  // 0x68 ok
	uint32 unk_6C;   // 0x6C, no use found
	static int32 ms_aMaxAmmoForWeapon[];
	static uint16 ms_aReloadSampleTime[]; // 0x39A758 ok
	static CWeaponInfo *GetWeaponInfo(eWeaponType weaponType);
	bool CanAimWithArm() { return ((uint64)m_Flags >> 7) & 1; } // name ours; lbu + dsrl in all ten places
	// name ours: read into a register before the following calls, separate comparisons (SetPointGunAt, PlayHitSound)
	AssocGroupId GetAnimToPlay() const { return m_AnimToPlay; }
	// inline, name as in Vice City
	static bool IsWeaponSlotAmmoMergeable(int32 slot)
	{
		return slot == WEAPONSLOT_SHOTGUN || slot == WEAPONSLOT_SUBMACHINEGUN || slot == WEAPONSLOT_RIFLE;
	}
	bool IsFlagSet(uint32 flag) const; // inline, defined after CPed (ped.h): the helpers of CPed call it out of line
};
struct CWeaponTables {
	void *unk_0;
	CWeaponInfo *info;
}; // names ours
extern CWeaponTables *gpWeaponTables;
#define WEAPONBIT(name) ((uint64)1 << WEAPONTYPE_##name) // for the result of CPed::GetWeaponBit
class CWeapon {
public: // size 0x1C ok
	int32 m_nCommentCounter; // 0x00: counter for the comments while firing (FireInstantHit)
	eWeaponType m_eWeaponType; // 0x04 ok
	eWeaponState m_eWeaponState; // 0x08 ok
	int32 m_nAmmoInClip;  // 0x0C ok
	int32 m_nAmmoTotal;  // 0x10 ok
	uint32 m_nTimer;  // 0x14 ok
	bool m_bAddRotOffset;  // 0x18 ok (LCS: 0x00)
	static bool bPhotographHasBeenTaken;
	CWeapon() { SetAddRotOffset(false); }
	~CWeapon() {} // the loop over m_weapons in ~CPed
	CWeapon(eWeaponType type, int32 ammo);
	void SetAddRotOffset(bool set); // name ours
	CWeaponInfo *GetInfo() { return CWeaponInfo::GetWeaponInfo(m_eWeaponType); }
	static void InitialiseWeapons();
	static void UpdateWeapons();
	void Initialise(eWeaponType type, int32 ammo);
	void Shutdown();
	bool Fire(CEntity *shooter, CVector *fireSource);
	static void RemovePlayersRemoteDetonatorForThisVehicle(CEntity *vehicle);
	bool FireFromCar(CVehicle *shooter, bool left, bool right);
	bool FireMelee(CEntity *shooter, CVector &fireSource);
	// 0x2C3E48; vehicle: only the people in this vehicle are tested, along the line pSource to pTarget (names ours)
	bool FireInstantHit(
		CEntity *shooter, CVector *fireSource, CVehicle *vehicle = nil, CVector *pTarget = nil, CVector *pSource = nil);
	bool CheckForWaterHit(CVector source, CVector target, CColPoint *point, bool hit); // 0x2C3CE8, new, name ours
	static void AddGunFlashBigGuns(CVector start, CVector end); // no this in LCS
	static void AddGunshell(CEntity *shooter, const CVector &source, const CVector2D &direction, float size);
	void DoBulletImpact(CEntity *shooter, CEntity *victim, CVector *source, CVector *target, CColPoint *point,
		CVector2D ahead, bool hitWater);
	static void DoShotgunFire(
		eWeaponType type, float range, CEntity *shooter, CVector &fireSource, bool unk, CVector *target);
	bool FireShotgun(CEntity *shooter, CVector *fireSource);
	bool FireProjectile(CEntity *shooter, CVector *fireSource, float power);
	static void GenerateFlameThrowerParticles(CVector pos, CVector dir);
	bool FireAreaEffect(CEntity *shooter, CVector *fireSource);
	bool LaserScopeDot(CVector *pOutPos, float *pOutSize);
	bool FireSniper(CEntity *shooter);
	bool TakePhotograph(CEntity *shooter);
	bool FireM16_1stPerson(CEntity *shooter);
	bool FireInstantHitFromCar(CVehicle *shooter, bool left, bool right);
	static void DoDoomAiming(CEntity *shooter, CVector *source, CVector *target);
	static void DoTankDoomAiming(CEntity *shooter, CEntity *driver, CVector *source, CVector *target);
	static void DoDriveByAutoAiming(CEntity *driver, CVehicle *vehicle, CVector *source, CVector *target);
	void Reload();
	void Update(int32 audioEntity, CPed *pedToAdjustSound);
	uint32 GetWeaponType() { return m_eWeaponType; } // accessor: comparisons with adjacent numbers stay separate
	// name ours: with the enum the address of the weapon is not worked out again for every use (CDarkel::StartFrenzy)
	int32 GetType() { return m_eWeaponType; }
	// accessors, names ours: comparisons stay separate, value is read before the calls of the same expression
	eWeaponState GetWeaponState() { return m_eWeaponState; }
	bool IsTypeMelee();
	bool IsTypeGun(); // 0x2CEB08, name ours: 19 to 35
	bool IsType2Handed();
	static void MakePedsJumpAtShot(CPhysical *shooter, CVector *source, CVector *target);
	static void BlowUpExplosiveThings(CEntity *thing);
	bool HasWeaponAmmoToBeUsed();
	static void CheckForShootingVehicleOccupant(
		CEntity **victim, CColPoint *point, eWeaponType weapon, const CVector &source, const CVector &target);
	static bool ProcessLineOfSight(const CVector &point1, const CVector &point2, CColPoint &point, CEntity *&entity,
		eWeaponType type, CEntity *shooter, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects,
		bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects, bool unk);
	static bool IsShotgun(int weapon)
	{
		return weapon == WEAPONTYPE_SHOTGUN || weapon == WEAPONTYPE_SPAS12_SHOTGUN ||
			weapon == WEAPONTYPE_STUBBY_SHOTGUN;
	}
	int32 GetAmmoTotal() { return m_nAmmoTotal; }
	void SetAmmoTotal(int32 ammo) { m_nAmmoTotal = ammo; } // name ours
	void SetAmmoInClip(int32 ammo) { m_nAmmoInClip = ammo; } // name ours
	void SetWeaponType(eWeaponType type) { m_eWeaponType = type; } // name ours
	void SetWeaponState(eWeaponState state) { m_eWeaponState = state; } // name ours
};
void FireOneInstantHitRound(CVector *source, CVector *target, int32 damage);

inline void
CWeapon::SetAddRotOffset(bool set)
{
	m_bAddRotOffset = set;
} // 0x1F1A78
extern const CVector aStrikeWeaponOffset[WEAPONTYPE_TOTALWEAPONS];
void SetWeaponTables(CWeaponTables *tables);
