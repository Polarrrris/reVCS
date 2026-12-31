// main.cpp (0x21c238-0x21fb38): the loop of the game and what is drawn in each frame
#include "tostring.h"
#include "tinyxml.h"
#include "formats.h"
#include "game.h"
#include "camera.h"
#include "clouds.h"
#include "coronas.h"
#include "credits.h"
#include "display.h"
#include "dmaudio.h"
#include "font.h"
#include "menu.h"
#include "preferences.h"
#include "empirehud.h"
#include "cutscenemgr.h"
#include "inflate.h"
#include "fluff.h"
#include "general.h"
#include "glass.h"
#include "heap.h"
#include "hud.h"
#include "main.h"
#include "mattrenderer.h"
#include "messages.h"
#include "musicmanager.h"
#include "fontface.h"
#include "memorycard.h"
#include "onscreentimer.h"
#include "pad.h"
#include "skeleton.h"
#include "cdfile.h"
#include "particle.h"
#include "pickups.h"
#include "pointlights.h"
#include "render.h"
#include "renderer.h"
#include "rubbish.h"
#include "shadows.h"
#include "skidmarks.h"
#include "sprite2d.h"
#include "text.h"
#include "timecycle.h"
#include "timer.h"
#include "visibility.h"
#include "volatileram.h"
#include "watercannon.h"
#include "waterlevel.h"
#include "weaponeffects.h"
#include "weather.h"
#include "ZoneCull.h"
#include "3dmarkers.h"
#include "antennas.h"
#include "ropes.h"
#include "basestring.h"
#include "chunk.h"
#include "cdstream.h"
#include "memorycard.h"
#include "pools.h"
#include "ped.h"
#include "vehicle.h"
#include "streaming.h"
#include "texlist.h"
#include "usertracks.h"
#include "world.h"
#include "worldstream.h"
#include "script.h"
#include "garages.h"

#ifdef LCS_LIBRW
#include "native.h"
#include "../extras/settings.h"
#endif

// Functions of the platform code and of files that are not written, only what is called here
CSprite2d *LoadSplash(const char *name);
bool DoRslStuffBeginFrame(
	int16 topRed, int16 topGreen, int16 topBlue, int16 bottomRed, int16 bottomGreen, int16 bottomBlue, int16 alpha);
bool DoRslStuffBeginFrame_Setup(
	int16 topRed, int16 topGreen, int16 topBlue, int16 bottomRed, int16 bottomGreen, int16 bottomBlue, int16 alpha);
void DoRslStuffEndFrame(bool flip);
void DoRslRenderHorizon();
void SetLightsWithTimeOfDayColour();
void DoFade();
void DrawLoadingText();
void gpuFlush();
void CameraSize(RslCamera *camera, void *rect, float viewWindow, float aspectRatio);
RslCamera *RslCameraClear(RslCamera *camera, void *colour, int32 mode); // 0x100740, empty; name after RenderWare
RslCamera *RslCameraSetFogDistance(RslCamera *camera, float distance); // 0x100748, empty
bool Initialise3D(void *param); // 0x1F4D80, name after Vice City, the tables call it CColModel::CalculateTrianglePlanes
bool AttachInput(); // ComponentAttach
int32 GetScreenX(); // 0x2D9AB0
int32 GetTextureScissor(); // 0x2A1BA0
void SetTextureScissor(int32 value); // 0x2A1B90, names ours: a register value for 2D drawing
void WaitForVU1();
void unk_2C9700(); // calls MakeEnvironmentTexture
void unk_325C98(); // empty
void unk_1CAF30(); // empty, probably CFluff::Render or snow
void CdStreamUpdateError();
RslCamera *RslCameraBeginUpdate(RslCamera *camera);
RslCamera *RslCameraEndUpdate(RslCamera *camera);
void RenderScene();
void RenderDebugShit();
void RenderEffects();
void Render2dStuff();
void RenderMenus();
void Render2dStuffAfterFade();
void LoadResourceImage();
bool UnloadResourceImage(); // 0x104970, name ours
// 0x2D9420
void CreateOffscreenTextures(int32 interlace, int32 kind, int16 displayWidth, int16 displayHeight, int16 displayFormat,
	int16 width, int16 height, int16 format, int16 depthFormat);
bool DestroyOffscreenTextures(); // 0x2D95E8, name ours
int32 GetVBlankCount(); // 0x2D9350, name ours
float GetTimeInSeconds(); // 0x2B5118, name ours: from the cycle counter
void PlayMovie(const char *name, int32 x, int32 y); // 0x35A020, name ours
void BeginBatch();
extern "C" void __main();
bool ParseArguments(int32 argc, char **argv); // 0x21C260, name ours
// empty or only for the log
void unk_146F10();
void unk_21C238();
void unk_21C240();
void unk_21C248();
int32 unk_179268();
void unk_1F3F90();
void unk_1A7D60();
void MoviePlayerOpen();
void MoviePlayerClose(); // 0x359F40, 0x35A000, names ours: called around the films
void InitialiseDiscDirectory();
void unk_1F2EB0(); // empty
bool IsCardWorkWaiting(); // the splash screen or the menu draws already
void SoftenPicture();
void PS2AlphaFunc(int32 func, int32 ref, int32 mask, bool writeColour); // WorldStream.cpp
CSprite2d *LoadSplash(const char *name);
void UnloadSplash();
#define SPLASH_TEXLIST "splash"
extern bool gbGameRestarted, gbWantToRestart; // Game.cpp
extern int32 gHalfColours2D; // DrawImmediate.cpp
extern bool4 gbLighting;
void RslTexListSetCurrent(RslTexList *list);
RslTexture *TextureDefaultFind(const char *name);
void SystemInit();
void LoadingScreen(const char *text1, const char *text2, const char *splash, int32 final);
RslTexture *RslTexListFindNamedTexture(RslTexList *list, const char *name);
void InitialiseLanguage();
void PlayIntroMovies(); // 0x1F3728, name ours
void GameInit(bool onlyRenderer);
void GameStart();

