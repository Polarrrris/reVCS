#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "settings.h"

static const int gFrameRates[] = { 30, 40, 60, 90, 120, 0 };	// 0: that of the screen
enum { NUM_RATES = sizeof(gFrameRates) / sizeof(gFrameRates[0]) };

static struct sSetting {
	const char *name, *environment;
	int value, ps2;		// ps2: value for tests (virtual clock)
	int last;		// 0 to last; -1: one of gFrameRates
	bool fixed;		// by the environment: the file keeps its value (file)
	int file;
} gSettings[NUM_SETTINGS] = {	// order of eSetting
	{ "widescreen", "VCS_WIDE", 1, 0, 1 },
	{ "framerate", "VCS_FRAMERATE", 0, 30, -1 },
	{ "fullscreen", "VCS_FULLSCREEN", 0, 0, 1 },
	{ "simpleshaders", "VCS_SIMPLE", 0, 0, 1 },
	{ "ps2graphics", "VCS_PS2GRAPHICS", 1, 1, 1 },
	{ "glow", "VCS_GLOW", 1, 1, 1 },
	{ "colourfilter", "VCS_COLOURFILTER", 1, 1, 1 },
	{ "resolution", "VCS_RESOLUTION", RESOLUTION_SCREEN, RESOLUTION_SCREEN, RESOLUTION_SCREEN },
	{ "sharpscaling", "VCS_SHARPSCALING", 0, 0, 1 },
	{ "tvsoftening", "VCS_TVSOFTENING", 0, 0, 1 },
	{ "colours16bit", "VCS_COLOURS16BIT", 0, 0, 1 },
};
static char gPath[600];
static bool gRealTime;

static bool
IsAllowed(const sSetting &s, int value)
{
	if(s.last >= 0)
		return value >= 0 && value <= s.last;
	for(int rate : gFrameRates)
		if(rate == value) return true;
	return false;
}

static void
Write()
{
	char temporary[620];
	if(gPath[0] == 0) return;
	snprintf(temporary, sizeof(temporary), "%s.new", gPath);
	FILE *f = fopen(temporary, "w");
	if(f == nullptr) return;
	bool good = true;
	for(const sSetting &s : gSettings) good &= fprintf(f, "%s %d\n", s.name, s.fixed ? s.file : s.value) > 0;
	good &= fclose(f) == 0;
	if(good) rename(temporary, gPath);
	else remove(temporary);
}

void
SettingsInit(const char *directory, bool realTime)
{
	gRealTime = realTime;
	if(!realTime)
		for(sSetting &s : gSettings) s.value = s.ps2;
	else if(directory && *directory){
		snprintf(gPath, sizeof(gPath), "%s/settings.txt", directory);
		if(FILE *f = fopen(gPath, "r")){
			char line[200], name[100];
			int value;
			while(fgets(line, sizeof(line), f))
				if(sscanf(line, "%99s %d", name, &value) == 2){
					if(strcmp(name, "highrate") == 0)	// up to version 1.1: 0 for 30 pictures, 1 for as many as the screen shows
						gSettings[SETTING_FRAMERATE].value = value ? 0 : 30;
					for(sSetting &s : gSettings)
						if(strcmp(s.name, name) == 0 && IsAllowed(s, value)) s.value = value;
				}
			fclose(f);
		}
		Write();	// so that there is something to edit, also what is new since then
	}
	for(sSetting &s : gSettings){
		const char *e = getenv(s.environment);
		s.file = s.value;
		if(e && *e && IsAllowed(s, atoi(e))){ s.value = atoi(e); s.fixed = true; }
	}
	if(const char *e = getenv("VCS_HIFPS"))		// 0/1, as "highrate"
		if(*e){ gSettings[SETTING_FRAMERATE].value = atoi(e) ? 0 : 30; gSettings[SETTING_FRAMERATE].fixed = true; }
}

int GetSetting(eSetting which) { return gSettings[which].value; }

void
SetSetting(eSetting which, int value)
{
	sSetting &s = gSettings[which];
	if(s.value == value || !IsAllowed(s, value)) return;
	s.value = value;
	s.fixed = false;	// the player has decided
	Write();
}

int
FrameRateIndex()
{
	int i = 0;
	while(i < NUM_RATES - 1 && gFrameRates[i] != gSettings[SETTING_FRAMERATE].value) i++;
	return i;
}

void SetFrameRateIndex(int index) { if(index >= 0 && index < NUM_RATES) SetSetting(SETTING_FRAMERATE, gFrameRates[index]); }

bool
SettingSize(unsigned int *width, unsigned int *height)
{
	static const char *size = getenv("VCS_SIZE");
	return size && sscanf(size, "%ux%u", width, height) == 2 && *width >= 64 && *height >= 64 && *width <= 8192 && *height <= 8192;
}
bool SettingAdapt() { unsigned int w, h; return gRealTime || SettingSize(&w, &h); }
