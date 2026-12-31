// CAutoPilot
#pragma once
#include "vector.h"
#include "timer.h"
class CVehicle;
struct CPathNode;
enum { NUM_PATH_NODES_IN_AUTOPILOT = 8 };
enum eCarMission {
	MISSION_NONE,
	MISSION_CRUISE,
	MISSION_RAMPLAYER_FARAWAY,
	MISSION_RAMPLAYER_CLOSE,
	MISSION_BLOCKPLAYER_FARAWAY,
	MISSION_BLOCKPLAYER_CLOSE,
	MISSION_BLOCKPLAYER_HANDBRAKESTOP,
	MISSION_WAITFORDELETION,
	MISSION_GOTOCOORDS,
	MISSION_GOTOCOORDS_STRAIGHT,
	MISSION_EMERGENCYVEHICLE_STOP,
	MISSION_STOP_FOREVER,
	MISSION_GOTOCOORDS_ACCURATE,
	MISSION_GOTO_COORDS_STRAIGHT_ACCURATE,
	MISSION_GOTOCOORDS_ASTHECROWSWIMS,
	MISSION_RAMCAR_FARAWAY,
	MISSION_RAMCAR_CLOSE,
	MISSION_BLOCKCAR_FARAWAY,
	MISSION_BLOCKCAR_CLOSE,
	MISSION_BLOCKCAR_HANDBRAKESTOP,
	MISSION_HELI_FLYTOCOORS,
	MISSION_ATTACKPLAYER,
	MISSION_PLANE_FLYTOCOORS,
	MISSION_HELI_LAND,
	MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_1,
	MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_2,
	MISSION_BLOCKPLAYER_FORWARDANDBACK,
	// names ours from here
	MISSION_HELI_ATTACKTARGETCAR,
	MISSION_HELI_OUTOFCONTROL, // shot down
	MISSION_29,
	MISSION_HELI_FLEEPLAYER,
	MISSION_31,
	MISSION_32, // the police helicopter that flies past
	MISSION_PLANE_ATTACKPLAYER, // only the Harrier
	MISSION_PLANE_OUTOFCONTROL, // shot down
	MISSION_PLANE_FLYPAST,
	MISSION_36
};
enum eCarTempAction {
	TEMPACT_NONE,
	TEMPACT_WAIT,
	TEMPACT_REVERSE,
	TEMPACT_HANDBRAKETURNLEFT,
	TEMPACT_HANDBRAKETURNRIGHT,
	TEMPACT_HANDBRAKESTRAIGHT,
	TEMPACT_TURNLEFT,
	TEMPACT_TURNRIGHT,
	TEMPACT_GOFORWARD,
	TEMPACT_SWERVELEFT,
	TEMPACT_SWERVERIGHT
};
enum eCarDrivingStyle {
	DRIVINGSTYLE_STOP_FOR_CARS,
	DRIVINGSTYLE_SLOW_DOWN_FOR_CARS,
	DRIVINGSTYLE_AVOID_CARS,
	DRIVINGSTYLE_PLOUGH_THROUGH,
	DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS
};
// One step of the planned route. VCS plans one node further ahead than LCS
struct CAutoPilotNode {
	int16 m_nRouteNode;
	int16 m_nPathNodeInfo;
	int8 m_nDirection;
	int8 m_nLane; // size 6
	CAutoPilotNode()
	{
		m_nRouteNode = 0;
		m_nPathNodeInfo = 0;
		m_nDirection = 0;
		m_nLane = 0;
	}
};
// 0x2D1370 moves every entry one place down
enum { ROUTE_PREV, ROUTE_CURRENT, ROUTE_NEXT, ROUTE_AFTERNEXT, NUM_ROUTE_NODES };
class CAutoPilot {
public: // 0x180 in CVehicle, size 0xA0
	CPathNode *m_aPathFindNodesInfo[NUM_PATH_NODES_IN_AUTOPILOT]; // 0x00 ok
	CAutoPilotNode m_aRoute[NUM_ROUTE_NODES]; // 0x20 ok
	CVehicle *m_pTargetCar;  // 0x38 ok
	int16 m_nPathFindNodesCount; // 0x3C ok
	uint8 m_nSwitchDistance; // 0x3E ok
	CVector m_vecDestinationCoors; // 0x40 ok
	// 0x50	two points written together with the curve length (0x2D17E8), probably the ends of the straight part
	CVector m_vecCurveStartDir;
	CVector m_vecCurveEndDir; // 0x60
	int32 m_nTimeEnteredCurve; // 0x70 ok
	int32 m_nTimeToSpendOnCurrentCurve; // 0x74 ok
	uint32 m_nAntiReverseTimer; // 0x78 ok
	uint32 m_nTimeToStartMission; // 0x7C ok
	uint32 m_nTimeTempAction; // 0x80 ok
	float m_fCurveLength;  // 0x84 new
	float m_fMaxTrafficSpeed; // 0x88 ok
	float m_fCruiseSpeedMultiplier; // 0x8C ok
	float m_fCurveProgress;  // 0x90 new: result of 0x47FC60
	int8 m_nDrivingStyle;  // 0x94 ok
	int8 m_nCarMission;  // 0x95 ok
	int8 m_nTempAction;  // 0x96 ok
	int8 m_nCruiseSpeed;  // 0x97 ok
	uint8 m_nCruiseSpeedMultiplierType; // 0x98 ok
	uint8 m_nHoverDistance;  // 0x99 new, 10 in the constructor
	bool m_bSlowedDownBecauseOfCars : 1; // bits 16 to 20 of the word at 0x98
	bool m_bSlowedDownBecauseOfPeds : 1;
	bool m_bStayInCurrentLevel : 1;
	bool m_bStayInFastLane : 1;
	bool m_bIgnorePathfinding : 1;

