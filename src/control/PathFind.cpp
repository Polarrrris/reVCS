#include "types.h"
#include "vector.h"
#include "world.h"
#include "vehicle.h"
#include "camera.h"
#include "general.h"
#include "timer.h"
#include "pathfind.h"
#include "pathsearch.h"
#include "population.h"
#include "game.h"
#include "stl.h"
#include "math_vu.h"

#ifndef HALFPI
#define HALFPI (PI / 2.0f)
#endif
#ifndef RADTODEG
#define RADTODEG(x) ((x) * 180.0f / PI)
#endif
#define MAX_DIST 32766
#define LANE_WIDTH 5.0f
#define WIDTH_TO_PED_NODE_WIDTH 0.00775f // 31 / (500 * 8)
#define PATH_SECTOR_SIZE 80.0f

CPathFind *gpThePaths = nil;

uint8 aSpawnRates[] = { 0, 4, 7, 15 }; // 0x487498, name ours: the four values of CPathNode::spawnRate

static int32 RandomIndex(int32 n);

void
CPathFind::FindNodesOfLink(CCarPathLink *link, uint16 *i, CCarPathLinkNodes *result)
{
	int32 linkId = link - m_carPathLinks;
	result->link = link;
	result->linkId = linkId;
	result->nodeId1 = link->pathNodeIndex;
	result->node1 = &m_pathNodes[result->nodeId1];
	for (*i = 0; *i < result->node1->numLinks; (*i)++) {
		if (m_carPathConnections[result->node1->firstLink + *i] == result->linkId) {
			result->nodeId2 = ConnectedNode(result->node1->firstLink + *i);
			result->node2 = &m_pathNodes[result->nodeId2];
			return;
		}
	}
	result->nodeId2 = 0;
	result->node2 = nil;
}

uint8
CCarPathLink::GetWidth()
{
	CCarPathLinkNodes nodes;
	uint16 i;
	gpThePaths->FindNodesOfLink(this, &i, &nodes);
	return Max(nodes.node1->width, nodes.node2->width);
}

CVector
CCarPathLink::GetPosition()
{
	CCarPathLinkNodes nodes;
	uint16 i;
	gpThePaths->FindNodesOfLink(this, &i, &nodes);
	return (nodes.node1->GetPosition() + nodes.node2->GetPosition()) * 0.5f;
}

void
CCarPathLink::GetDirection(int8 *dirX, int8 *dirY)
{
	CCarPathLinkNodes nodes;
	uint16 i;
	gpThePaths->FindNodesOfLink(this, &i, &nodes);
	CVector pos2 = nodes.node2->GetPosition();
	CVector pos1 = nodes.node1->GetPosition();
	CVector dir = pos1 - pos2;
	float length = dir.Magnitude2D();
	if (length == 0.0f)
		length = 1.0f;
	*dirX = dir.x / length * 100.0f;
	*dirY = dir.y / length * 100.0f;
}

// New in VCS: the search itself is in PathSearch.cpp. The way goes from the start to the target; the first node (the
// start) is left out
void
CPathFind::DoPathSearch(uint8 type, CVector start, int32 startNodeId, CVector target, CPathNode **nodes,
	int16 *pNumNodes, int16 maxNumNodes, CVehicle *vehicle, float *pDist, float distLimit, int32 targetNodeId,
	bool includeDisabled)
{
	int32 targetNode;
	if (targetNodeId < 0)
		targetNode = FindNodeClosestToCoors(target, type, distLimit, includeDisabled);
	else
		targetNode = targetNodeId;
	if (targetNode < 0) {
		*pNumNodes = 0;
		if (pDist)
			*pDist = 100000.0f;
		return;
	}
	if (startNodeId < 0) {
		startNodeId = FindNodeClosestToCoors(start, type, distLimit, includeDisabled);
		if (startNodeId < 0) {
			*pNumNodes = 0;
			if (pDist)
				*pDist = 100000.0f;
			return;
		}
	}
	if (startNodeId == targetNode) {
		*pNumNodes = 0;
		if (pDist)
			*pDist = 0.0f;
		return;
	}

	uint16 path[300];
	tPathRequest request(targetNode, startNodeId, path, 300);
	tSearchNode poolNodes[4096];
	tSearchNodePool pool(poolNodes, 4096);
	CPathGraph graph;
	graph.SetIncludeDisabled(includeDisabled);
	CPathSearch search(pool, &graph);
	search.Start(&request);
	while (!search.Step(&request))
		;
	if (request.status == tPathRequest::POOL_FULL) {
		*pNumNodes = 0;
		if (pDist)
			*pDist = 100000.0f;
		return;
	}
	if (request.status == tPathRequest::NO_WAY) {
		*pNumNodes = 0;
		if (pDist)
			*pDist = 100000.0f;
		return;
	}
	search.GetPath(&request);
	int32 numNodes = FMin(maxNumNodes, request.numNodes - 1);
	for (int32 i = 0; i < numNodes; i++)
		nodes[i] = &m_pathNodes[path[i + 1]];
	*pNumNodes = numNodes;
	if (pDist)
		*pDist = sqrtf(request.dist);
}

