// "TRY AGAIN" after a mission has failed, as in reVC: the game is saved when a mission begins, and this save is loaded.
// The script of the game gives the player his place, weapons and armour back after every loading, from variables that
// it fills in the safehouse; here they are filled for the place where the mission begins. So he stands on the contact
// point again and the mission starts anew. The save is a file of its own (RETRY_FILE) beside the saves of the player:
// the menu does not show it, and the start of the program does not take it for the newest one
#include "formats.h"
#include "cutscenemgr.h"
#include "camera.h"
#include "genericgamestorage.h"
#include "inifile.h"
#include "libmc.h"
#include "memorycard.h"
#include "menu.h"
#include "messages.h"
#include "pad.h"
#include "pickups.h"
#include "playerinfo.h"
#include "script.h"
#include "streaming.h"
#include "text.h"
#include "timer.h"
#include "world.h"
#include "menurows.h"
#include "missionretry.h"
#include "settings.h"

enum { AFTER_MESSAGE = 3000, TOO_LATE = 60000 };

// variables of the script MAIN that its part for the safehouses fills before it opens the menu for saving
enum {
	VAR_GAME_LOADED = 4, // 1 in a saved game
	VAR_WEAPON_TYPES = 134, // 10 each
	VAR_WEAPON_AMMO = 144,
	VAR_WEAPON_MODELS = 154,
	VAR_CURRENT_WEAPON = 164,
	VAR_ARMOUR,
	VAR_MONEY,
	VAR_POSITION = 174, // x, y, z
	VAR_HEADING = 177, // degrees
	FIRST_VAR = VAR_GAME_LOADED,
	NUM_VARS = VAR_HEADING + 1 - FIRST_VAR,
	NUM_WEAPONS = 10
};
// of the only MAIN.SCM that is known; in another one the variables may have other numbers
enum { MAIN_SCRIPT_SIZE = 248547, VARIABLE_SPACE = 25588 };
// the scripts before it prepare a new game; the first mission begins anew without our help
enum { LAST_PREPARATION = 8, FIRST_MISSION = 7 };

static bool gSaved, gFailed;
static uint32 gFailedTime;

static bool
IsPlayerFree(CPlayerInfo *info)
{
	return info->m_WBState == WBSTATE_PLAYING && !info->m_pPed->DyingOrDead() && !TheCamera.GetFading() &&
		!TheCamera.m_WideScreenOn && !CPad::GetPad(0)->ArePlayerControlsDisabled() &&
		!CCutsceneMgr::Instance()->IsRunning();
}

static bool
WriteSave(CPlayerInfo *info)
{
	CPlayerPed *player = info->m_pPed;
	int32 *vars = (int32 *)CTheScripts::ScriptSpace, old[NUM_VARS];
	memcpy(old, &vars[FIRST_VAR], sizeof(old));
	vars[VAR_GAME_LOADED] = 1;
	for (int32 i = 0; i < NUM_WEAPONS; i++) {
		const CWeapon &weapon = player->m_weapons[i];
		const bool kept = weapon.m_eWeaponType != WEAPONTYPE_DETONATOR; // it comes with the bombs
		vars[VAR_WEAPON_TYPES + i] = kept ? weapon.m_eWeaponType : 0;
		vars[VAR_WEAPON_AMMO + i] = kept ? weapon.m_nAmmoTotal : 0;
		vars[VAR_WEAPON_MODELS + i] = kept ? CPickups::ModelForWeapon(weapon.m_eWeaponType) : 0;
	}
	vars[VAR_CURRENT_WEAPON] = player->GetWeapon()->m_eWeaponType;
	vars[VAR_ARMOUR] = (int32)player->m_fArmour;
	vars[VAR_MONEY] = info->m_nMoney;
	memcpy(&vars[VAR_POSITION], &player->GetPosition(), 3 * sizeof(float));
	float heading = RADTODEG(player->GetForward().Heading());
	if (heading < 0.0f)
		heading += 360.0f;
	memcpy(&vars[VAR_HEADING], &heading, sizeof(heading));

	TheMemoryCard.CurrentCard = CARD_ONE;
	const int32 file = TheMemoryCard.OpenMemCardFile(CARD_ONE, RETRY_FILE, SCE_CREAT | SCE_RDWR);
	bool ok = TheMemoryCard.nError == CMemoryCard::NO_ERR_SUCCESS;
	if (ok) {
		ok = GenericSave(file);
		ok = TheMemoryCard.CloseMemCardFile(file) && ok;
	}
	memcpy(&vars[FIRST_VAR], old, sizeof(old));
	return ok;
}

// the flag of CTheScripts::IsPlayerOnAMission is already set here
void
SaveBeforeMission(int32 mission)
{
	if (!GetSetting(SETTING_MISSIONRETRY) || mission <= LAST_PREPARATION || mission == FIRST_MISSION ||
		CTheScripts::bAlreadyRunningAMissionScript)
		return;
	CPlayerInfo *info = &CWorld::Players[CWorld::PlayerInFocus];
	gFailed = false;
	// what begins in a vehicle has no contact point: taxi, ambulance ..
	gSaved = info->m_pPed && !info->m_pPed->InVehicle() && !info->m_pPed->DyingOrDead() &&
		CTheScripts::MainScriptSize == MAIN_SCRIPT_SIZE && CTheScripts::GetSizeOfVariableSpace() == VARIABLE_SPACE &&
		WriteSave(info);
}

static bool
IsFailureShown()
{
	const uint16 *failed = TheText.Get("M_FAIL");
	for (const tBigMessage &m : CMessages::BIGMessages)
		if (m.m_Stack[0].m_pText == failed)
			return true;
	return false;
}

// from the menu, like cMenu::LoadGame
void
RetryMission()
{
	strcpy(LoadFileName, RETRY_FILE);
	CStreaming::DeleteAllRslObjects();
	cMenu::Instance()->m_bLoadWanted = true;
	b_FoundRecentSavedGameWantToLoad = true;
}

bool
IsRetryLoading()
{
	return strcmp(LoadFileName, RETRY_FILE) == 0;
}

void
ProcessMissionRetry()
{
	CPlayerInfo *info = &CWorld::Players[CWorld::PlayerInFocus];
	if (!GetSetting(SETTING_MISSIONRETRY) || gbGameRestarted || info->m_pPed == nil)
		gSaved = gFailed = false;
	if (!gSaved)
		return;
	const uint32 now = CTimer::GetTimeInMilliseconds();
	if (!gFailed) {
		if (IsFailureShown()) {
			gFailed = true;
			gFailedTime = now;
		}
		return;
	}
	if (now - gFailedTime > TOO_LATE)
		gSaved = gFailed = false;
	else if (!CTheScripts::IsPlayerOnAMission() && now - gFailedTime > AFTER_MESSAGE && IsPlayerFree(info)) {
		cMenu *menu = cMenu::Instance();
		gSaved = gFailed = false;
		if (menu->IsActive() || menu->IsDisabled() || gbOpenSaveMenu)
			return;
		if (menu->FindPage(RETRY_PAGE) == nil) {
			cMenuPage *page = MakeOwnPage(PAGE_RETRY);
			if (page == nil)
				return;
			menu->m_pages.push_back(page);
		}
		menu->m_openPage = RETRY_PAGE;
		menu->SwitchOn(true);
	}
}
