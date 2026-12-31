// CHud: health, money, clock, weapon, radar frame, help text, subtitles and big messages. Names after Vice City
#include "formats.h"
#include "tinyxml.h"
#include "hud.h"
#include "net2d.h"
#include "font.h"
#include "text.h"
#include "messages.h"
#include "camera.h"
#include "render.h"
#include "radar.h"
#include "timer.h"
#include "clock.h"
#include "world.h"
#include "ped.h"
#include "wanted.h"
#include "weapon.h"
#include "modelinfo.h"
#include "playerinfo.h"
#include "pools.h"
#include "script.h"
#include "stats.h"
#include "streaming.h"
#include "texlist.h"
#include "general.h"
#include "dmaudio.h"
#include "darkel.h"
#include "cutscenemgr.h"
#include "pad.h"
#include "onscreentimer.h"
#include "preferences.h"

extern "C" int sprintf(char *str, const char *format, ...);
extern "C" int atoi(const char *str);
#include "display.h"
#include "game.h"
inline TexListDef *
GetTexList(int32 slot)
{
	return CTexListStore::ms_pTexListPool->GetSlot(slot);
} // name ours
RslTexture *RslTexListFindHashNamedTexture(RslTexList *texList, uint32 key);
extern char gString[];
extern uint16 gUString[];

#define PLAYERINFO CWorld::Players[CWorld::PlayerInFocus]
#define WIDESCREEN WIDE_LAYOUT(cPreferences::Instance()->GetWidescreen())
#define SHOWHUD (cPreferences::Instance()->GetShowHud())
struct sWeaponFilenames {
	const char *name, *mask;
};

int16 PagerOn = 0, OddJob2On = 0;
RslTexture *gpSniperSightTex = nil, *gpRocketSightTex = nil, *gpViewFinderTex = nil, *gpLaserSightTex = nil,
		   *gpLaserDotTex = nil;
sWeaponFilenames WeaponFilenames[NUM_HUD_SPRITES] = { { "fist", "noMaskNeeded" }, { "brassk", "brasskA" },
	{ "screw", "screwA" }, { "golf", "golfA" }, { "nightstick", "nightstickA" }, { "knife", "knifeA" },
	{ "bat", "batm" }, { "hammer", "hammerA" }, { "cleaver", "cleaverA" }, { "machete", "macheteA" },
	{ "sword", "swordA" }, { "chainsaw", "chainsawA" }, { "grenade", "grenadeA" }, { "grenade", "grenadeA" },
	{ "teargas", "teargasA" }, { "molotov", "molotovA" }, { "rocket", "rocketA" }, { "handGun1", "handGun1A" },
	{ "", "" }, { "python", "pythonA" }, { "chromegun", "chromegunA" }, { "shotgspa", "spasshotGunA" },
	{ "stubshotGun", "stubshotGunA" }, { "tec9", "tec9A" }, { "uzi1", "uzi1A" }, { "uzi2", "uzi2A" }, { "mp5", "mp5A" },
	{ "", "" }, { "m4", "m4A" }, { "ruger", "rugerA" }, { "sniper", "sniperA" }, { "laserscope", "laserscopeA" },
	{ "pager", "pagerm" }, { "rocket", "rocketA" }, { "flamer", "flamerA" }, { "m60", "m60A" },
	{ "minigun", "minigunA" }, { "bomb", "bombA" }, { "", "" }, { "camera", "cameraA" }, { "", "" },
	{ "siterocket", "siterocket" }, { "", "" }, { "", "" }, { "", "" }, { "", "" }, { "", "" }, { "", "" }, { "", "" },
	{ "", "" }, { "radardisc", "radardisc" }, { "radardiscback", "" }, { "", "" }, { "", "" }, { "", "" }, { "", "" },
	{ "", "" }, { "bar_inside1dark", "" }, { "bar_inside2dark", "" }, { "hudnumbers", "" }, { "bar_inside1", "" },
	{ "bar_inside2", "" }, { "bar_outline", "" }, { "sitesniper", "sitesniperm" }, { "siteM16", "siteM16m" },
	{ "sitelaser", "sitelaserm" }, { "laserdot", "laserdotm" }, { "viewfinder_128", "viewfinder_128m" },
	{ "bleeder", "" }, { "gren_rem", "noMaskNeeded" }, { "TUNNELVISION", "" }, { "binox_128", "" } };
uint16 *prevChaseString;
float BigMessageInUse[CHud::NUMBIGMESSAGES], BigMessageX[CHud::NUMBIGMESSAGES], BigMessageAlpha[CHud::NUMBIGMESSAGES];
int16 PagerSoundPlayed; // 0x6ede88, name ours: set to 0 and never read
float PagerXOffset;
int16 PagerTimer;
int16 OddJob2Timer;
float OddJob2XOffset, OddJob2OffTimer;
int32 CounterOnLastFrame[NUMONSCREENCOUNTERS];
int16 CounterFlashTimer[NUMONSCREENCOUNTERS];
int32 TimerOnLastFrame;

extern int32 gFontRedTokens; // 0x487480, FontFace.cpp: 1 while the big messages are printed

CHud::CHud()
{
	m_HudAlpha = 209;
	gFreezeHour = 0;
	gFreezeMinute = 0;
	gFreezeDuration = 0;
	gFreezeState = 0;
	gLastPrintForeverString = nil;
	mFadeHudAlphaDown = 0;
	gFreezeSound = 0;
}

void
CHud::Initialise(void *)
{
	int32 slot = CTexListStore::FindTexListSlot("hud");
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(slot);
	for (int32 i = 0; i < NUM_HUD_SPRITES; i++)
		Sprites[i].SetTexture(WeaponFilenames[i].name, WeaponFilenames[i].mask);
	if (gpSniperSightTex == nil)
		gpSniperSightTex = RslTextureRead("sitesniper", nil);
	if (gpRocketSightTex == nil)
		gpRocketSightTex = RslTextureRead("siterocket", nil);
	if (gpLaserSightTex == nil)
		gpLaserSightTex = RslTextureRead("sitelaser", nil);
	if (gpLaserDotTex == nil)
		gpLaserDotTex = RslTextureRead("laserdot", "laserdotm");
	if (gpViewFinderTex == nil)
		gpViewFinderTex = RslTextureRead("viewfinder_128", "viewfinder_128m");
	CTexListStore::PopCurrentTexList();
	ReInitialise();
}

void
CHud::ReInitialise()
{
	for (int32 i = 0; i < NUMBIGMESSAGES; i++)
		BigMessageInUse[i] = 0.0f;
	GetRidOfAllHudMessages();
	m_Wants_To_Draw_Hud = true;
	m_Wants_To_Draw_3dMarkers = true;
	bScriptDontDisplayRadar = 0;
	m_cameraDontDisplayRadar = 0;
	mAlwaysAllowHelpText = false;
	m_MessageAfterFade = 0;
	for (int32 i = 0; i < NUMONSCREENCOUNTERS; i++) {
		CounterOnLastFrame[i] = false;
		CounterFlashTimer[i] = 0;
	}
	TimerOnLastFrame = false;
	m_ItemToFlash = ITEM_NONE;
	SpriteBrightness = 0;
	for (uint8 item = 0; item < NUM_HUD_ITEMS; item++)
		m_bDrawItem[item] = true;
	PagerOn = 0;
	PagerXOffset = 150.0f;
	PagerSoundPlayed = 0;
	PagerTimer = 0;
	m_PagerMessage[0] = 0;
	OddJob2On = 0;
	OddJob2Timer = 0;
	OddJob2XOffset = 0.0f;
	OddJob2OffTimer = 0.0f;
	m_LastTimeEnergyLost = PLAYERINFO.m_nTimeLastHealthLoss;
	m_EnergyLostTimer = 0;
	m_EnergyLostFadeTimer = 0;
	m_EnergyLostState = FADE_DISABLED;
	m_LastDisplayScore = PLAYERINFO.m_nVisibleMoney;
	m_DisplayScoreTimer = 0;
	m_DisplayScoreFadeTimer = 0;
	m_DisplayScoreState = FADE_DISABLED;
	m_LastWanted = 0;
	m_WantedTimer = 0;
	m_WantedFadeTimer = 0;
	m_WantedState = FADE_DISABLED;
	m_LastWeapon = 0;
	m_WeaponTimer = 0;
	m_WeaponFadeTimer = 0;
	m_WeaponState = FADE_DISABLED;
	m_ClockState = 1;
	m_bAlwaysDrawSight = false;
	m_fSightFOV = 0.0f;
	m_bAlwaysDrawCash = false;
	m_scriptZoneName = 0;
	gFreezeSound = 0;
}

void
CHud::GetRidOfAllHudMessages()
{
	ClearSmallMessages();
	for (int32 i = 0; i < NUMBIGMESSAGES; i++)
		if (BigMessageInUse[i] == 0.0f)
			for (int32 j = 0; j < BIG_MESSAGE_LENGTH; j++)
				m_BigMessage[i][j] = 0;
}

void
CHud::SetZoneName(uint16 *name)
{
	m_pZoneName = name;
}
void
CHud::SetScriptZoneName(int32 value)
{
	m_scriptZoneName = value;
}
int32
CHud::GetScriptZoneName()
{
	return m_scriptZoneName;
}

void
CHud::SetHelpMessage(uint16 *message, bool quick, bool displayForever, bool addToBrief)
{
	if (message == nil)
		mAlwaysAllowHelpText = false;
	else if (addToBrief)
		CMessages::AddToPreviousBriefArray(message, -1, -1, -1, -1, -1, -1, nil);
	for (uint16 i = 0; i < HELP_MSG_LENGTH; i++) {
		m_HelpMessage[i] = 0;
		m_LastHelpMessage[i] = 0;
		m_HelpMessageToPrint[i] = 0;
	}
	CMessages::WideStringCopy(m_HelpMessage, message, HELP_MSG_LENGTH);
	CMessages::InsertPlayerControlKeysInString(m_HelpMessage);
	if (m_HelpMessageState == TEXT_HIDDEN ||
		!CMessages::WideStringCompare(m_HelpMessage, m_HelpMessageToPrint, HELP_MSG_LENGTH)) {
		for (uint16 i = 0; i < HELP_MSG_LENGTH; i++)
			m_LastHelpMessage[i] = 0;
		if (message == nil) {
			m_HelpMessage[0] = 0;
			m_HelpMessageToPrint[0] = 0;
			m_HelpMessageState = TEXT_HIDDEN;
		}
		if (displayForever) {
			m_HelpMessageState = TEXT_SHOWN;
			CMessages::WideStringCopy(m_HelpMessageToPrint, m_HelpMessage, HELP_MSG_LENGTH);
			CMessages::WideStringCopy(m_LastHelpMessage, m_HelpMessage, HELP_MSG_LENGTH);
		} else
			m_HelpMessageState = TEXT_HIDDEN;
		m_HelpMessageQuick = quick;
		m_HelpMessageDisplayForever = displayForever;
	}
}

bool
CHud::IsHelpMessageBeingDisplayed()
{
	return m_HelpMessageState != TEXT_HIDDEN;
}

void
CHud::SetVehicleName(uint16 *name)
{
	m_pVehicleName = name;
}

