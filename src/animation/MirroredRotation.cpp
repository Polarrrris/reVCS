#include "animblend.h"

// the rotation turned over to the other side of the body; the root and the pelvis have other axes than the rest.
CQuaternion
GetMirroredRotation(CAnimBlendSequence *sequence, KeyFrame *frame)
{
	CQuaternion q = frame->rotation;
	if (sequence->boneTag == 0) {
		CQuaternion r;
		q.y = -q.y;
		q.w = -q.w;
		r.x = -q.y;
		r.y = q.x;
		r.z = q.w;
		r.w = -q.z;
		return r;
	}
	if (sequence->boneTag == 1) {
		CQuaternion r;
		q.w = -q.w;
		q.z = -q.z;
		r.x = -q.w;
		r.y = q.z;
		r.z = -q.y;
		r.w = q.x;
		return r;
	}
	q.z = -q.z;
	q.w = -q.w;
	return q;
}
