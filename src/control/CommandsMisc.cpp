// Commands of the scripts: Misc. See Script.cpp for the table
#include "tostring.h"
#include "commands.h"

extern bool gPlayerWasted; // 0x487424, name ours, read at 0x3B5160
#include "ferriswheel.h"

// 1 WAIT
int32
CRunningScript::CommandWait(int32 command)
{
	CollectParameters(&m_nIp, 1);
	m_nWakeTime = ScriptParams[0] + CTimer::GetTimeInMilliseconds();
	m_bSkipWakeTime = false;
	return 1;
}

// 5D IS_POINT_ON_SCREEN
int32
CRunningScript::CommandIsPointOnScreen(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	UpdateCompareFlag(TheCamera.IsSphereVisible(CVector(x, y, z), GET_FLOAT_PARAM(3)) != false);
	return 0;
}

// B8 SET_TIME_SCALE
int32
CRunningScript::CommandSetTimeScale(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CTimer::SetTimeScale(GET_FLOAT_PARAM(0));
	return 0;
}

// 1BB GET_GROUND_Z_FOR_3D_COORD
int32
CRunningScript::CommandGetGroundZFor3dCoord(int32 command)
{
	CollectParameters(&m_nIp, 3);
	bool success;
	SET_FLOAT_PARAM(
		0, CWorld::FindGroundZFor3DCoord(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), &success));
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 202 IS_AREA_OCCUPIED
int32
CRunningScript::CommandIsAreaOccupied(int32 command)
{
	float infX, infY, infZ, supX, supY, supZ;
	int16 collisions;
	CollectParameters(&m_nIp, 11);
	infX = GET_FLOAT_PARAM(0);
	infY = GET_FLOAT_PARAM(1);
	infZ = GET_FLOAT_PARAM(2);
	supX = GET_FLOAT_PARAM(3);
	supY = GET_FLOAT_PARAM(4);
	supZ = GET_FLOAT_PARAM(5);
	if (supX < infX) {
		float temp = infX;
		infX = supX;
		supX = temp;
	}
	if (supY < infY) {
		float temp = infY;
		infY = supY;
		supY = temp;
	}
	if (supZ < infZ) {
		float temp = infZ;
		infZ = supZ;
		supZ = temp;
	}
	bool bOccupied = false;
	if (ScriptParams[6] == 1) { // buildings: only a line from corner to corner
		CColPoint point;
		CEntity *entity;
		if (CWorld::ProcessLineOfSight(CVector(infX, infY, infZ), CVector(supX, supY, supZ), point, entity, true, false,
				false, false, false, false, false, false, false))
			bOccupied = true;
	}
	CWorld::FindObjectsIntersectingCube(CVector(infX, infY, infZ), CVector(supX, supY, supZ), &collisions, 1, nil,
		false, !!ScriptParams[7], !!ScriptParams[8], !!ScriptParams[9], !!ScriptParams[10]);
	if (collisions > 0)
		bOccupied = true;
	UpdateCompareFlag(bOccupied != false);
	return 0;
}

// 223 IS_SNIPER_BULLET_IN_AREA
int32
CRunningScript::CommandIsSniperBulletInArea(int32 command)
{
	float infX, infY, infZ, supX, supY, supZ;
	CollectParameters(&m_nIp, 6);
	infX = GET_FLOAT_PARAM(0);
	infY = GET_FLOAT_PARAM(1);
	infZ = GET_FLOAT_PARAM(2);
	supX = GET_FLOAT_PARAM(3);
	supY = GET_FLOAT_PARAM(4);
	supZ = GET_FLOAT_PARAM(5);
	if (supX < infX) {
		float temp = infX;
		infX = supX;
		supX = temp;
	}
	if (supY < infY) {
		float temp = infY;
		infY = supY;
		supY = temp;
	}
	if (supZ < infZ) {
		float temp = infZ;
		infZ = supZ;
		supZ = temp;
	}
	UpdateCompareFlag(CBulletInfo::TestForSniperBullet(infX, supX, infY, supY, infZ, supZ) != false);
	return 0;
}

