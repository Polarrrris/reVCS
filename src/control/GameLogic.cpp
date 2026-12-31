// CGameLogic: what happens after death and arrest, and the taxi that brings the player back to the mission
#include "formats.h"
#include "tinyxml.h"
#include "gamelogic.h"
#include "world.h"
#include "playerinfo.h"
#include "vehicle.h"
#include "camera.h"
#include "game.h"
#include "general.h"
#include "timer.h"
#include "clock.h"
#include "text.h"
#include "hud.h"
#include "stats.h"
#include "fire.h"
#include "messages.h"
#include "pickups.h"
#include "garages.h"
#include "restart.h"
#include "streaming.h"
#include "colstore.h"
#include "carctrl.h"
#include "population.h"
#include "eventlist.h"
#include "modelinfo.h"
#include "radar.h"
#include "pools.h"
#include "pad.h"
#include "frontend.h"
#include "rubbish.h"
#include "script.h"
#include "mblur.h"
#include "empire.h"
#include "onscreentimer.h"
#include "musicmanager.h"
extern "C" int sprintf(char *, const char *, ...);
void gpuFlush(); // 0x31ED18, name ours

enum { SHORTCUT_TAXI_COST = 9, TOTAL_BUSTED_AUDIO = 28 };
enum { BUSTEDAUDIO_NONE, BUSTEDAUDIO_LOADING, BUSTEDAUDIO_DONE };

char CGameLogic::mStoredPlayerOutfit[8] = "plr";
uint8 CGameLogic::ShortCutState;
uint8 CGameLogic::ActivePlayers;
CAutomobile *CGameLogic::pShortCutTaxi;
int32 CGameLogic::NumAfterDeathStartPoints;
CVector CGameLogic::ShortCutStart;
float CGameLogic::ShortCutStartOrientation;
CVector CGameLogic::ShortCutDestination;
float CGameLogic::ShortCutDestinationOrientation;
uint32 CGameLogic::ShortCutTimer;
CVector CGameLogic::AfterDeathStartPoints[NUM_SHORTCUT_START_POINTS];
float CGameLogic::AfterDeathStartPointOrientation[NUM_SHORTCUT_START_POINTS];
CVector CGameLogic::ShortCutDropOffForMission;
float CGameLogic::ShortCutDropOffOrientationForMission;
extern bool gbGameRestarted; // 0x48A650, Game.cpp
bool CGameLogic::MissionDropOffReadyToBeUsed;

char gPlayerModelName[8] = "plr"; // 0x487408, the clothes of the player; name ours
void
CGameLogic::InitAtStartOfGame()
{
	ActivePlayers = 1;
	ShortCutState = SHORTCUT_NONE;
	pShortCutTaxi = nil;
	NumAfterDeathStartPoints = 0;
}

// The player leaves the vehicle without an animation
static inline void
TakePlayerOutOfVehicle(CPlayerInfo *pPlayerInfo)
{
	if (pPlayerInfo->m_pPed->InVehicle() && pPlayerInfo->m_pPed->m_pMyVehicle) {
		if (pPlayerInfo->m_pPed->m_pMyVehicle->pDriver == pPlayerInfo->m_pPed) {
			pPlayerInfo->m_pPed->m_pMyVehicle->SetDriverPointer(nil);
			if (pPlayerInfo->m_pPed->m_pMyVehicle->GetStatus() != STATUS_WRECKED)
				pPlayerInfo->m_pPed->m_pMyVehicle->SetStatus(STATUS_ABANDONED);
		} else
			pPlayerInfo->m_pPed->m_pMyVehicle->RemovePassenger(pPlayerInfo->m_pPed);
	}
}

