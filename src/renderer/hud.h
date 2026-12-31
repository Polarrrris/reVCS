// CHud: in VCS an object (0x48f374) with ordinary members. Names after Vice City, those that are only numbers in LCS or
// new in VCS are ours
#pragma once
#include "types.h"
#include "singleton.h"
#include "sprite2d.h"
#include "preferences.h"
enum eItems {
	ITEM_NONE = -1,
	ITEM_WEAPON = 0,
	ITEM_TIME,
	ITEM_MONEY,
	ITEM_ARMOUR = 3,
	ITEM_HEALTH = 4,
	ITEM_WANTED,
	ITEM_ZONE_NAME,
	ITEM_VEHICLE_NAME,
	ITEM_RADAR = 8,
	ITEM_BAR1 = 10,
	ITEM_BAR2,
	ITEM_AMMO,
	NUM_HUD_ITEMS
};
enum DRAW_FADE_STATE { HUD_WANTED_FADING = 0, HUD_ENERGY_FADING, HUD_SCORE_FADING, HUD_WEAPON_FADING };
// the names of zones and vehicles and the help messages; names ours
enum eTextState { TEXT_HIDDEN, TEXT_SHOWN, TEXT_FADING_IN, TEXT_FADING_OUT, TEXT_CHANGING };
enum FadeState { FADED_OUT = 0, START_FADE_OUT, FADING_IN, FADING_OUT, FADE_DISABLED = 5 };
enum eSprites {
	HUD_FIST = 0,
	HUD_PAGER = 32,
	HUD_RADARDISC = 50,
	HUD_RADARDISCBACK,
	HUD_BAR_INSIDE1DARK = 57,
	HUD_BAR_INSIDE2DARK,
	HUD_NUMBERS,
	HUD_BAR_INSIDE1,
	HUD_BAR_INSIDE2,
	HUD_BAR_OUTLINE,
	HUD_SITESNIPER = 63,
	HUD_SITEM16,
	HUD_SITELASER,
	HUD_LASERDOT,
	HUD_VIEWFINDER,
	HUD_BLEEDER,
	HUD_GREN_REM,
	HUD_TUNNELVISION,
	HUD_BINOX,
	NUM_HUD_SPRITES
};
class CHud : public base::cSingleton<CHud> // size 0x2c38, CreateInstance 0x470cf8
{
public:
	enum { HELP_MSG_LENGTH = 256, SUBTITLES_LENGTH = 256, BIG_MESSAGE_LENGTH = 256, NUMBIGMESSAGES = 8 };
	uint16 *m_pZoneName; // 0x0C
	uint16 *m_pLastZoneName; // 0x10
	uint16 *m_ZoneToPrint; // 0x14
	int32 m_scriptZoneName; // 0x18, no zone names while it is set
	uint16 m_Message[SUBTITLES_LENGTH]; // 0x1C
	uint8 m_MessageAfterFade; // 0x21C, the subtitle is drawn by DrawAfterFade
	uint16 m_BigMessage[NUMBIGMESSAGES][BIG_MESSAGE_LENGTH]; // 0x21E
	uint16 LastBigMessage[NUMBIGMESSAGES][BIG_MESSAGE_LENGTH]; // 0x121E
	uint16 m_PagerMessage[256]; // 0x221E
	int32 m_ZoneNameTimer; // 0x2420
	int32 m_ZoneFadeTimer; // 0x2424
	int32 m_ZoneState; // 0x2428, eTextState
	int32 m_Wants_To_Draw_Hud; // 0x242C
	int32 mAlwaysAllowHelpText; // 0x2430
	int32 m_Wants_To_Draw_3dMarkers; // 0x2434
	int16 m_ItemToFlash; // 0x2438
	int32 m_bDrawItem[NUM_HUD_ITEMS]; // 0x243C, new: the script can switch each part off
	uint16 m_HelpMessage[HELP_MSG_LENGTH]; // 0x2470
	uint16 m_LastHelpMessage[HELP_MSG_LENGTH]; // 0x2670
	uint16 m_HelpMessageToPrint[HELP_MSG_LENGTH]; // 0x2870
	int32 m_HelpMessageTimer; // 0x2A70
	int32 m_HelpMessageFadeTimer; // 0x2A74
	int32 m_HelpMessageState; // 0x2A78, eTextState
	int32 m_HelpMessageQuick; // 0x2A7C
	int32 m_HelpMessageDisplayForever; // 0x2A80
	float m_HelpMessageDisplayTime; // 0x2A84
	uint16 *m_pVehicleName; // 0x2A88
	uint16 *m_pLastVehicleName; // 0x2A8C
	int32 m_VehicleNameTimer; // 0x2A90
	int32 m_VehicleFadeTimer; // 0x2A94
	int32 m_VehicleState; // 0x2A98, eTextState
	uint16 *m_pVehicleNameToPrint; // 0x2A9C
	uint32 m_LastTimeEnergyLost; // 0x2AA0
	int32 m_EnergyLostTimer; // 0x2AA4
	int32 m_EnergyLostFadeTimer; // 0x2AA8
	int32 m_EnergyLostState; // 0x2AAC
	int32 m_LastDisplayScore; // 0x2AB0
	int32 m_DisplayScoreTimer; // 0x2AB4
	int32 m_DisplayScoreFadeTimer; // 0x2AB8
	int32 m_DisplayScoreState; // 0x2ABC
	int32 m_LastWanted; // 0x2AC0
	int32 m_WantedTimer; // 0x2AC4
	int32 m_WantedFadeTimer; // 0x2AC8
	int32 m_WantedState; // 0x2ACC
	int32 m_LastWeapon; // 0x2AD0
	int32 m_WeaponTimer; // 0x2AD4
	int32 m_WeaponFadeTimer; // 0x2AD8
	int32 m_WeaponState; // 0x2ADC
	int32 m_ClockState; // 0x2AE0
	CSprite2d Sprites[NUM_HUD_SPRITES]; // 0x2AE4
	cHudBar m_bar1; // 0x2C04, new
	cHudBar m_bar2; // 0x2C07, new
	int16 SpriteBrightness; // 0x2C0A
	uint8 m_HudAlpha; // 0x2C0C
	uint8 gFreezeHour; // 0x2C0D, the clock stands still after a jump of time
	uint8 gFreezeMinute; // 0x2C0E
	uint16 gFreezeDuration; // 0x2C10
	uint8 gFreezeState; // 0x2C12
	uint16 *gLastPrintForeverString; // 0x2C14
	int32 mFadeHudAlphaDown; // 0x2C18
	uint8 m_numClocks; // 0x2C1C, lines drawn below the clock in this frame
	uint8 m_numBigCounters; // 0x2C1D, large texts of the counters in this frame
	int32 bScriptDontDisplayRadar; // 0x2C20, 2: no radar
	int32 m_cameraDontDisplayRadar; // 0x2C24, 2: no radar (camera)
	int32 m_bAlwaysDrawSight; // 0x2C28, also without the HUD
	float m_fSightFOV; // 0x2C2C, field of view of the sight (CCam::Process)
	int32 m_bAlwaysDrawCash; // 0x2C30, also without the HUD
	int32 gFreezeSound; // 0x2C34

