// Commands of the scripts: Paths. See Script.cpp for the table
#include "commands.h"

// 121 SWITCH_ROADS_ON
int32
CRunningScript::CommandSwitchRoadsOn(int32 command)
{
	float infX, infY, supX, supY;
	CollectParameters(&m_nIp, 6);
	infX = GET_FLOAT_PARAM(0);
	infY = GET_FLOAT_PARAM(1);
	float infZ = GET_FLOAT_PARAM(2);
	supX = GET_FLOAT_PARAM(3);
	supY = GET_FLOAT_PARAM(4);
	float supZ = GET_FLOAT_PARAM(5);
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
	gpThePaths->SwitchRoadsOffInArea(infX, supX, infY, supY, infZ, supZ, false);
	return 0;
}

// 122 SWITCH_ROADS_OFF
int32
CRunningScript::CommandSwitchRoadsOff(int32 command)
{
	float infX, infY, supX, supY;
	CollectParameters(&m_nIp, 6);
	infX = GET_FLOAT_PARAM(0);
	infY = GET_FLOAT_PARAM(1);
	float infZ = GET_FLOAT_PARAM(2);
	supX = GET_FLOAT_PARAM(3);
	supY = GET_FLOAT_PARAM(4);
	float supZ = GET_FLOAT_PARAM(5);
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
	gpThePaths->SwitchRoadsOffInArea(infX, supX, infY, supY, infZ, supZ, true);
	return 0;
}

// 151 SWITCH_PED_ROADS_ON
int32
CRunningScript::CommandSwitchPedRoadsOn(int32 command)
{
	CollectParameters(&m_nIp, 6);
	float infX = GET_FLOAT_PARAM(0);
	float infY = GET_FLOAT_PARAM(1);
	float infZ = GET_FLOAT_PARAM(2);
	float supX = GET_FLOAT_PARAM(3);
	float supY = GET_FLOAT_PARAM(4);
	float supZ = GET_FLOAT_PARAM(5);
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
	gpThePaths->SwitchPedRoadsOffInArea(infX, supX, infY, supY, infZ, supZ, false);
	return 0;
}

// 152 SWITCH_PED_ROADS_OFF
int32
CRunningScript::CommandSwitchPedRoadsOff(int32 command)
{
	CollectParameters(&m_nIp, 6);
	float infX = GET_FLOAT_PARAM(0);
	float infY = GET_FLOAT_PARAM(1);
	float infZ = GET_FLOAT_PARAM(2);
	float supX = GET_FLOAT_PARAM(3);
	float supY = GET_FLOAT_PARAM(4);
	float supZ = GET_FLOAT_PARAM(5);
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
	gpThePaths->SwitchPedRoadsOffInArea(infX, supX, infY, supY, infZ, supZ, true);
	return 0;
}

// 1B4 GET_CLOSEST_CHAR_NODE
int32
CRunningScript::CommandGetClosestCharNode(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 3);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	int32 node = gpThePaths->FindNodeClosestToCoors(CVector(x, y, z), 1, 800.0f, true, false, false, false);
	CVector pos = gpThePaths->m_pathNodes[node].GetPosition();
	//! @bug without a node element -1 is read, in front of the array, as in FindNodeCoorsForScript
	PC_ONLY(if (node < 0) pos = CVector(0.0f, 0.0f, 0.0f);)
	ScriptParams[0] = *(int32 *)&pos.x;
	ScriptParams[1] = *(int32 *)&pos.y;
	ScriptParams[2] = *(int32 *)&pos.z;
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 1B5 GET_CLOSEST_CAR_NODE
int32
CRunningScript::CommandGetClosestCarNode(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 3);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	int32 node = gpThePaths->FindNodeClosestToCoors(CVector(x, y, z), 0, 800.0f, true, true, false, false);
	CVector pos = gpThePaths->FindNodeCoorsForScript(node);
	ScriptParams[0] = *(int32 *)&pos.x;
	ScriptParams[1] = *(int32 *)&pos.y;
	ScriptParams[2] = *(int32 *)&pos.z;
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 22F SWITCH_PED_ROADS_OFF_ANGLED
int32
CRunningScript::CommandSwitchPedRoadsOffAngled(int32 command)
{
	CollectParameters(&m_nIp, 7);
	gpThePaths->SwitchRoadsInAngledArea(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3),
		GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5), GET_FLOAT_PARAM(6), 0, 0);
	return 0;
}