int32 unk_486DD8 = 0; // not used
volatile bool gbStartNewGame = false; // 486ddc, name ours; volatile: GameCoreTick reads it again after every branch
bool requestSplashScreen = false; // 486de0
// 486de4, name ours: nothing is drawn, the splash screen stays (cleared by ClearMultiplayerSplashScreen)
bool gbLoadingSplash = true;
int32 unk_486DE8 = 0; // not used
int32 unk_486DEC = 0; // not used
bool4 gMemoryStickLoadOK = BOOL4(false); // 486df0
int32 unk_486DF4 = 0; // not used
bool gb3DInitialised = false; // 486df8, name ours
int32 unk_486DFC = 0; // not used
int32 unk_486E00 = 0; // not used
float gNumberOfChunksLoaded = 0.0f; // 486e04, name after Vice City
int32 unk_486E08 = 0; // not used
bool gbDrawNoMeshes = false; // 0x486E0C, name ours: never set
int32 unk_486E10 = 0; // not used
bool gbInStreamingFailure = false; // 486e14, name ours
bool gbInMainFailure = false; // 486e18, name ours
bool unk_486E1C = true; // cleared by LucidGameInit
bool gbMultiplayerSplashScreen = false; // 486e20, name ours
float gBlackScreenTime = 0.0f; // 486e24: when the screen got black, 0: it is not
bool gInGameCore = false; // 486e28
float gLoadingTextAlpha = 0.0f; // 486e2c, name ours
bool gbLoadingTextVisible = false; // 486e30, name ours
int32 gSavedDrawState = 1; // 486e34, name ours: the draw state of the menu before a disc error, 1: none
float gDiscErrorTime = 0.0f; // 486e38, name ours
extern uint8 gSplashScreens[6][2]; // 486e40, name ours
extern int32 gNextSplashScreen;
extern const char *gLevelSplashScreen; // 486e54, name ours
extern int32 gLoadingScreenMsg;
extern bool gbSlowMode; // 487a48, name ours; never set
extern int32 OS_Language, gbInitialisingLanguage;
extern bool gbTexturesDestroyed;
extern bool unk_48A62C;
extern int32 gPointLightsUsed PC_NAME("_ZN12CPointLights9NumLightsE"); // CPointLights::NumLights
extern CRGBA gColourTop; // 4ff858
extern CRGBA unk_4FF860;
extern CSprite2d gSplashSprite; // 4ff868, name ours
extern char gStatString[256];
extern uint16 gUString[256], gUString2[256];
extern uint16 *gDiscErrorText; // 486e84, name ours

// Data that is declared elsewhere; values from the original executable (pc/data.py)
void
unk_21C238()
{
}
void
unk_21C240()
{
}
void
unk_21C248()
{
}
void
unk_21C258()
{
}
bool
ParseArguments(int32, char **)
{
	unk_48A62C = true;
	return true;
}

// Handlers for a full heap: free something and try again

void
EnsureAsMuchOfStreamingMemIsAsMovableAsPossible()
{
	CStreaming::LoadAllRequestedModels(false);
	cWorldStream *stream = cWorldStream::Instance();
	while (!stream->IsStreamingComplete())
		stream->PollStreaming(true);
	gpuFlush();
	if (cSmallHeap::msInstance.GetNumFixedBlocks())
		cSmallHeap::msInstance.GetFirstFixedBlock();
}

void *
ShMemoryFailureHandler(base::cMemoryManager *manager, uint32 size)
{
	if (!gbInStreamingFailure) {
		gbInStreamingFailure = true;
		EnsureAsMuchOfStreamingMemIsAsMovableAsPossible();
		cSmallHeap::msInstance.DefragmentAll();
		CStreaming::FixupAfterDefrag();
		CStreaming::MakeSpaceFor(size);
		gpuFlush();
		cSmallHeap::msInstance.DefragmentAll();
		CStreaming::FixupAfterDefrag();
		gbInStreamingFailure = false;
		return manager->Allocate(size);
	}
	gbInStreamingFailure = false;
	return nil;
}

void *
VolMemoryFailureHandler(base::cMemoryManager *manager, uint32 size)
{
	cVolatileRam::msInstance.Unlock(false);
	cVolatileRam::msInstance.Lock(false);
	return manager->Allocate(size);
}

void *
LevelMemoryFailureHandler(base::cMemoryManager *manager, uint32 size) // name ours
{
	cWorldStream::Instance()->FreeLevelModels();
	return manager->Allocate(size);
}

void *
MainMemoryFailureHandler(base::cMemoryManager *manager, uint32 size)
{
	if (!gbInMainFailure) {
		gbInMainFailure = true;
		uint32 freeMemory = manager->GetFreeMemory();
		CPedPool *peds = CPools::ms_pPedPool;
		for (int32 i = 0; i < peds->GetSize(); i++) {
			CPed *ped = peds->GetAt(i);
			if (ped && ped->CanBeDeleted()) {
				CWorld::Remove(ped);
				delete ped;
			}
		}
		CVehiclePool *vehicles = CPools::ms_pVehiclePool;
		for (int32 i = 0; i < vehicles->GetSize(); i++) {
			CVehicle *veh = vehicles->GetAt(i);
			if (veh && veh->CanBeDeleted()) {
				CWorld::Remove(veh);
				delete veh;
			}
		}
		freeMemory = manager->GetFreeMemory() - freeMemory;
		if (freeMemory)
			gbInMainFailure = false;
		return manager->Allocate(size);
	}
	gbInMainFailure = false;
	return nil;
}

