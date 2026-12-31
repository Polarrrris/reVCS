// Commands of the scripts: Camera. See Script.cpp for the table
#include "formats.h"
#include "commands.h"

// 3 SHAKE_CAM
int32
CRunningScript::CommandShakeCam(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CamShakeNoPos(&TheCamera, ScriptParams[0] / 1000.0f);
	return 0;
}

// B3 POINT_CAMERA_AT_PLAYER
int32
CRunningScript::CommandPointCameraAtPlayer(int32 command)
{
	CollectParameters(&m_nIp, 3);
	TheCamera.TakeControl(nil, ScriptParams[1], ScriptParams[2], CAMCONTROL_SCRIPT);
	return 0;
}

// B4 POINT_CAMERA_AT_CAR
int32
CRunningScript::CommandPointCameraAtCar(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 3);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (pVehicle)
		TheCamera.TakeControl(pVehicle, ScriptParams[1], ScriptParams[2], CAMCONTROL_SCRIPT);
	return 0;
}

// B5 POINT_CAMERA_AT_CHAR
int32
CRunningScript::CommandPointCameraAtChar(int32 command)
{
	CPed *pPed;
	CollectParameters(&m_nIp, 3);
	pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed)
		TheCamera.TakeControl(pPed, ScriptParams[1], ScriptParams[2], CAMCONTROL_SCRIPT);
	return 0;
}

// B6 RESTORE_CAMERA
int32
CRunningScript::CommandRestoreCamera(int32 command)
{
	TheCamera.Restore();
	return 0;
}

// B9 SET_FIXED_CAMERA_POSITION
int32
CRunningScript::CommandSetFixedCameraPosition(int32 command)
{
	CollectParameters(&m_nIp, 6);
	TheCamera.SetCamPositionForFixedMode(CVector(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2)),
		CVector(GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5)));
	return 0;
}

// BA POINT_CAMERA_AT_POINT
int32
CRunningScript::CommandPointCameraAtPoint(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	TheCamera.TakeControlNoEntity(CVector(x, y, z), ScriptParams[3], CAMCONTROL_SCRIPT);
	return 0;
}

// C8 SET_FADING_COLOUR
int32
CRunningScript::CommandSetFadingColour(int32 command)
{
	CollectParameters(&m_nIp, 3);
	TheCamera.SetFadeColour(ScriptParams[0], ScriptParams[1], ScriptParams[2]);
	return 0;
}

// C9 DO_FADE
int32
CRunningScript::CommandDoFade(int32 command)
{
	BeforeScriptFade();
	CollectParameters(&m_nIp, 2);
	float time = ScriptParams[0];
	if (time <= 2.0f)
		time = 0.0f;
	else
		time *= 0.001f;
	TheCamera.Fade(time, ScriptParams[1]);
	return 0;
}

// CA GET_FADING_STATUS
int32
CRunningScript::CommandGetFadingStatus(int32 command)
{
	bool bResult;
	bResult = TheCamera.GetFadingStatusForScript();
	UpdateCompareFlag(bResult);
	return 0;
}

// 1CF RESTORE_CAMERA_JUMPCUT
int32
CRunningScript::CommandRestoreCameraJumpcut(int32 command)
{
	TheCamera.RestoreWithJumpCut();
	return 0;
}

// 1F8 SET_CAMERA_ZOOM
int32
CRunningScript::CommandSetCameraZoom(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FOLLOWPED)
		TheCamera.SetZoomValueFollowPedScript(ScriptParams[0]);
	else if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING)
		TheCamera.SetZoomValueCamStringScript(ScriptParams[0]);
	return 0;
}

// 221 SET_CAMERA_BEHIND_PLAYER
int32
CRunningScript::CommandSetCameraBehindPlayer(int32 command)
{
	TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
	return 0;
}

// 250 SET_CAMERA_IN_FRONT_OF_PLAYER
int32
CRunningScript::CommandSetCameraInFrontOfPlayer(int32 command)
{
	TheCamera.SetCameraDirectlyInFrontForFollowPed_CamOnAString();
	return 0;
}

