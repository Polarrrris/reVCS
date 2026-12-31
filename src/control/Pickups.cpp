#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "pickups.h"
#include "world.h"
#include "pools.h"
#include "timer.h"
#include "camera.h"
#include "streaming.h"
#include "hud.h"
#include "text.h"
#include "font.h"
#include "statlines.h"
#include "messages.h"
#include "dmaudio.h"
#include "general.h"
#include "modelinfo.h"
#include "modelindices.h"
#include "ped.h"
#include "weapon.h"
#include "vehicle.h"
#include "object.h"
#include "playerinfo.h"
#include "game.h"
#include "garages.h"
#include "darkel.h"
#include "explosion.h"
#include "waterlevel.h"
#include "coronas.h"
#include "shadows.h"
#include "pointlights.h"
#include "cutscenemgr.h"
#include "render.h"
#include "script.h"
#include "debug.h"
#include "netmessages.h"

// name ours
inline bool
IsWithinDistance(const CVector &a, const CVector &b, float dist)
{
	return (a - b).Magnitude() < dist;
}

#define HALFPI_ 1.57079637f
#define EFFECT_PI 3.13f // the turning objects use 6.26 for a full circle

int32 CPickups::PlayerOnWeaponPickup = 0;
extern int32 CollectPickupBuffer;
uint16 CPickups::NumMessages;
uint16 CPickups::CollectedPickUpIndex;
bool CPickups::bPickUpcamActivated;
bool CPickups::bLastPickupWasKillFrenzy;
CEntity *CPickups::pPlayerVehicle;
uint32 CPickups::StaticCamStartTime;

extern uint16 AmmoForWeapon[];
extern uint16 AmmoForWeapon_OnStreet[];
extern int16 CostOfWeapon[];
struct tPickupColor {
	uint8 r, g, b;
	float unk;
};
extern tPickupColor aPickupColors[];
extern char gString[];

void
CPickups::Init()
{
	NumMessages = 0;
	int16 i;
	for (i = 0; i < NUMPICKUPS; i++) {
		aPickUps[i].m_eType = PICKUP_NONE;
		aPickUps[i].m_nIndex = 1;
		aPickUps[i].m_pObject = nil;
		aPickUps[i].m_pExtraObject = nil;
		aPickUps[i].unk_3B = 0;
		aPickUps[i].m_nLastPickedUpBy = -1;
	}

	for (i = 0; i < NUMCOLLECTEDPICKUPS; i++)
		aPickUpsCollected[i] = 0;

	CollectedPickUpIndex = 0;
}

void
CPickups::Update()
{
	int32 span = 6;
	if (CPad::GetPad(0)->ForceCameraBehindPlayerJustDown())
		CollectPickupBuffer = span;
	else
		CollectPickupBuffer = Max(0, CollectPickupBuffer - 1);

	if (PlayerOnWeaponPickup)
		PlayerOnWeaponPickup = Max(0, PlayerOnWeaponPickup - 1);

	int32 frame = CTimer::m_FrameCounter % span;
	int32 i;
	for (i = frame * (NUMGENERALPICKUPS / span); i < (frame + 1) * (NUMGENERALPICKUPS / span); i++) {
		if (aPickUps[i].m_eType != PICKUP_NONE &&
			aPickUps[i].Update(FindPlayerPed(), FindPlayerVehicle(), CWorld::PlayerInFocus))
			AddToCollectedPickupsArray(i);
	}
	for (i = NUMGENERALPICKUPS; i < NUMPICKUPS; i++) {
		if (aPickUps[i].m_eType != PICKUP_NONE &&
			aPickUps[i].Update(FindPlayerPed(), FindPlayerVehicle(), CWorld::PlayerInFocus))
			AddToCollectedPickupsArray(i);
	}
}

int32
CPickups::GenerateNewOne(
	CVector pos, uint32 modelIndex, uint8 type, uint32 quantity, uint32 rate, bool highPriority, char *pText)
{
	if (CPools::GetObjectPool()->GetNoOfFreeSpaces() < 8) // new in LCS
		return -1;

	bool bFreeFound = false;
	int32 slot;

	if (type == PICKUP_FLOATINGPACKAGE || highPriority) {
		slot = NUMPICKUPS - 1;
		while (slot >= 0 && aPickUps[slot].m_eType != PICKUP_NONE)
			slot--;
		if (slot >= 0)
			bFreeFound = true;
	}
	if (!bFreeFound) {
		slot = 0;
		while (slot < NUMGENERALPICKUPS && aPickUps[slot].m_eType != PICKUP_NONE)
			slot++;
		if (slot < NUMGENERALPICKUPS)
			bFreeFound = true;
	}

	if (!bFreeFound) {
		slot = 0;
		while (slot < NUMGENERALPICKUPS && aPickUps[slot].m_eType != PICKUP_MONEY)
			slot++;

		if (slot >= NUMGENERALPICKUPS) {
			slot = 0;
			while (slot < NUMGENERALPICKUPS && aPickUps[slot].m_eType != PICKUP_ONCE_TIMEOUT &&
				aPickUps[slot].m_eType != PICKUP_ONCE_TIMEOUT_SLOW)
				slot++;

			if (slot >= NUMGENERALPICKUPS)
				return -1;
		}
	}

	if (slot >= NUMPICKUPS)
		return -1;

	aPickUps[slot].m_eType = type;
	aPickUps[slot].m_bRemoved = false;
	aPickUps[slot].m_nQuantity = quantity;
	aPickUps[slot].m_nTimer = CTimer::GetTimeInMilliseconds();
	aPickUps[slot].m_bWasAmmoCollected = highPriority;
	aPickUps[slot].m_bWasControlMessageShown = false;
	aPickUps[slot].m_nLastPickedUpBy = -1;
	if (type == PICKUP_ONCE_TIMEOUT_SECONDS)
		aPickUps[slot].m_nTimer = CTimer::GetTimeInMilliseconds() + quantity * 1000;
	if (type == PICKUP_ONCE_TIMEOUT)
		aPickUps[slot].m_nTimer = CTimer::GetTimeInMilliseconds() + 20000;
	if (type == PICKUP_ONCE_TIMEOUT_SLOW)
		aPickUps[slot].m_nTimer = CTimer::GetTimeInMilliseconds() + 120000;
	if (type == PICKUP_MONEY)
		aPickUps[slot].m_nTimer = CTimer::GetTimeInMilliseconds() + 22000;
	aPickUps[slot].m_eModelIndex = modelIndex;
	aPickUps[slot].m_vecPos = pos;
	aPickUps[slot].GiveUsAPickUpObject(&aPickUps[slot].m_pObject, &aPickUps[slot].m_pExtraObject, -1, -1);
	if (aPickUps[slot].m_pObject)
		CWorld::Add(aPickUps[slot].m_pObject);
	if (aPickUps[slot].m_pExtraObject)
		CWorld::Add(aPickUps[slot].m_pExtraObject);
	return GetNewUniquePickupIndex(slot);
}

int32
CPickups::GenerateNewOne_WeaponType(
	CVector pos, eWeaponType weaponType, uint8 type, uint32 quantity, bool highPriority, char *pText)
{
	return GenerateNewOne(pos, ModelForWeapon(weaponType), type, quantity, 0, highPriority, pText);
}

bool
CPickups::TryToMerge_WeaponType(CVector pos, eWeaponType weapon, uint8 type, uint32 quantity, bool unused)
{
	int32 model = ModelForWeapon(weapon);
	for (int i = 0; i < NUMPICKUPS; i++) {
		if (aPickUps[i].m_eType == type && aPickUps[i].m_eModelIndex == model) {
			if ((aPickUps[i].m_vecPos - pos).Magnitude() < 7.5f) {
				aPickUps[i].m_nQuantity += quantity;
				return true;
			}
		}
	}
	return false;
}

