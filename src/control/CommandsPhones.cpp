// Commands of the scripts: Phones. See Script.cpp for the table
#include "commands.h"

// 163 GRAB_PHONE
int32 CRunningScript::CommandGrabPhone(int32 command)
{
	CollectParameters(&m_nIp, 2);
	ScriptParams[0] = gPhoneInfo.GrabPhone(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1));
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 164 TURN_PHONE_OFF
int32 CRunningScript::CommandTurnPhoneOff(int32 command)
{
	CollectParameters(&m_nIp, 1);
	gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], nil, nil, nil, nil, nil, nil);
	return 0;
}

// 27E TURN_PHONE_ON
int32 CRunningScript::CommandTurnPhoneOn(int32 command)
{
	CollectParameters(&m_nIp, 1);
	gPhoneInfo.m_aPhones[ScriptParams[0]].m_nState = PHONE_STATE_9;
	return 0;
}

//@@TODO
