// The search for the shortest way, see PathSearch.cpp
#include "pathsearch.h"

tSearchNode *
tSearchNode::GetLast(tSearchNode *pool)
{
	tSearchNode *last;
	if (next != 0)
		last = pool[next].GetLast(pool);
	else
		last = this;
	return last;
}
