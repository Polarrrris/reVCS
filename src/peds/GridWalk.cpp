// The way of a ped around something that does not move, new in VCS (0x1C8EB8 to 0x1CA07C); all names ours
#include "tostring.h"
#include "gridwalk.h"

// 0x4A9628, row and column
extern const int32 aGridDirs[8 * 2] = { 0, 1, -1, 1, -1, 0, -1, -1, 0, -1, 1, -1, 1, 0, 1, 1 };

bool
CGridWalk::GetNeighbour(uint16 cell, int32 dir, uint16 *next)
{
	int32 row = cell / m_size;
	int32 column = cell % m_size;
	row += aGridDirs[dir * 2];
	column += aGridDirs[dir * 2 + 1];
	*next = row * m_size + column;
	if (row >= 0 && row < m_size && column >= 0 && column < m_size)
		return true;
	return false;
}

CVector
CGridWalk::GetPosition(uint16 cell, float z)
{
	if (!(GetFlags(cell) & HAS_POSITION)) {
		SetFlags(cell, GetFlags(cell) | HAS_POSITION);
		float cellSize = m_cellSize;
		int32 row = cell / m_size;
		int32 column = cell % m_size;
		CVector pos;
		pos.x = m_from.x + (row - (m_size - 1) / 2) * cellSize;
		pos.y = m_from.y + (column - (m_size - 1) / 2) * cellSize;
		pos.z = z;
		m_points[cell].SetPosition(pos);
	}
	return m_points[cell].GetPosition();
}

uint32
CGridWalk::TestWays(uint16 cell, int32 dir, CSeekTarget *target)
{
	uint32 flags = GetFlags(cell);
	if (!(flags & 1 << dir + 8)) {
		CSeekWay way(0.3f);
		sSeekWayHit hit; // not used
		CSeekTargetPoint from, to;
		const CVector &pos = GetPosition(cell, m_from.z);
		int32 opposite = (dir + 4) % 8;
		uint16 next;
		if (GetNeighbour(cell, dir, &next)) {
			from.SetPosition(pos);
			to.SetPosition(GetPosition(next, from.GetPosition().z));
			way.SetEnds(&from, &to);
			way.SetMoved();
			if (way.GetHit(way.m_radius)->bFree)
				flags |= 1 << dir;
			SetFlags(next, GetFlags(next) | 1 << opposite);
		}
		if (target && !(flags & 0xFF00)) {
			way.SetEnds(&from, target);
			if (way.GetHit(way.m_radius)->bFree)
				flags |= TO_TARGET;
		}
		flags |= 1 << dir + 8;
		SetFlags(cell, flags);
	}
	return flags;
}

bool
CGridWalk::CanGo(uint16 cell, int32 dir, uint16 *next, CSeekTarget *target)
{
	if (!GetNeighbour(cell, dir, next))
		return false;
	uint32 flags = TestWays(cell, dir, target);
	if (flags & TO_TARGET) {
		*next = cell;
		return true;
	}
	if (flags & 1 << dir) {
		if (GetFlags(*next) & VISITED)
			return false;
		else
			return true;
	}
	return false;
}

bool
CGridWalk::StepTurning(CPed *ped, uint16 cell, uint16 *next, CSeekTarget *target)
{
	ped->TurnPathDirBack();
	if (GetNeighbour(cell, ped->m_nWalkAroundDir, next) && CanGo(cell, ped->m_nWalkAroundDir, next, target))
		return true;
	*next = cell;
	ped->TurnPathDir();
	return false;
}

bool
CGridWalk::Step(CPed *ped, CSeekTarget *target)
{
	CVector pos = GetPosition(m_cell, m_from.z);
	int32 dir = ped->FindPathDir(pos, m_to);
	uint16 next;
	if (ped->m_nWalkAroundDir != dir && GetNeighbour(m_cell, dir, &next) && CanGo(m_cell, dir, &next, target)) {
		m_cell = next;
		ped->m_nWalkAroundDir = dir;
		return true;
	}
	bool stop = false;
	int32 numTurns = 0;
	while (!stop && ped->m_nWalkAroundDir != dir && numTurns < 4) {
		if (!StepTurning(ped, m_cell, &next, target))
			stop = true;
		else
			numTurns++;
	}
	if (numTurns != 0) {
		m_cell = next;
		return true;
	}
	if (GetNeighbour(m_cell, ped->m_nWalkAroundDir, &next) && CanGo(m_cell, ped->m_nWalkAroundDir, &next, target)) {
		m_cell = next;
		return true;
	}
	ped->TurnPathDir();
	if (!GetNeighbour(m_cell, ped->m_nWalkAroundDir, &next) && CanGo(m_cell, ped->m_nWalkAroundDir, &next, target)) {
		m_cell = next;
		return true;
	}
	return true;
}