	CAutoPilot();   // 0x2D1120, not inline in VCS
	int8 GetCarMission() { return m_nCarMission; }
	int8 GetTempAction() { return m_nTempAction; }
	void SetCarMission(int32 mission) { m_nCarMission = mission; }
	void SetCarMission(int8 mission) { m_nCarMission = mission; } // CommandSetCarMission
	void SetTempAction(int32 action) { m_nTempAction = action; }
	// name ours, CPlayerPed::KeepAreaAroundPlayerClear
	void SetTempAction(int32 action, uint32 duration)
	{
		m_nTempAction = action;
		m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + duration;
	}
	void SetTimeTempAction(uint32 time) { m_nTimeTempAction = time; }
	CVector &GetDestinationCoors() { return m_vecDestinationCoors; }
	CVehicle *GetTargetCar() { return m_pTargetCar; }
	uint8 GetSwitchDistance() { return m_nSwitchDistance; }
	uint32 GetTimeTempAction() { return m_nTimeTempAction; }
	uint32 GetAntiReverseTimer() { return m_nAntiReverseTimer; }
	uint32 GetTimeToStartMission() { return m_nTimeToStartMission; }
	float GetCruiseSpeedMultiplier() { return m_fCruiseSpeedMultiplier; }
	void SetCruiseSpeedMultiplier(float mult) { m_fCruiseSpeedMultiplier = mult; }
	int8 GetCruiseSpeedMultiplierType() { return m_nCruiseSpeedMultiplierType; }
	bool GetIgnorePathfinding() { return m_bIgnorePathfinding; }
	bool GetStayInCurrentLevel() { return m_bStayInCurrentLevel; }
	void SetStayInCurrentLevel(bool stay) { m_bStayInCurrentLevel = stay; }
	void SetStayInFastLane(bool bOn) { m_bStayInFastLane = bOn; }
	bool GetStayInFastLane() { return m_bStayInFastLane; }
	bool GetSlowedDownBecauseOfCars() { return m_bSlowedDownBecauseOfCars; }
	bool GetSlowedDownBecauseOfPeds() { return m_bSlowedDownBecauseOfPeds; }
	int8 GetDrivingStyle() { return m_nDrivingStyle; }
	int8 GetCruiseSpeed() { return m_nCruiseSpeed; }
	void SetDrivingStyle(int32 style) { m_nDrivingStyle = style; }
	void SetCruiseSpeed(int32 speed) { m_nCruiseSpeed = speed; }
	void SetAntiReverseTimer(uint32 time) { m_nAntiReverseTimer = time; }
	void SetTimeToStartMission(uint32 time) { m_nTimeToStartMission = time; }
	void SetSlowedDownBecauseOfCars(bool on) { m_bSlowedDownBecauseOfCars = on; }
	void SetSlowedDownBecauseOfPeds(bool on) { m_bSlowedDownBecauseOfPeds = on; }
	void ModifySpeed(float speed);
	void SetPathFindNodesCount(int16 count) { m_nPathFindNodesCount = count; }
	int16 GetPathFindNodesCount() { return m_nPathFindNodesCount; }
	void RemoveOnePathNode();
	CAutoPilotNode &GetRouteNode(int32 n) { return m_aRoute[n]; }
	// 0x2D13D0, this and the next ones: names ours. Point in the lane at the middle of link n (0 to 3) of the route
	void GetRoutePoint(int32 n, CVector *point);
	void GetCurvePoint(float t, CVector *position, CVector *speed); // 0x2D16A8, t from 0 to 1
	void CalculateCurve();  // 0x2D17E8, sets the length and the two directions
	void SetNextNode(CAutoPilotNode &next, CVehicle *vehicle, bool = false); // 0x2D1A20
	// 0x2D1BC0, asks CCarCtrl for the fourth node
	void SetRoute(CAutoPilotNode &current, CAutoPilotNode &next, CVehicle *vehicle, bool followPath);
	// 0x2D1370 (the table calls it CCarCtrl::BoatWithTallMast), moves every entry of the route one place down
	void AdvanceRoute();
	void UpdateTimeEnteredCurve(); // 0x2D1D90, from m_fCurveProgress
	float GetCurveProgress(); // 0x47FC60, inline in autopilotinl.h
	void CalculateCurveTime(); // 0x47FCC8, inline in autopilotinl.h; from the length and m_fMaxTrafficSpeed
	void SetTargetCar(CVehicle *vehicle, CVehicle *target); // 0x2D1DF0 (name ours)
	void SetDestinationCoors(CVehicle *vehicle, const CVector &coors); // 0x2D1E40 (name ours)
	void SetSwitchDistance(uint8 distance); // 0x2D1E68 (name ours)
};
