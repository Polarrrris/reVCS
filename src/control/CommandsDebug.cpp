// Commands of the scripts: Debug. See Script.cpp for the table
#include "commands.h"

bool gbUnk48A660 = false; // 0x48A660, name ours, only written here

// 27 LINE
int32
CRunningScript::CommandLine(int32 command)
{
	CollectParameters(&m_nIp, 6);
	return 0;
}

// 239 SAVE_INT_TO_DEBUG_FILE
int32
CRunningScript::CommandSaveIntToDebugFile(int32 command)
{
	CollectParameters(&m_nIp, 1);
	return 0;
}

// 23A SAVE_FLOAT_TO_DEBUG_FILE
int32
CRunningScript::CommandSaveFloatToDebugFile(int32 command)
{
	CollectParameters(&m_nIp, 1);
	return 0;
}

// 23B SAVE_NEWLINE_TO_DEBUG_FILE
int32
CRunningScript::CommandSaveNewlineToDebugFile(int32 command)
{
	return 0;
}

// 2AD GET_DEBUG_CAMERA_COORDINATES
int32
CRunningScript::CommandGetDebugCameraCoordinates(int32 command)
{
	float x, y, z;
	ScriptParams[0] = *(int32 *)&TheCamera.Cams[2].Source.x;
	ScriptParams[1] = *(int32 *)&TheCamera.Cams[2].Source.y;
	ScriptParams[2] = *(int32 *)&TheCamera.Cams[2].Source.z;
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 2B5 GET_DEBUG_CAMERA_POINT_AT
int32
CRunningScript::CommandGetDebugCameraPointAt(int32 command)
{
	float x, y, z;
	SET_FLOAT_PARAM(0, TheCamera.Cams[2].Source.x + TheCamera.Cams[2].Front.x);
	SET_FLOAT_PARAM(1, TheCamera.Cams[2].Source.y + TheCamera.Cams[2].Front.y);
	SET_FLOAT_PARAM(2, TheCamera.Cams[2].Source.z + TheCamera.Cams[2].Front.z);
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 374 1448
int32
CRunningScript::Command1448(int32 command)
{
	return 0;
}

// 375 1449
int32
CRunningScript::Command1449(int32 command)
{
	return 0;
}

// 376 1450
int32
CRunningScript::Command1450(int32 command)
{
	return 0;
}

// 39D 1489
int32
CRunningScript::Command1489(int32 command)
{
	return 0;
}

// 39E 1490
int32
CRunningScript::Command1490(int32 command)
{
	return 0;
}

// 39F UNUSED_39F
int32
CRunningScript::CommandUnused39f(int32 command)
{
	return 0;
}

// 3A0 UNUSED_3A0
int32
CRunningScript::CommandUnused3a0(int32 command)
{
	CollectParameters(&m_nIp, 1);
	return 0;
}

// 3BA IS_FLAG_3D8BA3_SET
// name: Sanny Builder library
int32
CRunningScript::CommandIsDebugMenuOn(int32 command)
{
	UpdateCompareFlag(false);
	return 0;
}

// 3E5 IS_DEVELOPER_FLAG_SET
// Sanny Builder library: IS_DEVELOPER
int32
CRunningScript::CommandIsDeveloperFlagSet(int32 command)
{
	UpdateCompareFlag(gDeveloperFlag != false);
	return 0;
}

// 3E6 SET_DEVELOPER_FLAG
int32
CRunningScript::CommandSetDeveloperFlag(int32 command)
{
	CollectParameters(&m_nIp, 1);
	gDeveloperFlag = ScriptParams[0] != 0;
	return 0;
}

// 3F0 UNUSED_1627
int32
CRunningScript::CommandUnused1627(int32 command)
{
	return 0;
}

// 415 UNUSED_415
int32
CRunningScript::CommandUnused415(int32 command)
{
	CollectParameters(&m_nIp, 10);
	return 0;
}

// 416 UNUSED_416
int32
CRunningScript::CommandUnused416(int32 command)
{
	CollectParameters(&m_nIp, 6);
	return 0;
}

// 41E UNUSED_41E
int32
CRunningScript::CommandUnused41e(int32 command)
{
	CollectParameters(&m_nIp, 1);
	return 0;
}

// 41F UNUSED_41F
int32
CRunningScript::CommandUnused41f(int32 command)
{
	CollectParameters(&m_nIp, 1);
	return 0;
}

// 420 UNUSED_420
int32
CRunningScript::CommandUnused420(int32 command)
{
	CollectParameters(&m_nIp, 1);
	return 0;
}

// 44B SET_FLAG_48A660
int32
CRunningScript::CommandSetFlag48a660(int32 command)
{
	gbUnk48A660 = true;
	return 0;
}
