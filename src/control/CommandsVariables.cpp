// Commands of the scripts: Variables. See Script.cpp for the table
#include "formats.h"
#include "commands.h"
#ifdef LCS_LIBRW
#include "missionretry.h"
#endif

// 0 NOP
int32
CRunningScript::CommandNop(int32 command)
{
	return 0;
}

// 2 GOTO
int32
CRunningScript::CommandGoto(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] < 0)
		SetIP(CTheScripts::MainScriptSize - ScriptParams[0]);
	else
		SetIP(ScriptParams[0]);
	return 0;
}

// 4 SET_VAR_INT, 5 SET_VAR_FLOAT, 35 SET_VAR_INT_TO_VAR_INT, 36 SET_LVAR_INT_TO_LVAR_INT, 2E2 SET_VAR_INT_TO_CONSTANT
int32
CRunningScript::CommandSetVarInt(int32 command)
{
	int32 *ptr;
	ptr = GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	CollectParameters(&m_nIp, 1);
	*ptr = ScriptParams[0];
	return 0;
}

// 7 ADD_VAL_TO_INT_VAR, 29 ADD_INT_VAR_TO_INT_VAR
int32
CRunningScript::CommandAddValToIntVar(int32 command)
{
	int32 *ptr;
	ptr = GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	CollectParameters(&m_nIp, 1);
	*ptr += ScriptParams[0];
	return 0;
}

// 8 ADD_VAL_TO_FLOAT_VAR, 2A ADD_FLOAT_VAR_TO_FLOAT_VAR
int32
CRunningScript::CommandAddValToFloatVar(int32 command)
{
	int32 *ptr;
	ptr = GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	CollectParameters(&m_nIp, 1);
	*(float *)ptr += GET_FLOAT_PARAM(0);
	return 0;
}

// 9 SUB_VAL_FROM_INT_VAR, 2B SUB_INT_VAR_FROM_INT_VAR
int32
CRunningScript::CommandSubValFromIntVar(int32 command)
{
	int32 *ptr;
	ptr = GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	CollectParameters(&m_nIp, 1);
	*ptr -= ScriptParams[0];
	return 0;
}

// A SUB_VAL_FROM_FLOAT_VAR, 2C SUB_FLOAT_VAR_FROM_FLOAT_VAR
int32
CRunningScript::CommandSubValFromFloatVar(int32 command)
{
	int32 *ptr;
	ptr = GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	CollectParameters(&m_nIp, 1);
	*(float *)ptr -= GET_FLOAT_PARAM(0);
	return 0;
}

// B MULT_INT_VAR_BY_VAL, 2D MULT_INT_VAR_BY_INT_VAR
int32
CRunningScript::CommandMultIntVarByVal(int32 command)
{
	int32 *ptr;
	ptr = GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	CollectParameters(&m_nIp, 1);
	*ptr *= ScriptParams[0];
	return 0;
}

// C MULT_FLOAT_VAR_BY_VAL, 2E MULT_FLOAT_VAR_BY_FLOAT_VAR
int32
CRunningScript::CommandMultFloatVarByVal(int32 command)
{
	int32 *ptr;
	ptr = GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	CollectParameters(&m_nIp, 1);
	*(float *)ptr *= GET_FLOAT_PARAM(0);
	return 0;
}

// D DIV_INT_VAR_BY_VAL, 2F DIV_INT_VAR_BY_INT_VAR
int32
CRunningScript::CommandDivIntVarByVal(int32 command)
{
	int32 *ptr;
	ptr = GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	CollectParameters(&m_nIp, 1);
	*ptr /= ScriptParams[0];
	return 0;
}

// E DIV_FLOAT_VAR_BY_VAL, 30 DIV_FLOAT_VAR_BY_FLOAT_VAR
int32
CRunningScript::CommandDivFloatVarByVal(int32 command)
{
	int32 *ptr;
	ptr = GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	CollectParameters(&m_nIp, 1);
	*(float *)ptr /= GET_FLOAT_PARAM(0);
	return 0;
}

