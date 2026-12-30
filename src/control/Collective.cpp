// The collectives of the scripts: groups of peds that get their objectives together. New in VCS as a class; names ours
#include "collective.h"
#include "timer.h"

extern "C" void *memset(void *p, int c, size_t n);

enum { MAX_NEAR = 4, NO_INDEX = 255 };

static inline bool
IsDeadPed(CPed *ped)
{
	return ped->GetPedState() == PED_DEAD || ped->GetPedState() == PED_DIE;
}
static inline void
SetScriptObjectiveCompleted(CPed *ped, bool completed)
{
	ped->bScriptObjectiveCompleted = completed;
}

CCollectives::CCollectives()
{
	int32 i;
	memset(m_aCollectives, 0, sizeof(m_aCollectives));
	tCollectiveNode *nodes = m_aNodes;
	for (i = 0; i < NUM_NODES - 1; i++)
		nodes[i].pNext = &nodes[i + 1];
	nodes[NUM_NODES - 1].pNext = nil;
	m_aCollectives[FREE_NODES].pFirst = nodes;
	m_aCollectives[FREE_NODES].nNumPeds = NUM_NODES;
}

tCollectiveNode *
CCollectives::GetFreeNode()
{
	if (m_aCollectives[FREE_NODES].nNumPeds == 0)
		return nil;
	tCollectiveNode *node = m_aCollectives[FREE_NODES].pFirst;
	m_aCollectives[FREE_NODES].pFirst = node->pNext;
	node->pNext = nil;
	m_aCollectives[FREE_NODES].nNumPeds--;
	return node;
}

void
CCollectives::FreeNode(tCollectiveNode *node)
{
	node->pNext = m_aCollectives[FREE_NODES].pFirst;
	m_aCollectives[FREE_NODES].pFirst = node;
	m_aCollectives[FREE_NODES].nNumPeds++;
}

bool
CCollectives::FindPed(int32 id, CPed *ped, tCollectiveNode **prev, tCollectiveNode **node)
{
	*prev = nil;
	for (*node = m_aCollectives[id].pFirst; *node; *node = (*node)->pNext) {
		if ((*node)->pEntity == ped)
			return true;
		*prev = *node;
	}
	return false;
}

bool
CCollectives::AddPed(int32 id, CPed *ped)
{
	tCollectiveNode *prev, *node;
	if (FindPed(id, ped, &prev, &node))
		return true;
	tCollectiveNode *pNew = GetFreeNode();
	if (pNew == nil)
		return false;
	pNew->pNext = m_aCollectives[id].pFirst;
	pNew->pEntity = ped;
	m_aCollectives[id].pFirst = pNew;
	m_aCollectives[id].nNumPeds++;
	return true;
}

void
CCollectives::Clear(int32 id)
{
	tCollectiveNode *node = m_aCollectives[id].pFirst;
	while (node) {
		tCollectiveNode *next = node->pNext;
		FreeNode(node);
		node = next;
	}
	m_aCollectives[id].pFirst = nil;
	m_aCollectives[id].nNumPeds = 0;
}

void
CCollectives::RemovePed(int32 id, CPed *ped)
{
	tCollectiveNode *prev, *node;
	if (FindPed(id, ped, &prev, &node)) {
		if (prev)
			prev->pNext = node->pNext;
		else
			m_aCollectives[id].pFirst = node->pNext;
		FreeNode(node);
		m_aCollectives[id].nNumPeds--;
	}
}

void
CCollectives::RemovePedFromAll(CPed *ped)
{
	for (int32 i = 0; i < MAX_COLLECTIVES; i++)
		RemovePed(i, ped);
}

CEntity *
CCollectives::GetPed(int32 id, int32 n)
{
	if (m_aCollectives[id].nLastIndex == n)
		return m_aCollectives[id].pLastNode->pEntity;
	if (m_aCollectives[id].nLastIndex == n - 1)
		return m_aCollectives[id].pLastNode->pNext->pEntity;
	tCollectiveNode *node = m_aCollectives[id].pFirst;
	for (int32 i = 0; i < n && node; i++)
		node = node->pNext;
	return node->pEntity;
}