float
CHud::DrawFadeState(DRAW_FADE_STATE fadingElement, int forceFadingIn)
{
	float alpha = 255.0f;
	int32 fadeTimer = 0, operation = 0, timer = 0;
	switch (fadingElement) {
	case HUD_WANTED_FADING:
		operation = m_WantedState;
		timer = m_WantedTimer;
		fadeTimer = m_WantedFadeTimer;
		break;
	case HUD_ENERGY_FADING:
		operation = m_EnergyLostState;
		timer = m_EnergyLostTimer;
		fadeTimer = m_EnergyLostFadeTimer;
		break;
	case HUD_SCORE_FADING:
		operation = m_DisplayScoreState;
		timer = m_DisplayScoreTimer;
		fadeTimer = m_DisplayScoreFadeTimer;
		break;
	case HUD_WEAPON_FADING:
		operation = m_WeaponState;
		timer = m_WeaponTimer;
		fadeTimer = m_WeaponFadeTimer;
		break;
	}
	if (forceFadingIn) {
		switch (operation) {
		case FADED_OUT: fadeTimer = 0;
		case START_FADE_OUT:
		case FADING_OUT:
			operation = FADING_IN;
			timer = 5;
			break;
		}
	}
	if (operation != FADED_OUT && operation != FADE_DISABLED) {
		switch (operation) {
		case FADING_IN:
			fadeTimer += CTimer::GetTimeStepInMilliseconds();
			if (fadeTimer > 1000.0f) {
				fadeTimer = 1000;
				operation = START_FADE_OUT;
			}
			alpha = fadeTimer * 0.001f * 255.0f;
			break;
		case FADING_OUT:
			fadeTimer -= CTimer::GetTimeStepInMilliseconds();
			if (fadeTimer < 0.0f) {
				fadeTimer = 0;
				operation = FADED_OUT;
			}
			alpha = fadeTimer * 0.001f * 255.0f;
			break;
		case START_FADE_OUT:
			fadeTimer = 1000;
			alpha = 255.0f;
			if (timer > 10000.0f) {
				operation = FADING_OUT;
				fadeTimer = 3000;
			}
			break;
		}
		timer += CTimer::GetTimeStepInMilliseconds();
	}
	switch (fadingElement) {
	case HUD_WANTED_FADING:
		m_WantedState = operation;
		m_WantedTimer = timer;
		m_WantedFadeTimer = fadeTimer;
		break;
	case HUD_ENERGY_FADING:
		m_EnergyLostState = operation;
		m_EnergyLostTimer = timer;
		m_EnergyLostFadeTimer = fadeTimer;
		break;
	case HUD_SCORE_FADING:
		m_DisplayScoreState = operation;
		m_DisplayScoreTimer = timer;
		m_DisplayScoreFadeTimer = fadeTimer;
		break;
	case HUD_WEAPON_FADING:
		m_WeaponState = operation;
		m_WeaponTimer = timer;
		m_WeaponFadeTimer = fadeTimer;
		break;
	}
	if (alpha < 0.0f)
		alpha = 0.0f;
	if (alpha > 255.0f)
		alpha = 255.0f;
	return alpha;
}

extern int32 gbHideHud; // nothing of the HUD is drawn while it is set

void
CHud::Draw()
{
	if (!gbHideHud) {
		gGSDevice.SetWrap(1, 1);
		DoHudFade();
		RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERNEAREST);
		RslRenderStateSet(rslRENDERSTATETEXTUREADDRESS, (void *)1);
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
		if (!TheCamera.m_WideScreenOn) {
			DrawSight();
			if (CSpecialFX::DrunkLevel)
				DrawTunnelVision();
			if (m_Wants_To_Draw_Hud == 1) {
				REPLAY(HudPlace(1, -1);)
				if (SHOWHUD)
					DrawCash();
				DrawWeapon();
				if (PLAYERINFO.m_nTimeLastHealthLoss != m_LastTimeEnergyLost) {
					DrawFadeState(HUD_ENERGY_FADING, 1);
					m_LastTimeEnergyLost = PLAYERINFO.m_nTimeLastHealthLoss;
				} else
					DrawFadeState(HUD_ENERGY_FADING, 0);
				if (m_EnergyLostState != FADED_OUT) {
					DrawHealth();
					if (!DrawPedBars())
						DrawArmour();
				}
				DrawWantedLevel();
				DrawMediaAttention();
				REPLAY(HudPlace(1, 1);)
				if (!m_scriptZoneName)
					DrawZoneName();
				DrawVehicleName();
				REPLAY(HudPlace(1, -1);)
				if (m_ClockState == 1 && SHOWHUD)
					DrawTime();
				m_numClocks = 0;
				m_numBigCounters = 0;
				DrawCounterTexts();
				DrawTimer();
				DrawCounters();
				REPLAY(HudPlace(-1, 1);)
				DrawRadar();
			} else {
				if (m_bAlwaysDrawSight)
					DrawSight();
				REPLAY(HudPlace(1, -1);)
				if (m_bAlwaysDrawCash)
					DrawCash();
			}
		} else {
			if (m_bAlwaysDrawSight)
				DrawSight();
			REPLAY(HudPlace(1, -1);)
			if (m_bAlwaysDrawCash)
				DrawCash();
		}
		REPLAY(HudPlace(0, 0);)
		if (m_Wants_To_Draw_3dMarkers == 1 && !TheCamera.m_WideScreenOn && m_Wants_To_Draw_Hud == 1)
		// at points of the world
		{
			REPLAY(HudLayout(false);) CRadar::Instance()->Draw3dMarkers();
			REPLAY(HudLayout(true);)
		}
		if (!CTimer::m_UserPause) {
			DrawScriptTexts();
			REPLAY(HudPlace(0, 1);)
			DrawSubtitles();
			REPLAY(HudPlace(-1, -1);)
			DrawHelpText();
			REPLAY(HudPlace(0, 0);)
			DrawMissionPassed();
			DrawBigMessage7();
			DrawWasted();
			REPLAY(HudPlace(1, 1);)
			DrawMissionTitle();
			REPLAY(HudPlace(-1, -1);)
			DrawPager();
			REPLAY(HudPlace(0, 0);)
		}
	}
	cNet2dStates::DrawAll();
	gGSDevice.SetWrap(0, 0);
}

void
CHud::ClearSmallMessages()
{
	int32 i;
	m_ZoneNameTimer = 0;
	SetZoneName(nil);
	m_pLastZoneName = nil;
	m_ZoneState = TEXT_HIDDEN;
	m_scriptZoneName = 0;
	for (i = 0; i < HELP_MSG_LENGTH; i++) {
		m_HelpMessage[i] = 0;
		m_LastHelpMessage[i] = 0;
		m_HelpMessageToPrint[i] = 0;
	}
	m_HelpMessageTimer = 0;
	m_HelpMessageDisplayTime = 1.0f;
	m_HelpMessageFadeTimer = 0;
	m_HelpMessageState = TEXT_HIDDEN;
	m_HelpMessageQuick = false;
	m_HelpMessageDisplayForever = false;
	m_pVehicleName = nil;
	m_pLastVehicleName = nil;
	m_pVehicleNameToPrint = nil;
	m_VehicleNameTimer = 0;
	m_VehicleFadeTimer = 0;
	m_VehicleState = TEXT_HIDDEN;
	for (i = 0; i < SUBTITLES_LENGTH; i++)
		m_Message[i] = 0;
}

void
CHud::ClearBigMessagesExcept(int16 keep1, int16 keep2)
{
	for (int32 i = 0; i < NUMBIGMESSAGES; i++) {
		if (i != keep1 && i != keep2)
			for (int32 j = 0; j < BIG_MESSAGE_LENGTH; j++)
				m_BigMessage[i][j] = 0;
	}
}

#define RADAR_IS_ON \
	(cPreferences::Instance()->GetRadarMode() != 2 && bScriptDontDisplayRadar != 2 && m_cameraDontDisplayRadar != 2)

void
CHud::DrawAfterFade()
{
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERNEAREST);
	RslRenderStateSet(rslRENDERSTATETEXTUREADDRESS, (void *)1);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
	if (CTimer::m_UserPause)
		return;
	REPLAY(HudPlace(1, 1);)
	if (m_scriptZoneName)
		DrawZoneName();
	REPLAY(HudPlace(0, 1);)
	if (m_Message[0] && !m_BigMessage[2][0] && m_MessageAfterFade == 1) {
		if (m_VehicleState != TEXT_HIDDEN)
			m_VehicleState = TEXT_FADING_OUT;
		if (m_ZoneState != TEXT_HIDDEN)
			m_ZoneState = TEXT_FADING_OUT;
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::Reset();
		CFont::SetJustify(TEXT_CENTRE);
		static uint8 onceItWasWidescreen = false;
		if (TheCamera.m_WideScreenOn) {
			onceItWasWidescreen = true;
			if (cPreferences::Instance()->GetSubtitles() && CCutsceneMgr::Instance()->IsRunning()) {
				CFont::SetRect(cTextRect(24.0f, 0.0f, 456.0f, 272.0f));
				CFont::PrintString(m_Message, 0, 217);
			}
		} else {
			if (onceItWasWidescreen)
				m_Message[0] = 0;
			onceItWasWidescreen = false;
			CFont::SetRect(cTextRect(0.0f, 221.0f, 10000.0f, 272.0f));
			int32 width = CFont::GetLineWidth(m_Message, nil, 0, cTextRect(0.0f, 0.0f, 478.0f, 270.0f), true);
			if (RADAR_IS_ON && width > 292.0f) {
				float left = GetRadarPosX() + 24.0f + GetRadarSizeX();
				int32 margin = (480.0f - (456.0f - left)) * 0.5f;
				CFont::SetRect(cTextRect(margin, 0.0f, 480 - margin, 272.0f));
				CFont::PrintString(m_Message, 0, 221);
			} else {
				CFont::SetRect(cTextRect(24.0f, 0.0f, 456.0f, 272.0f));
				CFont::PrintString(m_Message, 0, 221);
			}
			CRadar::Instance()->m_bSubtitleShown = 1;
		}
	}

	for (uint16 i = 0; i < MAX_NUM_INTRO_TEXT_LINES; i++) {
		if (CTheScripts::IntroTextLines[i].m_Text[0] && !CTheScripts::IntroTextLines[i].m_bTextBeforeFade) {
			CFont::SetFontStyle(CTheScripts::IntroTextLines[i].m_nFont);
			CFont::Reset();
			CFont::SetScale(CTheScripts::IntroTextLines[i].m_fScaleY);
			cColour colour(CTheScripts::IntroTextLines[i].m_sColor.r, CTheScripts::IntroTextLines[i].m_sColor.g,
				CTheScripts::IntroTextLines[i].m_sColor.b, CTheScripts::IntroTextLines[i].m_sColor.a);
			CFont::SetColour(colour);
			if (CTheScripts::IntroTextLines[i].m_bJustify)
				CFont::SetJustify(TEXT_LEFT);
			if (CTheScripts::IntroTextLines[i].m_bRightJustify)
				CFont::SetJustify(TEXT_RIGHT);
			if (CTheScripts::IntroTextLines[i].m_bCentered)
				CFont::SetJustify(TEXT_CENTRE);
			int32 x = CTheScripts::IntroTextLines[i].m_fAtX;
			int32 wrapX = CTheScripts::IntroTextLines[i].m_fWrapX;
			CFont::SetRect(cTextRect(0.0f, 0.0f, 10000.0f, 272.0f));
			CFont::SetProportional(CTheScripts::IntroTextLines[i].m_bTextProportional);
			int32 width = CFont::GetLineWidth(
				CTheScripts::IntroTextLines[i].m_Text, nil, 0, cTextRect(0.0f, 0.0f, 478.0f, 270.0f), true);
			if (x + width > 480)
				x = Max(0, 480 - width);
			CFont::SetRect(cTextRect(0.0f, 0.0f, wrapX, 272.0f));
			CFont::PrintString(CTheScripts::IntroTextLines[i].m_Text, x, CTheScripts::IntroTextLines[i].m_fAtY);
		}
	}
	for (uint16 i = 0; i < MAX_NUM_INTRO_RECTANGLES; i++) {
		if (CTheScripts::IntroRectangles[i].m_bIsUsed && !CTheScripts::IntroRectangles[i].m_bBeforeFade) {
			int32 texture = CTheScripts::IntroRectangles[i].m_nTextureId;
			if (texture < 0) {
				CRect rect(CTheScripts::IntroRectangles[i].m_sRect.left, CTheScripts::IntroRectangles[i].m_sRect.bottom,
					CTheScripts::IntroRectangles[i].m_sRect.right, CTheScripts::IntroRectangles[i].m_sRect.top);
				CSprite2d::DrawRect(rect, CTheScripts::IntroRectangles[i].m_sColor, true);
			} else {
				CSprite2d *sprite = &CTheScripts::ScriptSprites[texture];
				CRect rect(CTheScripts::IntroRectangles[i].m_sRect.left, CTheScripts::IntroRectangles[i].m_sRect.bottom,
					CTheScripts::IntroRectangles[i].m_sRect.right, CTheScripts::IntroRectangles[i].m_sRect.top);
				sprite->Draw(rect, CTheScripts::IntroRectangles[i].m_sColor);
			}
		}
	}

	REPLAY(HudPlace(0, 1);)
	if (m_BigMessage[3][0]) {
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::Reset();
		CFont::SetJustify(TEXT_CENTRE | TEXT_TOP);
		CFont::SetColour(cColour(0, 106, 164, m_HudAlpha));
		CFont::SetRect(cTextRect(0.0f, 196.0f, 10000.0f, 272.0f));
		int32 width = CFont::GetLineWidth(m_BigMessage[3], nil, 0, cTextRect(0.0f, 0.0f, 478.0f, 270.0f), true);
		if (RADAR_IS_ON && m_Wants_To_Draw_Hud == 1 && width > 292.0f) {
			float left = GetRadarPosX() + 24.0f + GetRadarSizeX();
			CFont::SetRect(cTextRect(left, 196.0f, 480.0f, 272.0f));
		} else
			CFont::SetRect(cTextRect(0.0f, 196.0f, 480.0f, 272.0f));
		CFont::PrintString(m_BigMessage[3], 0, 0);
	}
	if (!m_BigMessage[1][0] && !m_BigMessage[6][0] && m_BigMessage[4][0]) {
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::Reset();
		CFont::SetJustify(TEXT_CENTRE);
		CFont::SetColour(cColour(8, 143, 59, m_HudAlpha));
		CFont::PrintString(m_BigMessage[4], 0, 196);
	}

	// odd jobs
	if (OddJob2OffTimer > 0.0f)
		OddJob2OffTimer -= CTimer::GetTimeStepInMilliseconds();
	if (m_BigMessage[5][0] && OddJob2OffTimer <= 0.0f) {
		switch (OddJob2On) {
		case 0:
			OddJob2On = 1;
			OddJob2XOffset = 380.0f;
			break;
		case 1:
			if (OddJob2XOffset > 2.0f) {
				float step = OddJob2XOffset * (1.0f / 6.0f);
				if (step > 40.0f)
					step = 40.0f;
				OddJob2XOffset -= step;
			} else {
				OddJob2On = 2;
				OddJob2Timer = 0;
			}
			break;
		case 2:
			OddJob2Timer += CTimer::GetTimeStepInMilliseconds();
			if (OddJob2Timer > 1500)
				OddJob2On = 3;
			break;
		case 3: {
			float step = OddJob2XOffset * (1.0f / 5.0f);
			if (step < 30.0f)
				step = 30.0f;
			OddJob2XOffset -= step;
		}
			if (OddJob2XOffset < -380.0f) {
				OddJob2On = 0;
				OddJob2OffTimer = 5000.0f;
			}
			break;
		}
		if (!m_BigMessage[1][0] && !m_BigMessage[6][0]) {
			CFont::SetFontStyle(FONT_STANDARD);
			CFont::Reset();
			CFont::SetJustify(TEXT_CENTRE);
			CFont::PrintString(m_BigMessage[5], 0, 200);
		}
	}

	// mission title
	REPLAY(HudPlace(1, 1);)
	if (m_BigMessage[1][0]) {
		if (BigMessageInUse[1] == 0.0f) {
			BigMessageX[1] = -60.0f;
			BigMessageInUse[1] = 1.0f;
			m_ZoneState = TEXT_HIDDEN;
			m_ZoneFadeTimer = 0;
		} else {
			BigMessageInUse[1] += CTimer::GetTimeStepInMilliseconds();
			if (BigMessageX[1] < 620.0f) {
				BigMessageX[1] += CTimer::GetTimeStepInMilliseconds() * 0.3f;
				BigMessageAlpha[1] += CTimer::GetTimeStepInMilliseconds();
				if (BigMessageAlpha[1] > 255.0f)
					BigMessageAlpha[1] = 255.0f;
			} else {
				if (BigMessageInUse[1] >= 5000.0f) {
					BigMessageInUse[1] = 5000.0f;
					if (TheCamera.GetScreenFadeStatus() != FADE_2)
						BigMessageAlpha[1] -= CTimer::GetTimeStepInMilliseconds();
				}
				if (BigMessageAlpha[1] <= 0.0f) {
					BigMessageAlpha[1] = 0.0f;
					m_BigMessage[1][0] = 0;
					BigMessageInUse[1] = 0.0f;
				}
			}
			cColour colour(220, 172, 2, 255);
			CFont::SetFontStyle(FONT_BANK);
			CFont::Reset();
			CFont::SetJustify(TEXT_RIGHT);
			CFont::SetColour(colour);
			CFont::SetScale(1.2f);
			cTextRect rect(0.0f, 0.0f, 460.0f, 272.0f);
			CFont::PrintString(m_BigMessage[1], 0, 268.0f - CFont::GetLineHeight(), colour, rect, false);
		}
	} else
		BigMessageInUse[1] = 0.0f;
}

