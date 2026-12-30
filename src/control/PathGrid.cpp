// The grid around an obstacle for the search of the way of a ped, new in VCS; names ours. The functions lie in two places: 0x12B758-0x12BAF0 (next to
// CCollision) and 0x3DA480-0x3DA674
#include "pathgrid.h"

float CPathGridGraph::GetDistance(uint16 cell1, uint16 cell2)
{
	CPathGrid *grid = CPathGridPool::GetInstance()->GetGrid(m_grid);
	int32 row1 = grid->GetRow(cell1);
	int32 column1 = grid->GetColumn(cell1);
	int32 row2 = grid->GetRow(cell2);
	int32 column2 = grid->GetColumn(cell2);
	if(row1 == row2 || column1 == column2)
		return 1.0f;
	return 1.41f;
}

float CPathGridGraph::GetEstimate(uint16 cell1, uint16 cell2)
{
	CPathGrid *grid = CPathGridPool::GetInstance()->GetGrid(m_grid);
	int32 row1 = grid->GetRow(cell1);
	int32 column1 = grid->GetColumn(cell1);
	int32 row2 = grid->GetRow(cell2);
	int32 column2 = grid->GetColumn(cell2);
	return Abs((float)(row1 - row2)) + Abs((float)(column1 - column2));
}

void CPathGridGraph::GetNeighbours(uint16 cell, int32 *num, tNeighbour *neighbours, bool *stop)
{
	CPathGrid *grid = CPathGridPool::GetInstance()->GetGrid(m_grid);
	uint32 links = grid->GetCell(cell);	// not used, as the next two
	bool inside = grid->IsInside(cell);
	*stop = false;
	links = grid->GetCell(cell);
	*num = 0;
	for(int32 i = 0; i < 8; i++){
		uint16 neighbour;
		if(grid->IsOpen(cell, i, &neighbour)){
			switch(i){
			case 0:
			case 2:
			case 4:
			case 6:
				neighbours[*num].dist = 1.0f;
				break;
			default:
				neighbours[*num].dist = 1.41f;
				break;
			}
			neighbours[*num].id = neighbour;
			(*num)++;
		}
	}
}

void CPathGridGraph::GetPositions(uint16 cell1, uint16 cell2, CVector *pos1, CVector *pos2)
{
	CPathGrid *grid = CPathGridPool::GetInstance()->GetGrid(m_grid);
	*pos1 = grid->GetPosition(cell1);
	*pos2 = grid->GetPosition(cell2);
}

static int32 aDirections[] = { 0, -1, -1, -1, -1, 0, -1, 1, 0, 1, 1, 1, 1, 0, 1, -1 };	// row and column of each neighbour

bool CPathGrid::GetNeighbour(int16 cell, int32 dir, uint16 *neighbour)
{
	int32 row = GetRow(cell);
	int32 column = GetColumn(cell);
	row += aDirections[dir*2];
	column += aDirections[dir*2 + 1];
	*neighbour = row * m_size + column;
	if(row >= 0 && row < m_size && column >= 0 && column < m_size)
		return true;
	return false;
}

CVector CPathGrid::GetPosition(int16 cell)
{
	float cellSize = m_cellSize;
	int32 x = GetRow(cell);
	int32 y = GetColumn(cell);
	CVector pos = m_centre;
	pos.x += (x - (m_size - 1) / 2) * cellSize;
	pos.y += (y - (m_size - 1) / 2) * cellSize;
	return pos;
}

bool CPathGrid::IsOpen(int16 cell, int32 dir, uint16 *neighbour)
{
	if(!GetNeighbour(cell, dir, neighbour))
		return false;
	return (uint8)GetCell(cell) >> dir & 1;
}