void
CGameLogic::Update()
{
	if (CCutsceneMgr::GetProcessing())
		return;
	UpdateShortCut();
	if (gbGameRestarted)
		return;

	CPlayerInfo *pPlayerInfo = &CWorld::Players[CWorld::PlayerInFocus];
	uint32 time, previousTime;
	float fRestartHeading;
	switch (pPlayerInfo->m_WBState) {
	case WBSTATE_PLAYING:
		if (pPlayerInfo->m_pPed->m_nPedState == PED_DEAD) {
			pPlayerInfo->m_pPed->ClearAdrenaline();
			pPlayerInfo->KillPlayer();
		}
		if (pPlayerInfo->m_pPed->m_nPedState == PED_ARRESTED) {
			pPlayerInfo->m_pPed->ClearAdrenaline();
			pPlayerInfo->ArrestPlayer();
		}
		break;
	case WBSTATE_WASTED:
		time = CTimer::GetTimeInMilliseconds() - pPlayerInfo->m_nWBTime;
		previousTime = CTimer::GetPreviousTimeInMilliseconds() - pPlayerInfo->m_nWBTime;
		if (time > 0x800 && previousTime <= 0x800) {
			TheCamera.SetFadeColour(200, 200, 200);
			TheCamera.Fade(2.0f, FADE_OUT);
		}
		if (time >= 0x1000 && previousTime <= 0x1000) {
			CVector vecRestartPos;
			if (pPlayerInfo->m_bGetOutOfHospitalFree)
				pPlayerInfo->m_bGetOutOfHospitalFree = false;
			else {
				pPlayerInfo->m_nMoney = Max(0, pPlayerInfo->m_nMoney - 100);
				CTheScripts::StoreWeaponsAfterDeath();
				pPlayerInfo->m_pPed->ClearWeapons();
			}
			TakePlayerOutOfVehicle(pPlayerInfo);
			CEventList::Initialise();
			CMessages::ClearMessages();
			CCarCtrl::ClearInterestingVehicleList();
			CWorld::ClearExcitingStuffFromArea(pPlayerInfo->GetPos(), 4000.0f, true);
			if (CRadar::Instance()->GetEntrance() != CVector(0.0f, 0.0f, 0.0f))
				CRestart::FindClosestHospitalRestartPoint(
					CRadar::Instance()->GetEntrance(), &vecRestartPos, &fRestartHeading);
			else
				CRestart::FindClosestHospitalRestartPoint(
					pPlayerInfo->m_pPed->GetPosition(), &vecRestartPos, &fRestartHeading);
			CRestart::OverrideHospitalLevel = LEVEL_GENERIC;
			CRestart::OverridePoliceStationLevel = LEVEL_GENERIC;
			PassTime(720);
			CHud::Instance()->bScriptDontDisplayRadar = false;
			CHud::Instance()->m_cameraDontDisplayRadar = 0;
			CCarCtrl::CarDensityMultiplier = 1.0f;
			CRubbish::SetVisibility(true);
			RestorePlayerStuffDuringResurrection(pPlayerInfo->m_pPed, vecRestartPos, fRestartHeading);
			TheCamera.Process();
			cEmpireManager::Instance()->UpdateSites();
			SortOutStreamingAndMemory(pPlayerInfo->m_pPed->GetPosition());
			AfterDeathArrestSetUpShortCutTaxi();
			TheCamera.m_fCamShakeForce = 0.0f;
			TheCamera.m_mblur.Reset();
			CReferences::RemoveReferencesToPlayer();
			CCarCtrl::CountDownToCarsAtStart = 10;
			CPopulation::m_CountDownToPedsAtStart = 10;
		}
		if (time >= 0x1200) {
			pPlayerInfo->m_WBState = WBSTATE_PLAYING;
			if (pPlayerInfo->m_pPed && pPlayerInfo->m_pPed->m_pFight)
				pPlayerInfo->m_pPed->SetFightStyle();
			CPad::GetPad(CWorld::PlayerInFocus)->DisablePlayerControls = 0;
			if (CRestart::bFadeInAfterNextDeath) {
				TheCamera.SetFadeColour(200, 200, 200);
				TheCamera.Fade(3.0f, FADE_IN);
			} else
				CRestart::bFadeInAfterNextDeath = true;
		}
		break;
	case WBSTATE_BUSTED:
		time = CTimer::GetTimeInMilliseconds() - pPlayerInfo->m_nWBTime;
		previousTime = CTimer::GetPreviousTimeInMilliseconds() - pPlayerInfo->m_nWBTime;
		if (time > 0x800 && previousTime <= 0x800) {
			TheCamera.SetFadeColour(0, 0, 0);
			TheCamera.Fade(2.0f, FADE_OUT);
		}
		// the names of the files with what the police says are made, but nothing is loaded
		if (!CTheScripts::IsPlayerOnAMission() && pPlayerInfo->m_nBustedAudioStatus == BUSTEDAUDIO_NONE) {
			if (CGeneral::GetRandomNumberInRange(0, 4) == 0) {
				char name[12];
				pPlayerInfo->m_nBustedAudioStatus = BUSTEDAUDIO_LOADING;
				if (pPlayerInfo->m_nCurrentBustedAudio < 10)
					sprintf(name, "bust_0%d", pPlayerInfo->m_nCurrentBustedAudio);
				else
					sprintf(name, "bust_%d", pPlayerInfo->m_nCurrentBustedAudio);
				pPlayerInfo->m_nCurrentBustedAudio++;
				if (pPlayerInfo->m_nCurrentBustedAudio > TOTAL_BUSTED_AUDIO)
					pPlayerInfo->m_nCurrentBustedAudio = 20;
			} else
				pPlayerInfo->m_nBustedAudioStatus = BUSTEDAUDIO_DONE;
		}
		if (time > 4000 && pPlayerInfo->m_nBustedAudioStatus == BUSTEDAUDIO_LOADING)
			pPlayerInfo->m_nBustedAudioStatus = BUSTEDAUDIO_DONE;
		if (time >= 0x1000 && previousTime <= 0x1000) {
			CVector vecRestartPos;
			int32 takeMoney;
			switch (pPlayerInfo->m_pPed->m_Wanted.m_nWantedLevel) {
			case 0:
			case 1:
			default: takeMoney = 100; break;
			case 2: takeMoney = 200; break;
			case 3: takeMoney = 400; break;
			case 4: takeMoney = 600; break;
			case 5: takeMoney = 900; break;
			case 6: takeMoney = 1500; break;
			}
			if (pPlayerInfo->m_bGetOutOfJailFree)
				pPlayerInfo->m_bGetOutOfJailFree = false;
			else {
				pPlayerInfo->m_nMoney = Max(0, pPlayerInfo->m_nMoney - takeMoney);
				CTheScripts::StoreWeaponsAfterDeath();
				pPlayerInfo->m_pPed->ClearWeapons();
			}
			TakePlayerOutOfVehicle(pPlayerInfo);
			CEventList::Initialise();
			CMessages::ClearMessages();
			CCarCtrl::ClearInterestingVehicleList();
			CWorld::ClearExcitingStuffFromArea(pPlayerInfo->GetPos(), 4000.0f, true);
			CRestart::FindClosestPoliceRestartPoint(
				pPlayerInfo->m_pPed->GetPosition(), &vecRestartPos, &fRestartHeading);
			CRestart::OverrideHospitalLevel = LEVEL_GENERIC;
			CRestart::OverridePoliceStationLevel = LEVEL_GENERIC;
			PassTime(720);
			RestorePlayerStuffDuringResurrection(pPlayerInfo->m_pPed, vecRestartPos, fRestartHeading);
			pPlayerInfo->m_pPed->ClearWeapons();
			AfterDeathArrestSetUpShortCutTaxi();
			TheCamera.Process();
			cEmpireManager::Instance()->UpdateSites();
			SortOutStreamingAndMemory(pPlayerInfo->m_pPed->GetPosition());
			TheCamera.m_fCamShakeForce = 0.0f;
			TheCamera.m_mblur.Reset();
			CReferences::RemoveReferencesToPlayer();
			CCarCtrl::CountDownToCarsAtStart = 10;
			CPopulation::m_CountDownToPedsAtStart = 10;
		}
		if (time >= 0x1200) {
			pPlayerInfo->m_WBState = WBSTATE_PLAYING;
			CPad::GetPad(CWorld::PlayerInFocus)->DisablePlayerControls = 0;
			if (CRestart::bFadeInAfterNextArrest) {
				TheCamera.SetFadeColour(0, 0, 0);
				TheCamera.Fade(3.0f, FADE_IN);
			} else
				CRestart::bFadeInAfterNextArrest = true;
		}
		break;
	case WBSTATE_FAILED_CRITICAL_MISSION:
		time = CTimer::GetTimeInMilliseconds() - pPlayerInfo->m_nWBTime;
		previousTime = CTimer::GetPreviousTimeInMilliseconds() - pPlayerInfo->m_nWBTime;
		if (time > 0x800 && previousTime <= 0x800) {
			TheCamera.SetFadeColour(0, 0, 0);
			TheCamera.Fade(2.0f, FADE_OUT);
		}
		if (time >= 0x1000 && previousTime <= 0x1000) {
			CVector vecRestartPos;
			TakePlayerOutOfVehicle(pPlayerInfo);
			CEventList::Initialise();
			CMessages::ClearMessages();
			CCarCtrl::ClearInterestingVehicleList();
			CWorld::ClearExcitingStuffFromArea(pPlayerInfo->GetPos(), 4000.0f, true);
			CRestart::FindClosestPoliceRestartPoint(
				pPlayerInfo->m_pPed->GetPosition(), &vecRestartPos, &fRestartHeading);
			CRestart::OverrideHospitalLevel = LEVEL_GENERIC;
			CRestart::OverridePoliceStationLevel = LEVEL_GENERIC;
			RestorePlayerStuffDuringResurrection(pPlayerInfo->m_pPed, vecRestartPos, fRestartHeading);
			RemoveShortCutDropOffPointForMission();
			TheCamera.Process();
			cEmpireManager::Instance()->UpdateSites();
			SortOutStreamingAndMemory(pPlayerInfo->m_pPed->GetPosition());
			TheCamera.m_fCamShakeForce = 0.0f;
			TheCamera.m_mblur.Reset();
			CReferences::RemoveReferencesToPlayer();
			CCarCtrl::CountDownToCarsAtStart = 10;
			CPopulation::m_CountDownToPedsAtStart = 10;
		}
		if (time >= 0x1200) {
			pPlayerInfo->m_WBState = WBSTATE_PLAYING;
			CPad::GetPad(CWorld::PlayerInFocus)->DisablePlayerControls = 0;
			TheCamera.SetFadeColour(0, 0, 0);
			TheCamera.Fade(3.0f, FADE_IN);
		}
		break;
	case 4: break;
	}
}