void
CHud::SetMessage(uint16 *message, uint8 afterFade)
{
	uint16 i;
	for (i = 0; i < SUBTITLES_LENGTH; i++) {
		if (message[i] == 0)
			break;
		m_Message[i] = message[i];
	}
	m_Message[i] = 0;
	m_MessageAfterFade = afterFade;
}

void
CHud::SetBigMessage(uint16 *message, uint16 style)
{
	if (BigMessageInUse[style] != 0.0f)
		return;
	uint16 i = 0;
	if (style == 5) {
		for (; i < BIG_MESSAGE_LENGTH; i++) {
			if (message[i] == 0)
				break;
			if (message[i] != LastBigMessage[style][i]) {
				OddJob2OffTimer = 0.0f;
				OddJob2On = 0;
			}
			m_BigMessage[style][i] = message[i];
			LastBigMessage[style][i] = message[i];
		}
	} else {
		if (message) {
			for (; i < BIG_MESSAGE_LENGTH; i++) {
				if (message[i] == 0)
					break;
				m_BigMessage[style][i] = message[i];
			}
			message[0] = 0;
		} else
			m_BigMessage[style][0] = 0;
	}
	m_BigMessage[style][i] = 0;
	LastBigMessage[style][i] = 0;
}

uint16 *
CHud::GetBigMessage(uint16 style)
{
	return m_BigMessage[style];
}

void
CHud::SetPagerMessage(uint16 *message)
{
	uint16 i;
	for (i = 0; i < 256; i++) {
		if (message[i] == 0)
			break;
		m_PagerMessage[i] = message[i];
	}
	m_PagerMessage[i] = 0;
}

void
CHud::ResetWastedText()
{
	BigMessageInUse[2] = 0.0f;
	m_BigMessage[2][0] = 0;
	BigMessageInUse[0] = 0.0f;
	m_BigMessage[0][0] = 0;
}

#define BAR_LEFT (WIDESCREEN ? 375.0f : 360.0f)
#define BAR_SCALE(x) (WIDESCREEN ? (x) * 0.85f * 0.8f : (x) * 0.85f)
#define FLASH_BAR(FLASHES, PEDVALUE, ITEM) \
	if (m_ItemToFlash == ITEM && PLAYERINFO.m_pPed->PEDVALUE > 10.0f) { \
		if (--FLASHES == -1) { \
			FLASHES = 50; \
			m_ItemToFlash = ITEM_NONE; \
		} \
	}
#define DRAW_BAR(VALUE, MAX, DARK, LIGHT, TOP) \
	float max = PLAYERINFO.MAX; \
	float value = VALUE; \
	if (value > max) \
		value = max; \
	else if (value < 0.0f) \
		value = 0.0f; \
	float width = value / max * 40.0f + 16.0f + 4.0f; \
	float u = width * (1.0f / 64.0f); \
	if (VALUE == 0) { \
		u = 0.0f; \
		width = 0.0f; \
	} else if (VALUE == max) { \
		u = 1.0f; \
		width = 64.0f; \
	} \
	width = BAR_SCALE(width); \
	CRect rect(BAR_LEFT, TOP, width + BAR_LEFT, TOP + 10.0f); \
	Sprites[LIGHT].Draw(rect, CRGBA(255, 255, 255, m_HudAlpha), 0.0f, 0.0f, u, 0.0f, 0.0f, 1.0f, u, 1.0f); \
	rect = CRect(width + BAR_LEFT, TOP, BAR_LEFT + BAR_SCALE(64.0f), TOP + 10.0f); \
	Sprites[DARK].Draw(rect, CRGBA(255, 255, 255, m_HudAlpha), u, 0.0f, 1.0f, 0.0f, u, 1.0f, 1.0f, 1.0f); \
	rect = CRect(BAR_LEFT, TOP, BAR_LEFT + BAR_SCALE(64.0f), TOP + 10.0f); \
	Sprites[HUD_BAR_OUTLINE].Draw( \
		rect, CRGBA(255, 255, 255, m_HudAlpha), 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f); \
	if (max > 100.0f) { \
		CFont::SetFontStyle(FONT_STANDARD); \
		CFont::Reset(); \
		CFont::SetColour(cColour(255, 255, 255, m_HudAlpha)); \
		uint16 plus[2]; \
		plus[0] = '+'; \
		plus[1] = '\0'; \
		if (max > 125.0f) { \
			CFont::SetScale(0.9f); \
			CFont::PrintString(plus, WIDESCREEN ? 385 : 370, (int32)TOP - 7); \
		} else { \
			CFont::SetScale(0.7f); \
			CFont::PrintString(plus, WIDESCREEN ? 389 : 374, (int32)TOP - 2); \
		} \
	}

void
CHud::DrawHealthBar(int16 health)
{
	static int32 healthFlashes = 50;
	if (!m_bDrawItem[ITEM_HEALTH])
		return;
	FLASH_BAR(healthFlashes, m_fHealth, ITEM_HEALTH)
	DRAW_BAR(health, m_nMaxHealth, HUD_BAR_INSIDE2DARK, HUD_BAR_INSIDE2, 41.0f)
}

// The breath under water and the stamina, in the place of the armour; false if neither is shown
bool
CHud::DrawPedBars()
{
	CPlayerPed *ped = PLAYERINFO.m_pPed;
	if (ped == nil)
		return false;
	if (ped->bIsInWater) {
		if (m_bar2.GetState() != cHudBar::STATE_OFF)
			m_bar2.SetState(cHudBar::STATE_FADE_OUT);
		else if (m_bar1.GetState() != cHudBar::STATE_ON && m_bar1.GetState() != cHudBar::STATE_FLASH)
			m_bar1.SetState(cHudBar::STATE_FADE_IN);
	} else {
		if (m_bar2.GetState() != cHudBar::STATE_OFF)
			m_bar2.SetState(cHudBar::STATE_FADE_OUT);
		if (m_bar1.GetState() != cHudBar::STATE_OFF)
			m_bar1.SetState(cHudBar::STATE_FADE_OUT);
	}
	CRect rect(BAR_LEFT, 39.0f, WIDESCREEN ? 439.0f : 424.0f, 29.0f);
	bool drawn = false;
	m_bar1.Update(0.02f);
	if (m_bar1.GetState() != cHudBar::STATE_OFF && m_bDrawItem[ITEM_BAR1]) {
		float progress = ped->m_fBreath;
		m_bar1.Draw(rect, &Sprites[HUD_BAR_INSIDE1], &Sprites[HUD_BAR_INSIDE1DARK], &Sprites[HUD_BAR_OUTLINE],
			cBarColour(0x1F1F7F00), progress);
		drawn = true;
	}
	m_bar2.Update(0.02f);
	if (m_bar2.GetState() != cHudBar::STATE_OFF && m_bDrawItem[ITEM_BAR2]) {
		float progress = ped->m_fCurrentStamina / ped->m_fMaxStamina;
		m_bar2.Draw(rect, &Sprites[HUD_BAR_INSIDE1], &Sprites[HUD_BAR_INSIDE1DARK], &Sprites[HUD_BAR_OUTLINE],
			cBarColour(0x1F7F1F00), progress);
		drawn = true;
	}
	return drawn;
}

void
CHud::DrawArmour()
{
	static int32 armourFlashes = 50;
	if (!m_bDrawItem[ITEM_ARMOUR])
		return;
	if (m_ItemToFlash != ITEM_ARMOUR || CTimer::GetFrameCounter() & 8) {
		if (PLAYERINFO.m_pPed->m_fArmour > 1.0f) {
			if (SHOWHUD) {
				if (PLAYERINFO.m_nTimeLastArmourLoss == 0 ||
					CTimer::GetTimeInMilliseconds() > PLAYERINFO.m_nTimeLastArmourLoss + 2000 ||
					CTimer::GetFrameCounter() & 4) {
					FLASH_BAR(armourFlashes, m_fArmour, ITEM_ARMOUR)
					int16 armour = PLAYERINFO.m_pPed->m_fArmour;
					DRAW_BAR(armour, m_nMaxArmour, HUD_BAR_INSIDE1DARK, HUD_BAR_INSIDE1, 29.0f)
				}
			}
		}
	}
}

