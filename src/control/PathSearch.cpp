// The search for the shortest way between two path nodes, new in VCS; names ours. The functions lie in several places:
// 0x10B598, 0x11C9E0-0x11CFE8, 0x2615B0, 0x403798, 0x42D670-0x42DB68, 0x471F08-0x472188 (small library functions of
// their own files)
#include "pathsearch.h"
extern "C" void *memset(void *p, int value, size_t size);

tSearchNode *
tSearchNode::GetLast(tSearchNode *pool)
{
	tSearchNode *last;
	if (next != 0)
		last = pool[next].GetLast(pool);
	else
		last = this;
	return last;
}

CPathSearch::CPathSearch(const tSearchNodePool &pool, CSearchGraph *graph)
{
	m_graph = graph;
	m_current = nil;
	m_pool = pool.nodes;
}

CPathSearch::CPathSearch()
{
	m_graph = nil;
	m_current = nil;
	m_pool = nil;
}

bool
CPathSearch::Start(tPathRequest *request)
{
	Clear();
	request->status = tPathRequest::SEARCHING;
	tSearchNode *node = Alloc();
	if (m_pool == node) {
		request->status = tPathRequest::POOL_FULL;
		return false;
	}
	node->dist = 0.0f;
	node->id = request->start;
	node->estimate = m_graph->GetEstimate(node->id, request->end);
	node->parent = 0;
	m_open.Insert(node, m_pool);
	return true;
}

float
CPathSearch::GoToBest(tPathRequest *) // the parameter is not used; the only caller passes it
{
	m_current = m_open.RemoveBest(m_pool);
	m_open.Insert(m_current, m_pool);
	return m_current->dist;
}

uint16
CPathSearch::GetCurrentId()
{
	if (m_current && m_pool != m_current)
		return m_current->id;
	return 0xFFFF;
}

void
CPathSearch::GoToParent()
{
	m_current = &m_pool[m_current->parent];
}

void
CPathSearch::EndWalk()
{
	m_current = nil;
}

void
CPathSearch::GetPath(tPathRequest *request)
{
	request->dist = GoToBest(request);
	int32 n = 0;
	for (uint16 id = GetCurrentId(); id != 0xFFFF; id = GetCurrentId()) {
		request->path[n++] = id;
		GoToParent();
	}
	EndWalk();
	request->numNodes = n;
}

bool
CPathSearch::Step(tPathRequest *request)
{
	tSearchNode *best = m_open.RemoveBest(m_pool);
	if (best == nil) {
		request->status = tPathRequest::NO_WAY;
		return true;
	}
	request->dist = best->dist;
	if (best->id == request->end) {
		request->status = tPathRequest::FOUND;
		m_open.Insert(best, m_pool);
		return true;
	}

	tNeighbour neighbours[16];
	int32 num;
	bool stop;
	m_graph->GetNeighbours(best->id, &num, neighbours, &stop);
	if (stop) {
		request->status = tPathRequest::FOUND;
		m_open.Insert(best, m_pool);
		return true;
	}

	for (int32 i = 0; i < num; i++) {
		tSearchNode *node = Alloc();
		if (m_pool == node) {
			request->status = tPathRequest::POOL_FULL;
			m_open.Insert(best, m_pool);
			return true;
		}
		node->id = neighbours[i].id;
		node->dist = best->dist + neighbours[i].dist;

		tSearchNode *found, *prev;
		int32 list;
		if (m_open.Find(node->id, m_pool, &found, &prev, &list)) {
			if (found->dist <= node->dist) {
				Free(node);
				continue;
			}
			m_open.Remove(list, found, prev, m_pool);
			//! FAKE: the parent is set separately in all three branches, the last lines of the first two are the same
			uint16 parent = best - m_pool;
			node->parent = parent;
			node->estimate = found->estimate;
			Free(found);
			m_open.Insert(node, m_pool);
		} else if (m_closed.Find(node->id, m_pool, &found, &prev, &list)) {
			if (found->dist <= node->dist) {
				Free(node);
				continue;
			}
			m_closed.Remove(list, found, prev, m_pool);
			uint16 parent = best - m_pool;
			node->parent = parent;
			node->estimate = found->estimate;
			Free(found);
			m_open.Insert(node, m_pool);
		} else {
			uint16 parent = best - m_pool;
			node->parent = parent;
			node->estimate = m_graph->GetEstimate(node->id, request->end);
			m_open.Insert(node, m_pool);
		}
	}
	m_closed.Insert(best, m_pool);
	return false;
}

