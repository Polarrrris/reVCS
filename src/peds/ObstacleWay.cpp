// How a ped walks around another ped, a vehicle or an object, new in VCS (0x17C700 to 0x17DEFC); all names ours
#include "obstacleway.h"
#include "ped.h"
#include "playertargets.h"
#include "seektarget.h"
#include "world.h"
#include "vehicle.h"
#include "pools.h"
#include "timer.h"

float gObstacleGroundOffset = 0.3f;	// 0x4C79F4


CObstacleAvoider::CObstacleAvoider(CPed *ped, const CVector &target) : m_ped(ped), m_target(target)
{
	m_flags = 0;
}

CVector &NormaliseWithLength(CVector *vec, float *length)
{
	float len = vec->Magnitude();
	*length = len;
	if(len != 0.0f)
		*vec *= 1.0f / len;
	return *vec;
}

void CObstacleAvoider::UpdateWay()
{
	if(bWayFound)
		return;
	bWayFound = true;
	m_way.SetToGround(m_target, m_own.m_centre);
}

void sObstacleBody::Set(tPlayerTarget *target)
{
	if(m_bValid)
		return;
	m_bValid = true;
	m_target = target;
	if(target){
		target->GetCentre(m_offset, &m_radius);
		m_pos = m_target->m_pEntity->GetPosition();
		m_centre = Multiply3x3(m_target->m_pEntity->GetMatrix(), m_offset) + m_pos;
		m_pos.z = m_pos.z + m_target->m_groundOffset + gObstacleGroundOffset;
	}
}

void sObstacleWay::SetToGround(const CVector &to, const CVector &from)
{
	if(m_bValid)
		return;
	m_to = to;
	CSeekTarget::AdjustHeight(&m_to, &m_unk48);
	Set(m_to, from);
}

void sObstacleWay::Set(const CVector &to, const CVector &from)
{
	if(m_bValid)
		return;
	m_bValid = true;
	m_to = to;
	m_to.z = Min(from.z, m_to.z);
	m_unk48 = 0;
	m_dir = m_to - from;
	m_vec = m_dir;
	m_length2D = m_dir.Magnitude2D();
	NormaliseWithLength(&m_dir, &m_length);
}

void sObstacleMeeting::Set(float time, const sObstacleBody *obstacle, const sObstacleBody *own, const sObstacleWay *way)
{
	if(m_bValid)
		return;
	m_bValid = true;
	m_time = time;
	CVector speed = obstacle->m_target->m_moveSpeed;
	speed.z = 0.0f;
	m_way.Set(obstacle->m_centre + speed * time, own->m_centre);
	m_cosAngle = DotProduct(m_way.m_dir, way->m_dir);
	m_distance = DotProduct(m_way.m_vec, way->m_dir);
}

void CObstacleAvoider::FindOwn()
{
	if(bOwnFound)
		return;
	bOwnFound = true;
	CPlayerTargets *targets = CWorld::Players[CWorld::PlayerInFocus].m_pPed->GetTargets();
	tPlayerTargetList *list = &targets->m_lists[CPlayerTargets::PEDS];
	targets->Compact(list);
	for(int32 i = 0; i < list->m_count; i++){
		if(list->m_targets[i].m_pEntity == m_ped){
			list->m_targets[i].UpdateSpeed();
			m_own.Set(&list->m_targets[i]);
			return;
		}
	}
	m_own.Set(NULL);
}

// An obstacle that stands and has a box: the way goes past the nearest corner on this side
bool CObstacleAvoider::GoAroundCorner(CVector *point, const CVector &side, float sign, float distance) const
{
	if(m_obstacle.m_target->m_speedSq > 0.001f)
		return true;
	if(m_obstacle.m_target->bUseRadius)
		return true;
	CEntity *entity = m_obstacle.m_target->m_pEntity;
	if(entity->IsVehicle() && ((CVehicle*)entity)->m_vehType == VEHICLE_TYPE_HELI && ((CAutomobile*)entity)->m_aWheelSpeed[1] > 0.0f)	// CHeli: the rotor turns
		return true;
	CVector min, max;
	m_obstacle.m_target->GetBox(min, max);
	CVector corners[4] = {
		CVector(min.x, min.y, 0.0f),
		CVector(max.x, min.y, 0.0f),
		CVector(max.x, max.y, 0.0f),
		CVector(min.x, max.y, 0.0f)
	};
	CVector toCorner, dir;
	float height = m_own.m_centre.z;
	bool found = false;
	float nearest = m_way.m_length;
	float cosine;
	entity = m_obstacle.m_target->m_pEntity;
	for(int32 i = 0; i < 4; i++){
		corners[i] = entity->GetMatrix() * corners[i];
		corners[i].z = height;
		toCorner = corners[i] - m_own.m_centre;
		float dist = DotProduct(toCorner, m_way.m_dir);
		if(dist < nearest){
			dir = toCorner;
			dir.Normalise();
			if(DotProduct(dir, side) * sign >= 0.0f){
				CVector pos = *point;
				pos.z += m_own.m_radius;
				if(!CWorld::TestSphereAgainstWorld(pos, m_own.m_radius, m_obstacle.m_target->m_pEntity, true, true, true, true, false, false)){
					found = true;
					nearest = dist;
					cosine = DotProduct(dir, m_way.m_dir);
				}
			}
		}
	}
	if(found){
		float angle = Acos(cosine);
		float offset = nearest * tanf(angle) + 2.0f * m_own.m_radius;
		*point = m_own.m_centre + m_way.m_dir * nearest + sign * (offset * side);
	}
	return true;
}

