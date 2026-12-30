// Preferences.cpp: the settings of the player. New in VCS, the original file name is not known
#include "preferences.h"
#include "custommenuitems.h"
#include "text.h"
#include "timer.h"
#include "timecycle.h"
#include "dmaudio.h"
#include "sampman.h"
#include "pad.h"
#include "menu.h"
#include "sprite2d.h"
#include "hud.h"
#ifdef LCS_LIBRW
#include "../extras/settings.h"
#include "../extras/menurows.h"
#endif

extern "C" int sprintf(char *, const char *, ...);
// In VCS it returns a string by value (0x28a6b0); stats.h of the group `world` still has the LCS form
class CStats {
public:
	static _STL::string FindCriminalRatingString();
};

namespace base {
template<> void
cSingleton<cPreferences>::CreateInstance() // 0x470fa8
{
	mspInstance = new cPreferences;
	cResidentList::Instance()->Add(mspInstance);
}
}

cLanguage::cLanguage()
{
	unk_0 = 0;
	language = AMERICAN;
}

cLanguage *
cLanguage::Instance() // 0x4769a0
{
	static cLanguage instance; // 0x4CD178
	return &instance;
}

cPreferences::cPreferences() { SetDefaults(); }

void
cPreferences::SetDefaults()
{
	m_bSubtitles = false;
	m_brightness = 288;
	m_bMapLegend = true;
	m_bMapOptions = false;
	m_bMapTargetSet = false;
	m_radarMode = 0;
	m_mapTargetBlip = -1;
	m_bShowHud = true;
	unk_2C = true;
	m_bWidescreen = false;
	m_radioStation = 0;
	m_effectsVolume = 112;
	m_musicVolume = 80;
	m_radioMode = 0;
	m_vecMapTarget = CVector2D(0.0f, 0.0f);
	unk_50 = true;
	m_screenOffsetX = 0;
	m_screenOffsetY = 0;
	m_bMono = false;
	m_bUseVibration = true;
	m_shownSpots = -1;
	m_showEmpires = 1;
	m_bLanguageChanged = false;
	m_bTrails = true;
}

int32
cPreferences::Get(int32 id, _STL::string *text)
{
	int32 value = -1;

	switch (id) {
	case PREF_MUSIC_VOLUME: value = SampleManager.m_nMusicVolume; break;
	case PREF_EFFECTS_VOLUME: value = SampleManager.m_nEffectsVolume; break;
	case PREF_SUBTITLES: value = GetSubtitles(); break;
	case PREF_BRIGHTNESS: value = GetBrightness(); break;
	case PREF_RADAR: value = GetRadarMode(); break;
	case PREF_HUD: value = GetShowHud(); break;
	case PREF_CRIMINAL_RATING:
		if (text) {
			*text = CStats::FindCriminalRatingString();
			return 0;
		}
		break;
	case PREF_PAD_CONFIG: value = GetPadConfig(); break;
	case PREF_INVERT_LOOK: value = GetInvertLook(); break;
	case PREF_SWAP_STICK_AND_DPAD: value = GetSwapStickAndDPad(); break;
	case PREF_2C: value = Get2C(); break;
	case PREF_RADIO_MODE: value = GetRadioMode(); break;
	case PREF_RADIO_STATION: value = GetRadioStation(); break;
	case PREF_WIDESCREEN: value = GetWidescreen(); break;
	case PREF_LANGUAGE: value = GetLanguage(); break;
	case PREF_16: value = 0; break;
	case PREF_7C: value = GetMono(); break;
	case PREF_VIBRATION: value = GetUseVibration(); break;
	case PREF_TRAILS:
		value = GetTrails();
		break;
		REPLAY(default : if (id >= FIRST_OWN_PREFERENCE) value = GetOwnPreference(id); break;)
	}
	if (text) {
		char str[256];
		sprintf(str, "%d", value);
		*text = str;
	}
	return value;
}