void
CGameLogic::SortOutStreamingAndMemory(const CVector &pos)
{
	CTimer::Stop();
	CStreaming::FlushRequestList();
	CStreaming::DeleteRslObjectsAfterDeath(pos);
	CTimer::Update();
	CColStore::LoadCollision(CWorld::Players[CWorld::PlayerInFocus].m_pPed->GetPosition(), LEVEL_GENERIC);
}

void
CGameLogic::RestorePlayerStuffDuringResurrection(CPlayerPed *pPlayerPed, CVector pos, float angle)
{
	ClearShortCut();
	pPlayerPed->m_fHealth = 100.0f;
	pPlayerPed->m_fArmour = 0.0f;
	pPlayerPed->bIsVisible = true;
	pPlayerPed->m_nFootprintKind = 0;
	pPlayerPed->bIsFrozen = false;
	pPlayerPed->m_bloodyFootprintCountOrDeathTime = 0;
	pPlayerPed->m_nDrunkenness = 0;
	pPlayerPed->m_nFadeDrunkenness = 0;
	TheCamera.ClearDrunkBlur();
	pPlayerPed->m_nDrunkCountdown = 0;
	pPlayerPed->ClearAdrenaline();
	pPlayerPed->m_fCurrentStamina = pPlayerPed->m_fMaxStamina;
	if (pPlayerPed->m_pFire)
		pPlayerPed->m_pFire->Extinguish();
	if (pPlayerPed->GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER ||
		pPlayerPed->GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER)
		pPlayerPed->QuitEnteringCar();
	pPlayerPed->SetInVehicle(false);
	if (pPlayerPed->m_nPedState == PED_DRIVING)
		pPlayerPed->SetPedState(PED_IDLE);
	pPlayerPed->SetMyVehicle(nil);
	pPlayerPed->SetVehicleAnim(nil);
	pPlayerPed->m_Wanted.Reset();
	pPlayerPed->RestartNonPartialAnims();
	CPlayerInfo *pPlayerInfo = pPlayerPed->GetPlayerInfoForThisPlayerPed();
	pPlayerInfo->MakePlayerSafe(false);
	pPlayerPed->m_fHealth = pPlayerInfo->m_nMaxHealth;
	pPlayerPed->bRemoveFromWorld = false;
	pPlayerPed->ClearWeaponTarget(false);
	pPlayerPed->SetInitialState();
	CCarCtrl::ClearInterestingVehicleList();
	pPlayerPed->Teleport(pos + CVector(0.0f, 0.0f, 1.0f));
	pPlayerPed->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	pPlayerPed->m_fRotationCur = DEGTORAD(angle);
	pPlayerPed->m_fRotationDest = pPlayerPed->m_fRotationCur;
	pPlayerPed->SetHeading(pPlayerPed->m_fRotationCur);
	CTheScripts::ClearSpaceForMissionEntity(pos, pPlayerPed, nil);
	CWorld::ClearExcitingStuffFromArea(pos, 4000.0f, true);
	pPlayerPed->RestoreHeadingRate();
	CGame::currArea = AREA_MAIN_MAP;
	CStreaming::RemoveBuildingsNotInArea(AREA_MAIN_MAP);
	TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
	TheCamera.Restore();
	CReferences::RemoveReferencesToPlayer();
	CGarages::PlayerArrestedOrDied();
	CStats::CheckPointReachedUnsuccessfully();
	CWorld::Remove(pPlayerPed, 2);
	CWorld::Add(pPlayerPed);
	CWorld::Players[CWorld::PlayerInFocus].m_pPed->Undress(mStoredPlayerOutfit);
	CStreaming::LoadSceneCollision(pos);
	CWorld::Players[CWorld::PlayerInFocus].m_pPed->Dress();
	CTimer::Update();
	CHud::Instance()->ResetWastedText();
	CHud::Instance()->SetScriptZoneName(0);
	CUserDisplay::PlaceName.Display();
	CHud::Instance()->SetLastZoneName(CHud::Instance()->GetZoneName());
	CHud::Instance()->m_ZoneState = 3;
	pPlayerPed->StopNextCommentPhrase();
	MusicManager.ResetMusicAfterReload();
	CStreaming::StreamZoneModels(pos);
}