int32
CPickups::ModelForWeapon(eWeaponType weaponType)
{
	return CWeaponInfo::GetWeaponInfo(weaponType)->m_nModelId;
}

eWeaponType
CPickups::WeaponForModel(int32 model)
{
	if (model == gpModelIndices->MI_PICKUP_BODYARMOUR)
		return WEAPONTYPE_ARMOUR;
	if (model == gpModelIndices->MI_PICKUP_HEALTH)
		return WEAPONTYPE_HEALTH;
	if (model == gpModelIndices->MI_PICKUP_ADRENALINE)
		return WEAPONTYPE_ARMOUR;
#ifdef LCS_PC
	// the original reads behind the object: 0, the first word of the next model; g++ has the vtable there
	if (model != -1 && CModelInfo::GetModelInfo(model)->GetModelType() != MITYPE_WEAPON)
		return WEAPONTYPE_UNARMED;
#endif
	if (model != -1)
		return (eWeaponType)((CWeaponModelInfo *)CModelInfo::GetModelInfo(model))->GetWeaponInfo();
	return WEAPONTYPE_UNARMED;
}

bool
CPickups::IsPickUpPickedUp(int32 pickupId)
{
	for (uint32 i = 0; i < NUMCOLLECTEDPICKUPS; i++) {
		if (aPickUpsCollected[i] == pickupId) {
			aPickUpsCollected[i] = 0;
			return true;
		}
	}
	return false;
}

void
CPickups::RemovePickUp(int32 pickupIndex)
{
	int32 index = GetActualPickupIndex(pickupIndex);
	if (index == -1)
		return;

	if (aPickUps[index].m_pObject) {
		CWorld::Remove(aPickUps[index].m_pObject);
		delete aPickUps[index].m_pObject;
		aPickUps[index].m_pObject = nil;
	}
	if (aPickUps[index].m_pExtraObject) {
		CWorld::Remove(aPickUps[index].m_pExtraObject);
		delete aPickUps[index].m_pExtraObject;
		aPickUps[index].m_pExtraObject = nil;
	}
	aPickUps[index].m_eType = PICKUP_NONE;
	aPickUps[index].m_bRemoved = true;
	aPickUps[index].m_pNetStates = nil;
}

// The briefcases of the network game: this player's stop being shown to the others. True if there was one. Only the
// Lua scripts call it, name ours
bool
CPickups::RemoveNetBriefcases()
{
	bool found = false;
	for (int i = 0; i < NUMPICKUPS; i++) {
		if (aPickUps[i].m_eModelIndex == gpModelIndices->MI_BRIEFCASE) {
			if (aPickUps[i].m_pNetStates) {
				if (gNetGame.IsLocalPlayer(aPickUps[i].m_pNetStates->m_nPlayer)) {
					aPickUps[i].m_pNetStates->m_pEntity = nil;
					delete aPickUps[i].m_pNetStates;
				}
				aPickUps[i].m_pNetStates = nil;
			}
			found = true;
		}
	}
	return found;
}

bool
CPickup::Update(CPlayerPed *player, CVehicle *vehicle, int32 playerId)
{
	bool result = false;
	float waterLevel;

	if (m_pObject) {
		m_pObject->SetPosition(m_vecPos);
		if (m_pExtraObject)
			m_pExtraObject->SetPosition(m_vecPos);
	}
	if (!m_bRemoved) {
		if (!m_pObject) {
			GiveUsAPickUpObject(&m_pObject, &m_pExtraObject, -1, -1);
			if (m_pObject)
				CWorld::Add(m_pObject);
			if (m_pExtraObject)
				CWorld::Add(m_pExtraObject);
		}
		if (m_pObject) {
			if (IsFloatingPackage()) {
				switch (m_eType) {
				case PICKUP_FLOATINGPACKAGE: {
					CVector speed = m_pObject->GetMoveSpeed();
					speed.z -= CTimer::GetTimeStep() * 0.01f;
					m_pObject->SetMoveSpeed(speed);
					m_pObject->SetPosition(
						m_pObject->GetPosition() + CTimer::GetTimeStep() * m_pObject->GetMoveSpeed());
					m_pObject->UpdateRW();
					m_pObject->UpdateRslNode();
					if (CWaterLevel::GetWaterLevel(
							m_pObject->px, m_pObject->py, m_pObject->pz + 5.0f, &waterLevel, false) &&
						m_pObject->pz <= waterLevel)
						m_eType = PICKUP_FLOATINGPACKAGE_FLOATING;
					break;
				}
				case PICKUP_FLOATINGPACKAGE_FLOATING:
					if (CWaterLevel::GetWaterLevel(
							m_pObject->px, m_pObject->py, m_pObject->pz + 5.0f, &waterLevel, false))
						m_pObject->pz = waterLevel;
					m_pObject->UpdateRW();
					m_pObject->UpdateRslNode();
					if (vehicle != nil &&
						vehicle->IsSphereTouchingVehicle(
							m_pObject->GetPosition().x, m_pObject->GetPosition().y, m_pObject->GetPosition().z, 2.0f)) {
						Remove();
						result = true;
						DMAudio.PlayFrontEndSound(SOUND_PICKUP_FLOAT_PACKAGE, 0);
					}
					break;
				}
			} else {
				bool isPickupTouched = false;
				if (CPickups::CanPickUpInCar(m_pObject->GetModelIndex())) {
					if (vehicle)
						isPickupTouched = vehicle->IsSphereTouchingVehicle(m_pObject->GetPosition().x,
											  m_pObject->GetPosition().y, m_pObject->GetPosition().z, 2.0f) != false;
					else
						isPickupTouched = HasPlayerPassedOverMe(1.8f) != false;
				} else if (!vehicle)
					isPickupTouched = HasPlayerPassedOverMe(1.8f) != false;
				if (player->m_fHealth <= 0.0f)
					isPickupTouched = false;

				if (isPickupTouched) {
					eWeaponType weaponType = CPickups::WeaponForModel(m_pObject->GetModelIndex());
					if (weaponType < WEAPONTYPE_TOTALWEAPONS) {
						if (CDarkel::FrenzyOnGoing() && m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_BRIBE &&
							m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_HEALTH &&
							m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_BODYARMOUR &&
							m_pObject->GetModelIndex() != gpModelIndices->MI_MONEY) {
							isPickupTouched = false;
							m_bWasControlMessageShown = false;
						} else if (weaponType < WEAPONTYPE_TOTALWEAPONS && weaponType != WEAPONTYPE_UNARMED) {
							CWeaponInfo *info = CWeaponInfo::GetWeaponInfo(weaponType);
							int32 slot = info->m_nWeaponSlot;
							CWeaponInfo *playerInfo = CWeaponInfo::GetWeaponInfo(
								(eWeaponType)FindPlayerPed()->m_weapons[slot].GetWeaponType());
							eWeaponType playerWeapon = (eWeaponType)FindPlayerPed()->m_weapons[slot].GetWeaponType();
							if (playerWeapon != weaponType) {
								if (info->m_nWeaponSlot == playerInfo->m_nWeaponSlot &&
									FindPlayerPed()->m_weapons[slot].GetAmmoTotal() <= 0)
									isPickupTouched = true;
								else if (!CStreaming::HasModelLoaded(m_pObject->GetModelIndex()))
									isPickupTouched = false;
								else if (playerWeapon == WEAPONTYPE_UNARMED) {
									if (CTimer::GetTimeInMilliseconds() -
											FindPlayerPed()->m_nPadDownPressedInMilliseconds <
										1500) {
										CPickups::PlayerOnWeaponPickup = 6;
										isPickupTouched = false;
									}
								} else {
									CPickups::PlayerOnWeaponPickup = 6;
									if (CWeaponInfo::IsWeaponSlotAmmoMergeable(slot)) {
										if (m_eType == PICKUP_ONCE_TIMEOUT || m_eType == PICKUP_ONCE ||
											m_eType == PICKUP_ON_STREET) {
											ExtractAmmoFromPickup(player);
											FindPlayerPed()->m_weapons[slot].Reload();
										}
									}
									if (!m_bWasControlMessageShown) {
										CHud::Instance()->SetHelpMessage(TheText.Get("PU_CF"), false, false, true);
										m_bWasControlMessageShown = true;
									}
									if (CollectPickupBuffer == 0)
										isPickupTouched = false;
									else if (m_bWasControlMessageShown)
										CHud::Instance()->SetHelpMessage(nil, false, false, true);
									if (CTimer::GetTimeInMilliseconds() -
											FindPlayerPed()->m_nPadDownPressedInMilliseconds <
										1500)
										isPickupTouched = false;
								}
							}
						}
					}
				} else if (m_bWasControlMessageShown) {
					CHud::Instance()->SetHelpMessage(nil, false, false, true);
					m_bWasControlMessageShown = false;
				}
				if (isPickupTouched &&
					(m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_BODYARMOUR ||
						player->m_fArmour <= CWorld::Players[playerId].m_nMaxArmour - 0.2f) &&
					(m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_HEALTH ||
						player->m_fHealth <= CWorld::Players[playerId].m_nMaxHealth - 0.2f) &&
					(m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_BRIBE ||
						player->m_Wanted.m_nWantedLevel != 0) &&
					(m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_KILLFRENZY &&
							m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_RAMPAGE_COMPLETED ||
						!CTheScripts::IsPlayerOnAMission())) {
					m_nLastPickedUpBy = playerId;
					result = PickupTheDamnPickup(player, vehicle, playerId, 100, -1);
					if (m_bWasControlMessageShown && result)
						CHud::Instance()->SetHelpMessage(nil, false, false, true);
				}
			}

			if (!m_bRemoved &&
				(m_eType == PICKUP_ONCE_TIMEOUT_SECONDS || m_eType == PICKUP_ONCE_TIMEOUT ||
					m_eType == PICKUP_ONCE_TIMEOUT_SLOW || m_eType == PICKUP_MONEY) &&
				CTimer::GetTimeInMilliseconds() > m_nTimer)
				Remove();
		}
	} else {
		if (CTimer::GetTimeInMilliseconds() > m_nTimer) {
			float dist = (FindPlayerCoors().x - m_vecPos.x) * (FindPlayerCoors().x - m_vecPos.x) +
				(FindPlayerCoors().y - m_vecPos.y) * (FindPlayerCoors().y - m_vecPos.y);
			if (dist > 100.0f || m_eType == PICKUP_IN_SHOP && dist > 2.4f) {
				//! GUESS: an empty macro, shown by the alignment of the next label
				do {
				} while (0);
				GiveUsAPickUpObject(&m_pObject, &m_pExtraObject, -1, -1);
				if (m_pObject) {
					CWorld::Add(m_pObject);
					m_bRemoved = false;
					if (m_pExtraObject)
						CWorld::Add(m_pExtraObject);
				}
			}
		}
	}
	return result;
}

