// CSeekWay: is the straight way between two targets of a ped free, new in VCS (0x396BC0 to 0x3993EF); names ours
#include "formats.h"
#include "seekway.h"
#include "playertargets.h"
#include "world.h"
#include "waterlevel.h"
#include "seeknodes.h"
#include "colstore.h"

static const float gMaxDrop = CSeekTarget::GetStepHeight() + 1.5f; // 0x7094E0

sSeekWayHit *
CSeekWay::GetHit(float width)
{
	if (bUpdateHit) {
		CVector from = m_from->GetPosition();
		CVector to = m_to->GetPosition();
		CVector side = GetSide();
		from -= GetDir() * m_radius;
		to += GetDir() * m_radius;
		if (width > 0.299f) {
			side *= width;
			TestWay(from, to, m_dir, side, this, m_distance, true, true, false);
		} else
			TestWay(from, to, m_dir, side, this, m_distance, false, true, false);
		bUpdateHit = false;
	}
	return this;
}

float
CSeekWay::GetDistance()
{
	if (bUpdateDir) {
		UpdateDir();
		bUpdateDir = false;
	}
	return m_distance;
}

const CVector &
CSeekWay::GetDir()
{
	if (bUpdateDir) {
		UpdateDir();
		bUpdateDir = false;
	}
	return m_dir;
}

// Goes along the way in steps: a wall, water or a drop?
void
TestGroundOfWay(const CVector &from, const CVector &to, sSeekWayHit *hit, bool withStep, int32 numSteps)
{
	hit->bFree = true;
	float length = (from - to).Magnitude();
	CVector pos = from;
	float stepLength = length / numSteps;
	if (stepLength > 1.0f)
		stepLength = 1.0f;
	CVector step = (to - from) * stepLength * (1.0f / length);
	for (; numSteps > 0; numSteps--) {
		if (numSteps == 1)
			pos = to;
		else
			pos += step;
		if (withStep) {
			CSeekTarget::GetStepHeight();
			CSeekTarget::GetStepHeight();
		}
		float water;
		if (CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &water, false)) {
			CVector start(pos.x, pos.y, water);
			CColPoint point;
			CEntity *entity = NULL;
			if (!CWorld::ProcessVerticalLine(
					start, pos.z, point, entity, true, false, false, false, false, false, NULL)) {
				hit->bFree = false;
				hit->m_point.SetPoint(start);
				hit->m_entity = NULL;
				hit->m_point.SetNormal(-step);
				if (withStep) {
					CSeekTarget::GetStepHeight();
					CSeekTarget::GetStepHeight();
				}
				return;
			}
		} else {
			CColPoint point;
			CEntity *entity;
			if (!CWorld::ProcessVerticalLine(CVector(pos.x, pos.y, pos.z + CSeekTarget::GetStepHeight()),
					pos.z - gMaxDrop + CSeekTarget::GetStepHeight(), point, entity, true, false, false, false, false,
					false, NULL)) {
				hit->bFree = false;
				hit->m_entity = entity;
				hit->m_point.SetPoint(pos - numSteps * step);
				hit->m_point.SetNormal(-step);
				if (withStep) {
					CSeekTarget::GetStepHeight();
					CSeekTarget::GetStepHeight();
				}
				return;
			}
		}
	}
}

void
TestWay(CVector from, CVector to, const CVector &dir, const CVector &side, sSeekWayHit *hit, float distance, bool wide,
	bool level, bool unk)
{
	float distSqr = (from - to).MagnitudeSqr();
	if (distSqr == 0.0f) {
		hit->bFree = true;
		return;
	}
	bool isNear = distSqr < 25.0f;
	if (__builtin_fabsf(from.z - to.z) > distance) { // steeper than 45 degrees
		hit->m_entity = NULL;
		hit->m_point.SetPoint(from);
		hit->m_point.SetNormal(-dir);
		hit->bFree = false;
		return;
	}
	CVector offsets[6] = { CVector(0.0f, 0.0f, 0.15f), CVector(0.0f, 0.0f, 0.25f), CVector(side.x, side.y, 0.15f),
		CVector(side.x, side.y, 0.25f), CVector(-side.x, -side.y, 0.15f), CVector(-side.x, -side.y, 0.25f) };
	uint8 numLines = 2;
	if (wide)
		numLines = 6;
	hit->bFree = false;
	float lowDistSqr;
	for (int32 i = 0; i < numLines; i++) {
		if ((i & 1) == 0)
			lowDistSqr = -1.0f;
		CVector start, end;
		start = from + offsets[i];
		end = to + offsets[i];
		if (level)
			end.z = start.z;
		hit->bFree = !CWorld::ProcessLineOfSight(
			start, end, hit->m_point, hit->m_entity, true, false, false, false, false, false);
		if (!hit->bFree) {
			if (!isNear)
				return;
			if (__builtin_fabsf(hit->m_point.GetNormal().z) > 0.94f)
				hit->bFree = true;
			else {
				CVector toHit = hit->m_point.GetPoint() - start;
				if (lowDistSqr == -1.0f)
					lowDistSqr = toHit.MagnitudeSqr();
				else {
					float lowDist = sqrtf(lowDistSqr);
					float dist = toHit.Magnitude();
					if (dist < lowDist)
						return;
					if ((dist - lowDist) * 10.0f < 0.839f) // a wall and no slope
						return;
					hit->bFree = true;
				}
			}
		}
	}
	if (hit->bFree)
		TestGroundOfWay(from, to, hit, unk, 3);
}

