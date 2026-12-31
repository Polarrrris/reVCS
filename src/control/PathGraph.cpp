// CPathGraph: the nodes of the paths for the search, see PathSearch.cpp. Names ours
#include "pathsearch.h"

// The square: long pieces cost more
float
CPathGraph::GetDistance(uint16 node1, uint16 node2)
{
	CVector pos1 = gpThePaths->m_pathNodes[node1].GetPosition();
	CVector pos2 = gpThePaths->m_pathNodes[node2].GetPosition();
	return (pos1 - pos2).MagnitudeSqr();
}

float
CPathGraph::GetEstimate(uint16 node1, uint16 node2)
{
	CVector pos1 = gpThePaths->m_pathNodes[node1].GetPosition();
	CVector pos2 = gpThePaths->m_pathNodes[node2].GetPosition();
	return SQR(pos1.x - pos2.x) + SQR(pos1.y - pos2.y);
}

void
CPathGraph::GetNeighbours(uint16 node, int32 *num, tNeighbour *neighbours, bool *stop)
{
	int32 numLinks = gpThePaths->m_pathNodes[node].numLinks;
	*stop = false;
	*num = 0;
	bool isCarNode = node < gpThePaths->m_numCarPathNodes;
	for (int32 i = 0; i < numLinks; i++) {
		neighbours[*num].id = gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[node].firstLink + i);
		bool isCarNeighbour = neighbours[*num].id < gpThePaths->m_numCarPathNodes;
		if (isCarNeighbour != isCarNode)
			continue;
		if (gpThePaths->m_pathNodes[neighbours[*num].id].bDisabled && (m_flags & 1) == 0)
			continue;
		//! @bug i and not *num, wrong after a skipped link
		neighbours[*num].dist = GetDistance(node, neighbours[i].id);
		(*num)++;
	}
}

void
CPathGraph::GetPositions(uint16 node1, uint16 node2, CVector *pos1, CVector *pos2)
{
	*pos1 = gpThePaths->m_pathNodes[node1].GetPosition();
	*pos2 = gpThePaths->m_pathNodes[node2].GetPosition();
}

CPathGraph::CPathGraph() { SetIncludeDisabled(false); }
