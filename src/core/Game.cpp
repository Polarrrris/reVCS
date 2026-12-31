// Game.cpp: start, restart and the frame of the game
#include "game.h"
#include "accident.h"
#include "colstore.h"
#include "camera.h"
#include "carctrl.h"
#include "clock.h"
#include "clouds.h"
#include "coronas.h"
#include "credits.h"
#include "dmaudio.h"
#include "collision.h"
#include "eventlist.h"
#include "filemgr.h"
#include "fire.h"
#include "font.h"
#include "frontend.h"
#include "gangs.h"
#include "heap.h"
#include "hud.h"
#include "messages.h"
#include "particle.h"
#include "particleobject.h"
#include "phones.h"
#include "pickups.h"
#include "playerinfo.h"
#include "pools.h"
#include "population.h"
#include "radar.h"
#include "render.h"
#include "renderer.h"
#include "rubbish.h"
#include "shadows.h"
#include "sprite2d.h"
#include "stats.h"
#include "streaming.h"
#include "text.h"
#include "timecycle.h"
#include "timer.h"
#include "volatileram.h"
#include "weapon.h"
#include "weather.h"
#include "world.h"
#include "worldstream.h"
#include "ZoneCull.h"
#include "glass.h"
#include "zones.h"

#include "script.h"
#include "garages.h"
#include "gamelogic.h"
#include "scriptpath.h"
#include "setpieces.h"
#include "onscreentimer.h"
#include "restart.h"
#include "cargen.h"
#include "routenode.h"
#include "roadblocks.h"
#include "antennas.h"
#include "heli.h"
#include "cranes.h"
#include "fluff.h"
#include "ropes.h"
#include "watercannon.h"
#include "menu.h"
#include "plane.h"
#include "weaponeffects.h"
#include "ferriswheel.h"
#include "tempcolmodels.h"
#include "windmodifiers.h"
#include "skidmarks.h"
#include "empire.h"
#include "audiomanager.h"

extern CTempColModels *gpTempColModels;
void ResetLoadingScreenBar();
// 1f5270, the tables call it CMenuManager::MessageScreen
void LoadingScreen(const char *text1, const char *text2, const char *splash, int32 unused);
RslTexture *LoadSplash(const char *name);
bool DoRslStuffBeginFrame(
	int16 topRed, int16 topGreen, int16 topBlue, int16 bottomRed, int16 bottomGreen, int16 bottomBlue, int16 alpha);
void DoRslStuffEndFrame(bool);
void InitRadioStationPositionList();
bool RestoreForStartLoad();  // 2f7840
void DmaStartChain(void *chain, uint32 mode); // 18a140, name ours
void DmaWait();    // 18a120, name ours
void DebugInitTextBuffer();  // 1f2ea8
uint32 GetTimeInMicroseconds(); // 2b50d0, in Timer.cpp
void unk_18B718(int32);   // empty
void unk_2E2A58();   // empty
extern bool b_FoundRecentSavedGameWantToLoad;
extern bool gbLoadCancelled;  // 3da198, name ours
extern bool4 gMemoryStickLoadOK; // 0x486DF0
#include "empirehud.h"
void unk_3B99C0(); // empty
void unk_1AAA90();
void unk_3A6858(); // empty
void unk_3A6860(); // empty
void LoadCollisionAtCamera(); // 0x3E5CF8, name ours
const char *GetRandomSplashScreen();
extern int32 unk_489F08, gbHideHud, unk_48A640, unk_48A648;
extern bool gbGameRestarted, gbWantToRestart, gbClockStopped;
void ClearLoadBuffer();
extern char gaDatFile[];  // 670a78, name ours
extern uint8 gaGifStart[];  // 3865f0

eLevelName CGame::currLevel;
int32 CGame::currArea = AREA_MAIN_MAP;

extern "C" void CdStreamInit(int32 numChannels);
void LightsCreate();
void LoadResourceImage();
RslCamera *CameraCreate(int32 width, int32 height, int32 depth);
void CameraSize(RslCamera *camera, void *rect, float viewWindow, float aspectRatio);
extern int32 gbInitialisingLanguage; // 3d5084, in Main.cpp
GlobalScene Scene; // 3d9920

