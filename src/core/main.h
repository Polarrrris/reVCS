// Functions of main.cpp
#pragma once
#include "rsl.h"
void DefinedState();
bool IsSplashActive();
extern char gString[];
extern bool4 gMemoryStickLoadOK; // 0x486DF0, name from the tables
extern uint16 gUString[256];
extern bool gbLoadingSplash; // 0x486de4, Main.cpp: cleared by CCamera::Fade
extern char gStatString[256];
extern uint16 gUString2[256];
extern volatile bool gbStartNewGame;
extern bool gbDrawNoMeshes;
void LoadingScreen(const char *str1, const char *str2, const char *splash, int32 final);
const char *GetRandomSplashScreen();
void CdStreamUpdate(); // 0x1F4B58
void unk_21C258(); // empty
const char *GetLevelSplashScreen(int level);
void EnsureAsMuchOfStreamingMemIsAsMovableAsPossible();
bool DoRslStuffBeginFrame(
	int16 topRed, int16 topGreen, int16 topBlue, int16 bottomRed, int16 bottomGreen, int16 bottomBlue, int16 alpha);
void DoRslStuffEndFrame(bool flip);
void setLoadingScreenMsg(int32 msg);
void ResetLoadingScreenBar();
void LoadingIslandScreen(const char *name);
class CSprite2d;
CSprite2d *LoadSplash(const char *name);