void
CPathFind::RemoveBadStartNode(CVector pos, CPathNode **nodes, int16 *n)
{
	if (*n < 2)
		return;
	CVector2D pos1, pos2;
	nodes[0]->GetPosition2D(pos1);
	nodes[1]->GetPosition2D(pos2);
	if ((pos1.x - pos.x) * (pos2.x - pos.x) + (pos1.y - pos.y) * (pos2.y - pos.y) < 0.0f) {
		(*n)--;
		for (int16 i = 0; i < *n; i++)
			nodes[i] = nodes[i + 1];
	}
}

void
CPathFind::FindNextNodeWandering(
	uint8 type, CVector coors, CPathNode **lastNode, CPathNode **nextNode, uint8 curDir, uint8 *nextDir, bool skateable)
{
	CPathNode *node;
	CVector pedCoors, nodeCoors;

	if (lastNode == nil || *lastNode == nil || (coors - (*lastNode)->GetPosition()).MagnitudeSqr() > SQR(7.0f)) {
		int32 nodeIdx = FindNodeClosestToCoors(coors, type, 100.0f, false, false, false, false, skateable);
		if (nodeIdx == -1) {
			*nextDir = 0;
			*nextNode = nil;
			return;
		}
		node = &m_pathNodes[nodeIdx];
	} else
		node = *lastNode;

	float angle = curDir * (PI / 4.0f);
	float curDirX = sinf(angle);
	float curDirY = cosf(angle);
	*nextNode = nil;
	float bestDot = -999999.0f;
	for (int16 i = 0; i < node->numLinks; i++) {
		if (!node->bDisabled && m_pathNodes[ConnectedNode(node->firstLink + i)].bDisabled)
			continue;
		pedCoors = coors;
		pedCoors.z += 1.0f;
		nodeCoors = m_pathNodes[ConnectedNode(node->firstLink + i)].GetPosition();
		nodeCoors.z += 1.0f;
		if (!CWorld::GetIsLineOfSightClear(pedCoors, nodeCoors, true, false, false, false, false, false, false, false))
			continue;
		CVector2D nextPos, thisPos;
		m_pathNodes[ConnectedNode(node->firstLink + i)].GetPosition2D(nextPos);
		node->GetPosition2D(thisPos);
		if (skateable) {
			CVector skatePos;
			m_pathNodes[ConnectedNode(node->firstLink + i)].GetPosition(skatePos);
			if (!CPopulation::IsSkateable(skatePos))
				continue;
		}
		float dirX = nextPos.x - thisPos.x;
		float dirY = nextPos.y - thisPos.y;
		float magn = sqrtf(dirX * dirX + dirY * dirY);
		dirX /= magn;
		dirY /= magn;
		float dot = dirX * curDirX + dirY * curDirY;
		if (dot >= bestDot) {
			*nextNode = &m_pathNodes[ConnectedNode(node->firstLink + i)];
			bestDot = dot;

			// Eight directions, 0 is north, 2 east, 4 south, 6 west
			if (dirX >= 0.0f) {
				if (2.0f * Abs(dirY) < dirX)
					*nextDir = 2;
				else if (2.0f * dirX < dirY)
					*nextDir = 0;
				else if (-2.0f * dirX > dirY)
					*nextDir = 4;
				else if (dirY > 0.0f)
					*nextDir = 1;
				else
					*nextDir = 3;
			} else {
				if (2.0f * Abs(dirY) < -dirX)
					*nextDir = 6;
				else if (2.0f * -dirX < dirY)
					*nextDir = 0;
				else if (2.0f * dirX > dirY)
					*nextDir = 4;
				else if (dirY > 0.0f)
					*nextDir = 7;
				else
					*nextDir = 5;
			}
		}
	}
	if (*nextNode == nil) {
		*nextDir = 0;
		*nextNode = node;
	}
}

