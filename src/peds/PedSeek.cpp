// CPedSeek: the way of a ped, new in VCS (0x17A830 to 0x17C2DF); names ours. The targets lie in CSeekTargetPool, linked
// by their indices
#include "ped.h"
#include "seekway.h"
#include "pathsearch.h"
#include "pathgrid.h"
#include "seeknodes.h"
#include "general.h"

// Is it the phase that it began with?
bool
CPedSeek::sKindLoop::Add(int32 k)
{
	if (kind == k)
		return true;
	if (kind == 0)
		kind = k;
	return false;
}

void
CPedSeek::GetNodes(CSeekTarget *target, CSeekTargetNode **prev, CSeekTargetNode **next)
{
	*prev = NULL;
	*next = NULL;
	CSeekTarget *other = target->GetPrev();
	if (other && other->GetType() == SEEK_TARGET_NODE) {
		*prev = (CSeekTargetNode *)other;
		CSeekTarget *nextTarget = target->GetNext();
		if (nextTarget && nextTarget->GetType() == SEEK_TARGET_NODE)
			*next = (CSeekTargetNode *)nextTarget;
	}
}

void
CPedSeek::GetLinkFlags(CSeekTargetNode *node1, CSeekTargetNode *node2, bool *crossesRoad, bool *trafficLight)
{
	*crossesRoad = false;
	*trafficLight = false;
	CPathNode *node = &gpThePaths->m_pathNodes[node1->m_node];
	for (int32 i = 0; i < node->numLinks; i++) {
		if (gpThePaths->ConnectedNode(node->firstLink + i) == node2->m_node) {
			if (gpThePaths->ConnectionCrossesRoad(node->firstLink + i))
				*crossesRoad = true;
			if (gpThePaths->ConnectionHasTrafficLight(node->firstLink + i))
				*trafficLight = true;
		}
	}
}

bool
CPedSeek::GetLinkFlags(bool *crossesRoad, bool *trafficLight)
{
	CSeekTargetNode *prev, *next;
	GetNodes(GetFirst(), &prev, &next);
	if (prev && next) {
		GetLinkFlags(prev, next, crossesRoad, trafficLight);
		return true;
	}
	*crossesRoad = false;
	*trafficLight = false;
	return false;
}

CPedSeek::CPedSeek()
	: m_first(SEEK_TARGET_NO_INDEX), m_last(SEEK_TARGET_NO_INDEX), m_obstacle(SEEK_TARGET_NO_INDEX), m_nDistance(2),
	  m_nDistance2(200)
{
	m_nPhase = SEEKPHASE_NONE;
	m_nObstaclePhase = SEEKPHASE_NONE;
	bUsesCarPaths = false;
	bUnk24_10 = false;
	bUnk24_12 = false;
	m_nStepMode = 0;
	bLimitsSteps = false;
	bUnk24_17 = false;
	bWayWasLong = false;
	m_nAddsRandomTargets = 0;
	bFinished = false;
	bReached = false;
	m_search = -1;
	m_graph.m_grid = -1;
	m_nDoneDistance = 4;
	m_lastPos.x = 0.0f;
	m_lastPos.y = 0.0f;
	m_distance = 0.0f;
	m_totalDistance = 0.0f;
	m_nNumWays = 0;
}

CPedSeek::~CPedSeek() { Free(); }

void
CPedSeek::Free()
{
	FreeSearch();
	FreeGrid();
	if (m_first != SEEK_TARGET_NO_INDEX) {
		CSeekTarget *target = CSeekTargetPool::GetInstance()->Get(m_first);
		while (target->GetPrev())
			target = target->GetPrev();
		CSeekTargetPool::GetInstance()->FreeAll(target);
		m_first = SEEK_TARGET_NO_INDEX;
	}
	m_nObstaclePhase = SEEKPHASE_NONE;
	m_nPhase = SEEKPHASE_NONE;
}

bool
CPedSeek::AddRandomTarget(CSeekTarget *target)
{
	bool added;
	if (AddsRandomTargets() == 1)
		added = AddTargetInDirection(target, NULL);
	else
		added = true;
	if (!added)
		return false;
	m_last = CSeekTargetPool::GetInstance()->GetIndex(target->GetNext());
	return true;
}

