// Commands of the scripts: Multiplayer. See Script.cpp for the table
#include "commands.h"
#include "netped.h"

int32 gUnk487414 = 0; // 0x487414, name ours

// Name ours: what is left of a class of the multiplayer game, both functions return nothing useful
class cUnk48F520 : public base::cSingleton<cUnk48F520> {
public: // pointer at 0x48F520, CreateInstance 0x471860
	int32 unk_C;
	cUnk48F520() { unk_C = -1; }
	bool unk_31BC60(); // 0x31BC60, always false
};
#ifndef LCS_PC // the PC program has the template in singleton.h
namespace base {
template<class T> void
cSingleton<T>::CreateInstance()
{
	mspInstance = new T;
	cResidentList::Instance()->Add(mspInstance);
}
template void cSingleton<cUnk48F520>::CreateInstance(); // 0x471860
}
#endif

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

// 3CD RETURN_ZERO_3CD
// name: Sanny Builder library
int32
CRunningScript::CommandGetMultiplayerTeamId(int32 command)
{
	ScriptParams[0] = 0;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// always false: nothing of it is left in this version
bool
cUnk48F520::unk_31BC60()
{
	return false;
} // 0x31BC60

//! GUESS: nothing uses this any more, only its constructor is left
base::cStringT<char> gUnk6EDE10("PSP build only");
