// CSeekWay: is the straight way between two targets of a ped free, new in VCS (0x396BC0 to 0x399264); names ours
#include "seektarget.h"
#include "playertargets.h"
#include "world.h"
#include "waterlevel.h"

static const float gMaxDrop = CSeekTarget::GetStepHeight() + 1.5f; // 0x7094E0

sSeekWayHit *
CSeekWay::GetHit(float width)
{
	if (bUpdateHit) {
		CVector from = m_from->GetPosition();
		CVector to = m_to->GetPosition();
		CVector side = GetSide();
		from -= GetDir() * m_radius;
		to += GetDir() * m_radius;
		if (width > 0.299f) {
			side *= width;
			TestWay(from, to, m_dir, side, this, m_distance, true, true, false);
		} else
			TestWay(from, to, m_dir, side, this, m_distance, false, true, false);
		bUpdateHit = false;
	}
	return this;
}

float
CSeekWay::GetDistance()
{
	if (bUpdateDir) {
		UpdateDir();
		bUpdateDir = false;
	}
	return m_distance;
}

const CVector &
CSeekWay::GetDir()
{
	if (bUpdateDir) {
		UpdateDir();
		bUpdateDir = false;
	}
	return m_dir;
}

// Goes along the way in steps: a wall, water or a drop?
void
TestGroundOfWay(const CVector &from, const CVector &to, sSeekWayHit *hit, bool withStep, int32 numSteps)
{
	hit->bFree = true;
	float length = (from - to).Magnitude();
	CVector pos = from;
	float stepLength = length / numSteps;
	if (stepLength > 1.0f)
		stepLength = 1.0f;
	CVector step = (to - from) * stepLength * (1.0f / length);
	for (; numSteps > 0; numSteps--) {
		if (numSteps == 1)
			pos = to;
		else
			pos += step;
		if (withStep) {
			CSeekTarget::GetStepHeight();
			CSeekTarget::GetStepHeight();
		}
		float water;
		if (CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &water, false)) {
			CVector start(pos.x, pos.y, water);
			CColPoint point;
			CEntity *entity = NULL;
			if (!CWorld::ProcessVerticalLine(
					start, pos.z, point, entity, true, false, false, false, false, false, NULL)) {
				hit->bFree = false;
				hit->m_point.SetPoint(start);
				hit->m_entity = NULL;
				hit->m_point.SetNormal(-step);
				if (withStep) {
					CSeekTarget::GetStepHeight();
					CSeekTarget::GetStepHeight();
				}
				return;
			}
		} else {
			CColPoint point;
			CEntity *entity;
			if (!CWorld::ProcessVerticalLine(CVector(pos.x, pos.y, pos.z + CSeekTarget::GetStepHeight()),
					pos.z - gMaxDrop + CSeekTarget::GetStepHeight(), point, entity, true, false, false, false, false,
					false, NULL)) {
				hit->bFree = false;
				hit->m_entity = entity;
				hit->m_point.SetPoint(pos - numSteps * step);
				hit->m_point.SetNormal(-step);
				if (withStep) {
					CSeekTarget::GetStepHeight();
					CSeekTarget::GetStepHeight();
				}
				return;
			}
		}
	}
}

void
TestWay(CVector from, CVector to, const CVector &dir, const CVector &side, sSeekWayHit *hit, float distance, bool wide,
	bool level, bool unk)
{
	float distSqr = (from - to).MagnitudeSqr();
	if (distSqr == 0.0f) {
		hit->bFree = true;
		return;
	}
	bool isNear = distSqr < 25.0f;
	if (__builtin_fabsf(from.z - to.z) > distance) { // steeper than 45 degrees
		hit->m_entity = NULL;
		hit->m_point.SetPoint(from);
		hit->m_point.SetNormal(-dir);
		hit->bFree = false;
		return;
	}
	CVector offsets[6] = { CVector(0.0f, 0.0f, 0.15f), CVector(0.0f, 0.0f, 0.25f), CVector(side.x, side.y, 0.15f),
		CVector(side.x, side.y, 0.25f), CVector(-side.x, -side.y, 0.15f), CVector(-side.x, -side.y, 0.25f) };
	uint8 numLines = 2;
	if (wide)
		numLines = 6;
	hit->bFree = false;
	float lowDistSqr;
	for (int32 i = 0; i < numLines; i++) {
		if ((i & 1) == 0)
			lowDistSqr = -1.0f;
		CVector start, end;
		start = from + offsets[i];
		end = to + offsets[i];
		if (level)
			end.z = start.z;
		hit->bFree = !CWorld::ProcessLineOfSight(
			start, end, hit->m_point, hit->m_entity, true, false, false, false, false, false);
		if (!hit->bFree) {
			if (!isNear)
				return;
			if (__builtin_fabsf(hit->m_point.GetNormal().z) > 0.94f)
				hit->bFree = true;
			else {
				CVector toHit = hit->m_point.GetPoint() - start;
				if (lowDistSqr == -1.0f)
					lowDistSqr = toHit.MagnitudeSqr();
				else {
					float lowDist = sqrtf(lowDistSqr);
					float dist = toHit.Magnitude();
					if (dist < lowDist)
						return;
					if ((dist - lowDist) * 10.0f < 0.839f) // a wall and no slope
						return;
					hit->bFree = true;
				}
			}
		}
	}
	if (hit->bFree)
		TestGroundOfWay(from, to, hit, unk, 3);
}

void
CSeekWay::UpdateDir()
{
	m_dir = m_to->GetPosition() - m_from->GetPosition();
	m_dir.z = 0.0f;
	m_distance = m_dir.Magnitude();
	if (m_distance == 0.0f) {
		m_dir.x = 1.0f;
		m_dir.y = 0.0f;
		m_dir.z = 0.0f;
	} else
		m_dir *= 1.0f / m_distance;
}

void
CSeekWay::SetFromAndNext(CSeekTarget *from)
{
	SetFrom(from);
	SetTo(m_from->GetNext());
}

float gMeetingRadiusFactors[2] = { 1.2f, 1.3f }; // 0x4BB118, name ours

// Does a ped that goes on in the direction dir run into the obstacle? The smaller radius is enlarged
bool
TestMeetingWithObstacle(tPlayerTarget *own, tPlayerTarget *obstacle, const CVector &dir, const CVector &pos,
	const CVector &obstaclePos, float *time, CVector *point, int32 kind, float radius, float obstacleRadius,
	float distance)
{
	if (obstacle->m_pEntity == NULL || own->m_speedSq == 0.0f)
		return false;
	CVector speedVec;
	float speed = sqrtf(own->m_speedSq);
	float newSpeed;
	if (speed < 4.0f) {
		newSpeed = 4.0f;
		speedVec = own->m_moveSpeed * newSpeed * (1.0f / speed);
	} else {
		speedVec = own->m_moveSpeed * 1.25f;
		newSpeed = speed * 1.25f;
	}
	speedVec = dir; // so the vector above is not used
	speedVec *= newSpeed;
	float factor = gMeetingRadiusFactors[kind];
	float sum = radius < obstacleRadius ? radius * factor + obstacleRadius : radius + obstacleRadius * factor;
	return WillPointsMeet(pos, speedVec, obstaclePos, obstacle->m_moveSpeed, true, time, point, sum, *time);
}

CVector
CSeekWay::GetSide()
{
	return CrossProduct(GetDir(), CVector(0.0f, 0.0f, 1.0f));
}

float
CSeekTarget::GetMaxHeight()
{
	return 5.0f;
}