bool
CPathFind::GenerateCarCreationCoors(float x, float y, float dirX, float dirY, float spawnDist, float angleLimit,
	bool forward, CVector *pPosition, int32 *pNode1, int32 *pNode2, float *pPositionBetweenNodes, bool ignoreDisabled,
	bool waterPath)
{
	CVector pos;

	if (m_numCarPathNodes == 0)
		return false;
	float maxDist1 = spawnDist + 70.0f;
	float maxDist = MaxF(spawnDist * 1.7f, maxDist1);
	if ((CTimer::m_FrameCounter & 0x3F) == 0x3F) {
		CVector coors;
		coors.x = x;
		coors.y = y;
		coors.z = 0.0f;
		if (waterPath)
			m_numCarNodesInRange = RecordNodeIndexesInCircle(
				coors, 310.0f, PATH_CAR, 250, m_carNodesInRange, ignoreDisabled, false, true, 1);
		else
			m_numCarNodesInRange = RecordNodeIndexesInCircle(
				coors, 310.0f, PATH_CAR, 250, m_carNodesInRange, ignoreDisabled, false, true, 0);
		_STL::random_shuffle(m_carNodesInRange, m_carNodesInRange + m_numCarNodesInRange, RandomIndex);
		m_carNodeCounter = 0;
		return false;
	}
	if (m_numCarNodesInRange == 0)
		return false;

	maxDist = SQR(maxDist);
	float spawnDistSqr = SQR(spawnDist);
	CVector2D centre;
	centre.x = x;
	centre.y = y;
	int32 numNodes = Min(m_numCarNodesInRange, 100u);
	for (int32 i = 0; i < numNodes; i++) {
		m_carNodeCounter++;
		if (m_carNodeCounter >= m_numCarNodesInRange)
			m_carNodeCounter = 0;
		int32 node1 = m_carNodesInRange[m_carNodeCounter];
		if (node1 == -1)
			continue;
		if (m_pathNodes[node1].bDisabled && !ignoreDisabled)
			continue;
		CVector2D nodePos1;
		m_pathNodes[node1].GetPosition2D(nodePos1);
		float dist1 = (nodePos1 - centre).MagnitudeSqr();
		if (dist1 < maxDist) {
			for (int32 j = 0; j < m_pathNodes[node1].numLinks; j++) {
				int32 node2 = ConnectedNode(m_pathNodes[node1].firstLink + j);
				if (node1 == node2)
					continue;
				if (m_pathNodes[node2].bDisabled && !ignoreDisabled)
					continue;
				CVector2D nodePos2;
				m_pathNodes[node2].GetPosition2D(nodePos2);
				float dist2 = (nodePos2 - centre).MagnitudeSqr();
				float d1, d2;
				if (m_pathNodes[node1].bWaterPath) {
					d1 = dist1 - spawnDistSqr * 1.5f;
					d2 = dist2 - spawnDistSqr * 1.5f;
				} else {
					d1 = dist1 - spawnDistSqr;
					d2 = dist2 - spawnDistSqr;
				}
				if (d1 * d2 < 0.0f) {
					// The nodes are on different sides of the spawn distance
					dist1 = sqrtf(dist1); // the next link then compares a root with squares (as in the original)
					dist2 = sqrtf(dist2);
					if (m_pathNodes[node1].bWaterPath) {
						d1 = dist1 - spawnDist * 1.5f;
						d2 = dist2 - spawnDist * 1.5f;
					} else {
						d1 = dist1 - spawnDist;
						d2 = dist2 - spawnDist;
					}
					float f2 = Abs(d1) / (Abs(d1) + Abs(d2));
					*pPositionBetweenNodes = f2;
					pos = m_pathNodes[node1].GetPosition() * (1.0f - f2) + m_pathNodes[node2].GetPosition() * f2;
					float dx = pos.x - x;
					float dy = pos.y - y;
					float magn = sqrtf(dx * dx + dy * dy);
					dx /= magn;
					dy /= magn;
					float dot = dx * dirX + dy * dirY;
					if (forward && dot > angleLimit || !forward && dot <= angleLimit) {
						*pNode1 = node1;
						*pNode2 = node2;
						*pPosition = pos;
						return true;
					}
				}
			}
		}
	}
	return false;
}

// Where the line from start to end enters and leaves the sphere (0 to 1); false if it passes by. New in VCS, name ours
// 0x267E98
bool
FindLinePartInSphere(
	const CVector &start, const CVector &end, const CVector &centre, float radius, float *enter, float *leave)
{
	CVector dir = end - start;
	float length = dir.Magnitude();
	if (length == 0.0f)
		return false;
	float recip = 1.0f / length;
	dir *= recip;
	CVector toCentre = centre - start;
	float along = DotProduct(dir, toCentre);
	if (along < 0.0f)
		return false;
	CVector nearest = start + along * dir;
	float dist = (centre - nearest).Magnitude();
	float rest = radius * radius - dist * dist;
	if (rest < 0.0f)
		return false;
	rest = sqrtf(rest);
	*enter = along - rest;
	*leave = along + rest;
	if (*leave > length)
		*leave = length;
	if (*enter < 0.0f)
		*enter = 0.0f;
	*enter *= recip;
	*leave *= recip;
	return true;
}

