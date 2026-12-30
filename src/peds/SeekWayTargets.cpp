// CSeekWay: the targets of a ped's way are added, passed and removed, new in VCS (0x3978C8 to 0x3993AC); only the
// unused CPedSeek::Process works with it. Names ours
#include "seeknodes.h"
#include "colstore.h"

// Can the ped go on to the target after the next one at once?
bool
CSeekWay::TestShortcut(bool test, CSeekWay *shortcut)
{
	if (!GetHit(m_radius)->bFree)
		return false;
	CSeekTarget *to = m_to->GetNext();
	if (to == NULL)
		return false;
	shortcut->SetEnds(m_from, to);
	if (!CColStore::HasCollisionLoaded(m_from->GetPosition()) || !CColStore::HasCollisionLoaded(m_to->GetPosition()) ||
		!CColStore::HasCollisionLoaded(shortcut->m_to->GetPosition()))
		test = false;
	//! GUESS: unused, inferred from the size of the frame; types and number found by trying: what a call of TestWay
	//! takes
	CVector from, target, dir, side;
	sSeekWayHit hit1, hit2;
	if (!test)
		return false;
	if (!shortcut->GetHit(shortcut->m_radius)->bFree)
		return false;
	return true;
}

bool
CSeekWay::ProcessChanged(CPedSeek *seek)
{
	if (!m_from->IsChanged())
		return false;
	m_from->bChanged = false;
	sSeekState state;
	state.m_seek = seek;
	m_to->Process(this, &state);
	m_from->ProcessEnd(this, &state);
	CSeekWay shortcut(m_radius);
	switch (state.m_result) {
	case 1: {
		CSeekTarget *to = m_to->GetNext();
		if (to == NULL)
			return false;
		shortcut.SetEnds(m_from, to);
		break;
	}
	case 2:
		if (!TestShortcut(true, &shortcut))
			return false;
		break;
	case 3:
		if (!TestShortcut(false, &shortcut))
			return false;
		break;
	case 0: return false;
	case 4: seek->SetFinished(true); return false;
	}
	if (seek->IsFirst(m_from) && (m_to->GetType() == SEEK_TARGET_POINT || m_to->GetType() == SEEK_TARGET_NODE)) {
		PassTo(seek);
		return true;
	}
	RemoveTo(seek);
	CopyResults(&shortcut);
	return true;
}

void
CSeekWay::CopyResults(CSeekWay *other)
{
	if (bUpdateHit)
		*(sSeekWayHit *)this = *other;
	if (bUpdateDir) {
		m_distance = other->m_distance;
		m_dir = other->m_dir;
	}
}

// Takes the second target out of the way
void
CSeekWay::RemoveTo(CPedSeek *seek)
{
	CSeekTargetPool *pool = CSeekTargetPool::GetInstance();
	m_from->bChanged = true;
	if (seek->GetKind2() != 0 && (seek->IsNext(m_to) || seek->IsNext(m_from)))
		seek->EndObstacle();
	pool->Unlink(m_to);
	pool->Free(m_to);
	SetTo(m_from->GetNext());
}

bool
CSeekWay::RemoveUntil(CPedSeek *seek, CSeekTarget *target)
{
	while (m_to != target)
		RemoveTo(seek);
	return true;
}

bool
CSeekWay::IsSamePlace(CPedSeek *seek, CSeekTarget *target)
{
	int32 result = m_from->Compare(target);
	if (result == 2)
		result = target->Compare(m_from);
	if (result == 0)
		return false;
	if (result == 1)
		return true;
	if (seek->IsFirst(target) || seek->IsLast(target))
		return false;
	CVector diff = target->GetPosition() - m_from->GetPosition();
	if (diff.MagnitudeSqr() > 0.0625f)
		return false;
	return true;
}

CSeekTarget *
CSeekWay::InsertNode(uint16 node)
{
	return NULL;
}

CSeekTarget *
CSeekWay::InsertPoint(const CVector &pos)
{
	return NULL;
}

CSeekTarget *
CSeekWay::InsertEntity(CEntity *entity)
{
	return NULL;
}

int32
FindLinkOfNode(uint16 node, uint16 other)
{
	CPathNode *pathNode = &gpThePaths->m_pathNodes[node];
	for (int32 i = 0; i < pathNode->numLinks; i++)
		if (gpThePaths->ConnectedNode(pathNode->firstLink + i) == other)
			return i;
	return -1;
}