bool
CPickup::HasPlayerPassedOverMe(float radius)
{
	CVector playerPos = FindPlayerPed()->GetPosition();
	CVector pos = m_vecPos;
	CVector unused1, unused2, unused3, unused4; // 0x40 bytes of the stack that the code does not touch
	if (__builtin_fabsf(playerPos.z - pos.z) < 2.0f) {
		return (playerPos.x - pos.x) * (playerPos.x - pos.x) + (playerPos.y - pos.y) * (playerPos.y - pos.y) < radius;
	}
	return false;
}

bool
CPickup::PickupTheDamnPickup(CPlayerPed *player, CVehicle *vehicle, int32 playerId, uint8 unk, int16 modelIndex)
{
	if (!m_pObject && modelIndex == -1)
		return false;
	bool result = false;
	CVector unused; // 0x10 bytes of the stack that the code does not touch
	int16 model = modelIndex != -1 ? modelIndex : m_pObject->GetModelIndex();
	if (model != gpModelIndices->MI_PICKUP_PROPERTY && model != gpModelIndices->MI_PICKUP_PROPERTY_FORSALE)
		CPad::GetPad(0)->StartShake(120, 100);
	eWeaponType weaponType = CPickups::WeaponForModel(model);
	switch (m_eType) {
	case PICKUP_IN_SHOP:
		if (CWorld::Players[playerId].m_nMoney >= CostOfWeapon[weaponType]) {
			if (!CPickups::GivePlayerGoodiesWithPickUpMI(model, playerId)) {
				if (!player->DoesPlayerWantNewWeapon(weaponType, false))
					break;
				player->GiveWeapon(weaponType, AmmoForWeapon[weaponType], true);
				player->m_nSelectedWepSlot = player->GetWeaponSlot(weaponType);
				DMAudio.PlayFrontEndSound(SOUND_PICKUP_WEAPON_BOUGHT, model - MI_GRENADE);
			}
			CWorld::Players[playerId].m_nMoney -= CostOfWeapon[weaponType];
			result = true;
			GetRidOfObjects();
			m_nTimer = CTimer::GetTimeInMilliseconds() + 5000;
			m_bRemoved = true;
		} else
			CGarages::TriggerMessage("PU_MONY", -1, 6000, -1);
		break;
	case PICKUP_ON_STREET:
	case PICKUP_ON_STREET_SLOW:
		if (playerId >= 0 && !CPickups::GivePlayerGoodiesWithPickUpMI(model, playerId)) {
			if (!player->DoesPlayerWantNewWeapon(weaponType, false))
				break;
			if (weaponType != WEAPONTYPE_UNARMED) {
				if (m_nQuantity != 0)
					player->GiveWeapon(weaponType, m_nQuantity, true);
				else if (!m_bWasAmmoCollected)
					player->GiveWeapon(weaponType, AmmoForWeapon_OnStreet[weaponType], true);
				else
					player->GiveWeapon(weaponType, 0, true);
				if (player->m_nSelectedWepSlot == player->GetWeaponSlot(WEAPONTYPE_UNARMED))
					player->m_nSelectedWepSlot = player->GetWeaponSlot(weaponType);
				DMAudio.PlayFrontEndSound(SOUND_PICKUP_WEAPON, model - MI_GRENADE);
			} else if (model == gpModelIndices->MI_PICKUP_CAMERA && vehicle != nil) {
				DMAudio.PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
				CPickups::bPickUpcamActivated = true;
				CPickups::pPlayerVehicle = FindPlayerVehicle();
				CPickups::StaticCamCoors = m_pObject->GetPosition();
				CPickups::StaticCamStartTime = CTimer::GetTimeInMilliseconds();
			}
		}
		switch (m_eType) {
		case PICKUP_ON_STREET: m_nTimer = CTimer::GetTimeInMilliseconds() + 30000; break;
		case PICKUP_ON_STREET_SLOW:
			if (model == gpModelIndices->MI_PICKUP_BRIBE)
				m_nTimer = CTimer::GetTimeInMilliseconds() + 300000;
			else
				m_nTimer = CTimer::GetTimeInMilliseconds() + 360000;
			break;
		}
		result = true;
		GetRidOfObjects();
		m_bRemoved = true;
		break;
	case PICKUP_ONCE:
	case PICKUP_ONCE_TIMEOUT:
	case PICKUP_ONCE_TIMEOUT_SLOW:
		if (playerId >= 0 && !CPickups::GivePlayerGoodiesWithPickUpMI(model, playerId)) {
			if (!player->DoesPlayerWantNewWeapon(weaponType, false)) {
				ExtractAmmoFromPickup(player);
				break;
			}
			if (weaponType != WEAPONTYPE_UNARMED) {
				if (m_nQuantity != 0)
					player->GiveWeapon(weaponType, m_nQuantity, true);
				else if (m_bWasAmmoCollected)
					player->GiveWeapon(weaponType, 0, true);
				else
					player->GiveWeapon(weaponType, AmmoForWeapon[weaponType], true);
			}
			if (model != gpModelIndices->MI_PICKUP_SAVEGAME)
				DMAudio.PlayFrontEndSound(SOUND_PICKUP_WEAPON, model - MI_GRENADE);
		}
		result = true;
		Remove();
		break;
	case PICKUP_MONEY:
		CWorld::Players[playerId].m_nMoney += m_nQuantity;
		sprintf(gString, "$%d", m_nQuantity);
		result = true;
		Remove();
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_MONEY, 0);
		player->Say(SOUND_PED_MUGGING);
		break;
	case PICKUP_PROPERTY_FORSALE:
		if (CollectPickupBuffer == 0)
			break;
		if (CTheScripts::IsPlayerOnAMission())
			CHud::Instance()->SetHelpMessage(TheText.Get("PROP_2"), true, false, true);
		else if (CWorld::Players[CWorld::PlayerInFocus].m_nMoney >= m_nQuantity) {
			CWorld::Players[CWorld::PlayerInFocus].m_nMoney -= m_nQuantity;
			CHud::Instance()->SetHelpMessage(nil, true, false, true);
			result = true;
			Remove();
		} else
			CHud::Instance()->SetHelpMessage(TheText.Get("PROP_1"), true, false, true);
		break;
	case PICKUP_15:
	case PICKUP_ONCE_TIMEOUT_SECONDS: break;
	}
	return result;
}