void
unk_3B99C0()
{
	char text[288];
} // 0x3B99C0, not used

// 0x2FAC78
bool
CGame::InitialiseOnceBeforeRsl3DEngine()
{
	CFileMgr::Initialise();
	CdStreamInit(6);
	return true;
}

// 0x2FACF0
bool
CGame::InitialiseRsl3DEngine()
{
	unk_3B99C0();
	Scene.camera = CameraCreate(640, 448, true);
	if (Scene.camera == nil)
		return false;
	RslCameraSetFarClipPlane(Scene.camera, 2000.0f);
	RslCameraSetNearClipPlane(Scene.camera, 0.9f);
	CameraSize(Scene.camera, nil, 0.7f, 4.0f / 3.0f);
	LightsCreate();
	CVisibilityComponents::Initialise();
	CTexListStore::Initialise();
	LoadResourceImage();
	CFont::Initialise(nil);
	CHud::Instance()->Initialise(nil);
	return true;
}

// 0x2FADD8
bool
CGame::InitialiseOnceAfterRsl3DEngine()
{
	TheText.Load();
	cMenu::Instance()->LoadTextures();
	CTimer::Initialise();
	gpTempColModels->Initialise();
	DMAudio.Initialise();
	return true;
}

// 0x2FAE40. Returns what CTheScripts::Init says
int32
CGame::Initialise(const char *datFile)
{
	ResetLoadingScreenBar();
	strcpy(gaDatFile, datFile);
#ifndef LCS_LIBRW
	DmaStartChain(gaGifStart, 0x40000040);
#endif
	CPools::Initialise();
	currLevel = LEVEL_INDUSTRIAL;
	currArea = AREA_MAIN_MAP;

	LoadingScreen("Loading the Game", "Setup game variables", GetRandomSplashScreen(), 0);
	CGameLogic::InitAtStartOfGame();
	CReferences::Init();
	TheCamera.Init();
	TheCamera.SetRslCamera(Scene.camera);
	DebugInitTextBuffer();
	CScriptPaths::Init();
	CWeather::Init();
	CCollision::Init();
	CSetPieces::Init();
	CUserDisplay::Init();
	CMessages::Init();
	cEmpireHud::Instance()->Clear();
	CMessages::ClearAllMessagesDisplayedByGame();
	CRecordDataForGame::Init();
	CRestart::Initialise();
	CWorld::Initialise();
	CCoronas::Init();
	CParticle::Initialise();
	CCarCtrl::Init();
	CPickups::Init();
	CTheCarGenerators::Init();
	unk_1AAA90();

	for (int32 i = 0; i < 1; i++)
		CWorld::Players[i].Clear();
	CDraw::SetFOV(120.0f);
	CDraw::ms_fLODDistance = 500.0f;

	LoadingScreen("Loading the Game", "Setup streaming", nil, 0);
	CStreaming::LoadAllRequestedModels(false);
	CStreaming::LoadInitialVehicles();
	CStreaming::LoadInitialPeds();
	CStreaming::LoadAllRequestedModels(false);
	CStreaming::LoadAllRequestedModels(false);
	CRouteNode::Initialise();
	CEventList::Initialise();
	CStreaming::LoadInitialWeapons();
	CStreaming::LoadAllRequestedModels(false);
	CRenderer::Init();
	LoadingScreen("Loading the Game", "Setup game variables", nil, 0);
	CRadar::Instance()->Initialise();
	CRadar::Instance()->LoadTextures();
	CWeapon::InitialiseWeapons();
	LoadingScreen("Loading the Game", "Setup traffic lights", nil, 0);
	CRoadBlocks::Init();
	LoadingScreen("Loading the Game", "Setup game variables", nil, 0);
	CPopulation::Initialise();
	CWorld::PlayerInFocus = 0;
	CShadows::Init();
	CWeaponEffects::Init();
	CSkidmarks::Init();
	CAntennas::Init();
	CGlass::Init();
	gPhoneInfo.Initialise();
	LoadingScreen("Loading the Game", "Load scripts", nil, 0);
	if (gbClockStopped) {
		gbClockStopped = false;
		CClock::ms_nLastClockTick = CTimer::GetTimeInMilliseconds();
	}
	CClock::Initialise(1000);
	if (CTheScripts::IsPlayerOnAMission()) {
		for (CRunningScript *script = CTheScripts::pActiveScripts; script; script = script->next) {
			if (script->m_bIsMissionScript)
				CTheScripts::MissionCleanUp.Process(script, true);
		}
	}
	CStats::Init();
	CGarages::Init();
	int32 loaded = CTheScripts::Init(gbGameRestarted);
	gbGameRestarted = false;
	CGangs::Initialise();
	LoadingScreen("Loading the Game", "Setup game variables", nil, 0);
	CHeli::InitHelis();
	CCranes::InitCranes();
	CMovingThings::Init();
	CDarkel::Init();
	CRubbish::Init();
	CClouds::Init();
	CSpecialFX::Init();
	CRopes::Init();
	CWaterCannons::Init();
	CFerrisWheel::Init();
	LoadingScreen("Loading the Game", "Position dynamic objects", nil, 0);
	LoadingScreen("Loading the Game", "Initialise vehicle paths", nil, 0);
	CPlane::InitPlanes();
	CCredits::Init();
	CRecordDataForChase::Init();
	LoadingScreen("Loading the Game", "Start script", GetRandomSplashScreen(), 0);
	CTheScripts::StartTestScript();
	LoadingScreen("Loading the Game", "CTheScripts::Process", nil, 0);
	CTheScripts::Process();
	LoadingScreen("Loading the Game", "TheCamera.Process", nil, 0);
	TheCamera.Process();
	LoadingScreen("Loading the Game", "CStreaming::LoadScene(TheCamera.GetPosition())", nil, 0);
	CStreaming::LoadScene(TheCamera.GetPosition());
	LoadingScreen("Loading the Game", "Load scene", nil, 0);
	CCollision::ms_collisionInMemory = currLevel;
	CPad::GetPad(0)->Clear(true);
	CPad::GetPad(1)->Clear(true);
	DMAudio.ChangeMusicMode(1);
	return loaded;
}