int32
LucidGameInit(int32 argc, char **argv)
{
	cSmallHeap::msInstance.SetFailureHandler(ShMemoryFailureHandler);
	cVolatileRam::msInstance.SetFailureHandler(VolMemoryFailureHandler);
	cMainMemoryManager::Instance()->SetFailureHandler(MainMemoryFailureHandler);
	gLevelMemory.SetFailureHandler(LevelMemoryFailureHandler);
	// memory for the small blocks: size of a block, bytes
	cMainMemoryManager::Instance()->ReservePool(4, 8192);
	cMainMemoryManager::Instance()->ReservePool(8, 1024);
	cMainMemoryManager::Instance()->ReservePool(12, 3072);
	cMainMemoryManager::Instance()->ReservePool(16, 3072);
	cMainMemoryManager::Instance()->ReservePool(24, 3072);
	cMainMemoryManager::Instance()->ReservePool(32, 2048);
	cMainMemoryManager::Instance()->ReservePool(40, 15360);
	cMainMemoryManager::Instance()->ReservePool(48, 3072);
	cMainMemoryManager::Instance()->ReservePool(56, 62464);
	cMainMemoryManager::Instance()->ReservePool(64, 2048);
	cMainMemoryManager::Instance()->ReservePool(80, 6144);
	cMainMemoryManager::Instance()->ReservePool(96, 4096);
	cMainMemoryManager::Instance()->ReservePool(112, 40960);
	cMainMemoryManager::Instance()->ReservePool(128, 10240);
	cMainMemoryManager::Instance()->ReservePool(144, 6144);
	cMainMemoryManager::Instance()->ReservePool(160, 2048);
	cMainMemoryManager::Instance()->ReservePool(176, 282624);
	cMainMemoryManager::Instance()->ReservePool(192, 2048);
	cMainMemoryManager::Instance()->ReservePool(208, 6144);
	cMainMemoryManager::Instance()->ReservePool(224, 10240);
	cMainMemoryManager::Instance()->ReservePool(240, 34816);
	cMainMemoryManager::Instance()->ReservePool(256, 22528);
	base::SeedRandom(ReadCycleCounter());
	SystemInit();
	InitialiseDiscDirectory();
	cWorldStream::Instance()->Init();
	cUserTracks::Instance();
	unk_486E1C = false;
	if (!RslEventHandler(rsINITIALIZE, nil))
		return 0;
	cSmallHeap::msInstance.Initialise();
	InitialiseLanguage();
	PlayIntroMovies();
	GameInit(false);
	CGame::InitialiseOnceAfterRsl3DEngine();
	GameStart();
	return 0;
}

int32
GTAGameInit(int32 argc, char **argv)
{
	__main();
	if (!ParseArguments(argc, argv))
		return 0;
	return LucidGameInit(argc, argv);
}

void
SystemInit()
{
	unk_146F10();
	unk_21C248();
	unk_179268();
	unk_21C238();
	unk_21C240();
	unk_1F3F90();
	CPad::Initialise();
	CPad::GetPad(0)->Mode = 0;
	cLanguage::Instance()->unk_0 = 0;
	CGame::germanGame = false;
	CGame::frenchGame = false;
	CGame::nastyGame = true;
	cPreferences::Instance()->SetSubtitles(false);
	cPreferences::Instance()->SetWidescreen(false);
	REPLAY(cPreferences::Instance()->SetWidescreen(SettingWide());)
	TheMemoryCard.Init();
	CGame::nastyGame = true;
	CGame::germanGame = false;
}

void
PlayIntroMovies()
{
	MoviePlayerOpen();
	PlayMovie("cdrom0:\\MOVIES\\STINGS.PSS;1", 0, 1000000);
	PlayMovie("cdrom0:\\MOVIES\\INTRO.PSS;1", 0, 10);
	MoviePlayerClose();
	memset((void *)SCRATCHPAD(0), 0, 0x4000); // the scratch pad
}

void
GameInit(bool onlyRenderer)
{
	if (onlyRenderer == true) {
		Initialise3D(nil);
		gb3DInitialised = true;
		return;
	}
	if (!gb3DInitialised)
		Initialise3D(nil);
	else if (gbTexturesDestroyed) { // by InitialiseLanguage
		CreateOffscreenTextures(3, 3, 640, 448, 0, 640, 448, 0, 49);
		LoadResourceImage();
	}
	LoadingScreen(nil, nil, "SCEALE", 0);
	LoadingScreen(nil, nil, nil, 0);
}

void
InitialiseLanguage()
{
	bool noPad = false;
	int32 state = TheMemoryCard.CheckCardStateAtGameStartUp(0);
	for (int32 i = 99; i >= 0; i--)
		CPad::UpdatePads();
	if (CPad::bDisplayNoControllerMessage) {
		state = 1;
		noPad = true;
	} else if (CPad::bObsoleteControllerMessage) {
		state = 1;
		noPad = true;
	}
	if (state == 0)
		OS_Language = 1;
	else if ((uint32)state < 4) {
		CText::GetInstance()->Unload();
		CText::GetInstance()->Load();
		gbInitialisingLanguage = true;
		GameInit(true);
		cMenu::Instance()->LoadLanguageTextures();
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		cMenu::Instance()->CheckMemoryCard(noPad);
		gbInitialisingLanguage = false;
		CFont::Shutdown();
		cMenu::Instance()->UnloadLanguageTextures();
		UnloadResourceImage();
		DestroyOffscreenTextures();
		gDisplayList.SendBuffer();
		gbTexturesDestroyed = true;
		cMenu::Instance()->m_bControllerMessage = false;
	}
}

void
unk_1F3F90()
{
}

bool
DoRslStuffBeginFrame(
	int16 topRed, int16 topGreen, int16 topBlue, int16 bottomRed, int16 bottomGreen, int16 bottomBlue, int16 alpha)
{
	CRGBA top, bottom;
	CDraw::CalculateAspectRatio();
	top.r = topRed;
	top.g = topGreen;
	top.b = topBlue;
	top.a = alpha;
	bottom.r = bottomRed;
	bottom.g = bottomGreen;
	bottom.b = bottomBlue;
	bottom.a = alpha;
	CameraSize(Scene.camera, nil, tanf(CDraw::ms_fFOV * 0.008726647f), CDraw::ms_fAspectRatio);
	CVisibilityComponents::SetRslCamera(Scene.camera);
	if (!RsCameraBeginUpdate(Scene.camera))
		return false;
	RslCameraClear(Scene.camera, &top, 6);
	CSprite2d::InitPerFrame();
	if (alpha != 0)
		CSprite2d::DrawRect(CRect(0.0f, 0.0f, 640.0f, 448.0f), bottom, bottom, top, top);
	return true;
}

bool
DoRslStuffBeginFrame_Setup(
	int16 topRed, int16 topGreen, int16 topBlue, int16 bottomRed, int16 bottomGreen, int16 bottomBlue, int16 alpha)
{
	float viewWindow = tanf(CDraw::ms_fFOV * 0.008726647f);
	CDraw::CalculateAspectRatio();
	CameraSize(Scene.camera, nil, viewWindow, CDraw::ms_fAspectRatio);
	CVisibilityComponents::SetRslCamera(Scene.camera);
	if (!RsCameraBeginUpdate(Scene.camera))
		return false;
	bool inAircraft = false;
	if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_1STPERSON && FindPlayerVehicle()) {
		uint32 type = FindPlayerVehicle()->m_vehType;
		if (type == VEHICLE_TYPE_HELI || type == VEHICLE_TYPE_PLANE)
			inAircraft = true;
	}
	if (inAircraft)
		RslCameraClear(Scene.camera, (uint8 *)&gColourTop, 7);
	else
		RslCameraClear(Scene.camera, (uint8 *)&gColourTop, 6);
	TheCamera.UpdateViewMatrix();
	REPLAY(ReplayScene();)
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterPixelData);
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
	CClouds::RenderBackground(topRed, topGreen, topBlue, bottomRed, bottomGreen, bottomBlue, alpha);
	return true;
}

