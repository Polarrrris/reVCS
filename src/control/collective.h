// Collectives: groups of peds that the scripts command together. In LCS an array in CTheScripts; names ours
#pragma once
#include "types.h"
#include "vector.h"
#include "ped.h"

struct tCollectiveNode {
	tCollectiveNode *pNext;  // 0x00
	CEntity *pEntity;  // 0x04
}; // size 8

struct tCollective {
	tCollectiveNode *pFirst; // 0x00
	int32 nNumPeds;   // 0x04
	int32 nLastIndex;  // 0x08 the member that GetPed returned last
	tCollectiveNode *pLastNode; // 0x0C
	int32 nAttackMode;  // 0x10 1 and 2, commands 43C and 43D
	float fRange;   // 0x14
	int8 nTarget;    // 0x18 number of the other collective
	int32 bHasObjective : 1; // 0x18, bit 8
	tCollective()
	{
		pFirst = nil;
		nNumPeds = 0;
		nLastIndex = -2;
		pLastNode = nil;
		bHasObjective = false;
	}
}; // size 0x1C

class CCollectives {
public:
	enum { MAX_COLLECTIVES = 4, FREE_NODES = MAX_COLLECTIVES, NUM_NODES = 32 };
	int32 m_bUpdateNow;     // 0x00 set by command 4FD
	tCollectiveNode m_aNodes[NUM_NODES];   // 0x04
	tCollective m_aCollectives[MAX_COLLECTIVES + 1]; // 0x104 the last one holds the free nodes

	CCollectives();
	int32 GetNodeIndex(tCollectiveNode *node)
	{
		if (node == nil)
			return -1;
		return node - m_aNodes;
	}
	tCollectiveNode *GetNode(int32 index)
	{
		if (index == -1)
			return nil;
		return &m_aNodes[index];
	}
	static CCollectives *GetInstance();
	int32 GetNumPeds(int32 id) { return m_aCollectives[id].nNumPeds; }
	bool Contains(int32 id, CPed *ped)
	{
		tCollectiveNode *prev, *node;
		return FindPed(id, ped, &prev, &node);
	}
	tCollectiveNode *GetFreeNode();
	void FreeNode(tCollectiveNode *node);
	bool FindPed(int32 id, CPed *ped, tCollectiveNode **prev, tCollectiveNode **node);
	bool AddPed(int32 id, CPed *ped);
	void Clear(int32 id);
	void RemovePed(int32 id, CPed *ped);
	void RemovePedFromAll(CPed *ped);
	CEntity *GetPed(int32 id, int32 n);
	void SetObjective(int32 id, eObjective objective);
	void SetObjective(int32 id, eObjective objective, void *object);
	void SetObjective(int32 id, eObjective objective, CVector pos);
	void SetObjective(int32 id, eObjective objective, CVector pos, float radius);
	void SetObjective(int32 id, eObjective objective, int16 route, int16 type);
	void SetWanderPath(int32 id, int32 direction);
	void ClearObjective(int32 id);
	void FollowInFormation(int32 id, CPed *leader, eFormation formation);
	void SetFollowPath(int32 id, const CVector &pos, float range, eMoveState moveState);
	void ClearFollowPath(int32 id);
	void SetAttackMode(int32 id, int32 target, int32 mode, float range);
	void AttackPed(CPed *ped, CPed *target, int32 mode);
	bool HasNoObjective(int32 id);
	void Fight(int32 id, int32 targetId, float range);
	void Update(); // 0x11C958
}; // size 0x190