void
CPickup::ExtractAmmoFromPickup(CPlayerPed *player)
{
	eWeaponType weaponType = CPickups::WeaponForModel(m_pObject->GetModelIndex());
	int32 slot = CWeaponInfo::GetWeaponInfo(weaponType)->m_nWeaponSlot;
	if (m_eType == PICKUP_IN_SHOP || !CWeaponInfo::IsWeaponSlotAmmoMergeable(slot))
		return;
	if (m_nQuantity != 0) {
		player->GrantAmmo(weaponType, m_nQuantity);
		DMAudio.PlayOneShot(player->m_audioEntityId, SOUND_WEAPON_RELOAD, weaponType);
	} else if (!m_bWasAmmoCollected) {
		player->GrantAmmo(weaponType, AmmoForWeapon_OnStreet[weaponType]);
		DMAudio.PlayOneShot(player->m_audioEntityId, SOUND_WEAPON_RELOAD, weaponType);
	}
	m_nQuantity = 0;
	m_bWasAmmoCollected = true;
}

void
CPickup::GetRidOfObjects()
{
	if (m_pObject) {
		CWorld::Remove(m_pObject);
		delete m_pObject;
		m_pObject = nil;
	}
	if (m_pExtraObject) {
		CWorld::Remove(m_pExtraObject);
		delete m_pExtraObject;
		m_pExtraObject = nil;
	}
}

// name ours: the product of the matrix and a vector that is passed as three numbers
static inline CVector
Transform(const CMatrix &m, float x, float y, float z)
{
	CVector r;
	r.x = m.rx * x + m.fx * y + m.ux * z + m.px;
	r.y = m.ry * x + m.fy * y + m.uy * z + m.py;
	r.z = m.rz * x + m.fz * y + m.uz * z + m.pz;
	return r;
}

