// CSeekTargetPoint: a fixed point as target of a ped's way, new in VCS (0x1E3498 to 0x1E37BC); names ours
#include "seekway.h"

extern const float gSeekReplaceDistance; // 0x4C79E4

CSeekTargetPoint::CSeekTargetPoint() : CSeekTarget(SEEK_TARGET_POINT), m_pos(0.0f, 0.0f, 0.0f) {}

CSeekTargetPoint::CSeekTargetPoint(const CVector &pos) : CSeekTarget(SEEK_TARGET_POINT), m_pos(pos)
{
	int32 unused;
	AdjustHeight(&m_pos, &unused);
}

CVector
CSeekTargetPoint::GetPosition()
{
	return m_pos;
}

CVector
CSeekTargetPoint::GetSpeed()
{
	return CVector(0.0f, 0.0f, 0.0f);
}

float
CSeekTargetPoint::GetRadius()
{
	return 0.0f;
}

int32
CSeekTargetPoint::GetUnk18()
{
	return 0;
}

void
CSeekTargetPoint::SetMoved()
{
}

bool
CSeekTargetPoint::Replace(CSeekTarget *other, int32 *same)
{
	*same = false;
	if (other->GetType() != GetType())
		return false;
	CSeekWay way;
	way.SetEnds(this, other);
	if (way.GetDistance() < gSeekReplaceDistance) {
		int32 unused;
		*same = true;
		GetPrev()->bDone = false;
		m_pos = other->GetPosition();
		AdjustHeight(&m_pos, &unused);
		return true;
	}
	return false;
}

void
CSeekTargetPoint::Process(CSeekWay *way, sSeekState *state)
{
	state->m_result = 2;
}

int32
CSeekTargetPoint::Compare(CSeekTarget *other)
{
	return 2;
}
