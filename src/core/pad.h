// Member functions from the symbol table, return types as in Vice City (int32 where unknown)
#pragma once
#include "types.h"
struct CControllerState // 0x30, order from Clear (16eb50)
{
	int16 LeftStickX, LeftStickY, RightStickX, RightStickY; // 0x00
	int16 LeftShoulder1, LeftShoulder2, RightShoulder1, RightShoulder2; // 0x08
	int16 DPadUp, DPadDown, DPadLeft, DPadRight; // 0x10
	// 0x18 ok: 255 when the stick is nearly at its limit (CPad::Update), names ours
	int16 LeftStickUp, LeftStickDown, LeftStickLeft, LeftStickRight;
	int16 Start, Select; // 0x20
	int16 Square, Triangle, Cross, Circle; // 0x24
	int16 LeftShock, RightShock; // 0x2C
	void Clear();
};
class CPad {
public: // 0xBC
	int16 unk_00;
	CControllerState NewState; // 0x02 ok
	CControllerState OldState; // 0x32 ok
	enum { DRUNK_BUFFER_SIZE = 10 };
	int16 SteeringLeftRightBuffer[DRUNK_BUFFER_SIZE]; // 0x62
	int16 SteeringUpDownBuffer[DRUNK_BUFFER_SIZE]; // 0x76, new, name ours
	int32 DrunkDrivingBufferUsed; // 0x8C
	uint16 Phase;   // 0x90
	uint16 Mode;   // 0x92
	int16 ShakeDur;   // 0x94
	uint16 DisablePlayerControls; // 0x96
	uint8 bHoldVehicle; // name ours: the vehicle brakes and cannot be left; never set
	uint8 ShakeFreq;  // 0x99
	enum { HORNHISTORY_SIZE = 8 };
	uint8 bHornHistory[HORNHISTORY_SIZE];  // 0x9A
	uint8 iCurrHornHistory;  // 0xA2
	uint8 JustOutOfFrontend; // 0xA3
	uint8 bApplyBrakes;  // 0xA4 (command 550)
	char CheatString[12];  // 0xA5
	uint32 LastTimeTouched;  // 0xB4
	int32 AverageWeapon;  // 0xB8
	int32 AverageEntries;  // 0xBC
	int32 NoShakeBeforeThis; // 0xC0
	int32 unk_C4;
	uint32 m_nCrossPressTime; // 0xC8, a time, -1: none
	float m_fLeftStickMultiplier, m_fRightStickMultiplier; // 0xCC, 1.05 and 0.5 for pad 0 (Initialise)
	CPad() { Clear(true); }
	void StopShaking(int16 pad); // 0x170B90
	static bool bMapPadOneToPadTwo, bDebug; // 3d08e8, 3d08ec
	static bool bHasPlayerCheated, bDisplayNoControllerMessage, bObsoleteControllerMessage,
		bOldDisplayNoControllerMessage, bInvertLook4Pad;
	void SetDisablePlayerControls(uint8 who) { DisablePlayerControls |= who; }
	void SetEnablePlayerControls(uint8 who) { DisablePlayerControls &= ~who; }
	bool ForceCameraBehindPlayerJustDown(); // 172368, name ours
	bool ShiftTargetRightJustDown(); // 172338
	// 172910, 172960, 1729b8, 172a08
	bool GetAnaloguePadUp();
	bool GetAnaloguePadDown();
	bool GetAnaloguePadLeft();
	bool GetAnaloguePadRight();
	bool GetStartJustDown() { return NewState.Start && !OldState.Start; } // CCredits::Render
	bool GetSelectJustDown() { return NewState.Select && !OldState.Select; } // ProcessSlowMode
	bool GetTriangleJustDown() { return NewState.Triangle && !OldState.Triangle; }
	bool GetCircleJustDown() { return NewState.Circle && !OldState.Circle; }
	bool GetCrossJustDown_() { return NewState.Cross && !OldState.Cross; }
	bool GetCrossJustUp() { return !NewState.Cross && OldState.Cross; }
	bool GetCircleJustUp() { return !NewState.Circle && OldState.Circle; }
	// name ours, inline in cTracksMenuItem::UpdateEditing
	bool GetTriangleJustUp_() { return !NewState.Triangle && OldState.Triangle; }
	bool GetSquareJustDown() { return NewState.Square && !OldState.Square; }
	bool GetLeftShoulder1JustDown() { return NewState.LeftShoulder1 && !OldState.LeftShoulder1; }
	bool GetLeftShoulder2JustDown() { return NewState.LeftShoulder2 && !OldState.LeftShoulder2; }
	bool GetRightShoulder2JustDown() { return NewState.RightShoulder2 && !OldState.RightShoulder2; }
	bool GetLeftShoulder2JustUp() { return !NewState.LeftShoulder2 && OldState.LeftShoulder2; }
	bool GetRightShoulder2JustUp() { return !NewState.RightShoulder2 && OldState.RightShoulder2; }
	bool GetRightShoulder1JustDown() { return NewState.RightShoulder1 && !OldState.RightShoulder1; }
	bool GuiUp();  // 172650, name ours
	// 1726d0..172710, names ours
	bool GetCross();
	bool GetTriangle();
	bool GetTriangleJustUp();
	bool GetCrossJustDown();
	// 172b30..172c30
	bool DPadDownJustDown();
	bool DPadLeftJustDown();
	bool DPadLeftJustUp();
	bool DPadRightJustDown();
	bool DPadRightJustUp();
	bool CycleCameraModeJustDown(); // 171cd8, not in the tables
	bool GetLeftShockJustDown() { return NewState.RightShock && !OldState.RightShock; } // 0x30, so really the right one
	bool GetDPadRightJustDown() { return NewState.Cross && !OldState.Cross; } // 0x2A, so really the cross
	bool ArePlayerControlsDisabled() { return DisablePlayerControls != 0; }
	void StartShake(int16 dur, uint8 freq);
	void StartShake_Distance(int16 dur, uint8 freq, float x, float y, float z);
	static bool m_bSwapNippleAndDPad;
	static void Initialise();
	void Clear(bool);
	uint32 InputHowLongAgo();
	void SetDrunkInputDelay(int32);
	void AddToCheatString(char);
	static void UpdatePads();
	void Update(int16);
	static void FixPadsAfterSave();
	static void DoCheats();
	void DoCheats(int16);
	static void StopPadsShaking();
	void StartShake_Train(float x, float y); // 16ede0
	static CPad *GetPad(int32);
	int16 GetSteeringLeftRight();
	int16 GetSteeringUpDown();
	int16 GetTurretUpDown(); // 285580, name ours
	int16 GetCarGunUpDown();
	int16 GetCarGunLeftRight(bool);
	int16 GetPedWalkLeftRight();
	int16 GetAnalogueLeftRight();
	int16 GetPedWalkUpDown();
	int16 GetAnalogueUpDown();
	bool GetLookLeft();
	bool GetLookRight();
	bool GetLookBehindForCar();
	bool GetLookBehindForPed();
	bool GetHorn();
	bool HornJustDown();
	bool GetCarGunFired();
	bool CarGunJustDown();
	bool CarGunJustUp();
	int16 GetHandBrake();
	int16 GetBrake();
	// names not proven, inline in CPlayerPed::ProcessControl
	bool GetLeftStickXJustDown()
	{
		bool down;
		if (!GetSwapNippleAndDPad())
			down = NewState.LeftStickX && !OldState.LeftStickX;
		else
			down = (NewState.DPadUp && !OldState.DPadUp) || (NewState.DPadDown && !OldState.DPadDown);
		return down;
	}
	bool GetLeftStickYJustDown()
	{
		bool down;
		if (!GetSwapNippleAndDPad())
			down = NewState.LeftStickY && !OldState.LeftStickY;
		else
			down = (NewState.DPadLeft && !OldState.DPadLeft) || (NewState.DPadRight && !OldState.DPadRight);
		return down;
	}
	static bool GetSwapNippleAndDPad(); // 3300d0, name ours
	int16 GetAccelerate(); // 171b38, no name in the table
	// 172a70, 172a90, 172ab0, 172ad0; no names in the table
	int32 GetDPadUp();
	int32 GetDPadDown();
	int32 GetDPadLeft();
	int32 GetDPadRight();
	bool AccelerateJustDown(); // 2861f0, name ours
	bool GetLookDownForCar(); // 2866a8, name ours
	bool IsCrossHeld(); // 0x286B78, name ours
	bool GetCrossJustDownForMenu(); // 286d28, name ours
	bool JumpJustDown();
	bool GetExitVehicle();
	bool GetExitVehicleForScript();
	bool ExitVehicleJustDown();
	int32 GetWeapon();
	bool WeaponJustDown();
	bool CycleCameraModeUpJustDown();
	bool CycleCameraModeDownJustDown();
	bool ChangeStationUpJustDown();
	bool ChangeStationDownJustDown();
	bool CycleWeaponLeftJustDown();
	bool CycleWeaponRightJustDown();
	bool GetTarget();
	bool TargetJustDown();
	bool DuckJustDown();
	bool GetSprint();
	bool ForceCameraBehindPlayer();
	bool ShiftTargetLeftJustDown();
	int16 SniperModeLookLeftRight();
	int16 SniperModeLookUpDown();
	bool SniperZoomIn();
	bool SniperZoomOut();
	int16 LookAroundLeftRight(); // 172568, no name in the table
	int16 LookAroundUpDown();
	bool GuiSelect();
	bool GuiBack();
	bool GetSkipCutscene();
	bool GetOddJobTrigger();
	bool EnterFreeAim();
	void ResetAverageWeapon();
	int32 GetAverageWeapon();
	static void ResetCheats();
	bool DPadUpJustDown();
	int16 GetLeftStickX();
	int16 GetLeftStickY();
	int16 GetOldLeftStickX(); // 0x2875D0, name ours: OldState through the swap of stick and d-pad
	int16 GetOldLeftStickY(); // 0x287608
	static void PrintErrorMessage();
};
extern CPad Pads[2]; // 0x408C60, used directly in some places instead of CPad::GetPad
// libpad (names of the library functions by their arguments, see CPad::Update)
extern "C" {
int scePadRead(int port, int slot, unsigned char *rdata); // 360760
enum { // results of scePadGetState, names of the library
	scePadStateDiscon,
	scePadStateFindPad,
	scePadStateFindCTP1,
	scePadStateExecCmd = 5,
	scePadStateStable,
	scePadStateError
};
int scePadGetState(int port, int slot); // 3607d8
int scePadGetReqState(int port, int slot); // 360910
int scePadInfoAct(int port, int slot, int actno, int term); // 360970
int scePadInfoMode(int port, int slot, int term, int offs); // 360a90
int scePadSetMainMode(int port, int slot, int offs, int lock); // 360bc8
int scePadSetActDirect(int port, int slot, const unsigned char *data); // 360c80
int scePadSetActAlign(int port, int slot, const unsigned char *data); // 360d48
int scePadInfoPressMode(int port, int slot); // 360ed0
int scePadEnterPressMode(int port, int slot); // 360f50
}

inline bool
CPad::GetSwapNippleAndDPad()
{
	return m_bSwapNippleAndDPad;
} // 0x3300D0
extern bool gMultiplayerCheat2;
extern bool gMultiplayerCheat3;
extern bool gMultiplayerCheat4;
extern bool gbControllerMessageShown;
extern bool gbSlowMode; // 487a48, name ours; never set
extern bool gMultiplayerCheat1;
extern int32 gGravityCheat;
extern float gBikeWheelCheat; // 0x487A68, Pad.cpp
