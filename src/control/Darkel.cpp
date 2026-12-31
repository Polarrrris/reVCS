// Darkel.cpp: rampages (kill frenzies)
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "tinyxml.h"
#include "darkel.h"
#include "ped.h"
#include "vehicle.h"
#include "population.h"
#include "playerinfo.h"
#include "wanted.h"
#include "timer.h"
#include "dmaudio.h"
#include "stats.h"
#include "font.h"
#include "text.h"
#include "hud.h"
#include "camera.h"
#include "world.h"
#include "modelinfo.h"
#include "weaponeffects.h"
#include "general.h"
#include "main.h"
#include "pickups.h"
#include "audio_enums.h"

extern char gString[];
extern uint16 gUString[];

#define FRENZY_ANY_PED -1
#define FRENZY_ANY_CAR -2

int32 CDarkel::WeaponType;
uint16 CDarkel::Status;
int32 CDarkel::TimeOfFrenzyStart;
int32 CDarkel::TimeLimit;
bool CDarkel::bStandardSoundAndMessages;
int32 CDarkel::KillsNeeded;
int32 CDarkel::PreviousTime;
bool CDarkel::bProperKillFrenzy;
uint16 *CDarkel::pStartMessage;
int32 CDarkel::KillsTotal;
int32 CDarkel::ModelToKill;
bool CDarkel::bNeedHeadShot;
int32 CDarkel::ModelToKill2;
int32 CDarkel::ModelToKill3;
int32 CDarkel::ModelToKill4;
int32 CDarkel::InterruptedWeaponType;
int32 CDarkel::AmmoInterruptedWeapon;
int32 CDarkel::InterruptedWeaponSelected;
int16 CDarkel::RegisteredKills[NUM_REGISTERED_KILLS];

void
CDarkel::Init()
{
	Status = KILLFRENZY_NONE;
}

void
CDarkel::Update()
{
	if (Status != KILLFRENZY_ONGOING)
		return;

	int32 frameTime = TimeLimit - (CTimer::GetTimeInMilliseconds() - TimeOfFrenzyStart);
	if (frameTime <= 0 && TimeLimit >= 0) {
		Status = KILLFRENZY_FAILED;
		CPopulation::m_AllRandomPedsThisType = -1;
		TimeOfFrenzyStart = CTimer::GetTimeInMilliseconds();
		if (bStandardSoundAndMessages)
			DMAudio.PlayFrontEndSound(SOUND_RAMPAGE_FAILED, 0);
		DealWithWeaponChangeAtEndOfFrenzy();
	} else {
		int32 prevTime = frameTime / 1000;
		if (prevTime != PreviousTime) {
			if (PreviousTime < 12)
				DMAudio.PlayFrontEndSound(SOUND_CLOCK_TICK, prevTime);
			PreviousTime = prevTime;
		}
	}

	if (KillsNeeded <= 0) {
		Status = KILLFRENZY_PASSED;
		CPopulation::m_AllRandomPedsThisType = -1;
		if (bProperKillFrenzy && CPickups::bLastPickupWasKillFrenzy)
			CStats::AnotherKillFrenzyPassed();
		TimeOfFrenzyStart = CTimer::GetTimeInMilliseconds();
		FindPlayerPed()->SetWantedLevel(0);
		DealWithWeaponChangeAtEndOfFrenzy();
		if (bStandardSoundAndMessages)
			DMAudio.PlayFrontEndSound(SOUND_RAMPAGE_PASSED, 0);
	}
}