// new, name ours: the same for a player of a multiplayer game, without what belongs to the mission game
void
CGameLogic::RestoreNetworkPlayerDuringResurrection(CPlayerPed *pPlayerPed, CVector pos, float angle)
{
	if (pPlayerPed->m_pMyVehicle)
		pPlayerPed->m_pMyVehicle->ResolveReferences();
	pPlayerPed->ResolveReferences();
	pPlayerPed->m_fHealth = 100.0f;
	pPlayerPed->m_fArmour = 0.0f;
	pPlayerPed->bIsVisible = true;
	pPlayerPed->m_nFootprintKind = 0;
	pPlayerPed->m_bloodyFootprintCountOrDeathTime = 0;
	pPlayerPed->ClearAdrenaline();
	pPlayerPed->m_fCurrentStamina = pPlayerPed->m_fMaxStamina;
	if (pPlayerPed->m_pFire) {
		pPlayerPed->m_pFire->Extinguish();
		pPlayerPed->m_pFire = nil;
	}
	if (pPlayerPed->GetObjective() == OBJECTIVE_ENTER_CAR_AS_PASSENGER ||
		pPlayerPed->GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER)
		pPlayerPed->QuitEnteringCar();
	pPlayerPed->SetInVehicle(false);
	if (pPlayerPed->GetPedState() == PED_DRIVING || pPlayerPed->GetPedState() == PED_DIE ||
		pPlayerPed->GetPedState() == PED_DEAD)
		pPlayerPed->SetPedState(PED_IDLE);
	pPlayerPed->SetMyVehicle(nil);
	pPlayerPed->SetVehicleAnim(nil);
	pPlayerPed->m_Wanted.Reset();
	pPlayerPed->RestartNonPartialAnims();
	pPlayerPed->bRenderScorched = false;
	pPlayerPed->GetPlayerInfoForThisPlayerPed()->MakePlayerSafe(false);
	pPlayerPed->ClearWeapons();
	pPlayerPed->bRemoveFromWorld = false;
	pPlayerPed->ClearWeaponTarget(false);
	pPlayerPed->SetInitialState();
	pPlayerPed->Teleport(pos + CVector(0.0f, 0.0f, 1.0f));
	pPlayerPed->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	pPlayerPed->m_fRotationCur = DEGTORAD(angle);
	pPlayerPed->m_fRotationDest = pPlayerPed->m_fRotationCur;
	pPlayerPed->SetHeading(pPlayerPed->m_fRotationCur);
	pPlayerPed->RestoreHeadingRate();
	CWorld::Remove(pPlayerPed, 2);
	CWorld::Add(pPlayerPed);
	CHud::Instance()->ResetWastedText();
	CMessages::ClearMessages();
}