bool
CSeekWay::AddSecondEntity(CPedSeek *seek)
{
	if (m_from->GetType() != SEEK_TARGET_ENTITY)
		return true;
	CSeekTargetEntity *from = (CSeekTargetEntity *)m_from;
	if (from->unk_1C == NULL)
		from->bUnk54_7 = false;
	if (!from->IsUnk54_7())
		return true;
	CSeekTargetEntity *to = (CSeekTargetEntity *)m_to;
	if (to->GetType() == SEEK_TARGET_NONE) {
		to->SetEntity(from->unk_1C);
		return true;
	}
	return InsertEntity(from->unk_1C) != NULL;
}

bool
CSeekWay::AddTargetAtHit(CPedSeek *seek)
{
	if (GetHit(m_radius)->bFree)
		return AddSecondEntity(seek);
	if (m_to->GetType() == SEEK_TARGET_NONE)
		return true;
	float distSqr;
	{
		CVector diff = GetHit(m_radius)->m_point.GetPoint() - m_from->GetPosition();
		distSqr = diff.MagnitudeSqr();
	}
	if (distSqr > 25.0f) {
		CVector pos = GetHit(m_radius)->m_point.GetPoint() - GetDir() * m_radius * 2.0f;
		return InsertPoint(pos) != NULL;
	}
	m_from->bUnk4_3 = true;
	m_from->bUnk4_2 = true;
	return true;
}

// The nearest node that a free way leads to within maxDistance; the angle to dir is limited, with the distance from
// nearDot to farDot. If there is none and evenBlocked is set, the node with the nearest obstacle
CPathNode *
FindNodeInDirection(CSeekTarget *target, float radius, const CVector &dir, uint8 type, bool evenBlocked,
	float maxDistance, float nearDot, float farDot)
{
	CRect rect;
	float maxDistSqr = maxDistance * maxDistance;
	float bestDistance = 1.0e9f;
	CPathNode *best = NULL;
	float bestHitDistSqr = 1.0e9f;
	CPathNode *bestHit = NULL;
	gpThePaths->GetNodesToCheck(target->GetPosition(), type, maxDistance, &rect);
	CSeekTargetNode node;
	CSeekWay way(0.0f);
	way.SetEnds(&node, target);
	int32 x, y;
	for (y = rect.top; y <= rect.bottom; y++)
		for (x = rect.left; x <= rect.right; x++) {
			if (gpThePaths->m_sectorNodes[x][y].nodes[type] == NULL)
				continue;
			for (int32 i = 0; i < gpThePaths->m_sectorNodes[x][y].numNodes[type]; i++) {
				node.SetNode(gpThePaths->m_sectorNodes[x][y].nodes[type][i]);
				node.SetMoved();
				way.SetMoved();
				CVector diff;
				diff = node.GetPosition() - way.m_to->GetPosition();
				if (diff.MagnitudeSqr() > maxDistSqr)
					continue;
				if (way.GetHit()->bFree) {
					float part = way.GetDistance() / maxDistance;
					float minDot = nearDot * (1.0f - part) + farDot * part;
					if (DotProduct(way.GetDir(), dir) > minDot) {
						float distance = way.GetDistance();
						if (distance < bestDistance) {
							bestDistance = distance;
							best = &gpThePaths->m_pathNodes[node.m_node];
						}
					}
				} else if (evenBlocked) {
					CVector toHit = way.GetHit()->m_point.GetPoint() - way.m_to->GetPosition();
					float distSqr = toHit.MagnitudeSqr();
					if (distSqr < bestHitDistSqr) {
						bestHitDistSqr = distSqr;
						bestHit = &gpThePaths->m_pathNodes[node.m_node];
					}
				}
			}
		}
	if (best || !evenBlocked)
		return best;
	return bestHit;
}