void
CDarkel::DrawMessages()
{
	uint32 timePassedSinceStart;
	switch (Status) {
	case KILLFRENZY_ONGOING: {
		CFont::SetJustify(TEXT_CENTRE | TEXT_MIDDLE);
		timePassedSinceStart = CTimer::GetTimeInMilliseconds() - TimeOfFrenzyStart;
		if (bStandardSoundAndMessages) {
			if (timePassedSinceStart >= 3000)
				if (timePassedSinceStart < 11000) {
					CFont::SetFontStyle(FONT_BANK);
					CFont::SetColour(cColour(255, 255, 128, CalcFade(timePassedSinceStart, 3000, 11000)));
					if (pStartMessage)
						CFont::PrintString(pStartMessage, 0, 0);
				}
		} else {
			if (timePassedSinceStart < 8000) {
				CFont::SetFontStyle(FONT_BANK);
				CFont::SetColour(cColour(255, 255, 128, CalcFade(timePassedSinceStart, 0, 8000)));
				if (pStartMessage)
					CFont::PrintString(pStartMessage, 0, 0);
			}
		}
		REPLAY(HudPlace(1, -1);)
		if (TimeLimit >= 0) {
			uint32 timeLeft = TimeLimit;
			timeLeft -= CTimer::GetTimeInMilliseconds() - TimeOfFrenzyStart;
			if (timeLeft > 4000 || CTimer::GetFrameCounter() & 1)
				DrawTimer(timeLeft, CRGBA(237, 130, 180, 255));
		}
		if (KillsNeeded != -1) {
			sprintf(gString, "%d/%d", Max(0, KillsTotal - KillsNeeded), Max(0, KillsTotal));
			CHud::Instance()->UseTimerCounterFontSettings();
			AsciiToUnicode(gString, gUString);
			uint8 alpha = CHud::Instance()->GetHudAlpha();
			float y = 120.0f;
			float x = 456.0f;
			CFont::SetColour(cColour(200, 200, 200, alpha));
			CFont::SetProportional(false);
			float width = CFont::GetLineWidth(gUString, nil, 0, cTextRect(0.0f, 0.0f, 478.0f, 270.0f), true) + 4;
			CFont::SetRect(cTextRect(0.0f, y, x, CFont::GetLineHeight() + y));
			x -= width;
			CFont::PrintString(gUString, 0, 0);
			CFont::SetProportional(true);
			CFont::SetRect(cTextRect(0.0f, y, x, CFont::GetLineHeight() + y));
			CFont::PrintString(TheText.Get("KILLS"), 0, 0);
		}
		REPLAY(HudPlace(0, 0);)
		break;
	}
	case KILLFRENZY_FAILED: break;
	case KILLFRENZY_PASSED:
		if (bStandardSoundAndMessages) {
			timePassedSinceStart = CTimer::GetTimeInMilliseconds() - TimeOfFrenzyStart;
			if (timePassedSinceStart < 5000) {
				uint16 *text = TheText.Get("KF_3");
				CFont::SetFontStyle(FONT_BANK);
				CFont::SetJustify(TEXT_CENTRE);
				CFont::SetColour(cColour(128, 255, 128, CalcFade(timePassedSinceStart, 0, 5000)));
				CFont::PrintString(text, 0, 161.0f - timePassedSinceStart * 0.01f);
			}
		}
		break;
	}
}

void
CDarkel::DrawTimer(uint32 time, const CRGBA &colour)
{
	sprintf(gString, "%d:%02d", time / 60000, time % 60000 / 1000);
	CHud::Instance()->UseTimerCounterFontSettings();
	cColour color(colour.r, colour.g, colour.b, colour.a);
	color.a = CHud::Instance()->GetHudAlpha();
	CFont::SetColour(color);
	AsciiToUnicode(gString, gUString);
	CHud::Instance()->UseTimerCounterFontSettings();
	float x = 456.0f;
	float y = 100.0f;
	CFont::SetProportional(false);
	float width = CFont::GetLineWidth(gUString, nil, 0, cTextRect(0.0f, 0.0f, 478.0f, 270.0f), true) + 4;
	CFont::SetProportional(true);
	CFont::SetRect(cTextRect(0.0f, y, x - width, CFont::GetLineHeight() + y));
	CFont::PrintString(TheText.Get("TIME"), 0, 0);
	CFont::SetColour(color);
	CFont::SetProportional(false);
	CFont::SetRect(cTextRect(0.0f, y, x, CFont::GetLineHeight() + y));
	CFont::PrintString(gUString, 0, 0);
	CVector unused1, unused2; // proved by the size of the stack only
}

uint16
CDarkel::ReadStatus()
{
	return Status;
}

bool
CDarkel::FrenzyOnGoing()
{
	return Status == KILLFRENZY_ONGOING;
}

void
CDarkel::ResetOnPlayerDeath()
{
	if (Status != KILLFRENZY_ONGOING)
		return;
	Status = KILLFRENZY_FAILED;
	CPopulation::m_AllRandomPedsThisType = -1;
	TimeOfFrenzyStart = CTimer::GetTimeInMilliseconds();
	DealWithWeaponChangeAtEndOfFrenzy();
}

