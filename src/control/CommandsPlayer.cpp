// Commands of the scripts: Player. See Script.cpp for the table
#include "commands.h"

extern int32 gUnk740C08; // names ours
// 0x3AE8F8, notes a position and two values that nothing reads (in the program it lies behind LookForRecentSave, in the
// code of the memory card)
extern CVector gUnk70EE40; // names ours
extern bool gbUnk489EFC;
extern int32 gUnk489F00;
void
unk_3AE8F8(CVector pos, bool flag, int32 value)
{
	gUnk70EE40 = pos;
	gbUnk489EFC = flag;
	gUnk489F00 = value;
}
#include "menu.h"

extern char gPlayerModelName[KEY_LENGTH_IN_SCRIPT]; // 0x487408, Streaming.cpp

// 28 CREATE_PLAYER
int32
CRunningScript::CommandCreatePlayer(int32 command)
{
	int32 index, modelIndex;
	CollectParameters(&m_nIp, 4);
	index = ScriptParams[0];
	CModelInfo::GetModelInfo(CGameLogic::mStoredPlayerOutfit, &modelIndex);
	for (int32 i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
		gPlayerModelName[i] = CGameLogic::mStoredPlayerOutfit[i];
	if (!CStreaming::HasModelLoaded(modelIndex)) {
		CStreaming::RequestModel(modelIndex, STREAMFLAGS_SCRIPTOWNED | STREAMFLAGS_DEPENDENCY, "Ped");
		CStreaming::LoadAllRequestedModels(false);
	}
	CPlayerPed::SetupPlayerPed(index, modelIndex);
	CWorld::Players[index].m_pPed->SetCharCreatedBy(MISSION_CHAR);
	CPlayerPed::DeactivatePlayerPed(index);
	float x = GET_FLOAT_PARAM(1);
	float y = GET_FLOAT_PARAM(2);
	float z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	z += CWorld::Players[index].m_pPed->GetDistanceFromCentreOfMassToBaseOfModel();
	CWorld::Players[index].m_pPed->SetPosition(x, y, z);
	CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), CWorld::Players[index].m_pPed, this);
	CPlayerPed::ReactivatePlayerPed(index);
	ScriptParams[0] = CPools::GetPedPool()->GetIndex(CWorld::Players[index].m_pPed);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 94 ADD_SCORE
int32
CRunningScript::CommandAddScore(int32 command)
{
	CPlayerInfo *pPlayer;
	CollectParameters(&m_nIp, 2);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	pPlayer->m_nMoney += ScriptParams[1];
	if (pPlayer->m_nMoney < 0)
		pPlayer->m_nMoney = 0;
	return 0;
}

// 95 IS_SCORE_GREATER
int32
CRunningScript::CommandIsScoreGreater(int32 command)
{
	CPlayerInfo *pPlayer;
	CollectParameters(&m_nIp, 2);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	UpdateCompareFlag(pPlayer->m_nMoney > ScriptParams[1]);
	return 0;
}

// 96 STORE_SCORE
int32
CRunningScript::CommandStoreScore(int32 command)
{
	CPlayerInfo *pPlayer;
	CollectParameters(&m_nIp, 1);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	ScriptParams[0] = pPlayer->m_nMoney;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 97 GIVE_REMOTE_CONTROLLED_CAR_TO_PLAYER
int32
CRunningScript::CommandGiveRemoteControlledCarToPlayer(int32 command)
{
	float x, y, z;
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 5);
	GetPlayerInfo(ScriptParams[0]);
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	pVehicle = CRemote::GivePlayerRemoteControlledCar(x, y, z, DEGTORAD(GET_FLOAT_PARAM(4)), -943);
	ScriptParams[0] = CPools::GetVehiclePool()->GetIndex(pVehicle);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 98 ALTER_WANTED_LEVEL
int32
CRunningScript::CommandAlterWantedLevel(int32 command)
{
	CPlayerInfo *pPlayer;
	CollectParameters(&m_nIp, 2);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	pPlayer->m_pPed->SetWantedLevel(ScriptParams[1]);
	return 0;
}

// 99 ALTER_WANTED_LEVEL_NO_DROP
int32
CRunningScript::CommandAlterWantedLevelNoDrop(int32 command)
{
	CPlayerInfo *pPlayer;
	CollectParameters(&m_nIp, 2);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	pPlayer->m_pPed->SetWantedLevelNoDrop(ScriptParams[1]);
	return 0;
}

// 9A IS_WANTED_LEVEL_GREATER
int32
CRunningScript::CommandIsWantedLevelGreater(int32 command)
{
	CPlayerInfo *pPlayer;
	CollectParameters(&m_nIp, 2);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	UpdateCompareFlag(pPlayer->m_pPed->m_Wanted.GetWantedLevel() > ScriptParams[1]);
	return 0;
}

// 9B CLEAR_WANTED_LEVEL
int32
CRunningScript::CommandClearWantedLevel(int32 command)
{
	CPlayerInfo *pPlayer;
	CollectParameters(&m_nIp, 1);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	pPlayer->m_pPed->SetWantedLevel(0);
	return 0;
}

// 9C SET_DEATHARREST_STATE
int32
CRunningScript::CommandSetDeatharrestState(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		m_bDeatharrestEnabled = true;
	else
		m_bDeatharrestEnabled = false;
	return 0;
}

// 9D HAS_DEATHARREST_BEEN_EXECUTED
int32
CRunningScript::CommandHasDeatharrestBeenExecuted(int32 command)
{
	UpdateCompareFlag(m_bDeatharrestExecuted);
	return 0;
}

// A5 HAS_PLAYER_BEEN_ARRESTED
int32
CRunningScript::CommandHasPlayerBeenArrested(int32 command)
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(GetPlayerInfo(ScriptParams[0])->m_WBState == WBSTATE_BUSTED);
	return 0;
}