void
DoRslRenderHorizon()
{
	CClouds::RenderHorizon();
}

void
DoFade()
{
	if (cMenu::Instance()->IsActive()) {
		if (!cMenu::Instance()->m_bLoadWanted) {
			requestSplashScreen = false;
			return;
		}
	}
	if (!requestSplashScreen && CDraw::FadeValue == 0 && cPreferences::Instance()->GetBrightness() >= 256)
		return;
	uint32 full = 256;
	CSprite2d *splash = LoadSplash(nil);
	CRGBA colour;
	int32 fade = CDraw::FadeValue;
	CRect rect;
	uint32 value = cPreferences::Instance()->GetBrightness();
	int32 limited = full < value ? full : value;
	int32 brightness = 50;
	if (brightness < limited)
		brightness = limited;
	if (TheCamera.m_FadeTargetIsSplashScreen)
		fade = 0;
	int32 sum = fade + 256;
	if (sum == brightness) {
		colour.a = 0;
		colour.b = 0;
		colour.g = 0;
		colour.r = 0;
	} else {
		//! MAYBE: divisor and opacity as variables are needed for the match
		int32 divisor = sum - brightness;
		int32 alpha = 255 - (int32)(full - fade) * brightness / 256;
		int32 opacity = 0;
		if (alpha >= 0)
			opacity = alpha;
		colour.r = CDraw::FadeRed * fade / divisor;
		colour.g = CDraw::FadeGreen * fade / divisor;
		colour.b = CDraw::FadeBlue * fade / divisor;
		colour.a = opacity;
		colour.a = MinV<int32>(255, colour.a + (int32)(colour.a * 0.234375f));
	}
	rect = CRect(0.0f, 0.0f, 480.0f, 272.0f);
	CSprite2d::DrawRect(rect, colour, true);
	if (CDraw::FadeValue != 0 && TheCamera.m_FadeTargetIsSplashScreen) {
		colour.r = 255;
		colour.g = 255;
		colour.b = 255;
		colour.a = CDraw::FadeValue;
		splash->Draw(CRect(0.0f, 0.0f, 480.0f, 272.0f), colour, colour, colour, colour);
	} else
		requestSplashScreen = false;
}

// The loading text blinks while the screen has been black for a while; messages about the disc
void
DrawLoadingText()
{
	if (!CText::GetInstance()->AreDiscMessagesLoaded())
		return;
	float delay = 1.0f;
	if (gInGameCore)
		delay = 5.0f;
	bool white = false;
	CTimer::m_CodePause = IsDiscError();
	bool wasVisible = gbLoadingTextVisible;
	gbLoadingTextVisible = false;
	if (CDraw::FadeRed == 255 && CDraw::FadeGreen == 255 && CDraw::FadeBlue == 255)
		white = true;
	if (gBlackScreenTime != 0.0f && !cMenu::Instance()->IsActive()) {
		bool show = true;
		if (white) { // death and arrest fade to white
			show = false;
			if (FindPlayerPed()) {
				if (FindPlayerPed()->m_nPedState == PED_DIE || FindPlayerPed()->m_nPedState == PED_DEAD ||
					FindPlayerPed()->m_nPedState == PED_ARRESTED)
					show = true;
			}
		}
		float time = GetTimeInSeconds() - gBlackScreenTime;
		if (show && time > delay) {
			gbLoadingTextVisible = true;
			if (!wasVisible) {
				time = delay;
				gBlackScreenTime = GetTimeInSeconds() - time;
			}
			gLoadingTextAlpha = Abs(fmodf(time * 2.0f - 1.0f, 2.0f) - 1.0f) * 255.0f;
		}
	}
	if (!gbLoadingTextVisible && gLoadingTextAlpha != 0.0f) {
		gLoadingTextAlpha -= 32.0f;
		if (gLoadingTextAlpha < 0.0f)
			gLoadingTextAlpha = 0.0f;
	}

	bool error = false;
	if (IsDiscError()) {
		if (gDiscErrorTime == 0.0f)
			gDiscErrorTime = GetTimeInSeconds();
		error = GetTimeInSeconds() - gDiscErrorTime > 2.0f;
	} else
		gDiscErrorTime = 0.0f;
	if (error || gLoadingTextAlpha != 0.0f) {
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::Reset();
		if (error) {
			if (white)
				CFont::SetColour(cColour(0, 0, 0, 255));
			else
				CFont::SetColour(cColour(237, 130, 180, 255));
			CFont::SetJustify(TEXT_CENTRE);
			CPad::GetPad(0)->StopShaking(0);
			CFont::SetRect(cTextRect(24.0f, 16.0f, 456.0f, 256.0f));
			if (gBlackScreenTime != 0.0f)
				CSprite2d::DrawRect(CRect(0.0f, 0.0f, 480.0f, 272.0f), CRGBA(0, 0, 0, 255), true);
			if (cMenu::Instance()->IsActive())
				CSprite2d::DrawRect(CRect(0.0f, 76.0f, 480.0f, 196.0f), CRGBA(50, 50, 50, 210), true);
			int32 height = CFont::GetNumberLines(gDiscErrorText, 0, cTextRect(20.0f, 0.0f, 460.0f, 272.0f), true) *
				CFont::GetHeight();
			CFont::PrintString(gDiscErrorText, 0, 136.0f - height * 0.5f);
			if (cMenu::Instance()->IsActive() && gSavedDrawState == 1) {
				if (cMenu::Instance()->m_nDrawState == 0 || cMenu::Instance()->m_nDrawState == 3)
					gSavedDrawState = cMenu::Instance()->m_nDrawState;
			}
			cMenu::Instance()->SetDrawState(2);
		}
		if (gLoadingTextAlpha != 0.0f) {
			CFont::SetJustify(TEXT_RIGHT);
			CFont::SetRect(cTextRect(24.0f, 16.0f, 456.0f, 256.0f));
			CFont::SetFontStyle(FONT_BANK);
			if (white)
				CFont::SetColour(cColour(0, 0, 0, gLoadingTextAlpha));
			else
				CFont::SetColour(cColour(237, 130, 180, gLoadingTextAlpha));
			CFont::PrintString(CText::GetInstance()->GetLoadingMessage(), 24, 16);
		}
	} else if (cMenu::Instance()->IsActive()) {
		if (gSavedDrawState == 0 || gSavedDrawState == 3) {
			cMenu::Instance()->SetDrawState(gSavedDrawState);
			gSavedDrawState = 1;
		}
	}
}