// A point beside the obstacle, first on one side, then on the other
bool CObstacleAvoider::FindPoint(CVector *point, bool testWorld, bool testCorners) const
{
	float sum = m_own.m_radius + m_obstacle.m_radius;
	float length = m_meeting.m_way.m_length2D;
	CVector start;
	float ahead, dist;
	if(length < sum){
		float back = sum - m_meeting.m_distance + 0.1f;
		ahead = sum + 0.1f;
		start = m_own.m_centre - m_way.m_dir * back;
		CVector toMeeting = m_meeting.m_way.m_to - start;
		toMeeting.z = 0.0f;
		dist = toMeeting.Magnitude2D();
		length = dist;
	}else{
		start = m_own.m_centre;
		dist = length;
		ahead = m_meeting.m_distance;
	}
	float angle = Asin(sum / length);
	float meetingAngle = Acos(m_meeting.m_cosAngle);
	float sign = -1.0f;
	float sideDist = tanf(angle) * dist;
	CVector meetingSide = CrossProduct(m_meeting.m_way.m_dir, CVector(0.0f, 0.0f, 1.0f));
	CVector sideWay = meetingSide * sideDist;	// not used
	if(DotProduct(meetingSide, m_way.m_dir) < 0.0f)
		sign = 1.0f;
	CVector side = CrossProduct(m_way.m_dir, CVector(0.0f, 0.0f, 1.0f));
	CVector middle = m_way.m_dir * ahead + start;
	float maxAngle = angle - meetingAngle;
	for(int32 i = -1; i < 2; i += 2){
		float sideSign = i * sign;
		float a = maxAngle;
		if(a <= 0.0f)
			a = 0.0f;
		else if(a >= HALFPI - 0.001f)
			a = HALFPI - 0.001f;
		float offset = tanf(a) * ahead;
		*point = middle + side * sideSign * offset;
		if(testWorld){
			CVector pos = *point;
			pos.z += m_own.m_radius;
			if(CWorld::TestSphereAgainstWorld(pos, m_own.m_radius, m_obstacle.m_target->m_pEntity, true, true, true, true, false, false))
				goto next;
		}
		if(testCorners && GoAroundCorner(point, side, sideSign, ahead))
			return true;
next:
		if(a > HALFPI)
			i = 9999;
		if(a < -HALFPI)
			i = 9999;
	}
	return false;
}

bool CObstacleAvoider::Process(bool force)
{
	if(m_ped->InVehicle())
		return false;
	if(!m_ped->IsPedInControl())
		return false;
	FindOwn();
	if(m_own.GetTarget() == NULL)
		return false;
	bool hadObstacle = m_ped->m_obstacle.m_pEntity != NULL;
	bool search = false;
	int32 index = (CPools::GetPedPool()->GetIndex(m_ped) + 1) % 4;
	if(CTimer::GetFrameCounter() % 4 == index || force)
		search = true;
	float time = CSeekTarget::GetMaxHeight();
	bool found = false;
	if(search){
		CPlayerTargets *targets = CWorld::Players[CWorld::PlayerInFocus].m_pPed->GetTargets();
		UpdateWay();
		for(int32 kind = 0; kind < CPlayerTargets::NUM_LISTS; kind++){
			tPlayerTargetList *list = &targets->m_lists[kind];
			targets->Compact(list);
			for(int32 i = 0; i < list->m_count; i++){
				tPlayerTarget *target = &list->m_targets[i];
				if(target->m_pEntity == m_ped)
					continue;
				CVector place;
				sObstacleBody obstacle;
				obstacle.Set(target);
				if(target->IsInVehicle())
					continue;
				sObstacleWay *way = &m_way;
				if(!TestMeetingWithObstacle(m_own.GetTarget(), target, m_way.m_dir, m_own.m_centre, obstacle.m_centre, &time, &place, 0, m_own.GetRadius(), obstacle.m_radius, way->m_length2D))
					continue;
				sObstacleMeeting meeting;
				meeting.Set(time, &obstacle, &m_own, way);
				if(meeting.m_distance < way->m_length && meeting.m_cosAngle >= 0.0f){
					found = true;
					m_ped->SetObstacle(*target);
					m_obstacle = obstacle;
					m_meeting = meeting;
				}
			}
		}
	}else if(hadObstacle){
		UpdateWay();
		sObstacleWay *way = &m_way;
		sObstacleBody obstacle;
		obstacle.Set(&m_ped->m_obstacle);
		CVector place;
		if(TestMeetingWithObstacle(m_own.GetTarget(), &m_ped->m_obstacle, m_way.m_dir, m_own.m_centre, obstacle.m_centre, &time, &place, 1, m_own.GetRadius(), obstacle.m_radius, way->m_length)){
			m_obstacle.Set(&m_ped->m_obstacle);
			sObstacleMeeting *meeting = &m_meeting;
			meeting->Set(time, &m_obstacle, &m_own, way);
			if(meeting->m_distance < way->m_length && meeting->m_cosAngle >= 0.0f)
				found = true;
		}
	}
	if(!found){
		tPlayerTarget none;
		none.m_pEntity = NULL;
		m_ped->SetObstacle(none);
		if(hadObstacle)
			return Process(true);
		return false;
	}
	CVector point;
	bool result = FindPoint(&point, false, true);
	m_target = point;
	m_way.m_bValid = false;
	m_way.SetToGround(m_target, m_own.m_centre);
	return result;
}

CVector CObstacleAvoider::GetPoint(bool search)
{
	if(search && Process(false))
		return m_way.m_to;
	return m_target;
}

sObstacleBody::sObstacleBody() { m_bValid = false; }
sObstacleWay::sObstacleWay() { m_bValid = false; }
sObstacleMeeting::sObstacleMeeting() : m_bValid(false) {}
