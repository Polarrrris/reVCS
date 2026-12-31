// Settings of the player (Preferences.cpp). New in VCS: the settings that were static members of CMenuManager.
// The original names are not known: all names are ours
#pragma once
#include "types.h"
#include "singleton.h"
#include "stlstring.h"
#include "vector.h"
#include "fontface.h"
#include "rgba.h"

// The language, a small object of its own
struct cLanguage {
	enum { AMERICAN, FRENCH, GERMAN, ITALIAN, SPANISH };

	int32 unk_0;
	int32 language;

	cLanguage();
	static cLanguage *Instance(); // 0x4769a0
};

// a kind of spots that the map of the menu can show: unique jumps, rampages, balloons
struct sMapSpot {
	const char *name; // key of the text
	uint16 sprite;  // of the radar
};

// numbers of the settings in the menu items
enum ePreference {
	PREF_MUSIC_VOLUME = 1,
	PREF_EFFECTS_VOLUME,
	PREF_SUBTITLES,
	PREF_BRIGHTNESS,
	PREF_RADAR,
	PREF_HUD,
	PREF_CRIMINAL_RATING, // a text, cannot be set
	PREF_PAD_CONFIG,
	PREF_INVERT_LOOK,
	PREF_SWAP_STICK_AND_DPAD,
	PREF_2C,
	PREF_RADIO_MODE,
	PREF_RADIO_STATION,
	PREF_WIDESCREEN,
	PREF_LANGUAGE,
	PREF_16, // nothing behind it
	PREF_MONO,
	PREF_VIBRATION,
	PREF_TRAILS,
	NUM_PREFERENCES
};

class cPreferences : public base::cSingleton<cPreferences> {
public: // size 0x90, pointer 0x48f3d0
	enum { RADIO_MODE_USER_TRACKS = 1, RADIO_STATION_USER_TRACKS = 9 };

	bool m_bSubtitles;  // 0x0C
	int32 m_brightness;  // 0x10
	bool m_bMapLegend;  // 0x14, on the map of the menu
	bool m_bMapOptions;  // the box in which the spots are chosen is open
	bool m_bMapTargetSet;
	uint8 m_radarMode;
	int32 m_mapTargetBlip;
	bool m_bShowHud;  // 0x28
	bool unk_2C;
	bool m_bWidescreen;  // 0x30
	int8 m_radioStation;  // 0x34
	int32 m_effectsVolume; // 112
	int32 m_musicVolume; // 80
	int32 m_radioMode;  // 0x40
	CVector2D m_vecMapTarget; // 0x44
	int8 m_language;  // 0x4C
	bool unk_50;
	sMapSpot m_mapSpots[3]; // 0x54
	int8 m_shownSpots;  // 0x6C, one of the three kinds on the map of the menu, -1: none
	uint8 m_showEmpires;  // on the map of the menu
	int32 m_screenOffsetX;
	int32 m_screenOffsetY;
	bool m_bUseVibration;
	bool m_bMono;
	int32 unk_80, unk_84;
	bool m_bLanguageChanged;
	bool m_bTrails;

	cPreferences();
	~cPreferences();
	void SetDefaults();
	int32 Get(int32 id, _STL::string *text);
	void Set(int32 id, int32 value);

	bool GetSubtitles();
	void SetSubtitles(bool on);
	uint32 GetBrightness();
	void SetBrightness(int32 brightness);
	uint8 GetRadarMode();
	void SetRadarMode(uint8 value);
	int32 GetMapTargetBlip();
	void SetMapTargetBlip(int32 value);
	bool GetShowHud();
	void SetShowHud(bool on);
	bool GetMapLegend();
	void SetMapLegend(bool on);
	bool GetMapOptions();
	void SetMapOptions(bool on);
	bool GetMapTargetSet();
	void SetMapTargetSet(bool on);
	bool Get2C();
	void Set2C(bool on);
	uint8 GetPadConfig();
	void SetPadConfig(uint8 config);
	bool GetInvertLook();
	void SetInvertLook(bool on);
	bool GetSwapStickAndDPad();
	void SetSwapStickAndDPad(bool on);
	int8 GetRadioStation();
	void SetRadioStation(int8 station);
	int32 GetMusicVolume();
	void SetMusicVolume(int32 value);
	int32 GetEffectsVolume();
	void SetEffectsVolume(int32 value);
	int32 GetRadioMode();
	void SetRadioMode(int32 mode);
	CVector2D *GetMapTarget();
	void SetMapTarget(const CVector2D &pos);
	sMapSpot *GetMapSpots();
	bool GetShowEmpires();
	void SetShowEmpires(uint8 value);
	int8 GetShownSpots();
	void SetShownSpots(int8 value);
	int32 GetScreenOffsetX();
	void SetScreenOffsetX(int32 offset);
	int32 GetScreenOffsetY();
	void SetScreenOffsetY(int32 offset);
	bool GetUseVibration();
	void SetUseVibration(bool on);
	bool GetMono();
	void SetMono(bool on);
	int32 GetLanguage();
	void SetLanguage(int8 language);
	bool GetWidescreen();
	void SetWidescreen(bool on);
	bool GetLanguageChanged();
	void SetLanguageChanged(bool on);
	bool GetTrails();
	void SetTrails(bool on);
};

// A bar of the HUD that fades in and out or flashes (0x2af6c8). Names ours
class CSprite2d;
// passed by value in a register
struct cBarColour {
	uint8 r, g, b, a;
	cBarColour(uint32 rgba)
	{
		r = rgba >> 24;
		g = rgba >> 16;
		b = rgba >> 8;
		a = rgba;
	}
} __attribute__((aligned(4)));
class cHudBar {
public: // 3 bytes
	enum { STATE_ON, STATE_OFF, STATE_FADE_IN, STATE_FADE_OUT, STATE_FLASH };

	uint8 m_alpha, m_state, m_count;

	cHudBar();
	void Update(float speed);
	void Draw(const CRect &rect, CSprite2d *front, CSprite2d *back, CSprite2d *outline, cBarColour colour, float value);
	uint8 GetState() { return m_state; }
	void SetState(uint8 state) { m_state = state; }
	void Flash(uint8 count)
	{
		m_state = STATE_FLASH;
		m_count = count;
	}
};

inline cLanguage *
cLanguage::Instance() // 0x4769a0
{
	static cLanguage instance; // 0x4CD178
	return &instance;
}
