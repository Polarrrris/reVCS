// Commands of the scripts: Display. See Script.cpp for the table
#include "formats.h"
#include "tinyxml.h"
#include "commands.h"
#include "menu.h"

#include "game.h"

// 165 DRAW_CORONA
static inline float
GetGroundZOffset(float x, float y, float z, float offset) // name ours
{
	if (z == MAP_Z_NONE || z <= MAP_Z_LOW_LIMIT)
		z = CWorld::FindGroundZForCoord(x, y) + offset;
	return z;
}
int32
CRunningScript::CommandDrawCorona(int32 command)
{
	float x, y, z;
	uint32 ip = m_nIp;
	int32 *ptr = GetPointerToScriptVariable(&ip, 0);
	CollectParameters(&m_nIp, 9);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZOffset(x, y, z, 0.1f);
	CCoronas::RegisterCorona((uint32)ptr, ScriptParams[6], ScriptParams[7], ScriptParams[8], 255, CVector(x, y, z),
		-GET_FLOAT_PARAM(3), 150.0f, ScriptParams[4], ScriptParams[5], 1, 0, 0, 0.0f);
	return 0;
}

static const uint8 SphereMarkerColour[4] = { 237, 130, 180, 255 }; // 0x4C34A8, name ours

// 235 DRAW_SPHERE
int32
CRunningScript::CommandDrawSphere(int32 command)
{
	CVector pos;
	float x, y, z;
	float radius;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	radius = GET_FLOAT_PARAM(3);
	pos = CVector(x, y, z);
	C3dMarkers::PlaceMarkerSet((uint32)this + m_nIp, MARKERTYPE_CYLINDER, pos, radius, SphereMarkerColour[0],
		SphereMarkerColour[1], SphereMarkerColour[2], SPHERE_MARKER_A, SPHERE_MARKER_PULSE_PERIOD, 0.1f, 0);
	return 0;
}