void
CGameLogic::PassTime(uint32 time)
{
	int32 minutes = CClock::GetMinutes();
	minutes += time;
	int32 hours = CClock::GetHours();
	for (; minutes >= 60; minutes -= 60)
		hours++;
	for (; hours >= 24; hours -= 24)
		CStats::DaysPassed++;
	CClock::SetGameClock(hours, minutes);
	CPickups::PassTime(time * 1000);
}

void
CGameLogic::SetUpShortCut(CVector vStartPos, float fStartAngle, CVector vEndPos, float fEndAngle)
{
	ClearShortCut();
	ShortCutState = SHORTCUT_INIT;
	ShortCutStart = vStartPos;
	ShortCutStartOrientation = fStartAngle;
	ShortCutDestination = vEndPos;
	ShortCutDestinationOrientation = fEndAngle;
	CStreaming::RequestModel(MI_CABBIE, STREAMFLAGS_PRIORITY, "Shortcut Taxi");
	CStreaming::LoadAllRequestedModels(false);
}

void
CGameLogic::ClearShortCut()
{
	if (pShortCutTaxi) {
		if (pShortCutTaxi->VehicleCreatedBy == MISSION_VEHICLE) {
			pShortCutTaxi->VehicleCreatedBy = RANDOM_VEHICLE;
			CCarCtrl::NumMissionCars--;
			CCarCtrl::NumRandomCars++;
		}
		CRadar::Instance()->ClearBlipForEntity(BLIP_CAR, CPools::GetVehiclePool()->GetIndex(pShortCutTaxi));
		pShortCutTaxi = nil;
	}
	ShortCutState = SHORTCUT_NONE;
}

