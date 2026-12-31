// The search for the shortest way, see PathSearch.cpp
#include "pathsearch.h"

tSearchNodePool::tSearchNodePool(tSearchNode *nodes, uint16 num)
{
	this->nodes = nodes;
	for (int32 i = 0; i < num; i++)
		this->nodes[i].next = (i + 1) % num;
}