// denser: more peds than usual, see the spawn rate
bool
CPathFind::GeneratePedCreationCoors(const CVector &centreOfWorld, bool denser, float minDist, float maxDist,
	float minDistOffScreen, float maxDistOffScreen, CVector *pPosition, int32 *pNode1, int32 *pNode2,
	float *pPositionBetweenNodes, CMatrix *camMatrix)
{
	CVector pos;
	int32 node2, node1, i;
	float x = centreOfWorld.x;
	float y = centreOfWorld.y;

	if (m_numPedPathNodes == 0)
		return false;
	if ((CTimer::m_FrameCounter & 0x3F) == 0x3F) {
		CVector coors;
		coors.x = x;
		coors.y = y;
		coors.z = 0.0f;
		m_numPedNodesInRange =
			RecordNodeIndexesInCircle(coors, 160.0f, PATH_PED, 240, m_pedNodesInRange, true, false, false, 0);
		_STL::random_shuffle(m_pedNodesInRange, m_pedNodesInRange + m_numPedNodesInRange, RandomIndex);
		m_pedNodeCounter = 0;
		return false;
	}
	if (m_numPedNodesInRange == 0)
		return false;

	int32 numNodes = Min(m_numPedNodesInRange, 150u);
	CVector centre;
	centre.x = x;
	centre.y = y;
	centre.z = 0.0f;
	int32 random = CGeneral::GetRandomNumber() & 0xF;
	for (i = 0; i < numNodes; i++) {
		m_pedNodeCounter++;
		if (m_pedNodeCounter >= m_numPedNodesInRange)
			m_pedNodeCounter = 0;
		node1 = m_pedNodesInRange[m_pedNodeCounter];
		CVector nodePos1;
		m_pathNodes[node1].GetPosition(nodePos1);
		centre.z = nodePos1.z;
		float dist1 = (nodePos1 - centre).Magnitude(); // not used any more
		int32 numLinks = m_pathNodes[node1].numLinks;
		if (numLinks == 0)
			continue;
		for (int32 j = 0; j < numLinks; j++) {
			int32 link = m_pathNodes[node1].firstLink + j;
			if (ConnectionCrossesRoad(link))
				continue;
			node2 = ConnectedNode(link);
			if (m_pathNodes[node1].bDisabled || m_pathNodes[node2].bDisabled)
				continue;
			CVector nodePos2;
			m_pathNodes[node2].GetPosition(nodePos2);
			float enter, leave;
			if (!FindLinePartInSphere(nodePos1, nodePos2, centre, maxDist, &enter, &leave))
				continue;
			CVector pos1, pos2;
			m_pathNodes[node1].GetPosition(pos1);
			m_pathNodes[node2].GetPosition(pos2);
			int32 spawnRate =
				Min(gpThePaths->m_pathNodes[node1].GetSpawnRate(), gpThePaths->m_pathNodes[node2].GetSpawnRate());
			if (CGame::currArea == 4)
				spawnRate = 9;
			else if (denser)
				spawnRate = 12;
			if (spawnRate < random)
				continue;
			for (int32 k = 0; k < 15; k++) {
				float f2 = (CGeneral::GetRandomNumber() & 0xFF) / 256.0f * (leave - enter) + enter;
				*pPositionBetweenNodes = f2;
				float f1 = 1.0f - f2;
				pos = f1 * nodePos1 + f2 * nodePos2;
				float dist = sqrtf(SQR(pos.x - x) + SQR(pos.y - y));
				bool visible;
				if (camMatrix) {
					if (TheCamera.IsSphereVisible(pos, 2.0f, camMatrix))
						visible = true;
					else
						visible = false;
				} else {
					if (TheCamera.IsSphereVisible(pos, 2.0f))
						visible = true;
					else
						visible = false;
				}
				if (visible && (minDist < dist && dist < maxDist) ||
					!visible && (minDistOffScreen < dist && dist < maxDistOffScreen)) {
					*pNode1 = node1;
					*pNode2 = node2;
					*pPosition = pos;
					bool found;
					float groundZ = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 2.0f, &found);
					if (!found)
						continue;
					if (Abs(groundZ - pos.z) > 3.0f)
						return false;
					pPosition->z = groundZ;
					return true;
				}
			}
		}
	}
	return false;
}

// Gives the numbers of the first and the last sector (as floats) around coors
void
CPathFind::GetNodesToCheck(CVector coors, uint8 type, float radius, CRect *rect)
{
	int32 x1 = Max(0, Min(NUM_SECTORS - 1, (int32)((coors.x - radius) / PATH_SECTOR_SIZE + 30)));
	int32 y1 = Max(0, Min(NUM_SECTORS - 1, (int32)((coors.y - radius) / PATH_SECTOR_SIZE + 25)));
	int32 x2 = Max(0, Min(NUM_SECTORS - 1, (int32)((coors.x + radius) / PATH_SECTOR_SIZE + 30)));
	int32 y2 = Max(0, Min(NUM_SECTORS - 1, (int32)((coors.y + radius) / PATH_SECTOR_SIZE + 25)));
	x1 = Max(x1, 0);
	y1 = Max(y1, 0);
	x2 = Min(x2, NUM_SECTORS - 1);
	y2 = Min(y2, NUM_SECTORS - 1);
	rect->left = x1;
	rect->top = y1;
	rect->right = x2;
	rect->bottom = y2;
}