void
CGameLogic::UpdateShortCut()
{
	switch (ShortCutState) {
	case SHORTCUT_NONE: break;
	case SHORTCUT_INIT:
		if (CStreaming::HasModelLoaded(MI_CABBIE)) {
			pShortCutTaxi = new CAutomobile(MI_CABBIE, RANDOM_VEHICLE);
			if (!pShortCutTaxi)
				return;
			pShortCutTaxi->SetPosition(ShortCutStart);
			pShortCutTaxi->SetHeading(DEGTORAD(ShortCutStartOrientation));
			pShortCutTaxi->PlaceOnRoadProperly();
			pShortCutTaxi->SetStatus(STATUS_PHYSICS);
			pShortCutTaxi->AutoPilot.m_nCarMission = MISSION_STOP_FOREVER;
			pShortCutTaxi->AutoPilot.m_nCruiseSpeed = 0;
			CCarCtrl::NumMissionCars++;
			CCarCtrl::NumRandomCars--;
			CTheScripts::ClearSpaceForMissionEntity(ShortCutStart, pShortCutTaxi, nil);
			CWorld::Add(pShortCutTaxi);
			pShortCutTaxi->SetUpDriver();
			pShortCutTaxi->VehicleCreatedBy = MISSION_VEHICLE;
			CRadar::Instance()->SetEntityBlip(
				BLIP_CAR, CPools::GetVehiclePool()->GetIndex(pShortCutTaxi), 2, BLIP_DISPLAY_MARKER_ONLY);
			ShortCutState = SHORTCUT_IDLE;
		} else {
			CStreaming::RequestModel(MI_CABBIE, STREAMFLAGS_PRIORITY, "Shortcut Taxi");
			CStreaming::LoadAllRequestedModels(false);
		}
		break;
	case SHORTCUT_IDLE:
		if ((FindPlayerPed()->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER ||
				FindPlayerPed()->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER) &&
			FindPlayerPed()->m_carInObjective == pShortCutTaxi) {
			FindPlayerPed()->SetOnlySitsInRear(true);
			FindPlayerPed()->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, pShortCutTaxi);
			if (FindPlayerPed()->m_nPedState == PED_ENTER_CAR && FindPlayerPed()->m_carInObjective == pShortCutTaxi &&
				pShortCutTaxi->pDriver) {
				ShortCutState = SHORTCUT_GETTING_IN;
				CPad::GetPad(0)->DisablePlayerControls |= PLAYERCONTROL_SHORTCUT_TAXI;
				FindPlayerPed()->m_Wanted.m_bIgnoredByCops = true;
			}
		}
		AbandonShortCutIfTaxiHasBeenMessedWith();
		AbandonShortCutIfPlayerMilesAway();
		break;
	case SHORTCUT_GETTING_IN:
		if ((pShortCutTaxi->GetPassenger(0) == FindPlayerPed() || pShortCutTaxi->GetPassenger(1) == FindPlayerPed() ||
				pShortCutTaxi->GetPassenger(2) == FindPlayerPed()) &&
			pShortCutTaxi->pDriver) {
			if (FindPlayerPed() && pShortCutTaxi->m_fHealth < pShortCutTaxi->m_fMaxHealth) {
				FindPlayerPed()->SetObjective(OBJECTIVE_LEAVE_CAR, pShortCutTaxi);
				AbandonShortCutIfTaxiHasBeenMessedWith();
			} else {
				pShortCutTaxi->AutoPilot.m_nTempAction = TEMPACT_GOFORWARD;
				pShortCutTaxi->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 2500;
				TheCamera.SetFadeColour(0, 0, 0);
				TheCamera.Fade(2.5f, FADE_OUT);
				ShortCutTimer = CTimer::GetTimeInMilliseconds() + 3000;
				ShortCutState = SHORTCUT_TRANSITION;
				CMessages::AddBigMessage(TheText.Get("TAXI"), 4500, 6);
				CRadar::Instance()->ClearBlipForEntity(BLIP_CAR, CPools::GetVehiclePool()->GetIndex(pShortCutTaxi));
			}
		} else
			AbandonShortCutIfTaxiHasBeenMessedWith();
		break;
	case SHORTCUT_TRANSITION:
		if (CTimer::GetTimeInMilliseconds() > ShortCutTimer) {
			CTimer::Suspend();
			CColStore::RequestCollision(ShortCutDestination);
			CStreaming::LoadSceneCollision(ShortCutDestination);
			CStreaming::LoadScene(ShortCutDestination);
			CTheScripts::ClearSpaceForMissionEntity(ShortCutDestination, pShortCutTaxi, nil);
			pShortCutTaxi->Teleport(ShortCutDestination);
			pShortCutTaxi->SetHeading(DEGTORAD(ShortCutDestinationOrientation));
			pShortCutTaxi->PlaceOnRoadProperly();
			pShortCutTaxi->SetMoveSpeed(pShortCutTaxi->GetForward() * 0.4f);
			ShortCutTimer = CTimer::GetTimeInMilliseconds() + 500;
			CMessages::ClearBigMessagesOnly();
			CHud::Instance()->ClearBigMessagesExcept(2, 2);
			TheCamera.SetFadeColour(0, 0, 0);
			TheCamera.Fade(1.5f, FADE_IN);
			ShortCutState = SHORTCUT_ARRIVING;
			CTimer::Resume();
		}
		break;
	case SHORTCUT_ARRIVING:
		if (CTimer::GetTimeInMilliseconds() > ShortCutTimer) {
			CWorld::Players[CWorld::PlayerInFocus].m_nMoney =
				Max(0, CWorld::Players[CWorld::PlayerInFocus].m_nMoney - SHORTCUT_TAXI_COST);
			FindPlayerPed()->SetObjective(OBJECTIVE_LEAVE_CAR, pShortCutTaxi);
			FindPlayerPed()->SetCarInObjective(pShortCutTaxi);
			ShortCutState = SHORTCUT_GETTING_OUT;
			FindPlayerPed()->SetOnlySitsInRear(false);
			FindPlayerPed()->m_Wanted.m_bIgnoredByCops = false;
		}
		break;
	case SHORTCUT_GETTING_OUT:
		if (pShortCutTaxi->GetPassenger(0) != FindPlayerPed() && pShortCutTaxi->GetPassenger(1) != FindPlayerPed() &&
			pShortCutTaxi->GetPassenger(2) != FindPlayerPed()) {
			CPad::GetPad(0)->DisablePlayerControls &= ~PLAYERCONTROL_SHORTCUT_TAXI;
			pShortCutTaxi->AutoPilot.m_nCarMission = MISSION_CRUISE;
			pShortCutTaxi->AutoPilot.m_nCruiseSpeed = 18;
			CCarCtrl::JoinCarWithRoadSystem(pShortCutTaxi);
			if (pShortCutTaxi->VehicleCreatedBy == MISSION_VEHICLE) {
				uint8 createdBy = RANDOM_VEHICLE;
				pShortCutTaxi->VehicleCreatedBy = createdBy;
				CCarCtrl::NumMissionCars--;
				CCarCtrl::NumRandomCars++;
			}
			pShortCutTaxi = nil;
			ShortCutState = SHORTCUT_NONE;
		}
		break;
	}
}