// 248 ADD_SPHERE
int32
CRunningScript::CommandAddSphere(int32 command)
{
	CVector pos;
	float x, y, z;
	float radius;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	radius = GET_FLOAT_PARAM(3);
	pos = CVector(x, y, z);
	CTheScripts::GetActualScriptSphereIndex(CollectNextParameterWithoutIncreasingPC(m_nIp), this);
	ScriptParams[0] = CTheScripts::AddScriptSphere((uint32)this + m_nIp, pos, radius, 6, this);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 249 REMOVE_SPHERE
int32
CRunningScript::CommandRemoveSphere(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CTheScripts::RemoveScriptSphere(ScriptParams[0], this);
	return 0;
}

// 269 FLASH_HUD_OBJECT
int32
CRunningScript::CommandFlashHudObject(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CHud::Instance()->SetItemToFlash(ScriptParams[0]);
	return 0;
}

// 2F0 SWITCH_SECURITY_CAMERA
int32
CRunningScript::CommandSwitchSecurityCamera(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CSpecialFX::bVideoCam = true;
	else
		CSpecialFX::bVideoCam = false;
	return 0;
}

// 35A DISPLAY_RADAR
int32
CRunningScript::CommandDisplayRadar(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CHud::Instance()->bScriptDontDisplayRadar = 0;
	else
		CHud::Instance()->bScriptDontDisplayRadar = 2;
	return 0;
}

// 378 SET_NAV_ARROW_TARGET
int32
CRunningScript::CommandSetNavArrowTarget(int32 command)
{
	CollectParameters(&m_nIp, 3);
	cNavArrow::SetTarget(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
	return 0;
}

// 379 CLEAR_NAV_ARROW_TARGET
int32
CRunningScript::CommandClearNavArrowTarget(int32 command)
{
	cNavArrow::ClearTarget();
	return 0;
}

// 395 ADD_SCRIPT_CORONA
int32
CRunningScript::CommandAddScriptCorona(int32 command)
{
	CollectParameters(&m_nIp, 9);
	tScriptCorona *pCorona = new tScriptCorona(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
	pCorona->z = GetGroundZ(pCorona->x, pCorona->y, pCorona->z);
	pCorona->size = GET_FLOAT_PARAM(3);
	pCorona->r = ScriptParams[6];
	pCorona->g = ScriptParams[7];
	pCorona->b = ScriptParams[8];
	pCorona->type = ScriptParams[4];
	pCorona->flare = ScriptParams[5];
	CTheScripts::mCoronas.Insert(pCorona);
	ScriptParams[0] = pCorona->id;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 396 REMOVE_SCRIPT_CORONA
int32
CRunningScript::CommandRemoveScriptCorona(int32 command)
{
	CollectParameters(&m_nIp, 1);
	for (cSList<tScriptCorona>::iterator it = CTheScripts::mCoronas.begin(); it != CTheScripts::mCoronas.end(); ++it) {
		tScriptCorona *pCorona = *it;
		if (pCorona->id == ScriptParams[0]) {
			CTheScripts::mCoronas.Remove(pCorona);
			delete pCorona;
			break;
		}
	}
	return 0;
}

// 3A1 DISPLAY_HUD
int32
CRunningScript::CommandDisplayHud(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CHud::Instance()->SetWantsToDrawHud(ScriptParams[0] != 0);
	return 0;
}

// 4E1 IS_HUD_DRAWN
// name: Sanny Builder library
int32
CRunningScript::CommandDoesGameWantToDrawHud(int32 command)
{
	UpdateCompareFlag(CHud::Instance()->GetWantsToDrawHud() != false);
	return 0;
}

// 3CF SET_COUNTER_COLOUR
// Sanny Builder library: SET_ONSCREEN_COUNTER_COLOUR
int32
CRunningScript::CommandSetCounterColour(int32 command)
{
	CollectParameters(&m_nIp, 4);
	COnscreenTimer::ms_nextColour = CRGBA(ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3]);
	return 0;
}

// 3D0 SET_COUNTER_COLOUR2
// Sanny Builder library: SET_ONSCREEN_COUNTER_BACKGROUND_COLOUR
int32
CRunningScript::CommandSetCounterColour2(int32 command)
{
	CollectParameters(&m_nIp, 4);
	COnscreenTimer::ms_nextColour2 = CRGBA(ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3]);
	return 0;
}

// 3D2 DRAW_ARROW_MARKER
// Sanny Builder library: ADD_POINT_3D_MARKER
int32
CRunningScript::CommandDrawArrowMarker(int32 command)
{
	CVector vec;
	uint32 ip = m_nIp;
	int32 id = (int32)GetPointerToScriptVariable(&ip, 0);
	static CVector lastPos(0.0f, 0.0f, 0.0f);
	CollectParameters(&m_nIp, 7);
	vec.x = GET_FLOAT_PARAM(0);
	vec.y = GET_FLOAT_PARAM(1);
	vec.z = GET_FLOAT_PARAM(2);
	vec.z = GetGroundZ(vec.x, vec.y, vec.z);
	float size = GET_FLOAT_PARAM(3);
	if (lastPos != vec)
		C3dMarkers::CopyMarker(id, id - 1, 1, 1);
	C3dMarkers::PlaceMarker(id, MARKERTYPE_CYLINDER, vec, size * 0.7f, ScriptParams[4], ScriptParams[5],
		ScriptParams[6], 255, 128, 0.0f, 1, nil, 100.0f, 1, 0);
	lastPos = vec;
	return 0;
}

// 3E2 DRAW_ARROW_MARKER_TO_TARGET
// Sanny Builder library: ADD_ARROW_3D_MARKER
int32
CRunningScript::CommandDrawArrowMarkerToTarget(int32 command)
{
	CVector target, vec;
	uint32 ip = m_nIp;
	int32 id = (int32)GetPointerToScriptVariable(&ip, 0);
	CollectParameters(&m_nIp, 10);
	vec.x = GET_FLOAT_PARAM(0);
	vec.y = GET_FLOAT_PARAM(1);
	vec.z = GET_FLOAT_PARAM(2);
	target.x = GET_FLOAT_PARAM(3);
	target.y = GET_FLOAT_PARAM(4);
	target.z = GET_FLOAT_PARAM(5);
	vec.z += GET_FLOAT_PARAM(9) + 7.0f;
	C3dMarkers::PlaceMarker(id, MARKERTYPE_ARROW2, vec, 3.2f, ScriptParams[6], ScriptParams[7], ScriptParams[8], 200, 1,
		1.0f, 1, &target, 0.0f, 0, 0);
	return 0;
}

// 3F3 CLEAR_MULTIPLAYER_SPLASH_SCREEN
int32
CRunningScript::CommandClearMultiplayerSplashScreen(int32 command)
{
	ClearMultiplayerSplashScreen();
	return 0;
}

// 401 SET_MENU_FLAG: the object of the pause menu
// name: Sanny Builder library
int32
CRunningScript::CommandDisablePauseMenu(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0])
		cMenu::Instance()->SetDisabled(true);
	else
		cMenu::Instance()->SetDisabled(false);
	return 0;
}