int32
CPathFind::FindNodeClosestToCoors(CVector coors, uint8 type, float distLimit, bool includeDisabled,
	bool ignoreBetweenLevels, bool includeSelected, int32 waterPath, bool skateable)
{
	int32 closestNode = -1;
	float closestDist = distLimit * distLimit;
	if (distLimit > 100.0f) {
		closestNode = FindNodeClosestToCoors(
			coors, type, 100.0f, includeDisabled, ignoreBetweenLevels, includeSelected, waterPath, skateable);
		if (closestNode != -1)
			return closestNode;
	}

	CRect rect;
	GetNodesToCheck(coors, type, distLimit, &rect);
	for (int32 y = rect.top; y <= rect.bottom; y++)
		for (int32 x = rect.left; x <= rect.right; x++) {
			if (m_sectorNodes[x][y].nodes[type] == nil)
				continue;
			for (int32 i = 0; i < m_sectorNodes[x][y].numNodes[type]; i++) {
				int32 node = m_sectorNodes[x][y].nodes[type][i];
				if (!includeDisabled && m_pathNodes[node].bDisabled)
					continue;
				if (ignoreBetweenLevels && m_pathNodes[node].bBetweenLevels)
					continue;
				if (!includeSelected && m_pathNodes[node].bSelected)
					continue;
				if (!(waterPath == 0 && !m_pathNodes[node].bWaterPath ||
						waterPath == 1 && m_pathNodes[node].bWaterPath || waterPath == 2))
					continue;
				CVector diff;
				m_pathNodes[node].GetPosition(diff);
				diff -= coors;
				float dist = Abs(diff.x) + Abs(diff.y) + 3.0f * Abs(diff.z);
				// a mistake of the original: not the position but the distance
				if (skateable && !CPopulation::IsSkateable(diff))
					continue;
				if (dist < closestDist) {
					if (dist < SQR(0.1f))
						return node;
					closestDist = dist;
					closestNode = node;
				}
			}
		}
	return closestNode;
}

int32
CPathFind::FindNthNodeClosestToCoors(CVector coors, uint8 type, float distLimit, bool includeDisabled,
	bool ignoreBetweenLevels, int32 N, int32 waterPath)
{
	int32 firstNode, lastNode;
	switch (type) {
	case PATH_CAR:
		firstNode = 0;
		lastNode = m_numCarPathNodes;
		break;
	case PATH_PED:
		firstNode = m_numCarPathNodes;
		lastNode = m_numPathNodes;
		break;
	}
	for (int32 i = firstNode; i < lastNode; i++)
		m_pathNodes[i].bSelected = false;

	for (; N > 0; N--) {
		int32 node =
			FindNodeClosestToCoors(coors, type, distLimit, includeDisabled, ignoreBetweenLevels, true, waterPath);
		if (node < 0)
			return -1;
		m_pathNodes[node].bSelected = true;
	}
	return FindNodeClosestToCoors(coors, type, distLimit, includeDisabled, ignoreBetweenLevels, true, waterPath);
}

int32
CPathFind::RecordNodesInCircle(const CVector &coors, float radius, uint8 type, int32 maxNodes, CPathNode **nodes,
	bool includeDisabled, bool ignoreBetweenLevels, bool ignoreSelected, int32 waterPath)
{
	int32 numNodes = 0;
	float radiusSqr = SQR(radius);
	CRect rect;
	GetNodesToCheck(coors, type, radius, &rect);
	for (int32 y = rect.top; y <= rect.bottom; y++)
		for (int32 x = rect.left; x <= rect.right; x++) {
			if (m_sectorNodes[x][y].nodes[type] == nil)
				continue;
			for (int32 i = 0; i < m_sectorNodes[x][y].numNodes[type]; i++) {
				int32 node = m_sectorNodes[x][y].nodes[type][i];
				if (!includeDisabled && m_pathNodes[node].bDisabled)
					continue;
				if (ignoreBetweenLevels && m_pathNodes[node].bBetweenLevels)
					continue;
				if (ignoreSelected && m_pathNodes[node].bSelected)
					continue;
				if (!(waterPath == 0 && !m_pathNodes[node].bWaterPath ||
						waterPath == 1 && m_pathNodes[node].bWaterPath || waterPath == 2))
					continue;
				CVector pos = m_pathNodes[node].GetPosition();
				CVector diff = coors - pos;
				if (diff.MagnitudeSqr() < radiusSqr)
					nodes[numNodes++] = &m_pathNodes[node];
				if (numNodes == maxNodes)
					return numNodes;
			}
		}
	return numNodes;
}

int32
CPathFind::RecordNodeIndexesInCircle(const CVector &coors, float radius, uint8 type, int32 maxNodes, uint16 *nodes,
	bool includeDisabled, bool ignoreBetweenLevels, bool ignoreSelected, int32 waterPath)
{
	int32 numNodes = 0;
	CRect rect;
	GetNodesToCheck(coors, type, radius, &rect);
	for (int32 y = rect.top; y <= rect.bottom; y++)
		for (int32 x = rect.left; x <= rect.right; x++) {
			if (m_sectorNodes[x][y].nodes[type] == nil)
				continue;
			for (int32 i = 0; i < m_sectorNodes[x][y].numNodes[type]; i++) {
				int32 node = m_sectorNodes[x][y].nodes[type][i];
				if (!includeDisabled && m_pathNodes[node].bDisabled)
					continue;
				if (ignoreBetweenLevels && m_pathNodes[node].bBetweenLevels)
					continue;
				if (ignoreSelected && m_pathNodes[node].bSelected)
					continue;
				if (!(waterPath == 0 && !m_pathNodes[node].bWaterPath ||
						waterPath == 1 && m_pathNodes[node].bWaterPath || waterPath == 2))
					continue;
				CVector pos = m_pathNodes[node].GetPosition();
				CVector diff = coors - pos;
				if (CGame::currArea == 4 && pos.z < -50.0f || pos.z > -50.0f) { // 4: an area under the ground
					if (Abs(diff.x) < radius && Abs(diff.y) < radius)
						nodes[numNodes++] = node;
					if (numNodes == maxNodes)
						return numNodes;
				}
			}
		}
	return numNodes;
}