// 227 IS_POINT_OBSCURED_BY_A_MISSION_ENTITY
int32
CRunningScript::CommandIsPointObscuredByAMissionEntity(int32 command)
{
	int16 total;
	float infX, infY, infZ, supX, supY, supZ;
	float centreX, centreY, centreZ;
	CollectParameters(&m_nIp, 6);
	centreX = GET_FLOAT_PARAM(0);
	centreY = GET_FLOAT_PARAM(1);
	centreZ = GET_FLOAT_PARAM(2);
	infX = centreX - GET_FLOAT_PARAM(3);
	supX = centreX + GET_FLOAT_PARAM(3);
	infY = centreY - GET_FLOAT_PARAM(4);
	supY = centreY + GET_FLOAT_PARAM(4);
	infZ = centreZ - GET_FLOAT_PARAM(5);
	supZ = centreZ + GET_FLOAT_PARAM(5);
	if (infX > supX) {
		float tmp = infX;
		infX = supX;
		supX = tmp;
	}
	if (infY > supY) {
		float tmp = infY;
		infY = supY;
		supY = tmp;
	}
	if (infZ > supZ) {
		float tmp = infZ;
		infZ = supZ;
		supZ = tmp;
	}
	CWorld::FindMissionEntitiesIntersectingCube(
		CVector(infX, infY, infZ), CVector(supX, supY, supZ), &total, 2, nil, true, true, true);
	bool bResult = total > 0;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 22C CLEAR_AREA
int32
CRunningScript::CommandClearArea(int32 command)
{
	float centreX, centreY, centreZ;
	CollectParameters(&m_nIp, 5);
	centreX = GET_FLOAT_PARAM(0);
	centreY = GET_FLOAT_PARAM(1);
	centreZ = GET_FLOAT_PARAM(2);
	centreZ = GetGroundZ(centreX, centreY, centreZ);
	CWorld::ClearExcitingStuffFromArea(CVector(centreX, centreY, centreZ), GET_FLOAT_PARAM(3), ScriptParams[4]);
	return 0;
}

// 234 IS_CRANE_LIFTING_CAR
int32
CRunningScript::CommandIsCraneLiftingCar(int32 command)
{
	CVehicle *pVehicle;
	CollectParameters(&m_nIp, 3);
	pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[2]);
	UpdateCompareFlag(CCranes::IsThisCarPickedUp(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), pVehicle) != false);
	return 0;
}

// 241 SWITCH_STREAMING
int32
CRunningScript::CommandSwitchStreaming(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CStreaming::Enable();
	else
		CStreaming::Disable();
	return 0;
}

// 245 SWITCH_WORLD_PROCESSING
int32
CRunningScript::CommandSwitchWorldProcessing(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0)
		CWorld::bProcessCutsceneOnly = false;
	else
		CWorld::bProcessCutsceneOnly = true;
	return 0;
}

// 253 LOAD_SCENE
int32
CRunningScript::CommandLoadScene(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 3);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	CTimer::Stop();
	CStreaming::LoadSceneCollision(CVector(x, y, z));
	CTimer::Update();
	return 0;
}

// 282 IS_FRENCH_GAME
int32
CRunningScript::CommandIsFrenchGame(int32 command)
{
	UpdateCompareFlag(CGame::frenchGame != false);
	return 0;
}

// 283 IS_GERMAN_GAME
int32
CRunningScript::CommandIsGermanGame(int32 command)
{
	UpdateCompareFlag(CGame::germanGame != false);
	return 0;
}

// 291 ARE_MEASUREMENTS_IN_METRES
int32
CRunningScript::CommandAreMeasurementsInMetres(int32 command)
{
	bool bResult;
	bResult = true;
	UpdateCompareFlag(bResult);
	return 0;
}

// 2A4 ARE_ANY_CAR_CHEATS_ACTIVATED
int32
CRunningScript::CommandAreAnyCarCheatsActivated(int32 command)
{
	bool bResult;
	bResult = CVehicle::bAllDodosCheat || CVehicle::bCheat3 || CVehicle::bHoverCheat || CVehicle::bCheat8 ||
		CVehicle::bCheat9;
	UpdateCompareFlag(bResult != false);
	return 0;
}

// 2A9 LOAD_SPLASH_SCREEN
int32
CRunningScript::CommandLoadSplashScreen(int32 command)
{
	int32 i;
	char *tmp = GetTextParam();
	for (uint8 i = 0; tmp[i] != 0; i++) {
		if (tmp[i] >= 'A' && tmp[i] <= 'Z')
			tmp[i] += 'a' - 'A';
	}
	LoadSplash(tmp);
	return 0;
}

// 2CE IS_PC_VERSION
int32
CRunningScript::CommandIsPcVersion(int32 command)
{
	UpdateCompareFlag(false);
	return 0;
}

// 303 REQUEST_COLLISION
int32
CRunningScript::CommandRequestCollision(int32 command)
{
	float x, y;
	CollectParameters(&m_nIp, 2);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	CColStore::RequestCollision(CVector(x, y, 0.0f));
	return 0;
}

// 36F IS_AUSTRALIAN_GAME
int32
CRunningScript::CommandIsAustralianGame(int32 command)
{
	int32 bResult;
	bResult = false;
	UpdateCompareFlag(bResult); // should we make some check?
	return 0;
}

// 371 IS_JAPANESE_GAME
int32
CRunningScript::CommandIsJapaneseGame(int32 command)
{
	int32 bResult;
	bResult = false;
	UpdateCompareFlag(bResult);
	return 0;
}

// 3C1 RETURN_FALSE_1560
// name: Sanny Builder library
int32
CRunningScript::CommandIsE3Build(int32 command)
{
	int32 bResult;
	bResult = false;
	UpdateCompareFlag(bResult);
	return 0;
}

// 3FD RETURN_TRUE_1641
// name: Sanny Builder library
int32
CRunningScript::CommandIsFinalGame(int32 command)
{
	UpdateCompareFlag(true);
	return 0;
}