// once per picture of the television while something is loaded and the screen is black: the table calls it
// CdStreamUpdate
void
CdStreamUpdate()
{
	static int32 gLastVBlankCount; // 4ff7d0, name ours
	if (GetVBlankCount() == gLastVBlankCount)
		return;
	gLastVBlankCount = GetVBlankCount();
	if (IsCardWorkWaiting())
		return;
	if (!CText::GetInstance()->AreDiscMessagesLoaded())
		return;
	if (gBlackScreenTime == 0.0f && !IsDiscError())
		return;
	if (!DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255))
		return;
	CSprite2d::InitPerFrame();
	DefinedState();
	DoFade();
	Render2dStuffAfterFade();
	DoRslStuffEndFrame(true);
}

void
DoRslStuffEndFrame(bool flip)
{
	if (flip) {
		if (TheCamera.GetScreenFadeStatus() == FADE_2) {
			if (gBlackScreenTime == 0.0f)
				gBlackScreenTime = GetTimeInSeconds();
		} else if (TheCamera.GetScreenFadeStatus() == FADE_0)
			gBlackScreenTime = 0.0f;
		else if (TheCamera.GetScreenFadeStatus() == FADE_1 && TheCamera.m_fFLOATingFade < 240.0f)
			gBlackScreenTime = 0.0f;
	} else
		gBlackScreenTime = 0.0f;
	unk_1F2EB0();
	RslCameraEndUpdate(Scene.camera);
	RsCameraShowPixelData(Scene.camera);
}

bool
AttachInput()
{
	return true;
}

bool
Initialise3D(void *param)
{
	if (RslInitialize(param))
		return CGame::InitialiseRsl3DEngine();
	return false;
}

bool
IsSplashActive()
{
	return requestSplashScreen;
}

// nil: the last one
CSprite2d *
LoadSplash(const char *name)
{
	if (name == nil)
		return &gSplashSprite;
	requestSplashScreen = true;
	int32 slot = CTexListStore::FindTexListSlot(SPLASH_TEXLIST);
	if (slot == -1)
		slot = CTexListStore::AddTexListSlot(SPLASH_TEXLIST);
	RslTexList *list = CTexListStore::ms_pTexListPool->GetSlot(slot)->texList;
	RslTexture *texture = list ? RslTexListFindNamedTexture(list, name) : nil;
	if (texture == nil || texture->raster == nil) {
		UnloadSplash();
		base::cStringT<char> file;
		file += "cdrom0:/RUNDATA/SPLASH/";
		file += name;
		file += ".XTX";
		CTexListStore::LoadFile(file.m_data, slot);
		RslTexListSetCurrent(CTexListStore::ms_pTexListPool->GetSlot(slot)->texList);
		gSplashSprite.m_pTexture = TextureDefaultFind(name);
		CStreaming::RegisterPointer(&gSplashSprite, 1, true);
	}
	if (cMenu::Instance()->m_bWaitsForSplashScreen)
		cMenu::Instance()->SplashScreenLoaded();
	return &gSplashSprite;
}

void
UnloadSplash() // name ours
{
	requestSplashScreen = false;
	int32 slot = CTexListStore::FindTexListSlot(SPLASH_TEXLIST);
	if (slot != -1 && CTexListStore::ms_pTexListPool->GetSlot(slot)->texList) {
		CStreaming::UnregisterPointer(&gSplashSprite, 1);
		gSplashSprite.m_pTexture = nil;
		CTexListStore::RemoveTexList(slot);
	}
}

uint8 gSplashScreens[6][2] = { { 0, 1 }, { 2, 3 }, { 4, 5 }, { 6, 7 }, { 8, 9 }, { 10, 11 } };
int32 gNextSplashScreen = -1; // 486e4c, name ours
int32 unk_486E50 = 0; // not used

const char *
GetRandomSplashScreen()
{
	if (gNextSplashScreen == -1)
		gNextSplashScreen = CGeneral::GetRandomNumberInRange(0, 6);
	static char gSplashName[128]; // 4ff7d8
	int32 index = CGeneral::GetRandomNumberInRange(0, 2) + gNextSplashScreen * 2;
	gNextSplashScreen++;
	int32 splash = ((uint8 *)gSplashScreens)[index];
	if (gNextSplashScreen == 6)
		gNextSplashScreen = 0;
	sprintf(gSplashName, "loadsc%d", splash);
	return gSplashName;
}

const char *gLevelSplashScreen = "splash1";
const char *unk_486E58 = "splash1"; // not used
const char *unk_486E5C = "splash1"; // not used
const char *unk_486E60 = "splash1"; // not used
int32 gLoadingScreenMsg = 0; // 486e64, name ours: 0 none, 1 loading, 2 loading the last saved game, 3 loading failed

const char *
GetLevelSplashScreen(int32 level)
{
	return gLevelSplashScreen;
}

void
ResetLoadingScreenBar()
{
	if (gNumberOfChunksLoaded != 3.0f)
		gNumberOfChunksLoaded = 0.0f;
}

void
DrawLoadingBar(float progress)
{
	gHalfColours2D = 0;
	CSprite2d::DrawRect(CRect(34.0f, 248.0f, 151.0f, 258.0f), CRGBA(0, 0, 0, 204), true);
	CSprite2d::DrawRect(CRect(31.0f, 245.0f, 148.0f, 255.0f), CRGBA(0, 0, 0, 255), true);
	CSprite2d::DrawRect(CRect(32.0f, 246.0f, 147.0f, 254.0f), CRGBA(255, 255, 255, 255), true);
	CSprite2d::DrawRect(CRect(32.0f, 246.0f, 32.0f + progress * 115.0f, 254.0f), CRGBA(237, 130, 180, 255), true);
	gHalfColours2D = 1;
}