void
CHud::DrawCash()
{
	if (!m_bDrawItem[ITEM_MONEY])
		return;
	if (m_LastDisplayScore != PLAYERINFO.m_nVisibleMoney) {
		DrawFadeState(HUD_SCORE_FADING, 1);
		m_LastDisplayScore = PLAYERINFO.m_nVisibleMoney;
	} else
		DrawFadeState(HUD_SCORE_FADING, 0);
	if (m_DisplayScoreState != FADED_OUT) {
		char str[200];
		if (cLanguage::Instance()->language == cLanguage::SPANISH)
			sprintf(str, "%08d$", PLAYERINFO.m_nVisibleMoney);
		else
			sprintf(str, "$%08d", PLAYERINFO.m_nVisibleMoney);
		if ((TheCamera.m_WideScreenOn || !GetWantsToDrawHud()) && m_bAlwaysDrawCash)
			DrawTimeAndCashNumbers(str, WIDESCREEN ? 386.0f : 373.0f, 16.0f, true);
		else
			DrawTimeAndCashNumbers(str, WIDESCREEN ? 386.0f : 373.0f, 53.0f, true);
	}
}

void
CHud::DrawTime()
{
	if (!m_bDrawItem[ITEM_TIME])
		return;
	char str[200];
	if (gFreezeDuration != 0) {
		if (!gFreezeState) {
			int32 hours = gFreezeDuration / 60;
			int32 minutes = fmodf(gFreezeDuration, 60.0f);
			int32 minute = gFreezeMinute - minutes;
			if (minute < 0) {
				hours++;
				minute += 60;
			}
			int32 hour = gFreezeHour - hours;
			if (hour < 0)
				hour += 24;
			if (CClock::ms_nGameClockHours == hour && CClock::ms_nGameClockMinutes == minute)
				gFreezeState = 1;
		}
		if (gFreezeState && CClock::ms_nGameClockHours == gFreezeHour &&
			CClock::ms_nGameClockMinutes == gFreezeMinute) {
			gFreezeState = 0;
			gFreezeDuration = 0;
		}
	}
	if (gFreezeState == 1 && (uint8)CClock::ms_nGameClockSeconds > 30) {
		gFreezeSound = 1;
		return;
	}
	if (gFreezeSound == 1)
		DMAudio.PlayFrontEndSound(SOUND_CLOCK_TICK, 0);
	gFreezeSound = 0;
	sprintf(str, "%02d:%02d", CClock::ms_nGameClockHours, CClock::ms_nGameClockMinutes);
	DrawTimeAndCashNumbers(str, WIDESCREEN ? 386.0f : 373.0f, 17.0f, false);
}

void
CHud::unk_31ef00()
{
}

void
CHud::DrawTimeAndCashNumbers(char *str, float x, float y, uint8 blue)
{
	CRGBA colour(255, 255, 255, m_HudAlpha);
	int32 i = 0;
	float width = WIDESCREEN ? (WIDESCREEN ? 9.0f : 8.25f) : (WIDESCREEN ? 12.0f : 11.0f);
	char *p;
	while (*(p = &str[i]) != '\0') {
		uint8 c = *p;
		if ((uint8)(c - '0') < 10) {
			if (!blue)
				c = c - '0';
			else
				c -= '0' - 11;
		} else if (c == 22) {
			if (!blue)
				colour = CRGBA(241, 170, 57, m_HudAlpha);
			else
				colour = CRGBA(62, 141, 188, m_HudAlpha);
		} else if (!blue)
			c = 10;
		else
			c = 21;
		uint32 row = c >> 3;
		uint32 column = c - (row << 3);
		float w = width;
		if (c == 22)
			w = width + 3.0f;
		float height = 10.0f;
		CRect rect(x, y, x + w, y + height);
		float u = column * 0.125f;
		float v = row * 0.265625f;
		Sprites[HUD_NUMBERS].Draw(rect, colour, u, v, u + 0.125f, v, u, v + 0.265625f, u + 0.125f, v + 0.265625f);
		i++;
		x += width - 2.0f;
		if (c == 10)
			x -= 4.0f;
		x = ceilf(x * (640.0f / 480.0f)) * 0.75f;
	}
}

float
CHud::GetRadarSizeX()
{
	return !WIDESCREEN ? 64.0f : 48.0f;
}

float
CHud::GetRadarSizeY()
{
	return 48.0f;
}
float
CHud::GetRadarPosX()
{
	return 28.0f;
}
float
CHud::GetRadarPosY()
{
	return 204.0f;
}

void
CHud::DoHudFade()
{
	if (mFadeHudAlphaDown == 0) {
		if (m_HudAlpha < 209) {
			m_HudAlpha += 8;
			if (m_HudAlpha > 209)
				m_HudAlpha = 209;
		}
	} else {
		mFadeHudAlphaDown--;
		if (m_HudAlpha > 100) {
			m_HudAlpha -= 8;
			if (m_HudAlpha < 100)
				m_HudAlpha = 100;
		}
	}
}

void
CHud::UseTimerCounterFontSettings()
{
	CFont::SetFontStyle(FONT_STANDARD);
	CFont::Reset();
	CFont::SetJustify(TEXT_RIGHT | TEXT_MIDDLE);
	CFont::SetScale(0.6f);
}

int32
CHud::GetWantsToDrawHud()
{
	return m_Wants_To_Draw_Hud;
}
void
CHud::SetWantsToDrawHud(int32 on)
{
	m_Wants_To_Draw_Hud = on;
}
uint16 *
CHud::GetZoneName()
{
	return m_pZoneName;
}
void
CHud::SetLastZoneName(uint16 *name)
{
	m_pLastZoneName = name;
}
uint16
CHud::GetFreezeDuration()
{
	return gFreezeDuration;
}
void
CHud::SetFreezeDuration(uint16 duration)
{
	gFreezeDuration = duration;
}
void
CHud::SetFreezeState(uint8 state)
{
	gFreezeState = state;
}
uint8
CHud::GetHudAlpha()
{
	return m_HudAlpha;
}
int16
CHud::GetItemToFlash()
{
	return m_ItemToFlash;
}

void
CHud::SetItemToFlash(int16 item)
{
	m_ItemToFlash = item;
	if (item == ITEM_BAR1) {
		cHudBar *bar = &m_bar1;
		bar->SetState(cHudBar::STATE_FLASH);
		bar->m_count = 40;
	} else if (item == ITEM_BAR2) {
		cHudBar *bar = &m_bar2;
		bar->SetState(cHudBar::STATE_FLASH);
		bar->m_count = 40;
	}
}

void
CHud::SetDrawItem(uint8 item, int32 on)
{
	m_bDrawItem[item] = on;
} // place in the file not known

uint16 *
CHud::GetLastPrintForeverString()
{
	return gLastPrintForeverString;
}
void
CHud::SetLastPrintForeverString(uint16 *str)
{
	gLastPrintForeverString = str;
}
void
CHud::SetAlwaysAllowHelpText(int32 on)
{
	mAlwaysAllowHelpText = on;
}
void
CHud::SetFreezeHour(uint8 hour)
{
	gFreezeHour = hour;
}
void
CHud::SetFreezeMinute(uint8 minute)
{
	gFreezeMinute = minute;
}
int32
CHud::GetVehicleState()
{
	return m_VehicleState;
}

void
CHud::DrawWeapon()
{
	if (!m_bDrawItem[ITEM_WEAPON])
		return;
	CPlayerPed *playerPed = PLAYERINFO.m_pPed;
	float alpha;
	if (m_LastWeapon != playerPed->GetWeapon()->m_eWeaponType) {
		alpha = DrawFadeState(HUD_WEAPON_FADING, 1);
		m_LastWeapon = playerPed->GetWeapon()->m_eWeaponType;
	} else
		alpha = DrawFadeState(HUD_WEAPON_FADING, 0);
	if (alpha > m_HudAlpha)
		alpha = m_HudAlpha;
	if (m_WeaponState != FADED_OUT) {
		CWeapon *weapon = playerPed->GetWeapon();
		int32 totalAmmo = weapon->m_nAmmoTotal;
		int32 clipSize = CWeaponInfo::GetWeaponInfo(weapon->m_eWeaponType)->m_nAmountofAmmunition;
		int32 weaponType = playerPed->GetWeapon()->m_eWeaponType;
		CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo((eWeaponType)weaponType);
		float right = WIDESCREEN ? 465.0f : 470.0f;
		float width = (WIDESCREEN ? (WIDESCREEN ? 45.5f : 59.0f) : (WIDESCREEN ? 40.5f : 54.0f));
		CRect rect(right - width, 16.0f, right, 60.0f);
		uint16 sPrint[200];
		//! @bug one byte too short for the 0 that sprintf writes behind the dash
		char sDash[1 PC_ONLY(+1)];
		if (!SHOWHUD)
			return;
		int32 modelId = weaponInfo->m_nModelId;
		if (modelId > 0 && weaponType != WEAPONTYPE_DETONATOR_GRENADE) {
			RslTexList *texList = GetTexList(CModelInfo::GetModelInfo(modelId)->m_texlistSlot)->texList;
			if (texList) {
				RslTexture *icon =
					RslTexListFindHashNamedTexture(texList, CModelInfo::GetModelInfo(modelId)->m_nameKey);
				if (icon) {
					RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)FALSE);
					float scaleX = 640.0f / 480.0f;
					float scaleY = 448.0f / 272.0f;
					RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(icon));
					rect.bottom *= scaleY;
					rect.top *= scaleY;
					rect.right *= scaleX;
					rect.left *= scaleX;
					float halfWidth = (rect.right - rect.left) * 0.5f;
					float halfHeight = (rect.bottom - rect.top) * 0.5f;
					REPLAY(ReplayFixed();)
					CSprite::RenderOneXLUSprite(rect.left + halfWidth, rect.top + halfHeight, 1.0f, halfWidth,
						halfHeight, 255, 255, 255, 255, 1.0f, m_HudAlpha);
					RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
				}
			}
		} else if (SHOWHUD) {
			int32 sprite = HUD_GREN_REM;
			if (weaponType == WEAPONTYPE_UNARMED)
				sprite = HUD_FIST;
			Sprites[sprite].Draw(rect, CRGBA(255, 255, 255, alpha), 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
		}
		if (m_bDrawItem[ITEM_AMMO]) {
			CFont::SetFontStyle(3);
			CFont::Reset();
			CFont::SetScale(0.24f);
			CFont::SetJustify(TEXT_CENTRE | TEXT_MIDDLE);
			if (Min(10000, totalAmmo - playerPed->GetWeapon()->m_nAmmoInClip) == 10000)
				return;
			if (CDarkel::FrenzyOnGoing())
				return;
			if (playerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED ||
				playerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_DETONATOR ||
				playerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_CAMERA)
				return;
			if ((int32)CWeaponInfo::GetWeaponInfo(playerPed->GetWeapon()->m_eWeaponType)->m_nWeaponSlot < 2)
				return;
			CFont::SetColour(cColour(255, 255, 255, alpha));
			if (SHOWHUD) {
				if (clipSize >= 2 && clipSize < 1000) {
					char sAmmo[16];
					char sClip[16];
					float offset = 0.0f;
					if (playerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_MINIGUN ||
						playerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_M60) {
						sprintf(sDash, ".");
						offset = -4.0f;
					} else
						sprintf(sDash, "-");
					if (playerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_FLAMETHROWER) {
						sprintf(sAmmo, "%d", Min(9999, (totalAmmo - playerPed->GetWeapon()->m_nAmmoInClip) / 10));
						sprintf(sClip, "%d", Min(9999, playerPed->GetWeapon()->m_nAmmoInClip / 10));
					} else {
						sprintf(sAmmo, "%d", Min(9999, totalAmmo - playerPed->GetWeapon()->m_nAmmoInClip));
						sprintf(sClip, "%d", playerPed->GetWeapon()->m_nAmmoInClip);
					}
					CFont::SetBorder(0);
					CFont::SetRect(cTextRect(414.0f, 39.0f, 438.0f, 53.0f));
					CFont::SetJustify(TEXT_RIGHT | TEXT_MIDDLE);
					AsciiToUnicode(sAmmo, sPrint);
					CFont::PrintString(sPrint, 0, 0);
					CFont::SetRect(cTextRect(438.0f + offset * 0.5f, 39.0f, 444.0f + offset * 0.5f, 53.0f));
					CFont::SetJustify(TEXT_CENTRE | TEXT_MIDDLE);
					AsciiToUnicode(sDash, sPrint);
					CFont::PrintString(sPrint, 0, 0);
					CFont::SetRect(cTextRect(444.0f + offset, 39.0f, 462.0f + offset, 53.0f));
					CFont::SetJustify(TEXT_LEFT | TEXT_MIDDLE);
					AsciiToUnicode(sClip, sPrint);
					CFont::PrintString(sPrint, 0, 0);
				} else {
					char sTemp[200];
					sprintf(sTemp, "%d", totalAmmo);
					AsciiToUnicode(sTemp, sPrint);
					CFont::SetRect(cTextRect(411.0f, 39.0f, 462.0f, 53.0f));
					CFont::PrintString(sPrint, 0, 0);
				}
			}
		}
	}
}