void
CPickups::DoPickUpEffects(CEntity *entity)
{
	int16 colorId = 0;
	CPickup *pickup = FindPickUpForThisObject((CObject *)entity);
	bool doOuterGlow = true;
	if (!pickup)
		return;
	if (CCutsceneMgr::GetRunning())
		return;

	if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_KILLFRENZY ||
		entity->GetModelIndex() == gpModelIndices->MI_PICKUP_RAMPAGE_COMPLETED) {
		if (CTheScripts::IsPlayerOnAMission() || CDarkel::FrenzyOnGoing())
			entity->bDoNotRender = true;
		else
			entity->bDoNotRender = false;
	}

	if (entity->bDoNotRender == false) {
		if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_ADRENALINE ||
			entity->GetModelIndex() == gpModelIndices->MI_PICKUP_CAMERA) {
			colorId = WEAPONTYPE_HEALTH;
			doOuterGlow = false;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_BODYARMOUR) {
			colorId = WEAPONTYPE_ARMOUR;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_BRIBE) {
			doOuterGlow = false;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_INFO ||
			entity->GetModelIndex() == gpModelIndices->MI_PICKUP_KILLFRENZY ||
			entity->GetModelIndex() == gpModelIndices->MI_PICKUP_RAMPAGE_COMPLETED) {
			doOuterGlow = false;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_HEALTH ||
			entity->GetModelIndex() == gpModelIndices->MI_PICKUP_BONUS) {
			doOuterGlow = false;
			colorId = WEAPONTYPE_HEALTH;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_PROPERTY) {
			doOuterGlow = false;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_PROPERTY_FORSALE) {
			doOuterGlow = false;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_REVENUE) {
			doOuterGlow = false;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_SAVEGAME) {
			doOuterGlow = false;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_CLOTHES) {
			doOuterGlow = false;
			colorId = WEAPONTYPE_HEALTH;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_MEGADAMAGE) {
			doOuterGlow = false;
			colorId = WEAPONTYPE_HEALTH;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_REGENERATOR) {
			doOuterGlow = false;
			colorId = WEAPONTYPE_HEALTH;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_INVISIBLE) {
			doOuterGlow = false;
			colorId = WEAPONTYPE_HEALTH;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_BRIEFCASE) {
			doOuterGlow = false;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_GOOD_CAR) {
			doOuterGlow = false;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_BAD_CAR) {
			doOuterGlow = false;
		} else
			colorId = WeaponForModel(entity->GetModelIndex());

		CVector pos = pickup->m_vecPos;
		if (doOuterGlow) {
			bool corona1 = false;
			bool corona2 = false;
			int timerVal = (CTimer::GetTimeInMilliseconds() >> 9) & 7;

			if (timerVal < 3)
				corona1 = false;
			else if (timerVal == 3)
				corona1 = (CGeneral::GetRandomNumber() & 3) != 0;
			else
				corona1 = true;

			timerVal = (timerVal - 1) & 7;
			if (timerVal < 3)
				corona2 = false;
			else if (timerVal == 3)
				corona2 = (CGeneral::GetRandomNumber() & 3) != 0;
			else
				corona2 = true;

			bool bCollected = ((CObject *)entity)->bAmmoCollected;
			if (bCollected) {
				corona2 = false;
				corona1 = false;
			}

			if (corona1) {
				CCoronas::RegisterCorona((uint32)entity, aPickupColors[colorId].r * 0.45f,
					aPickupColors[colorId].g * 0.45f, aPickupColors[colorId].b * 0.45f, 255, pos, -0.76f, 65.0f,
					CCoronas::TYPE_RING, CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF,
					CCoronas::STREAK_OFF, 0.0f, false, -0.4f);
				CShadows::StoreStaticShadow((uint32)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f,
					0.0f, -2.0f, 0, aPickupColors[colorId].r * 0.3f, aPickupColors[colorId].g * 0.3f,
					aPickupColors[colorId].b * 0.3f, 4.0f, 1.0f, 40.0f, false, 0.0f);
				CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f),
					(CGeneral::GetRandomNumber() & 0xF) * 0.1f + 3.0f, aPickupColors[colorId].r / 256.0f,
					aPickupColors[colorId].g / 256.0f, aPickupColors[colorId].b / 256.0f, CPointLights::FOG_NONE, true);
			} else
				CCoronas::RegisterCorona((uint32)entity, 0, 0, 0, 255, pos, -0.57f, 65.0f, CCoronas::TYPE_RING,
					CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);

			if (corona2) {
				CCoronas::RegisterCorona((uint32)entity + 1, aPickupColors[colorId].r * 0.55f,
					aPickupColors[colorId].g * 0.55f, aPickupColors[colorId].b * 0.55f, 255, pos, -0.6f, 65.0f,
					CCoronas::TYPE_RING, CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF,
					CCoronas::STREAK_OFF, 0.0f, false, -0.4f);
				if (!corona1)
					CShadows::StoreStaticShadow((uint32)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f,
						0.0f, 0.0f, -2.0f, 0, aPickupColors[colorId].r * 0.25f, aPickupColors[colorId].g * 0.25f,
						aPickupColors[colorId].b * 0.25f, 4.0f, 1.0f, 40.0f, false, 0.0f);
			} else
				CCoronas::RegisterCorona((uint32)entity + 1, 0, 0, 0, 255, pos, -0.45f, 65.0f, CCoronas::TYPE_RING,
					CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
		}

		CObject *object = (CObject *)entity;
		if (object->GetPickupObjWithMessage() || object->GetOutOfStock() || object->m_nBonusValue ||
			object->m_nCostValue) {
			float dist = Sqrt(SQR(TheCamera.GetPosition().x - entity->GetPosition().x) +
				SQR(TheCamera.GetPosition().y - entity->GetPosition().y));
			const float MAXDIST = 14.0f;

			if (dist < MAXDIST && NumMessages < NUMPICKUPMESSAGES) {
				CVector vecOut;
				float fDistX, fDistY;
				if (CSprite::CalcScreenCoors(
						CVector(entity->GetPosition().x, entity->GetPosition().y, entity->GetPosition().z + 0.7f),
						&vecOut, &fDistX, &fDistY, true)) {
					aMessages[NumMessages].m_pos.x = vecOut.x;
					aMessages[NumMessages].m_pos.y = vecOut.y;
					aMessages[NumMessages].m_dist.x = fDistX;
					aMessages[NumMessages].m_dist.y = fDistY;
					aMessages[NumMessages].m_weaponType = WeaponForModel(entity->GetModelIndex());
					aMessages[NumMessages].m_color.r = aPickupColors[colorId].r;
					aMessages[NumMessages].m_color.g = aPickupColors[colorId].g;
					aMessages[NumMessages].m_color.b = aPickupColors[colorId].b;
					aMessages[NumMessages].m_color.a = (1.0f - dist / MAXDIST) * 255.0f;
					if (object->GetOutOfStock())
						aMessages[NumMessages].m_bOutOfStock = true;
					else
						aMessages[NumMessages].m_bOutOfStock = false;
					aMessages[NumMessages].m_quantity = object->m_nBonusValue;
					aMessages[NumMessages].money = object->m_nCostValue;
					NumMessages++;
				}
			}
		}

		uint32 model = entity->GetModelIndex();
		CColModel *colModel = entity->GetColModel();
		float lengthY = colModel->boundingBox.GetMax().y - colModel->boundingBox.GetMin().y;
		float lengthX = -colModel->boundingBox.min.x + colModel->boundingBox.max.x;
		float lengthZ = colModel->boundingBox.GetMax().z - colModel->boundingBox.GetMin().z;
		float maxDimension = FMax(FMax(lengthZ, lengthY), lengthX);
		if (maxDimension <= 0.0f)
			return;

		float scale = Max(1.0f, 1.2f / maxDimension);
		scale = (scale - 1.0f) * 0.6f + 1.0f;
		if (model == MI_MINIGUN || model == MI_MINIGUN2)
			scale = 1.2f;

		float angle = (CTimer::GetTimeInMilliseconds() & 0x7FF) * (2.0f * EFFECT_PI / 0x800);
		float c = cosf(angle) * scale;
		float s = sinf(angle) * scale;
		entity->rx = c;
		entity->ry = s;
		entity->rz = 0.0f;
		entity->fx = -s;
		entity->fy = c;
		entity->fz = 0.0f;
		entity->ux = 0.0f;
		entity->uy = 0.0f;
		entity->uz = scale;

		if (entity->GetModelIndex() == MI_MINIGUN2) {
			CMatrix matrix1;
			CMatrix matrix2;
			entity->px = pickup->m_vecPos.x;
			entity->py = pickup->m_vecPos.y;
			entity->pz = pickup->m_vecPos.z;
			matrix1.SetRotateX(0.0f);
			matrix1.Rotate(DEGTORAD(4.477f), DEGTORAD(-29.731f), DEGTORAD(-1.064f));
			matrix1.Translate(CVector(0.829f, -0.001f, 0.226f));
			*(CMatrix *)entity = *(CMatrix *)entity * matrix1;
		}

		if (doOuterGlow) {
			CVector scale;
			CVector pos;
			if (lengthX == maxDimension)
				scale = CVector(
					entity->GetColModel()->boundingBox.max.x - entity->GetColModel()->boundingBox.min.x, 0.0f, 0.0f);
			else if (lengthY == maxDimension)
				scale = CVector(
					0.0f, entity->GetColModel()->boundingBox.max.y - entity->GetColModel()->boundingBox.min.y, 0.0f);
			else
				scale = CVector(
					0.0f, 0.0f, entity->GetColModel()->boundingBox.max.z - entity->GetColModel()->boundingBox.min.z);

			for (int i = 0; i < 4; i++) {
				float f = i / 3.0f;
				pos = Transform(*entity, f * scale.x, f * scale.y, f * scale.z);
				CCoronas::RegisterCorona((uint32)entity + 8 + i, aPickupColors[colorId].r * 0.15f,
					aPickupColors[colorId].g * 0.15f, aPickupColors[colorId].b * 0.15f, 255, pos, -1.0f, 65.0f,
					CCoronas::TYPE_STAR, CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF,
					CCoronas::STREAK_OFF, 0.0f, false, -0.5f);
			}
		}
	}
}