// 403 FREEZE_TIME
// name: Sanny Builder library
int32
CRunningScript::CommandSetClockEventWarning(int32 command)
{
	CollectParameters(&m_nIp, 3);
	if (CHud::Instance()->GetFreezeDuration() == 0 || ScriptParams[2] == 0) {
		CHud::Instance()->SetFreezeHour(ScriptParams[0]);
		CHud::Instance()->SetFreezeMinute(ScriptParams[1]);
		CHud::Instance()->SetFreezeDuration(ScriptParams[2]);
		CHud::Instance()->SetFreezeState(0);
	}
	return 0;
}

// 479 ADD_SPHERE_OF_TYPE7
// name: Sanny Builder library
int32
CRunningScript::CommandCreateUser3dMarker(int32 command)
{
	CVector pos;
	float x, y, z;
	float radius;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	radius = GET_FLOAT_PARAM(3);
	pos = CVector(x, y, z);
	CTheScripts::GetActualScriptSphereIndex(CollectNextParameterWithoutIncreasingPC(m_nIp), this);
	ScriptParams[0] = CTheScripts::AddScriptSphere((uint32)this + m_nIp, pos, radius, 7, this);
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 47A REMOVE_SPHERE_OF_TYPE7
// name: Sanny Builder library
int32
CRunningScript::CommandRemoveUser3dMarker(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CTheScripts::RemoveScriptSphere(ScriptParams[0], this);
	return 0;
}

// 488 START_SCREEN_FLICKER: name ours
// Sanny Builder library: SET_TUNNEL_VISION_INTENSITY
int32
CRunningScript::CommandStartScreenFlicker(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CSpecialFX::SetDrunkLevel(ScriptParams[0]);
	return 0;
}

// 492 SET_RADAR_HIDDEN: 2: no radar
// name: Sanny Builder library
int32
CRunningScript::CommandSetRadarDisplayMode(int32 command)
{
	CollectParameters(&m_nIp, 1);
	int32 value = ScriptParams[0];
	CHud::Instance()->bScriptDontDisplayRadar = value;
	return 0;
}

// 49C SET_ALWAYS_DRAW_SIGHT
// Sanny Builder library: SET_BINOCULARS_MODE
int32
CRunningScript::CommandSetAlwaysDrawSight(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CHud::Instance()->m_bAlwaysDrawSight = ScriptParams[0] != 0;
	return 0;
}

// 49D SET_ALWAYS_DRAW_CASH
// Sanny Builder library: SET_DISPLAY_WIDESCREEN_MODE
int32
CRunningScript::CommandSetAlwaysDrawCash(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CHud::Instance()->m_bAlwaysDrawCash = (uint8)ScriptParams[0] != 0;
	return 0;
}

// 4BF DRAW_3D_MARKER: the number of the marker is the address of the variable
// name: Sanny Builder library
int32
CRunningScript::CommandDrawRingCheckpoint(int32 command)
{
	uint32 ip = m_nIp;
	int32 *pVar = GetPointerToScriptVariable(&ip, VAR_ANY);
	CollectParameters(&m_nIp, 10);
	CVector size, pos;
	pos.x = GET_FLOAT_PARAM(0);
	pos.y = GET_FLOAT_PARAM(1);
	pos.z = GET_FLOAT_PARAM(2);
	size.x = GET_FLOAT_PARAM(3);
	size.y = GET_FLOAT_PARAM(4);
	size.z = GET_FLOAT_PARAM(5);
	C3dMarkers::PlaceMarker((uint32)pVar, 8, pos, GET_FLOAT_PARAM(9), ScriptParams[6], ScriptParams[7], ScriptParams[8],
		100, 1, 1.0f, 0, &size, 0.0f, 0, 0);
	return 0;
}

// 4CE SET_HUD_ITEM_DRAWN
// name: Sanny Builder library
int32
CRunningScript::CommandSetHudItemVisibility(int32 command)
{
	CollectParameters(&m_nIp, 2);
	CHud::Instance()->SetDrawItem(ScriptParams[0], ScriptParams[1] != 0);
	return 0;
}

// 545 SET_CAMERA_FOV: for as long as it is not 0
int32
CRunningScript::CommandSetCameraFov(int32 command)
{
	CollectParameters(&m_nIp, 1);
	TheCamera.Cams[TheCamera.ActiveCam].m_fScriptFOV = GET_FLOAT_PARAM(0);
	return 0;
}