// 4DC IS_PLAYING_ON_PS2: name ours: always true here; probably false on the PSP
int32
CRunningScript::CommandIsPlayingOnPs2(int32 command)
{
	UpdateCompareFlag(true);
	return 0;
}

// 40C GET_SCREEN_COORDS
// name: Sanny Builder library
int32
CRunningScript::CommandCalcScreenCoords(int32 command)
{
	CVector pos, out;
	float w, h;
	CollectParameters(&m_nIp, 3);
	pos.x = GET_FLOAT_PARAM(0);
	pos.y = GET_FLOAT_PARAM(1);
	pos.z = GET_FLOAT_PARAM(2);
	CSprite::CalcScreenCoors(pos, &out, &w, &h, true);
	out.x *= 480.0f / 640.0f;
	out.y *= 272.0f / 448.0f;
	ScriptParams[0] = out.x;
	ScriptParams[1] = out.y;
	StoreParameters(&m_nIp, 2);
	return 0;
}

// 4C7 START_FERRIS_WHEEL
// Sanny Builder library: FERRIS_WHEEL_RESET
int32
CRunningScript::CommandStartFerrisWheel(int32 command)
{
	CFerrisWheel::Start();
	return 0;
}

// 4C8 STOP_FERRIS_WHEEL
// Sanny Builder library: FERRIS_WHEEL_WAIT
int32
CRunningScript::CommandStopFerrisWheel(int32 command)
{
	CFerrisWheel::Stop();
	return 0;
}

// 4C9 HAS_FERRIS_WHEEL_STOPPED
// name: Sanny Builder library
int32
CRunningScript::CommandIsFerrisWheelStopped(int32 command)
{
	UpdateCompareFlag(CFerrisWheel::HasStopped() != false);
	return 0;
}

// 4CA GET_FERRIS_WHEEL_CABIN
// name: Sanny Builder library
int32
CRunningScript::CommandGetFerrisWheelSeat(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CObject *pObject = CFerrisWheel::GetCabin(ScriptParams[0]);
	if (pObject)
		ScriptParams[0] = CPools::GetObjectPool()->GetIndex(pObject);
	else
		ScriptParams[0] = -1;
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 4E7 HAS_COLLISION_LOADED_AT_COORDS
// Sanny Builder library: IS_3D_COORD_IN_CURRENT_LEVEL
int32
CRunningScript::CommandHasCollisionLoadedAtCoords(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CVector pos(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
	UpdateCompareFlag(CColStore::HasCollisionLoaded(pos) != false);
	return 0;
}

// 530 SET_NO_SPLASH
// name: Sanny Builder library
int32
CRunningScript::CommandDisableSplashScreenWhenMovingBetweenLevels(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStreaming::SetNoSplash(ScriptParams[0] != 0);
	return 0;
}

// 555 IS_LINE_OF_SIGHT_BLOCKED
int32
CRunningScript::CommandIsLineOfSightBlocked(int32 command)
{
	CollectParameters(&m_nIp, 12);
	CVector start(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
	CVector end(GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5));
	CColPoint point;
	CEntity *pEntity;
	if (CWorld::ProcessLineOfSight(start, end, point, pEntity, ScriptParams[7] != 0, ScriptParams[8] != 0,
			ScriptParams[9] != 0, ScriptParams[10] != 0, ScriptParams[11] != 0, ScriptParams[6] != 0))
		UpdateCompareFlag(true);
	else
		UpdateCompareFlag(false);
	return 0;
}

// 564 SET_FLAG_487424
// name: Sanny Builder library
int32
CRunningScript::CommandAllowPauseInWidescreen(int32 command)
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0])
		gPlayerWasted = true;
	else
		gPlayerWasted = false;
	return 0;
}

// 12F START_KILL_FRENZY
int32
CRunningScript::CommandStartKillFrenzy(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 8);
	CDarkel::StartFrenzy((eWeaponType)ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], text,
		ScriptParams[4], ScriptParams[5], ScriptParams[6], ScriptParams[7] != 0, false);
	return 0;
}

// 130 READ_KILL_FRENZY_STATUS
int32
CRunningScript::CommandReadKillFrenzyStatus(int32 command)
{
	ScriptParams[0] = CDarkel::ReadStatus();
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 21B START_KILL_FRENZY_HEADSHOT
int32
CRunningScript::CommandStartKillFrenzyHeadshot(int32 command)
{
	uint16 *text;
	text = GetTextByKeyFromScript();
	CollectParameters(&m_nIp, 8);
	CDarkel::StartFrenzy((eWeaponType)ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], text,
		ScriptParams[4], ScriptParams[5], ScriptParams[6], ScriptParams[7] != 0, true);
	return 0;
}

// 280 SET_TOTAL_NUMBER_OF_KILL_FRENZIES
int32
CRunningScript::CommandSetTotalNumberOfKillFrenzies(int32 command)
{
	CollectParameters(&m_nIp, 1);
	CStats::SetTotalNumberKillFrenzies(ScriptParams[0]);
	return 0;
}
