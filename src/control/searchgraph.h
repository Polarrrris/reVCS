// What the search for the shortest way (pathsearch.h) needs to know; apart from it because ped.h uses it through
// pathgrid.h
#pragma once
#include "vector.h"

struct tNeighbour {
	uint16 id;
	float dist;
}; // size 0x8 ok

class CSearchGraph {
public: // what the search needs to know
	virtual float GetDistance(uint16 node1, uint16 node2) = 0;
	virtual float GetEstimate(uint16 node1, uint16 node2) = 0;
	virtual void GetNeighbours(uint16 node, int32 *num, tNeighbour *neighbours, bool *stop) = 0;
	virtual void GetPositions(uint16 node1, uint16 node2, CVector *pos1, CVector *pos2) = 0;
};