// F IS_NUMBER_GREATER_THAN_INT_VAR, 10 IS_NUMBER_GREATER_THAN_INT_LVAR, 11 IS_INT_VAR_GREATER_THAN_INT_VAR, 2E3
// IS_CONSTANT_GREATER_THAN_INT_VAR, 2E4 IS_CONSTANT_GREATER_THAN_INT_LVAR
int32
CRunningScript::CommandIsNumberGreaterThanIntVar(int32 command)
{
	CollectParameters(&m_nIp, 2);
	UpdateCompareFlag(ScriptParams[0] > ScriptParams[1]);
	return 0;
}

// 15 IS_INT_VAR_GREATER_OR_EQUAL_TO_NUMBER, 16 IS_INT_LVAR_GREATER_OR_EQUAL_TO_NUMBER, 17
// IS_NUMBER_GREATER_OR_EQUAL_TO_INT_VAR, 2E5 IS_INT_VAR_GREATER_OR_EQUAL_TO_CONSTANT, 2E6
// IS_INT_LVAR_GREATER_OR_EQUAL_TO_CONSTANT
int32
CRunningScript::CommandIsIntVarGreaterOrEqualToNumber(int32 command)
{
	CollectParameters(&m_nIp, 2);
	UpdateCompareFlag(ScriptParams[0] >= ScriptParams[1]);
	return 0;
}

// 12 IS_NUMBER_GREATER_THAN_FLOAT_VAR, 13 IS_NUMBER_GREATER_THAN_FLOAT_LVAR, 14 IS_FLOAT_VAR_GREATER_THAN_FLOAT_VAR
int32
CRunningScript::CommandIsNumberGreaterThanFloatVar(int32 command)
{
	CollectParameters(&m_nIp, 2);
	UpdateCompareFlag(GET_FLOAT_PARAM(0) > GET_FLOAT_PARAM(1));
	return 0;
}

// 18 IS_NUMBER_GREATER_OR_EQUAL_TO_FLOAT_VAR, 19 IS_NUMBER_GREATER_OR_EQUAL_TO_FLOAT_LVAR, 1A
// IS_FLOAT_VAR_GREATER_OR_EQUAL_TO_FLOAT_VAR
int32
CRunningScript::CommandIsNumberGreaterOrEqualToFloatVar(int32 command)
{
	CollectParameters(&m_nIp, 2);
	UpdateCompareFlag(GET_FLOAT_PARAM(0) >= GET_FLOAT_PARAM(1));
	return 0;
}

// 1B IS_INT_VAR_EQUAL_TO_NUMBER, 1C IS_INT_VAR_EQUAL_TO_INT_VAR, 1D IS_INT_LVAR_EQUAL_TO_INT_LVAR, 1E
// IS_INT_VAR_EQUAL_TO_INT_LVAR, 2DB IS_INT_VAR_EQUAL_TO_CONSTANT
int32
CRunningScript::CommandIsIntVarEqualToNumber(int32 command)
{
	CollectParameters(&m_nIp, 2);
	UpdateCompareFlag(ScriptParams[0] == ScriptParams[1]);
	return 0;
}

// 31 ADD_TIMED_VAL_TO_FLOAT_VAR, 32 ADD_TIMED_VAL_TO_FLOAT_LVAR
int32
CRunningScript::CommandAddTimedValToFloatVar(int32 command)
{
	int32 *ptr;
	ptr = GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	CollectParameters(&m_nIp, 1);
	*(float *)ptr += GET_FLOAT_PARAM(0) * CTimer::GetTimeStep();
	return 0;
}

// 33 SUB_TIMED_VAL_FROM_FLOAT_VAR, 34 SUB_TIMED_VAL_FROM_FLOAT_LVAR
int32
CRunningScript::CommandSubTimedValFromFloatVar(int32 command)
{
	int32 *ptr;
	ptr = GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	CollectParameters(&m_nIp, 1);
	*(float *)ptr -= GET_FLOAT_PARAM(0) * CTimer::GetTimeStep();
	return 0;
}

