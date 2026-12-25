// CPlane: the planes that follow the flight path (constructor 0x22C718, vtable 0x4901C8). Offsets from ProcessControl (0x22D418)
// CAirplane: the planes that can be flown, new in VCS (constructor 0x3F4C68, vtable 0x491848). The names of the class and of its members are ours
#pragma once
#include "vehicle.h"
class CPlane;
#include "scriptpath.h"	// CPlaneNode
#include "fluff.h"	// CPlaneTrails, CPlaneBanners
struct CPlaneInterpolationLine { uint8 type; float time, position, speed, acceleration; };	// 0x14 bytes
struct CPlaneData {	// name ours
	CPlane *apPlanes[3];		// 0x00
	float TotalLengthOfFlightPath;	// 0x0C
	float TakeOffPoint;		// 0x10
	float LandingPoint;		// 0x14
	float TotalDurationOfFlightPath;	// 0x18
	float PlanePathPosition[3];	// 0x1C
	float OldPlanePathPosition[3];	// 0x28
	float PlanePathSpeed[3];	// 0x34
	int32 NumPathNodes;		// 0x40
	CPlaneNode *pPathNodes;		// 0x44
	CPlaneInterpolationLine aPlaneLineBits[6];	// 0x48
};
class CPlane : public CVehicle { public:	// size 0x3D0
	int16 m_nPlaneId;		// 0x3B0 ok
	int16 m_isFarAway;		// 0x3B2 ok
	int16 m_nCurPathNode;		// 0x3B4 ok
	float m_fSpeed;			// 0x3B8 ok
	uint32 m_nFrameWhenHit;		// 0x3BC ok
	uint8 m_bHasBeenHit;		// 0x3C0 ok
	uint8 m_bRendered;		// 0x3C1 ok, name ours: set by Render, cleared by RenderAllRemaning

	static CPlaneData *mspInst;

	CPlane(int32 id, uint8 CreatedBy);
	virtual ~CPlane();
	virtual void SetModelIndex(uint32 id);
	virtual void DeleteRslObject();
	virtual void ProcessControl();
	virtual void PreRender();
	virtual void Render();
	virtual void FlagToDestroyWhenNextProcessed() { bRemoveFromWorld = true; }
	static void RenderAllRemaning();
	static void SetData(CPlaneData *data);	// 0x261BB8, name ours
	static void InitPlanes();
	static void UpdatePlanes();
	static bool TestRocketCollision(CVector *rocketPos);
};
// Members that NetAirplane.cpp, AudioVehicles.cpp and Vehicle.cpp still use as unk_OFFSET have both names
class CAirplane : public CAutomobile { public:	// size 0x8B0 (operator new in DoPlaneGenerationAndRemoval)
	union { float m_fYawInput, unk_820; };		// 0x820 to 0x82C: the control inputs, names ours as in CHeli
	union { float m_fPitchInput, unk_824; };
	union { float m_fRollInput, unk_828; };
	union { float m_fThrottleInput, unk_82C; };
	float unk_830;			// 1.0
	int32 unk_834;
	int32 unk_838;			// milliseconds of a stall (CVehicle::FlyingControl)
	float unk_83C;			// heading at its creation
	float unk_840;			// 15.0, the height it is created at
	float unk_844;			// 25.0
	float unk_848;			// 20.0, the height it is created at
	float unk_84C, unk_850;		// heading
	int32 unk_854, unk_858;
	union { float m_fPropSpeed, unk_85C; };	// 0x85C, name ours
	float m_fPropAngle;		// 0x860, name ours
	union { float m_fLandingGearStatus, unk_864; };	// 0x864, name ours: 0 down, 1 up, between them it goes up, below 0 (-1 to 0) it goes down
	uint32 m_nDamageWave;		// 0x868, name ours: runs with the time, for the engine that fails and catches again
	uint8 unk_86C;			// 16
	int32 unk_870, unk_874;		// 0
	uint8 unk_878[8];
	uint8 m_bSmokeEjectorOn;	// 0x880, name ours: the coloured smoke behind the plane
	CVector unk_890;		// the place of the last damage, as it seems (VehicleDamage)
	float unk_8A0;			// -1.0

	// names ours
	static int32 GenPlane_ModelIndex;	// 0x4CD664
	static int32 GenPlane_Status;		// 0x48A228
	static uint32 GenPlane_LastTimeGenerated;	// 0x48A22C
	static bool GenPlane_Active;		// 0x48A230

	CAirplane(int32 id, uint8 CreatedBy);
	virtual ~CAirplane();
	virtual void ProcessControl();		// 0x3F50E8
	virtual void PreRender();		// 0x3F6418
	virtual void Render();			// 0x3F8058
	virtual void ProcessControlInputs(uint8 pad);	// 0x3F5300
	virtual bool IsDoorMissing(eDoors door);	// 0x3F9C40
	virtual void BlowUpCar(CEntity *culprit, bool unk = false);	// 0x3F97B8
	virtual bool SetUpWheelColModel(CColModel *) { return false; }	// 0x47EF28
	virtual void BurstTyre(uint8, bool) {}	// 0x47EF30
	virtual bool CanPedJumpOutCar();	// 0x3F9C68
	virtual void VehicleDamage(float impulse, uint16 damagedPiece, CEntity *culprit = nil, CVector *from = nil, CVector *to = nil, eWeaponType weapon = WEAPONTYPE_RAMMEDBYCAR);	// 0x3F81B8
	virtual void unk_vtDC();		// 0x3F5B40: the propeller, the damage and flying
	virtual void Fix();			// vtable 0xE0
	virtual void SetupDamageAfterLoad();	// vtable 0xE4

	// names ours
	void SetGearUp();		// 0x3F8830
	void SetGearDown();		// 0x3F8880
	static void FindPlaneCreationCoors(CVector *pos, CVector *dest, float *heading, float *height, bool bigPlane);	// 0x3F88B8
	static int32 CountPlanesAndHelis();	// 0x3F8C40
	static bool AreWeInNoPlaneZone();	// 0x3F8CE0
	static bool AreWeInNoBigPlaneZone();	// 0x3F8EB8
	static void DoPlaneGenerationAndRemoval();	// 0x3F8FF0
};