// Puts the nodes nearest to both ends between them
bool
CSeekWay::AddNodes(CPedSeek *seek, bool evenBlocked, int32 *goOn, float nearDot, float farDot)
{
	int32 num = 0;
	CSeekTargetPool *pool = CSeekTargetPool::GetInstance();
	*goOn = true;
	CSeekTargetNode newFrom, newTo;
	CSeekTargetNode *from, *to;
	CSeekTarget *target = m_to;
	if (target->GetType() == SEEK_TARGET_NODE)
		to = (CSeekTargetNode *)target;
	else {
		float radius = m_from->GetRadius();
		CPathNode *node =
			FindNodeInDirection(target, radius, GetDir(), seek->GetPathType(), evenBlocked, 30.0f, nearDot, farDot);
		if (node == NULL)
			return false;
		newTo.SetNode(node - gpThePaths->m_pathNodes);
		to = &newTo;
		num++;
	}
	target = m_from;
	if (target->GetType() == SEEK_TARGET_NODE)
		from = (CSeekTargetNode *)target;
	else {
		float radius = target->GetRadius();
		CPathNode *node =
			FindNodeInDirection(target, radius, -GetDir(), seek->GetPathType(), evenBlocked, 30.0f, nearDot, farDot);
		if (node == NULL)
			return false;
		newFrom.SetNode(node - gpThePaths->m_pathNodes);
		from = &newFrom;
		num++;
	}
	//! MAYBE: the accessor is used in this comparison only, elsewhere the member itself
	if (from->GetNodeIndex() == to->GetNodeIndex()) {
		if (num < 2)
			return false;
		if (GetHit(m_radius)->bFree)
			return true;
		num = 1;
	}
	bool linked = FindLinkOfNode(to->m_node, from->m_node) != -1;
	if (!pool->HasFree(pool->m_nodes, pool->m_firstFree.node, num)) {
		m_from->bDone = false;
		*goOn = false;
		return false;
	}
	bool fromAgain = false;
	if (num != 0)
		fromAgain = evenBlocked;
	if (!evenBlocked && to != &newTo) {
		CSeekWay way;
		way.SetFrom(m_from);
		way.SetTo(to);
		way.GetHit(way.m_radius);
		return true;
	}
	if (to == &newTo) {
		InsertNode(to->m_node);
		num--;
	}
	if (from == &newFrom && num != 0)
		from = (CSeekTargetNode *)InsertNode(newFrom.m_node);
	from->SetDone(true);
	from->bUnk4_3 = false;
	if (fromAgain)
		m_from->bDone = false;
	if (linked)
		from->bUnk4_2 = false;
	else
		from->bUnk4_2 = true;
	return true;
}

bool
CSeekWay::FindWayTo(CPedSeek *seek)
{
	if (seek->GetKind2() != 0 && seek->IsNext(m_from)) {
		m_from->bDone = false;
		return true;
	}
	if (m_from->GetType() == SEEK_TARGET_NONE || m_to->GetType() == SEEK_TARGET_NONE)
		return AddTargetAtHit(seek);
	if (seek->IsNear(this))
		return AddTargetAtHit(seek);
	int32 goOn;
	if (seek->IsFar(this)) {
		if (AddNodes(seek, true, &goOn, -1.0f, 0.98f))
			return true;
		if (!goOn)
			return false;
		return AddTargetAtHit(seek);
	}
	if (!GetHit(m_radius)->bFree) {
		goOn = true;
		return AddTargetAtHit(seek);
	}
	return AddSecondEntity(seek);
}

bool
CSeekWay::ProcessNew(CPedSeek *seek)
{
	CSeekTargetPool::GetInstance();
	if (!m_from->IsDone()) {
		m_from->bDone = true;
		m_from->bUnk4_2 = false;
		bool result = FindWayTo(seek);
		m_from->bUnk4_8 = false;
		return result;
	}
	return true;
}

// Does the way come back to a place where it was before?
bool
CSeekWay::RemoveLoops(CPedSeek *seek)
{
	CSeekTargetPool::GetInstance();
	if (m_from->IsUnk4_5()) {
		m_from->bUnk4_5 = false;
		if (seek->IsFirst(m_from))
			return false;
		CSeekTarget *target;
		for (target = m_from->GetPrev(); target && !seek->IsFirst(target); target = target->GetPrev())
			if (IsSamePlace(seek, target)) {
				CSeekTarget *to = m_to;
				SetFromAndNext(target);
				RemoveUntil(seek, to);
				return true;
			}
		for (target = m_from->GetNext(); target && !seek->IsLast(target); target = target->GetNext())
			if (IsSamePlace(seek, target)) {
				RemoveUntil(seek, target->GetNext());
				return true;
			}
	}
	return false;
}

bool
CSeekWay::ProcessTargets(CPedSeek *seek)
{
	if (seek->GetKind2() != 0 && seek->IsNext(m_from))
		return false;
	RemoveLoops(seek);
	ProcessChanged(seek);
	return true;
}

// The second target is reached: it goes in front of the first one, the targets before it are removed except one
void
CSeekWay::PassTo(CPedSeek *seek)
{
	CSeekTarget *from = m_from;
	CSeekTarget *to = m_to;
	CSeekTargetPool *pool = CSeekTargetPool::GetInstance();
	pool->Unlink(to);
	pool->InsertBefore(to, from);
	SetTo(from->GetNext());
	to->bDone = true;
	to->bChanged = false;
	to->bUnk4_2 = false;
	for (int32 i = 0; i < 1.0f && to; i++)
		to = to->GetPrev();
	if (to) {
		CSeekTarget *prev = to->GetPrev();
		while (prev) {
			pool->Unlink(prev);
			pool->Free(prev);
			prev = to->GetPrev();
		}
	}
}
