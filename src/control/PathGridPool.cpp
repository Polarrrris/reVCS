// The one grid that all CPedSeek share (0x2f4e70-0x2f4f08)
#include "pathgrid.h"

CPathGridPool::CPathGridPool()
{
	*(CPathGrid **)&m_grids[0] = nil;
	m_firstFree = &m_grids[0];
}

CPathGridPool *
CPathGridPool::GetInstance()
{
	static CPathGridPool pool; // 0x520690
	return &pool;
}

void
CPathGridPool::Free(CPathGrid *grid)
{
	*(CPathGrid **)grid = m_firstFree;
	m_firstFree = grid;
}