void
CDarkel::RegisterKillByPlayer(CPed *victim, eWeaponType weapon, bool headshot)
{
	if (Status == KILLFRENZY_ONGOING &&
		(weapon == WeaponType || weapon == WEAPONTYPE_UZI_DRIVEBY && WeaponType == WEAPONTYPE_UZI ||
			weapon == WEAPONTYPE_RAMMEDBYCAR && WeaponType == WEAPONTYPE_RUNOVERBYCAR ||
			weapon == WEAPONTYPE_RUNOVERBYCAR && WeaponType == WEAPONTYPE_RAMMEDBYCAR ||
			weapon == WEAPONTYPE_ROCKET && WeaponType == WEAPONTYPE_ROCKETLAUNCHER ||
			weapon == WEAPONTYPE_FLAMETHROWER && WeaponType == WEAPONTYPE_MOLOTOV ||
			weapon == WEAPONTYPE_GRENADE && WeaponType == WEAPONTYPE_DETONATOR_GRENADE)) {
		if (ModelToKill == FRENZY_ANY_PED || victim->GetModelIndex() == ModelToKill ||
			victim->GetModelIndex() == ModelToKill2 || victim->GetModelIndex() == ModelToKill3 ||
			victim->GetModelIndex() == ModelToKill4) {
			if (!bNeedHeadShot || headshot) {
				KillsNeeded--;
				DMAudio.PlayFrontEndSound(SOUND_RAMPAGE_KILL, 0);
			}
		}
	}
	RegisteredKills[victim->GetModelIndex()]++;
	CStats::PeopleKilledByPlayer++;
	if (victim->bChrisCriminal)
		CStats::PedsKilledOfThisType[PEDTYPE_CRIMINAL]++;
	else
		CStats::PedsKilledOfThisType[victim->m_nPedType]++;
	if (headshot)
		CStats::HeadsPopped++;
	CStats::KillsSinceLastCheckpoint++;
}

void
CDarkel::RegisterKillNotByPlayer(CPed *, eWeaponType)
{
	CStats::PeopleKilledByOthers++;
}

void
CDarkel::RegisterCarBlownUpByPlayer(CVehicle *vehicle)
{
	if (Status == KILLFRENZY_ONGOING) {
		if (ModelToKill == FRENZY_ANY_CAR || vehicle->GetModelIndex() == ModelToKill ||
			vehicle->GetModelIndex() == ModelToKill2 || vehicle->GetModelIndex() == ModelToKill3 ||
			vehicle->GetModelIndex() == ModelToKill4) {
			KillsNeeded--;
			DMAudio.PlayFrontEndSound(SOUND_RAMPAGE_CAR_BLOWN, 0);
		}
	}
	RegisteredKills[vehicle->GetModelIndex()]++;
	switch (vehicle->GetVehicleAppearance()) {
	case VEHICLE_APPEARANCE_BOAT: CStats::BoatsExploded++; break;
	case VEHICLE_APPEARANCE_CAR:
	case VEHICLE_APPEARANCE_BIKE: CStats::CarsExploded++; break;
	case VEHICLE_APPEARANCE_HELI:
	case VEHICLE_APPEARANCE_PLANE: CStats::HelisDestroyed++; break;
	}
}

// Without a number of kills: called for a pickup of the multiplayer games (0x30b6a8)
void
CDarkel::StartFrenzy(eWeaponType weaponType, int32 time)
{
	WeaponType = weaponType;
	Status = KILLFRENZY_ONGOING;
	KillsNeeded = -1;
	ModelToKill = 0;
	ModelToKill2 = 0;
	ModelToKill3 = 0;
	ModelToKill4 = 0;
	pStartMessage = nil;

	if (pStartMessage == TheText.Get("PAGE_00")) {
		bProperKillFrenzy = true;
		pStartMessage = nil;
	} else
		bProperKillFrenzy = false;

	bStandardSoundAndMessages = true;
	bNeedHeadShot = false;
	CPickups::bLastPickupWasKillFrenzy = false;
	TimeLimit = time;
	TimeOfFrenzyStart = CTimer::GetTimeInMilliseconds();
	PreviousTime = time / 1000;

	if (WeaponType < WEAPONTYPE_TOTALWEAPONS) {
		uint8 slot = CWeaponInfo::GetWeaponInfo((eWeaponType)WeaponType)->m_nWeaponSlot;
		InterruptedWeaponType = FindPlayerPed()->m_weapons[slot].GetType();
		AmmoInterruptedWeapon = FindPlayerPed()->m_weapons[slot].GetAmmoTotal();
		InterruptedWeaponSelected = FindPlayerPed()->GetWeapon()->GetType();
		if (InterruptedWeaponType)
			CModelInfo::GetModelInfo(CWeaponInfo::GetWeaponInfo((eWeaponType)InterruptedWeaponType)->m_nModelId)
				->AddRef();
		FindPlayerPed()->m_multiplayerFlags |= 8;
		FindPlayerPed()->RemoveWeaponAnims(InterruptedWeaponType, -1000.0f);
		FindPlayerPed()->GiveWeapon((eWeaponType)WeaponType, 30000);
		FindPlayerPed()->SetCurrentWeapon((eWeaponType)WeaponType);
		FindPlayerPed()->MakeChangesForNewWeapon((eWeaponType)WeaponType);
		if (FindPlayerVehicle()) {
			FindPlayerPed()->SetCurrentWeapon(FindPlayerPed()->m_nSelectedWepSlot);
			FindPlayerPed()->SetAmmo((eWeaponType)FindPlayerPed()->GetWeapon()->GetWeaponType(),
				Min(FindPlayerPed()->GetWeapon()->GetAmmoTotal(),
					CWeaponInfo::GetWeaponInfo(FindPlayerPed()->GetWeapon()->m_eWeaponType)->m_nAmountofAmmunition));
			FindPlayerPed()->ClearWeaponTarget(false);
		}
	}
	if (bStandardSoundAndMessages)
		DMAudio.PlayFrontEndSound(SOUND_RAMPAGE_START, 0);
}

