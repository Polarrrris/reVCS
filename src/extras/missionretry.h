// MissionRetry.cpp: after a mission has failed the player can go back to its beginning
#pragma once
#include "types.h"
#define RETRY_PAGE "MISSION_RETRY_PAGE"
#define RETRY_FILE "/mission.retry" // on the card, outside of the directory of the game
void SaveBeforeMission(int32 mission); // the script MAIN starts a mission
void ProcessMissionRetry(); // in every tick of the game, after CGameLogic::Update
void RetryMission(); // the player has chosen it in the menu
bool IsRetryLoading(); // the save that is being loaded is that of a mission: no messages about the card
