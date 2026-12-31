// cPathGrid: the cells of the grid. Names ours
#include "pathgrid.h"

// row and column of each neighbour
static const int32 aDirections[] = { 0, -1, -1, -1, -1, 0, -1, 1, 0, 1, 1, 1, 1, 0, 1, -1 };

bool
CPathGrid::GetNeighbour(int16 cell, int32 dir, uint16 *neighbour)
{
	int32 row = GetRow(cell);
	int32 column = GetColumn(cell);
	row += aDirections[dir * 2];
	column += aDirections[dir * 2 + 1];
	*neighbour = row * m_size + column;
	if (row >= 0 && row < m_size && column >= 0 && column < m_size)
		return true;
	return false;
}

CVector
CPathGrid::GetPosition(int16 cell)
{
	float cellSize = m_cellSize;
	int32 x = GetRow(cell);
	int32 y = GetColumn(cell);
	CVector pos = m_centre;
	pos.x += (x - (m_size - 1) / 2) * cellSize;
	pos.y += (y - (m_size - 1) / 2) * cellSize;
	return pos;
}

bool
CPathGrid::IsOpen(int16 cell, int32 dir, uint16 *neighbour)
{
	if (!GetNeighbour(cell, dir, neighbour))
		return false;
	return (uint8)GetCell(cell) >> dir & 1;
}
