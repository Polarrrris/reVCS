// CAnimBlendNode (0x2805D0-0x281350). Shape after animation/AnimBlendNode.cpp of reVC, code from LCS
#include "animblend.h"
void InitSlerp(const CQuaternion &q1, const CQuaternion &q2, float *theta, float *invSin);

void
CAnimBlendNode::Init()
{
	sequence = nil;
	mirroredSequence = nil;
	remainingTime = 0.0f;
	frameB = -1;
	frameA = -1;
	association = nil;
}

bool
CAnimBlendNode::Update(CVector &trans, CQuaternion &rot, float weight)
{
	bool looped = false;
	CAnimBlendSequence *sequence = GetSequence();

	trans.x = 0.0f;
	trans.y = 0.0f;
	trans.z = 0.0f;
	rot.x = 0.0f;
	rot.y = 0.0f;
	rot.z = 0.0f;
	rot.w = 0.0f;

	if (association->flags & ASSOC_RUNNING) {
		remainingTime -= association->timeStep;
		if (remainingTime <= 0.0f)
			looped = NextKeyFrame();
	}

	float blend = association->GetBlendAmount(weight);
	if (blend > 0.0f) {
		KeyFrameTrans *kfB = (KeyFrameTrans *)((uint8 *)sequence->keyFrames + frameB);
		KeyFrameTrans *kfA = (KeyFrameTrans *)((uint8 *)sequence->keyFrames + frameA);
		float dt = kfA->deltaTime;
		float t = dt == 0.0f ? 0.0f : (dt - remainingTime) / dt;
		if (sequence->type & CAnimBlendSequence::KF_TRANS) {
			CVector diff = kfA->translation - kfB->translation;
			trans = kfB->translation + t * diff;
			trans *= blend;
			if (association->IsMirrored())
				trans.x = -trans.x;
		}
		if (sequence->type & CAnimBlendSequence::KF_ROT) {
			CQuaternion rotB, rotA;
			if (association->IsMirrored() && sequence->boneTag != 6) {
				rotB = GetMirroredRotation(sequence, kfB);
				rotA = GetMirroredRotation(sequence, kfA);
			} else {
				rotB = kfB->rotation;
				rotA = kfA->rotation;
			}
			rot.Slerp(rotB, rotA, theta0, theta1, t);
			rot.Scale(blend);
		}
	}
	return looped;
}

bool
CAnimBlendNode::NextKeyFrame()
{
	int32 size;
	KeyFrame *kf, *prev, *end;
	bool looped;
	CAnimBlendSequence *sequence = GetSequence();
	int32 numFrames = sequence->numFrames;

	if (numFrames < 2)
		return false;

	looped = false;
	size = sequence->HasFlag(CAnimBlendSequence::KF_TRANS) ? sizeof(KeyFrameTrans) : sizeof(KeyFrame);
	end = (KeyFrame *)((uint8 *)sequence->GetKeyFrame(0) + size * numFrames);
	kf = (KeyFrame *)((uint8 *)sequence->keyFrames + frameA);
	while (remainingTime <= 0.0f) {
		kf = (KeyFrame *)((uint8 *)kf + size);
		if (kf >= end) {
			looped = true;
			if ((association->flags & ASSOC_REPEAT) == 0) {
				remainingTime = 0.0f;
				return false;
			}
			kf = sequence->GetKeyFrame(0);
		}
		remainingTime += kf->deltaTime;
	}
	if (kf == sequence->GetKeyFrame(0))
		prev = (KeyFrame *)((uint8 *)kf + size * (numFrames - 1));
	else
		prev = (KeyFrame *)((uint8 *)kf - size);
	frameA = (uint8 *)kf - (uint8 *)sequence->keyFrames;
	frameB = (uint8 *)prev - (uint8 *)sequence->keyFrames;
	CalcDeltas();
	return looped;
}

void
CAnimBlendNode::CalcDeltas()
{
	if (association->IsMirrored()) {
		if ((mirroredSequence->type & CAnimBlendSequence::KF_ROT) == 0)
			return;
		KeyFrame *kfB = (KeyFrame *)((uint8 *)mirroredSequence->keyFrames + frameB);
		KeyFrame *kfA = (KeyFrame *)((uint8 *)mirroredSequence->keyFrames + frameA);
		CQuaternion rotB = GetMirroredRotation(mirroredSequence, kfB);
		CQuaternion rotA = GetMirroredRotation(mirroredSequence, kfA);
		InitSlerp(rotB, rotA, &theta0, &theta1);
	} else {
		if ((sequence->type & CAnimBlendSequence::KF_ROT) == 0)
			return;
		KeyFrame *kfB = (KeyFrame *)((uint8 *)sequence->keyFrames + frameB);
		KeyFrame *kfA = (KeyFrame *)((uint8 *)sequence->keyFrames + frameA);
		InitSlerp(kfB->rotation, kfA->rotation, &theta0, &theta1);
	}
}