void
setLoadingScreenMsg(int32 msg)
{
	gLoadingScreenMsg = msg;
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline void
SetBounds(CRect &rect, float left, float top, float right, float bottom)
{
	rect.left = left;
	rect.top = top;
	rect.right = right;
	rect.bottom = bottom;
}

// the tables call it CMenuManager::MessageScreen. text1: not nil = with the bar; text2 is not read; final: 11 steps
// instead of 18
void
LoadingScreen(const char *text1, const char *text2, const char *splash, int32 final)
{
	//! GUESS: unused, inferred from the size of the frame
	uint8 unused[0xA0];
	CSprite2d *splashSprite = LoadSplash(splash);
	if (RslGlobal.quit)
		return;
	bool multiplayer = false;
	if (text1)
		multiplayer = strcmp(text1, "MULTI GAME") == 0;
	if (!DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, multiplayer ? 0 : 255))
		return;
	CSprite2d::InitPerFrame();
	DefinedState();
	CRect rect(0.0f, 0.0f, 480.0f, 272.0f);
	if (multiplayer) {
		SetBounds(rect, 0.0f, 0.0f, 1.0f, 1.0f);
	}
	CRGBA white(255, 255, 255, 255);
	RslRenderStateSet(RslRenderState(2), (void *)true);
	rect.left -= 1.0f;
	rect.top -= 1.0f;
	rect.right += 1.0f;
	rect.bottom += 1.0f;
	int32 scissor = GetTextureScissor();
	SetTextureScissor(GetScreenX() << 11);
	WaitForVU1();
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)false);
	splashSprite->Draw(rect, white);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
	SetTextureScissor(scissor);
	rect = CRect(0.0f, 0.0f, 640.0f, 448.0f);
	if (gLoadingScreenMsg != 0) {
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::Reset();
		CFont::SetJustify(TEXT_CENTRE);
		if (gLoadingScreenMsg == 1)
			CFont::PrintString(CText::GetInstance()->Get("LOADING"), 0, 240);
		else if (gLoadingScreenMsg == 2)
			CFont::PrintString(CText::GetInstance()->Get("AUTOLD"), 0, 96);
		else if (gLoadingScreenMsg == 3) {
			CFont::PrintString(CText::GetInstance()->Get("LDFAIL"), 0, 96);
			CFont::PrintString(CText::GetInstance()->Get("LDWAIT"), 0, 150);
		}
	}

	if (text1) {
		gNumberOfChunksLoaded += 1.0f;
		float progress;
		if (final) {
			if (gNumberOfChunksLoaded > 11.0f)
				gNumberOfChunksLoaded = 11.0f;
			progress = gNumberOfChunksLoaded * (1.0f / 11.0f);
		} else {
			if (gNumberOfChunksLoaded > 18.0f)
				gNumberOfChunksLoaded = 18.0f;
			progress = gNumberOfChunksLoaded * (1.0f / 18.0f);
		}
		DrawLoadingBar(progress);
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::Reset();
		CFont::SetJustify(TEXT_RIGHT);
	}
	DoRslStuffEndFrame(false);
}

void
LoadingIslandScreen(const char *)
{
	CSprite2d *splashSprite = LoadSplash(GetLevelSplashScreen(CGame::currLevel));
	if (!DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255))
		return;
	CSprite2d::InitPerFrame();
	DefinedState();
	CRect rect(0.0f, 0.0f, 480.0f, 272.0f);
	CRGBA white(255, 255, 255, 255);
	CSprite2d::DrawRect(CRect(0.0f, 0.0f, 480.0f, 272.0f), CRGBA(0, 0, 0, 255), true);
	splashSprite->Draw(rect, white, white, white, white);
	DoRslStuffEndFrame(false);
	if (!DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255))
		return;
	DoRslStuffEndFrame(false);
	gpuFlush();
}

void
MemoryCardVersionCheck()
{
}

// stands still until start or select of the second controller is pressed
void
ProcessSlowMode()
{
	bool first = true;
	CControllerState state = CPad::GetPad(0)->NewState;
	while (!CPad::GetPad(1)->GetSelectJustDown() && !CPad::GetPad(1)->NewState.Start) {
		if (first) {
			first = false;
			CTimer::Stop();
		}
		CPad::UpdatePads();
		RslCameraBeginUpdate(Scene.camera);
		RslCameraEndUpdate(Scene.camera);
		if (CPad::GetPad(1)->GetSelectJustDown() || CPad::GetPad(1)->NewState.Start)
			break;
	}
	CPad::GetPad(0)->OldState = state;
	CPad::GetPad(0)->NewState = state;
}

void
MemoryCardShit()
{
}

// the parts that draw the scene are left out when the display list is nearly full
inline bool
DisplayListHasRoom()
{
	return gDisplayList.GetFree() >= 0x12C00;
} // name ours