void
CDarkel::StartFrenzy(eWeaponType weaponType, int32 time, uint16 kill, int32 modelId0, uint16 *text, int32 modelId2,
	int32 modelId3, int32 modelId4, bool standardSound, bool needHeadShot)
{
	eWeaponType fixedWeapon;
	if (weaponType == WEAPONTYPE_UZI_DRIVEBY)
		fixedWeapon = WEAPONTYPE_UZI;
	else if (weaponType == WEAPONTYPE_RAMMEDBYCAR || weaponType == WEAPONTYPE_RUNOVERBYCAR)
		fixedWeapon = WEAPONTYPE_UNARMED;
	else
		fixedWeapon = weaponType;

	Status = KILLFRENZY_ONGOING;
	WeaponType = weaponType;
	KillsTotal = KillsNeeded = kill;
	ModelToKill = modelId0;
	ModelToKill2 = modelId2;
	ModelToKill3 = modelId3;
	ModelToKill4 = modelId4;
	pStartMessage = text;

	if (pStartMessage == TheText.Get("PAGE_00")) {
		bProperKillFrenzy = true;
		pStartMessage = nil;
	} else
		bProperKillFrenzy = false;

	bStandardSoundAndMessages = standardSound;
	bNeedHeadShot = needHeadShot;
	TimeLimit = time;
	TimeOfFrenzyStart = CTimer::GetTimeInMilliseconds();
	PreviousTime = time / 1000;

	if (fixedWeapon < WEAPONTYPE_TOTALWEAPONS) {
		CWeaponInfo *info;
		if (weaponType == WEAPONTYPE_UZI_DRIVEBY)
			info = CWeaponInfo::GetWeaponInfo(WEAPONTYPE_UZI);
		else if (weaponType == WEAPONTYPE_RAMMEDBYCAR || weaponType == WEAPONTYPE_RUNOVERBYCAR)
			info = CWeaponInfo::GetWeaponInfo(WEAPONTYPE_UNARMED);
		else
			info = CWeaponInfo::GetWeaponInfo(weaponType);
		uint8 slot = info->m_nWeaponSlot;
		InterruptedWeaponType = FindPlayerPed()->m_weapons[slot].GetType();
		AmmoInterruptedWeapon = FindPlayerPed()->m_weapons[slot].GetAmmoTotal();
		InterruptedWeaponSelected = FindPlayerPed()->GetWeapon()->GetType();
		if (InterruptedWeaponType)
			CModelInfo::GetModelInfo(CWeaponInfo::GetWeaponInfo((eWeaponType)InterruptedWeaponType)->m_nModelId)
				->AddRef();
		FindPlayerPed()->RemoveWeaponAnims(InterruptedWeaponType, -1000.0f);
		FindPlayerPed()->GiveWeapon(fixedWeapon, 30000);
		FindPlayerPed()->SetCurrentWeapon(fixedWeapon);
		FindPlayerPed()->MakeChangesForNewWeapon(fixedWeapon);
		if (FindPlayerVehicle()) {
			FindPlayerPed()->SetCurrentWeapon(FindPlayerPed()->m_nSelectedWepSlot);
			FindPlayerPed()->SetAmmo((eWeaponType)FindPlayerPed()->GetWeapon()->GetWeaponType(),
				Min(FindPlayerPed()->GetWeapon()->GetAmmoTotal(),
					CWeaponInfo::GetWeaponInfo(FindPlayerPed()->GetWeapon()->m_eWeaponType)->m_nAmountofAmmunition));
			FindPlayerPed()->ClearWeaponTarget(false);
		}
	}
	if (bStandardSoundAndMessages)
		DMAudio.PlayFrontEndSound(SOUND_RAMPAGE_START, 0);
}

