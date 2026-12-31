// Commands of the scripts: Multiplayer. See Script.cpp for the table
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "commands.h"
#include "netped.h"
#include "multiplayer.h"

extern int32 gUnk487414;

// 3C8 RETURN_FALSE_1569
// name: Sanny Builder library
int32
CRunningScript::CommandIsMultiplayerActive(int32 command)
{
	int32 bResult;
	bResult = false;
	UpdateCompareFlag(bResult);
	return 0;
}

// 3C9 RETURN_ZERO_3C9
// name: Sanny Builder library
int32
CRunningScript::CommandGetMultiplayerMode(int32 command)
{
	ScriptParams[0] = 0;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 3CA CLEAR_487414
// name: Sanny Builder library
int32
CRunningScript::CommandMultiplayerScriptDone(int32 command)
{
	gUnk487414 = 0;
	return 0;
}

// 3CB RETURN_FALSE_1572
// name: Sanny Builder library
int32
CRunningScript::CommandIsMultiplayerServer(int32 command)
{
	UpdateCompareFlag(cUnk48F520::Instance()->unk_31BC60() != false);
	return 0;
}

// 3CC RETURN_FALSE_1573
// name: Sanny Builder library
int32
CRunningScript::CommandIsMultiplayerTeamGame(int32 command)
{
	UpdateCompareFlag((gNetGame.m_flags >> 1) & 1);
	return 0;
}

// 3CD RETURN_ZERO_3CD
// name: Sanny Builder library
int32
CRunningScript::CommandGetMultiplayerTeamId(int32 command)
{
	ScriptParams[0] = 0;
	StoreParameters(&m_nIp, 1);
	return 0;
}
