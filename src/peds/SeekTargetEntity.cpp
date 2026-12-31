// CSeekTargetEntity: the way of a ped to an entity, new in VCS (0x3CF618 to 0x3D036F); names ours
#include "seekway.h"
#include "ped.h"
#include "vehicle.h"
#include "modelinfo.h"

// methods of CPedSeek (peds) that are not in ped.h yet
#define SEEK(state) ((state)->m_seek)

extern const float gSeekReplaceDistance; // 0x4C79E4, name ours

CSeekTargetEntity::CSeekTargetEntity() : CSeekTarget(SEEK_TARGET_ENTITY)
{
	m_offset.x = 0.0f;
	m_offset.y = 0.0f;
	m_entity = NULL;
	m_secondEntity = NULL;
	bReadPos = true;
	bMoved = true;
	bHasOffset = false;
	bCanMove = false;
	bAhead = false;
	bLocalPos = false;
}

CSeekTargetEntity::CSeekTargetEntity(CEntity *entity) : CSeekTarget(SEEK_TARGET_ENTITY), m_offset(0.0f, 0.0f)
{
	m_entity = NULL;
	m_secondEntity = NULL;
	bReadPos = true;
	bMoved = true;
	bHasOffset = false;
	bAhead = false;
	bLocalPos = false;
	SetEntity(entity);
	UpdateEntity();
}

void
CSeekTargetEntity::Clear()
{
	if (m_entity)
		m_entity->CleanUpOldReference(&m_entity);
	if (m_secondEntity)
		m_secondEntity->CleanUpOldReference(&m_secondEntity);
	m_entity = NULL;
	m_secondEntity = NULL;
	CSeekTarget::Clear();
}

void
CSeekTargetEntity::UpdateEntity()
{
	m_radius = m_entity->GetBoundRadius();
	if (m_entity->IsPed()) {
		bCanMove = true;
		m_radius = m_entity->GetBoundRadius() * 0.3f;
	} else if (m_entity->IsVehicle()) {
		bCanMove = true;
		m_radius = m_entity->GetBoundRadius() * 0.8f;
	} else {
		m_radius = m_entity->GetBoundRadius();
		bCanMove = false;
	}
	m_entityPos = m_entity->GetPosition();
}

CSeekTargetEntity::~CSeekTargetEntity()
{
	if (m_entity)
		m_entity->CleanUpOldReference(&m_entity);
	ClearSecondEntity();
}

CVector
CSeekTargetEntity::GetPosition()
{
	UpdatePosition();
	return m_pos;
}

void
CSeekTargetEntity::UpdatePosition()
{
	if (!bMoved)
		return;
	if (bReadPos) {
		if (m_entity) {
			m_pos = m_entity->GetPosition();
			if (bHasOffset) {
				CVector offset(m_offset.x, m_offset.y, 0.0f);
				m_pos += Multiply3x3(m_entity->GetMatrix(), offset);
			}
		}
		bReadPos = false;
	}
	if (bAhead)
		m_pos += GetSpeed() * 2.0f;
	AdjustHeight(&m_pos, &unk_18);
	bMoved = false;
}

CVector2D
CSeekTargetEntity::GetOffset()
{
	return m_offset;
}

CVector
CSeekTargetEntity::GetSpeed()
{
	if (m_entity && bCanMove)
		return ((CPhysical *)m_entity)->GetMoveSpeed();
	return CVector(0.0f, 0.0f, 0.0f);
}

float
CSeekTargetEntity::GetRadius()
{
	return m_radius;
}

int32
CSeekTargetEntity::GetUnk18()
{
	UpdatePosition();
	return unk_18;
}

void
CSeekTargetEntity::SetMoved()
{
	bReadPos = true;
	bMoved = true;
}

inline bool
operator==(const CVector2D &a, const CVector2D &b)
{
	return a.x == b.x && a.y == b.y;
}

bool
CSeekTargetEntity::Replace(CSeekTarget *other, int32 *same)
{
	*same = false;
	if (other->GetType() != GetType())
		return false;
	CSeekTargetEntity *target = (CSeekTargetEntity *)other;
	if (target->m_entity == m_entity && target->GetOffset() == GetOffset()) {
		*same = true;
		return true;
	}
	CSeekWay way(GetRadius());
	way.SetEnds(this, target);
	if (way.GetDistance() < gSeekReplaceDistance) {
		GetPrev()->bDone = false;
		SetEntity(target->m_entity);
		target->GetOffset(); // not used: m_offset stays as it is
		SetMoved();
		bHasOffset = true;
		return true;
	}
	return false;
}

void
CSeekTargetEntity::Leave()
{
	if (!IsUnk4_0Off()) {
		CSeekTarget::Leave();
		if (IsMoving()) {
			CSeekTarget *prev = GetPrev();
			if (prev)
				prev->SetChanged();
			SetChanged();
		}
	}
	ClearSecondEntity();
}

void
CSeekTargetEntity::Process(CSeekWay *way, sSeekState *state)
{
	state->m_result = 0;
}

void
CSeekTargetEntity::ProcessEnd(CSeekWay *way, sSeekState *state)
{
	GetRadius();
	if (way->m_to->GetType() == SEEK_TARGET_POINT && !way->GetHit(way->m_radius)->bFree) {
		state->m_result = 1;
		way->m_from->bDone = false;
		return;
	}
	if (state->m_result < 2)
		return;
	if (way->GetDistance() < SEEK(state)->GetDoneDistance(this)) {
		if (SEEK(state)->IsLast(way->m_to) && SEEK(state)->IsFirst(way->m_from)) {
			state->m_result = 4;
			return;
		}
		if (SEEK(state)->IsAtEnd()) {
			if (SEEK(state)->IsFirst(this))
				state->m_result = 1;
			return;
		}
	}
	if (SEEK(state)->IsLast(way->m_to)) {
		state->m_result = 0;
		return;
	}
	if (SEEK(state)->GetObstaclePhase() != SEEKPHASE_NONE && SEEK(state)->IsNext(this))
		state->m_result = 0;
	CSeekTarget::ProcessEnd(way, state);
}

int32
CSeekTargetEntity::Compare(CSeekTarget *other)
{
	return 0;
}

CVector
CSeekTargetEntity::GetSeekPosition()
{
	if (bLocalPos)
		return m_entity->GetMatrix() * m_entityPos;
	return GetPosition();
}