// name ours: the player shoots from a vehicle, only the controls are switched then
static inline bool
IsAimingFromVehicle(CPlayerPed *pPed)
{
	return pPed->m_bFreeAim != false && pPed->m_pMyVehicle && pPed->InVehicle();
}

// 0x2D2E58, name ours
static bool
CanPlayerBeSetIdle()
{
	if (FindPlayerPed()->m_nPedState >= PED_ABSEIL)
		return false;
	if (FindPlayerPed()->InVehicle())
		return false;
	if (FindPlayerPed()->m_nPedState == PED_FIGHT)
		return false;
	if (IsAimingFromVehicle(FindPlayerPed()))
		return false;
	return FindPlayerPed()->m_attachedTo == nil;
}

// 107 SET_PLAYER_CONTROL
int32
CRunningScript::CommandSetPlayerControl(int32 command)
{
	CPlayerInfo *pPlayer;
	CollectParameters(&m_nIp, 2);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	if (FindPlayerPed())
		FindPlayerPed()->RestoreHeadingRate();
	if (ScriptParams[1]) {
		if (IsAimingFromVehicle(FindPlayerPed()))
			CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_PLAYERINFO);
		else
			pPlayer->MakePlayerSafe(false);
		if (CanPlayerBeSetIdle() && FindPlayerPed()->m_nPedState != PED_AIM_GUN)
			FindPlayerPed()->SetIdleAndResetAnim();
	} else {
		if (IsAimingFromVehicle(FindPlayerPed()))
			CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_PLAYERINFO);
		else
			pPlayer->MakePlayerSafe(true);
		if (CanPlayerBeSetIdle())
			FindPlayerPed()->SetIdleAndResetAnim();
	}
	return 0;
}

// 110 STORE_WANTED_LEVEL
int32
CRunningScript::CommandStoreWantedLevel(int32 command)
{
	CPlayerInfo *pPlayer;
	CollectParameters(&m_nIp, 1);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	ScriptParams[0] = pPlayer->m_pPed->m_Wanted.GetWantedLevel();
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 128 SET_MAX_WANTED_LEVEL
int32
CRunningScript::CommandSetMaxWantedLevel(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CWanted::SetMaximumWantedLevel(ScriptParams[0]);
	return 0;
}

// 12E SET_POLICE_IGNORE_PLAYER
int32
CRunningScript::CommandSetPoliceIgnorePlayer(int32 command)
{
	CPlayerInfo *pPlayer;
	CollectParameters(&m_nIp, 2);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	if (ScriptParams[1]) {
		pPlayer->m_pPed->m_Wanted.m_bIgnoredByCops = true;
		CWorld::StopAllLawEnforcersInTheirTracks();
	} else {
		pPlayer->m_pPed->m_Wanted.m_bIgnoredByCops = false;
	}
	return 0;
}

// 14A APPLY_BRAKES_TO_PLAYERS_CAR
int32
CRunningScript::CommandApplyBrakesToPlayersCar(int32 command)
{
	CollectParameters(&m_nIp, 2);
	if (ScriptParams[1] != 0)
		CPad::GetPad(0)->bApplyBrakes = true;
	else
		CPad::GetPad(0)->bApplyBrakes = false;
	return 0;
}

// 15B IS_PLAYER_IN_REMOTE_MODE
int32
CRunningScript::CommandIsPlayerInRemoteMode(int32 command)
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(GetPlayerInfo(ScriptParams[0])->IsPlayerInRemoteMode() != false);
	return 0;
}

// 16A RESTART_CRITICAL_MISSION
int32
CRunningScript::CommandRestartCriticalMission(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	CRestart::OverrideNextRestart(CVector(x, y, z), GET_FLOAT_PARAM(3));
	GetPlayerInfo(ScriptParams[0])->PlayerFailedCriticalMission();
	return 0;
}

// 1A8 RESET_NUM_OF_MODELS_KILLED_BY_PLAYER
int32
CRunningScript::CommandResetNumOfModelsKilledByPlayer(int32 command)
{
	CDarkel::ResetModelsKilledByPlayer();
	return 0;
}

