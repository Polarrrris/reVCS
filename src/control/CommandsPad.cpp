// Commands of the scripts: Pad. See Script.cpp for the table
#include "formats.h"
#include "commands.h"

// 7F IS_BUTTON_PRESSED
int32
CRunningScript::CommandIsButtonPressed(int32 command)
{
	CollectParameters(&m_nIp, 2);
	UpdateCompareFlag(GetPadState(ScriptParams[0], ScriptParams[1]) != 0);
	return 0;
}

// 1A5 GET_CONTROLLER_MODE
int32
CRunningScript::CommandGetControllerMode(int32 command)
{
	ScriptParams[0] = CPad::GetPad(0)->Mode;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 2D7 GET_POSITION_OF_ANALOGUE_STICKS
int32
CRunningScript::CommandGetPositionOfAnalogueSticks(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CPad *pPad = CPad::GetPad(ScriptParams[0]);
	ScriptParams[0] = pPad->GetLeftStickX();
	ScriptParams[1] = pPad->GetLeftStickY();
	ScriptParams[2] = pPad->NewState.RightStickX;
	ScriptParams[3] = pPad->NewState.RightStickY;
	StoreParameters(&m_nIp, 4);
	return 0;
}

// 377 GET_PAD_ACTION
int32
CRunningScript::CommandGetPadAction(int32 command)
{
	CollectParameters(&m_nIp, 1);
	switch (ScriptParams[0]) {
	case 0: ScriptParams[0] = CPad::GetPad(0)->GetOddJobTrigger(); break;
	case 1: ScriptParams[0] = CPad::GetPad(0)->GetBrake(); break;
	case 2: ScriptParams[0] = CPad::GetPad(0)->GetSteeringLeftRight(); break;
	case 3: ScriptParams[0] = CPad::GetPad(0)->GetSteeringUpDown(); break;
	case 4: ScriptParams[0] = CPad::GetPad(0)->GetCarGunLeftRight(false); break;
	case 5: ScriptParams[0] = CPad::GetPad(0)->GetCarGunUpDown(); break;
	case 6: ScriptParams[0] = CPad::GetPad(0)->GetPedWalkLeftRight(); break;
	case 7: ScriptParams[0] = CPad::GetPad(0)->GetPedWalkUpDown(); break;
	case 8: ScriptParams[0] = CPad::GetPad(0)->GetLookLeft(); break;
	case 9: ScriptParams[0] = CPad::GetPad(0)->GetLookRight(); break;
	case 10: ScriptParams[0] = CPad::GetPad(0)->GetLookBehindForCar(); break;
	case 11: ScriptParams[0] = CPad::GetPad(0)->GetLookBehindForPed(); break;
	case 12: ScriptParams[0] = CPad::GetPad(0)->GetHorn(); break;
	case 13: ScriptParams[0] = CPad::GetPad(0)->HornJustDown(); break;
	case 14: ScriptParams[0] = CPad::GetPad(0)->GetCarGunFired(); break;
	case 15: ScriptParams[0] = CPad::GetPad(0)->CarGunJustDown(); break;
	case 16: ScriptParams[0] = CPad::GetPad(0)->GetHandBrake(); break;
	case 17: ScriptParams[0] = CPad::GetPad(0)->GetBrake(); break;
	case 18: ScriptParams[0] = CPad::GetPad(0)->GetExitVehicle(); break;
	case 19: ScriptParams[0] = CPad::GetPad(0)->ExitVehicleJustDown(); break;
	case 20: ScriptParams[0] = CPad::GetPad(0)->GetWeapon(); break;
	case 21: ScriptParams[0] = CPad::GetPad(0)->WeaponJustDown(); break;
	case 22: ScriptParams[0] = CPad::GetPad(0)->GetAccelerate(); break;
	case 23: ScriptParams[0] = CPad::GetPad(0)->CycleCameraModeUpJustDown(); break;
	case 24: ScriptParams[0] = CPad::GetPad(0)->CycleWeaponLeftJustDown(); break;
	case 25: ScriptParams[0] = CPad::GetPad(0)->CycleWeaponRightJustDown(); break;
	case 26: ScriptParams[0] = CPad::GetPad(0)->GetTarget(); break;
	case 27: ScriptParams[0] = CPad::GetPad(0)->TargetJustDown(); break;
	case 28: ScriptParams[0] = CPad::GetPad(0)->JumpJustDown(); break;
	case 29: ScriptParams[0] = CPad::GetPad(0)->GetSprint(); break;
	case 30: ScriptParams[0] = CPad::GetPad(0)->ShiftTargetLeftJustDown(); break;
	case 31: ScriptParams[0] = CPad::GetPad(0)->ForceCameraBehindPlayer(); break;
	case 32: ScriptParams[0] = CPad::GetPad(0)->SniperZoomIn(); break;
	case 33: ScriptParams[0] = CPad::GetPad(0)->SniperZoomOut(); break;
	case 34: ScriptParams[0] = CPad::GetPad(0)->SniperModeLookLeftRight(); break;
	case 35: ScriptParams[0] = CPad::GetPad(0)->SniperModeLookUpDown(); break;
	case 36: ScriptParams[0] = CPad::GetPad(0)->LookAroundLeftRight(); break;
	case 37: ScriptParams[0] = CPad::GetPad(0)->LookAroundUpDown(); break;
	case 38: ScriptParams[0] = CPad::GetPad(0)->GuiSelect(); break;
	case 39: ScriptParams[0] = CPad::GetPad(0)->GuiBack(); break;
	case 40: ScriptParams[0] = CPad::GetPad(0)->GuiUp(); break;
	case 41: ScriptParams[0] = CPad::GetPad(0)->GetSkipCutscene(); break;
	case 42: ScriptParams[0] = CPad::GetPad(0)->GetCross(); break;
	case 43: ScriptParams[0] = CPad::GetPad(0)->GetTriangle(); break;
	case 44:
		ScriptParams[0] = CPad::GetPad(0)->GetCrossJustDown();
		if (ScriptParams[0])
			TheCamera.m_bIgnoreFadingStuffForMusic = false;
		break;
	}
	StoreParameters(&m_nIp, 1);
	return 0;
}

//@@TODO