void
CPickups::DoCollectableEffects(CEntity *entity)
{
	CVector pos = entity->GetPosition();
	float dist = (TheCamera.GetPosition() - pos).Magnitude();
	const float MAXDIST = 14.0f;

	if (dist < MAXDIST) {
		float s = sinf(((CTimer::GetTimeInMilliseconds() + (uint32)entity) & 0x7FF) * (6.28f / 0x800));

		float intensity = (0.5f * s + 0.5f) * (MAXDIST - dist) / MAXDIST;
		int32 color = intensity * 255.0f;
		CShadows::StoreStaticShadow((uint32)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f,
			-2.0f, 0, color, color, color, 4.0f, 1.0f, 40.0f, false, 0.0f);
		CCoronas::RegisterCorona((uint32)entity, color, color, color, 255, pos, -0.6f, 40.0f, CCoronas::TYPE_HEX,
			CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	}

	float angle = (CTimer::GetTimeInMilliseconds() & 0xFFF) * (2.0f * EFFECT_PI / 0x1000);
	float c = cosf(angle);
	float s = sinf(angle);
	entity->rx = c;
	entity->ry = s;
	entity->rz = 0.0f;
	entity->fx = -s;
	entity->fy = c;
	entity->fz = 0.0f;
	entity->ux = 0.0f;
	entity->uy = 0.0f;
	entity->uz = 1.0f;
}

void
CPickups::DoMoneyEffects(CEntity *entity)
{
	CVector pos = entity->GetPosition();
	float dist = (TheCamera.GetPosition() - pos).Magnitude();
	const float MAXDIST = 20.0f;

	if (dist < MAXDIST) {
		float s = sinf(((CTimer::GetTimeInMilliseconds() + (uint32)entity) & 0x3FF) * (6.28f / 0x400));

		float intensity = (0.2f * s + 0.3f) * (MAXDIST - dist) / MAXDIST;
		int32 green = intensity * 64.0f;
		CShadows::StoreStaticShadow((uint32)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f,
			-2.0f, 0, 0, green, 0, 4.0f, 1.0f, 40.0f, false, 0.0f);
		CCoronas::RegisterCorona((uint32)entity, 0, green, 0, 255, pos, -0.4f, 40.0f, CCoronas::TYPE_RING,
			CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	}

	float angle = (CTimer::GetTimeInMilliseconds() & 0x7FF) * (2.0f * EFFECT_PI / 0x800);
	float c = cosf(angle);
	float s = sinf(angle);
	entity->rx = c;
	entity->ry = s;
	entity->rz = 0.0f;
	entity->fx = -s;
	entity->fy = c;
	entity->fz = 0.0f;
	entity->ux = 0.0f;
	entity->uy = 0.0f;
	entity->uz = 1.0f;
}

void
CPickups::RenderPickUpText()
{
	// not initialised in the original either (used so when the first message has a quantity above 13)
	uint16 *strToPrint;
	for (int16 i = 0; i < NumMessages; i++) {
		if (aMessages[i].money != 0) {
			sprintf(gString, "$%d", aMessages[i].money);
			AsciiToUnicode(gString, gUString);
			strToPrint = gUString;
		} else {
			switch (aMessages[i].m_quantity) {
			case 0:
				if (aMessages[i].m_weaponType == WEAPONTYPE_HEALTH || aMessages[i].m_weaponType == WEAPONTYPE_ARMOUR) {
					strToPrint = nil;
				} else {
					if (aMessages[i].m_bOutOfStock)
						strToPrint = TheText.Get("STOCK");
					else {
						sprintf(gString, "$%d", CostOfWeapon[aMessages[i].m_weaponType]);
						AsciiToUnicode(gString, gUString);
						strToPrint = gUString;
					}
				}
				break;
			case 1: strToPrint = TheText.Get("OUTFT1"); break;
			case 2: strToPrint = TheText.Get("OUTFT2"); break;
			case 3: strToPrint = TheText.Get("OUTFT3"); break;
			case 4: strToPrint = TheText.Get("OUTFT4"); break;
			case 5: strToPrint = TheText.Get("OUTFT5"); break;
			case 6: strToPrint = TheText.Get("OUTFT6"); break;
			case 7: strToPrint = TheText.Get("OUTFT7"); break;
			case 8: strToPrint = TheText.Get("OUTFT8"); break;
			case 9: strToPrint = TheText.Get("OUTFT9"); break;
			case 10: strToPrint = TheText.Get("OUTFT10"); break;
			case 11: strToPrint = TheText.Get("OUTFT11"); break;
			case 12: strToPrint = TheText.Get("OUTFT12"); break;
			case 13: strToPrint = TheText.Get("OUTFT13"); break;
			default: break;
			}
		}
		if (strToPrint == nil)
			continue;
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::Reset();
		CFont::SetJustify(TEXT_CENTRE);
		CFont::SetColour(
			cColour(aMessages[i].m_color.r, aMessages[i].m_color.g, aMessages[i].m_color.b, aMessages[i].m_color.a));
		CFont::PrintString(strToPrint, aMessages[i].m_pos.x, aMessages[i].m_pos.y);
	}
	NumMessages = 0;
}

CPickup *
CPickups::FindPickUpForThisObject(CObject *object)
{
	for (int i = 0; i < NUMPICKUPS; i++) {
		if (aPickUps[i].m_eType != PICKUP_NONE &&
			(aPickUps[i].m_pObject == object || aPickUps[i].m_pExtraObject == object))
			return &aPickUps[i];
	}
	return nil;
}

void
CPickups::RemoveUnnecessaryPickups(const CVector &center, float radius)
{
	for (int i = 0; i < NUMPICKUPS; i++) {
		uint8 type = aPickUps[i].m_eType;
		//! MAYBE: three times continue, needed for the match
		if (type == PICKUP_ONCE_TIMEOUT) {
			if (!IsWithinDistance(aPickUps[i].m_vecPos, center, radius))
				continue;
		} else if (type == PICKUP_MONEY) {
			if (!IsWithinDistance(aPickUps[i].m_vecPos, center, radius))
				continue;
		} else
			continue;
		aPickUps[i].GetRidOfObjects();
		aPickUps[i].m_bRemoved = true;
		aPickUps[i].m_eType = PICKUP_NONE;
	}
}

void
CPed::CreateDeadPedMoney()
{
	//! GUESS: unused, inferred from the size of the frame
	CVector pos;
	if (!CGame::nastyGame)
		return;
	int mi = GetModelIndex();
	if (mi == MI_COP)
		return;
	if (mi == MI_SWAT)
		return;
	if (mi == MI_FBI)
		return;
	if (mi == MI_ARMY)
		return;
	if (mi == MI_MEDIC)
		return;
	if (mi == MI_FIREMAN)
		return;
	if (mi == MI_BCOP)
		return;
	if (mi == MI_GANG4A)
		return;
	if (mi == MI_GANG4B)
		return;
	if ((CharCreatedBy == MISSION_CHAR && !bMoneyHasBeenGivenByScript) || InVehicle())
		return;

	if (m_nPedMoney < 10)
		return;

	CPickups::CreateSomeMoney(GetPosition(), m_nPedMoney);
	m_nPedMoney = 0;
}

void
CPickups::CreateSomeMoney(CVector pos, int money)
{
	bool found;

	int pickupCount = Min(money / 30 + 1, 4);
	int moneyPerPickup = money / pickupCount;

	for (int i = 0; i < pickupCount; i++) {
		pos.x += 1.5f * sinf((CGeneral::GetRandomNumber() & 0xFF) * (PI / 128));
		pos.y += 1.5f * cosf((CGeneral::GetRandomNumber() & 0xFF) * (PI / 128));
		pos.z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &found) + 0.5f;
		if (found) {
			GenerateNewOne(pos, gpModelIndices->MI_MONEY, PICKUP_MONEY,
				moneyPerPickup + (CGeneral::GetRandomNumber() & 3), 0, false, nil);
		}
	}
}

void
CPed::CreateDeadPedWeaponPickups()
{
	CVector pickupPos;

	if (InVehicle())
		return;

	CVector unused1, unused2; // 0x20 bytes of the stack that the code does not touch
	for (int16 i = 0; i < TOTAL_WEAPON_SLOTS; i++) {
		if (m_weapons[i].GetWeaponType() == WEAPONTYPE_UNARMED ||
			m_weapons[i].GetWeaponType() == WEAPONTYPE_DETONATOR ||
			(m_weapons[i].GetAmmoTotal() == 0 && !m_weapons[i].IsTypeMelee()))
			continue;
		CWeapon *weapon = &GetWeapon(i);
		CreateDeadPedPickupCoors(&pickupPos.x, &pickupPos.y, &pickupPos.z);
		pickupPos.z += 0.3f;
		if (!CPickups::TryToMerge_WeaponType(pickupPos, weapon->m_eWeaponType, PICKUP_ONCE_TIMEOUT,
				MinV(weapon->GetAmmoTotal(), AmmoForWeapon_OnStreet[weapon->m_eWeaponType] / 2), false))
			CPickups::GenerateNewOne_WeaponType(pickupPos, weapon->m_eWeaponType, PICKUP_ONCE_TIMEOUT,
				MinV(weapon->GetAmmoTotal(), AmmoForWeapon_OnStreet[weapon->m_eWeaponType] / 2), false, nil);
	}
	ClearWeapons();
}

void
CPed::CreateDeadPedPickupCoors(float *x, float *y, float *z)
{
	bool found;
	CVector pickupPos;

	for (int i = 0; i < 32; i++) {
		pickupPos = GetPosition();
		pickupPos.x += 1.5f * sinf((CGeneral::GetRandomNumber() & 0xFF) * (PI / 128));
		pickupPos.y += 1.5f * cosf((CGeneral::GetRandomNumber() & 0xFF) * (PI / 128));
		pickupPos.z = CWorld::FindGroundZFor3DCoord(pickupPos.x, pickupPos.y, pickupPos.z, &found) + 0.5f;

		if (!found)
			continue;

		CVector pedPos = GetPosition();
		pedPos.z += 0.3f;

		// outer edge of the pickup
		CVector pickupPos2 = pickupPos;
		pickupPos2 = pedPos +
			((pickupPos2 - pedPos).Magnitude() + 0.4f) / (pickupPos2 - pedPos).Magnitude() * (pickupPos2 - pedPos);

		float distToPlayer = Sqrt(SQR(pickupPos.x - FindPlayerCoors().x) + SQR(pickupPos.y - FindPlayerCoors().y));
		if (distToPlayer > 2.0f || i > 32 / 2) {
			if (i > 32 / 2 || !CPickups::TestForPickupsInBubble(pickupPos, 1.3f)) {
				if (CWorld::GetIsLineOfSightClear(
						pickupPos2, pedPos, true, i < 32 / 2, false, i < 32 / 2, false, false, false)) {
					if (i > 32 / 2 ||
						!CWorld::TestSphereAgainstWorld(
							pickupPos, 1.2f, nil, false, true, false, false, false, false, false, false)) {
						*x = pickupPos.x;
						*y = pickupPos.y;
						*z = pickupPos.z;
						return;
					}
				}
			}
		}
	}
	*x = GetPosition().x;
	*y = GetPosition().y;
	*z = GetPosition().z + 0.4f;
}

bool
CPickups::TestForPickupsInBubble(CVector pos, float range)
{
	for (int i = 0; i < NUMPICKUPS; i++) {
		if (IsWithinDistance(aPickUps[i].m_vecPos, pos, range))
			return true;
	}
	return false;
}

bool
CPickups::GivePlayerGoodiesWithPickUpMI(uint16 modelIndex, int32 playerIndex)
{
	CPlayerPed *player;

	if (playerIndex > 0)
		player = CWorld::Players[playerIndex].m_pPed;
	else
		player = CWorld::Players[CWorld::PlayerInFocus].m_pPed;

	if (modelIndex == gpModelIndices->MI_PICKUP_ADRENALINE) {
		player->m_bAdrenalineActive = true;
		player->m_nAdrenalineTime = CTimer::GetTimeInMilliseconds() + 20000;
		player->m_fCurrentStamina = player->m_fMaxStamina;
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_ADRENALINE, 0);
		return true;
	} else if (modelIndex == gpModelIndices->MI_PICKUP_BODYARMOUR) {
		player->m_fArmour = CWorld::Players[playerIndex].m_nMaxArmour;
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_ARMOUR, 0);
		return true;
	} else if (modelIndex == gpModelIndices->MI_PICKUP_INFO) {
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
		return true;
	} else if (modelIndex == gpModelIndices->MI_PICKUP_HEALTH) {
		player->m_fHealth = CWorld::Players[playerIndex].m_nMaxHealth;
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_HEALTH, 0);
		return true;
	} else if (modelIndex == gpModelIndices->MI_PICKUP_BONUS) {
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
		return true;
	} else if (modelIndex == gpModelIndices->MI_PICKUP_BRIBE) {
		int32 level = Max(0, FindPlayerPed()->m_Wanted.m_nWantedLevel - 1);
		player->SetWantedLevel(level);
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
		return true;
	} else if (modelIndex == gpModelIndices->MI_PICKUP_KILLFRENZY ||
		modelIndex == gpModelIndices->MI_PICKUP_RAMPAGE_COMPLETED) {
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
		if (modelIndex == gpModelIndices->MI_PICKUP_KILLFRENZY)
			bLastPickupWasKillFrenzy = true;
		else
			bLastPickupWasKillFrenzy = false;
		return true;
	}
	if (modelIndex == gpModelIndices->MI_PICKUP_GOOD_CAR) {
		if (!FindPlayerPed()->m_pMyVehicle)
			return true;
		if (player->InVehicle()) {
			CMessages::AddBigMessage(TheText.Get("MRCPU01"), 1000, 1);
			tNetVehicleMessage message(gNetMsgRepairCar);
			message.m_vehicle = gNetGame.FindStates(FindPlayerPed()->m_pMyVehicle)->GetNumber();
			SendNetVehicleMessage(message, message.m_player, tNetTime(), true);
		}
		return true;
	}
	if (modelIndex == gpModelIndices->MI_PICKUP_BAD_CAR) {
		if (player->InVehicle()) {
			CMessages::AddBigMessage(TheText.Get("MRCPU06"), 1000, 1);
			FindPlayerPed()->GiveCarHandling(30000);
		}
		return true;
	}
	return false;
}

