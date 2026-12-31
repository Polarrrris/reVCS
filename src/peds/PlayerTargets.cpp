// PlayerTargets.cpp (name ours, new in VCS): what stands around the player, see playertargets.h
#include "tostring.h"
#include "ped.h"
#include "playertargets.h"
#include "world.h"
#include "timer.h"
#include "modelinfo.h"
#include "collision.h"

CPlayerTargets::CPlayerTargets()
{
	m_pOwner = nil;
	memset(this, 0, sizeof(m_lists));
}

void
CPlayerTargets::SetOwner(CPed *owner)
{
	m_pOwner = owner;
}

void
CPlayerTargets::Compact(tPlayerTargetList *list)
{
	list->m_count = 0;
	for (int32 i = 0; i < tPlayerTargetList::NUM_TARGETS; i++) {
		tPlayerTarget *target = &list->m_targets[i];
		if (target->m_pEntity) {
			if (i == list->m_count)
				list->m_count = i + 1;
			else {
				target->m_pEntity->CleanUpOldReference(&target->m_pEntity);
				list->m_targets[list->m_count] = *target;
				if (list->m_targets[list->m_count].m_pEntity)
					list->m_targets[list->m_count].m_pEntity->RegisterReference(
						&list->m_targets[list->m_count].m_pEntity);
				target->m_pEntity = nil;
				list->m_count++;
			}
		}
	}
}

void
tPlayerTarget::GetBox(CVector &min, CVector &max)
{
	CColModel *colModel = CModelInfo::GetColModel(m_pEntity->GetModelIndex());
	min.x = m_minX;
	min.y = m_minY;
	max.x = m_maxX;
	max.y = m_maxY;
	min.z = colModel->boundingBox.min.z;
	max.z = Min(min.z + 2.08f, colModel->boundingBox.max.z);
}

void
tPlayerTarget::SetBox(float minX, float minY, float maxX, float maxY)
{
	m_minX = minX;
	m_minY = minY;
	m_maxX = maxX;
	m_maxY = maxY;
	float half = Max(maxX - minX, maxY - minY) * 0.5f;
	m_radius = Sqrt((half + half) * half);
}