void
CHud::DrawHealth()
{
	if (m_ItemToFlash != ITEM_HEALTH || CTimer::GetFrameCounter() & 8) {
		if ((int16)PLAYERINFO.m_pPed->m_fHealth >= 10 || CTimer::GetFrameCounter() & 8) {
			if (SHOWHUD) {
				DrawHealthBar(PLAYERINFO.m_pPed->m_fHealth);
				unk_31ef00();
			}
		}
	}
}

void
CHud::DrawWantedLevel()
{
	int32 wantedLevel = PLAYERINFO.m_pPed->m_Wanted.m_nWantedLevel;
	int32 minWantedLevel = PLAYERINFO.m_pPed->m_Wanted.m_nMinWantedLevel;
	if (m_LastWanted != wantedLevel) {
		DrawFadeState(HUD_WANTED_FADING, 1);
		m_LastWanted = wantedLevel;
	} else
		DrawFadeState(HUD_WANTED_FADING, 0);
	if (m_WantedState != FADED_OUT) {
		char sIcon[20];
		sIcon[0] = 22;
		sIcon[1] = '\0';
		float x = 441.0f;
		for (int32 i = 0; i < 6; i++) {
			if (SHOWHUD && m_bDrawItem[ITEM_WANTED]) {
				if (wantedLevel > i &&
					(CTimer::GetTimeInMilliseconds() > PLAYERINFO.m_pPed->m_Wanted.m_nLastWantedLevelChange + 2000 ||
						CTimer::GetFrameCounter() & 4))
					DrawTimeAndCashNumbers(sIcon, x, 63.0f, false);
				else if (minWantedLevel > i && CTimer::GetFrameCounter() & 4)
					DrawTimeAndCashNumbers(sIcon, x, 63.0f, true);
			}
			x -= WIDESCREEN ? 11.0f : 13.5f;
		}
	}
}

int32 unk_488644 = 0; // not used
int32 unk_488648 = 2; // not used
int32 unk_48864C = 0; // not used
int32 unk_488650 = 0; // not used

void
CHud::DrawMediaAttention()
{
	static int32 nMediaLevelCounter = 0;
	if (CStats::ShowChaseStatOnScreen != 0) {
		if (CStats::HighestChaseValue * 0.7f < PLAYERINFO.m_fMediaAttention && PLAYERINFO.m_fMediaAttention > 40.0f &&
			!CTheScripts::IsPlayerOnAMission()) {
			if ((int32)PLAYERINFO.m_fMediaAttention != (int32)CStats::HighestChaseValue)
				sprintf(gString, "%s %d -%d-", UnicodeToAnsi(TheText.Get("CHSE")), (int32)PLAYERINFO.m_fMediaAttention,
					(int32)CStats::HighestChaseValue);
			else
				sprintf(gString, "%s %d", UnicodeToAnsi(TheText.Get("CHSE")), (int32)PLAYERINFO.m_fMediaAttention);
			AsciiToUnicode(gString, gUString);
			CFont::SetFontStyle(FONT_HEADING);
			CFont::Reset();
			CFont::SetJustify(TEXT_RIGHT);
			if (CTimer::GetTimeInMilliseconds() & 0x200)
				CFont::SetColour(cColour(204, 0, 185, 180));
			else
				CFont::SetColour(cColour(178, 0, 162, 180));
			CFont::PrintString(gUString, 461, 105);
			uint16 *chaseString = TheText.Get(CStats::FindChaseString(PLAYERINFO.m_fMediaAttention));
			if (chaseString != prevChaseString) {
				prevChaseString = chaseString;
				nMediaLevelCounter = 100;
			}
			if (nMediaLevelCounter != 0) {
				nMediaLevelCounter--;
				UnicodeMakeUpperCase(gUString, chaseString);
				CFont::PrintString(gUString, 461, 128);
			}
		} else
			nMediaLevelCounter = 0;
	}
}

void
CHud::DrawZoneName()
{
	if (!m_bDrawItem[ITEM_ZONE_NAME] || !GetZoneName())
		return;
	if (GetZoneName() != m_pLastZoneName) {
		switch (m_ZoneState) {
		case TEXT_HIDDEN:
			m_ZoneNameTimer = 0;
			m_ZoneFadeTimer = 0;
			m_ZoneState = TEXT_FADING_IN;
			m_ZoneToPrint = GetZoneName();
			if (m_VehicleState == TEXT_SHOWN || m_VehicleState == TEXT_FADING_IN)
				m_VehicleState = TEXT_FADING_OUT;
			break;
		case TEXT_SHOWN:
			if (!m_scriptZoneName)
				m_ZoneState = TEXT_CHANGING;
			m_ZoneNameTimer = 5;
			m_ZoneToPrint = GetZoneName();
			break;
		case TEXT_FADING_IN:
			m_ZoneState = TEXT_CHANGING;
			m_ZoneNameTimer = 5;
			m_ZoneToPrint = GetZoneName();
			break;
		case TEXT_FADING_OUT:
			m_ZoneState = TEXT_CHANGING;
			m_ZoneNameTimer = 5;
			m_ZoneToPrint = GetZoneName();
			break;
		case TEXT_CHANGING:
			m_ZoneState = TEXT_CHANGING;
			m_ZoneNameTimer = 5;
			m_ZoneToPrint = GetZoneName();
			break;
		}
		m_pLastZoneName = GetZoneName();
	}
	float zoneAlpha = 255.0f;
	if (m_ZoneState != TEXT_HIDDEN) {
		switch (m_ZoneState) {
		case TEXT_FADING_IN:
			m_ZoneFadeTimer += CTimer::GetTimeStepInMilliseconds();
			if (m_ZoneFadeTimer > 1000.0f) {
				m_ZoneFadeTimer = 1000;
				m_ZoneState = TEXT_SHOWN;
			}
			zoneAlpha = m_ZoneFadeTimer * 0.001f * 255.0f;
			break;
		case TEXT_FADING_OUT:
			m_ZoneFadeTimer -= CTimer::GetTimeStepInMilliseconds();
			if (m_ZoneFadeTimer < 0.0f) {
				m_ZoneFadeTimer = 0;
				m_ZoneState = TEXT_HIDDEN;
			}
			zoneAlpha = m_ZoneFadeTimer * 0.001f * 255.0f;
			break;
		case TEXT_CHANGING:
			m_ZoneFadeTimer -= CTimer::GetTimeStepInMilliseconds();
			if (m_ZoneFadeTimer < 0.0f) {
				m_ZoneFadeTimer = 0;
				m_ZoneToPrint = m_pLastZoneName;
				m_ZoneState = TEXT_FADING_IN;
			}
			zoneAlpha = m_ZoneFadeTimer * 0.001f * 255.0f;
			break;
		case TEXT_SHOWN:
			m_ZoneFadeTimer = 1000;
			if (m_ZoneNameTimer > 10000.0f) {
				m_ZoneFadeTimer = 1000;
				m_ZoneState = TEXT_FADING_OUT;
			}
			break;
		}
		if (!m_Message[0] && BigMessageInUse[1] == 0.0f && BigMessageInUse[6] == 0.0f && BigMessageInUse[2] == 0.0f) {
			m_ZoneNameTimer += CTimer::GetTimeStepInMilliseconds();
			CFont::SetFontStyle(FONT_BANK);
			CFont::Reset();
			CFont::SetJustify(TEXT_RIGHT | TEXT_MIDDLE);
			CFont::SetScale(1.0f);
			if (!CTheScripts::bPlayerIsInTheStadium && m_ZoneToPrint) {
				cColour colour(255, 255, 255, zoneAlpha);
				cTextRect rect(0.0f, 234.0f, 456.0f, 234.0f + CFont::GetLineHeight());
				CFont::PrintString(m_ZoneToPrint, 0, 0, colour, rect, true);
			}
		} else
			m_ZoneState = TEXT_FADING_OUT;
	} else
		m_ZoneToPrint = nil;
}

void
CHud::DrawVehicleName()
{
	if (!m_bDrawItem[ITEM_VEHICLE_NAME])
		return;
	if (!m_pVehicleName) {
		m_VehicleState = TEXT_HIDDEN;
		m_VehicleNameTimer = 0;
		m_VehicleFadeTimer = 0;
		m_pLastVehicleName = nil;
	} else {
		if (m_pVehicleName != m_pLastVehicleName) {
			switch (m_VehicleState) {
			case TEXT_HIDDEN:
				m_VehicleState = TEXT_FADING_IN;
				m_VehicleNameTimer = 0;
				m_VehicleFadeTimer = 0;
				m_pVehicleNameToPrint = m_pVehicleName;
				switch (m_ZoneState) {
				case TEXT_SHOWN: m_ZoneState = TEXT_FADING_OUT; break;
				case TEXT_FADING_IN: m_ZoneState = TEXT_FADING_OUT; break;
				}
				break;
			case TEXT_SHOWN:
			case TEXT_FADING_IN:
			case TEXT_FADING_OUT:
			case TEXT_CHANGING:
				m_VehicleState = TEXT_CHANGING;
				m_VehicleNameTimer = 0;
				break;
			}
			m_pLastVehicleName = m_pVehicleName;
		}
		if (m_VehicleState != TEXT_HIDDEN) {
			switch (m_VehicleState) {
			case TEXT_FADING_IN:
				m_VehicleFadeTimer += CTimer::GetTimeStepInMilliseconds();
				if (m_VehicleFadeTimer > 1000.0f) {
					m_VehicleFadeTimer = 1000;
					m_VehicleState = TEXT_SHOWN;
				}
				break;
			case TEXT_FADING_OUT:
				m_VehicleFadeTimer -= CTimer::GetTimeStepInMilliseconds();
				if (m_VehicleFadeTimer < 0) {
					m_VehicleFadeTimer = 0;
					m_VehicleState = TEXT_HIDDEN;
				}
				break;
			case TEXT_CHANGING:
				m_VehicleFadeTimer -= CTimer::GetTimeStepInMilliseconds();
				if (m_VehicleFadeTimer < 0) {
					m_VehicleFadeTimer = 0;
					m_pVehicleNameToPrint = m_pLastVehicleName;
					m_VehicleNameTimer = 0;
					m_VehicleState = TEXT_FADING_IN;
				}
				break;
			case TEXT_SHOWN:
				if (m_VehicleNameTimer > 10000.0f) {
					m_VehicleState = TEXT_FADING_OUT;
					m_VehicleFadeTimer = 1000;
				}
				break;
			}
			if (!m_Message[0]) {
				float top = 210.0f;
				m_VehicleNameTimer += CTimer::GetTimeStepInMilliseconds();
				CFont::SetFontStyle(FONT_BANK);
				CFont::Reset();
				CFont::SetJustify(TEXT_RIGHT | TEXT_MIDDLE);
				CFont::SetScale(1.0f);
				cColour colour(255, 255, 255, 255);
				cTextRect rect(0.0f, top, 456.0f, top + CFont::GetLineHeight());
				CFont::PrintString(m_pVehicleNameToPrint, 0, 0, colour, rect, true);
			}
		}
	}
}