void
CSeekWay::UpdateDir()
{
	m_dir = m_to->GetPosition() - m_from->GetPosition();
	m_dir.z = 0.0f;
	m_distance = m_dir.Magnitude();
	if (m_distance == 0.0f) {
		m_dir.x = 1.0f;
		m_dir.y = 0.0f;
		m_dir.z = 0.0f;
	} else
		m_dir *= 1.0f / m_distance;
}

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
	if (seek->GetObstaclePhase() != SEEKPHASE_NONE && (seek->IsNext(m_to) || seek->IsNext(m_from)))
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
	if (from->m_secondEntity == NULL)
		from->bHasSecondEntity = false;
	if (!from->HasSecondEntity())
		return true;
	CSeekTargetEntity *to = (CSeekTargetEntity *)m_to;
	if (to->GetType() == SEEK_TARGET_NONE) {
		to->SetEntity(from->m_secondEntity);
		return true;
	}
	return InsertEntity(from->m_secondEntity) != NULL;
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
	m_from->bHasObstacle = true;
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
		from->bHasObstacle = false;
	else
		from->bHasObstacle = true;
	return true;
}

bool
CSeekWay::FindWayTo(CPedSeek *seek)
{
	if (seek->GetObstaclePhase() != SEEKPHASE_NONE && seek->IsNext(m_from)) {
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
		m_from->bHasObstacle = false;
		bool result = FindWayTo(seek);
		m_from->bAlwaysFar = false;
		return result;
	}
	return true;
}

// Does the way come back to a place where it was before?
bool
CSeekWay::RemoveLoops(CPedSeek *seek)
{
	CSeekTargetPool::GetInstance();
	if (m_from->TestsLoops()) {
		m_from->bTestLoops = false;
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
	if (seek->GetObstaclePhase() != SEEKPHASE_NONE && seek->IsNext(m_from))
		return false;
	RemoveLoops(seek);
	ProcessChanged(seek);
	return true;
}

void
CSeekWay::SetFromAndNext(CSeekTarget *from)
{
	SetFrom(from);
	SetTo(m_from->GetNext());
}

static const float gMeetingRadiusFactors[2] = { 1.2f, 1.3f }; // 0x4BB118, name ours

// Does a ped that goes on in the direction dir run into the obstacle? The smaller radius is enlarged
bool
TestMeetingWithObstacle(tPlayerTarget *own, tPlayerTarget *obstacle, const CVector &dir, const CVector &pos,
	const CVector &obstaclePos, float *time, CVector *point, int32 kind, float radius, float obstacleRadius,
	float distance)
{
	if (obstacle->m_pEntity == NULL || own->m_speedSq == 0.0f)
		return false;
	CVector speedVec;
	float speed = sqrtf(own->m_speedSq);
	float newSpeed;
	if (speed < 4.0f) {
		newSpeed = 4.0f;
		speedVec = own->m_moveSpeed * newSpeed * (1.0f / speed);
	} else {
		speedVec = own->m_moveSpeed * 1.25f;
		newSpeed = speed * 1.25f;
	}
	speedVec = dir; // so the vector above is not used
	speedVec *= newSpeed;
	//! MAYBE: read through a pointer
	const float *factors = gMeetingRadiusFactors;
	float factor = factors[kind];
	float sum = radius < obstacleRadius ? radius * factor + obstacleRadius : radius + obstacleRadius * factor;
	return WillPointsMeet(pos, speedVec, obstaclePos, obstacle->m_moveSpeed, true, time, point, sum, *time);
}

CVector
CSeekWay::GetSide()
{
	return CrossProduct(GetDir(), CVector(0.0f, 0.0f, 1.0f));
}

float
CSeekTarget::GetMaxHeight()
{
	return 5.0f;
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
	to->bHasObstacle = false;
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