int32
CPathFind::FindNodeClosestToCoorsFavourDirection(CVector coors, uint8 type, float dirX, float dirY)
{
	CRect rect;
	int32 closestNode = -1;
	float closestDist = 10000.0f;
	float range = 100.0f;
	for (int32 attempt = 0; attempt < 2; attempt++) {
		GetNodesToCheck(coors, type, range, &rect);
		for (int32 y = rect.top; y <= rect.bottom; y++)
			for (int32 x = rect.left; x <= rect.right; x++) {
				if (m_sectorNodes[x][y].nodes[type] == nil)
					continue;
				for (int32 i = 0; i < m_sectorNodes[x][y].numNodes[type]; i++) {
					int32 node = m_sectorNodes[x][y].nodes[type][i];
					CVector pos;
					m_pathNodes[node].GetPosition(pos);
					CVector diff = pos - coors;
					float dist = Abs(diff.x) + Abs(diff.y) + 3.0f * Abs(diff.z);
					if (dist < closestDist) {
						float dX = diff.x;
						float dY = diff.y;
						float magn = sqrtf(dX * dX + dY * dY);
						if (magn != 0.0f) {
							dX /= magn;
							dY /= magn;
						} else
							dX = 1.0f;
						dist += (dX * dirX + dY * dirY - 1.0f) * -20.0f;
						if (dist < closestDist) {
							closestDist = dist;
							closestNode = node;
						}
					}
				}
			}
		if (closestNode != -1)
			break;
		range = 99999.0f;
	}
	return closestNode;
}

void
CPathFind::FindNodePairClosestToCoors(CVector coors, uint8 type, int32 *node1, int32 *node2, float *angle,
	float minDist, float maxDist, bool includeDisabled, bool ignoreBetweenLevels, int32 waterPath)
{
	CVector dir;
	CRect rect;
	int32 closestNode, closestConnectedNode;
	closestNode = closestConnectedNode = 0;
	float closestDist = 100000000.0f;
	GetNodesToCheck(coors, type, maxDist, &rect);
	for (int32 y = rect.top; y <= rect.bottom; y++)
		for (int32 x = rect.left; x <= rect.right; x++) {
			if (m_sectorNodes[x][y].nodes[type] == nil)
				continue;
			for (int32 i = 0; i < m_sectorNodes[x][y].numNodes[type]; i++) {
				int32 node = m_sectorNodes[x][y].nodes[type][i];
				if (!includeDisabled && m_pathNodes[node].bDisabled)
					continue;
				if (ignoreBetweenLevels && m_pathNodes[node].bBetweenLevels)
					continue;
				if (!(waterPath == 0 && !m_pathNodes[node].bWaterPath ||
						waterPath == 1 && m_pathNodes[node].bWaterPath || waterPath == 2))
					continue;
				CVector pos;
				m_pathNodes[node].GetPosition(pos);
				CVector diff = pos - coors;
				float dist = Abs(diff.x) + Abs(diff.y) + 3.0f * Abs(diff.z);
				if (dist < closestDist) {
					for (int32 j = 0; j < m_pathNodes[node].numLinks; j++) {
						int32 connectedNode = ConnectedNode(m_pathNodes[node].firstLink + j);
						if (!includeDisabled && m_pathNodes[connectedNode].bDisabled)
							continue;
						if (ignoreBetweenLevels && m_pathNodes[connectedNode].bBetweenLevels)
							continue;
						// not the connected node (as in the original)
						if (!(waterPath == 0 && !m_pathNodes[node].bWaterPath ||
								waterPath == 1 && m_pathNodes[node].bWaterPath || waterPath == 2))
							continue;
						CVector linkDir = m_pathNodes[node].GetPosition() - m_pathNodes[connectedNode].GetPosition();
						if (linkDir.Magnitude() > minDist) {
							closestDist = dist;
							closestNode = node;
							closestConnectedNode = connectedNode;
						}
					}
				}
			}
		}
	if (closestDist < maxDist * maxDist) {
		*node1 = closestNode;
		*node2 = closestConnectedNode;
		dir = m_pathNodes[closestNode].GetPosition() - m_pathNodes[closestConnectedNode].GetPosition();
		dir.z = 0.0f;
		dir.Normalise();
		*angle = RADTODEG(Atan2(-dir.x, dir.y));
	} else {
		*node1 = -1;
		*node2 = -1;
		*angle = 0.0f;
	}
}