// returns false when the game is to be started again
bool
GameCoreTick()
{
	CdStreamUpdateError();
	cMainMemoryManager::Instance()->CheckHeap();
	cSmallHeap::msInstance.CheckHeap();
	if (cVolatileRam::msInstance.m_locked)
		cVolatileRam::msInstance.CheckHeap();
	CSprite2d::InitPerFrame();
	CPointLights::NumLights = 0;
	gInGameCore = true;
	CGame::Process();
	gInGameCore = false;
	if (!gbGameRestarted)
		DMAudio.Service();
	SetLightsWithTimeOfDayColour();
	if (gbStartNewGame) {
		TheCamera.Fade(0.0f, FADE_OUT);
		LoadSplash(GetRandomSplashScreen());
		TheCamera.m_FadeTargetIsSplashScreen = true;
		CDraw::FadeValue = 255;
		gbStartNewGame = false;
	}
	if (TheCamera.GetScreenFadeStatus() == FADE_2) {
		CMessages::DisplayAfterFade();
		if (gMemoryStickLoadOK) {
			gMemoryStickLoadOK = false;
			gbGameRestarted = true;
			gbWantToRestart = true;
		}
	}
	if (gbWantToRestart) {
		gBlackScreenTime = 0.0f;
		gbLoadingSplash = true;
		TheCamera.Fade(0.0f, FADE_OUT);
		TheCamera.m_FadeTargetIsSplashScreen = true;
		TheCamera.ProcessFade();
		LoadingScreen(nil, nil, nil, 0);
		return false;
	}
	if (!gbMultiplayerSplashScreen && !gbLoadingSplash) {
		if (!cMenu::Instance()->IsActive() && TheCamera.GetScreenFadeStatus() != FADE_2) {
			if (CWeather::LightningFlash && !CCullZones::CamNoRain())
				DoRslStuffBeginFrame_Setup(255, 255, 255, 255, 255, 255, 255);
			else
				DoRslStuffBeginFrame_Setup(pTimeCycle->m_nCurrentSkyTopRed, pTimeCycle->m_nCurrentSkyTopGreen,
					pTimeCycle->m_nCurrentSkyTopBlue, pTimeCycle->m_nCurrentSkyBottomRed,
					pTimeCycle->m_nCurrentSkyBottomGreen, pTimeCycle->m_nCurrentSkyBottomBlue, 255);
			DefinedState();
			RslCameraSetFarClipPlane(Scene.camera, 2000.0f);
			RslCameraSetFogDistance(Scene.camera, pTimeCycle->m_fCurrentFogStart);
			RenderScene();
			if (DisplayListHasRoom())
				RenderEffects();
			RenderDebugShit();
			if (DisplayListHasRoom())
				TheCamera.RenderMotionBlur();
			Render2dStuff();
		} else {
			CDraw::CalculateAspectRatio();
			CameraSize(Scene.camera, nil, tanf(CDraw::ms_fFOV * 0.008726647f), CDraw::ms_fAspectRatio);
			CVisibilityComponents::SetRslCamera(Scene.camera);
			RsCameraBeginUpdate(Scene.camera);
			RslCameraClear(Scene.camera, (uint8 *)&gColourTop, 2);
		}
		RenderMenus();
		DoFade();
		if (!gbStartNewGame && gbGameRestarted == true) {
			DoRslStuffEndFrame(true);
			return false;
		}
		gInGameCore = true;
		Render2dStuffAfterFade();
		gInGameCore = false;
		CCredits::Render();
		gInGameCore = true;
		DoRslStuffEndFrame(true);
	}
	if (gbStartNewGame) {
		LoadSplash(GetRandomSplashScreen());
		TheCamera.Fade(0.0f, FADE_OUT);
		TheCamera.m_FadeTargetIsSplashScreen = true;
		CDraw::FadeValue = 255;
		gbStartNewGame = false;
	}
	CTimer::Update();
	MemoryCardShit();
	if (gbSlowMode)
		ProcessSlowMode();
	return true;
}

void
GameStart()
{
	setLoadingScreenMsg(0);
	CTimer::Initialise();
	CGame::Initialise("CONFIGS\\GTA_VC.DAT");
	LoadingScreen("Starting Game", nil, nil, 0);
	MemoryCardVersionCheck();
	LookForRecentSave();
	if (b_FoundRecentSavedGameWantToLoad)
		LoadSplash(GetLevelSplashScreen(CGame::currLevel));
	CTimer::Update();
restart:
	unk_1A7D60();
	while (gbWantToRestart != true && b_FoundRecentSavedGameWantToLoad != true)
		GameCoreTick();
	CPad::ResetCheats();
	CPad::StopPadsShaking();
	DMAudio.ChangeMusicMode(3);
	CGame::ShutDownForRestart();
	CTimer::Stop();
	if (gbWantToRestart == true || b_FoundRecentSavedGameWantToLoad == true) {
		if (b_FoundRecentSavedGameWantToLoad == true) {
			gbWantToRestart = true;
			gbGameRestarted = true;
		}
		CGame::InitialiseWhenRestarting();
		gbWantToRestart = false;
		DMAudio.ChangeMusicMode(1);
		goto restart;
	}
	DMAudio.Terminate();
}

void
RenderScene()
{
	CClouds::Render();
	DoRslRenderHorizon();
	MattRenderScene();
	DefinedState();
	CMattRenderer::Instance()->ResetRenderStates();
	CRenderer::RenderBoats();
	CMattRenderer::Instance()->RenderWater();
	SoftenPicture();
	DefinedState();
	PS2AlphaFunc(7, 240, 255, true);
	CVisibilityComponents::RenderAlphaRotors();
	PS2AlphaFunc(7, 16, 255, false);
}

void
RenderDebugShit()
{
}

void
RenderEffects()
{
	if (!DisplayListHasRoom())
		return;
	CGlass::Render();
	if (!DisplayListHasRoom())
		return;
	CShadows::RenderStaticShadows();
	if (!DisplayListHasRoom())
		return;
	unk_2C9700();
	if (!DisplayListHasRoom())
		return;
	CShadows::RenderStoredShadows();
	if (!DisplayListHasRoom())
		return;
	CSkidmarks::Render();
	if (!DisplayListHasRoom())
		return;
	CRubbish::Render();
	if (!DisplayListHasRoom())
		return;
	DefinedState();
	CRenderer::RenderVehicles();
	if (!DisplayListHasRoom())
		return;
	if (!DisplayListHasRoom())
		return;
	cWorldStream::Instance()->Render(2);
	CMattRenderer::Instance()->ResetRenderStates();
	if (!DisplayListHasRoom())
		return;
	CRenderer::RenderAlphaEntities();
	DefinedState();
	PS2AlphaFunc(7, 240, 255, true);
	if (!DisplayListHasRoom())
		return;
	CVisibilityComponents::RenderAlphaRotors();
	PS2AlphaFunc(7, 16, 255, false);
	DefinedState();
	if (!DisplayListHasRoom())
		return;
	CWeather::RenderRainStreaks();
	CCoronas::RenderSunReflection();
	gbLighting = false;
	if (!DisplayListHasRoom())
		return;
	CWaterCannons::Render();
	if (!DisplayListHasRoom())
		return;
	CAntennas::Render();
	if (!DisplayListHasRoom())
		return;
	CSpecialFX::Render();
	CRopes::Render();
	if (!DisplayListHasRoom())
		return;
	CCoronas::Render();
	if (!DisplayListHasRoom())
		return;
	CParticle::Render();
	if (!DisplayListHasRoom())
		return;
	CWeaponEffects::RenderAll();
	if (!DisplayListHasRoom())
		return;
	CPointLights::RenderFogEffect();
	if (!DisplayListHasRoom())
		return;
	CMovingThings::Render();
	if (!DisplayListHasRoom())
		return;
	if (!DisplayListHasRoom())
		return;
	CRenderer::RenderFirstPersonVehicle();
}