// 25B GET_CLOSEST_CAR_NODE_WITH_HEADING
int32
CRunningScript::CommandGetClosestCarNodeWithHeading(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 3);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	int node = gpThePaths->FindNodeClosestToCoors(CVector(x, y, z), 0, 800.0f, true, true, false, false);
	CVector pos = gpThePaths->FindNodeCoorsForScript(node);
	ScriptParams[0] = *(int32 *)&pos.x;
	ScriptParams[1] = *(int32 *)&pos.y;
	ScriptParams[2] = *(int32 *)&pos.z;
	SET_FLOAT_PARAM(3, gpThePaths->FindNodeOrientationForCarPlacement(node));
	StoreParameters(&m_nIp, 4);
	return 0;
}

// 293 MARK_ROADS_BETWEEN_LEVELS
int32
CRunningScript::CommandMarkRoadsBetweenLevels(int32 command)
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
	gpThePaths->MarkRoadsBetweenLevelsInArea(infX, supX, infY, supY, infZ, supZ);
	return 0;
}

// 2E8 GET_CLOSEST_STRAIGHT_ROAD
int32
CRunningScript::CommandGetClosestStraightRoad(int32 command)
{
	float x, y, z;
	float angle;
	CollectParameters(&m_nIp, 5);
	int node1, node2;
	gpThePaths->FindNodePairClosestToCoors(GET_VECTOR_PARAM(0), PATH_CAR, &node1, &node2, &angle, GET_FLOAT_PARAM(3),
		GET_FLOAT_PARAM(4), true, true, false);
	if (node1 == -1) {
		SET_FLOAT_PARAM(0, 0.0f);
		SET_FLOAT_PARAM(1, 0.0f);
		SET_FLOAT_PARAM(2, 0.0f);
		SET_FLOAT_PARAM(3, 0.0f);
		SET_FLOAT_PARAM(4, 0.0f);
		SET_FLOAT_PARAM(5, 0.0f);
		SET_FLOAT_PARAM(6, 0.0f);
	} else {
		CVector pos = gpThePaths->FindNodeCoorsForScript(node1);
		ScriptParams[0] = *(int32 *)&pos.x;
		ScriptParams[1] = *(int32 *)&pos.y;
		ScriptParams[2] = *(int32 *)&pos.z;
		pos = gpThePaths->FindNodeCoorsForScript(node2);
		ScriptParams[3] = *(int32 *)&pos.x;
		ScriptParams[4] = *(int32 *)&pos.y;
		ScriptParams[5] = *(int32 *)&pos.z;
		SET_FLOAT_PARAM(6, angle);
	}
	StoreParameters(&m_nIp, 7);
	return 0;
}

// 2F5 GET_NTH_CLOSEST_CAR_NODE
int32
CRunningScript::CommandGetNthClosestCarNode(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	int32 node = gpThePaths->FindNthNodeClosestToCoors(
		CVector(x, y, z), PATH_CAR, 999999.9f, true, true, ScriptParams[3] - 1, false);
	CVector pos = gpThePaths->FindNodeCoorsForScript(node);
	SET_VECTOR_PARAM(0, pos);
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 2F6 GET_NTH_CLOSEST_CHAR_NODE
int32
CRunningScript::CommandGetNthClosestCharNode(int32 command)
{
	CVector offset, pos;
	float x, y, z;
	CollectParameters(&m_nIp, 4);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	int32 node = gpThePaths->FindNthNodeClosestToCoors(
		CVector(x, y, z), PATH_PED, 999999.9f, true, true, ScriptParams[3] - 1, false);
	PC_ONLY(if (node < 0) offset = CVector(0.0f, 0.0f, 0.0f); else) // as FindNodeCoorsForScript
	offset = gpThePaths->m_pathNodes[node].GetPosition();
	SET_VECTOR_PARAM(0, offset);
	StoreParameters(&m_nIp, 3);
	return 0;
}

// 4C4 GET_CLOSEST_BOAT_NODE
// name: Sanny Builder library
int32
CRunningScript::CommandGetClosestWaterNode(int32 command)
{
	float x, y, z;
	CollectParameters(&m_nIp, 3);
	x = GET_FLOAT_PARAM(0);
	y = GET_FLOAT_PARAM(1);
	z = GET_FLOAT_PARAM(2);
	z = GetGroundZ(x, y, z);
	int32 node = gpThePaths->FindNodeClosestToCoors(CVector(x, y, z), 0, 800.0f, true, true, false, 1, false);
	CVector pos = gpThePaths->FindNodeCoorsForScript(node);
	SET_VECTOR_PARAM(0, pos);
	StoreParameters(&m_nIp, 3);
	return 0;
}
