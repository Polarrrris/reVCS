// Commands of the scripts: Models. See Script.cpp for the table
#include "commands.h"

// 159 LOAD_SPECIAL_CHARACTER
int32
CRunningScript::CommandLoadSpecialCharacter(int32 command)
{
	CollectParameters(&m_nIp, 1);
	ScriptParams[0]--;
	char *name = GetTextParam();
	for (uint8 i = 0; name[i]; i++) {
		if (name[i] >= 'A' && name[i] <= 'Z')
			name[i] += 'a' - 'A';
	}
	if (m_bIsMissionScript)
		CStreaming::RequestSpecialChar(ScriptParams[0], name, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED);
	else
		CStreaming::RequestSpecialChar(
			ScriptParams[0], name, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_AMBIENT_SCRIPT_OWNED);
	return 0;
}

// 15A HAS_SPECIAL_CHARACTER_LOADED
int32
CRunningScript::CommandHasSpecialCharacterLoaded(int32 command)
{
	bool bResult;
	CollectParameters(&m_nIp, 1);
	ScriptParams[0]--;
	bResult = CStreaming::HasSpecialCharLoaded(ScriptParams[0]);
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 160 REQUEST_MODEL
int32
CRunningScript::CommandRequestModel(int32 command)
{
	int32 model;
	CollectParameters(&m_nIp, 1);
	model = ScriptParams[0];
	if (model < 0)
		model = CTheScripts::UsedObjectArray[-model].index;
	if (m_bIsMissionScript)
		CStreaming::RequestModel(
			model, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_NOFADE | STREAMFLAGS_SCRIPTOWNED, m_abScriptName);
	else
		CStreaming::RequestModel(
			model, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_NOFADE | STREAMFLAGS_AMBIENT_SCRIPT_OWNED, m_abScriptName);
	CStreaming::SetScriptOfModel(model, m_nId);
	if (model == MI_MINIGUN) // MI_PICKUP_BONUS, needs a second model
		CStreaming::RequestModel(
			366, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_NOFADE | STREAMFLAGS_SCRIPTOWNED, m_abScriptName);
	return 0;
}

// 41A REQUEST_MODEL_BY_NAME
// name: Sanny Builder library
int32
CRunningScript::CommandRequestModelName(int32 command)
{
	int32 model = -1;
	CModelInfo::GetModelInfo(GetTextParam(), &model);
	if (m_bIsMissionScript)
		CStreaming::RequestModel(
			model, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED | STREAMFLAGS_NOFADE, m_abScriptName);
	else
		CStreaming::RequestModel(
			model, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_AMBIENT_SCRIPT_OWNED | STREAMFLAGS_NOFADE, m_abScriptName);
	CStreaming::SetScriptOfModel(model, m_nId);
	if (model == MI_MINIGUN)
		CStreaming::RequestModel(
			366, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED | STREAMFLAGS_NOFADE, m_abScriptName);
	ScriptParams[0] = model;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 161 HAS_MODEL_LOADED
int32
CRunningScript::CommandHasModelLoaded(int32 command)
{
	int32 model;
	bool bResult;
	CollectParameters(&m_nIp, 1);
	model = ScriptParams[0];
	if (model < 0)
		model = CTheScripts::UsedObjectArray[-model].index;
	bResult = false;
	if (CStreaming::HasModelLoaded(model))
		bResult = true;
	else if (WorldStream.m_level)
		bResult = WorldStream.HasInstanceOfModel(model, 0) != nil;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 228 LOAD_ALL_MODELS_NOW
int32
CRunningScript::CommandLoadAllModelsNow(int32 command)
{
	CTimer::Stop();
	CStreaming::LoadAllRequestedModels(false);
	CTimer::Update();
	return 0;
}

// 162 MARK_MODEL_AS_NO_LONGER_NEEDED
int32
CRunningScript::CommandMarkModelAsNoLongerNeeded(int32 command)
{
	int32 model;
	CollectParameters(&m_nIp, 1);
	model = ScriptParams[0];
	if (model < 0)
		model = CTheScripts::UsedObjectArray[-model].index;
	if (m_bIsMissionScript)
		CStreaming::SetMissionDoesntRequireModel(model);
	else
		CStreaming::SetAmbientMissionDoesntRequireModel(model);
	CStreaming::SetScriptOfModel(model, 0);
	return 0;
}

// 1A7 UNLOAD_SPECIAL_CHARACTER
int32
CRunningScript::CommandUnloadSpecialCharacter(int32 command)
{
	CollectParameters(&m_nIp, 1);
	ScriptParams[0]--;
	if (m_bIsMissionScript)
		CStreaming::SetMissionDoesntRequireSpecialChar(ScriptParams[0]);
	else
		CStreaming::SetAmbientMissionDoesntRequireSpecialChar(ScriptParams[0]);
	return 0;
}

// 2CF IS_MODEL_AVAILABLE
int32
CRunningScript::CommandIsModelAvailable(int32 command)
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(CModelInfo::GetModelInfo(ScriptParams[0]) != nil);
	return 0;
}

// 55A IS_STREAMING_BUSY
int32
CRunningScript::CommandIsStreamingBusy(int32 command)
{
	if (!cWorldStream::Instance()->IsStreamingComplete() || CStreaming::GetNumRequests() >= 6)
		UpdateCompareFlag(true);
	else
		UpdateCompareFlag(false);
	return 0;
}