// Leaves out the nodes of the way between two that see each other
void
CGridWalk::RemoveDetours(CPed *ped)
{
	CSeekTargetPoint from, to;
	CSeekWay way(0.3f);
	from.SetPosition(ped->GetPosition());
	for (int32 i = -1; i < ped->m_nNumPathNodes - 1; i++) {
		if (i != -1)
			from.SetPosition(GetPosition(m_path[i], m_from.z));
		for (int32 j = ped->m_nNumPathNodes - 1; j > i; j--) {
			to.SetPosition(GetPosition(m_path[j], m_from.z));
			way.SetEnds(&from, &to);
			way.SetMoved();
			if (way.GetHit(way.m_radius)->bFree) {
				int32 n = i + 1;
				if (j != n) {
					for (; j < ped->m_nNumPathNodes; j++, n++) {
						ped->m_pathNodeObjPool[n] = ped->m_pathNodeObjPool[j];
						m_path[n] = m_path[j];
					}
					ped->m_nNumPathNodes = n;
					j = -1;
				}
			}
		}
	}
}

bool
CGridWalk::FindWay(CPed *ped, CSeekTarget *target, int32 step)
{
	float cellSizes[4] = { 2.5f, 1.25f, 0.625f, 0.3125f };
	uint16 last = NUM_CELLS / 2;
	m_size = SIZE;
	m_cellSize = cellSizes[step];
	CSeekTargetPoint start(ped->GetPosition());
	CVector pos = start.GetPosition();
	m_from = pos;
	pos = m_from;
	m_cell = last;
	m_to = target->GetPosition();
	if (ped->IsPlayer())
		ped->m_nNumPathNodes = 0;
	memset(m_cells, 0, sizeof(m_cells));
	memset(m_path, 0, sizeof(m_path));
	ped->m_nNumPathNodes = 0;
	ped->m_nCurPathNodeId = 0;
	uint16 next;
	if (GetNeighbour(m_cell, (ped->m_nWalkAroundDir + 4) % 8, &next))
		SetFlags(next, VISITED);
	m_startDir = ped->m_nWalkAroundDir;
	for (int32 i = 0; i < 64 && ped->m_nNumPathNodes < MAX_NODES; i++) {
		if (!Step(ped, target)) {
			for (i = ped->m_nNumPathNodes; i < MAX_NODES; i++)
				ped->m_pathNodesToGo[i] = NULL;
			RemoveDetours(ped);
			return true;
		}
		if (m_cell != last) {
			SetFlags(m_cell, GetFlags(m_cell) | VISITED);
			bool found = false;
			int32 j;
			for (j = 0; j < ped->m_nNumPathNodes; j++) {
				if (m_cell == m_path[j]) {
					found = true;
					break;
				}
			}
			if (!found && m_cell == GetMiddle()) {
				found = true;
				j = -1;
			}
			if (found)
				ped->m_nNumPathNodes = j + 1;
			else {
				CVector nodePos = GetPosition(m_cell, m_from.z);
				m_path[ped->m_nNumPathNodes] = m_cell;
				memset(&ped->m_pathNodeObjPool[ped->m_nNumPathNodes], 0, sizeof(CPathNode));
				ped->m_pathNodeObjPool[ped->m_nNumPathNodes].SetPosition(nodePos);
				ped->m_pathNodesToGo[ped->m_nNumPathNodes] = &ped->m_pathNodeObjPool[ped->m_nNumPathNodes];
				ped->m_nNumPathNodes++;
				if (GetFlags(m_cell) & TO_TARGET) {
					RemoveDetours(ped);
					return true;
				}
			}
		}
		last = m_cell;
	}
	if (ped->m_nNumPathNodes != MAX_NODES) {
		ped->m_nWalkAroundDir = m_startDir;
		return false;
	}
	RemoveDetours(ped);
	return true;
}

// Tries four grids, each with half the width of the one before
bool
FindWayOnGrid(CSeekWay *way, CPed *ped)
{
	int32 step = 0;
	if (way->GetHit(way->m_radius)->bFree)
		return false;
	CGridWalk walk;
	bool found = false;
	while (step < 4 && !found) {
		ped->m_nNumPathNodes = 0;
		if (!walk.FindWay(ped, way->m_to, step))
			step++;
		else
			found = true;
	}
	return true;
}
