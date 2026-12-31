// The search for the shortest way, see PathSearch.cpp
#include "pathsearch.h"

tPathRequest::tPathRequest(uint16 start, uint16 end, uint16 *path, int16 maxNodes)
{
	this->start = start;
	this->end = end;
	this->path = path;
	this->maxNodes = maxNodes;
	status = SEARCHING;
	numNodes = 0;
}