float
CPathFind::FindNodeOrientationForCarPlacement(uint32 nodeId)
{
	PC_ONLY(if ((int32)nodeId < 0) return 0.0f;) // no node found: the original reads in front of the array
	if (m_pathNodes[nodeId].numLinks == 0)
		return 0.0f;
	CVector dir;
	dir = m_pathNodes[ConnectedNode(m_pathNodes[nodeId].firstLink)].GetPosition() - m_pathNodes[nodeId].GetPosition();
	dir.z = 0.0f;
	dir.Normalise();
	return RADTODEG(Atan2(-dir.x, dir.y));
}

void
CPathFind::SwitchRoadsOffInArea(float x1, float x2, float y1, float y2, float z1, float z2, bool disable)
{
	for (int32 i = 0; i < m_numCarPathNodes; i++) {
		CVector pos;
		m_pathNodes[i].GetPosition(pos);
		if (x1 <= pos.x && pos.x <= x2 && y1 <= pos.y && pos.y <= y2 && z1 <= pos.z && pos.z <= z2 &&
			m_pathNodes[i].bDisabled != disable)
			SwitchOffNodeAndNeighbours(i, disable);
	}
}

void
CPathFind::SwitchPedRoadsOffInArea(float x1, float x2, float y1, float y2, float z1, float z2, bool disable)
{
	for (int32 i = m_numCarPathNodes; i < m_numPathNodes; i++) {
		CVector pos;
		m_pathNodes[i].GetPosition(pos);
		if (x1 <= pos.x && pos.x <= x2 && y1 <= pos.y && pos.y <= y2 && z1 <= pos.z && pos.z <= z2 &&
			m_pathNodes[i].bDisabled != disable)
			SwitchOffNodeAndNeighbours(i, disable);
	}
}

void
CPathFind::SwitchRoadsInAngledArea(
	float x1, float y1, float z1, float x2, float y2, float z2, float length, uint8 type, uint8 enable)
{
	int32 firstNode, lastNode;
	if (type != PATH_CAR) { // the wrong way round, as in Vice City
		firstNode = 0;
		lastNode = m_numCarPathNodes;
	} else {
		firstNode = m_numCarPathNodes;
		lastNode = m_numPathNodes;
	}

	if (z2 < z1) {
		float tmp = z1;
		z1 = z2;
		z2 = tmp;
	}

	float angle = CGeneral::GetRadianAngleBetweenPoints(x1, y1, x2, y2) + HALFPI;
	while (angle < 0.0f)
		angle += TWOPI;
	while (angle > TWOPI)
		angle -= TWOPI;
	float x3 = length * sinf(angle) + x1;
	float y3 = length * -cosf(angle) + y1;
	CVector2D v12(x2 - x1, y2 - y1);
	CVector2D v13, d;
	v13 = CVector2D(x3 - x1, y3 - y1);
	float len12 = v12.Magnitude();
	v12.Normalise();
	v13.Normalise();

	for (int32 i = firstNode; i < lastNode; i++) {
		if ((m_pathNodes[i].GetPosition().z >= z1 && m_pathNodes[i].GetPosition().z <= z2) != false) {
			d = CVector2D(m_pathNodes[i].GetPosition().x - x1, m_pathNodes[i].GetPosition().y - y1);
			float dot = DotProduct2D(d, v12);
			if (dot >= 0.0f && dot <= len12) {
				dot = DotProduct2D(d, v13);
				if (dot >= 0.0f && dot <= length) {
					bool disable = enable == 0;
					if (m_pathNodes[i].bDisabled != disable)
						SwitchOffNodeAndNeighbours(i, disable);
				}
			}
		}
	}
}

void
CPathFind::SwitchOffNodeAndNeighbours(int32 nodeId, bool disable)
{
	m_pathNodes[nodeId].bDisabled = disable;
	if (m_pathNodes[nodeId].numLinks < 3)
		for (int32 i = 0; i < m_pathNodes[nodeId].numLinks; i++) {
			int32 next = ConnectedNode(m_pathNodes[nodeId].firstLink + i);
			if (m_pathNodes[next].bDisabled != disable && m_pathNodes[next].numLinks < 3)
				SwitchOffNodeAndNeighbours(next, disable);
		}
}

void
CPathFind::MarkRoadsBetweenLevelsInArea(float x1, float x2, float y1, float y2, float z1, float z2)
{
	for (int32 i = 0; i < m_numCarPathNodes; i++) {
		CVector pos;
		m_pathNodes[i].GetPosition(pos);
		if (x1 <= pos.x && pos.x <= x2 && y1 <= pos.y && pos.y <= y2 && z1 <= pos.z && pos.z <= z2 &&
			!m_pathNodes[i].bBetweenLevels)
			MarkRoadsBetweenLevelsNodeAndNeighbours(i);
	}
}

