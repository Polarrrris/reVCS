// CAnimBlendSequence (0x1455F8-0x145BD8) and the half float helpers. Shape after animation/AnimBlendSequence.cpp of
// reVC, code from LCS
#include "animblend.h"

CAnimBlendSequence::CAnimBlendSequence()
{
	type = 0;
	numFrames = 0;
	keyFrames = nil;
	boneTag = -1;
}

CAnimBlendSequence::~CAnimBlendSequence()
{
	if (keyFrames) {
		CStreaming::UnregisterPointer(&keyFrames, 0);
		cSmallHeap::msInstance.Free(keyFrames);
		keyFrames = nil;
	}
}

void
CAnimBlendSequence::SetName(const char *name)
{
	nameKey = CKeyGen::GetUppercaseKey(name);
}

void
CAnimBlendSequence::SetBoneTag(int32 tag)
{
	if (tag == -1)
		return;
	boneTag = tag;
	type |= KF_BONETAG;
}

void
CAnimBlendSequence::RemoveQuaternionFlips()
{
	int32 i;
	KeyFrame *frame;

	if (GetNumFrames() < 2)
		return;

	frame = GetKeyFrame(0);
	CQuaternion last = frame->rotation;
	for (i = 1; i < numFrames; i++) {
		frame = GetKeyFrame(i);
		CQuaternion rot = frame->rotation;
		if (DotProduct(last, rot) < 0.0f) {
			frame->rotation.x = -frame->rotation.x;
			frame->rotation.y = -frame->rotation.y;
			frame->rotation.z = -frame->rotation.z;
			frame->rotation.w = -frame->rotation.w;
		}
		last = frame->rotation;
	}
}
