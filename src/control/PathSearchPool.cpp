// The search for the shortest way, see PathSearch.cpp
#include "pathsearch.h"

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