void
CPlayerTargets::Update(int32 kind)
{
	int32 i;
	float range;
	switch (kind) {
	case PEDS: range = 40.0f; break;
	case VEHICLES: range = 80.0f; break;
	case OBJECTS: range = 20.0f; break;
	}
	CPed *owner = m_pOwner;
	CRect rect;
	const CVector &pos = owner->GetPosition();
	float rangeSq = range * range;
	rect.left = pos.x - range;
	rect.top = pos.y - range;
	rect.right = pos.x + range;
	rect.bottom = pos.y + range;
	int32 minX = Max(GetSectorIndexX(rect.left), 0);
	int32 minY = Max(GetSectorIndexY(rect.top), 0);
	int32 maxX = Min(GetSectorIndexX(rect.right), NUMSECTORS_X - 1);
	int32 maxY = Min(GetSectorIndexY(rect.bottom), NUMSECTORS_Y - 1);
	m_lists[kind].m_count = 0;

	for (int32 y = minY; y <= maxY; y++)
		for (int32 x = minX; x <= maxX; x++) {
			CPtrList *list;
			switch (kind) {
			case PEDS: list = &CWorld::GetSector(x, y)->m_lists[ENTITYLIST_PEDS]; break;
			case OBJECTS: list = &CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS]; break;
			case VEHICLES: list = &CWorld::GetSector(x, y)->m_lists[ENTITYLIST_VEHICLES]; break;
			default: list = nil; break;
			}
			for (CPtrNode *node = list->first; node; node = node->next) {
				CEntity *entity = (CEntity *)node->item;
				CVector2D dist(entity->GetPosition().x - pos.x, entity->GetPosition().y - pos.y);
				float distSq = dist.MagnitudeSqr();
				if (distSq > rangeSq)
					continue;
				CColModel *colModel = entity->GetColModel();
				const CVector &min = colModel->boundingBox.min;
				const CVector &max = colModel->boundingBox.max;
				if (max.z - min.z < 0.2f)
					continue;
				float distance = Sqrt(distSq);
				// place in the sorted list
				//! @bug behind the last one it comes one too early
				int32 low = 0;
				int32 high = m_lists[kind].m_count;
				while (low != high) {
					int32 mid = (low + high) / 2;
					if (m_lists[kind].m_targets[mid].m_distance < distance) {
						if (low == high - 1)
							high = low;
						else
							low = mid;
					} else
						high = mid;
				}
				int32 last = m_lists[kind].m_count;
				if (last == tPlayerTargetList::NUM_TARGETS) {
					last -= 2;
					rangeSq = SQR(m_lists[kind].m_targets[last].m_distance);
				} else
					last--;
				for (i = last; i >= low; i--) {
					if (m_lists[kind].m_targets[i].m_pEntity)
						m_lists[kind].m_targets[i].m_pEntity->CleanUpOldReference(
							&m_lists[kind].m_targets[i].m_pEntity);
					m_lists[kind].m_targets[i + 1] = m_lists[kind].m_targets[i];
					if (m_lists[kind].m_targets[i + 1].m_pEntity)
						m_lists[kind].m_targets[i + 1].m_pEntity->RegisterReference(
							&m_lists[kind].m_targets[i + 1].m_pEntity);
				}
				if (m_lists[kind].m_targets[low].m_pEntity)
					m_lists[kind].m_targets[low].m_pEntity->CleanUpOldReference(
						&m_lists[kind].m_targets[low].m_pEntity);
				m_lists[kind].m_targets[low].m_pEntity = entity;
				if (m_lists[kind].m_targets[low].m_pEntity)
					m_lists[kind].m_targets[low].m_pEntity->RegisterReference(&m_lists[kind].m_targets[low].m_pEntity);
				m_lists[kind].m_targets[low].m_distance = distance;
				m_lists[kind].m_targets[low].m_minX = min.x;
				m_lists[kind].m_targets[low].m_maxX = max.x;
				m_lists[kind].m_targets[low].m_minY = min.y;
				m_lists[kind].m_targets[low].m_maxY = max.y;
				m_lists[kind].m_targets[low].m_radius = entity->GetBoundRadius();
				m_lists[kind].m_targets[low].m_speedSq = 0.0f;
				m_lists[kind].m_targets[low].m_moveSpeed.x = 0.0f;
				m_lists[kind].m_targets[low].m_moveSpeed.y = 0.0f;
				m_lists[kind].m_targets[low].m_moveSpeed.z = 0.0f;
				m_lists[kind].m_targets[low].bUseRadius = true;
				m_lists[kind].m_targets[low].bInVehicle = false;
				if (m_lists[kind].m_count < tPlayerTargetList::NUM_TARGETS)
					m_lists[kind].m_count++;
			}
		}

	switch (kind) {
	case PEDS: {
		for (i = 0; i < m_lists[kind].m_count; i++) {
			if (static_cast<CPed *>(m_lists[kind].m_targets[i].m_pEntity)->InVehicle())
				m_lists[kind].m_targets[i].bInVehicle = true;
			m_lists[kind].m_targets[i].UpdateSpeed();
			m_lists[kind].m_targets[i].m_radius = 0.4f;
			m_lists[kind].m_targets[i].m_groundOffset = -1.04f;
			m_lists[kind].m_targets[i].bUseRadius = true;
		}
		// peds that stand together get one box around all of them
		int32 groups[2048];
		int32 num = 0;
		float groupRangeSq = SQR(1.6f);
		int32 numGroups = 0;
		CVector dist;
		for (i = 0; i < m_lists[kind].m_count && num < 2048; i++) {
			groups[num] = i;
			bool found = false;
			if (static_cast<CPed *>(m_lists[kind].m_targets[i].m_pEntity)->m_nMoveState < PEDMOVE_WALK) {
				for (int32 j = 0; j < m_lists[kind].m_count && num < 2048; j++)
					if (i != j &&
						static_cast<CPed *>(m_lists[kind].m_targets[j].m_pEntity)->m_nMoveState < PEDMOVE_WALK) {
						dist = m_lists[kind].m_targets[i].m_pEntity->GetPosition() -
							m_lists[kind].m_targets[j].m_pEntity->GetPosition();
						if (dist.MagnitudeSqr() < groupRangeSq) {
							if (!found)
								num++;
							found = true;
							groups[num++] = j;
						}
					}
				if (found) {
					numGroups++;
					groups[num++] = -1;
				}
			}
		}
		i = 0;
		if (numGroups)
			for (; i < num; i++) {
				CVector min(0.0f, 0.0f, 0.0f), max(0.0f, 0.0f, 0.0f);
				int32 first = groups[i];
				while (groups[i] != -1) {
					if (first == groups[i]) {
						i++;
						continue;
					}
					CVector dist = m_lists[kind].m_targets[groups[i]].m_pEntity->GetPosition() -
						m_lists[kind].m_targets[first].m_pEntity->GetPosition();
					CVector local = Multiply3x3(dist, m_lists[kind].m_targets[first].m_pEntity->GetMatrix());
					if (local.x < min.x)
						min.x = local.x;
					if (local.x > max.x)
						max.x = local.x;
					if (local.y < min.y)
						min.y = local.y;
					if (local.y > max.y)
						max.y = local.y;
					i++;
				}
				min.x -= 0.564f;
				max.x += 0.564f;
				min.y -= 0.564f;
				max.y += 0.564f;
				m_lists[kind].m_targets[first].SetBox(min.x, min.y, max.x, max.y);
			}
		break;
	}
	case VEHICLES: {
		for (i = 0; i < m_lists[kind].m_count; i++) {
			CEntity *entity = m_lists[kind].m_targets[i].m_pEntity;
			m_lists[kind].m_targets[i].UpdateSpeed();
			m_lists[kind].m_targets[i].m_groundOffset = -entity->GetColModel()->boundingBox.min.z;
			m_lists[kind].m_targets[i].bUseRadius = false;
		}
		break;
	}
	case OBJECTS: {
		for (i = 0; i < m_lists[kind].m_count; i++) {
			CEntity *entity = m_lists[kind].m_targets[i].m_pEntity;
			int32 model = entity->GetModelIndex();
			CColModel *colModel = CModelInfo::GetColModel(model);
			// an object of the same model has its box already. But the original compares the entity with itself, so all
			// get the box of the first
			bool found = false;
			for (int32 j = 0; j < i && !found; j++)
				if (entity->GetModelIndex() == model) {
					m_lists[kind].m_targets[i].m_maxX = m_lists[kind].m_targets[j].m_maxX;
					m_lists[kind].m_targets[i].m_maxY = m_lists[kind].m_targets[j].m_maxY;
					m_lists[kind].m_targets[i].m_minX = m_lists[kind].m_targets[j].m_minX;
					m_lists[kind].m_targets[i].m_minY = m_lists[kind].m_targets[j].m_minY;
					m_lists[kind].m_targets[i].m_radius = m_lists[kind].m_targets[j].m_radius;
					found = true;
				}
			if (!found) {
				// the box of the spheres that a ped can touch
				float bottom = colModel->boundingBox.min.z;
				CVector min(999999.0f, 999999.0f, bottom);
				CVector max(-999999.0f, -999999.0f, colModel->boundingBox.max.z);
				bool any = false;
				if (colModel->numSpheres) {
					for (int32 j = 0; j < colModel->numSpheres; j++) {
						CVector centre = colModel->spheres[j].center;
						float radius = colModel->spheres[j].radius;
						if (centre.z <= bottom + 2.08f) {
							if (centre.x + radius > max.x)
								max.x = centre.x + radius;
							if (centre.y + radius > max.y)
								max.y = centre.y + radius;
							if (centre.x - radius < min.x)
								min.x = centre.x - radius;
							if (centre.y - radius < min.y)
								min.y = centre.y - radius;
							any = true;
						}
					}
				}
				if (!any) {
					m_lists[kind].m_targets[i].SetBox(0.0f, 0.0f, 0.0f, 0.0f);
					m_lists[kind].m_targets[i].bUseRadius = true;
				} else {
					m_lists[kind].m_targets[i].SetBox(min.x, min.y, max.x, max.y);
					float ratio = (max.x - min.x) / (max.y - min.y) - 1.0f;
					if (ratio >= -0.1f && ratio <= 0.1f)
						m_lists[kind].m_targets[i].bUseRadius = true;
					else
						m_lists[kind].m_targets[i].bUseRadius = false;
				}
			}
			m_lists[kind].m_targets[i].m_groundOffset = -CModelInfo::GetColModel(model)->boundingBox.min.z;
		}
		break;
	}
	}
}

