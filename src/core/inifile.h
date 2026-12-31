// Factors for the developers, see IniFile.cpp
#pragma once
extern bool gbEmergencyVehiclesEnabled;
class CIniFile {
public:
	static float PedNumberMultiplier, CarNumberMultiplier;
}; // 0x3D9214, name as in Vice City
extern bool gbWantToRestart; // 0x48A654, Game.cpp; was CMenuManager::m_bWantToRestart in LCS
extern bool gbHidePlaneTrails; // 0x48A678, set and cleared by script command 534
extern bool gbClockStopped; // Game.cpp
extern bool gbUnk48A660;
extern bool gbGameRestarted; // 0x48A650, Game.cpp
extern bool gDeveloperFlag;
extern bool gbModelViewer; // 48A658
extern bool gbFastTime;
extern int32 gModulesFromHost; // 0x3D91FC, name ours
extern int32 gMemoryCardAnswer; // Frontend.cpp
extern int32 gbHideHud; // nothing of the HUD is drawn while it is set
extern int32 unk_48A640;
extern int32 unk_48A648;
extern int32 gbInitialisingLanguage; // 3d5084, in Main.cpp
extern int32 OS_Language;
extern bool gbTexturesDestroyed;
extern bool unk_48A62C;
extern bool4 gbSlowFights;
extern bool4 gbOldFightSystem;
extern bool gbCardBusy;
