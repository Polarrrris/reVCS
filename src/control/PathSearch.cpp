// The search for the shortest way between two path nodes, new in VCS; names ours. The functions lie in several places:
// 0x10B598, 0x11C9E0-0x11CFE8, 0x2615B0, 0x403798, 0x42D670-0x42DB68, 0x471F08-0x472188 (small library functions of
// their own files)
#include "pathsearch.h"

extern "C" void *memset(void *p, int value, size_t size);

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
