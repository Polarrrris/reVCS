// What stands around the player: lists of peds, vehicles and objects with their boxes, sorted by distance. The peds that follow or attack the
// player walk around these boxes (CPedSeek), and the fight system reads them. New in VCS; names ours. CPlayerFight has such an object at 0xB0
#pragma once
#include "entity.h"
class CPed;
struct tPlayerTarget {	// size 0x40 ok (copy 0x479418, compaction 0x2EC698)
	CVector m_moveSpeed;	// 0x0
	union { CEntity *m_pEntity; CPed *m_pPed; };	// 0x10
	float m_distance;	// 0x14, to the player, in the plane
	float m_groundOffset;	// 0x18, of the feet or the lowest point
	float m_speedSq;	// 0x1C
	float m_minX, m_minY, m_maxX, m_maxY;	// 0x20, box in the space of the entity
	float m_radius;		// 0x30
	uint8 bUseRadius : 1;	// 0x34
	uint8 bInVehicle : 1;
	uint8 bUnk34_2 : 1;
	bool IsInVehicle() const { return bInVehicle; }

	void SetEntity(CEntity *entity)
	{
		if(m_pEntity)
			m_pEntity->CleanUpOldReference(&m_pEntity);
		m_pEntity = entity;
		if(m_pEntity)
			m_pEntity->RegisterReference(&m_pEntity);
	}
	void GetBox(CVector &min, CVector &max);	// 0x2EC848
	void SetBox(float minX, float minY, float maxX, float maxY);	// 0x2EC8B0
	void GetCentre(CVector &centre, float *radius);	// 0x2ED838
	void UpdateSpeed();	// 0x2ED948
};
struct tPlayerTargetList {	// size 0x790 ok
	enum { NUM_TARGETS = 30 };
	tPlayerTarget m_targets[NUM_TARGETS];
	int32 m_count;	// 0x780
};
class CPlayerTargets { public:	// size 0x16C0
	enum { PEDS, VEHICLES, OBJECTS, NUM_LISTS };
	tPlayerTargetList m_lists[NUM_LISTS];	// 0x0
	CPed *m_pOwner;		// 0x16B0
	CPlayerTargets();	// 0x2EC618
	void SetOwner(CPed *owner);	// 0x2EC690
	void Compact(tPlayerTargetList *list);	// 0x2EC698, removes the entries without a ped
	void Update(int32 kind);	// 0x2EC8F8
	void Process();		// 0x2ED8E8
};