// 0x2FB388. Returns what CTheScripts::Init says: true when a game was loaded
int32
CGame::ReInitGameObjectVariables(bool restart)
{
	CClock::Initialise(1000);
	CGameLogic::InitAtStartOfGame();
	TheCamera.Init();
	TheCamera.SetRslCamera(Scene.camera);
	DebugInitTextBuffer();
	CWeather::Init();
	CUserDisplay::Init();
	CMessages::Init();
	cEmpireHud::Instance()->Clear();
	CRestart::Initialise();
	CWorld::bDoingCarCollisions = false;
	CHud::Instance()->ReInitialise();
	CRadar::Instance()->Initialise();
	CCarCtrl::ReInit();
	CDraw::SetFOV(120.0f);
	CDraw::ms_fLODDistance = 500.0f;
	cWorldStream::Instance()->Reset();
	unk_18B718(0);
	CStreaming::RemoveIslandsNotUsed(LEVEL_INDUSTRIAL);
	CStreaming::RemoveIslandsNotUsed(LEVEL_COMMERCIAL);
	CStreaming::LoadAllRequestedModels(false);
	currArea = AREA_MAIN_MAP;
	CEventList::Initialise();
	CWeapon::InitialiseWeapons();
	CPopulation::Initialise();
	for (int16 i = 0; i < 1; i++)
		CWorld::Players[i].Clear();
	CWorld::PlayerInFocus = 0;
	CAntennas::Init();
	CGlass::Init();
	CStats::Init();
	gPhoneInfo.Initialise();
	int32 loaded = CTheScripts::Init(restart);
	CGangs::Initialise();
	CTimer::Initialise();
	CTheCarGenerators::Init();
	CHeli::InitHelis();
	CMovingThings::Init();
	CDarkel::Init();
	CPickups::Init();
	if (!restart)
		CGarages::Init();
	CSpecialFX::Init();
	CRopes::Init();
	CWaterCannons::Init();
	CScriptPaths::Init();
	CParticle::ReloadConfig();
	CCranes::InitCranes();
	CPlane::InitPlanes();
	unk_3A6858();
	CPad::GetPad(0)->Clear(true);
	CPad::GetPad(1)->Clear(true);
	return loaded;
}