void
CDarkel::ResetModelsKilledByPlayer()
{
	for (int32 i = 0; i < NUM_REGISTERED_KILLS; i++)
		RegisteredKills[i] = 0;
}

int16
CDarkel::QueryModelsKilledByPlayer(int32 modelId)
{
	return RegisteredKills[modelId];
}

uint8
CDarkel::CalcFade(uint32 time, uint32 start, uint32 end)
{
	if (time < start || time > end)
		return 0;
	if (time < start + 500)
		return 255 * (time - start) / 500;
	else if (time > end - 500)
		return 255 * (end - time) / 500;
	else
		return 255;
}

void
CDarkel::DealWithWeaponChangeAtEndOfFrenzy()
{
	eWeaponType fixedWeapon;
	if (WeaponType == WEAPONTYPE_UZI_DRIVEBY)
		fixedWeapon = WEAPONTYPE_UZI;
	else if (WeaponType == WEAPONTYPE_RAMMEDBYCAR || WeaponType == WEAPONTYPE_RUNOVERBYCAR)
		fixedWeapon = WEAPONTYPE_UNARMED;
	else
		fixedWeapon = (eWeaponType)WeaponType;

	if (fixedWeapon < WEAPONTYPE_TOTALWEAPONS && InterruptedWeaponType)
		CModelInfo::GetModelInfo(CWeaponInfo::GetWeaponInfo((eWeaponType)InterruptedWeaponType)->m_nModelId)
			->RemoveRef();

	if (fixedWeapon < WEAPONTYPE_TOTALWEAPONS) {
		uint8 slot = CWeaponInfo::GetWeaponInfo(fixedWeapon)->m_nWeaponSlot;
		FindPlayerPed()->RemoveWeaponModel(
			CWeaponInfo::GetWeaponInfo((eWeaponType)FindPlayerPed()->m_weapons[slot].GetWeaponType())->m_nModelId);
		FindPlayerPed()->m_weapons[slot].SetWeaponType(WEAPONTYPE_UNARMED);
		FindPlayerPed()->m_weapons[slot].SetAmmoTotal(0);
		FindPlayerPed()->m_weapons[slot].SetAmmoInClip(0);
		FindPlayerPed()->m_weapons[slot].SetWeaponState(WEAPONSTATE_READY);
		FindPlayerPed()->RemoveWeaponAnims(fixedWeapon, -1000.0f);
		FindPlayerPed()->SetSelectedWeaponSlot(
			CWeaponInfo::GetWeaponInfo((eWeaponType)InterruptedWeaponType)->m_nWeaponSlot);
		FindPlayerPed()->GiveWeapon((eWeaponType)InterruptedWeaponType, AmmoInterruptedWeapon);
		FindPlayerPed()->SetCurrentWeapon((eWeaponType)InterruptedWeaponSelected);
	}

	if (FindPlayerVehicle()) {
		FindPlayerPed()->RemoveWeaponModel(
			CWeaponInfo::GetWeaponInfo(FindPlayerPed()->GetWeapon()->m_eWeaponType)->m_nModelId);
		if (FindPlayerPed()->m_weapons[WEAPONSLOT_SUBMACHINEGUN].m_eWeaponType == WEAPONTYPE_UNARMED) {
			FindPlayerPed()->m_nSelectedWepSlot = WEAPONSLOT_UNARMED;
			FindPlayerPed()->SetCurrentWeapon(FindPlayerPed()->m_nSelectedWepSlot);
		} else {
			FindPlayerPed()->m_nSelectedWepSlot = WEAPONSLOT_SUBMACHINEGUN;
			FindPlayerPed()->SetCurrentWeapon(FindPlayerPed()->m_nSelectedWepSlot);
		}
		FindPlayerPed()->MakeChangesForNewWeapon(FindPlayerPed()->GetWeapon()->m_eWeaponType);
		FindPlayerPed()->RemoveDrivebyAnims();
	} else {
		TheCamera.ClearPlayerWeaponMode();
		CWeaponEffects::ClearCrossHair();
		FindPlayerPed()->ClearPointGunAt();
		CPlayerPed *player = FindPlayerPed();
		player->m_pPointGunAt = nil;
		player->unk_788 = -1;
		if (FindPlayerPed()->m_nPedState == PED_SNIPER_MODE)
			FindPlayerPed()->SetIdle();
	}
}