void
CPickups::PassTime(uint32 time)
{
	for (int i = 0; i < NUMPICKUPS; i++) {
		if (aPickUps[i].m_eType != PICKUP_NONE && aPickUps[i].m_eType != PICKUP_ASSET_REVENUE) {
			if (aPickUps[i].m_nTimer > time)
				aPickUps[i].m_nTimer -= time;
			else
				aPickUps[i].m_nTimer = 0;
		}
	}
}

void
CPickup::GiveUsAPickUpObject(CObject **ppObject, CObject **ppExtraObject, int32 handle, int32 extraHandle)
{
	CObject *&object = *ppObject;
	CObject *&extraObject = *ppExtraObject;

	object = extraObject = nil;

	int16 modelId = -1;
	if (CModelInfo::GetModelInfo(m_eModelIndex)->m_type == MITYPE_WEAPON) {
		CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(
			(eWeaponType)((CWeaponModelInfo *)CModelInfo::GetModelInfo(m_eModelIndex))->GetWeaponInfo());
		modelId = weaponInfo->m_nModelId;
		if (modelId == m_eModelIndex)
			modelId = weaponInfo->m_nModel2Id;
	}

	if (handle >= 0) {
		CPools::MakeSureSlotInObjectPoolIsEmpty(handle);
		if (extraHandle >= 0)
			CPools::MakeSureSlotInObjectPoolIsEmpty(extraHandle);
		if (object == nil)
			object = new (handle << 8) CObject(m_eModelIndex, false);

		if (extraHandle >= 0 && modelId != -1 && extraObject == nil)
			extraObject = new (extraHandle << 8) CObject(modelId, false);
	} else {
		object = new CObject(m_eModelIndex, false);
		if (modelId != -1)
			extraObject = new CObject(modelId, false);
	}

	if (object == nil)
		return;
	object->ObjectCreatedBy = MISSION_OBJECT;
	object->SetPosition(m_vecPos);
	object->SetOrientation(0.0f, 0.0f, -HALFPI);
	object->UpdateRW();
	object->UpdateRslNode();

	object->bAffectedByGravity = false;
	object->SetExplosionProof(true);
	object->SetUsesCollision(false);
	object->SetIsPickup(true);
	object->SetAmmoCollected(m_bWasAmmoCollected);
	object->bHasPreRenderEffects = true;

	if (extraObject) {
		extraObject->ObjectCreatedBy = MISSION_OBJECT;
		extraObject->SetPosition(m_vecPos);
		extraObject->SetOrientation(0.0f, 0.0f, -HALFPI);
		extraObject->UpdateRW();
		extraObject->UpdateRslNode();

		extraObject->bAffectedByGravity = false;
		extraObject->SetExplosionProof(true);
		extraObject->SetUsesCollision(false);
		extraObject->SetIsPickup(true);
		extraObject->SetAmmoCollected(true);
		extraObject->bHasPreRenderEffects = true;
		extraObject->m_nBonusValue = 0;
		extraObject->SetPickupObjWithMessage(false);
		extraObject->SetOutOfStock(false);
	}

	if (m_eModelIndex == gpModelIndices->MI_PICKUP_BONUS)
		object->SetBonusValue(m_nQuantity);
	else if (m_eModelIndex == gpModelIndices->MI_PICKUP_CLOTHES)
		object->SetBonusValue(m_nQuantity);
	else
		object->m_nBonusValue = 0;

	switch (m_eType) {
	case PICKUP_IN_SHOP:
		object->SetPickupObjWithMessage(true);
		object->SetOutOfStock(false);
		if (m_eModelIndex != gpModelIndices->MI_PICKUP_HEALTH && m_eModelIndex != gpModelIndices->MI_PICKUP_ADRENALINE)
			object->SetCostValue(CostOfWeapon[CPickups::WeaponForModel(m_eModelIndex)]);
		else
			object->m_nCostValue = 0;
		break;
	case PICKUP_ON_STREET:
	case PICKUP_ONCE:
	case PICKUP_ONCE_TIMEOUT:
	case PICKUP_ONCE_TIMEOUT_SLOW:
	case PICKUP_COLLECTABLE1:
	case PICKUP_MONEY:
	case PICKUP_FLOATINGPACKAGE:
	case PICKUP_ON_STREET_SLOW:
	case PICKUP_ASSET_REVENUE:
	case PICKUP_PROPERTY_LOCKED:
	case PICKUP_PROPERTY_FORSALE:
	case PICKUP_15:
	case PICKUP_ONCE_TIMEOUT_SECONDS:
		object->SetPickupObjWithMessage(false);
		object->SetOutOfStock(false);
		break;
	case PICKUP_IN_SHOP_OUT_OF_STOCK:
		object->SetPickupObjWithMessage(false);
		object->SetOutOfStock(true);
		object->bRenderScorched = true;
		break;
	}
}

