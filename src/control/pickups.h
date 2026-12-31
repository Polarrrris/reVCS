// Member functions from the symbol table, return types as in Vice City (int32 where unknown)
#pragma once
#include "ped.h"
#include "rgba.h"
// VCS: the four mine types are gone, the later ones moved down
enum ePickupType {
	PICKUP_NONE = 0,
	PICKUP_IN_SHOP,
	PICKUP_ON_STREET,
	PICKUP_ONCE,
	PICKUP_ONCE_TIMEOUT,
	PICKUP_ONCE_TIMEOUT_SLOW,
	PICKUP_COLLECTABLE1,
	PICKUP_IN_SHOP_OUT_OF_STOCK,
	PICKUP_MONEY,
	PICKUP_FLOATINGPACKAGE,
	PICKUP_FLOATINGPACKAGE_FLOATING,
	PICKUP_ON_STREET_SLOW,
	PICKUP_ASSET_REVENUE,
	// 16, name ours: the quantity is the time in seconds
	PICKUP_PROPERTY_LOCKED,
	PICKUP_PROPERTY_FORSALE,
	PICKUP_15,
	PICKUP_ONCE_TIMEOUT_SECONDS,
	PICKUP_NUMOFTYPES
};
enum { NUMGENERALPICKUPS = 320, NUMPICKUPS = 336, NUMCOLLECTEDPICKUPS = 20, NUMPICKUPMESSAGES = 16 };
class CObject;
class CPickup {
public:
	CVector m_vecPos;
	uint8 unk_10[0x10];
	CObject *m_pObject; // 0x20
	CObject *m_pExtraObject; // 0x24
	class cNetPedStates *m_pNetStates; // 0x28, name ours: the briefcase of the network game, seen by the others
	uint32 m_nQuantity; // 0x2C
	uint32 m_nTimer; // 0x30
	uint16 m_eModelIndex; // 0x34
	uint16 m_nIndex; // 0x36
	uint8 m_eType;  // 0x38
	uint8 m_bRemoved; // 0x39
	uint32 m_bWasAmmoCollected : 1; // 0x3A
	uint32 m_bWasControlMessageShown : 1;
	uint8 unk_3B;  // 0x3B, cleared by CPickups::Init
	int8 m_nLastPickedUpBy; // 0x3C, name ours
	bool Update(CPlayerPed *player, CVehicle *vehicle, int32 playerId);
	bool HasPlayerPassedOverMe(float radius);
	bool PickupTheDamnPickup(CPlayerPed *player, CVehicle *vehicle, int32 playerId, uint8 unk, int16 modelIndex);
	void ExtractAmmoFromPickup(CPlayerPed *player);
	void GetRidOfObjects();
	void GiveUsAPickUpObject(CObject **object, CObject **extraObject, int32 handle, int32 extraHandle);
	void Remove()
	{
		GetRidOfObjects();
		m_bRemoved = true;
		m_eType = PICKUP_NONE;
	}
	bool IsFloatingPackage() { return m_eType >= PICKUP_FLOATINGPACKAGE && m_eType <= PICKUP_FLOATINGPACKAGE_FLOATING; }
}; // size 0x40 ok
struct tPickupMessage {
	RslV2 m_pos;
	eWeaponType m_weaponType; // 0x08
	RslV2 m_dist; // 0x0C
	RslRGBA m_color;  // 0x14
	uint8 m_bOutOfStock : 1; // 0x18
	uint8 m_quantity; // 0x19
	uint16 money;  // 0x1A
}; // size 0x1C ok
class CPickups {
public:
	static void Init();
	static CPickup aPickUps[NUMPICKUPS];
	static int32 aPickUpsCollected[NUMCOLLECTEDPICKUPS];
	static tPickupMessage aMessages[NUMPICKUPMESSAGES];
	static uint16 NumMessages;
	static uint16 CollectedPickUpIndex;
	static bool bPickUpcamActivated;
	static bool bLastPickupWasKillFrenzy; // 0x4CD314, true after a pickup of model index 0xA8, false after 0xAA
	static CEntity *pPlayerVehicle; // not CVehicle: the address is worked out before the call (a conversion)
	static uint32 StaticCamStartTime;
	static CVector StaticCamCoors;
	static int32 PlayerOnWeaponPickup;
	static void Update();
	static int32 GenerateNewOne(CVector, uint32, uint8, uint32, uint32, bool, char *);
	static int32 GenerateNewOne_WeaponType(CVector, eWeaponType, uint8, uint32, bool, char *);
	static bool TryToMerge_WeaponType(CVector, eWeaponType, uint8, uint32, bool);
	static int32 ModelForWeapon(eWeaponType);
	static eWeaponType WeaponForModel(int32);
	static bool IsPickUpPickedUp(int32);
	static void RemovePickUp(int32);
	static bool RemoveNetBriefcases(); // 0x1DE198, name ours
	static void DoPickUpEffects(CEntity *);
	static void DoCollectableEffects(CEntity *);
	static void DoMoneyEffects(CEntity *);
	static void RenderPickUpText();
	static CPickup *FindPickUpForThisObject(CObject *);
	static void RemoveUnnecessaryPickups(const CVector &, float);
	static void CreateSomeMoney(CVector, int32);
	static bool TestForPickupsInBubble(CVector, float);
	// the same as an inline function: stands in IS_ANY_PICKUP_AT_COORDS
	static bool TestForPickupsInBubble_(CVector pos, float range)
	{
		CVector dist;
		bool bFound = false;
		for (int32 i = 0; i < NUMPICKUPS && !bFound; i++) {
			if (aPickUps[i].m_eType != PICKUP_NONE) {
				dist = aPickUps[i].m_vecPos - pos;
				if (dist.Magnitude() < range)
					bFound = true;
			}
		}
		return bFound;
	}
	static bool GivePlayerGoodiesWithPickUpMI(uint16, int32);
	static void PassTime(uint32);
	static void AddToCollectedPickupsArray(int32);
	static int32 GetNewUniquePickupIndex(int32);
	// inline, name ours
	static int32 GetUniquePickupIndex(int32 index) { return index | (aPickUps[index].m_nIndex << 16); }
	static int32 GetActualPickupIndex(int32);
	static void RemoveAllPickupsOfACertainWeaponGroupWithNoAmmo(eWeaponType);
	static bool CanPickUpInCar(uint32);
};
class CPacManPickups {
public:
	static void Init() {}
}; // nothing is left of it