void
CPedSeek::Clear()
{
	bFinished = false;
	bReached = false;
	m_last = SEEK_TARGET_NO_INDEX;
	Free();
}

bool
CPedSeek::IsNext(CSeekTarget *target)
{
	CSeekTarget *obstacle = CSeekTargetPool::GetInstance()->Get(m_obstacle);
	CSeekTarget *next = obstacle->GetNext();
	return obstacle == target || next == target;
}

bool
CPedSeek::IsFirst(CSeekTarget *target)
{
	return CSeekTargetPool::GetInstance()->Get(m_first) == target;
}

bool
CPedSeek::IsLast(CSeekTarget *target)
{
	return CSeekTargetPool::GetInstance()->Get(m_last) == target;
}

bool
CPedSeek::TestObstacle(CSeekWay *way)
{
	if (!way->m_from->HasObstacle())
		return true;
	uint16 index = CSeekTargetPool::GetInstance()->GetIndex(way->m_from);
	if (GetObstaclePhase() != SEEKPHASE_NONE) {
		if (IsNext(way->m_from))
			return false;
		EndObstacle();
	}
	m_obstacle = index;
	m_nObstaclePhase = SEEKPHASE_1;
	return false;
}

void
CPedSeek::FreeSearch()
{
	if (m_search == -1)
		return;
	CPathSearchPool *pool = CPathSearchPool::GetInstance();
	CPathSearch *search = pool->Get(m_search);
	search->EndWalk();
	search->Clear();
	pool->Free(m_search);
	m_search = -1;
}

void
CPedSeek::FreeGrid()
{
	m_graph.Free();
}

bool
CPedSeek::GoToNextWay(CSeekWay *way)
{
	CSeekTargetPool *pool = CSeekTargetPool::GetInstance();
	if (way->m_to->GetNext() == NULL) {
		way->SetFromAndNext(pool->Get(m_first));
		return false;
	}
	way->GoToNext();
	return true;
}

bool
CPedSeek::IsWayLong(int32 numWays, float distance)
{
	return distance > 100.0f && numWays >= 7;
}

