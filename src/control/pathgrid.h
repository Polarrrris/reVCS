// The small grid around an obstacle that a ped walks through (CPedSeek), new in VCS; all names ours. 0x17B1A0 fills it,
// the search of pathsearch.h uses it
#pragma once
#include "searchgraph.h"

class CPathGrid {
public: // size 0x1A0 ok
	// 0x000, three cells of ten bits in each; the lowest eight bits: the ways to the eight neighbours that are open
	uint32 m_cells[97];
	CPathGrid() {}
	uint8 unk_184[3];
	uint8 m_size; // 0x187, cells in one direction, 17 at most
	uint8 m_cellSize; // 0x188, metres
	CVector m_centre; // 0x190

	bool GetNeighbour(int16 cell, int32 dir, uint16 *neighbour); // 0x3DA480
	CVector GetPosition(int16 cell); // 0x3DA510
	bool IsOpen(int16 cell, int32 dir, uint16 *neighbour); // 0x3DA5E8
	int32 GetRow(int16 cell) { return cell / m_size; }
	int32 GetColumn(int16 cell) { return cell % m_size; }
	uint32 GetCell(int16 cell) { return m_cells[cell / 3] >> cell % 3 * 10; }
	//! MAYBE: a helper of ours, whether the original had one is not known
	bool IsInside(int16 cell)
	{
		if (cell < 0 || cell >= m_size * m_size)
			return false;
		return true;
	} // name ours
};

class CPathGridPool {
public: // size 0x1A4 ok
	CPathGrid m_grids[1];
	CPathGrid *m_firstFree; // 0x1A0; the first word of a free grid points to the next one
	CPathGridPool(); // 0x2F4E70
	static CPathGridPool *GetInstance(); // 0x2F4EA8
	void Free(CPathGrid *grid); // 0x2F4EF8
	CPathGrid *GetGrid(int16 index) { return &m_grids[index]; }
};

class CPathGridGraph : public CSearchGraph {
public: // vtable 0x48F828
	int16 m_grid; // 0x4, -1: none
	void Free()
	{
		if (m_grid == -1)
			return;
		CPathGridPool *pool = CPathGridPool::GetInstance();
		pool->Free(pool->GetGrid(m_grid));
		m_grid = -1;
	}
	virtual float GetDistance(uint16 cell1, uint16 cell2); // 0x12B758
	virtual float GetEstimate(uint16 cell1, uint16 cell2); // 0x12B800
	virtual void GetNeighbours(uint16 cell, int32 *num, tNeighbour *neighbours, bool *stop); // 0x12B8B0
	virtual void GetPositions(uint16 cell1, uint16 cell2, CVector *pos1, CVector *pos2); // 0x12BA28
};