#define LINE_Y (m_numBigCounters * 31 + m_numClocks * 20 + 100)

void
CHud::DrawCounterTexts()
{
	for (int32 i = 0; i < NUMONSCREENCOUNTERS; i++) {
		COnscreenCounterEntry &counter = CUserDisplay::OnscnTimer.m_sCounters[i];
		if (counter.m_bCounterProcessed == true) {
			if (!CounterOnLastFrame[i])
				CounterFlashTimer[i] = 1;
			CounterOnLastFrame[i] = true;
			if (CounterFlashTimer[i] != 0) {
				if (++CounterFlashTimer[i] > 50)
					CounterFlashTimer[i] = 0;
			}
			if (CTimer::m_FrameCounter & 4 || CounterFlashTimer[i] == 0) {
				if (counter.m_aCounterText2[0]) {
					uint16 *text = TheText.Get(counter.m_aCounterText2);
					UseTimerCounterFontSettings();
					CFont::SetColour(cColour(255, 255, 255, m_HudAlpha));
					float y = LINE_Y;
					CFont::SetRect(cTextRect(WIDESCREEN ? 415.0f : 405.0f, y, 454.0f, y + CFont::GetLineHeight()));
					CFont::PrintString(text, 0, 0);
				}
			}
			if (counter.m_aCounterText2[0])
				m_numBigCounters++;
		}
	}
}

void
CHud::DrawTimer()
{
	int32 i;
	if (!CUserDisplay::OnscnTimer.m_sClocks[0].m_bClockProcessed ||
		CUserDisplay::OnscnTimer.m_sClocks[0].m_nFlashFrames)
		TimerOnLastFrame = false;
	for (i = 0; i < NUMONSCREENCOUNTERS; i++)
		if (!CUserDisplay::OnscnTimer.m_sCounters[i].m_bCounterProcessed)
			CounterOnLastFrame[i] = false;
	COnscreenTimer &timer = CUserDisplay::OnscnTimer;
	if (timer.m_bProcessed == 1) {
		if (timer.m_sClocks[0].m_bClockProcessed == true) {
			if (!timer.m_sClocks[0].m_nFlashFrames) {
				uint16 sPrint[200];
				UseTimerCounterFontSettings();
				AsciiToUnicode(timer.m_sClocks[0].m_aClockBuffer, sPrint);
				CFont::SetProportional(false);
				CFont::SetColour(cColour(timer.m_sClocks[0].m_colour.r, timer.m_sClocks[0].m_colour.g,
					timer.m_sClocks[0].m_colour.b, m_HudAlpha));
				float y = LINE_Y;
				CFont::SetRect(cTextRect(0.0f, y, 456.0f, y + CFont::GetLineHeight()));
				float width = CFont::GetLineWidth(sPrint, nil, 0, cTextRect(0.0f, 0.0f, 478.0f, 270.0f), true) + 4;
				CFont::PrintString(sPrint, 0, 0);
				if (timer.m_sClocks[0].m_aClockText[0]) {
					uint16 *text = TheText.Get(timer.m_sClocks[0].m_aClockText);
					CFont::SetProportional(true);
					CFont::SetColour(cColour(timer.m_sClocks[0].m_colour.r, timer.m_sClocks[0].m_colour.g,
						timer.m_sClocks[0].m_colour.b, m_HudAlpha));
					float textY = LINE_Y;
					int32 left = WIDESCREEN ? 415 : 405;
					float right = (int32)Min((float)left, 456.0f - width);
					CFont::SetRect(cTextRect(0.0f, textY, right, textY + CFont::GetLineHeight()));
					CFont::PrintString(text, 0, 0);
				}
			}
			if (timer.m_sClocks[0].m_bClockProcessed == true)
				m_numClocks++;
		}
	}
}

void
CHud::DrawCounters()
{
	if (CUserDisplay::OnscnTimer.m_bProcessed != 1)
		return;
	for (int32 i = 0; i < NUMONSCREENCOUNTERS; i++) {
		COnscreenCounterEntry &counter = CUserDisplay::OnscnTimer.m_sCounters[i];
		if (counter.m_bCounterProcessed == true) {
			if (CTimer::GetFrameCounter() & 4 || CounterFlashTimer[i] == 0 || counter.m_aCounterText2[0]) {
				float width = 0.0f;
				if (counter.m_nType == COUNTER_DISPLAY_NUMBER) {
					uint16 sPrint[200];
					UseTimerCounterFontSettings();
					AsciiToUnicode(counter.m_aCounterBuffer, sPrint);
					CFont::SetProportional(false);
					CFont::SetColour(cColour(counter.m_colour.r, counter.m_colour.g, counter.m_colour.b, m_HudAlpha));
					float y = LINE_Y;
					CFont::SetRect(cTextRect(0.0f, y, 456.0f, y + CFont::GetLineHeight()));
					width = CFont::GetLineWidth(sPrint, nil, 0, cTextRect(0.0f, 0.0f, 478.0f, 270.0f), true) + 4;
					CFont::PrintString(sPrint, 0, 0);
				} else {
					float border = 1.0f;
					int16 value = atoi(counter.m_aCounterBuffer);
					float top = LINE_Y + border;
					float bottom = top + 11.0f;
					width = WIDESCREEN ? 35.0f : 47.0f;
					CSprite2d::DrawRect(CRect(WIDESCREEN ? 425.0f : 413.0f, top - border, 456.0f, bottom + border),
						CRGBA(0, 0, 0, m_HudAlpha), true);
					CSprite2d::DrawRect(CRect(WIDESCREEN ? 426.0f : 414.0f, top, 455.0f, bottom),
						CRGBA(counter.m_colour2.r, counter.m_colour2.g, counter.m_colour2.b, m_HudAlpha), true);
					CSprite2d::DrawRect(
						CRect(WIDESCREEN ? 426.0f : 414.0f, top,
							(WIDESCREEN ? 426.0f : 414.0f) + value * 0.01f * (WIDESCREEN ? 29.0f : 41.0f), bottom),
						CRGBA(counter.m_colour.r, counter.m_colour.g, counter.m_colour.b, m_HudAlpha), true);
				}
				if (counter.m_aCounterText[0]) {
					uint16 *text = TheText.Get(counter.m_aCounterText);
					UseTimerCounterFontSettings();
					CFont::SetColour(cColour(counter.m_colour.r, counter.m_colour.g, counter.m_colour.b, m_HudAlpha));
					float y = LINE_Y;
					int32 left = WIDESCREEN ? 415 : 405;
					float right = (int32)Min((float)left, 456.0f - width);
					CFont::SetRect(cTextRect(0.0f, y, right, y + CFont::GetLineHeight()));
					CFont::PrintString(text, 0, 0);
				}
			}
			m_numClocks++;
		}
	}
}

void
CHud::DrawRadar()
{
	if (!m_bDrawItem[ITEM_RADAR])
		return;
	if (RADAR_IS_ON) {
		const int16 flashItem = m_ItemToFlash;
		//! FAKE: the last test has no effect, ITEM_NONE is not ITEM_RADAR
		if (flashItem != ITEM_RADAR || (CTimer::GetFrameCounter() & 8) || flashItem == ITEM_NONE) {
			RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
			CRadar::Instance()->DrawMap();
			CRadar::Instance();
			Sprites[HUD_RADARDISC].Draw(
				CRect(GetRadarPosX() - 4.0f, GetRadarPosY() - 4.0f, GetRadarPosX() + GetRadarSizeX() + 4.0f,
					GetRadarPosY() + GetRadarSizeY() + 4.0f),
				CRGBA(255, 255, 255, 255), CRGBA(255, 255, 255, 255), CRGBA(255, 255, 255, 255),
				CRGBA(255, 255, 255, 255));
			CRadar::Instance()->DrawBlips();
		}
		CRadar::Instance()->m_bSubtitleShown = 0;
	}
}

void
CHud::DrawScriptTexts()
{
	int32 i;
	for (int32 i = 0; i < MAX_NUM_INTRO_TEXT_LINES; i++) {
		if (CTheScripts::IntroTextLines[i].m_Text[0] && CTheScripts::IntroTextLines[i].m_bTextBeforeFade) {
			CFont::SetFontStyle(CTheScripts::IntroTextLines[i].m_nFont);
			CFont::Reset();
			CFont::SetScale(CTheScripts::IntroTextLines[i].m_fScaleY);
			CFont::SetColour(
				cColour(CTheScripts::IntroTextLines[i].m_sColor.r, CTheScripts::IntroTextLines[i].m_sColor.g,
					CTheScripts::IntroTextLines[i].m_sColor.b, CTheScripts::IntroTextLines[i].m_sColor.a));
			int32 wrapX = CTheScripts::IntroTextLines[i].m_fWrapX;
			int32 x = CTheScripts::IntroTextLines[i].m_fAtX;
			if (CTheScripts::IntroTextLines[i].m_bJustify)
				CFont::SetJustify(TEXT_LEFT);
			if (CTheScripts::IntroTextLines[i].m_bRightJustify)
				CFont::SetJustify(TEXT_RIGHT);
			if (CTheScripts::IntroTextLines[i].m_bCentered)
				CFont::SetJustify(TEXT_CENTRE);
			CFont::SetRect(cTextRect(x, 0.0f, x + wrapX, 272.0f));
			CFont::SetProportional(CTheScripts::IntroTextLines[i].m_bTextProportional);
			CFont::PrintString(CTheScripts::IntroTextLines[i].m_Text, CTheScripts::IntroTextLines[i].m_fAtX,
				CTheScripts::IntroTextLines[i].m_fAtY);
		}
	}
	for (int32 i = 0; i < MAX_NUM_INTRO_RECTANGLES; i++) {
		if (CTheScripts::IntroRectangles[i].m_bIsUsed && CTheScripts::IntroRectangles[i].m_bBeforeFade) {
			int32 texture = CTheScripts::IntroRectangles[i].m_nTextureId;
			if (texture < 0) {
				CRect rect(CTheScripts::IntroRectangles[i].m_sRect.left, CTheScripts::IntroRectangles[i].m_sRect.bottom,
					CTheScripts::IntroRectangles[i].m_sRect.right, CTheScripts::IntroRectangles[i].m_sRect.top);
				CSprite2d::DrawRect(rect, CTheScripts::IntroRectangles[i].m_sColor, true);
			} else {
				CSprite2d *sprite = &CTheScripts::ScriptSprites[texture];
				CRect rect(CTheScripts::IntroRectangles[i].m_sRect.left, CTheScripts::IntroRectangles[i].m_sRect.bottom,
					CTheScripts::IntroRectangles[i].m_sRect.right, CTheScripts::IntroRectangles[i].m_sRect.top);
				sprite->Draw(rect, CTheScripts::IntroRectangles[i].m_sColor);
			}
		}
	}
}

void
CHud::DrawSubtitles()
{
	if (m_Message[0] && !m_BigMessage[2][0] && !m_MessageAfterFade) {
		if (m_VehicleState != TEXT_HIDDEN)
			m_VehicleState = TEXT_FADING_OUT;
		if (m_ZoneState != TEXT_HIDDEN)
			m_ZoneState = TEXT_FADING_OUT;
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::Reset();
		CFont::SetJustify(TEXT_CENTRE | TEXT_TOP);
		CFont::SetScale(0.61f);
		static uint8 onceItWasWidescreen = false;
		if (TheCamera.m_WideScreenOn) {
			onceItWasWidescreen = true;
			if (cPreferences::Instance()->GetSubtitles() || !CCutsceneMgr::Instance()->IsRunning()) {
				CFont::SetRect(cTextRect(24.0f, 217.0f, 456.0f, 272.0f));
				CFont::PrintString(m_Message, 0, 0);
			}
		} else {
			if (onceItWasWidescreen)
				m_Message[0] = 0;
			onceItWasWidescreen = false;
			CFont::SetRect(cTextRect(0.0f, 221.0f, 10000.0f, 272.0f));
			int32 width = CFont::GetLineWidth(m_Message, nil, 0, cTextRect(0.0f, 0.0f, 478.0f, 270.0f), true);
			if (RADAR_IS_ON && width > 292.0f) {
				float left = GetRadarPosX() + 24.0f + GetRadarSizeX();
				CFont::SetRect(cTextRect(left, 221.0f, 456.0f, 267.0f));
			} else
				CFont::SetRect(cTextRect(24.0f, 221.0f, 456.0f, 267.0f));
			CFont::PrintString(m_Message, 0, 0);
			CRadar::Instance()->m_bSubtitleShown = 1;
		}
	}
}