// 1A9 GET_NUM_OF_MODELS_KILLED_BY_PLAYER
int32
CRunningScript::CommandGetNumOfModelsKilledByPlayer(int32 command)
{
	CollectParameters(&m_nIp, 1);
	ScriptParams[0] = CDarkel::QueryModelsKilledByPlayer(ScriptParams[0]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 1C6 IS_PLAYER_IN_TAXI
int32
CRunningScript::CommandIsPlayerInTaxi(int32 command)
{
	bool bResult;
	bResult = false;
	CollectParameters(&m_nIp, 1);
	CPlayerPed *pPed = (CPlayerPed *)CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->GetPlayerInfoForThisPlayerPed();
	if (pPed->InVehicle() && pPed->m_pMyVehicle &&
		(pPed->m_pMyVehicle->m_modelIndex == 226 || pPed->m_pMyVehicle->m_modelIndex == 183 ||
			pPed->m_pMyVehicle->m_modelIndex == -959 || pPed->m_pMyVehicle->m_modelIndex == -937))
		bResult = true;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 1D1 LOAD_SPECIAL_MODEL
int32
CRunningScript::CommandLoadSpecialModel(int32 command)
{
	CollectParameters(&m_nIp, 1);
	char *name = GetTextParam();
	for (uint8 i = 0; name[i]; i++) {
		if (name[i] >= 'A' && name[i] <= 'Z')
			name[i] += 'a' - 'A';
	}
	if (m_bIsMissionScript)
		CStreaming::RequestSpecialModel(ScriptParams[0], name, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED);
	else
		CStreaming::RequestSpecialModel(
			ScriptParams[0], name, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_AMBIENT_SCRIPT_OWNED);
	return 0;
}

// 1FB SET_PLAYER_NEVER_GETS_TIRED
int32
CRunningScript::CommandSetPlayerNeverGetsTired(int32 command)
{
	CPlayerInfo *pPlayer;
	CollectParameters(&m_nIp, 2);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPlayer->m_bInfiniteSprint = true;
	else
		pPlayer->m_bInfiniteSprint = false;
	return 0;
}

// 1FC SET_PLAYER_FAST_RELOAD
int32
CRunningScript::CommandSetPlayerFastReload(int32 command)
{
	CPlayerInfo *pPlayer;
	CollectParameters(&m_nIp, 2);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPlayer->m_bFastReload = true;
	else
		pPlayer->m_bFastReload = false;
	return 0;
}

// 24A SET_EVERYONE_IGNORE_PLAYER
int32
CRunningScript::CommandSetEveryoneIgnorePlayer(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPlayerInfo *pPlayer = GetPlayerInfo(ScriptParams[0]);
	if (ScriptParams[1]) {
		pPlayer->m_pPed->m_Wanted.m_bIgnoredByEveryone = true;
		CWorld::StopAllLawEnforcersInTheirTracks();
	} else {
		pPlayer->m_pPed->m_Wanted.m_bIgnoredByEveryone = false;
	}
	return 0;
}

// 24F SET_WANTED_MULTIPLIER
int32
CRunningScript::CommandSetWantedMultiplier(int32 command)
{
	CollectParameters(&m_nIp, 1);
	FindPlayerPed()->m_Wanted.m_fCrimeSensitivity = GET_FLOAT_PARAM(0);
	return 0;
}

// 260 ACTIVATE_SAVE_MENU
int32
CRunningScript::CommandActivateSaveMenu(int32 command)
{
	if (FindPlayerPed() && !FindPlayerPed()->InVehicle()) {
		CStats::SafeHouseVisits++;
		gbOpenSaveMenu = true;
		FindPlayerPed()->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		FindPlayerPed()->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
	}
	return 0;
}

// 261 HAS_SAVE_GAME_FINISHED
int32
CRunningScript::CommandHasSaveGameFinished(int32 command)
{
	bool bResult;
	if (cMenu::Instance()->IsActive() || gbOpenSaveMenu)
		bResult = false;
	else
		bResult = true;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 26E CAN_PLAYER_START_MISSION
int32
CRunningScript::CommandCanPlayerStartMission(int32 command)
{
	bool bResult;
	CollectParameters(&m_nIp, 1);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (((pPed->GetPedState() < 4 || pPed->GetPedState() >= 40 || pPed->GetPedState() == 36) &&
			(pPed->GetPedState() < 43 || pPed->GetPedState() >= 49) &&
			(pPed->GetPedState() < 52 || pPed->GetPedState() >= 66) && !pPed->bIsInTheAir && !pPed->bIsLanding &&
			pPed->m_fHealth > 0.0f) ||
		pPed->GetPedState() == PED_DRIVING)
		bResult = true;
	else
		bResult = false;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 26F MAKE_PLAYER_SAFE_FOR_CUTSCENE
int32
CRunningScript::CommandMakePlayerSafeForCutscene(int32 command)
{
	CPlayerInfo *pPlayer;
	CollectParameters(&m_nIp, 1);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	CPad::GetPad(ScriptParams[0])->SetDisablePlayerControls(0x80);
	pPlayer->MakePlayerSafe(true);
	CCutsceneMgr::Instance()->StartCutsceneProcessing();
	return 0;
}

// 277 SET_DRUNK_INPUT_DELAY
int32
CRunningScript::CommandSetDrunkInputDelay(int32 command)
{
	CollectParameters(&m_nIp, 2);
	GetPlayerInfo(ScriptParams[0]);
	CPad::GetPad(0)->SetDrunkInputDelay(ScriptParams[1]);
	return 0;
}

// 281 BLOW_UP_RC_BUGGY
int32
CRunningScript::CommandBlowUpRcBuggy(int32 command)
{
	CWorld::Players[CWorld::PlayerInFocus].BlowUpRCBuggy(true);
	return 0;
}

// 286 SET_GET_OUT_OF_JAIL_FREE
int32
CRunningScript::CommandSetGetOutOfJailFree(int32 command)
{
	CPlayerInfo *pPlayer;
	CollectParameters(&m_nIp, 2);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPlayer->m_bGetOutOfJailFree = true;
	else
		pPlayer->m_bGetOutOfJailFree = false;
	return 0;
}

// 287 SET_FREE_HEALTH_CARE
int32
CRunningScript::CommandSetFreeHealthCare(int32 command)
{
	CPlayerInfo *pPlayer;
	CollectParameters(&m_nIp, 2);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	if (ScriptParams[1] != 0)
		pPlayer->m_bGetOutOfHospitalFree = true;
	else
		pPlayer->m_bGetOutOfHospitalFree = false;
	return 0;
}

// 28B GET_AMMO_IN_PLAYER_WEAPON
int32
CRunningScript::CommandGetAmmoInPlayerWeapon(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 2);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	int32 weaponType = ScriptParams[1];
	ScriptParams[0] = 0;
	for (int32 i = 0; i < TOTAL_WEAPON_SLOTS; i++) {
		if (pPed->GetWeaponInSlot(i).m_eWeaponType == weaponType)
			ScriptParams[0] = pPed->GetWeaponInSlot(i).m_nAmmoTotal;
	}
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 2AB ENABLE_PLAYER_CONTROL_CAMERA
int32
CRunningScript::CommandEnablePlayerControlCamera(int32 command)
{
	CPad::GetPad(0)->SetEnablePlayerControls(1);
	return 0;
}

// 2BF GIVE_REMOTE_CONTROLLED_MODEL_TO_PLAYER
int32
CRunningScript::CommandGiveRemoteControlledModelToPlayer(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 6);
	GetPlayerInfo(ScriptParams[0]);
	x = GET_FLOAT_PARAM(1);
	y = GET_FLOAT_PARAM(2);
	z = GET_FLOAT_PARAM(3);
	z = GetGroundZ(x, y, z);
	CRemote::GivePlayerRemoteControlledCar(x, y, z, DEGTORAD(GET_FLOAT_PARAM(4)), ScriptParams[5]);
	return 0;
}

// 2CD GET_REMOTE_CONTROLLED_CAR
int32
CRunningScript::CommandGetRemoteControlledCar(int32 command)
{
	CPlayerInfo *pPlayer;
	CollectParameters(&m_nIp, 1);
	pPlayer = &CWorld::Players[ScriptParams[0]];
	if (pPlayer->m_pRemoteVehicle)
		ScriptParams[0] = CPools::GetVehiclePool()->GetIndex(pPlayer->m_pRemoteVehicle);
	else
		ScriptParams[0] = -1;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 2D1 SET_ENABLE_RC_DETONATE
int32
CRunningScript::CommandSetEnableRcDetonate(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CVehicle::bDisableRemoteDetonation = false;
	else
		CVehicle::bDisableRemoteDetonation = true;
	return 0;
}

// 2DE IS_PLAYER_IN_ANY_BOAT
int32
CRunningScript::CommandIsPlayerInAnyBoat(int32 command)
{
	bool bResult;
	CPlayerInfo *pPlayer;
	bResult = false;
	CollectParameters(&m_nIp, 1);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	if (pPlayer->m_pPed->InVehicle() && pPlayer->m_pPed->m_pMyVehicle)
		bResult = pPlayer->m_pPed->m_pMyVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BOAT;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2DF IS_PLAYER_IN_ANY_HELI
int32
CRunningScript::CommandIsPlayerInAnyHeli(int32 command)
{
	bool bResult;
	CPlayerInfo *pPlayer;
	bResult = false;
	CollectParameters(&m_nIp, 1);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	if (pPlayer->m_pPed->InVehicle() && pPlayer->m_pPed->m_pMyVehicle)
		bResult = pPlayer->m_pPed->m_pMyVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2E0 IS_PLAYER_IN_ANY_PLANE
int32
CRunningScript::CommandIsPlayerInAnyPlane(int32 command)
{
	bool bResult;
	CPlayerInfo *pPlayer;
	bResult = false;
	CollectParameters(&m_nIp, 1);
	pPlayer = GetPlayerInfo(ScriptParams[0]);
	if (pPlayer->m_pPed->InVehicle() && pPlayer->m_pPed->m_pMyVehicle)
		bResult = pPlayer->m_pPed->m_pMyVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2EC RESET_HAVOC_CAUSED_BY_PLAYER
int32
CRunningScript::CommandResetHavocCausedByPlayer(int32 command)
{
	CPlayerInfo *pPlayerInfo;
	CollectParameters(&m_nIp, 1);
	pPlayerInfo = GetPlayerInfo(ScriptParams[0]);
	pPlayerInfo->m_nHavocLevel = 0;
	return 0;
}

// 2ED GET_HAVOC_CAUSED_BY_PLAYER
int32
CRunningScript::CommandGetHavocCausedByPlayer(int32 command)
{
	CPlayerInfo *pPlayerInfo;
	CollectParameters(&m_nIp, 1);
	pPlayerInfo = GetPlayerInfo(ScriptParams[0]);
	ScriptParams[0] = pPlayerInfo->m_nHavocLevel;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 2F1 IS_PLAYER_IN_FLYING_VEHICLE
int32
CRunningScript::CommandIsPlayerInFlyingVehicle(int32 command)
{
	CPlayerInfo *pPlayerInfo;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	pPlayerInfo = GetPlayerInfo(ScriptParams[0]);
	bResult = pPlayerInfo->m_pPed->InVehicle() && pPlayerInfo->m_pPed->m_pMyVehicle &&
		(pPlayerInfo->m_pPed->m_pMyVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE ||
			pPlayerInfo->m_pPed->m_pMyVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI);
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2F7 SET_ENABLE_RC_DETONATE_ON_CONTACT
int32
CRunningScript::CommandSetEnableRcDetonateOnContact(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CVehicle::bDisableRemoteDetonationOnContact = false;
	else
		CVehicle::bDisableRemoteDetonationOnContact = true;
	return 0;
}

// 2FC REMOVE_RC_BUGGY
int32
CRunningScript::CommandRemoveRcBuggy(int32 command)
{
	CWorld::Players[CWorld::PlayerInFocus].BlowUpRCBuggy(false);
	return 0;
}

// 2FD HAS_PHOTOGRAPH_BEEN_TAKEN
int32
CRunningScript::CommandHasPhotographBeenTaken(int32 command)
{
	bool bResult;
	bResult = false;
	if (CWeapon::bPhotographHasBeenTaken) {
		CWeapon::bPhotographHasBeenTaken = false;
		bResult = true;
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 302 SET_PLAYER_MOOD
int32
CRunningScript::CommandSetPlayerMood(int32 command)
{
	CollectParameters(&m_nIp, 3);
	GetPlayerInfo(ScriptParams[0]);
	DMAudio.SetPlayersMood(ScriptParams[1], ScriptParams[2]);
	return 0;
}

// 318 IS_PLAYER_WEARING
int32
CRunningScript::CommandIsPlayerWearing(int32 command)
{
	CPlayerInfo *pPlayerInfo;
	CollectParameters(&m_nIp, 1);
	char *model = GetTextParam();
	for (uint8 i = 0; model[i]; i++) {
		if (model[i] >= 'A' && model[i] <= 'Z')
			model[i] += 'a' - 'A';
	}
	pPlayerInfo = GetPlayerInfo(ScriptParams[0]);
	CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(pPlayerInfo->m_pPed->GetModelIndex());
	UpdateCompareFlag(CKeyGen::GetUppercaseKey(model) == pModelInfo->m_nameKey);
	return 0;
}

// 319 SET_PLAYER_CAN_DO_DRIVE_BY
int32
CRunningScript::CommandSetPlayerCanDoDriveBy(int32 command)
{
	CPlayerInfo *pPlayerInfo;
	CollectParameters(&m_nIp, 2);
	pPlayerInfo = GetPlayerInfo(ScriptParams[1]) /* original bug: the wrong parameter */;
	if (ScriptParams[1] != 0)
		pPlayerInfo->m_bDriveByAllowed = true;
	else
		pPlayerInfo->m_bDriveByAllowed = false;
	return 0;
}

// 330 SET_PLAYER_DRUNKENNESS
int32
CRunningScript::CommandSetPlayerDrunkenness(int32 command)
{
	CPlayerInfo *pPlayerInfo;
	CollectParameters(&m_nIp, 2);
	pPlayerInfo = GetPlayerInfo(ScriptParams[0]);
	pPlayerInfo->m_pPed->m_nDrunkenness = ScriptParams[1];
	pPlayerInfo->m_pPed->m_nFadeDrunkenness = 0;
	if (pPlayerInfo->m_pPed->m_nDrunkenness == 0) {
		CCamera *pCamera = &TheCamera;
		pCamera->m_mblur.ClearDrunkBlur();
	}
	return 0;
}

// 33E SET_UP_TAXI_SHORTCUT
int32
CRunningScript::CommandSetUpTaxiShortcut(int32 command)
{
	CollectParameters(&m_nIp, 8);
	float x1 = GET_FLOAT_PARAM(0);
	float y1 = GET_FLOAT_PARAM(1);
	float z1 = GET_FLOAT_PARAM(2);
	float a = GET_FLOAT_PARAM(3);
	float x2 = GET_FLOAT_PARAM(4);
	float y2 = GET_FLOAT_PARAM(5);
	float z2 = GET_FLOAT_PARAM(6);
	float b = GET_FLOAT_PARAM(7);
	CGameLogic::SetUpShortCut(CVector(x1, y1, z1), a, CVector(x2, y2, z2), b);
	return 0;
}

// 33F CLEAR_TAXI_SHORTCUT
int32
CRunningScript::CommandClearTaxiShortcut(int32 command)
{
	CGameLogic::ClearShortCut();
	CGameLogic::RemoveShortCutDropOffPointForMission();
	return 0;
}

// 340 INCREASE_PLAYER_MAX_HEALTH
int32
CRunningScript::CommandIncreasePlayerMaxHealth(int32 command)
{
	CPlayerInfo *pPlayerInfo;
	CollectParameters(&m_nIp, 2);
	pPlayerInfo = GetPlayerInfo(ScriptParams[0]);
	pPlayerInfo->m_nMaxHealth += ScriptParams[1];
	pPlayerInfo->m_pPed->m_fHealth = pPlayerInfo->m_nMaxHealth;
	CHud::Instance()->SetItemToFlash(ITEM_HEALTH);
	return 0;
}

// 341 INCREASE_PLAYER_MAX_ARMOUR
int32
CRunningScript::CommandIncreasePlayerMaxArmour(int32 command)
{
	CPlayerInfo *pPlayerInfo;
	CollectParameters(&m_nIp, 2);
	pPlayerInfo = GetPlayerInfo(ScriptParams[0]);
	pPlayerInfo->m_nMaxArmour += ScriptParams[1];
	pPlayerInfo->m_pPed->m_fArmour = pPlayerInfo->m_nMaxArmour;
	CHud::Instance()->SetItemToFlash(ITEM_ARMOUR);
	return 0;
}

// 354 WANTED_STARS_ARE_FLASHING
int32
CRunningScript::CommandWantedStarsAreFlashing(int32 command)
{
	CPlayerInfo *pPlayerInfo;
	pPlayerInfo = &CWorld::Players[CWorld::PlayerInFocus];
	UpdateCompareFlag(
		(pPlayerInfo->m_pPed->m_Wanted.m_nMinWantedLevel - pPlayerInfo->m_pPed->m_Wanted.m_nWantedLevel > 0) != false);
	return 0;
}

// 357 SET_PLAYER_IS_IN_STADIUM
int32
CRunningScript::CommandSetPlayerIsInStadium(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CTheScripts::bPlayerIsInTheStadium = true;
	else
		CTheScripts::bPlayerIsInTheStadium = false;
	return 0;
}

// 35B IS_PLAYER_IN_INFO_ZONE
int32
CRunningScript::CommandIsPlayerInInfoZone(int32 command)
{
	CVector pos;
	CPlayerInfo *pPlayerInfo;
	CollectParameters(&m_nIp, 1);
	pPlayerInfo = GetPlayerInfo(ScriptParams[0]);
	char *key = GetTextParam();
	uint64 name = 0;
	strcpy((char *)&name, key);
	pos = pPlayerInfo->GetPos();
	CZone *infoZone = gpTheZones->FindInformationZoneForPosition(&pos);
	bool bResult = true;
	if (*(uint64 *)infoZone->name != name)
		bResult = false;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 363 SET_SHORTCUT_PICKUP_POINT
int32
CRunningScript::CommandSetShortcutPickupPoint(int32 command)
{
	CollectParameters(&m_nIp, 4);
	float x = GET_FLOAT_PARAM(0);
	float y = GET_FLOAT_PARAM(1);
	float z = GET_FLOAT_PARAM(2);
	CGameLogic::AddShortCutPointAfterDeath(CVector(x, y, z), GET_FLOAT_PARAM(3));
	return 0;
}

// 364 SET_SHORTCUT_DROPOFF_POINT_FOR_MISSION
int32
CRunningScript::CommandSetShortcutDropoffPointForMission(int32 command)
{
	CollectParameters(&m_nIp, 4);
	float x = GET_FLOAT_PARAM(0);
	float y = GET_FLOAT_PARAM(1);
	float z = GET_FLOAT_PARAM(2);
	CGameLogic::AddShortCutDropOffPointForMission(CVector(x, y, z), GET_FLOAT_PARAM(3));
	return 0;
}

// 36B IS_PLAYER_IN_SHORTCUT_TAXI
int32
CRunningScript::CommandIsPlayerInShortcutTaxi(int32 command)
{
	CPlayerInfo *pPlayerInfo;
	int32 bResult;
	CollectParameters(&m_nIp, 1);
	pPlayerInfo = GetPlayerInfo(ScriptParams[0]);
	bResult = pPlayerInfo->m_pPed->InVehicle() && pPlayerInfo->m_pPed->m_pMyVehicle &&
		pPlayerInfo->m_pPed->m_pMyVehicle == CGameLogic::pShortCutTaxi;
	UpdateCompareFlag(bResult);
	return 0;
}

// 394 SET_RC_HELI_HEIGHT_LIMIT
int32
CRunningScript::CommandSetRcHeliHeightLimit(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CVehicle::rcHeliHeightLimit = GET_FLOAT_PARAM(0);
	return 0;
}

// 39C IS_PLAYER_USING_1ST_PERSON_WEAPON
int32
CRunningScript::CommandIsPlayerUsing1stPersonWeapon(int32 command)
{
	int32 bResult;
	CollectParameters(&m_nIp, 1);
	GetPlayerInfo(ScriptParams[0]);
	bResult = TheCamera.Using1stPersonWeaponMode();
	UpdateCompareFlag(bResult);
	return 0;
}

// 3A7 GIVE_REMOTE_CONTROL_OF_CAR_TO_PLAYER
int32
CRunningScript::CommandGiveRemoteControlOfCarToPlayer(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 2);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->SetStatus(STATUS_PLAYER_REMOTE);
	CVehicle::bDisableRemoteDetonation = true;
	CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle = pVehicle;
	if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle)
		CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle->RegisterReference(
			(CEntity **)&CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle);
	int32 appearance = CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle->GetVehicleAppearance();
	if (appearance == VEHICLE_APPEARANCE_PLANE || appearance == VEHICLE_APPEARANCE_HELI) {
		if (ScriptParams[1] != 0)
			TheCamera.TakeControl(pVehicle, CCam::MODE_CAM_ON_A_STRING, INTERPOLATION, CAMCONTROL_SCRIPT);
		else
			TheCamera.TakeControl(pVehicle, CCam::MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_SCRIPT);
		TheCamera.SetZoomValueCamStringScript(0);
	} else {
		if (ScriptParams[1] != 0)
			TheCamera.TakeControl(pVehicle, CCam::MODE_1STPERSON, INTERPOLATION, CAMCONTROL_SCRIPT);
		else
			TheCamera.TakeControl(pVehicle, CCam::MODE_1STPERSON, JUMP_CUT, CAMCONTROL_SCRIPT);
		((CAutomobile *)pVehicle)->Damage.unk_4 |= 1;
	}
	if (m_bIsMissionScript)
		CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CAR, this, false);
	if (FindPlayerVehicle())
		FindPlayerVehicle()->SetCanBeDamaged(false);
	return 0;
}

// 3A8 TAKE_REMOTE_CONTROL_FROM_PLAYER
int32
CRunningScript::CommandTakeRemoteControlFromPlayer(int32 command)
{
	if (FindPlayerVehicle())
		FindPlayerVehicle()->SetCanBeDamaged(true);
	CRemote::TakeRemoteControlledCarFromPlayer(false);
	CWorld::Players[CWorld::PlayerInFocus].m_bFadeAfterRemoteCar = false;
	CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle = nil;
	TheCamera.Restore();
	return 0;
}

// 3BD SET_CAMERA_FLAG_FC
// name: Sanny Builder library
int32
CRunningScript::CommandFreezePedZoomSwitch(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		TheCamera.m_bPedZoomSwitchFrozen = true;
	else
		TheCamera.m_bPedZoomSwitchFrozen = false;
	return 0;
}

// 3C0 IS_PLAYER_CONTROL_OFF
// Sanny Builder library: IS_PLAYER_MADE_SAFE
int32
CRunningScript::CommandIsPlayerControlOff(int32 command)
{
	int32 bResult;
	bResult = CPad::GetPad(0)->DisablePlayerControls & PLAYERCONTROL_PLAYERINFO;
	UpdateCompareFlag(bResult);
	return 0;
}

// 3CE IS_SHORTCUT_TAXI_ACTIVE
// name: Sanny Builder library
int32
CRunningScript::CommandDoesShortcutTaxiExist(int32 command)
{
	UpdateCompareFlag(CGameLogic::pShortCutTaxi != nil);
	return 0;
}

// 3D9 SET_CRUSHED_CAR_REWARD
// Sanny Builder library: SET_CRUSHER_REWARD_MULTIPLIER
int32
CRunningScript::CommandSetCrushedCarReward(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CGarages::CrushedCarReward = ScriptParams[0];
	return 0;
}

// 3E9 SET_PAD_VALUES_B4_B8
// name: Sanny Builder library
int32
CRunningScript::CommandSetPadSticksSensitivity(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPad::GetPad(0)->m_fLeftStickMultiplier = GET_FLOAT_PARAM(0);
	CPad::GetPad(0)->m_fRightStickMultiplier = GET_FLOAT_PARAM(1);
	return 0;
}

// 3F8 STORE_PLAYER_OUTFIT
int32
CRunningScript::CommandStorePlayerOutfit(int32 command)
{
	char *outfit = GetTextParam();
	for (int32 i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
		CGameLogic::mStoredPlayerOutfit[i] = outfit[i];
	return 0;
}

// 3FA SET_PLAYER_AMMO_IN_CLIP
// Sanny Builder library: SET_PLAYER_CURRENT_WEAPON_AMMO_IN_CLIP
int32
CRunningScript::CommandSetPlayerAmmoInClip(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CWeapon *weapon = FindPlayerPed()->GetWeapon();
	if (weapon && ScriptParams[0] != 0)
		weapon->m_nAmmoInClip = ScriptParams[0];
	return 0;
}

// 400 GET_PLAYER_STORED_WEAPON
int32
CRunningScript::CommandGetPlayerStoredWeapon(int32 command)
{
	CollectParameters(&m_nIp, 1);
	ScriptParams[0] = GetPlayerInfo(ScriptParams[0])->m_pPed->m_storedWeapon;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 40B FREEZE_PLAYER_GROUP
// Sanny Builder library: SET_AFFILATED_PED_UNABLE_TO_TURN_FLAG
int32
CRunningScript::CommandFreezePlayerGroup(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPlayerPed *player = (CPlayerPed *)CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (player->IsPlayer()) {
		for (int32 i = 0; i < CPools::GetPedPool()->GetSize(); i++) {
			CPed *ped = CPools::GetPedPool()->GetSlot(i);
			if (ped && IsPedPointerValid(ped) &&
				(ped->m_leader == player ||
					(ped->m_pedInObjective == player && ped->GetObjective() == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION))) {
				if (ScriptParams[1] != 0)
					ped->bIsFrozen = true;
				else {
					ped->bIsFrozen = false;
					if (!CColStore::HasCollisionLoaded(ped->GetPosition())) {
						ped->bWaitsForCollision = false;
						ped->WaitForCollision();
					}
				}
			}
		}
	}
	return 0;
}

// 481 SET_PLAYER_UNK_CC8_52
// name: Sanny Builder library
int32
CRunningScript::CommandSetPlayerDrivebyMode(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPlayerPed *pPed = (CPlayerPed *)CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->GetPlayerInfoForThisPlayerPed()->m_pPed->bDriveByAimsAhead = ScriptParams[1] != 0;
	return 0;
}

// 4BD SET_PLAYER_IS_IN_INTERIOR: the player stays at this place of the map
// Sanny Builder library: DONT_UPDATE_PLAYER_POSITION_ON_FRONTEND_MAP
int32
CRunningScript::CommandSetPlayerIsInInterior(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0]) {
		CRadar::Instance()->m_entrance = CVector(FindPlayerCentreOfWorld_NoSniperShift());
		CRadar::Instance()->SetInteriorBlips(0.0f);
	} else
		CRadar::Instance()->m_entrance = CVector(0.0f, 0.0f, 0.0f);
	return 0;
}

// 4D4 SET_PLAYER_FIREPROOF
// name: Sanny Builder library
int32
CRunningScript::CommandMakePlayerFireProof(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CWorld::Players[CWorld::PlayerInFocus].m_bFireproof = ScriptParams[0] != 0;
	return 0;
}

// 4D5 CALL_3AE8F8
// name: Sanny Builder library
int32
CRunningScript::CommandSetDataForCurrentSaveSlot(int32 command)
{
	CollectParameters(&m_nIp, 5);
	float x = GET_FLOAT_PARAM(0);
	float y = GET_FLOAT_PARAM(1);
	float z = GET_FLOAT_PARAM(2);
	bool flag = ScriptParams[3] != 0;
	int32 value = ScriptParams[4];
	unk_3AE8F8(CVector(x, y, z), flag, value);
	return 0;
}

// 4D6 SET_PLAYER_FREE_AIM: name ours: the camera behind the shoulder
// name: Sanny Builder library
int32
CRunningScript::CommandSetPlayerForceFreeAiming(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPlayerPed *pPed = (CPlayerPed *)CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPlayerInfo *pPlayer = pPed->GetPlayerInfoForThisPlayerPed();
	if (ScriptParams[1]) {
		pPlayer->m_pPed->bForcedFreeAim = true;
		if (!pPlayer->m_pPed->SetFirstPersonWeaponMode()) {
			pPlayer->m_pPed->StartFreeAim();
			TheCamera.SetNewPlayerWeaponMode(11, 0, 0);
		}
	} else {
		pPlayer->m_pPed->bForcedFreeAim = false;
		pPlayer->m_pPed->StopFreeAim();
	}
	return 0;
}

// 4DF IS_PLAYER_AIMING_SNIPER_RIFLE
// Sanny Builder library: IS_CHAR_HOLDING_SNIPER
int32
CRunningScript::CommandIsPlayerAimingSniperRifle(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPlayerPed *pPed = (CPlayerPed *)CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->GetPlayerInfoForThisPlayerPed();
	bool bResult = false;
	if (TheCamera.PlayerWeaponMode.Mode == 7) {
		if (pPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE ||
			pPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_LASERSCOPE)
			bResult = true;
	}
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 4F0 SET_PLAYER_CAN_BE_DAMAGED: the proofs and the flag that belongs to them
// name: Sanny Builder library
int32
CRunningScript::CommandSetCharCanBeDamagedFlag(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPlayerPed *pPed = (CPlayerPed *)CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] == 0) {
		uint8 bCanBeDamaged = ScriptParams[1];
		pPed->m_bCanBeDamaged = bCanBeDamaged;
		pPed->bOnlyDamagedByPlayer = true;
		pPed->bBulletProof = true;
		pPed->bFireProof = true;
		pPed->bExplosionProof = true;
		pPed->bCollisionProof = true;
		pPed->bMeleeProof = true;
	} else {
		uint8 bCanBeDamaged = ScriptParams[1];
		pPed->m_bCanBeDamaged = bCanBeDamaged;
		pPed->bOnlyDamagedByPlayer = false;
		pPed->bBulletProof = false;
		pPed->bFireProof = false;
		pPed->bExplosionProof = false;
		pPed->bCollisionProof = false;
		pPed->bMeleeProof = false;
	}
	return 0;
}

// 509 SET_RADAR_INTERIOR_ORIGIN
int32
CRunningScript::CommandSetRadarInteriorOrigin(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 3);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	CRadar::Instance()->m_interiorOrigin = CVector(x, y, z);
	return 0;
}

// 52F RESTORE_PLAYER_WEAPONS
// name: Sanny Builder library
int32
CRunningScript::CommandReturnPlayerWeapons(int32 command)
{
	CTheScripts::RestoreWeaponsAfterDeath();
	return 0;
}

// 54E GET_VALUE_740C08
// name: Sanny Builder library
int32
CRunningScript::CommandGetNumberOfWeaponsToReturnToPlayer(int32 command)
{
	ScriptParams[0] = gUnk740C08;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 532 SET_PLAYER_UNK164
// name: Sanny Builder library
int32
CRunningScript::CommandPlayerInfiniteOxygenFlag(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CPlayerPed *pPed = (CPlayerPed *)CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPlayerInfo *pPlayer = pPed->GetPlayerInfoForThisPlayerPed();
	if (ScriptParams[1])
		pPlayer->m_bInfiniteOxygen = true;
	else
		pPlayer->m_bInfiniteOxygen = false;
	return 0;
}

// 548 SET_RADAR_ENTRANCE
int32
CRunningScript::CommandSetRadarEntrance(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 3);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	CRadar::Instance()->m_entrance = CVector(x, y, z);
	return 0;
}

// 549 KEEP_BLIPS_NEAR_PLAYER: name ours: marks the blips that are nearer than a distance
// Sanny Builder library: SET_RADAR_BLIP_BY_RANGE
int32
CRunningScript::CommandKeepBlipsNearPlayer(int32 command)
{
	float range;
	CollectParameters(&m_nIp, 1);
	range = GET_FLOAT_PARAM(0);
	CRadar::Instance()->SetInteriorBlips(range);
	return 0;
}

// 54F CLEAR_PHOTOGRAPH_TAKEN
// name: Sanny Builder library
int32
CRunningScript::CommandSetPhotographHasNotBeenTaken(int32 command)
{
	CWeapon::bPhotographHasBeenTaken = false;
	return 0;
}