void
cPreferences::Set(int32 id, int32 value)
{
	switch (id) {
	case PREF_MUSIC_VOLUME: DMAudio.SetMusicMasterVolume(value); break;
	case PREF_EFFECTS_VOLUME: DMAudio.SetEffectsMasterVolume(value); break;
	case PREF_SUBTITLES: SetSubtitles(value != 0); break;
	case PREF_BRIGHTNESS: SetBrightness(value); break;
	case PREF_RADAR: SetRadarMode(value); break;
	case PREF_HUD: SetShowHud(value != 0); break;
	case PREF_PAD_CONFIG: SetPadConfig(value); break;
	case PREF_INVERT_LOOK: SetInvertLook(value != 0); break;
	case PREF_SWAP_STICK_AND_DPAD: SetSwapStickAndDPad(value != 0); break;
	case PREF_2C: Set2C(value != 0); break;
	case PREF_RADIO_MODE: SetRadioMode(value); break;
	case PREF_RADIO_STATION: SetRadioStation(value); break;
	case PREF_WIDESCREEN:
		SetWidescreen(value != 0);
		REPLAY(SetSetting(SETTING_WIDE, value != 0);)
		cMenu::Instance()->ShowHelpBarOfPage();
		break;
	case PREF_LANGUAGE:
		SetLanguage(value);
		SetLanguageChanged(true);
		break;
	case PREF_7C: SetMono(value != 0); break;
	case PREF_VIBRATION: SetUseVibration(value != 0); break;
	case PREF_TRAILS:
		SetTrails(value != 0);
		break;
		REPLAY(default : if (id >= FIRST_OWN_PREFERENCE) SetOwnPreference(id, value); break;)
	}
}

bool
cPreferences::GetSubtitles()
{
	return m_bSubtitles;
}
void
cPreferences::SetSubtitles(bool on)
{
	m_bSubtitles = on;
}
uint32
cPreferences::GetBrightness()
{
	return m_brightness;
}
void
cPreferences::SetBrightness(int32 brightness)
{
	m_brightness = brightness;
}
uint8
cPreferences::GetRadarMode()
{
	return m_radarMode;
}
void
cPreferences::SetRadarMode(uint8 value)
{
	m_radarMode = value;
}
int32
cPreferences::GetMapTargetBlip()
{
	return m_mapTargetBlip;
}
void
cPreferences::SetMapTargetBlip(int32 value)
{
	m_mapTargetBlip = value;
}
bool
cPreferences::GetShowHud()
{
	return m_bShowHud;
}
void
cPreferences::SetShowHud(bool on)
{
	m_bShowHud = on;
}
bool
cPreferences::GetMapLegend()
{
	return m_bMapLegend;
}
void
cPreferences::SetMapLegend(bool on)
{
	m_bMapLegend = on;
}
bool
cPreferences::GetMapOptions()
{
	return m_bMapOptions;
}
void
cPreferences::SetMapOptions(bool on)
{
	m_bMapOptions = on;
}
bool
cPreferences::GetMapTargetSet()
{
	return m_bMapTargetSet;
}
void
cPreferences::SetMapTargetSet(bool on)
{
	m_bMapTargetSet = on;
}
bool
cPreferences::Get2C()
{
	return unk_2C;
}
void
cPreferences::Set2C(bool on)
{
	unk_2C = on;
}

uint8
cPreferences::GetPadConfig()
{
	return CPad::GetPad(0)->Mode != 0;
}

void
cPreferences::SetPadConfig(uint8 config)
{
	if (config == 0)
		CPad::GetPad(0)->Mode = 0;
	else if (config == 1)
		CPad::GetPad(0)->Mode = 1;
}

bool
cPreferences::GetInvertLook()
{
	return CPad::bInvertLook4Pad;
}
void
cPreferences::SetInvertLook(bool on)
{
	CPad::bInvertLook4Pad = on;
}
bool
cPreferences::GetSwapStickAndDPad()
{
	return CPad::m_bSwapNippleAndDPad;
}