void
Render2dStuff()
{
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	if (CSpecialFX::bVideoCam)
		CSpecialFX::Render2DFXs();
	CPickups::RenderPickUpText();
	REPLAY(HudLayout(true);)
	if (TheCamera.m_WideScreenOn)
		TheCamera.DrawBordersForWideScreen();

	CCutsceneMgr::Instance()->DrawLetterbox();

	int32 weapon = 0;
	CPlayerPed *player = FindPlayerPed();
	if (player)
		weapon = player->GetWeapon()->m_eWeaponType;
	int32 mode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
	bool firstPerson = false;
	if (mode == CCam::MODE_SNIPER || mode == CCam::MODE_SNIPER_RUNABOUT || mode == CCam::MODE_ROCKETLAUNCHER ||
		mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT || mode == CCam::MODE_CAMERA || mode == 0x2F)
		firstPerson = true;
	// black bars around the picture of the sight
	if (((weapon == WEAPONTYPE_SNIPERRIFLE || weapon == WEAPONTYPE_ROCKET || weapon == WEAPONTYPE_LASERSCOPE ||
			 weapon == WEAPONTYPE_CAMERA) &&
			firstPerson) ||
		CHud::Instance()->m_bAlwaysDrawSight) {
		CRGBA black(0, 0, 0, 255);
		if (weapon == WEAPONTYPE_ROCKET) {
			CSprite2d::DrawRect(CRect(0.0f, 0.0f, 480.0f, 136.0f - 180.0f), black, true);
			CSprite2d::DrawRect(CRect(0.0f, 306.0f, 480.0f, 272.0f), black, true);
		} else if (weapon == WEAPONTYPE_CAMERA || CHud::Instance()->m_bAlwaysDrawSight) {
			CSprite2d::DrawRect(CRect(0.0f, 0.0f, 480.0f, 40.0f), black, true);
			CSprite2d::DrawRect(CRect(0.0f, 232.0f, 480.0f, 272.0f), black, true);
		} else {
			CSprite2d::DrawRect(CRect(0.0f, 0.0f, 480.0f, 136.0f - 210.0f), black, true);
			CSprite2d::DrawRect(CRect(0.0f, 346.0f, 480.0f, 272.0f), black, true);
		}
		int32 half = 210;
		if (weapon == WEAPONTYPE_CAMERA || CHud::Instance()->m_bAlwaysDrawSight) {
			if (WIDE_LAYOUT(cPreferences::Instance()->GetWidescreen()))
				half = 170;
		}
		CSprite2d::DrawRect(CRect(0.0f, 0.0f, 240 - half, 272.0f), black, true);
		CSprite2d::DrawRect(CRect(240 + half, 0.0f, 480.0f, 272.0f), black, true);
	}
	REPLAY(HudPlace(0, -1);)
	MusicManager.DisplayRadioStationName();
	REPLAY(HudPlace(0, 0);)
	cEmpireHud::Instance()->Draw();
	CHud::Instance()->Draw();
	if (!CSpecialFX::bVideoCam) // with the video camera they were drawn before the texts
		CSpecialFX::Render2DFXs();
	CUserDisplay::OnscnTimer.ProcessForDisplay();
	CMessages::Display();
	CDarkel::DrawMessages();
	CGarages::PrintMessages();
	REPLAY(HudLayout(false);)
}

inline int32
ClampColour(int32 v)
{
	int32 c = 0;
	if (v >= 0)
		c = MinV<int32>(255, v);
	return c;
}
void
RenderMenus()
{
	if (!cMenu::Instance()->IsActive())
		return;
	cMenu::Instance()->Draw();
	float brightness = cPreferences::Instance()->GetBrightness();
	CRGBA colour(0, 0, 0, ClampColour(127 - (int32)((brightness - 140.0f) * (16.0f / 37.0f))));
	CSprite2d::DrawRect(CRect(0.0f, 0.0f, 480.0f, 272.0f), colour, true);
}

void
Render2dStuffAfterFade()
{
	REPLAY(HudLayout(true);)
	if (!requestSplashScreen)
		CHud::Instance()->DrawAfterFade();
	REPLAY(HudPlace(0, 0);)
	DrawLoadingText();
	REPLAY(HudLayout(false);)
}

int32
AppEventHandler(int32 event, void *param)
{
	switch (event) {
	case rsINITIALIZE:
		CGame::InitialiseOnceBeforeRsl3DEngine();
		return RsInitialize() ? rsEVENTPROCESSED : rsEVENTERROR;
	case rsCAMERASIZE: {
		float viewWindow = tanf(CDraw::ms_fFOV * 0.008726647f);
		CameraSize(Scene.camera, param, viewWindow, 16.0f / 9.0f);
	}
		// fall through
	case rsRSLTERMINATE:
	case rsTERMINATE: return rsEVENTPROCESSED;
	case rsRSLINITIALIZE: return Initialise3D(param) ? rsEVENTPROCESSED : rsEVENTERROR;
	case rsPLUGINATTACH: return AttachInput() ? rsEVENTPROCESSED : rsEVENTERROR;
	default: return rsEVENTNOTPROCESSED;
	}
}

void
ClearMultiplayerSplashScreen()
{
	gbMultiplayerSplashScreen = false;
	gbLoadingSplash = false;
}

int32
Inflate(void *dst, void *src, uint32 dstSize, uint32 *size)
{
	z_stream stream;
	if (size)
		*size = 0;
	stream.zalloc = nil;
	stream.zfree = nil;
	stream.opaque = nil;
	inflateInit_(&stream, "1.2.2", sizeof(z_stream));
	stream.avail_out = dstSize;
	stream.avail_in = 0x1000000;
	stream.next_in = (uint8 *)src;
	stream.next_out = (uint8 *)dst;
	int32 result = inflate(&stream, 4); // Z_FINISH
	inflateEnd(&stream);
	if (size)
		*size = stream.next_out - (uint8 *)dst;
	return result;
}

CRGBA gColourTop;
CRGBA unk_4FF860; // not used
CSprite2d gSplashSprite;
