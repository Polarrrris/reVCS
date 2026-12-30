// CFerry. Class of Liberty City Stories: VCS has no function and no vtable of it, only other files still name it. No
// offsets given, none can be proved here
#pragma once
#include "vehicle.h"
#include "ptrlist.h"
enum { FERRY_DOOR_CLOSED, FERRY_DOOR_OPENING, FERRY_DOOR_OPEN, FERRY_DOOR_CLOSING };
// names ours
enum { FERRY_POS_LIGHT_FRONT, FERRY_POS_LIGHT_REAR, FERRY_POS_CHIMNEY, FERRY_POS_CAR_ENTRY, FERRY_POS_PED_ENTRY };
enum { NUM_FERRYS = 2, NUM_FERRY_NODES = 5, NUM_FERRY_WAKE_POINTS = 64 };
enum { FERRY_COL_UNDOCKED, FERRY_COL_DOCKED }; // names ours
struct CFerryNode {
	float x, y, z;
	float t;
}; // position, xy-distance from the start of the path; 0x10 bytes
struct CFerryInterpolationLine {
	uint8 type;
	float time, position, speed, acceleration;
}; // 0x14 bytes
struct CFerryPath { // name ours, the same as the track of the trains
	float totalLength;
	float totalDuration;
	int16 numPathNodes;
	CFerryNode *pPathNodes;
	CFerryInterpolationLine *aLineBits;
};
class CFerry;
struct CFerryData { // name ours
	CFerryPath *pPaths[1];  // one for each pair of ferries
	float FerryPosition[NUM_FERRYS];
	float FerrySpeed[NUM_FERRYS];
	CFerry *apFerrys[NUM_FERRYS];
	bool4 bDisabled;
	uint16 nNumWakePoints[NUM_FERRYS];
	CVector2D avec2dWakePoints[NUM_FERRYS][NUM_FERRY_WAKE_POINTS];
	float afWakePointLifeTime[NUM_FERRYS][NUM_FERRY_WAKE_POINTS];
};
class CFerry : public CVehicle {
public:
	enum eSpaceUse { SPACE_CAR, SPACE_PED }; // enumerators ours
	enum eSpaceStyle { SPACE_NORMAL, SPACE_MIRRORED };
	int16 m_nFerryId;
	int16 m_isFarAway;
	int16 m_nCurPathNode;
	float m_fSpeed;
	bool m_bDocked;
	uint32 m_nDoorTimer;
	uint32 m_nTimeUndocked;  // the last time it was not docked
	int16 m_nDoorState;
	bool m_bArriving;  // name ours
	uint8 m_nSkipState;  // 1: skip to the next dock, 2: done, turn round
	uint32 m_nTime;   // position in the time table
	int32 m_nDoorSide;
	CVector m_vecDirection;  // to the next node
	CColModel *m_pColModel;  // that of the model
	uint8 m_nCollisionType;
	CDoor Doors[4];
	RslNode *m_aFerryNodes[NUM_FERRY_NODES];
	uint8 m_bRendered;
	uint8 m_bHornPlayed;

	static CFerryData *mspInst;

	CFerry(int32 id, uint8 CreatedBy);
	virtual ~CFerry();
	virtual void SetModelIndex(uint32 id);
	virtual void ProcessControl();
	virtual void PreRender();
	virtual void Render();
	virtual void OpenDoor();
	virtual bool IsDoorClosed();
	void CloseDoor();
	bool IsDoorOpen();
	bool IsDocked();
	void CompleteDorrMovement();
	void OpenFerryDoor(float ratio);
	void FerryHitStuff(CPtrList &list);
	CVector GetBoardingSpace(eSpaceUse use, eSpaceStyle style, uint8 index);
	void SkipFerryToNextDock();
	void PruneWakeTrail();
	void AddWakePoint(CVector point);
	void PlayArrivedHorn();
	static void SetData(CFerryData *data); // name ours
	static void InitFerrys();
	static void UpdateFerrys();
	static void SwitchFerryCollision(int32 type);
	static void RenderAllRemaning();
	static CFerry *GetClosestFerry(float x, float y);
	static void DissableFerryPath(int32 path);
	static void EnableFerryPath(int32 path);
};
