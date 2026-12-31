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
