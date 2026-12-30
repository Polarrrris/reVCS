// CTrain. Class of Liberty City Stories: VCS has no function and no vtable of it, only other files still name it. No
// offsets given, none can be proved here
#pragma once
#include "vehicle.h"
#include "ptrlist.h"
enum { TRACK_ELTRAIN, TRACK_SUBWAY };
enum { TRAIN_DOOR_CLOSED, TRAIN_DOOR_OPENING, TRAIN_DOOR_OPEN, TRAIN_DOOR_CLOSING };
enum { TRAIN_POS_LIGHT_FRONT, TRAIN_POS_LIGHT_REAR, TRAIN_POS_LEFT_ENTRY, TRAIN_POS_MID_ENTRY, TRAIN_POS_RIGHT_ENTRY };
enum eTrainNodes { TRAIN_DOOR_LHS = 1, TRAIN_DOOR_RHS, NUM_TRAIN_NODES };
struct CTrainNode {
	float x, y, z;
	float t;
}; // position, xy-distance from the start of the track; 0x10 bytes
struct CTrainInterpolationLine {
	uint8 type;
	float time, position, speed, acceleration;
}; // 0x14 bytes
struct CTrainTrack { // name ours
	float totalLength;
	float totalDuration;
	int16 numTrackNodes;
	CTrainNode *pTrackNodes;
	CTrainInterpolationLine *aLineBits;
};
struct CTrainData { // name ours
	CVector aStationCoors[3];
	CVector aStationCoors_S[4];
	CTrainTrack *pTracks[2]; // indexed with TRACK_*
	float EngineTrackPosition[2];
	float EngineTrackSpeed[2];
	float EngineTrackPosition_S[4];
	float EngineTrackSpeed_S[4];
};
class CTrain : public CVehicle {
public:
	float m_fWagonPosition;
	int16 m_nWagonId;
	int16 m_isFarAway;  // don't update so often
	int16 m_nCurTrackNode;
	int16 m_nWagonGroup;
	float m_fSpeed;
	bool m_bProcessDoor;
	bool m_bTrainStopping;
	bool m_bIsFirstWagon;
	bool m_bIsLastWagon;
	int32 m_nTrackId;
	uint32 m_nDoorTimer;
	int16 m_nDoorState;
	RslNode *m_aTrainNodes[NUM_TRAIN_NODES];

	static CTrainData *mspInst;

	CTrain(int32 id, uint8 CreatedBy);
	virtual ~CTrain();
	virtual void SetModelIndex(uint32 id);
	virtual void ProcessControl();
	virtual void PreRender();
	virtual void Render();
	void AddPassenger(CPed *ped);
	void OpenTrainDoor(float ratio);
	void TrainHitStuff(CPtrList &list);
	static void SetData(CTrainData *data); // name ours
	static void InitTrains();
	static void UpdateTrains();
	static CTrainNode *GetNearestTrainNode(CVector pos);
};
CVehicle *FindPlayerTrain();
