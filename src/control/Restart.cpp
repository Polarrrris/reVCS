// Restart points after death and arrest
#include "restart.h"
#include "zones.h"
#include "pathfind.h"

uint8 CRestart::OverrideHospitalLevel;
uint8 CRestart::OverridePoliceStationLevel;
uint8 CRestart::bFadeInAfterNextArrest;
uint8 CRestart::bFadeInAfterNextDeath;
float CRestart::OverrideHeading;
uint16 CRestart::NumberOfHospitalRestarts;
uint16 CRestart::NumberOfPoliceRestarts;
uint8 CRestart::bOverrideRestart;

void
CRestart::Initialise()
{
	for (uint16 i = 0; i < NUM_RESTART_POINTS; i++) {
		HospitalRestartPoints[i] = CVector(0.0f, 0.0f, 0.0f);
		HospitalRestartHeadings[i] = 0.0f;
	}
	for (uint16 i = 0; i < NUM_RESTART_POINTS; i++) {
		PoliceRestartPoints[i] = CVector(0.0f, 0.0f, 0.0f);
		PoliceRestartHeadings[i] = 0.0f;
	}
	NumberOfHospitalRestarts = 0;
	NumberOfPoliceRestarts = 0;
	bOverrideRestart = false;
	OverridePosition = CVector(0.0f, 0.0f, 0.0f);
	OverrideHeading = 0.0f;
	bFadeInAfterNextDeath = true;
	bFadeInAfterNextArrest = true;
	OverrideHospitalLevel = LEVEL_GENERIC;
	OverridePoliceStationLevel = LEVEL_GENERIC;
}

void
CRestart::AddHospitalRestartPoint(const CVector &pos, float heading)
{
	HospitalRestartPoints[NumberOfHospitalRestarts] = pos;
	HospitalRestartHeadings[NumberOfHospitalRestarts] = heading;
	NumberOfHospitalRestarts++;
}

void
CRestart::AddPoliceRestartPoint(const CVector &pos, float heading)
{
	PoliceRestartPoints[NumberOfPoliceRestarts] = pos;
	PoliceRestartHeadings[NumberOfPoliceRestarts] = heading;
	NumberOfPoliceRestarts++;
}

void
CRestart::FindClosestHospitalRestartPoint(const CVector &pos, CVector *outPos, float *outHeading)
{
	eLevelName curlevel = gpTheZones->GetLevelFromPosition(&pos);

	if (bOverrideRestart) {
		*outPos = OverridePosition;
		*outHeading = OverrideHeading;
		bOverrideRestart = false;
		return;
	}

	CVector dist;
	uint16 i;
	float fMinDist = SQR(4000.0f);
	int32 closestPoint = NUM_RESTART_POINTS;

	// find closest point on this level
	for (i = 0; i < NumberOfHospitalRestarts; i++) {
		eLevelName level = gpTheZones->GetLevelFromPosition(&HospitalRestartPoints[i]);
		bool sameLevel = false;
		if (OverrideHospitalLevel == LEVEL_GENERIC) {
			if (level == curlevel || curlevel == LEVEL_GENERIC)
				sameLevel = true;
		} else {
			if (level == OverrideHospitalLevel)
				sameLevel = true;
			else
				sameLevel = false;
		}
		if (sameLevel) {
			dist = pos - HospitalRestartPoints[i];
			if (dist.MagnitudeSqr() < fMinDist) {
				fMinDist = dist.MagnitudeSqr();
				closestPoint = i;
			}
		}
	}

	// if we didn't find anything, find closest point on any level
	if (closestPoint == NUM_RESTART_POINTS) {
		for (i = 0; i < NumberOfHospitalRestarts; i++) {
			dist = pos - HospitalRestartPoints[i];
			if (dist.MagnitudeSqr() < fMinDist) {
				fMinDist = dist.MagnitudeSqr();
				closestPoint = i;
			}
		}
	}

	// if we still didn't find anything, find closest path node
	if (closestPoint == NUM_RESTART_POINTS) {
		*outPos =
			gpThePaths
				->m_pathNodes[gpThePaths->FindNodeClosestToCoors(pos, PATH_PED, 999999.9f, false, false, false, false)]
				.GetPosition();
		*outHeading = 0.0f;
	} else {
		*outPos = HospitalRestartPoints[closestPoint];
		*outHeading = HospitalRestartHeadings[closestPoint];
	}
}

void
CRestart::FindClosestPoliceRestartPoint(const CVector &pos, CVector *outPos, float *outHeading)
{
	eLevelName curlevel = gpTheZones->GetLevelFromPosition(&pos);

	if (bOverrideRestart) {
		*outPos = OverridePosition;
		*outHeading = OverrideHeading;
		bOverrideRestart = false;
		return;
	}

	CVector dist;
	uint16 i;
	float fMinDist = SQR(4000.0f);
	int32 closestPoint = NUM_RESTART_POINTS;

	// find closest point on this level
	for (i = 0; i < NumberOfPoliceRestarts; i++) {
		eLevelName level = gpTheZones->GetLevelFromPosition(&PoliceRestartPoints[i]);
		bool sameLevel;
		if (OverridePoliceStationLevel == LEVEL_GENERIC) {
			if (level == curlevel)
				sameLevel = true;
			else
				sameLevel = false;
		} else {
			if (level == OverridePoliceStationLevel)
				sameLevel = true;
			else
				sameLevel = false;
		}
		if (sameLevel) {
			dist = pos - PoliceRestartPoints[i];
			if (dist.MagnitudeSqr() < fMinDist) {
				fMinDist = dist.MagnitudeSqr();
				closestPoint = i;
			}
		}
	}

	// if we didn't find anything, find closest point on any level
	if (closestPoint == NUM_RESTART_POINTS) {
		for (i = 0; i < NumberOfPoliceRestarts; i++) {
			dist = pos - PoliceRestartPoints[i];
			if (dist.MagnitudeSqr() < fMinDist) {
				fMinDist = dist.MagnitudeSqr();
				closestPoint = i;
			}
		}
	}

	// if we still didn't find anything, find closest path node
	if (closestPoint == NUM_RESTART_POINTS) {
		*outPos =
			gpThePaths
				->m_pathNodes[gpThePaths->FindNodeClosestToCoors(pos, PATH_PED, 999999.9f, false, false, false, false)]
				.GetPosition();
		*outHeading = 0.0f;
	} else {
		*outPos = PoliceRestartPoints[closestPoint];
		*outHeading = PoliceRestartHeadings[closestPoint];
	}
}

void
CRestart::OverrideNextRestart(const CVector &pos, float heading)
{
	OverridePosition = pos;
	OverrideHeading = heading;
	bOverrideRestart = true;
}

// Data
CVector CRestart::HospitalRestartPoints[8];
CVector CRestart::PoliceRestartPoints[8];
CVector CRestart::OverridePosition;
float CRestart::HospitalRestartHeadings[8];
float CRestart::PoliceRestartHeadings[8];