void
cPreferences::SetSwapStickAndDPad(bool on)
{
	CPad::m_bSwapNippleAndDPad = on;
	SetPadConfig(GetPadConfig());
	CPad::UpdatePads();
}

int8
cPreferences::GetRadioStation()
{
	return m_radioStation;
}

void
cPreferences::SetRadioStation(int8 station)
{
	if (cMenu::Instance()->IsActive())
		cMenu::Instance()->m_bRadioChanged = 1;
	m_radioStation = station;
	DMAudio.SetRadioInCar(station);
	if (cTracksMenuItem::ms_instance)
		cTracksMenuItem::ms_instance->StopRadio();
	if (m_radioStation != RADIO_STATION_USER_TRACKS)
		SetRadioMode(2);
}

int32
cPreferences::GetMusicVolume()
{
	return m_musicVolume;
}
void
cPreferences::SetMusicVolume(int32 value)
{
	m_musicVolume = value;
}
int32
cPreferences::GetEffectsVolume()
{
	return m_effectsVolume;
}
void
cPreferences::SetEffectsVolume(int32 value)
{
	m_effectsVolume = value;
}
int32
cPreferences::GetRadioMode()
{
	return m_radioMode;
}

void
cPreferences::SetRadioMode(int32 mode)
{
	m_radioMode = mode;
	if (mode == RADIO_MODE_USER_TRACKS)
		SetRadioStation(RADIO_STATION_USER_TRACKS);
	else if (mode == 0 || mode == 2) {
		if (GetRadioStation() == RADIO_STATION_USER_TRACKS)
			SetRadioStation(0);
	}
}

CVector2D *
cPreferences::GetMapTarget()
{
	return &m_vecMapTarget;
}
void
cPreferences::SetMapTarget(const CVector2D &pos)
{
	m_vecMapTarget = pos;
}
sMapSpot *
cPreferences::GetMapSpots()
{
	return m_mapSpots;
}
bool
cPreferences::GetShowEmpires()
{
	return m_showEmpires != 0;
}
void
cPreferences::SetShowEmpires(uint8 value)
{
	m_showEmpires = value;
}
int8
cPreferences::GetShownSpots()
{
	return m_shownSpots;
}

void
cPreferences::SetShownSpots(int8 value)
{
	if (value == -2)
		value = 2;
	else if (value == 3)
		value = -1;
	m_shownSpots = value;
}

int32
cPreferences::GetScreenOffsetX()
{
	return m_screenOffsetX;
}
void
cPreferences::SetScreenOffsetX(int32 offset)
{
	m_screenOffsetX = offset;
}
int32
cPreferences::GetScreenOffsetY()
{
	return m_screenOffsetY;
}
void
cPreferences::SetScreenOffsetY(int32 offset)
{
	m_screenOffsetY = offset;
}
bool
cPreferences::GetUseVibration()
{
	return m_bUseVibration;
}
void
cPreferences::SetUseVibration(bool on)
{
	m_bUseVibration = on;
}
bool
cPreferences::GetMono()
{
	return m_bMono;
}

void
cPreferences::SetMono(bool on)
{
	m_bMono = on;
	SampleManager.SetStereoOff(on);
}

int32
cPreferences::GetLanguage()
{
	switch (cLanguage::Instance()->language) {
	case cLanguage::AMERICAN: return 0;
	case cLanguage::FRENCH: return 1;
	case cLanguage::GERMAN: return 2;
	case cLanguage::ITALIAN: return 3;
	case cLanguage::SPANISH: return 4;
	}
	return 0;
}