CCollectives *
CCollectives::GetInstance()
{
	static CCollectives instance;
	return &instance;
}

void
CCollectives::SetObjective(int32 id, eObjective objective)
{
	for (tCollectiveNode *node = m_aCollectives[id].pFirst; node; node = node->pNext) {
		if (node->pEntity->IsPed()) {
			CPed *ped = (CPed *)node->pEntity;
			if (ped->IsPlayer() || IsDeadPed(ped))
				SetScriptObjectiveCompleted(ped, true);
			else {
				SetScriptObjectiveCompleted(ped, false);
				if (objective == OBJECTIVE_LEAVE_CAR) {
					if (ped->InVehicle())
						ped->SetObjective(OBJECTIVE_LEAVE_CAR, ped->m_pMyVehicle);
					else
						ped->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
				} else
					ped->SetObjective(objective);
			}
		}
	}
	m_aCollectives[id].bHasObjective = true;
}

void
CCollectives::SetObjective(int32 id, eObjective objective, void *object)
{
	for (tCollectiveNode *node = m_aCollectives[id].pFirst; node; node = node->pNext) {
		if (node->pEntity->IsPed()) {
			CPed *ped = (CPed *)node->pEntity;
			if (ped->IsPlayer() || IsDeadPed(ped))
				SetScriptObjectiveCompleted(ped, true);
			else {
				SetScriptObjectiveCompleted(ped, false);
				ped->SetObjective(objective, object);
			}
		}
	}
	m_aCollectives[id].bHasObjective = true;
}

void
CCollectives::SetObjective(int32 id, eObjective objective, CVector pos)
{
	for (tCollectiveNode *node = m_aCollectives[id].pFirst; node; node = node->pNext) {
		if (node->pEntity->IsPed()) {
			CPed *ped = (CPed *)node->pEntity;
			if (ped->IsPlayer() || IsDeadPed(ped))
				SetScriptObjectiveCompleted(ped, true);
			else {
				SetScriptObjectiveCompleted(ped, false);
				ped->SetObjective(objective, pos);
			}
		}
	}
	m_aCollectives[id].bHasObjective = true;
}

void
CCollectives::SetObjective(int32 id, eObjective objective, CVector pos, float radius)
{
	for (tCollectiveNode *node = m_aCollectives[id].pFirst; node; node = node->pNext) {
		if (node->pEntity->IsPed()) {
			CPed *ped = (CPed *)node->pEntity;
			if (ped->IsPlayer() || IsDeadPed(ped))
				SetScriptObjectiveCompleted(ped, false); // not true as in the others
			else {
				SetScriptObjectiveCompleted(ped, false);
				ped->SetObjective(objective, pos, radius);
			}
		}
	}
	m_aCollectives[id].bHasObjective = true;
}

void
CCollectives::SetObjective(int32 id, eObjective objective, int16 route, int16 type)
{
	for (tCollectiveNode *node = m_aCollectives[id].pFirst; node; node = node->pNext) {
		if (node->pEntity->IsPed()) {
			CPed *ped = (CPed *)node->pEntity;
			if (ped->IsPlayer() || IsDeadPed(ped))
				SetScriptObjectiveCompleted(ped, true);
			else {
				SetScriptObjectiveCompleted(ped, false);
				ped->SetObjective(objective, route, type);
			}
		}
	}
	m_aCollectives[id].bHasObjective = true;
}

void
CCollectives::SetWanderPath(int32 id, int32 direction)
{
	for (tCollectiveNode *node = m_aCollectives[id].pFirst; node; node = node->pNext) {
		if (node->pEntity->IsPed()) {
			CPed *ped = (CPed *)node->pEntity;
			ped->ClearAll();
			ped->SetWanderPath(direction);
		}
	}
}

