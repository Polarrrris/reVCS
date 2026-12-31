// CGameLogic, names as in Vice City
#pragma once
#include "vector.h"
class CAutomobile;
class CPlayerPed;
enum { NUM_SHORTCUT_START_POINTS = 16 }; // ok
class CGameLogic {
public:
	enum {
		SHORTCUT_NONE = 0,
		SHORTCUT_INIT,
		SHORTCUT_IDLE,
		SHORTCUT_GETTING_IN,
		SHORTCUT_TRANSITION,
		SHORTCUT_ARRIVING,
		SHORTCUT_GETTING_OUT
	};

	static void InitAtStartOfGame();
	static void PassTime(uint32 time);
	static void SortOutStreamingAndMemory(const CVector &pos);
	static void Update();
	static void RestorePlayerStuffDuringResurrection(CPlayerPed *pPlayerPed, CVector pos, float angle);
	// 24d350, new, name ours
	static void RestoreNetworkPlayerDuringResurrection(CPlayerPed *pPlayerPed, CVector pos, float angle);

	static void ClearShortCut();
	static void SetUpShortCut(CVector, float, CVector, float);
	static void AbandonShortCutIfTaxiHasBeenMessedWith();
	static void AbandonShortCutIfPlayerMilesAway();
	static void UpdateShortCut();
	static void AddShortCutPointAfterDeath(CVector, float);
	static void AddShortCutDropOffPointForMission(CVector, float);
	static void RemoveShortCutDropOffPointForMission();
	static void AfterDeathArrestSetUpShortCutTaxi();

	static char mStoredPlayerOutfit[8];
	static uint8 ActivePlayers;
	static uint8 ShortCutState;
	static CAutomobile *pShortCutTaxi;
	static int32 NumAfterDeathStartPoints;
	static CVector ShortCutStart;
	static float ShortCutStartOrientation;
	static CVector ShortCutDestination;
	static float ShortCutDestinationOrientation;
	static uint32 ShortCutTimer;
	static CVector AfterDeathStartPoints[NUM_SHORTCUT_START_POINTS];
	static float AfterDeathStartPointOrientation[NUM_SHORTCUT_START_POINTS];
	static CVector ShortCutDropOffForMission;
	static float ShortCutDropOffOrientationForMission;
	static bool MissionDropOffReadyToBeUsed;
};
extern char gPlayerModelName[]; // 0x487408 "plr", name ours: the clothes of the player
