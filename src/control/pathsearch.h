// The search for the shortest way between two path nodes (A*), new in VCS; CPathFind::DoPathSearch of LCS had lists
// inside CPathFind instead. All names are ours
#pragma once
#include "pathfind.h"
#include "searchgraph.h"

struct tSearchNode { // size 0x10 ok
	uint16 id; // 0x0, number of the path node
	uint16 parent; // 0x2, index in the pool, 0: none
	float dist; // 0x4, from the start
	float estimate; // 0x8, to the end
	uint16 next; // 0xC, index in the pool of the next one in the same list, 0: none
	tSearchNode *GetLast(tSearchNode *pool); // 0x10B598
};

// The entry 0 of the pool is never used; its `next` is the first free entry
struct tSearchNodePool {
	tSearchNode *nodes;
	tSearchNodePool(tSearchNode *nodes, uint16 num); // 0x403798
};

// a template: its functions are never inline and stand behind the code of all files
template<int32 N> class CSearchNodeList {
public: // size 0x14 ok with ten lists; by the last digit of the number
	uint16 first[N];
	CSearchNodeList(); // 0x471F08
	void Insert(tSearchNode *node, tSearchNode *pool); // 0x471F38
	void Remove(int32 list, tSearchNode *node, tSearchNode *prev, tSearchNode *pool); // 0x471F80
	tSearchNode *RemoveBest(tSearchNode *pool); // 0x471FA8
	bool Find(uint16 id, tSearchNode *pool, tSearchNode **node, tSearchNode **prev, int32 *list); // 0x472080
	void Clear(tSearchNode *pool); // 0x472100
};

template<int32 N> CSearchNodeList<N>::CSearchNodeList() { memset(first, 0, sizeof(first)); }

template<int32 N> void
CSearchNodeList<N>::Insert(tSearchNode *node, tSearchNode *pool)
{
	int32 list = node->id % (uint32)N;
	if (first[list] != 0) {
		uint16 head = first[list];
		node->next = head;
	}
	first[list] = node - pool;
}

template<int32 N> void
CSearchNodeList<N>::Remove(int32 list, tSearchNode *node, tSearchNode *prev, tSearchNode *pool)
{
	if (prev)
		prev->next = node->next;
	else
		first[list] = node->next;
	node->next = 0;
}

template<int32 N> tSearchNode *
CSearchNodeList<N>::RemoveBest(tSearchNode *pool)
{
	tSearchNode *best = nil, *bestPrev;
	int32 bestList;
	float bestDist = 1.0e23f;
	for (int32 i = 0; i < N; i++) {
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

template<int32 N> bool
CSearchNodeList<N>::Find(uint16 id, tSearchNode *pool, tSearchNode **node, tSearchNode **prev, int32 *list)
{
	*list = id % (uint32)N;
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

template<int32 N> void
CSearchNodeList<N>::Clear(tSearchNode *pool)
{
	for (int32 i = 0; i < N; i++) {
		if (first[i] != 0) {
			tSearchNode *node = &pool[first[i]];
			tSearchNode *last = node->GetLast(pool);
			last->next = pool->next;
			pool->next = node - pool;
			first[i] = 0;
		}
	}
}

class CPathGraph : public CSearchGraph {
public: // size 0x8 ok, vtable 0x491F48
	virtual float GetDistance(uint16 node1, uint16 node2); // 0x42D670
	virtual float GetEstimate(uint16 node1, uint16 node2); // 0x42D790
	virtual void GetNeighbours(uint16 node, int32 *num, tNeighbour *neighbours, bool *stop); // 0x42D898
	virtual void GetPositions(uint16 node1, uint16 node2, CVector *pos1, CVector *pos2); // 0x42DA28
	// 0x4 ok; bit 0 (name ours): disabled nodes too
	union {
		int32 m_flags;
		struct {
			uint32 m_bIncludeDisabled : 1;
		};
	};
	void SetIncludeDisabled(bool on) { m_bIncludeDisabled = on; }
	CPathGraph(); // 0x42DB40
};

struct tPathRequest { // size 0x14 ok
	enum { SEARCHING, FOUND, NO_WAY, POOL_FULL };
	uint16 start, end;
	int32 status;  // 0x4
	uint16 *path;  // 0x8, from the end to the start
	int16 maxNodes;  // 0xC, not tested
	uint16 numNodes; // 0xE
	float dist;  // 0x10
	tPathRequest(uint16 start, uint16 end, uint16 *path, int16 maxNodes); // 0x2615B0
};

class CPathSearch {
public: // size 0x34 ok
	tSearchNode *m_pool; // 0x0
	CSearchNodeList<10> m_open, m_closed; // 0x4, 0x18
	CSearchGraph *m_graph; // 0x2C
	tSearchNode *m_current; // 0x30, for walking back
	CPathSearch(const tSearchNodePool &pool, CSearchGraph *graph); // 0x11C9E0
	CPathSearch(); // 0x11CA40
	bool Start(tPathRequest *request); // 0x11CA80
	float GoToBest(tPathRequest *request); // 0x11CB20
	uint16 GetCurrentId(); // 0x11CB88
	void GoToParent(); // 0x11CBB0
	void EndWalk(); // 0x11CBD0
	void GetPath(tPathRequest *request); // 0x11CBD8
	bool Step(tPathRequest *request); // 0x11CC78, true when it is finished
	void Clear(); // 0x11CF50
	tSearchNode *Alloc(); // 0x11CF88, the entry 0 when the pool is empty
	void Free(tSearchNode *node); // 0x11CFC8
};

// The searches for single peds (CPedSeek, 0x17AE90 and 0x17B1A0): a pool of one search with a pool of 0 nodes, so it
// cannot be in real use
class CPathSearchPool {
public: // size 0x38 ok
	CPathSearch *m_firstFree; // 0x0; the first word of a free search is the next one
	CPathSearch m_searches[1]; // 0x4
	tSearchNode m_nodes[0];  // 0x38
	CPathSearchPool(); // 0x261358
	CPathSearch *Get(int8 index) { return index == -1 ? nil : &m_searches[index]; }
	void Free(int8 index); // 0x261428
	static CPathSearchPool *GetInstance(); // 0x2613D8
};
