// Member functions from the symbol table, return types as in Vice City (int32 where unknown)
#pragma once
#include "ped.h"
class CVehicle; class CRGBA;
enum { KILLFRENZY_NONE, KILLFRENZY_ONGOING, KILLFRENZY_PASSED, KILLFRENZY_FAILED };
enum { NUM_REGISTERED_KILLS = 310 };
class CDarkel { public:
	static int32 WeaponType;
	static uint16 Status;
	static int32 TimeOfFrenzyStart;
	static int32 TimeLimit;
	static bool bStandardSoundAndMessages;
	static int32 KillsNeeded;
	static int32 PreviousTime;
	static bool bProperKillFrenzy;
	static uint16 *pStartMessage;
	static int32 KillsTotal;		// new in LCS, name ours: "%d/%d" on the screen
	static int32 ModelToKill;
	static bool bNeedHeadShot;
	static int32 ModelToKill2;
	static int32 ModelToKill3;
	static int32 ModelToKill4;
	static int32 InterruptedWeaponType;
	static int32 AmmoInterruptedWeapon;
	static int32 InterruptedWeaponSelected;
	static int16 RegisteredKills[NUM_REGISTERED_KILLS];
	static void Init();
	static void Update();
	static void DrawMessages();
	static void DrawTimer(uint32, const CRGBA &);
	static uint16 ReadStatus();
	static bool FrenzyOnGoing();
	static void ResetOnPlayerDeath();
	static void RegisterKillByPlayer(CPed *, eWeaponType, bool = false);
	static void RegisterKillNotByPlayer(CPed *, eWeaponType);
	static void RegisterCarBlownUpByPlayer(CVehicle *);
	static void StartFrenzy(eWeaponType, int32, uint16, int32, uint16 *, int32, int32, int32, bool, bool);
	static void StartFrenzy(eWeaponType weaponType, int32 time);	// 0x2AA180, new in VCS
	static void ResetModelsKilledByPlayer();
	static int16 QueryModelsKilledByPlayer(int32);
	static uint8 CalcFade(uint32, uint32, uint32);
	static void DealWithWeaponChangeAtEndOfFrenzy();
};