// 0x2FB600
void
CGame::ShutDownForRestart()
{
	DMAudio.DestroyAllGameCreatedEntities();
	CMovingThings::Shutdown();
	for (int16 i = 0; i < 1; i++)
		CWorld::Players[i].Clear();
	CGarages::SetAllDoorsBackToOriginalHeight();
	CGarages::Shutdown();
	CTheScripts::UndoBuildingSwaps(false);
	CTheScripts::UndoEntityInvisibilitySettings();
	CWorld::ClearForRestart();
	CGameLogic::ClearShortCut();
	CTimer::Shutdown();
	CStreaming::ReInit();
	CRadar::Instance()->RemoveRadarSections();
	CParticleObject::RemoveAllExpireableParticleObjects();
	CSetPieces::Init();
	unk_2E2A58();
	CSpecialFX::Shutdown();
	CPools::GetPedPool()->ResetFlags();
	CPools::GetVehiclePool()->ResetFlags();
	CPools::GetObjectPool()->ResetFlags();
	CPools::ms_pEmpirePool->ResetFlags();
}

// 0x2FB700
void
CGame::InitialiseWhenRestarting()
{
	CRect rect(0.0f, 0.0f, 640.0f, 448.0f);
	CRGBA white(255, 255, 255, 255);
	CDraw::FadeRed = 0;
	CDraw::FadeGreen = 0;
	CDraw::FadeBlue = 0;
	CTimer::Initialise();

	if (b_FoundRecentSavedGameWantToLoad == true || !gbGameRestarted) {
		LoadSplash("splash1");
		DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
		DoRslStuffEndFrame(true);
		DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
		DoRslStuffEndFrame(true);
		if (gbGameRestarted || b_FoundRecentSavedGameWantToLoad) {
			RestoreForStartLoad();
			for (int32 i = 0; i < 40; i++)
				cMenu::Instance()->DrawLoadingText("FELD_WR", true);
		} else {
			for (int32 i = 0; i < 40; i++)
				cMenu::Instance()->DrawLoadingText("RESTART", true);
		}
	}
	b_FoundRecentSavedGameWantToLoad = false;
	TheCamera.Init();
	if (gbGameRestarted)
		RestoreForStartLoad();

	int32 loaded = ReInitGameObjectVariables(gbGameRestarted);
	if (gbGameRestarted) {
		InitRadioStationPositionList();
		if (loaded == true) {
			int32 i = 0;
			DMAudio.ResetTimers(CTimer::GetTimeInMilliseconds());
			CPlane::InitPlanes();
			DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
			DoRslStuffEndFrame(true);
			DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
			DoRslStuffEndFrame(true);
			while (i < 70) {
				cMenu::Instance()->DrawLoadingText("FESZ_LS", true);
				i++;
			}
		} else {
			if (gbLoadCancelled) {
				gbLoadCancelled = false;
				DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
				DoRslStuffEndFrame(true);
				DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
				DoRslStuffEndFrame(true);
				for (int32 i = 0; i < 70; i++)
					cMenu::Instance()->DrawLoadingText("FES_LOQ", true);
				TheCamera.SetFadeColour(0, 0, 0);
				ShutDownForRestart();
				CTimer::Stop();
				CTimer::Initialise();
				ReInitGameObjectVariables(false);
				currLevel = LEVEL_GENERIC;
				LoadCollisionAtCamera();
			} else {
				DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
				DoRslStuffEndFrame(true);
				DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
				DoRslStuffEndFrame(true);
				for (int32 i = 0; i < 70; i++)
					cMenu::Instance()->DrawLoadingText("FES_LOE", true);
				TheCamera.SetFadeColour(0, 0, 0);
				ShutDownForRestart();
				CTimer::Stop();
				CTimer::Initialise();
				ReInitGameObjectVariables(false);
				currLevel = LEVEL_GENERIC;
				LoadCollisionAtCamera();
			}
		}
	}
	gbGameRestarted = true;
	CTimer::Update();
	DMAudio.ChangeMusicMode(1);
	gbHideHud = 0;
	unk_48A640 = 0;
	unk_48A648 = 0;
}