void
CPickups::AddToCollectedPickupsArray(int32 index)
{
	aPickUpsCollected[CollectedPickUpIndex] = GetUniquePickupIndex(index);
	if (++CollectedPickUpIndex >= NUMCOLLECTEDPICKUPS)
		CollectedPickUpIndex = 0;
}

int32
CPickups::GetNewUniquePickupIndex(int32 slot)
{
	if (aPickUps[slot].m_nIndex < 0xFFFE)
		aPickUps[slot].m_nIndex++;
	else
		aPickUps[slot].m_nIndex = 1;
	return slot | (aPickUps[slot].m_nIndex << 16);
}

int32
CPickups::GetActualPickupIndex(int32 index)
{
	//! MAYBE: taken before the test for -1, needed for the match
	uint16 slot = index & 0xFFFF;
	if (index != -1) {
		if ((uint32)index >> 16 == aPickUps[slot].m_nIndex)
			return slot;
		return -1;
	}
	return -1;
}

void
CPickups::RemoveAllPickupsOfACertainWeaponGroupWithNoAmmo(eWeaponType weaponType)
{
	int32 weaponSlot = CWeaponInfo::GetWeaponInfo(weaponType)->m_nWeaponSlot;
	if (CWeaponInfo::IsWeaponSlotAmmoMergeable(weaponSlot)) {
		for (int slot = 0; slot < NUMPICKUPS; slot++) {
			if (aPickUps[slot].m_eType == PICKUP_ONCE || aPickUps[slot].m_eType == PICKUP_ONCE_TIMEOUT ||
				aPickUps[slot].m_eType == PICKUP_ONCE_TIMEOUT_SLOW) {
				if (aPickUps[slot].m_pObject) {
					if (weaponSlot ==
							CWeaponInfo::GetWeaponInfo(WeaponForModel(aPickUps[slot].m_pObject->GetModelIndex()))
								->m_nWeaponSlot &&
						aPickUps[slot].m_nQuantity == 0) {
						CWorld::Remove(aPickUps[slot].m_pObject);
						delete aPickUps[slot].m_pObject;
						aPickUps[slot].m_bRemoved = true;
						aPickUps[slot].m_pObject = nil;
						aPickUps[slot].m_eType = PICKUP_NONE;
					}
				}
			}
		}
	}
}

bool
CPickups::CanPickUpInCar(uint32 model)
{
	if (model == gpModelIndices->MI_PICKUP_BRIBE)
		return true;
	if (model == gpModelIndices->MI_PICKUP_CAMERA || model == gpModelIndices->MI_PICKUP_GOOD_CAR ||
		model == gpModelIndices->MI_PICKUP_BAD_CAR || model == gpModelIndices->MI_PICKUP_MEGADAMAGE ||
		model == gpModelIndices->MI_PICKUP_REGENERATOR || model == gpModelIndices->MI_PICKUP_INVISIBLE)
		return true;
	return false;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
// clang-format off
uint16 AmmoForWeapon[40] = {
	0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 8, 8, 8, 8, 8, 8, 8, 68, 24, 32, 28, 20, 200, 120, 120, 120, 120, 120, 40,
	28, 8, 300, 200, 1000, 1, 400, 36, 1
};	// 0x486890
uint16 AmmoForWeapon_OnStreet[40] = {
	0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 4, 4, 4, 4, 4, 4, 4, 34, 12, 16, 14, 10, 100, 60, 60, 60, 60, 60, 20, 14,
	4, 150, 100, 500, 1, 400, 36, 1
};	// 0x4868E0
int16 CostOfWeapon[42] = {
	0, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 360, 1000, 3000, 3000, 1000, 400, 9000, 240, 400, 1500, 1500,
	1250, 800, 600, 650, 1200, 5400, 4200, 6000, 10000, 8000, 5500, 8000, 10000, 1000, 11000, 500, 500, 20, 240
};	// 0x486930
int32 unk_486984 = 0; // not used
int32 CollectPickupBuffer = 0;
// clang-format on
tPickupColor aPickupColors[47] = { { 128, 128, 128, 1.0f }, { 128, 128, 128, 1.0f }, { 97, 194, 247, 1.0f },
	{ 97, 194, 247, 1.0f }, { 97, 194, 247, 1.0f }, { 97, 194, 247, 1.0f }, { 97, 194, 247, 1.0f },
	{ 97, 194, 247, 1.0f }, { 97, 194, 247, 1.0f }, { 97, 194, 247, 1.0f }, { 97, 194, 247, 1.0f },
	{ 97, 194, 247, 1.0f }, { 27, 89, 130, 1.0f }, { 27, 89, 130, 1.0f }, { 27, 89, 130, 1.0f }, { 27, 89, 130, 1.0f },
	{ 27, 89, 130, 1.0f }, { 27, 89, 130, 1.0f }, { 27, 89, 130, 1.0f }, { 149, 194, 24, 1.0f }, { 149, 194, 24, 1.0f },
	{ 45, 155, 90, 1.0f }, { 45, 155, 90, 1.0f }, { 45, 155, 90, 1.0f }, { 255, 227, 79, 1.0f }, { 255, 227, 79, 1.0f },
	{ 255, 227, 79, 1.0f }, { 255, 227, 79, 1.0f }, { 254, 137, 0, 1.0f }, { 254, 137, 0, 1.0f },
	{ 249, 131, 215, 1.0f }, { 249, 131, 215, 1.0f }, { 164, 40, 178, 1.0f }, { 164, 40, 178, 1.0f },
	{ 164, 40, 178, 1.0f }, { 164, 40, 178, 1.0f }, { 69, 69, 69, 1.0f }, { 69, 69, 69, 1.0f }, { 69, 69, 69, 1.0f },
	{ 69, 69, 69, 1.0f }, { 255, 100, 100, 1.0f }, { 128, 255, 128, 1.0f }, { 100, 100, 255, 1.0f },
	{ 255, 255, 100, 1.0f }, { 255, 100, 100, 1.0f }, { 100, 255, 100, 1.0f }, { 255, 255, 255, 1.0f } }; // 0x486990
CPickup CPickups::aPickUps[336];
CVector CPickups::StaticCamCoors;
int32 CPickups::aPickUpsCollected[20];
tPickupMessage CPickups::aMessages[16];
