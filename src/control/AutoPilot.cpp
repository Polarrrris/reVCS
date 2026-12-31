// AutoPilot.cpp
#include "autopilotinl.h"
#include "carctrl.h"
#include "curves.h"
#include "entity.h"
#include "pathfind.h"
#include "pathnode.h"
#include "timer.h"
#include "vehicle.h"

#define LANE_WIDTH 5.0f

CAutoPilot::CAutoPilot()
	: m_pTargetCar(nil), m_nPathFindNodesCount(0), m_nSwitchDistance(0), m_vecDestinationCoors(0.0f, 0.0f, 0.0f),
	  m_vecCurveStartDir(0.0f, 0.0f, 0.0f), m_vecCurveEndDir(0.0f, 0.0f, 0.0f)
{
	m_nTimeEnteredCurve = 0;
	m_nTimeToSpendOnCurrentCurve = 1000;
	m_fCurveLength = 0.0f;
	m_fMaxTrafficSpeed = 10.0f;
	m_fCruiseSpeedMultiplier = 1.0f;
	m_fCurveProgress = 0.0f;
	m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
	m_nCarMission = MISSION_NONE;
	m_nTempAction = TEMPACT_NONE;
	m_nCruiseSpeed = 10;
	m_nHoverDistance = 10;
	m_nCruiseSpeedMultiplierType = 0;
	m_bSlowedDownBecauseOfCars = false;
	m_bSlowedDownBecauseOfPeds = false;
	m_bStayInCurrentLevel = false;
	m_bStayInFastLane = false;
	m_bIgnorePathfinding = false;
	m_nTimeToStartMission = m_nAntiReverseTimer = m_nTimeTempAction = CTimer::GetTimeInMilliseconds();
}

void
CAutoPilot::ModifySpeed(float speed)
{
	speed = Max(speed, 0.01f);
	float positionBetweenNodes =
		((float)CTimer::GetTimeInMilliseconds() - m_nTimeEnteredCurve) / m_nTimeToSpendOnCurrentCurve;
	m_fMaxTrafficSpeed = speed;
	CalculateCurveTime();
	m_nTimeEnteredCurve = CTimer::GetTimeInMilliseconds() - positionBetweenNodes * m_nTimeToSpendOnCurrentCurve;
}

void
CAutoPilot::RemoveOnePathNode()
{
	--m_nPathFindNodesCount;
	for (int16 i = 0; i < m_nPathFindNodesCount; i++)
		m_aPathFindNodesInfo[i] = m_aPathFindNodesInfo[i + 1];
}

// The curve to the next link begins
void
CAutoPilot::AdvanceRoute()
{
	m_nTimeEnteredCurve += m_nTimeToSpendOnCurrentCurve;
	m_aRoute[ROUTE_PREV] = m_aRoute[ROUTE_CURRENT];
	m_aRoute[ROUTE_CURRENT] = m_aRoute[ROUTE_NEXT];
	m_aRoute[ROUTE_NEXT] = m_aRoute[ROUTE_AFTERNEXT];
}

// The middle of a link of the route, moved sideways to the lane
void
CAutoPilot::GetRoutePoint(int32 n, CVector *point)
{
	CAutoPilotNode *node = &m_aRoute[n];
	CCarPathLink *link = &gpThePaths->m_carPathLinks[node->m_nPathNodeInfo];
	uint16 nodeId;
	CCarPathLinkNodes nodes;
	gpThePaths->FindNodesOfLink(link, &nodeId, &nodes);

	float laneOffset;
	if (link->numLeftLanes == 0)
		laneOffset = (2.0f * node->m_nLane + (1.0f - link->numRightLanes)) * (LANE_WIDTH / 2.0f);
	else if (link->numRightLanes == 0)
		laneOffset = (2.0f * node->m_nLane + (1.0f - link->numLeftLanes)) * (LANE_WIDTH / 2.0f);
	else
		laneOffset =
			(2.0f * node->m_nLane + 1.0f) * (LANE_WIDTH / 2.0f) + Max(nodes.node1->width, nodes.node2->width) / 16.0f;

	CVector pos1 = nodes.node1->GetPosition();
	CVector pos2 = nodes.node2->GetPosition();
	*point = (pos1 + pos2) * 0.5f;
	CVector side;
	//! MAYBE: y before x is needed for the match
	side.y = pos2.x - pos1.x;
	side.x = pos1.y - pos2.y;
	side.z = 0.0f;
	side *= laneOffset * node->m_nDirection / Sqrt(side.x * side.x + side.y * side.y);
	point->x += side.x;
	point->y += side.y;
	point->z = side.z;
}