// 26B SET_GENERATE_CARS_AROUND_CAMERA
int32
CRunningScript::CommandSetGenerateCarsAroundCamera(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CCarCtrl::bCarsGeneratedAroundCamera = true;
	else
		CCarCtrl::bCarsGeneratedAroundCamera = false;
	return 0;
}

// 28D SET_NEAR_CLIP
int32
CRunningScript::CommandSetNearClip(int32 command)
{
	CollectParameters(&m_nIp, 1);
	TheCamera.SetNearClipScript(GET_FLOAT_PARAM(0));
	return 0;
}

// 2B4 SET_INTERPOLATION_PARAMETERS
int32
CRunningScript::CommandSetInterpolationParameters(int32 command)
{
	CollectParameters(&m_nIp, 2);
	TheCamera.SetParametersForScriptInterpolation(GET_FLOAT_PARAM(0), 100.0f - GET_FLOAT_PARAM(0), ScriptParams[1]);
	return 0;
}

// 3B6 GET_FOLLOW_PED_ZOOM
// Sanny Builder library: GET_CAMERA_PED_ZOOM_INDICATOR
int32
CRunningScript::CommandGetFollowPedZoom(int32 command)
{
	if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FOLLOWPED)
		ScriptParams[0] = TheCamera.PedZoomIndicator;
	else
		ScriptParams[0] = -1;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 3B7 SET_FOLLOW_PED_ZOOM
// Sanny Builder library: SET_CAMERA_PED_ZOOM_INDICATOR
int32
CRunningScript::CommandSetFollowPedZoom(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FOLLOWPED)
		TheCamera.PedZoomIndicator = ScriptParams[0];
	return 0;
}

// 524 GET_CAR_ZOOM: of the camera behind a vehicle, else -1
// name: Sanny Builder library
int32
CRunningScript::CommandGetCameraVehicleZoomBase(int32 command)
{
	if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING)
		ScriptParams[0] = TheCamera.CarZoomIndicator;
	else
		ScriptParams[0] = -1;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 525 SET_CAR_ZOOM
// name: Sanny Builder library
int32
CRunningScript::CommandSetCameraVehicleZoomBase(int32 command)
{
	CollectParameters(&m_nIp, 1);
	TheCamera.CarZoomIndicator = ScriptParams[0];
	return 0;
}

// 470 GET_CAMERA_COORDS
// name: Sanny Builder library
int32
CRunningScript::CommandGetActiveCameraCoordinates(int32 command)
{
	float x = TheCamera.GetPosition().x;
	float y = TheCamera.GetPosition().y;
	float z = TheCamera.GetPosition().z;
	SET_FLOAT_PARAM(0, x);
	SET_FLOAT_PARAM(1, y);
	SET_FLOAT_PARAM(2, z);
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 471 GET_CAMERA_TARGET: a point in front of it
// name: Sanny Builder library
int32
CRunningScript::CommandGetActiveCameraPointAt(int32 command)
{
	float x = TheCamera.GetPosition().x + TheCamera.GetForward().x;
	float y = TheCamera.GetPosition().y + TheCamera.GetForward().y;
	float z = TheCamera.GetPosition().z + TheCamera.GetForward().z;
	ScriptParams[0] = *(int32 *)&x;
	ScriptParams[1] = *(int32 *)&y;
	ScriptParams[2] = *(int32 *)&z;
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 4D7 SET_CAMERA_TARGET_ENTITY: a ped or a vehicle, or back to the player
// name: Sanny Builder library
int32
CRunningScript::CommandCameraLookAtEntity(int32 command)
{
	CollectParameters(&m_nIp, 3);
	if (ScriptParams[0] > 0)
		TheCamera.pTargetEntity = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] > 0)
		TheCamera.pTargetEntity = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	if (ScriptParams[2])
		TheCamera.m_bInitialNodeFound = true;
	else {
		TheCamera.pTargetEntity = nil;
		TheCamera.m_bInitialNodeFound = false;
		TheCamera.RestoreWithJumpCut();
	}
	return 0;
}
