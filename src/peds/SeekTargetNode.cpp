// CSeekTargetNode: a node of the pedestrian paths as target of a ped's way, new in VCS (0x126FC0 to 0x12780C); the game never makes one. Names ours
#include "seeknodes.h"

extern float gSeekReplaceDistance;	// 0x4C79E4

void CPathFind::GetNodesOfLink(CPathNode *node, uint16 num, CCarPathLinkNodes *nodes)
{
	nodes->nodeId2 = ConnectedNode(node->firstLink + num);
	nodes->node2 = &m_pathNodes[nodes->nodeId2];
	nodes->node1 = node;
	nodes->nodeId1 = node - m_pathNodes;
}
inline void CPathFind::GetLinkNodes(uint16 nodeId, uint16 num, CCarPathLinkNodes *nodes)
{
	CPathNode *node = &m_pathNodes[nodeId];
	GetNodesOfLink(node, num, nodes);
	nodes->linkId = m_carPathConnections[node->firstLink + num];
	nodes->link = &m_carPathLinks[nodes->linkId];
}

void GetNextNodeLink(CSeekTargetNode *target, sSeekNodeLink *link)
{
	link->m_found = true;
	if(target->GetNext() == NULL || target->GetNext()->GetType() != SEEK_TARGET_NODE){
		link->m_found = false;
		return;
	}
	uint16 next = ((CSeekTargetNode*)target->GetNext())->m_node;
	link->m_num = FindLinkOfNode(target->m_node, next);
	if(link->m_num == -1){
		link->m_found = false;
		return;
	}
	gpThePaths->GetLinkNodes(target->m_node, link->m_num, &link->m_nodes);
}

CSeekTargetNode::CSeekTargetNode() : CSeekTarget(SEEK_TARGET_NODE)
{
	m_node = SEEK_TARGET_NO_INDEX;
	bUnk10_16 = false;
}

void CSeekTargetNode::SetNode(uint16 node)
{
	m_node = node;
	bUnk10_16 = false;
	UpdateHeight();
}

void CSeekTargetNode::UpdateHeight()
{
	int32 unused;
	CVector pos = gpThePaths->m_pathNodes[m_node].GetPosition();
	AdjustHeight(&pos, &unused);
	m_height = pos.z;
}

// in the middle of the link to the next node, on the lane
CVector CSeekTargetNode::GetPositionOnLink()
{
	CVector pos;
	sSeekNodeLink link;
	GetNextNodeLink(this, &link);
	float offset;
	if(link.m_nodes.link->numLeftLanes == 0)
		offset = (m_nLane * 2.0f + (1.0f - link.m_nodes.link->numRightLanes)) * 2.5f;
	else if(link.m_nodes.link->numRightLanes == 0)
		offset = (m_nLane * 2.0f + (1.0f - link.m_nodes.link->numLeftLanes)) * 2.5f;
	else
		offset = (m_nLane * 2.0f + 1.0f) * 2.5f + Max(link.m_nodes.node1->width, link.m_nodes.node2->width) / (2 * 8.0f);
	CVector pos1 = link.m_nodes.node1->GetPosition();
	CVector pos2 = link.m_nodes.node2->GetPosition();
	CVector side(pos1.y - pos2.y, pos2.x - pos1.x, 0.0f);
	side *= offset * bUnk10_20 / Sqrt(side.x * side.x + side.y * side.y);
	pos = (pos1 + pos2) * 0.5f;
	pos.x += side.x;
	pos.y += side.y;
	return pos;
}

CVector CSeekTargetNode::GetPosition()
{
	CVector pos;
	if(bUnk10_16)
		pos = GetPositionOnLink();
	else
		pos = gpThePaths->m_pathNodes[m_node].GetPosition();
	pos.z = m_height;
	return pos;
}

CVector CSeekTargetNode::GetSpeed()
{
	return CVector(0.0f, 0.0f, 0.0f);
}

float CSeekTargetNode::GetRadius()
{
	return 0.0f;
}

int32 CSeekTargetNode::GetUnk18()
{
	return 0;
}

void CSeekTargetNode::SetMoved()
{
}

bool CSeekTargetNode::Replace(CSeekTarget *other, int32 *same)
{
	*same = false;
	if(other->GetType() != GetType())
		return false;
	if(((CSeekTargetNode*)other)->m_node == m_node){
		*same = true;
		return true;
	}
	CSeekWay way;
	way.SetEnds(this, other);
	if(way.GetDistance() < gSeekReplaceDistance){
		GetPrev()->bDone = false;
		SetNode(((CSeekTargetNode*)other)->m_node);
		return true;
	}
	return false;
}

void CSeekTargetNode::Process(CSeekWay *way, sSeekState *state)
{
	if(state->m_seek->IsNear(way))
		state->m_result = 2;
	else
		state->m_result = 3;
}

int32 CSeekTargetNode::Compare(CSeekTarget *other)
{
	if(other->GetType() == SEEK_TARGET_NODE)
		return ((CSeekTargetNode*)other)->m_node == m_node;
	return 2;
}
