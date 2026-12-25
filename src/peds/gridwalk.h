// The way of a ped around something that does not move: it feels its way along the walls on a grid of 19 by 19 squares, new in VCS
// (0x1C8EB8 to 0x1CA07C). All names ours. CPed::Seek calls FindWayOnGrid every fourth frame
#pragma once
#include "seektarget.h"
#include "ped.h"

class CGridWalk { public:	// size 0x3310 ok
	enum { SIZE = 19, NUM_CELLS = SIZE * SIZE, MAX_NODES = 8 };
	enum { TO_TARGET = 0x10000, VISITED = 0x20000, HAS_POSITION = 0x40000 };	// bits 0 to 7: the way in this direction is free, 8 to 15: it was tested
	enum { FLAGS = 0x7FFFF };
	uint32 m_cells[NUM_CELLS + 1];	// 0x000
	uint8 m_size;		// 0x5A8
	float m_cellSize;	// 0x5AC
	CVector m_from;		// 0x5B0, in the middle cell
	CVector m_to;		// 0x5C0
	uint32 m_startDir;	// 0x5D0
	uint16 m_cell;		// 0x5D4
	uint16 m_path[MAX_NODES];	// 0x5D6
	CSeekTargetPoint m_points[NUM_CELLS];	// 0x5F0

	uint16 GetMiddle() { return (m_size * m_size - 1) / 2; }
	uint32 GetFlags(uint16 cell) { return m_cells[cell] & FLAGS; }
	void SetFlags(uint16 cell, uint32 flags) { m_cells[cell] = m_cells[cell] & ~FLAGS | flags; }
	bool GetNeighbour(uint16 cell, int32 dir, uint16 *next);	// 0x1C8EB8
	CVector GetPosition(uint16 cell, float z);	// 0x1C8F40
	uint32 TestWays(uint16 cell, int32 dir, CSeekTarget *target);	// 0x1C9090
	bool CanGo(uint16 cell, int32 dir, uint16 *next, CSeekTarget *target);	// 0x1C93E8
	bool StepTurning(CPed *ped, uint16 cell, uint16 *next, CSeekTarget *target);	// 0x1C94B8
	bool Step(CPed *ped, CSeekTarget *target);	// 0x1C9568
	void RemoveDetours(CPed *ped);	// 0x1C9778
	bool FindWay(CPed *ped, CSeekTarget *target, int32 step);	// 0x1C9A88
};
bool FindWayOnGrid(CSeekWay *way, CPed *ped);	// 0x1C9F50