void
CGameLogic::AbandonShortCutIfTaxiHasBeenMessedWith()
{
	if (!pShortCutTaxi)
		return;
	if (pShortCutTaxi->pDriver == nil || pShortCutTaxi->pDriver->m_nPedState == PED_DEAD ||
		pShortCutTaxi->pDriver->m_nPedState == PED_DIE || pShortCutTaxi->pDriver->m_nPedState == PED_DRAG_FROM_CAR ||
		pShortCutTaxi->pDriver->m_nPedState == PED_ON_FIRE ||
		pShortCutTaxi->pDriver->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE ||
		pShortCutTaxi->m_fHealth < pShortCutTaxi->m_fMaxHealth || pShortCutTaxi->bRenderScorched != 0) {
		if (FindPlayerPed())
			CWorld::Players[CWorld::PlayerInFocus].CancelPlayerEnteringCars(pShortCutTaxi);
		if (pShortCutTaxi->pDriver) {
			pShortCutTaxi->AutoPilot.m_nCarMission = MISSION_CRUISE;
			pShortCutTaxi->AutoPilot.m_nCruiseSpeed = 18;
			CCarCtrl::JoinCarWithRoadSystem(pShortCutTaxi);
		}
		ClearShortCut();
		CPad::GetPad(0)->DisablePlayerControls &= ~PLAYERCONTROL_SHORTCUT_TAXI;
		FindPlayerPed()->m_Wanted.m_bIgnoredByCops = false;
	}
}

