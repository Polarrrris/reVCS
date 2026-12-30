// Commands of the scripts: Gangs. See Script.cpp for the table
#include "commands.h"

// 155 SET_GANG_PED_MODELS
int32 CRunningScript::CommandSetGangPedModels(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CGangs::SetGangPedModels(ScriptParams[0], ScriptParams[1], ScriptParams[2]);
	return 0;
}

// 156 SET_GANG_CAR_MODEL
int32 CRunningScript::CommandSetGangCarModel(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CGangs::SetGangVehicleModel(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 157 SET_GANG_WEAPONS
int32 CRunningScript::CommandSetGangWeapons(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CGangs::SetGangWeapons(ScriptParams[0], (eWeaponType)ScriptParams[1], (eWeaponType)ScriptParams[2]);
	return 0;
}

// 4fc, new in VCS
int32 CRunningScript::CommandGang4fc(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CGangs::SetAccuracy(ScriptParams[0], ScriptParams[1]);
	return 0;
}

// 4fe, new in VCS: the vector is not used
int32 CRunningScript::CommandSetGang4fe(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CVector vec(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
	return 0;
}

// 4ff, new in VCS
int32 CRunningScript::CommandGang4ff(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CGangs::SetMaxNear(ScriptParams[0], ScriptParams[1], ScriptParams[2]);
	return 0;
}

// 547, new in VCS
// name: Sanny Builder library
int32 CRunningScript::CommandSetGangDropWeaponChance(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CGangs::SetDropWeaponChance(ScriptParams[0], GET_FLOAT_PARAM(1));
	return 0;
}

