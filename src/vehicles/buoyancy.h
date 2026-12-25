// cBuoyancy (Buoyancy.cpp)
#pragma once
#include "physical.h"
class CVehicle;
enum tWaterLevel { FLOATER_ABOVE_WATER, FLOATER_IN_WATER, FLOATER_UNDER_WATER };
class cBuoyancy { public:	// names from Vice City; all offsets ok, the order is new in VCS
	float m_volumeUnderWater;	// 0x00
	CVector m_position;		// 0x10
	CMatrix m_matrix;		// 0x20
	CVector m_positionZ;		// 0x70
	CVector m_impulsePoint;		// 0x80
	float m_waterlevel;		// 0x90
	float m_buoyancy;		// 0x94
	CVector m_dimMax;		// 0xA0
	CVector m_dimMin;		// 0xB0
	float m_numPartialVolumes;	// 0xC0
	bool m_haveVolume;		// 0xC4
	RslV3 m_step;			// 0xC8
	RslV3 m_stepRatio;		// 0xD4
	bool m_isBoat;			// 0xE0, only read: never set in VCS

	cBuoyancy() {}
	bool ProcessBuoyancy(CPhysical *phys, float buoyancy, CVector *point, CVector *impulse);
	bool ProcessBuoyancyBoat(CVehicle *phys, float buoyancy, CVector *point, CVector *impulse, bool bNoTurnForce);
	void PreCalcSetup(CPhysical *phys, float buoyancy);
	void SimpleCalcBuoyancy();
	float SimpleSumBuoyancyData(CVector waterLevel, tWaterLevel waterPosition);
	void FindWaterLevel(const CVector &zpos, CVector *waterLevel, tWaterLevel *waterPosition);
	void FindWaterLevelNorm(const CVector &zpos, CVector *waterLevel, tWaterLevel *waterPosition, CVector *normal);
	bool CalcBuoyancyForce(CPhysical *phys, CVector *point, CVector *impulse);
};
extern cBuoyancy mod_Buoyancy;
