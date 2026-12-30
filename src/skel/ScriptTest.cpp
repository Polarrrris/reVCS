// Runs a test script for the commands that no mission reaches. LCS_SCRIPT=FILE.ts (made by asm.py of the scripts
// group), started by a line "N script" in the file of LCS_TEST. The script stands in the place of a mission and is run
// from here, command by command, not by the game; the log gets one line for each:
//   TS number place command cond result | changed local variables    (WAIT waits as in the game).
//   LCS_SCRIPT_SKIP=5,17,.. leaves out commands by their number
#include "skel.h"
#include "script.h"
#include "timer.h"
#include "ped.h"
#include "pools.h"
typedef struct _IO_FILE FILE;
extern "C" {
FILE *fopen(const char *, const char *);
size_t fread(void *, size_t, size_t, FILE *);
int fclose(FILE *);
int atoi(const char *);
}
#include <string.h>
enum { MAX_COMMANDS = 2000, NUM_SHOWN = 90, NEVER = 0x7FFFFFFF };
static uint16 gLengths[MAX_COMMANDS];
static uint32 gNum, gNext, gPlace, gWake;
static bool gSkip[MAX_COMMANDS];
static CRunningScript *gScript;

// the first parameter of the command at ip
static int32
ScriptParamsBefore(uint32 ip)
{
	uint32 place = ip + 2;
	gScript->CollectParameters(&place, 1);
	return ScriptParams[0];
}

void
ScriptTestStart()
{
	const char *name = getenv(GAME_ENV "SCRIPT");
	FILE *f = name ? fopen(name, "rb") : nil;
	char magic[4];
	if (f == nil || fread(magic, 1, 4, f) != 4 || strncmp(magic, "TS01", 4) != 0 || fread(&gNum, 4, 1, f) != 1 ||
		gNum > MAX_COMMANDS || fread(gLengths, 2, gNum, f) != gNum) {
		printf("TS no script %s\n", name ? name : "(LCS_SCRIPT)");
		if (f)
			fclose(f);
		return;
	}
	if (CTheScripts::bAlreadyRunningAMissionScript) {
		printf("TS a mission is running\n");
		fclose(f);
		return;
	}
	uint32 size = 0;
	for (uint32 i = 0; i < gNum; i++)
		size += gLengths[i];
	if (size > CTheScripts::LargestMissionScriptSize ||
		fread(&CTheScripts::ScriptSpace[CTheScripts::MainScriptSize], 1, size, f) != size) {
		printf("TS %u bytes: too long or not complete\n", size);
		fclose(f);
		return;
	}
	fclose(f);
	for (const char *s = getenv(GAME_ENV "SCRIPT_SKIP"); s && *s; s = strchr(s, ',') ? strchr(s, ',') + 1 : nil)
		if ((uint32)atoi(s) < MAX_COMMANDS)
			gSkip[atoi(s)] = true;
	gScript = CTheScripts::StartNewScript(CTheScripts::MainScriptSize);
	gScript->m_nWakeTime = NEVER; // the game leaves it alone
	gNext = gPlace = gWake = 0;
	CTheScripts::bAlreadyRunningAMissionScript = true; // nothing else may use the place
	printf("TS picture %u: %u commands, %u bytes at %u\n", gNumPictures, gNum, size, CTheScripts::MainScriptSize);
}

void
ScriptTestPicture()
{
	if (gScript == nil || CTimer::GetTimeInMilliseconds() < gWake)
		return;
	CRunningScript *current = CTheScripts::pCurrent;
	CTheScripts::pCurrent = gScript;
	gScript->m_nWakeTime = 0;
	while (gNext < gNum) {
		uint32 n = gNext++, ip = CTheScripts::MainScriptSize + gPlace;
		int32 command = *(uint16 *)&CTheScripts::ScriptSpace[ip] & 0x7FFF;
		gPlace += gLengths[n];
		if (gSkip[n]) {
			printf("TS %u %u %03X left out\n", n, ip, command);
			continue;
		}
		int32 before[NUM_SHOWN];
		memcpy(before, gScript->m_anLocalVariables, sizeof(before));
		gScript->m_nIp = ip;
		gScript->m_bCondResult = 9;
		gScript->m_nAndOrState = 0;
		printf("TS %u %u %03X ..\n", n, ip, command);
		fflush(stdout);
		int32 result = gScript->ProcessOneCommand();
		if (command == 0x23) {
			gScript = nil;
			CTheScripts::bAlreadyRunningAMissionScript = false;
			printf("TS end\n");
			break;
		}
		printf("TS %u %u %03X cond %d result %d", n, ip, command, gScript->m_bCondResult, result);
		if (gScript->m_nIp != CTheScripts::MainScriptSize + gPlace)
			printf(" WRONG PLACE %+d", (int32)(gScript->m_nIp - CTheScripts::MainScriptSize - gPlace));
		for (int32 i = 0; i < NUM_SHOWN; i++)
			if (before[i] != gScript->m_anLocalVariables[i])
				printf(" | L%d %d %g", i, gScript->m_anLocalVariables[i], *(float *)&gScript->m_anLocalVariables[i]);
		if (command == 0x43) { // GET_CHAR_COORDINATES: what the person is doing
			CPed *ped = CPools::GetPedPool()->GetAt(ScriptParamsBefore(ip));
			if (ped)
				printf(
					" | state %d last %d objective %d move %d speed %g static %d waiting %d standing %d air %d landing %d timer %d look %d now %u",
					ped->GetPedState(), ped->m_nLastPedState, ped->GetObjective(), ped->GetMoveState(),
					ped->m_vecMoveSpeed.Magnitude(), (int)ped->bIsStatic, (int)ped->bIsStaticWaitingForCollision,
					(int)ped->bIsStanding, (int)ped->bIsInTheAir, (int)ped->bIsLanding, (int32)ped->m_nPedStateTimer,
					(int32)ped->m_lookTimer, CTimer::GetTimeInMilliseconds());
		}
		printf("\n");
		if (gScript->m_nWakeTime) {
			gWake = gScript->m_nWakeTime;
			break;
		}
	}
	if (gScript)
		gScript->m_nWakeTime = NEVER;
	CTheScripts::pCurrent = current;
	fflush(stdout);
}