void
CAnimBlendNode::GetCurrentTranslation(CVector &trans, float weight)
{
	CAnimBlendSequence *sequence = GetSequence();

	trans.x = 0.0f;
	trans.y = 0.0f;
	trans.z = 0.0f;

	float blend = association->GetBlendAmount(weight);
	if (blend > 0.0f) {
		KeyFrameTrans *kfB = (KeyFrameTrans *)((uint8 *)sequence->keyFrames + frameB);
		KeyFrameTrans *kfA = (KeyFrameTrans *)((uint8 *)sequence->keyFrames + frameA);
		float dt = kfA->deltaTime;
		float t = dt == 0.0f ? 0.0f : (dt - remainingTime) / dt;
		if (sequence->type & CAnimBlendSequence::KF_TRANS) {
			CVector diff = kfA->translation - kfB->translation;
			trans = kfB->translation + t * diff;
			trans *= blend;
			if (association->IsMirrored())
				trans.x = -trans.x;
		}
	}
}

void
CAnimBlendNode::GetEndTranslation(CVector &trans, float weight)
{
	CAnimBlendSequence *sequence = GetSequence();

	trans = CVector(0.0f, 0.0f, 0.0f);

	float blend = association->GetBlendAmount(weight);
	if (blend > 0.0f) {
		KeyFrameTrans *kf = (KeyFrameTrans *)sequence->GetKeyFrame(sequence->numFrames - 1);
		if (sequence->type & CAnimBlendSequence::KF_TRANS) {
			trans = CVector(kf->translation) * blend;
			if (association->IsMirrored())
				trans.x = -trans.x;
		}
	}
}

bool
CAnimBlendNode::FindKeyFrame(float t)
{
	int32 size;
	uint8 *kf, *prev, *end;
	CAnimBlendSequence *sequence = GetSequence();

	if (sequence->numFrames < 1)
		return false;

	kf = (uint8 *)sequence->GetKeyFrame(0);
	prev = kf;
	if (sequence->numFrames == 1) {
		frameA = 0;
		frameB = 0;
		remainingTime = 0.0f;
		CalcDeltas();
		return true;
	} else {
		size = sequence->type & CAnimBlendSequence::KF_TRANS ? sizeof(KeyFrameTrans) : sizeof(KeyFrame);
		end = kf + size * sequence->numFrames;
		for (kf += size; t > ((KeyFrame *)kf)->deltaTime; kf += size) {
			t -= ((KeyFrame *)kf)->deltaTime;
			if (kf + size >= end) {
				if ((association->flags & ASSOC_REPEAT) == 0) {
					CalcDeltas();
					remainingTime = 0.0f;
					return false;
				}
				kf = (uint8 *)sequence->GetKeyFrame(0) - size;
			}
			prev = kf;
		}
		frameA = kf - (uint8 *)sequence->keyFrames;
		frameB = prev - (uint8 *)sequence->keyFrames;
		remainingTime = (float)((KeyFrame *)kf)->deltaTime - t;
		CalcDeltas();
		return true;
	}
}

void
CAnimBlendNode::SetSequence(CAnimBlendSequence *seq)
{
	if (cSmallHeap::msInstance.IsInside(sequence))
		CStreaming::UnregisterPointer(&sequence, 0);
	sequence = seq;
	CStreaming::RegisterPointer(&sequence, 0, true);
	CStreaming::CheckPointer(&sequence);
}

void
CAnimBlendNode::SetMirroredSequence(CAnimBlendSequence *seq)
{
	if (cSmallHeap::msInstance.IsInside(mirroredSequence))
		CStreaming::UnregisterPointer(&mirroredSequence, 0);
	mirroredSequence = seq;
	CStreaming::RegisterPointer(&mirroredSequence, 0, true);
	CStreaming::CheckPointer(&mirroredSequence);
}

void
CAnimBlendNode::Shutdown()
{
	if (cSmallHeap::msInstance.IsInside(sequence))
		CStreaming::UnregisterPointer(&sequence, 0);
	if (cSmallHeap::msInstance.IsInside(mirroredSequence))
		CStreaming::UnregisterPointer(&mirroredSequence, 0);
}

CAnimBlendNode &
CAnimBlendNode::operator=(const CAnimBlendNode &other)
{
	theta0 = other.theta0;
	theta1 = other.theta1;
	frameA = other.frameA;
	frameB = other.frameB;
	remainingTime = other.remainingTime;
	association = other.association;
	SetSequence(other.sequence);
	SetMirroredSequence(other.mirroredSequence);
	return *this;
}

CAnimBlendSequence *
CAnimBlendNode::GetSequence()
{
	if (association->IsMirrored()) {
		CStreaming::CheckPointer(&mirroredSequence);
		return mirroredSequence;
	} else {
		CStreaming::CheckPointer(&sequence);
		return sequence;
	}
}

// the rotation turned over to the other side of the body; the root and the pelvis have other axes than the rest.
// 0x2F1D38, far behind this file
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

// returns nothing in the original ($2 is not set) and stores each part before the next call
void
UncompressVector(CVector &v, const CompressedAnimVector &c)
{
	v.x = CompressedFloatToFloat(c.x);
	v.y = CompressedFloatToFloat(c.y);
	v.z = CompressedFloatToFloat(c.z);
}

float
CompressedFloatToFloat(CompressedFloat f)
{
	return HalfToFloat(f.v);
}