void
CCollectives::ClearObjective(int32 id)
{
	for (tCollectiveNode *node = m_aCollectives[id].pFirst; node; node = node->pNext) {
		if (node->pEntity->IsPed()) {
			CPed *ped = (CPed *)node->pEntity;
			ped->bScriptObjectiveCompleted = false;
			ped->ClearObjective();
		}
	}
	m_aCollectives[id].bHasObjective = false;
	m_aCollectives[id].nAttackMode = 0;
}

void
CCollectives::FollowInFormation(int32 id, CPed *leader, eFormation formation)
{
	for (tCollectiveNode *node = m_aCollectives[id].pFirst; node; node = node->pNext) {
		if (node->pEntity->IsPed()) {
			CPed *ped = (CPed *)node->pEntity;
			if (ped->IsPlayer() || IsDeadPed(ped))
				SetScriptObjectiveCompleted(ped, true);
			else {
				SetScriptObjectiveCompleted(ped, false);
				ped->SetObjective(OBJECTIVE_FOLLOW_CHAR_IN_FORMATION, leader);
				ped->SetFormation(formation);
			}
		}
	}
	m_aCollectives[id].bHasObjective = true;
}

void
CCollectives::SetFollowPath(int32 id, const CVector &pos, float range, eMoveState moveState)
{
	for (tCollectiveNode *node = m_aCollectives[id].pFirst; node; node = node->pNext) {
		if (node->pEntity->IsPed()) {
			CPed *ped = (CPed *)node->pEntity;
			if (ped->m_nPedState != PED_ATTACK && ped->IsPedInControl() && ped->m_nPedState != PED_FIGHT &&
				!ped->IsPlayer()) {
				ped->ClearAll();
				ped->SetPathNodeTimer(0);
				ped->SetFollowPath(pos, range, moveState, nil, nil, 999999);
			}
		}
	}
}

void
CCollectives::ClearFollowPath(int32 id)
{
	for (tCollectiveNode *node = m_aCollectives[id].pFirst; node; node = node->pNext) {
		if (node->pEntity->IsPed()) {
			CPed *ped = (CPed *)node->pEntity;
			if (ped->m_nPedState == PED_FOLLOW_PATH && !ped->IsPlayer()) {
				ped->RestorePreviousState();
				ped->ClearFollowPath();
			}
		}
	}
}

void
CCollectives::SetAttackMode(int32 id, int32 target, int32 mode, float range)
{
	m_aCollectives[id].nAttackMode = mode;
	m_aCollectives[id].nTarget = target;
	m_aCollectives[id].bHasObjective = false;
	m_aCollectives[id].fRange = range;
}

void
CCollectives::AttackPed(CPed *ped, CPed *target, int32 mode)
{
	if (ped->IsPlayer())
		return;
	switch (mode) {
	case 1:
		if (ped->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT || ped->GetSeekTarget() != target)
			ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, target);
		break;
	case 2:
		if (ped->m_objective != OBJECTIVE_GOTO_CHAR_ON_FOOT || ped->GetSeekTarget() != target)
			ped->SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, target);
		break;
	}
}

bool
CCollectives::HasNoObjective(int32 id)
{
	for (tCollectiveNode *node = m_aCollectives[id].pFirst; node; node = node->pNext) {
		if (node->pEntity->IsPed() && ((CPed *)node->pEntity)->m_objective != OBJECTIVE_NONE)
			return false;
	}
	return true;
}

