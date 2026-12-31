// Commands of the scripts: Zones. See Script.cpp for the table
#include "formats.h"
#include "commands.h"

// AF SET_ZONE_CAR_INFO
int32
CRunningScript::CommandSetZoneCarInfo(int32 command)
{
	int32 zone;
	char *label = GetTextParam();
	CollectParameters(&m_nIp, 12);
	int16 gangDensities[NUM_GANGS] = { ScriptParams[2], ScriptParams[3], ScriptParams[4], ScriptParams[5],
		ScriptParams[6], ScriptParams[7], ScriptParams[8], ScriptParams[9], ScriptParams[10] };
	zone = gpTheZones->FindZoneByLabelAndReturnIndex(label, ZONE_INFO);
	for (int16 i = 0; i < NUM_GANGS; i++) {
		if (gangDensities[i] != 0 && CGangs::GetGangInfo(i)->m_nVehicleMI == -1) {
			char str[100];
			sprintf(str, "SET_ZONE_CAR_INFO - Gang %d car ratio should be 0 in %s zone\n", i + 1, label);
		}
	}
	while (zone >= 0) {
		gpTheZones->SetZoneCarInfo(zone, ScriptParams[0], ScriptParams[1], ScriptParams[11], gangDensities);
		zone = gpTheZones->FindNextZoneByLabelAndReturnIndex(label, ZONE_INFO);
	}
	return 0;
}

// B1 SET_ZONE_CAR_DENSITY
int32
CRunningScript::CommandSetZoneCarDensity(int32 command)
{
	int32 zone;
	char *label = GetTextParam();
	zone = gpTheZones->FindZoneByLabelAndReturnIndex(label, ZONE_INFO);
	CollectParameters(&m_nIp, 2);
	while (zone >= 0) {
		gpTheZones->SetCarDensity(zone, ScriptParams[0], ScriptParams[1]);
		zone = gpTheZones->FindNextZoneByLabelAndReturnIndex(label, ZONE_INFO);
	}
	return 0;
}

// B2 SET_ZONE_PED_DENSITY
int32
CRunningScript::CommandSetZonePedDensity(int32 command)
{
	int32 zone;
	char *label = GetTextParam();
	zone = gpTheZones->FindZoneByLabelAndReturnIndex(label, ZONE_INFO);
	CollectParameters(&m_nIp, 2);
	while (zone >= 0) {
		gpTheZones->SetPedDensity(zone, ScriptParams[0], ScriptParams[1]);
		zone = gpTheZones->FindNextZoneByLabelAndReturnIndex(label, ZONE_INFO);
	}
	return 0;
}

// B7 SET_ZONE_PED_INFO
int32
CRunningScript::CommandSetZonePedInfo(int32 command)
{
	int32 zone;
	char *label = GetTextParam();
	CollectParameters(&m_nIp, 12);
	zone = gpTheZones->FindZoneByLabelAndReturnIndex(label, ZONE_INFO);
	while (zone >= 0) {
		gpTheZones->SetZonePedInfo(zone, ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3],
			ScriptParams[4], ScriptParams[5], ScriptParams[6], ScriptParams[7], ScriptParams[8], ScriptParams[9],
			ScriptParams[10], ScriptParams[11]);
		zone = gpTheZones->FindNextZoneByLabelAndReturnIndex(label, ZONE_INFO);
	}
	return 0;
}

// 1F3 SET_ZONE_GROUP
int32
CRunningScript::CommandSetZoneGroup(int32 command)
{
	char *zone = GetTextParam();
	CollectParameters(&m_nIp, 2);
	int zone_id = gpTheZones->FindZoneByLabelAndReturnIndex(zone, ZONE_INFO);
	while (zone_id >= 0) {
		gpTheZones->SetPedGroup(zone_id, ScriptParams[0], ScriptParams[1]);
		zone_id = gpTheZones->FindNextZoneByLabelAndReturnIndex(zone, ZONE_INFO);
	}
	return 0;
}

// 30A SET_ZONE_CIVILIAN_CAR_INFO
int32
CRunningScript::CommandSetZoneCivilianCarInfo(int32 command)
{
	char *label = GetTextParam();
	CollectParameters(&m_nIp, 14);
	int16 densities[13] = { ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], ScriptParams[5],
		ScriptParams[6], ScriptParams[7], ScriptParams[8], ScriptParams[9], ScriptParams[10], ScriptParams[11],
		ScriptParams[12], ScriptParams[13] };
	int32 zone = gpTheZones->FindZoneByLabelAndReturnIndex(label, ZONE_INFO);
	while (zone >= 0) {
		gpTheZones->SetZoneCivilianCarInfo(zone, ScriptParams[0], densities);
		zone = gpTheZones->FindNextZoneByLabelAndReturnIndex(label, ZONE_INFO);
	}
	return 0;
}

// 41D IS_POINT_IN_ZONE
// name: Sanny Builder library
int32
CRunningScript::CommandIs3dCoordInZone(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CVector pos(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
	char *label = GetTextParam();
	UpdateCompareFlag(
		gpTheZones->PointLiesWithinZone(&pos,
			gpTheZones->GetNavigationZone(gpTheZones->FindZoneByLabelAndReturnIndex(label, ZONE_DEFAULT))) != false);
	return 0;
}

// 426 GET_NAVIGATION_ZONE_AT_COORDS
// name: Sanny Builder library
int32
CRunningScript::CommandGetNameOfZone(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CVector pos(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
	ScriptParams[0] = GetScriptOffset(gpTheZones->FindNavigationZoneForPosition(&pos));
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 427 GET_INFORMATION_ZONE_AT_COORDS
// name: Sanny Builder library
int32
CRunningScript::CommandGetNameOfInfoZone(int32 command)
{
	CollectParameters(&m_nIp, 3);
	CVector pos(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
	ScriptParams[0] = GetScriptOffset(gpTheZones->FindInformationZoneForPosition(&pos));
	StoreParameters(&m_nIp, 1);
	return 0;
}

// 428 GET_ZONE_PED_INFO: density, shares of the gangs and of the police
// Sanny Builder library: GET_ZONE_PED_INFO_TIME_OF_DAY
int32
CRunningScript::CommandGetZonePedInfo(int32 command)
{
	char *label = GetTextParam();
	CollectParameters(&m_nIp, 1);
	uint8 day = ScriptParams[0];
	gpTheZones->FindZoneByLabelAndReturnIndex(label, ZONE_INFO);
	CZoneInfo *pInfo = gpTheZones->GetZoneInfo(label, day);
	ScriptParams[0] = pInfo->pedDensity;
	ScriptParams[10] = pInfo->copPedThreshold;
	ScriptParams[1] = pInfo->gangPedThreshold[0] - pInfo->copPedThreshold;
	for (int32 i = 2; i < 10; i++)
		ScriptParams[i] = pInfo->gangPedThreshold[i - 1] - pInfo->gangPedThreshold[i - 2];
	StoreParameters(&m_nIp, 11);
	return 0;
}