// 38 CSET_VAR_INT_TO_VAR_FLOAT
int32
CRunningScript::CommandCsetVarIntToVarFloat(int32 command)
{
	int32 *ptr;
	ptr = GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	*ptr = *(float *)GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	return 0;
}

// 39 CSET_VAR_FLOAT_TO_VAR_INT
int32
CRunningScript::CommandCsetVarFloatToVarInt(int32 command)
{
	int32 *ptr;
	ptr = GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	*(float *)ptr = *GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	return 0;
}

// 3A ABS_VAR_INT
int32
CRunningScript::CommandAbsVarInt(int32 command)
{
	int32 *ptr;
	ptr = GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	*ptr = Abs(*ptr);
	return 0;
}

// 3B ABS_VAR_FLOAT
int32
CRunningScript::CommandAbsVarFloat(int32 command)
{
	int32 *ptr;
	ptr = GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	*(float *)ptr = Abs(*(float *)ptr);
	return 0;
}

// 21 GOTO_IF_TRUE
int32
CRunningScript::CommandGotoIfTrue(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (m_bCondResult)
		if (ScriptParams[0] < 0)
			SetIP(CTheScripts::MainScriptSize - ScriptParams[0]);
		else
			SetIP(ScriptParams[0]);
	return 0;
}

// 22 GOTO_IF_FALSE
int32
CRunningScript::CommandGotoIfFalse(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (!m_bCondResult)
		if (ScriptParams[0] < 0)
			SetIP(CTheScripts::MainScriptSize - ScriptParams[0]);
		else
			SetIP(ScriptParams[0]);
	return 0;
}

// 23 TERMINATE_THIS_SCRIPT
int32
CRunningScript::CommandTerminateThisScript(int32 command)
{
	if (m_bMissionFlag)
		CTheScripts::bAlreadyRunningAMissionScript = false;
	RemoveScriptFromList(&CTheScripts::pActiveScripts);
	AddScriptToList(&CTheScripts::pIdleScripts);
	m_bIsActive = false;
	return 1;
}

// 24 START_NEW_SCRIPT
int32
CRunningScript::CommandStartNewScript(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CRunningScript *pNew = CTheScripts::StartNewScript(Max(0, ScriptParams[0]));
	CollectParameters(&m_nIp, NUM_LOCAL_VARS, pNew->m_anLocalVariables);
	return 0;
}

// 25 GOSUB
int32
CRunningScript::CommandGosub(int32 command)
{
	CollectParameters(&m_nIp, 1);
	m_anStack[m_nStackPointer++] = m_nIp;
	if (ScriptParams[0] < 0)
		SetIP(CTheScripts::MainScriptSize - ScriptParams[0]);
	else
		SetIP(ScriptParams[0]);
	return 0;
}

// 26 RETURN
int32
CRunningScript::CommandReturn(int32 command)
{
	ReturnFromGosubOrFunction();
	return 0;
}

// 5E RETURN_TRUE
int32
CRunningScript::CommandReturnTrue(int32 command)
{
	UpdateCompareFlag(true);
	ReturnFromGosubOrFunction();
	return 0;
}

// 5F RETURN_FALSE
int32
CRunningScript::CommandReturnFalse(int32 command)
{
	UpdateCompareFlag(false);
	ReturnFromGosubOrFunction();
	return 0;
}

// 78 ANDOR
int32
CRunningScript::CommandAndor(int32 command)
{
	CollectParameters(&m_nIp, 1);
	m_nAndOrState = ScriptParams[0];
	if (m_nAndOrState != ANDOR_NONE) {
		if (m_nAndOrState <= ANDS_8)
			m_bCondResult = true;
		else
			m_bCondResult = false;
	}
	return 0;
}