// 0x2FBAF0
void
CGame::Process()
{
	if (gbGameRestarted) {
		CTheScripts::StartTestScript();
		CTheScripts::Process();
		TheCamera.Process();
		CStreaming::LoadScene(TheCamera.GetPosition());
		AudioManager.m_bIsPaused = FALSE; // 433d19
		TheCamera.Process();
		CStreaming::LoadScene(TheCamera.GetPosition());
		gbGameRestarted = false;
	}

	CPad::UpdatePads();
	if (cVolatileRam::msInstance.m_lockWanted == true && !cVolatileRam::msInstance.m_locked)
		cVolatileRam::msInstance.Lock(false);
	CCutsceneMgr::Instance()->Update();
	if (!CCutsceneMgr::Instance()->IsCutsceneProcessing() && !CTimer::m_CodePause) {
		if (unk_489F08) {
			ClearLoadBuffer();
			unk_489F08 = false;
		}
		cMenu::Instance()->Process();
	}
	if (!gbGameRestarted && !gMemoryStickLoadOK) {
		gpTheZones->Update();
		GetTimeInMicroseconds(); // not used
		CStreaming::Update();
		GetTimeInMicroseconds(); // not used
	}
	CWindModifiers::Number = 0;
	cEmpireManager::Instance()->UpdateSites();
	if (CTimer::m_UserPause || CTimer::m_CodePause)
		return;

	CSprite2d::InitPerFrame();
	CRecordDataForGame::SaveOrRetrieveDataForThisFrame();
	CRecordDataForChase::SaveOrRetrieveDataForThisFrame();
	CPad::DoCheats();
	if (!gbClockStopped)
		CClock::Update();
	if (!gbGameRestarted)
		CWeather::Update();
	CTheScripts::Process();
	if (!gbGameRestarted) {
		CScriptPaths::Update();
		unk_3A6860();
		CPlane::UpdatePlanes();
		CHeli::UpdateHelis();
		CDarkel::Update();
		CSkidmarks::Update();
		CAntennas::Update();
		CGlass::Update();
	}
	CEventList::Update();
	CParticle::Update();
	gFireManager.Update();
	if (!gbGameRestarted) {
		GetTimeInMicroseconds(); // not used
		CPopulation::Update(true);
		uint32 time = CTimer::GetCyclesPerFrame() / CTimer::GetCyclesPerMillisecond(); // not used
	}
	CWeapon::UpdateWeapons();
	if (!CCutsceneMgr::Instance()->IsRunning())
		CTheCarGenerators::Process();
	CCranes::UpdateCranes();
	CClouds::Update();
	CMovingThings::Update();
	CWaterCannons::Update();
	if (!gbGameRestarted && !gMemoryStickLoadOK)
		CUserDisplay::Process();
	CWorld::Process();
	gAccidentManager.Update();
	CPickups::Update();
	CGarages::Update();
	CRubbish::Update();
	CSpecialFX::Update();
	CRopes::Update();
	pTimeCycle->Update();
	CCullZones::Update();
	if (!gbGameRestarted && !gbWantToRestart)
		TheCamera.Process();
	CGameLogic::Update();
	CFerrisWheel::Update();
	if (!gbGameRestarted) {
		CCoronas::DoSunAndMoon();
		CCoronas::Update();
		CShadows::UpdateStaticShadows();
		CShadows::UpdatePermanentShadows();
		gPhoneInfo.Update();
	}
	CCarCtrl::GenerateRandomCars();
	CRoadBlocks::GenerateRoadBlocks();
	CCarCtrl::RemoveDistantCars();
	CCarCtrl::RemoveCarsIfThePoolGetsFull();
}