void
cPreferences::SetLanguage(int8 language)
{
	char missionText[8];
	int32 newLanguage;

	if (language == m_language)
		return;
	switch (language) {
	case 0: newLanguage = cLanguage::AMERICAN; break;
	case 1: newLanguage = cLanguage::FRENCH; break;
	case 2: newLanguage = cLanguage::GERMAN; break;
	case 3: newLanguage = cLanguage::ITALIAN; break;
	case 4: newLanguage = cLanguage::SPANISH; break;
	default: return;
	}
	if (cLanguage::Instance()->language != newLanguage) {
		cLanguage::Instance()->language = newLanguage;
		CTimer::Stop();
		TheText.GetNameOfLoadedMissionText(missionText);
		TheText.Unload();
		TheText.Load();
		if (missionText[0])
			TheText.LoadMissionText(missionText);
		CTimer::Update();
	}
	m_language = language;
}

bool
cPreferences::GetWidescreen()
{
	return m_bWidescreen;
}
void
cPreferences::SetWidescreen(bool on)
{
	m_bWidescreen = on;
}
bool
cPreferences::GetLanguageChanged()
{
	return m_bLanguageChanged;
}
void
cPreferences::SetLanguageChanged(bool on)
{
	m_bLanguageChanged = on;
}
bool
cPreferences::GetTrails()
{
	return m_bTrails;
}

void
cPreferences::SetTrails(bool on)
{
	if (m_bTrails != on)
		pTimeCycle->ForceUpdate();
	m_bTrails = on;
}

cHudBar::cHudBar()
{
	m_alpha = 0;
	m_state = STATE_OFF;
	m_count = 0;
}

void
cHudBar::Update(float speed)
{
	uint8 step = (int32)(CTimer::ms_fTimeStep * speed * 255.0f);
	switch (m_state) {
	case STATE_ON: m_alpha = 255; break;
	case STATE_OFF: m_alpha = 0; break;
	case STATE_FLASH:
		if (CTimer::m_FrameCounter & 8)
			m_alpha = 255;
		else {
			m_alpha = 0;
			if (--m_count == 255)
				m_state = STATE_ON;
		}
		break;
	case STATE_FADE_IN:
		if (m_alpha + step > 255) {
			m_state = STATE_ON;
			m_alpha = 255;
		} else
			m_alpha += step;
		break;
	case STATE_FADE_OUT:
		if (m_alpha < step) {
			m_alpha = 0;
			m_state = STATE_OFF;
		} else
			m_alpha -= step;
		break;
	}
}

// value: 0.0 to 1.0. The width of the bar in the texture is 48 of 64
void
cHudBar::Draw(const CRect &rect, CSprite2d *front, CSprite2d *back, CSprite2d *outline, cBarColour input, float value)
{
	CRGBA colour = (CRGBA &)input;
	if (m_alpha == 0 || !cPreferences::Instance()->GetShowHud())
		return;
	float fullWidth = rect.right - rect.left;
	float width = value * 40.0f + (fullWidth - 48.0f) + 4.0f;
	float u = width / fullWidth;
	if (value == 0.0f) {
		u = 0.0f;
		width = 0.0f;
	} else if (value == 1.0f) {
		u = 1.0f;
		width = 64.0f;
	}
	width *= WIDE_LAYOUT(cPreferences::Instance()->GetWidescreen()) ? 0.68f : 0.85f;
	float hudAlpha = CHud::Instance()->GetHudAlpha() / 255.0f;
	colour.a = m_alpha * hudAlpha;
	CRect bar(rect.left, rect.top, rect.left + width, rect.bottom);
	front->Draw(bar, colour, 0.0f, 0.0f, u, 0.0f, 0.0f, 1.0f, u, 1.0f);
	bar = CRect(rect.left + width, rect.top,
		rect.left + fullWidth * (WIDE_LAYOUT(cPreferences::Instance()->GetWidescreen()) ? 0.68f : 0.85f), rect.bottom);
	back->Draw(bar, colour, u, 0.0f, 1.0f, 0.0f, u, 1.0f, 1.0f, 1.0f);
	bar = CRect(rect.left, rect.top,
		rect.left + fullWidth * (WIDE_LAYOUT(cPreferences::Instance()->GetWidescreen()) ? 0.68f : 0.85f), rect.bottom);
	outline->Draw(bar, colour, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
}
