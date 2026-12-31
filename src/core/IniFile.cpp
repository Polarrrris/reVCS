// Switches and factors for the developers, all in one file of the original (0x48A618-0x48A683); its functions are not
// in the game. Name of the file after CIniFile, whose two factors are the last ones
#include "types.h"
#include "carctrlext.h"

bool gbFastTime = false; // 0x3D91F0
bool gbEmergencyVehiclesEnabled = true; // 0x3D91F4
bool gbClockStopped = false; // name ours: CGame::Process does not update the clock
bool gDeveloperFlag = false; // 0x48A624
int32 gModulesFromHost = 0; // 0x3D91FC
bool unk_48A62C = true;
bool4 gbOldFightSystem = BOOL4(false); // 0x48A630, name ours: the player fights like the other peds
bool4 gbSlowFights = BOOL4(false); // 0x48A634
bool gbPathSeekForAll = false; // 0x48A638
int32 gbHideHud = 0; // name ours: nothing of the HUD is drawn while it is set
int32 unk_48A640 = 0;
int32 unk_48A644 = 0; // not used
int32 unk_48A648 = 0;
bool gbNoAmbients = false; // 0x48A64C, name ours, set by the Lua function GenerateAmbients; nothing reads it
bool gbGameRestarted = false; // name ours: was CMenuManager::m_bGameRestarted
bool gbWantToRestart = false; // name ours: was CMenuManager::m_bWantToRestart, one byte for the audio
bool gbModelViewer = false; // 48a658, never set
bool gbOpenSaveMenu = false; // 0x48A65C
bool gbUnk48A660 = false; // 0x48A660, name ours, only written here
bool gbCardBusy = false; // 0x48A664, set while the card is written; nothing reads it
int32 OS_Language = 0; // 48a668
int32 gbInitialisingLanguage = false; // 48a66c, name ours
bool gbTexturesDestroyed = false; // 48a670, name ours
int32 gMemoryCardAnswer = 0; // 0x48A674: 1 yes, 2 no
bool gbHidePlaneTrails = false;  // 0x48A678, set by a script command, name ours
float CIniFile::PedNumberMultiplier = 0.4f; // 0x48A67C
float CIniFile::CarNumberMultiplier = 0.7f; // 0x48A680
