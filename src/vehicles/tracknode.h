// What is left of the railways of Liberty City Stories
#pragma once
#include "vector.h"
struct CTrackNode {
	float x, y, z, t;
}; // names ours, was CTrainNode; there are no trains in VCS
CTrackNode *GetNearestTrackNode(CVector pos);