void
tPlayerTarget::GetCentre(CVector &centre, float *radius)
{
	CVector min, max;
	GetBox(min, max);
	centre = (min + max) * 0.5f;
	*radius = m_radius;
}

// one list in every sixth frame
void
CPlayerTargets::Process()
{
	int32 interval = 6;
	int32 cycle = interval * NUM_LISTS;
	int32 frame = CTimer::GetFrameCounter() % cycle;
	if (frame % interval == 0)
		Update(frame / interval);
}

void
tPlayerTarget::UpdateSpeed()
{
	CEntity *entity = m_pEntity;
	switch (entity->GetType()) {
	case ENTITY_TYPE_PED: {
		CPed *ped = (CPed *)entity;
		if (!ped->bWasSeeking) {
			m_moveSpeed = ped->m_vecMoveSpeed;
			m_speedSq = m_moveSpeed.MagnitudeSqr();
		} else {
			switch (ped->m_nMoveState) {
			case PEDMOVE_WALK:
				m_moveSpeed = ped->m_vecToSeekPos;
				m_moveSpeed.z = 0.0f;
				m_moveSpeed.Normalise();
				m_moveSpeed *= 0.4f;
				m_speedSq = 0.4f * 0.4f;
				break;
			case PEDMOVE_RUN:
				m_moveSpeed = ped->m_vecToSeekPos;
				m_moveSpeed.z = 0.0f;
				m_moveSpeed.Normalise();
				m_moveSpeed *= 0.8f;
				m_speedSq = 0.8f * 0.8f;
				break;
			case PEDMOVE_SPRINT:
				m_moveSpeed = ped->m_vecToSeekPos;
				m_moveSpeed.z = 0.0f;
				m_moveSpeed.Normalise();
				m_moveSpeed *= 2.0f;
				m_speedSq = 2.0f * 2.0f;
				break;
			default:
				m_speedSq = 0.0f;
				m_moveSpeed.x = m_moveSpeed.y = m_moveSpeed.z = m_speedSq;
				break;
			}
		}
		if (ped->IsPlayer()) {
			m_moveSpeed = ped->GetForward();
			m_speedSq = 1.0f;
		}
		break;
	}
	case ENTITY_TYPE_VEHICLE:
		m_moveSpeed = ((CPhysical *)entity)->m_vecMoveSpeed;
		m_speedSq = m_moveSpeed.MagnitudeSqr();
		break;
	}
}
