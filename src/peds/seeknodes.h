// The links between path nodes that are targets of a ped's way; names ours
#pragma once
#include "seektarget.h"
#include "pathfind.h"

struct sSeekNodeLink { // size 0x1C, the way from a node to the next target if that is a node too
	bool m_found;  // 0x0
	int32 m_num;  // 0x4, number of the link in the first node
	CCarPathLinkNodes m_nodes; // 0x8
};
void GetNextNodeLink(CSeekTargetNode *target, sSeekNodeLink *link); // 0x126FC0
// 0x3982B0; radius is not used
CPathNode *FindNodeInDirection(CSeekTarget *target, float radius, const CVector &dir, uint8 type, bool evenBlocked,
	float maxDistance, float nearDot, float farDot);
int32 FindLinkOfNode(uint16 node, uint16 other); // 0x397FA8, -1: none