// The peds of one collective choose their opponents among those of the other: everybody within the range is spread over
// the targets first
void
CCollectives::Fight(int32 id, int32 targetId, float range)
{
	struct tInfo {
		int8 nNumNear;
		int8 unk_1;
		int8 nNext;
		int8 bHasTarget;
		int8 aNear[MAX_NEAR];
	} aInfo[NUM_NODES];
	tCollectiveNode *node;
	int32 i;

	range *= range;
	memset(aInfo, 0, sizeof(aInfo));
	for (node = m_aCollectives[id].pFirst; node; node = node->pNext) {
		if (node->pEntity->IsPed() && !IsDeadPed((CPed *)node->pEntity)) {
			int32 index = GetNodeIndex(node);
			aInfo[index].bHasTarget = false;
			for (tCollectiveNode *target = m_aCollectives[targetId].pFirst; target; target = target->pNext) {
				if (target->pEntity != node->pEntity && target->pEntity->IsPed() && node->pEntity->IsPed() &&
					!IsDeadPed((CPed *)target->pEntity)) {
					CVector dist = node->pEntity->GetPosition() - target->pEntity->GetPosition();
					if (dist.MagnitudeSqr() < range) {
						int32 t = GetNodeIndex(target);
						if (aInfo[t].nNumNear < MAX_NEAR) {
							aInfo[t].aNear[aInfo[t].nNumNear] = index;
							aInfo[t].nNumNear++;
						}
					}
				}
			}
		}
	}
	uint8 aFirst[MAX_NEAR + 1];
	memset(aFirst, NO_INDEX, sizeof(aFirst));
	for (i = 0; i < NUM_NODES; i++) {
		if (aInfo[i].nNumNear) {
			aInfo[i].nNext = aFirst[aInfo[i].nNumNear - 1];
			aFirst[aInfo[i].nNumNear - 1] = i;
		}
	}
	for (i = 0; i < MAX_NEAR + 1; i++) {
		while (aFirst[i] != NO_INDEX) {
			tInfo *info = &aInfo[aFirst[i]];
			int32 best = -1;
			int32 min = 9999;
			for (int32 j = 0; j < info->nNumNear; j++) {
				if (aInfo[info->aNear[j]].nNumNear < min) {
					min = aInfo[info->aNear[j]].nNumNear;
					best = j;
				}
			}
			if (best != -1) {
				aInfo[info->aNear[best]].nNumNear++;
				node = GetNode(info->aNear[best]);
				tCollectiveNode *targetNode = GetNode(aFirst[i]);
				CEntity *entity = node->pEntity;
				CEntity *target = targetNode->pEntity;
				aInfo[info->aNear[best]].bHasTarget = true;
				AttackPed((CPed *)entity, (CPed *)target, m_aCollectives[id].nAttackMode);
			}
			aFirst[i] = info->nNext;
		}
	}
	for (node = m_aCollectives[id].pFirst; node; node = node->pNext) {
		CPed *ped = (CPed *)node->pEntity;
		if (ped->IsPed() && !IsDeadPed(ped) && !aInfo[GetNodeIndex(node)].bHasTarget) {
			float minDist = 9.0e21f;
			CPed *nearest = nil;
			for (tCollectiveNode *target = m_aCollectives[targetId].pFirst; target; target = target->pNext) {
				if (target->pEntity != node->pEntity && target->pEntity->IsPed() &&
					!IsDeadPed((CPed *)target->pEntity)) {
					CVector dist = node->pEntity->GetPosition() - target->pEntity->GetPosition();
					float d = dist.MagnitudeSqr();
					if (d < minDist) {
						nearest = (CPed *)target->pEntity;
						minDist = d;
					}
				}
			}
			if (nearest)
				AttackPed(ped, nearest, m_aCollectives[id].nAttackMode);
			else {
				ped->ClearObjective();
				if (ped->m_nPedState != PED_DRIVING)
					ped->SetIdle();
			}
		}
	}
}

void
CCollectives::Update()
{
	if ((CTimer::GetFrameCounter() & 7) == 0 || m_bUpdateNow) {
		m_bUpdateNow = false;
		int32 id = (CTimer::GetFrameCounter() >> 4) & 3;
		if (m_aCollectives[id].nNumPeds != 0 && !m_aCollectives[id].bHasObjective &&
			m_aCollectives[id].nAttackMode != 0)
			Fight(id, m_aCollectives[id].nTarget, m_aCollectives[id].fRange);
	}
}