// 79 LAUNCH_MISSION
int32
CRunningScript::CommandLaunchMission(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CRunningScript *pNew = CTheScripts::StartNewScript(ScriptParams[0]);
	pNew->m_bIsMissionScript = true;
	return 0;
}

// 7A MISSION_HAS_FINISHED
int32
CRunningScript::CommandMissionHasFinished(int32 command)
{
	if (m_bIsMissionScript)
		CTheScripts::MissionCleanUp.Process(this, false);
	return 0;
}

// D6 DECLARE_MISSION_FLAG
int32
CRunningScript::CommandDeclareMissionFlag(int32 command)
{
	uint8 *pFlag = (uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	CTheScripts::OnAMissionFlag = pFlag - CTheScripts::ScriptSpace;
	return 0;
}

// 1BA GOSUB_FILE
int32
CRunningScript::CommandGosubFile(int32 command)
{
	CollectParameters(&m_nIp, 2);
	m_anStack[m_nStackPointer++] = m_nIp;
	SetIP(ScriptParams[0]);
	return 0;
}

// 238 SCRIPT_NAME
int32
CRunningScript::CommandScriptName(int32 command)
{
	char *name = GetTextParam();
	strncpy(m_abScriptName, name, KEY_LENGTH_IN_SCRIPT);
	for (uint8 i = 0; i < KEY_LENGTH_IN_SCRIPT; i++) {
		if (m_abScriptName[i] >= 'A' && m_abScriptName[i] <= 'Z')
			m_abScriptName[i] += 'a' - 'A';
	}
	return 0;
}

// 288 LOAD_AND_LAUNCH_MISSION
int32
CRunningScript::CommandLoadAndLaunchMission(int32 command)
{
	return 0;
}

// 289 LOAD_AND_LAUNCH_MISSION_INTERNAL
int32
CRunningScript::CommandLoadAndLaunchMissionInternal(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (CTheScripts::NumberOfExclusiveMissionScripts > 0) {
		if (ScriptParams[0] <= 65533)
			return 0;
		ScriptParams[0] = 65535 - ScriptParams[0];
	}
	REPLAY(SaveBeforeMission(ScriptParams[0]);)
	CTimer::Suspend();
	int32 offset = CTheScripts::MultiScriptArray[ScriptParams[0]] + 8;
	int32 size = CTheScripts::MultiScriptArray[ScriptParams[0] + 1] - CTheScripts::MultiScriptArray[ScriptParams[0]];
	if (size <= 0)
		size = CTheScripts::LargestMissionScriptSize;
	int32 file = gScriptsFile;
	CFileMgr::Seek(file, offset, 0);
	CFileMgr::Read(file, (char *)&CTheScripts::ScriptSpace[CTheScripts::MainScriptSize], size);
	CRunningScript *pMissionScript = CTheScripts::StartNewScript(CTheScripts::MainScriptSize);
	CTimer::Resume();
	pMissionScript->m_bIsMissionScript = true;
	pMissionScript->m_bMissionFlag = true;
	CTheScripts::bAlreadyRunningAMissionScript = true;
	memset(&CTheScripts::ScriptSpace[CTheScripts::FirstMissionVar * 4 + 8], 0, CTheScripts::NumMissionVars * 4);
	pMissionScript->Process();
	return 0;
}

// 2B0 TERMINATE_ALL_SCRIPTS_WITH_THIS_NAME
int32
CRunningScript::CommandTerminateAllScriptsWithThisName(int32 command)
{
	char *name = GetTextParam();
	for (uint8 i = 0; name[i]; i++) {
		if (name[i] >= 'A' && name[i] <= 'Z')
			name[i] += 'a' - 'A';
	}
	strcmp(m_abScriptName, name); // the result is not used
	CRunningScript *pScript = CTheScripts::pActiveScripts;
	while (pScript) {
		CRunningScript *pNext = pScript->next;
		if (strcmp(pScript->m_abScriptName, name) == 0) {
			if (pScript->m_bMissionFlag) {
				CTheScripts::bAlreadyRunningAMissionScript = false;
				TheCamera.RestoreWithJumpCut();
				FindPlayerPed()->GetPlayerInfoForThisPlayerPed()->MakePlayerSafe(false);
			}
			pScript->RemoveScriptFromList(&CTheScripts::pActiveScripts);
			pScript->AddScriptToList(&CTheScripts::pIdleScripts);
			pScript->m_bIsActive = false;
		}
		pScript = pNext;
	}
	return 0;
}

// 33A LOAD_MISSION_TEXT
int32
CRunningScript::CommandLoadMissionText(int32 command)
{
	char *key = GetTextParam();
	TheText.LoadMissionText(key);
	return 0;
}

// 37A CALL_FUNCTION_FOR_CONDITION, 37B CALL_FUNCTION
int32
CRunningScript::CommandCallFunction(int32 command)
{
	// the upper byte of the return address: number of bytes of the variables that receive the results, bit 23:
	// function, bit 22: its result is a condition
	if (command == COMMAND_CALL_FUNCTION)
		m_anStack[m_nStackPointer++] = m_nIp | 0x800000;
	else
		m_anStack[m_nStackPointer++] = m_nIp | 0xC00000;
	int32 numParams = (int8)CTheScripts::ScriptSpace[m_nIp];
	m_nIp += 2;
	int32 numLocals = (int8)CTheScripts::ScriptSpace[m_nIp++];
	uint32 start = m_nIp;
	CollectParameters(&m_nIp, 1);
	if (numParams)
		CollectParameters(&m_nIp, numParams, &m_anLocalVariables[m_nLocalsPointer + numLocals]);
	m_nLocalsPointer += numLocals;
	m_anStack[m_nStackPointer - 1] |= (m_nIp - start) << 24;
	if (ScriptParams[0] < 0)
		m_nIp = CTheScripts::MainScriptSize - ScriptParams[0];
	else
		m_nIp = ScriptParams[0];
	return 0;
}

// 390 1476
int32
CRunningScript::Command1476(int32 command)
{
	return 0;
}

// 391 RETURN_IF_TRUE
int32
CRunningScript::CommandReturnIfTrue(int32 command)
{
	if (m_bCondResult)
		ReturnFromGosubOrFunction();
	return 0;
}

// 392 RETURN_FALSE_IF_TRUE
int32
CRunningScript::CommandReturnFalseIfTrue(int32 command)
{
	int32 bResult;
	if (m_bCondResult) {
		bResult = false;
		UpdateCompareFlag(bResult);
		ReturnFromGosubOrFunction();
	}
	return 0;
}

// 006 SET_VAR_TEXT_LABEL
int32
CRunningScript::CommandSetVarTextLabel(int32 command)
{
	int32 *pVar = GetPointerToScriptVariable(&m_nIp, VAR_ANY);
	CollectParameters(&m_nIp, 1);
	*pVar = ScriptParams[0];
	return 0;
}

// 477 IS_MISSION_SCRIPT_ACTIVE
// Gives the name of the running mission script as a string parameter, 0 without one
// name: Sanny Builder library
int32
CRunningScript::CommandGetMissionScriptName(int32 command)
{
	ScriptParams[0] = 0;
	CRunningScript *pScript = CTheScripts::pActiveScripts;
	while (pScript) {
		CRunningScript *pNext = pScript->next;
		if (pScript->m_bMissionFlag) {
			ScriptParams[0] = GetScriptOffset(pScript->m_abScriptName);
			StoreParameters(&m_nIp, 1);
			return 0;
		}
		pScript = pNext;
	}
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 4F2 IS_ANOTHER_MISSION_SCRIPT_RUNNING
// name: Sanny Builder library
int32
CRunningScript::CommandIsThisScriptAMission(int32 command)
{
	if (CTheScripts::pCurrent->m_bMissionFlag) {
		UpdateCompareFlag(true);
		return 0;
	}
	UpdateCompareFlag(false);
	return 0;
}
