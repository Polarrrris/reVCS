// Commands of the scripts: Timers. See Script.cpp for the table
#include "commands.h"

// AB DISPLAY_ONSCREEN_TIMER
int32
CRunningScript::CommandDisplayOnscreenTimer(int32 command)
{
	uint32 offset = (uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CUserDisplay::OnscnTimer.AddClock(offset, nil, true);
	else
		CUserDisplay::OnscnTimer.AddClock(offset, nil, false);
	return 0;
}

// AC CLEAR_ONSCREEN_TIMER
int32
CRunningScript::CommandClearOnscreenTimer(int32 command)
{
	uint32 offset = (uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
	CUserDisplay::OnscnTimer.ClearClock(offset);
	return 0;
}

// AD DISPLAY_ONSCREEN_COUNTER
int32
CRunningScript::CommandDisplayOnscreenCounter(int32 command)
{
	uint32 offset = (uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
	CollectParameters(&m_nIp, 1);
	CUserDisplay::OnscnTimer.AddCounter(offset, ScriptParams[0], nil, 0, -1, 0, 0);
	return 0;
}

// AE CLEAR_ONSCREEN_COUNTER
int32
CRunningScript::CommandClearOnscreenCounter(int32 command)
{
	uint32 offset = (uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
	CUserDisplay::OnscnTimer.ClearCounter(offset);
	return 0;
}

// 10E GET_GAME_TIMER
int32
CRunningScript::CommandGetGameTimer(int32 command)
{
	ScriptParams[0] = CTimer::GetTimeInMilliseconds();
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 22D FREEZE_ONSCREEN_TIMER
int32
CRunningScript::CommandFreezeOnscreenTimer(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CUserDisplay::OnscnTimer.m_bDisabled = true;
	else
		CUserDisplay::OnscnTimer.m_bDisabled = false;
	return 0;
}

// 24C DISPLAY_ONSCREEN_TIMER_WITH_STRING
int32
CRunningScript::CommandDisplayOnscreenTimerWithString(int32 command)
{
	uint32 var = (uint8 *)GetPointerToScriptVariable(&m_nIp, 2) - CTheScripts::ScriptSpace;
	CollectParameters(&m_nIp, 1);
	bool bCountDown = ScriptParams[0] != 0;
	CUserDisplay::OnscnTimer.AddClock(var, GetTextParam(), bCountDown);
	return 0;
}

// 24D DISPLAY_ONSCREEN_COUNTER_WITH_STRING
int32
CRunningScript::CommandDisplayOnscreenCounterWithString(int32 command)
{
	char onscreen_str[KEY_LENGTH_IN_SCRIPT]; // no longer used
	uint32 var = (uint8 *)GetPointerToScriptVariable(&m_nIp, 2) - CTheScripts::ScriptSpace;
	CollectParameters(&m_nIp, 1);
	CUserDisplay::OnscnTimer.AddCounter(var, ScriptParams[0], GetTextParam(), 0, -1, nil, 0);
	return 0;
}

// 3F7 CHANGE_COUNTER_PREFIX
// Sanny Builder library: CHANGE_ONSCREEN_COUNTER_PREFIX
int32
CRunningScript::CommandChangeCounterPrefix(int32 command)
{
	uint32 offset = (uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
	CollectParameters(&m_nIp, 1);
	CUserDisplay::OnscnTimer.ChangeCounterPrefix(offset, ScriptParams[0] != 0);
	return 0;
}

// 3F9 DISPLAY_ONSCREEN_COUNTER_WITH_STRING_2
// Sanny Builder library: DISPLAY_ONSCREEN_TIMER_WITH_NUMBER_AND_STRING
int32
CRunningScript::CommandDisplayOnscreenCounterWithString2(int32 command)
{
	uint32 offset = (uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
	CollectParameters(&m_nIp, 2);
	CUserDisplay::OnscnTimer.AddCounter(offset, ScriptParams[1], GetTextParam(), 0, ScriptParams[0], nil, 0);
	return 0;
}

// 3FF DISPLAY_ONSCREEN_COUNTER_WITH_2_STRINGS
// Sanny Builder library: DISPLAY_ONSCREEN_TIMER_WITH_NUMBER_AND_2_STRINGS
int32
CRunningScript::CommandDisplayOnscreenCounterWith2Strings(int32 command)
{
	uint32 offset = (uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
	CollectParameters(&m_nIp, 3);
	char *onscreen_str = GetTextParam();
	char *onscreen_str2 = GetTextParam();
	CUserDisplay::OnscnTimer.AddCounter(
		offset, ScriptParams[1], onscreen_str2, 0, ScriptParams[0], onscreen_str, ScriptParams[2]);
	return 0;
}

// 311 DISPLAY_NTH_ONSCREEN_COUNTER_WITH_STRING
int32
CRunningScript::CommandDisplayNthOnscreenCounterWithString(int32 command)
{
	char onscreen_str[KEY_LENGTH_IN_SCRIPT]; // no longer used
	uint32 var = (uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
	CollectParameters(&m_nIp, 2);
	CUserDisplay::OnscnTimer.AddCounter(var, ScriptParams[0], GetTextParam(), ScriptParams[1] - 1, -1, nil, 0);
	return 0;
}

//@@TODO
