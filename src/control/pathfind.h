// Member functions from the symbol table, return types as in Vice City (int32 where unknown)
#pragma once
#include "pathnode.h"
#include "ped.h"
enum { PATH_CAR, PATH_PED };
struct CCarPathLink { // size 0x4 ok. Position, direction and width are computed from the two nodes now
	uint16 pathNodeIndex : 14, trafficLightType : 2; // 0x0 ok
	uint8 numLeftLanes : 3, numRightLanes : 3, trafficLightDirection : 1, unk_02_7 : 1; // 0x2 ok
	uint8 unk_03;
	uint8 GetWidth(); // 0x266B70, name ours: the larger one of the two nodes
	CVector GetPosition(); // 0x266BC0, name ours: the middle between the two nodes
	void GetDirection(int8 *dirX, int8 *dirY); // 0x266CF0, name ours: hundredths
	float GetLaneOffset() { return GetWidth() / (2 * 8.0f * 5.0f); } // 5.0f: LANE_WIDTH
	float OneWayLaneOffset();
	// names ours; spelled with two returns (movn)
	bool HasNoLeftLanes()
	{
		if (numLeftLanes == 0)
			return true;
		return false;
	}
	bool HasNoRightLanes()
	{
		if (numRightLanes == 0)
			return true;
		return false;
	}
};
struct CCarPathLinkNodes { // size 0x14, name ours: result of CPathFind::FindNodesOfLink
	CCarPathLink *link; // 0x0
	CPathNode *node1, *node2; // 0x4
	uint16 nodeId1, nodeId2; // 0xC
	uint16 linkId; // 0x10
};
class CPathFind {
public:
	enum { NUM_SECTORS = 50 };
	struct CSectorNodes { // size 0xC, name ours; the nodes that lie in a square of 80 m
		uint16 *nodes[2]; // 0x0, by PATH_CAR / PATH_PED
		uint8 numNodes[2]; // 0x8
	};
	CPathNode *m_pathNodes; // 0x0 ok
	CCarPathLink *m_carPathLinks; // 0x4 ok
	int16 *m_carPathConnections; // 0x8 ok
	int32 m_numPathNodes; // 0xC ok
	int32 m_numCarPathNodes; // 0x10 ok
	int32 m_numPedPathNodes; // 0x14 ok
	uint8 unk_18[0x670 - 0x18];
	CSectorNodes m_sectorNodes[NUM_SECTORS][NUM_SECTORS]; // 0x670 ok, [x][y]
	uint16 *m_connections; // 0x7BA0 ok, 14 bits node number, 0x4000 traffic light, 0x8000 crosses a road
	void *unk_7BA4; // points into the image
	// the nodes that lie around the player, made anew every 64 frames; plain variables in LCS, names ours
	uint32 m_numCarNodesInRange; // 0x7BA8 ok
	uint32 m_carNodeCounter; // 0x7BAC ok
	uint16 m_carNodesInRange[250]; // 0x7BB0 ok
	uint32 m_numPedNodesInRange; // 0x7DA4 ok
	uint32 m_pedNodeCounter; // 0x7DA8 ok
	uint16 m_pedNodesInRange[240]; // 0x7DAC ok; the end of the class is not proven
	int32 ConnectedNode(int32 id) { return m_connections[id] & 0x3FFF; }
	bool ConnectionCrossesRoad(int32 id) { return m_connections[id] >> 15 & 1; }
	bool ConnectionHasTrafficLight(int32 id) { return m_connections[id] >> 14 & 1; }
	// 0x266E80; the last parameter is new, name ours
	void DoPathSearch(uint8, CVector, int32, CVector, CPathNode **, int16 *, int16, CVehicle *, float *, float, int32,
		bool includeDisabled = false);
	void RemoveBadStartNode(CVector, CPathNode **, int16 *);
	// the last parameter is new
	void FindNextNodeWandering(uint8, CVector, CPathNode **, CPathNode **, uint8, uint8 *, bool skateable = false);
	bool GenerateCarCreationCoors(float, float, float, float, float, float, bool, CVector *, int32 *, int32 *, float *,
		bool ignoreDisabled, bool waterPath = false);
	bool GeneratePedCreationCoors(
		const CVector &, bool, float, float, float, float, CVector *, int32 *, int32 *, float *, CMatrix *);
	void FindNodesOfLink(CCarPathLink *, uint16 *, CCarPathLinkNodes *); // 0x26A2B0, name ours
	void GetLinkNodes(CPathNode *node, uint16 num, CCarPathLinkNodes *nodes); // name ours
	void GetNodesOfLink(CPathNode *node, uint16 num, CCarPathLinkNodes *nodes); // 0x472730, name ours
	void GetNodesToCheck(CVector, uint8, float, CRect *);
	// waterPath: 0 roads, 1 water, 2 both
	int32 FindNodeClosestToCoors(CVector, uint8, float, bool includeDisabled = false, bool ignoreBetweenLevels = false,
		bool includeSelected = false, int32 waterPath = 0, bool skateable = false);
	int32 FindNthNodeClosestToCoors(CVector, uint8, float, bool, bool, int32, int32);
	// 0x268E98, name as in Vice City
	int32 RecordNodesInCircle(const CVector &, float, uint8, int32, CPathNode **, bool, bool, bool, int32);
	int32 RecordNodeIndexesInCircle(const CVector &, float, uint8, int32, uint16 *, bool, bool, bool, int32);
	int32 FindNodeClosestToCoorsFavourDirection(CVector, uint8, float, float);
	void FindNodePairClosestToCoors(CVector, uint8, int32 *, int32 *, float *, float, float, bool, bool, int32);
	float FindNodeOrientationForCarPlacement(uint32);
	void SwitchRoadsOffInArea(float, float, float, float, float, float, bool);
	void SwitchPedRoadsOffInArea(float, float, float, float, float, float, bool);
	void SwitchRoadsInAngledArea(float, float, float, float, float, float, float, uint8, uint8);
	void SwitchOffNodeAndNeighbours(int32, bool);
	void MarkRoadsBetweenLevelsInArea(float, float, float, float, float, float);
	void MarkRoadsBetweenLevelsNodeAndNeighbours(int32);
	bool TestForPedTrafficLight(CPathNode *, CPathNode *);
	bool TestCrossesRoad(CPathNode *, CPathNode *);
	CVector FindNodeCoorsForScript(int32);
	static CVector TakeWidthIntoAccountForWandering(CPathNode *, uint16);
	static void TakeWidthIntoAccountForCoors(CPathNode *, CPathNode *, uint16, float *, float *);
};
extern CPathFind *gpThePaths;

// before GetNodesOfLink, which is therefore not inline in it
inline void
CPathFind::GetLinkNodes(CPathNode *node, uint16 num, CCarPathLinkNodes *nodes)
{
	GetNodesOfLink(node, num, nodes);
	nodes->linkId = m_carPathConnections[node->firstLink + num];
	nodes->link = &m_carPathLinks[nodes->linkId];
}

inline void
CPathFind::GetNodesOfLink(CPathNode *node, uint16 num, CCarPathLinkNodes *nodes)
{
	nodes->nodeId2 = ConnectedNode(node->firstLink + num);
	nodes->node2 = &m_pathNodes[nodes->nodeId2];
	nodes->node1 = node;
	nodes->nodeId1 = node - m_pathNodes;
}
