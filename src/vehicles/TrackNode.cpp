// The node of a railway that is nearest to a point; the two empty functions stand before it
#include "vector.h"

struct CTrackNode {
	float x, y, z, t;
}; // names ours, was CTrainNode; there are no trains in VCS
CTrackNode *GetNearestTrackNode(CVector pos);

void
unk_3A6858()
{
} // 0x3A6858
void
unk_3A6860()
{
} // 0x3A6860

// 0x3A6868: what is left of CTrain::GetNearestTrainNode, always without a result
CTrackNode *
GetNearestTrackNode(CVector pos)
{
	return NULL;
}