	CHud();
	virtual ~CHud() {} // 0x47AD38
	void Initialise(void *textures); // the argument is not used
	void ReInitialise();
	void GetRidOfAllHudMessages();
	void SetZoneName(uint16 *name); // 31c168
	void SetScriptZoneName(int32 value); // 31c170
	int32 GetScriptZoneName(); // 31c178
	void SetHelpMessage(uint16 *message, bool quick, bool displayForever, bool addToBrief);
	bool IsHelpMessageBeingDisplayed();
	void SetVehicleName(uint16 *name);
	float DrawFadeState(DRAW_FADE_STATE fadingElement, int forceFadingIn);
	void Draw();
	void ClearSmallMessages();
	void ClearBigMessagesExcept(int16 keep1, int16 keep2);
	void DrawAfterFade();
	void SetMessage(uint16 *message, uint8 afterFade);
	void SetBigMessage(uint16 *message, uint16 style);
	uint16 *GetBigMessage(uint16 style); // 31da80
	void SetPagerMessage(uint16 *message);
	void ResetWastedText();
	void DrawHealthBar(int16 health);
	bool DrawPedBars(); // 31e168
	void DrawArmour(); // 31e3f8
	void DrawCash();
	void DrawTime();
	void unk_31ef00(); // empty
	void DrawTimeAndCashNumbers(char *str, float x, float y, uint8 blue);
	float GetRadarSizeX();
	float GetRadarSizeY();
	float GetRadarPosX();
	float GetRadarPosY();
	void DoHudFade();
	void UseTimerCounterFontSettings();
	int32 GetWantsToDrawHud();
	void SetWantsToDrawHud(int32 on);
	uint16 *GetZoneName();
	void SetLastZoneName(uint16 *name);
	uint16 GetFreezeDuration();
	void SetFreezeDuration(uint16 duration);
	void SetFreezeState(uint8 state);
	uint8 GetHudAlpha();
	int16 GetItemToFlash();
	void SetItemToFlash(int16 item);
	void SetDrawItem(uint8 item, int32 on); // 0x31F430, in Hud.cpp in front of its first use
	uint16 *GetLastPrintForeverString();
	void SetLastPrintForeverString(uint16 *str);
	void SetAlwaysAllowHelpText(int32 on);
	void SetFreezeHour(uint8 hour);
	void SetFreezeMinute(uint8 minute);
	int32 GetVehicleState();
	void DrawWeapon(); // 31f478
	void DrawHealth(); // 31fce8
	void DrawWantedLevel(); // 31fdf0
	void DrawMediaAttention(); // 31fff0
	void DrawZoneName(); // 320338
	void DrawVehicleName(); // 320710
	void DrawCounterTexts(); // 3209d0
	void DrawTimer(); // 320c08
	void DrawCounters(); // 320f28
	void DrawRadar(); // 321500
	void DrawScriptTexts(); // 321758
	void DrawSubtitles(); // 3219e0
	void DrawHelpText(); // 321cf8
	void DrawMissionPassed(); // 3221a0
	void DrawBigMessage7(); // 322668
	void DrawWasted(); // 322760
	void DrawMissionTitle(); // 322900
	void DrawPager(); // 322c08
	bool IsPagerOn(); // 323008
	void DrawSight(); // 323018
	void DrawTunnelVision(); // 323fe8
};
extern uint16 *prevChaseString;
extern float BigMessageInUse[CHud::NUMBIGMESSAGES]; // 6ede28, in Hud.cpp