void
CPathFind::MarkRoadsBetweenLevelsNodeAndNeighbours(int32 nodeId)
{
	m_pathNodes[nodeId].bBetweenLevels = true;
	if (m_pathNodes[nodeId].numLinks < 3)
		for (int32 i = 0; i < m_pathNodes[nodeId].numLinks; i++) {
			int32 next = ConnectedNode(m_pathNodes[nodeId].firstLink + i);
			if (!m_pathNodes[next].bBetweenLevels && m_pathNodes[next].numLinks < 3)
				MarkRoadsBetweenLevelsNodeAndNeighbours(next);
		}
}

bool
CPathFind::TestForPedTrafficLight(CPathNode *n1, CPathNode *n2)
{
	for (int16 i = 0; i < n1->numLinks; i++)
		if (&m_pathNodes[ConnectedNode(n1->firstLink + i)] == n2) {
			if (ConnectionHasTrafficLight(n1->firstLink + i))
				return true;
			return false;
		}
	return false;
}

bool
CPathFind::TestCrossesRoad(CPathNode *n1, CPathNode *n2)
{
	for (int16 i = 0; i < n1->numLinks; i++)
		if (&m_pathNodes[ConnectedNode(n1->firstLink + i)] == n2) {
			if (ConnectionCrossesRoad(n1->firstLink + i))
				return true;
			return false;
		}
	return false;
}

// 0x26AF98: in the original it lies in PathFind.cpp, between TestForPedTrafficLight and FindNodeCoorsForScript
bool
CAutomobile::HasCarStoppedBecauseOfLight()
{
	int16 i;

	if (GetStatus() == STATUS_SIMPLE || GetStatus() == STATUS_PHYSICS) {
		int16 curr = AutoPilot.m_aRoute[ROUTE_CURRENT].m_nRouteNode;
		int16 next = AutoPilot.m_aRoute[ROUTE_NEXT].m_nRouteNode;
		int16 prev = AutoPilot.m_aRoute[ROUTE_PREV].m_nRouteNode;

		if (curr && next) {
			for (i = 0; i < gpThePaths->m_pathNodes[curr].numLinks; i++)
				if (gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curr].firstLink + i) == next)
					break;
			if (i < gpThePaths->m_pathNodes[curr].numLinks &&
				gpThePaths
					->m_carPathLinks[gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[curr].firstLink + i]]
					.trafficLightType)
				return true;
		}

		if (curr && prev) {
			for (i = 0; i < gpThePaths->m_pathNodes[curr].numLinks; i++)
				if (gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curr].firstLink + i) == prev)
					break;
			if (i < gpThePaths->m_pathNodes[curr].numLinks &&
				gpThePaths
					->m_carPathLinks[gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[curr].firstLink + i]]
					.trafficLightType)
				return true;
		}
	}
	return false;
}

CVector
CPathFind::FindNodeCoorsForScript(int32 id)
{
	if (id < 0 || id > m_numPathNodes) {
		return CVector(0.0f, 0.0f, 0.0f);
	}
	CVector pos;
	m_pathNodes[id].GetPosition(pos);
	// Where the road has a divider, take the middle of the lane beside it
	if (!m_pathNodes[id].HasDivider())
		return pos;
	if (m_pathNodes[id].numLinks != 0) {
		CVector2D dir;
		m_pathNodes[ConnectedNode(m_pathNodes[id].firstLink)].GetPosition2D(dir);
		dir.x -= pos.x;
		dir.y -= pos.y;
		dir.Normalise();
		if (dir.x < 0.0f) {
			dir.x = -dir.x;
			dir.y = -dir.y;
		}
		return pos + CVector(-dir.y, dir.x, 0.0f) * (LANE_WIDTH / 2 + m_pathNodes[id].GetDividerWidth());
	}
	return pos;
}
CVector
CPathFind::TakeWidthIntoAccountForWandering(CPathNode *nextNode, uint16 random)
{
	CVector pos = nextNode->GetPosition();
	pos.x += ((random % 16) - 7) * nextNode->width * WIDTH_TO_PED_NODE_WIDTH;
	int8 hi = random >> 4;
	pos.y += ((hi & 15) - 7) * nextNode->width * WIDTH_TO_PED_NODE_WIDTH;
	return pos;
}

void
CPathFind::TakeWidthIntoAccountForCoors(CPathNode *node1, CPathNode *node2, uint16 random, float *x, float *y)
{
	*x += ((random % 16) - 7) * Min(node1->width, node2->width) * WIDTH_TO_PED_NODE_WIDTH;
	*y += (((int16(random) >> 4) & 15) - 7) * Min(node1->width, node2->width) * WIDTH_TO_PED_NODE_WIDTH;
}

float
CCarPathLink::OneWayLaneOffset()
{
	if (numLeftLanes == 0)
		return 0.5f - 0.5f * numRightLanes;
	if (numRightLanes == 0)
		return 0.5f - 0.5f * numLeftLanes;
	return 0.5f + GetLaneOffset();
}

static int32
RandomIndex(int32 n)
{
	return CGeneral::GetRandomNumberInRange(0, n);
}
