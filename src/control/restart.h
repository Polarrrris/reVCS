// Restart points after death and arrest
#pragma once
#include "vector.h"
enum { NUM_RESTART_POINTS = 8 };
class CRestart { public:
	static uint8 OverrideHospitalLevel;
	static uint8 OverridePoliceStationLevel;
	static uint8 bFadeInAfterNextDeath;	// read in the wasted state of CGameLogic::Update
	static uint8 bFadeInAfterNextArrest;
	static uint8 bOverrideRestart;
	static CVector OverridePosition;
	static float OverrideHeading;
	static CVector HospitalRestartPoints[NUM_RESTART_POINTS];
	static float HospitalRestartHeadings[NUM_RESTART_POINTS];
	static uint16 NumberOfHospitalRestarts;
	static CVector PoliceRestartPoints[NUM_RESTART_POINTS];
	static float PoliceRestartHeadings[NUM_RESTART_POINTS];
	static uint16 NumberOfPoliceRestarts;

	static void Initialise();
	static void AddHospitalRestartPoint(const CVector &pos, float heading);
	static void AddPoliceRestartPoint(const CVector &pos, float heading);
	static void OverrideNextRestart(const CVector &pos, float heading);
	static void FindClosestHospitalRestartPoint(const CVector &pos, CVector *outPos, float *outHeading);
	static void FindClosestPoliceRestartPoint(const CVector &pos, CVector *outPos, float *outHeading);
};