void
CGameLogic::AbandonShortCutIfPlayerMilesAway()
{
	if (!pShortCutTaxi)
		return;
	if ((pShortCutTaxi->GetPosition() - FindPlayerCoors()).Magnitude() > 200.0f) {
		if (pShortCutTaxi->pDriver) {
			pShortCutTaxi->AutoPilot.m_nCarMission = MISSION_CRUISE;
			pShortCutTaxi->AutoPilot.m_nCruiseSpeed = 18;
			CCarCtrl::JoinCarWithRoadSystem(pShortCutTaxi);
		}
		ClearShortCut();
	}
}

void
CGameLogic::AddShortCutPointAfterDeath(CVector point, float angle)
{
	if (NumAfterDeathStartPoints >= NUM_SHORTCUT_START_POINTS)
		return;
	AfterDeathStartPoints[NumAfterDeathStartPoints] = point;
	AfterDeathStartPointOrientation[NumAfterDeathStartPoints] = angle;
	NumAfterDeathStartPoints++;
}

void
CGameLogic::AddShortCutDropOffPointForMission(CVector point, float angle)
{
	ShortCutDropOffForMission = point;
	ShortCutDropOffOrientationForMission = angle;
	MissionDropOffReadyToBeUsed = true;
}

void
CGameLogic::RemoveShortCutDropOffPointForMission()
{
	MissionDropOffReadyToBeUsed = false;
}

void
CGameLogic::AfterDeathArrestSetUpShortCutTaxi()
{
	if (!MissionDropOffReadyToBeUsed)
		return;
	int32 nClosestPoint = -1;
	float fClosestDistance = 99999.9f;
	for (int32 i = 0; i < NumAfterDeathStartPoints; i++) {
		float fDistance = (AfterDeathStartPoints[i] - FindPlayerCoors()).Magnitude();
		if (fDistance < fClosestDistance) {
			fClosestDistance = fDistance;
			nClosestPoint = i;
		}
	}
	if (fClosestDistance < 100.0f)
		SetUpShortCut(AfterDeathStartPoints[nClosestPoint], AfterDeathStartPointOrientation[nClosestPoint],
			ShortCutDropOffForMission, ShortCutDropOffOrientationForMission);
	MissionDropOffReadyToBeUsed = false;
}