void
CHud::DrawHelpText()
{
	if (m_HelpMessage[0]) {
		if (!CMessages::WideStringCompare(m_HelpMessage, m_LastHelpMessage, HELP_MSG_LENGTH)) {
			m_HelpMessageTimer = 5;
			switch (m_HelpMessageState) {
			case TEXT_HIDDEN:
				m_HelpMessageTimer = 0;
				m_HelpMessageFadeTimer = 0;
				m_HelpMessageState = TEXT_FADING_IN;
				CMessages::WideStringCopy(m_HelpMessageToPrint, m_HelpMessage, HELP_MSG_LENGTH);
				m_HelpMessageDisplayTime = CMessages::GetWideStringLength(m_HelpMessage) * 0.05f + 3.0f;
				if (TheCamera.m_ScreenReductionPercentage == 0.0f)
					DMAudio.PlayFrontEndSound(SOUND_HUD, 0);
				break;
			case TEXT_SHOWN: m_HelpMessageState = TEXT_CHANGING; break;
			case TEXT_FADING_IN: m_HelpMessageState = TEXT_CHANGING; break;
			case TEXT_FADING_OUT: m_HelpMessageState = TEXT_CHANGING; break;
			case TEXT_CHANGING: m_HelpMessageState = TEXT_CHANGING; break;
			}
			CMessages::WideStringCopy(m_LastHelpMessage, m_HelpMessage, HELP_MSG_LENGTH);
		}
		float helpAlpha = 225.0f; // not used any more, as in LCS
		if (m_HelpMessageState != TEXT_HIDDEN) {
			switch (m_HelpMessageState) {
			case TEXT_FADING_IN:
				if (TheCamera.m_WideScreenOn && !mAlwaysAllowHelpText)
					break;
				m_HelpMessageFadeTimer += 2 * CTimer::GetTimeStepInMilliseconds();
				if (m_HelpMessageFadeTimer > 0.0f) {
					m_HelpMessageFadeTimer = 0;
					m_HelpMessageState = TEXT_SHOWN;
				}
				helpAlpha = m_HelpMessageFadeTimer * 0.001f * 225.0f;
				break;
			case TEXT_FADING_OUT:
				m_HelpMessageFadeTimer -= 2 * CTimer::GetTimeStepInMilliseconds();
				if (m_HelpMessageFadeTimer < 0.0f || TheCamera.m_WideScreenOn && !mAlwaysAllowHelpText) {
					m_HelpMessageFadeTimer = 0;
					m_HelpMessageState = TEXT_HIDDEN;
					mAlwaysAllowHelpText = false;
				}
				helpAlpha = m_HelpMessageFadeTimer * 0.001f * 225.0f;
				break;
			case TEXT_CHANGING:
				m_HelpMessageFadeTimer -= 2 * CTimer::GetTimeStepInMilliseconds();
				if (m_HelpMessageFadeTimer < 0.0f) {
					m_HelpMessageState = TEXT_FADING_IN;
					m_HelpMessageFadeTimer = 0;
					CMessages::WideStringCopy(m_HelpMessageToPrint, m_LastHelpMessage, HELP_MSG_LENGTH);
				}
				helpAlpha = m_HelpMessageFadeTimer * 0.001f * 225.0f;
				break;
			case TEXT_SHOWN:
				m_HelpMessageFadeTimer = 600;
				if (!m_HelpMessageDisplayForever) {
					if (m_HelpMessageTimer > m_HelpMessageDisplayTime * 1000.0f ||
						m_HelpMessageQuick && m_HelpMessageTimer > 1500.0f) {
						m_HelpMessageFadeTimer = 600;
						m_HelpMessageState = TEXT_FADING_OUT;
					}
				}
				break;
			}
			if (!TheCamera.m_WideScreenOn || mAlwaysAllowHelpText) {
				m_HelpMessageTimer += CTimer::GetTimeStepInMilliseconds();
				CFont::SetFontStyle(FONT_STANDARD);
				CFont::Reset();
				CFont::SetJustify(TEXT_LEFT | TEXT_TOP);
				CFont::SetScale(0.6f);
				CFont::SetBackground(true, cColour(0, 0, 0, 128));
				cTextRect rect(28.0f, 20.0f, WIDESCREEN ? 193.0f : 248.0f, 272.0f);
				int32 lines = CFont::GetNumberLines(m_HelpMessageToPrint, rect.left, rect, true);
				rect.bottom = (int32)(lines * CFont::GetLineHeight()) + 20;
				CFont::PrintString(m_HelpMessageToPrint, 0, 0, cColour(255, 255, 255, 255), rect, true);
			}
		}
	} else
		m_HelpMessageState = TEXT_HIDDEN;
}

void
CHud::DrawMissionPassed()
{
	if (m_BigMessage[0][0]) {
		if (BigMessageInUse[0] == 0.0f) {
			BigMessageX[0] = -60.0f;
			BigMessageInUse[0] = 1.0f;
			BigMessageAlpha[0] = 0.0f;
		} else {
			CFont::SetFontStyle(FONT_HEADING);
			CFont::Reset();
			CFont::SetJustify(TEXT_CENTRE);
			uint8 bigAlpha = BigMessageAlpha[0]; // calculated again below
			if (m_HudAlpha < bigAlpha)
				bigAlpha = m_HudAlpha;
			BigMessageInUse[0] += CTimer::GetTimeStepInMilliseconds();
			if (BigMessageX[0] < 460.0f) {
				BigMessageX[0] += CTimer::GetTimeStepInMilliseconds() * 0.3f;
				BigMessageAlpha[0] += CTimer::GetTimeStepInMilliseconds() * 0.4f;
				if (BigMessageAlpha[0] > 255.0f)
					BigMessageAlpha[0] = 255.0f;
			} else {
				if (BigMessageInUse[0] >= 5000.0f) {
					BigMessageInUse[0] = 5000.0f;
					BigMessageAlpha[0] -= CTimer::GetTimeStepInMilliseconds() * 0.4f;
				}
				if (BigMessageAlpha[0] <= 0.0f) {
					BigMessageAlpha[0] = 0.0f;
					m_BigMessage[0][0] = 0;
				}
			}
			bigAlpha = BigMessageAlpha[0];
			if (m_HudAlpha < bigAlpha)
				bigAlpha = m_HudAlpha;
			char failed[256], over[256], rampageFailed[256];
			strcpy(failed, UnicodeToAnsi(TheText.Get("M_FAIL")));
			strcpy(over, UnicodeToAnsi(TheText.Get("M_OVER")));
			strcpy(rampageFailed, UnicodeToAnsi(TheText.Get("RAMP_F")));
			float y = 135.0f;
			if (strcasecmp(failed, UnicodeToAnsi(m_BigMessage[0])) == 0 ||
				strcasecmp(over, UnicodeToAnsi(m_BigMessage[0])) == 0 ||
				strcasecmp(rampageFailed, UnicodeToAnsi(m_BigMessage[0])) == 0) {
				CFont::SetColour(cColour(237, 130, 180, bigAlpha));
				if (!m_BigMessage[2][0])
					y -= 25.0f;
			} else {
				CFont::SetColour(cColour(255, 227, 79, bigAlpha));
				if (!m_BigMessage[2][0])
					y = 98.0f;
			}
			gFontRedTokens = 1;
			CFont::PrintString(m_BigMessage[0], 240, y);
			gFontRedTokens = 0;
		}
	} else
		BigMessageInUse[0] = 0.0f;
}

void
CHud::DrawBigMessage7()
{
	if (m_BigMessage[7][0]) {
		uint8 bigAlpha = m_HudAlpha;
		float y = 175.0f;
		if (!m_BigMessage[2][0])
			y = 150.0f;
		gFontRedTokens = 1;
		CFont::SetFontStyle(FONT_STANDARD);
		int32 top = y;
		CFont::Reset();
		uint16 *text = m_BigMessage[7];
		CFont::SetJustify(TEXT_CENTRE);
		cColour colour(237, 130, 180, bigAlpha);
		cTextRect rect(24.0f, 0.0f, 456.0f, 272.0f);
		CFont::PrintString(text, 0, top, colour, rect, true);
		gFontRedTokens = 0;
	}
}

// wasted and busted
void
CHud::DrawWasted()
{
	if (m_BigMessage[2][0]) {
		ClearBigMessagesExcept(2, 0);
		if (BigMessageInUse[2] == 0.0f) {
			BigMessageInUse[2] = 1.0f;
			BigMessageAlpha[2] = 0.0f;
			if (m_VehicleState != TEXT_HIDDEN)
				m_VehicleState = TEXT_HIDDEN;
			if (m_ZoneState != TEXT_HIDDEN)
				m_ZoneState = TEXT_HIDDEN;
		} else {
			BigMessageAlpha[2] += CTimer::GetTimeStepInMilliseconds() * 0.4f;
			if (BigMessageAlpha[2] > 255.0f)
				BigMessageAlpha[2] = 255.0f;
			uint8 bigAlpha = BigMessageAlpha[2];
			if (m_HudAlpha < bigAlpha)
				bigAlpha = m_HudAlpha;
			CFont::SetFontStyle(FONT_HEADING);
			CFont::Reset();
			CFont::SetJustify(TEXT_CENTRE);
			CFont::SetColour(cColour(0, 220, 135, bigAlpha));
			CFont::PrintString(m_BigMessage[2], 0, 76);
		}
	} else
		BigMessageInUse[2] = 0.0f;
}

void
CHud::DrawMissionTitle()
{
	if (m_BigMessage[6][0] && !m_BigMessage[1][0]) {
		if (BigMessageInUse[6] == 0.0f) {
			BigMessageX[6] = -60.0f;
			BigMessageInUse[6] = 1.0f;
			m_ZoneState = TEXT_HIDDEN;
			m_ZoneFadeTimer = 0;
		} else {
			CFont::SetFontStyle(FONT_BANK);
			CFont::Reset();
			CFont::SetJustify(TEXT_RIGHT);
			BigMessageInUse[6] += CTimer::GetTimeStepInMilliseconds();
			if (BigMessageX[6] < 620.0f) {
				BigMessageX[6] += CTimer::GetTimeStepInMilliseconds() * 0.3f;
				BigMessageAlpha[6] += CTimer::GetTimeStepInMilliseconds();
				if (BigMessageAlpha[6] > 255.0f)
					BigMessageAlpha[6] = 255.0f;
			} else {
				if (BigMessageInUse[6] >= 5000.0f) {
					BigMessageInUse[6] = 5000.0f;
					BigMessageAlpha[6] -= CTimer::GetTimeStepInMilliseconds();
				}
				if (BigMessageAlpha[6] <= 0.0f) {
					BigMessageAlpha[6] = 0.0f;
					m_BigMessage[6][0] = 0;
					BigMessageInUse[6] = 0.0f;
				}
			}
			CFont::SetColour(cColour(220, 172, 2, 255));
			CFont::PrintString(m_BigMessage[6], 0, 268);
		}
	} else
		BigMessageInUse[6] = 0.0f;
}