// Removes all targets between the first and the last one
void
CPedSeek::StartAgain()
{
	CSeekTargetPool *pool = CSeekTargetPool::GetInstance();
	CSeekWay way;
	way.SetFromAndNext(pool->Get(m_first));
	way.SetRadius(way.m_from->GetRadius());
	CSeekTarget *last = pool->Get(m_last);
	while (way.m_to != last)
		way.RemoveTo(this);
	m_nPhase = SEEKPHASE_NEW;
	m_current = m_first;
	way.m_from->SetDone(false);
	way.m_to->SetDone(true);
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline void
SetPosition2D(CVector2D &dst, const CVector &pos)
{
	dst.x = pos.x;
	dst.y = pos.y;
}

#define SET_PHASE(k) \
	if (loop.Add(k) || m_nStepMode == 2) \
		finished = true; \
	m_nPhase = k
// Works on the way in steps, each of them with the piece of the way that m_current begins
void
CPedSeek::Process()
{
	CSeekTargetPool *pool = CSeekTargetPool::GetInstance();
	CPathSearchPool::GetInstance();
	CPathGridPool::GetInstance();
	CSeekTarget *first = pool->Get(m_first);
	float distSqr = (CVector2D(first->GetPosition()) - m_lastPos).MagnitudeSqr();
	SetPosition2D(m_lastPos, first->GetPosition());
	if (distSqr > 400.0f)
		StartAgain();

	sKindLoop loop;
	loop.kind = 0;
	bool finished = false;
	CSeekWay way(first->GetRadius());
	way.SetFromAndNext(pool->Get(m_current));
	int32 numSteps = GetNumSteps();
	numSteps = CGeneral::GetRandomNumberInRange(0, 99) + 1; // left from a test
	for (int32 i = 0; !finished && i < numSteps;) {
		i++;
		switch (GetPhase()) {
		case SEEKPHASE_MEASURE: {
			CSeekTarget *from = way.m_from;
			from->Leave();
			if (!GoToNextWay(&way)) {
				if (!IsWayLong(m_nNumWays, m_distance)) {
					if (bWayWasLong) {
						from->bDone = false;
						bWayWasLong = false;
					}
					if (m_nAddsRandomTargets != 0 && m_nNumWays < 3)
						AddRandomTarget(from->GetNext());
				} else
					bWayWasLong = true;
				SET_PHASE(SEEKPHASE_NEW);
			} else {
				m_nNumWays++;
				m_distance += way.GetDistance();
			}
			break;
		}
		case SEEKPHASE_NEW:
			if (way.ProcessNew(this)) {
				finished = false;
				if (way.m_from->IsDone() && !GoToNextWay(&way)) {
					SET_PHASE(SEEKPHASE_TARGETS);
				}
			} else
				finished = true;
			break;
		case SEEKPHASE_TARGETS:
			way.ProcessTargets(this);
			if (!way.m_from->IsChanged() && !GoToNextWay(&way)) {
				SET_PHASE(SEEKPHASE_OBSTACLES);
				m_distance = 0.0f;
				m_nNumWays = 255;
			}
			break;
		case SEEKPHASE_OBSTACLES:
			if (!TestObstacle(&way)) {
				way.SetFromAndNext(pool->Get(m_first));
				SET_PHASE(SEEKPHASE_MEASURE);
				m_totalDistance = m_distance;
				m_nNumWays = 0;
				m_distance = 0.0f;
			} else {
				float distance = way.GetDistance();
				m_nNumWays++;
				m_distance += distance;
				if (IsWayLong(m_nNumWays, m_distance) && way.m_to->GetNext()) {
					SET_PHASE(SEEKPHASE_SHORTEN);
					m_totalDistance = m_distance;
				} else if (!GoToNextWay(&way)) {
					SET_PHASE(SEEKPHASE_MEASURE);
					m_totalDistance = m_distance;
					m_nNumWays = 0;
					m_distance = 0.0f;
				}
			}
			break;
		case SEEKPHASE_SHORTEN:
			if (way.m_to->GetNext())
				way.RemoveTo(this);
			else {
				way.SetFromAndNext(pool->Get(m_first));
				SET_PHASE(SEEKPHASE_MEASURE);
				m_nNumWays = 0;
				m_distance = 0.0f;
			}
			break;
		}
		if (m_nStepMode == 0)
			finished = true;
	}
	m_current = pool->GetIndex(way.m_from);
}

void
CPedSeek::EndObstacle()
{
	CSeekTargetPool::GetInstance()->Get(m_obstacle)->SetChanged();
	FreeSearch();
	FreeGrid();
	m_nObstaclePhase = SEEKPHASE_NONE;
	bUnk24_17 = false;
	m_obstacle = SEEK_TARGET_NO_INDEX;
}

bool
CPedSeek::IsAtEnd()
{
	CSeekTargetPool *pool = CSeekTargetPool::GetInstance();
	CSeekWay way;
	way.SetFromAndNext(pool->Get(m_first));
	way.SetRadius(way.m_from->GetRadius());
	if (!way.m_from->IsDone())
		return false;
	if (GetObstaclePhase() != SEEKPHASE_NONE && IsNext(way.m_from))
		return false;
	return true;
}

CVector
CPedSeek::GetPos()
{
	CSeekTargetPool *pool = CSeekTargetPool::GetInstance();
	CSeekWay way;
	way.SetFromAndNext(pool->Get(m_first));
	return way.m_to->GetPosition();
}

uint8
CPedSeek::GetPathType()
{
	return !bUsesCarPaths;
}

bool
CPedSeek::IsNear(CSeekWay *way)
{
	if (!way->m_from->IsAlwaysFar() && way->GetDistance() < m_nDistance)
		return true;
	return false;
}

bool
CPedSeek::IsFar(CSeekWay *way)
{
	if (way->m_from->IsAlwaysFar())
		return true;
	if (way->GetDistance() > m_nDistance2)
		return true;
	return false;
}

int32
CPedSeek::GetNumSteps()
{
	return bLimitsSteps ? 20 : 1000000;
}

float
CPedSeek::GetDoneDistance(CSeekTarget *target)
{
	float radius = target->GetRadius();
	float factor = m_nDoneDistance * 0.25f;
	return radius * factor;
}

float
CPedSeek::GetDoneDistance()
{
	return GetDoneDistance(CSeekTargetPool::GetInstance()->Get(m_first));
}

CSeekTarget *
CPedSeek::GetFirst()
{
	return CSeekTargetPool::GetInstance()->Get(m_first);
}

// Adds a target behind the given one: the neighbour node that lies nearest to the direction. Without a target before it
// and without dir the direction is random
bool
CPedSeek::AddTargetInDirection(CSeekTarget *target, CVector2D *dir)
{
	CSeekTarget *prev = target->GetPrev();
	CVector2D ownDir;
	CSeekWay way;
	if (prev == NULL) {
		if (dir == NULL) {
			ownDir.x = -1.0f + base::RandomReal() * 2.0f;
			ownDir.y = -1.0f + base::RandomReal() * 2.0f;
			if (ownDir.x == 0.0f)
				ownDir.x += 0.0001f;
			dir = &ownDir;
		}
		dir->Normalise();
	} else {
		dir = &ownDir;
		way.SetFromAndNext(prev);
		const CVector &wayDir = way.GetDir();
		ownDir.x = wayDir.x;
		ownDir.y = wayDir.y;
	}
	CVector dir3(dir->x, dir->y, 0.0f);
	CPathNode *node;
	if (target->GetType() == SEEK_TARGET_NODE)
		node = &gpThePaths->m_pathNodes[((CSeekTargetNode *)target)->m_node];
	else {
		node = FindNodeInDirection(target, target->GetRadius(), dir3, GetPathType(), true, 100.0f, -1.0f, 1.0f);
		if (node == NULL) {
			CVector step(dir->x, dir->y, 0.0f);
			CVector pos = target->GetPosition() + step * 5.0f;
			CSeekTargetPoint point(pos);
			way.SetEnds(target, &point);
			if (!way.GetHit(way.m_radius)->bFree)
				pos = way.GetHit(way.m_radius)->m_point.GetPoint() - way.GetDir() * target->GetRadius();
			way.SetFromAndNext(target);
			return way.InsertPoint(pos) != NULL;
		}
	}
	CPathNode *best = NULL;
	float bestDot = -2.0f;
	for (int32 i = 0; i < node->numLinks; i++) {
		CPathNode *other = &gpThePaths->m_pathNodes[gpThePaths->ConnectedNode(node->firstLink + i)];
		CVector toOther = other->GetPosition();
		toOther -= target->GetPosition();
		toOther.z = 0.0f;
		toOther.Normalise();
		float dot = DotProduct(toOther, dir3);
		if (dot > bestDot) {
			bestDot = dot;
			best = other;
		}
	}
	uint16 index = best - gpThePaths->m_pathNodes;
	way.SetFrom(target);
	way.SetTo(NULL);
	return way.InsertNode(index) != NULL;
}

bool
CPedSeek::HasTrafficLight()
{
	bool crossesRoad, trafficLight;
	if (!GetLinkFlags(&crossesRoad, &trafficLight))
		return false;
	return trafficLight;
}

bool
CPedSeek::CrossesRoad()
{
	bool crossesRoad, trafficLight;
	if (!GetLinkFlags(&crossesRoad, &trafficLight))
		return false;
	return crossesRoad;
}

CEntity *
CPedSeek::FindTarget()
{
	CSeekTarget *target = CSeekTargetPool::GetInstance()->Get(m_last);
	if (target->GetType() == SEEK_TARGET_ENTITY)
		return ((CSeekTargetEntity *)target)->m_entity;
	return NULL;
}

CVector
CPedSeek::GetTargetPos()
{
	return CSeekTargetPool::GetInstance()->Get(m_last)->GetPosition();
}

//! GUESS: nothing uses this any more, only its constructor is left
CPathGraph gUnk4E3440;