void
CPathSearch::Clear()
{
	m_open.Clear(m_pool);
	m_closed.Clear(m_pool);
}

tSearchNode *
CPathSearch::Alloc()
{
	if (m_pool->next == 0)
		return m_pool;
	tSearchNode *node = &m_pool[m_pool->next];
	m_pool->next = node->next;
	node->id = 0xFFFF;
	node->next = 0;
	return node;
}

void
CPathSearch::Free(tSearchNode *node)
{
	node->next = m_pool->next;
	m_pool->next = node - m_pool;
}

tPathRequest::tPathRequest(uint16 start, uint16 end, uint16 *path, int16 maxNodes)
{
	this->start = start;
	this->end = end;
	this->path = path;
	this->maxNodes = maxNodes;
	status = SEARCHING;
	numNodes = 0;
}

tSearchNodePool::tSearchNodePool(tSearchNode *nodes, uint16 num)
{
	this->nodes = nodes;
	for (int32 i = 0; i < num; i++)
		this->nodes[i].next = (i + 1) % num;
}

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

CSearchNodeList::CSearchNodeList() { memset(first, 0, sizeof(first)); }

void
CSearchNodeList::Insert(tSearchNode *node, tSearchNode *pool)
{
	int32 list = node->id % 10u;
	if (first[list] != 0) {
		uint16 head = first[list];
		node->next = head;
	}
	first[list] = node - pool;
}

void
CSearchNodeList::Remove(int32 list, tSearchNode *node, tSearchNode *prev, tSearchNode *pool)
{
	if (prev)
		prev->next = node->next;
	else
		first[list] = node->next;
	node->next = 0;
}

tSearchNode *
CSearchNodeList::RemoveBest(tSearchNode *pool)
{
	tSearchNode *best = nil, *bestPrev;
	int32 bestList;
	float bestDist = 1.0e23f;
	for (int32 i = 0; i < 10; i++) {
		if (first[i] == 0)
			continue;
		tSearchNode *prev = nil;
		for (tSearchNode *node = &pool[first[i]]; pool != node; node = &pool[node->next]) {
			float dist = node->estimate + node->dist;
			if (dist < bestDist) {
				bestDist = dist;
				bestPrev = prev;
				best = node;
				bestList = i;
			}
			prev = node;
		}
	}
	if (best != nil) {
		Remove(bestList, best, bestPrev, pool);
		return best;
	}
	return nil;
}

bool
CSearchNodeList::Find(uint16 id, tSearchNode *pool, tSearchNode **node, tSearchNode **prev, int32 *list)
{
	*list = id % 10u;
	*prev = nil;
	if (first[*list] == 0)
		return false;
	*node = &pool[first[*list]];
	while (pool != *node) {
		if ((*node)->id == id)
			return true;
		*prev = *node;
		*node = &pool[(*node)->next];
	}
	return false;
}

void
CSearchNodeList::Clear(tSearchNode *pool)
{
	for (int32 i = 0; i < 10; i++) {
		if (first[i] != 0) {
			tSearchNode *node = &pool[first[i]];
			tSearchNode *last = node->GetLast(pool);
			last->next = pool->next;
			pool->next = node - pool;
			first[i] = 0;
		}
	}
}

CPathSearchPool::CPathSearchPool()
{
	*(CPathSearch **)&m_searches[0] = nil;
	m_firstFree = &m_searches[0];
	tSearchNodePool(m_nodes, 0);
}

CPathSearchPool *
CPathSearchPool::GetInstance()
{
	static CPathSearchPool pool; // 0x510280
	return &pool;
}

void
CPathSearchPool::Free(int8 index)
{
	CPathSearch *search = Get(index);
	search->Clear();
	*(CPathSearch **)search = m_firstFree;
	m_firstFree = search;
}