void
CHud::DrawPager()
{
	if (!TheCamera.m_WideScreenOn) {
		if (!m_PagerMessage[0] && PagerOn == 1) {
			PagerOn = 2;
			PagerTimer = 0;
		}
		if (m_PagerMessage[0] || PagerOn == 2) {
			if (PagerOn == 0) {
				PagerOn = 1;
				PagerXOffset = 150.0f;
			}
			if (PagerOn == 1) {
				if (PagerXOffset > 0.0f) {
					float step = PagerXOffset * 0.1f;
					if (step > 10.0f)
						step = 10.0f;
					else if (step < 2.0f)
						step = 2.0f;
					PagerXOffset = Max(PagerXOffset - step, 0.0f);
				}
				if (!PagerTimer) {
					DMAudio.PlayFrontEndSound(SOUND_PAGER, 0);
					PagerTimer = 1;
				}
			} else if (PagerOn == 2) {
				float step = PagerXOffset * 0.1f;
				if (step < 2.0f)
					step = 2.0f;
				PagerXOffset += step;
				if (PagerXOffset > 150.0f) {
					PagerOn = 0;
					PagerXOffset = 150.0f;
				}
			}
			Sprites[HUD_PAGER].Draw(CRect(26.0f - PagerXOffset, 18.666666f,
										WIDESCREEN ? 122.0f - PagerXOffset : 154.0f - PagerXOffset, 63.57894f),
				CRGBA(255, 255, 255, 255), 0.001f, 0.0f, 1.0f, 0.0f, 0.001f, 0.999f, 1.0f, 0.999f);
			uint16 *text = m_PagerMessage;
			CFont::Reset();
			CFont::SetFontStyle(3);
			CFont::SetJustify(0);
			CFont::SetScale(0.4f);
			CFont::SetBackground(false, cColour(0, 0, 0, 128));
			int32 x = 34.0f - PagerXOffset;
			cColour colour(50, 50, 50, 255);
			cTextRect rect(WIDESCREEN ? 34.0f - PagerXOffset : 38.0f - PagerXOffset, 28.0f,
				WIDESCREEN ? 113.0f - PagerXOffset : 142.0f - PagerXOffset, 56.0f);
			CFont::PrintString(text, x, 28, colour, rect, false);
		}
	}
}

bool
CHud::IsPagerOn()
{
	return PagerOn > 0;
}

// The sights: sniper rifle, rocket launcher, camera, binoculars
void
CHud::DrawSight()
{
	bool drawSight = false;
	CPlayerPed *playerPed = PLAYERINFO.m_pPed;
	if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_SNIPER ||
		TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER ||
		TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_M16_1STPERSON ||
		TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON ||
		TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_47 ||
		TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_CAMERA || m_bAlwaysDrawSight)
		if (playerPed && !playerPed->GetWeapon()->IsTypeMelee() || m_bAlwaysDrawSight)
			drawSight = true;
	bool vehicleSight = false;
	if (playerPed && playerPed->m_pMyVehicle && playerPed->m_pMyVehicle->GetModelIndex() == MI_HUNTER)
		vehicleSight = TheCamera.GetLookingForwardFirstPerson() != false;
	if (drawSight || vehicleSight) {
		RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
		SpriteBrightness = Min(30, SpriteBrightness + 1);
		float step = sinf((CTimer::GetTimeInMilliseconds() & 1023) * (6.28f / 1024.0f));
		float bright = 0.25f * step + 0.75f;
		float scale = bright * (1.0f / 30.0f);
		bright = scale * SpriteBrightness;
		int32 camMode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
		if (camMode == CCam::MODE_M16_1STPERSON || camMode == 42) {
			Sprites[HUD_SITEM16].Draw(CRect(WIDESCREEN ? 208.0f : 240.0f - 128.0f / 3.0f, 104.0f,
										  WIDESCREEN ? 272.0f : 240.0f + 128.0f / 3.0f, 168.0f),
				CRGBA(255, 255, 255, 255), 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
		} else if (camMode == 45) {
			if (playerPed->GetWeapon()->m_eWeaponType != WEAPONTYPE_ROCKETLAUNCHER) {
				CRadar::Instance()->DrawBlipsAroundSight(40.0f);
				Sprites[HUD_SITEM16].Draw(CRect(WIDESCREEN ? 208.0f : 240.0f - 128.0f / 3.0f, 104.0f,
											  WIDESCREEN ? 272.0f : 240.0f + 128.0f / 3.0f, 168.0f),
					CRGBA(255, 255, 255, 255), 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
			} else {
				RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
				RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
				RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)FALSE);
				RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpRocketSightTex));
				REPLAY(ReplayFixed();)
				CSprite::RenderOneXLUSprite(320.0f, 224.0f, 1.0f, 40.0f, 40.0f, 100.0f * bright, 200.0f * bright,
					100.0f * bright, 255, 1.0f, 255);
				RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
				RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)TRUE);
			}
		} else if (camMode == 41) {
			CRadar::Instance()->DrawBlipsAroundSight(130.0f);
			Sprites[HUD_SITEM16].Draw(
				CRect(WIDESCREEN ? 217.6f : 210.13333f, 113.6f, WIDESCREEN ? 262.4f : 269.86667f, 158.4f),
				CRGBA(255, 255, 255, 255), 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
		} else if (vehicleSight || camMode == CCam::MODE_ROCKETLAUNCHER || camMode == 40) {
			RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
			RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
			RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)FALSE);
			RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpRocketSightTex));
			REPLAY(ReplayFixed();)
			CSprite::RenderOneXLUSprite(
				320.0f, 224.0f, 1.0f, 40.0f, 40.0f, 100.0f * bright, 200.0f * bright, 100.0f * bright, 255, 1.0f, 255);
			RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
			RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)TRUE);
		} else {
			int32 sprite = HUD_SITESNIPER;
			float x = 240.0f;
			float y = 136.0f;
			float xOffset = WIDESCREEN ? 210.0f : 280.0f;
			float yOffset = 210.0f;
			if (FindPlayerPed()->GetWeapon()->m_eWeaponType == WEAPONTYPE_LASERSCOPE)
				sprite = HUD_SITELASER;
			else if (FindPlayerPed()->GetWeapon()->m_eWeaponType == WEAPONTYPE_BINOCULARS) {
				mFadeHudAlphaDown = 5;
				sprite = HUD_VIEWFINDER;
				xOffset = WIDESCREEN ? 178.5f : 238.0f;
				yOffset = 102.0f;
			} else if (FindPlayerPed()->GetWeapon()->m_eWeaponType == WEAPONTYPE_CAMERA || m_bAlwaysDrawSight) {
				mFadeHudAlphaDown = 5;
				sprite = HUD_BINOX;
				xOffset = WIDESCREEN ? 180.75f : 241.0f;
				yOffset = 102.0f;
			}
			Sprites[sprite].Draw(CRect(x - xOffset, y - yOffset, x, y), CRGBA(255, 255, 255, 255), 0.01f, 0.01f, 1.0f,
				0.0f, 0.01f, 1.0f, 1.0f, 1.0f);
			Sprites[sprite].Draw(CRect(x, y - yOffset, x + xOffset, y), CRGBA(255, 255, 255, 255), 0.99f, 0.0f, 0.01f,
				0.01f, 0.99f, 1.0f, 0.01f, 1.0f);
			Sprites[sprite].Draw(CRect(x - xOffset, y, x, y + yOffset), CRGBA(255, 255, 255, 255), 0.01f, 0.99f, 1.0f,
				0.99f, 0.01f, 0.01f, 1.0f, 0.01f);
			Sprites[sprite].Draw(CRect(x, y, x + xOffset, y + yOffset), CRGBA(255, 255, 255, 255), 0.99f, 0.99f, 0.01f,
				0.99f, 0.99f, 0.01f, 0.01f, 0.01f);
			CRadar::Instance()->DrawBlipsAroundSight(130.0f);
			if (FindPlayerPed()->GetWeapon()->m_eWeaponType == WEAPONTYPE_LASERSCOPE) {
				float size = 3.0f;
				CVector dotPos(256.0f, 160.0f, 90.0f);
				FindPlayerPed()->GetWeapon()->LaserScopeDot(&dotPos, &size);
				RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)FALSE);
				RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
				RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
				RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
				RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpLaserDotTex));
				uint8 dim = 50.0f / (size - 1.99f);
				int32 maxIntens = 255 - dim;
				int32 minIntens = 245 - (int32)(dim * 1.5f);
				uint8 intens = CGeneral::GetRandomNumberInRange(minIntens, maxIntens);
				if (dotPos.x < 150.0f || dotPos.x > 350.0f) {
					dotPos = CVector(256.0f, 160.0f, 90.0f);
					size = 8.0f;
				}
				float height = size;
				dotPos = CVector(320.0f, 224.0f, 90.0f);
				if (WIDESCREEN)
					size *= 0.75f;
				REPLAY(ReplayFixed();)
				CSprite::RenderOneXLUSprite(dotPos.x, dotPos.y, dotPos.z, size, height, 255, 0, 0, intens, 1.0f, 255);
				RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
			} else if (FindPlayerPed()->GetWeapon()->m_eWeaponType == WEAPONTYPE_CAMERA || m_bAlwaysDrawSight) {
				// a compass at the upper edge
				CSprite2d::DrawRect(CRect(140.0f, 27.0f, 340.0f, 29.0f), CRGBA(0, 220, 0, 100), true);
				for (int32 i = 0; i <= 40; i += 5) {
					if (i / 5 % 2 == 1)
						CSprite2d::DrawRect(CRect(140 + i * 5, 23.0f, 141 + i * 5, 33.0f), CRGBA(0, 220, 0, 100), true);
					else
						CSprite2d::DrawRect(CRect(140 + i * 5, 18.0f, 141 + i * 5, 38.0f), CRGBA(0, 220, 0, 100), true);
				}
				float heading =
					CGeneral::GetAngleBetweenPoints(0.0f, 0.0f, -TheCamera.GetForward().x, -TheCamera.GetForward().y) +
					180.0f;
				for (int32 angle = 0; angle < 360; angle += 45) {
					float diff = heading - angle;
					if (diff >= 315.0f)
						diff -= 360.0f;
					if (diff > -20.0f && diff < 20.0f) {
						float x = diff * 5.0f + 240.0f;
						CSprite2d::DrawRect(CRect(x - 2.0f, 18.0f, x + 2.0f, 38.0f), CRGBA(0, 220, 0, 150), true);
						if (heading > 160.0f && heading < 200.0f)
							CRadar::Instance()->DrawRadarSprite(3, x, 16.0f, 150, 0, 255, 0);
						break;
					}
				}
			}
		}
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)TRUE);
	} else
		SpriteBrightness = 0;
}

// The view of a drunk or dazed player: a dark picture with a hole, twice, moved against each other
void
CHud::DrawTunnelVision()
{
	CRGBA colour(255, 255, 255, 200);
	CSprite2d *sprite = &Sprites[HUD_TUNNELVISION];
	float x = CSpecialFX::DrunkCos * (1.0f / 3.0f);
	float y = CSpecialFX::DrunkSin * (1.0f / 3.0f);
	sprite->Draw(CRect(0.0f, 136.0f, 240.0f, 0.0f), colour, 0.01f, 0.99f - y, 1.0f - x, 0.99f - y, 0.01f, 0.01f,
		1.0f - x, 0.01f);
	sprite->Draw(CRect(240.0f, 136.0f, 480.0f, 0.0f), colour, 0.99f - x, 0.99f - y, 0.01f, 0.99f - y, 0.99f - x, 0.01f,
		0.01f, 0.01f);
	sprite->Draw(
		CRect(0.0f, 272.0f, 240.0f, 136.0f), colour, 0.01f, 0.01f, 1.0f - x, 0.0f, 0.01f, 1.0f - y, 1.0f - x, 1.0f - y);
	sprite->Draw(CRect(240.0f, 272.0f, 480.0f, 136.0f), colour, 0.99f - x, 0.0f, 0.01f, 0.01f, 0.99f - x, 1.0f - y,
		0.01f, 1.0f - y);
	x = 0.05f - x;
	y = 0.05f - y;
	sprite->Draw(CRect(0.0f, 136.0f, 240.0f, 0.0f), colour, 0.01f, 0.99f - y, 1.0f - x, 0.99f - y, 0.01f, 0.01f,
		1.0f - x, 0.01f);
	sprite->Draw(CRect(240.0f, 136.0f, 480.0f, 0.0f), colour, 0.99f - x, 0.99f - y, 0.01f, 0.99f - y, 0.99f - x, 0.01f,
		0.01f, 0.01f);
	sprite->Draw(
		CRect(0.0f, 272.0f, 240.0f, 136.0f), colour, 0.01f, 0.01f, 1.0f - x, 0.0f, 0.01f, 1.0f - y, 1.0f - x, 1.0f - y);
	sprite->Draw(CRect(240.0f, 272.0f, 480.0f, 136.0f), colour, 0.99f - x, 0.0f, 0.01f, 0.01f, 0.99f - x, 1.0f - y,
		0.01f, 1.0f - y);
}
