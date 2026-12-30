// Commands of the scripts: Pager. See Script.cpp for the table
#include "commands.h"

// 472 ADD_PAGER_MESSAGE
int32
CRunningScript::CommandAddPagerMessage(int32 command)
{
	uint16 *text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 3);
	CUserDisplay::Pager.AddMessage(text, ScriptParams[0], ScriptParams[1], ScriptParams[2]);
	return 0;
}

// 473 ADD_PAGER_MESSAGE_WITH_NUMBER
int32
CRunningScript::CommandAddPagerMessageWithNumber(int32 command)
{
	uint16 *text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 4);
	CUserDisplay::Pager.AddMessageWithNumber(
		text, ScriptParams[0], -1, -1, -1, -1, -1, ScriptParams[1], ScriptParams[2], ScriptParams[3]);
	return 0;
}

// 474 IS_PAGER_ON
int32
CRunningScript::CommandIsPagerOn(int32 command)
{
	UpdateCompareFlag(CHud::Instance()->IsPagerOn() != false);
	return 0;
}

// 4E0 CLEAR_PAGER
int32
CRunningScript::CommandClearPager(int32 command)
{
	CUserDisplay::Pager.ClearMessages();
	return 0;
}
