// CSeekTargetPool: the memory for the targets of the ways of the peds, new in VCS (0x24AC48 to 0x24B0EC); names ours
#include "seektarget.h"

template<class T> inline T *
FindInArray(T *array, int32 num, void *p)
{
	if ((T *)p >= array && (T *)p < array + num)
		return (T *)p;
	return NULL;
}

CSeekTargetPool::CSeekTargetPool()
{
	for (int32 i = 0; i < NUM_POINTS - 1; i++)
		m_points[i].m_next = i + 1;
	m_points[NUM_POINTS - 1].m_next = SEEK_TARGET_NO_INDEX;
	for (int32 i = 0; i < NUM_NODES - 1; i++)
		m_nodes[i].m_next = i + 1;
	m_nodes[NUM_NODES - 1].m_next = SEEK_TARGET_NO_INDEX;
	for (int32 i = 0; i < NUM_ENTITIES - 1; i++)
		m_entities[i].m_next = i + 1;
	m_entities[NUM_ENTITIES - 1].m_next = SEEK_TARGET_NO_INDEX;
	for (int32 i = 0; i < NUM_UNK - 1; i++)
		m_unk[i].m_next = i + 1;
	m_unk[NUM_UNK - 1].m_next = SEEK_TARGET_NO_INDEX;
	m_firstFree.Clear();
}

CSeekTargetPool *
CSeekTargetPool::GetInstance()
{
	static CSeekTargetPool pool;
	return &pool;
}

void
CSeekTargetPool::FreeAll(CSeekTarget *first)
{
	while (first) {
		CSeekTarget *target = first;
		first = target->GetNext();
		Unlink(target);
		Free(target);
	}
}

void
CSeekTargetPool::Free(CSeekTarget *target)
{
	target->Clear();
	target->bUnk4_0 = false;
	if (FindInArray(m_nodes, NUM_NODES, target)) {
		target->m_next = m_firstFree.node;
		m_firstFree.node = (CSeekTargetNode *)target - m_nodes;
	} else if (FindInArray(m_points, NUM_POINTS, target)) {
		target->m_next = m_firstFree.point;
		m_firstFree.point = (CSeekTargetPoint *)target - m_points;
	} else if (FindInArray(m_unk, NUM_UNK, target)) {
		target->m_next = m_firstFree.unk;
		m_firstFree.unk = (CSeekTargetUnk *)target - m_unk;
	} else {
		target->m_next = m_firstFree.entity;
		m_firstFree.entity = (CSeekTargetEntity *)target - m_entities;
	}
}

void
CSeekTargetPool::Unlink(CSeekTarget *target)
{
	CSeekTarget *prev = target->GetPrev();
	CSeekTarget *next = target->GetNext();
	if (prev)
		prev->m_next = target->m_next;
	if (next)
		next->m_prev = target->m_prev;
	target->m_next = SEEK_TARGET_NO_INDEX;
	target->m_prev = SEEK_TARGET_NO_INDEX;
}

void
CSeekTargetPool::InsertBefore(CSeekTarget *target, CSeekTarget *next)
{
	uint16 index = GetIndex(target);
	CSeekTarget *prev = Get(next->m_prev);
	target->m_next = GetIndex(next);
	target->m_prev = next->m_prev;
	if (prev)
		prev->m_next = index;
	next->m_prev = index;
}

uint16
CSeekTargetPool::GetIndex(CSeekTarget *target)
{
	if (target == NULL)
		return SEEK_TARGET_NO_INDEX;
	if (CSeekTargetNode *node = FindInArray(m_nodes, NUM_NODES, target))
		return node - m_nodes;
	if (CSeekTargetPoint *point = FindInArray(m_points, NUM_POINTS, target))
		return point - m_points + NUM_NODES;
	if (CSeekTargetEntity *entity = FindInArray(m_entities, NUM_ENTITIES, target))
		return entity - m_entities + NUM_NODES + NUM_POINTS;
	return FindInArray(m_unk, NUM_UNK, target) - m_unk + NUM_NODES + NUM_POINTS + NUM_ENTITIES;
}

CSeekTarget *
CSeekTargetPool::Get(uint16 index)
{
	if (index == SEEK_TARGET_NO_INDEX)
		return NULL;
	if (index >= NUM_NODES + NUM_POINTS + NUM_ENTITIES)
		return (CSeekTarget *)&m_unk[index - NUM_NODES - NUM_POINTS - NUM_ENTITIES];
	if (index >= NUM_NODES + NUM_POINTS)
		return &m_entities[index - NUM_NODES - NUM_POINTS];
	if (index >= NUM_NODES)
		return &m_points[index - NUM_NODES];
	return &m_nodes[index];
}

// Are there num targets in the free list?
//! @bug the size of CSeekTarget is wrong for all kinds
bool
CSeekTargetPool::HasFree(CSeekTarget *targets, uint16 first, int32 num)
{
	for (; num > 0; num--) {
		if (first == SEEK_TARGET_NO_INDEX)
			break;
		first = targets[first].m_next;
	}
	return num == 0;
}