void
CAutoPilot::GetCurvePoint(float t, CVector *position, CVector *speed)
{
	if (t > 1.2f)
		t = 1.2f;
	else if (t < 0.0f)
		t = 0.0f;
	CVector points[NUM_ROUTE_NODES];
	for (int32 i = 0; i < NUM_ROUTE_NODES; i++)
		GetRoutePoint(i, &points[i]);
	CCurves::CalcSplinePoint(points[0], points[1], points[2], points[3], m_vecCurveStartDir, m_vecCurveEndDir, t,
		m_fCurveLength, m_nTimeToSpendOnCurrentCurve, position, speed);
}

void
CAutoPilot::CalculateCurve()
{
	CVector points[NUM_ROUTE_NODES];
	for (int32 i = 0; i < NUM_ROUTE_NODES; i++)
		GetRoutePoint(i, &points[i]);
	m_fCurveLength = CCurves::CalcSplineLength(points[0], points[1], points[2], points[3]);
	m_vecCurveStartDir = points[2] - points[0];
	m_vecCurveEndDir = points[3] - points[1];
	m_vecCurveStartDir.z = 0.0f;
	m_vecCurveEndDir.z = 0.0f;
	m_vecCurveStartDir.Normalise();
	m_vecCurveEndDir.Normalise();
}

void
CAutoPilot::SetNextNode(CAutoPilotNode &next, CVehicle *vehicle, bool followPath)
{
	m_aRoute[ROUTE_NEXT] = next;
	CCarCtrl::PickNextNodeAccordingStrategy(vehicle, ROUTE_CURRENT, ROUTE_AFTERNEXT, followPath);
	CalculateCurve();
	CalculateCurveTime();

	CVector pos = vehicle->GetPosition();
	CVector points[NUM_ROUTE_NODES];
	for (int32 i = 0; i < NUM_ROUTE_NODES; i++)
		GetRoutePoint(i, &points[i]);
	float progress = CCurves::FindSplineProgress(points[0], points[1], points[2], points[3], pos);
	m_nTimeEnteredCurve = CTimer::GetTimeInMilliseconds() - m_nTimeToSpendOnCurrentCurve * progress;
}

void
CAutoPilot::SetRoute(CAutoPilotNode &current, CAutoPilotNode &next, CVehicle *vehicle, bool followPath)
{
	m_aRoute[ROUTE_PREV] = current;
	m_aRoute[ROUTE_CURRENT] = current;
	m_aRoute[ROUTE_NEXT] = next;
	CCarCtrl::PickNextNodeAccordingStrategy(vehicle, ROUTE_CURRENT, ROUTE_AFTERNEXT, followPath);
	CalculateCurve();
	CalculateCurveTime();

	CVector pos = vehicle->GetPosition();
	CVector points[NUM_ROUTE_NODES];
	for (int32 i = 0; i < NUM_ROUTE_NODES; i++)
		GetRoutePoint(i, &points[i]);
	float progress = CCurves::FindSplineProgress(points[0], points[1], points[2], points[3], pos);
	m_nTimeEnteredCurve = CTimer::GetTimeInMilliseconds() - m_nTimeToSpendOnCurrentCurve * progress;
}

void
CAutoPilot::UpdateTimeEnteredCurve()
{
	m_nTimeEnteredCurve = CTimer::GetTimeInMilliseconds() - m_nTimeToSpendOnCurrentCurve * m_fCurveProgress;
}

void
CAutoPilot::SetTargetCar(CVehicle *vehicle, CVehicle *target)
{
	if (m_pTargetCar)
		m_pTargetCar->CleanUpOldReference((CEntity **)&m_pTargetCar);
	m_pTargetCar = target;
	if (m_pTargetCar)
		m_pTargetCar->RegisterReference((CEntity **)&m_pTargetCar);
}

void
CAutoPilot::SetDestinationCoors(CVehicle *vehicle, const CVector &coors)
{
	m_vecDestinationCoors = coors;
}

void
CAutoPilot::SetSwitchDistance(uint8 distance)
{
	m_nSwitchDistance = distance;
}
