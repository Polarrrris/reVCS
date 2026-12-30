// Commands of the scripts: Cutscenes. See Script.cpp for the table
#include "commands.h"

// 15E SET_CUTSCENE_OFFSET
int32
CRunningScript::CommandSetCutsceneOffset(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 3);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	CCutsceneMgr::Instance()->SetCutsceneOffset(CVector(x, y, z));
	return 0;
}

// 1AE SWITCH_WIDESCREEN
int32
CRunningScript::CommandSwitchWidescreen(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		TheCamera.SetWideScreenOn();
	else {
		TheCamera.m_bRestoreVolumeAfterWideScreen = true;
		TheCamera.SetWideScreenOff();
	}
	return 0;
}

// 1CB LOAD_CUTSCENE
int32
CRunningScript::CommandLoadCutscene(int32 command)
{
	const char *name = GetTextParam();
	CColStore::RemoveAllCollision();
	CCutsceneMgr::Instance()->LoadCutsceneData(name);
	return 0;
}

// 1CC START_CUTSCENE
int32
CRunningScript::CommandStartCutscene(int32 command)
{
	CCutsceneMgr::Instance()->StartCutscene();
	return 0;
}

// 1CD HAS_CUTSCENE_FINISHED
int32
CRunningScript::CommandHasCutsceneFinished(int32 command)
{
	UpdateCompareFlag(CCutsceneMgr::Instance()->HasCutsceneFinished() != false);
	return 0;
}

// 1CE CLEAR_CUTSCENE
int32
CRunningScript::CommandClearCutscene(int32 command)
{
	CCutsceneMgr::Instance()->DeleteCutsceneData();
	return 0;
}

// 2EA SET_AREA_VISIBLE
int32
CRunningScript::CommandSetAreaVisible(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CGame::currArea = ScriptParams[0];
	CStreaming::RemoveBuildingsNotInArea(ScriptParams[0]);
	return 0;
}

// 313 SET_EXTRA_COLOURS
int32
CRunningScript::CommandSetExtraColours(int32 command)
{
	CollectParameters(&m_nIp, 2);
	if (ScriptParams[1] != 0)
		pTimeCycle->StartExtraColour(ScriptParams[0], true);
	else
		pTimeCycle->StartExtraColour(ScriptParams[0], false);
	return 0;
}

// 314 CLEAR_EXTRA_COLOURS
int32
CRunningScript::CommandClearExtraColours(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		pTimeCycle->StopExtraColour(true);
	else
		pTimeCycle->StopExtraColour(false);
	return 0;
}

// 3AB HAS_CUTSCENE_LOADED_2
int32
CRunningScript::CommandHasCutsceneLoaded2(int32 command)
{
	UpdateCompareFlag(CCutsceneMgr::Instance()->HasLoaded());
	return 0;
}

// 404 SET_EXTRA_COLOUR_LIGHT_DIR
// Sanny Builder library: SET_EXTRA_COLOUR_LIGHT_DIRECTION
int32
CRunningScript::CommandSetExtraColourLightDir(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CWeather::ExtraColourLightDir.x = GET_FLOAT_PARAM(0);
	CWeather::ExtraColourLightDir.y = GET_FLOAT_PARAM(1);
	CWeather::ExtraColourLightDir.z = GET_FLOAT_PARAM(2);
	CWeather::ExtraColourLightDir.Normalise();
	return 0;
}

//@@TODO