// 0x2FBEE8
bool
CGame::CanSeeOutSideFromCurrArea()
{
	return currArea == AREA_MAIN_MAP || currArea == 4 || currArea == 2 || currArea == 1;
}

// 0x2FBF20
bool
CGame::CanSeeWaterFromCurrArea()
{
	return currArea == AREA_MAIN_MAP || currArea == 2 || currArea == 1;
}

static inline void
ResetBlur(CMBlur *blur) // name ours
{
	blur->m_DrunkBlurBlue = -1;
	CSpecialFX::bVideoCam = false;
	blur->m_DrunkBlurGreen = -1;
	blur->m_BlurAlpha = -1;
}

// 0x3BAD28, CMenuManager had it in Liberty City Stories; no name of a class is proven for it here
void
DoSettingsBeforeStartingAGame()
{
	CRestart::bFadeInAfterNextDeath = false;
	DMAudio.DestroyAllGameCreatedEntities();
	CCamera::m_bUseMouse3rdPerson = false;
	DMAudio.Service();
	gbWantToRestart = true;
	if (FindPlayerPed() == nil)
		CPlayerPed::SetupPlayerPed(0, MI_PLAYER);
	cMenu::Instance()->unk_3B6B20(0);
	cMenu::Instance()->SwitchOff();
	DMAudio.SetEffectsFadeVol(0);
	DMAudio.SetMusicFadeVol(0);
	for (int32 i = 0; i < 9; i++)
		CStats::FavoriteRadioStationList[i] = 0.0f;
	if (gbClockStopped) {
		gbClockStopped = false;
		CClock::ms_nLastClockTick = CTimer::m_snTimeInMilliseconds;
	}
	if (CTheScripts::IsPlayerOnAMission()) {
		for (CRunningScript *script = CTheScripts::pActiveScripts; script; script = script->next)
			if (script->m_bIsMissionScript)
				CTheScripts::MissionCleanUp.Process(script, true);
	}
	DMAudio.ResetTimers(CTimer::m_snTimeInMilliseconds);
	CStats::Init();
	CPad::bHasPlayerCheated = false;
	TheCamera.m_mblur.m_DrunkBlurRed = -1;
	ResetBlur(&TheCamera.m_mblur);
	cPreferences::Instance()->SetMapTargetSet(false);
	CHud::Instance()->SetFreezeDuration(0);
	CHud::Instance()->SetFreezeState(0);
	CHud::Instance()->SetScriptZoneName(0);
	CTimer::m_snTotalTimePlayedInMilliseconds = 0;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
bool CGame::bDemoMode = true; // 0x3D842C
bool CGame::nastyGame = true; // 0x3D8434
bool CGame::germanGame; // 0x3D8438
bool CGame::frenchGame; // 0x3D843C
bool CGame::noProstitutes; // 0x3D8440
bool CGame::playingIntro; // 0x3D8444
int32 unk_489F08; // a load buffer is left, name of the variable unknown
int32 gbHideHud; // name ours: nothing of the HUD is drawn while it is set
int32 unk_48A640, unk_48A648;
bool gbNoAmbients; // 0x48A64C, name ours, set by the Lua function GenerateAmbients; nothing reads it
bool gbGameRestarted; // name ours: was CMenuManager::m_bGameRestarted
bool gbWantToRestart; // name ours: was CMenuManager::m_bWantToRestart, one byte for the audio
bool gbClockStopped; // name ours: CGame::Process does not update the clock
bool gbLoadCancelled; // 0x3DA198
char gaDatFile[544]; // 0x670A78

// Data that other files use (values and addresses from the original program)
int32 unk_489F0C = 0; // 0x489F0C, set to 0 at the end of a pause
