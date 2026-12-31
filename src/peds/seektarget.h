// The targets of a ped's way (CPedSeek) and the test of the way between two of them. New in VCS, there is no name in
// the program: all names ours
#pragma once
#include "vector.h"
#include "collision.h"
#include "entity.h"
class CPedSeek;
class CSeekTarget;
class CSeekWay;
struct tPlayerTarget;

enum { SEEK_TARGET_NONE, SEEK_TARGET_POINT, SEEK_TARGET_NODE, SEEK_TARGET_ENTITY };
enum { SEEK_TARGET_NO_INDEX = 0xFFFF };
struct sSeekState {
	CPedSeek *m_seek;
	uint32 m_result;
}; // what CSeekTarget::Process works on

class CSeekTarget {
public: // size 0xC ok, vtable 0x491E78
	uint16 m_next;  // 0x0, index in CSeekTargetPool
	uint16 m_prev;  // 0x2
	bool bUnk4_0 : 1; // 0x4: Leave of the entity only works with it
	uint8 bDone : 1; // 0x2
	uint8 bHasObstacle : 1; // 0x4: the straight way to the next target is not free
	uint8 bUnk4_3 : 1; // 0x8
	uint8 bChanged : 1; // 0x10
	uint8 bTestLoops : 1; // 0x20, never set, so the ways are never searched for loops
	uint8 m_type : 2; // 0xC0
	uint8 bAlwaysFar : 1; // 0x100, never set

	CSeekTarget(uint32 type)
	{
		m_next = SEEK_TARGET_NO_INDEX;
		m_prev = SEEK_TARGET_NO_INDEX;
		bUnk4_0 = false;
		bDone = false;
		bHasObstacle = false;
		bUnk4_3 = false;
		bChanged = false;
		bTestLoops = false;
		m_type = type;
		bAlwaysFar = false;
	}
	virtual ~CSeekTarget() {} // 0x47FA08
	virtual CVector GetPosition() = 0; // 0x0C
	virtual CVector GetSpeed() = 0;  // 0x10
	virtual float GetRadius() = 0;  // 0x14
	// 0x18, 0x40D7A8: the same as GetPosition except for an entity with a local position
	virtual CVector GetSeekPosition();
	virtual int32 GetUnk18() = 0;  // 0x1C
	virtual void SetMoved() = 0;  // 0x20: the position has to be read again
	// 0x24: takes over the place of the other target if it is near enough
	virtual bool Replace(CSeekTarget *other, int32 *same) = 0;
	virtual void Leave(); // 0x28, 0x40D718
	virtual void Process(CSeekWay *way, sSeekState *state) = 0; // 0x2C
	virtual void ProcessEnd(CSeekWay *way, sSeekState *state); // 0x30, 0x40D740
	virtual int32 Compare(CSeekTarget *other); // 0x34, 0x40D748
	virtual void Clear(); // 0x38, 0x40D768

	CSeekTarget *GetNext(); // 0x40D618
	CSeekTarget *GetPrev(); // 0x40D648
	uint32 GetType() const { return m_type; }
	bool IsDone() const { return bDone; }
	bool HasObstacle() const { return bHasObstacle; }
	bool IsChanged() const { return bChanged; }
	bool TestsLoops() const { return bTestLoops; }
	bool IsAlwaysFar() const { return bAlwaysFar; }
	void SetDone(bool on) { bDone = on; }
	bool IsUnk4_0Off() const { return bUnk4_0 == false; }
	void SetChanged()
	{
		bDone = false;
		bChanged = true;
	}
	static void AdjustHeight(CVector *pos, int32 *unused); // 0x40D678
	static float GetStepHeight(); // 0x40D750, 0.3
	static float GetMaxHeight(); // 0x399258, 5.0
};

class CSeekTargetPoint : public CSeekTarget {
public: // size 0x20 ok, vtable 0x48FFA8
	CVector m_pos; // 0x10
	CSeekTargetPoint(); // 0x1E3498
	CSeekTargetPoint(const CVector &pos); // 0x1E3518
	void SetPosition(const CVector &pos)
	{
		int32 unused;
		m_pos = pos;
		AdjustHeight(&m_pos, &unused);
	}
	virtual ~CSeekTargetPoint() {} // 0x476118
	virtual CVector GetPosition(); // 0x1E35D8 and following
	virtual CVector GetSpeed();
	virtual float GetRadius();
	virtual int32 GetUnk18();
	virtual void SetMoved();
	virtual bool Replace(CSeekTarget *other, int32 *same);
	virtual void Process(CSeekWay *way, sSeekState *state); // 0x1E37A8
	virtual int32 Compare(CSeekTarget *other); // 0x1E37B8
};

class CSeekTargetNode : public CSeekTarget {
public: // size 0x14 ok, vtable 0x48F710
	float m_height;  // 0xC, z of the node moved by AdjustHeight
	uint16 GetNodeIndex() const { return m_node; }
	uint16 m_node;  // 0x10, path node, 0xFFFF: none (0x1270C8)
	uint8 bOnLane : 1; // 0x12: on one side of the road, see GetPosition
	uint8 m_nLane : 3;
	uint8 bHasLaneOffset : 1;
	CSeekTargetNode(); // 0x1270C8
	virtual ~CSeekTargetNode() {} // 0x472700
	virtual CVector GetPosition(); // 0x127158 to 0x1277E0
	virtual CVector GetSpeed();
	virtual float GetRadius();
	virtual int32 GetUnk18();
	virtual void SetMoved();
	virtual bool Replace(CSeekTarget *other, int32 *same);
	virtual void Process(CSeekWay *way, sSeekState *state); // 0x1277A8
	virtual int32 Compare(CSeekTarget *other); // 0x1277E0
	CVector GetPositionOnLink(); // 0x127248
	void SetNode(uint16 node); // 0x127158
	void UpdateHeight(); // 0x127198
};

class CSeekTargetEntity : public CSeekTarget {
public: // size 0x60 ok, vtable 0x491718
	CVector2D m_offset; // 0x0C, in the space of the entity, with bHasOffset
	CEntity *m_entity; // 0x14
	int32 unk_18;  // handed to AdjustHeight, never written here
	CEntity *m_secondEntity; // name ours: where the way goes on after this one
	float m_secondValue;  // 90000000: none
	CVector m_pos;  // 0x30
	CVector m_entityPos; // 0x40, position of the entity when it was set; with bLocalPos in the space of the entity
	float m_radius;  // 0x50
	uint32 bReadPos : 1; // 0x54
	uint32 bMoved : 1;
	uint32 bHasOffset : 1;
	uint32 bCanMove : 1; // ped or vehicle: GetSpeed gives its speed
	uint32 bAhead : 1; // position in two time steps
	uint32 bUnk54_5 : 1;
	uint32 bUnk54_6 : 1;
	uint32 bHasSecondEntity : 1; // m_secondEntity is set
	uint32 bLocalPos : 1;

	CSeekTargetEntity(); // 0x3CF618
	CSeekTargetEntity(CEntity *entity); // 0x3CF700
	virtual ~CSeekTargetEntity(); // 0x3CF9D8
	virtual CVector GetPosition(); // 0x3CFA80
	virtual CVector GetSpeed(); // 0x3CFCE8
	virtual float GetRadius(); // 0x3CFD48
	virtual CVector GetSeekPosition(); // 0x3D0268
	virtual int32 GetUnk18(); // 0x3CFD50
	virtual void SetMoved(); // 0x3CFD78
	virtual bool Replace(CSeekTarget *other, int32 *same); // 0x3CFDA0
	virtual void Leave(); // 0x3CFFC0
	virtual void Process(CSeekWay *way, sSeekState *state); // 0x3D00D0
	virtual void ProcessEnd(CSeekWay *way, sSeekState *state); // 0x3D00D8
	virtual int32 Compare(CSeekTarget *other); // 0x3D0258
	virtual void Clear(); // 0x3CF850
	virtual CVector2D GetOffset(); // 0x3C, 0x3CFCD0
	bool HasSecondEntity() const { return bHasSecondEntity; }

	void UpdateEntity(); // 0x3CF8A8
	void UpdatePosition(); // 0x3CFAE0
	bool IsMoving() { return GetSpeed().MagnitudeSqr() > 0.0f; }
	void SetEntity(CEntity *entity)
	{
		if (entity != m_entity) {
			if (m_entity)
				m_entity->CleanUpOldReference(&m_entity);
			SetMoved();
			m_entity = entity;
			UpdateEntity();
			if (m_entity)
				m_entity->RegisterReference(&m_entity);
		}
	}
	void ClearSecondEntity()
	{
		if (m_secondEntity)
			m_secondEntity->CleanUpOldReference(&m_secondEntity);
		m_secondEntity = NULL;
		bHasSecondEntity = false;
		m_secondValue = 90000000.0f;
	}
};

struct CSeekTargetUnk {
	uint16 m_next;
	uint8 unk_02[0x7E];
}; // size 0x80, a fourth kind of target, never seen
// size 0x18, the one object 0x50BFF0; one target of each kind. The arrays are never set, so nothing of this can be in
// use
class CSeekTargetPool {
public:
	enum { NUM_NODES = 1, NUM_POINTS = 1, NUM_ENTITIES = 1, NUM_UNK = 1 };
	CSeekTargetPoint *m_points; // 0x0
	CSeekTargetNode *m_nodes; // 0x4
	CSeekTargetEntity *m_entities; // 0x8
	CSeekTargetUnk *m_unk;  // 0xC
	// 0x10
	struct sFirstFree {
		uint16 point, node, entity, unk;
		void Clear() { memset(this, 0, sizeof(*this)); }
	} m_firstFree;
	CSeekTargetPool(); // 0x24AC48
	static CSeekTargetPool *GetInstance(); // 0x24ACA0
	void FreeAll(CSeekTarget *first); // 0x24ACE8
	void Free(CSeekTarget *target); // 0x24AD58
	void Unlink(CSeekTarget *target); // 0x24AE88
	void InsertBefore(CSeekTarget *target, CSeekTarget *next); // 0x24AEF8
	uint16 GetIndex(CSeekTarget *target); // 0x24AF80
	CSeekTarget *Get(uint16 index); // 0x24B080
	bool HasFree(CSeekTarget *targets, uint16 first, int32 num); // 0x24B0F0
};

struct sSeekWayHit { // size 0x50 ok, what the line tests of a way leave
	CColPoint m_point; // 0x00
	CEntity *m_entity; // 0x40
	uint8 bFree : 1; // 0x44: nothing is in the way
	bool IsFree() const { return bFree; }
};
// 0x396EC0
void TestGroundOfWay(const CVector &from, const CVector &to, sSeekWayHit *hit, bool withStep, int32 numSteps);
// 0x3972E8
void TestWay(CVector from, CVector to, const CVector &dir, const CVector &side, sSeekWayHit *hit, float distance,
	bool wide, bool level, bool unk);
// The paths of two moving points: do they come nearer than radius within maxTime?
// 0x19B920, MovingPoints.cpp
int32 WillPointsMeet(const CVector &pos1, const CVector &speed1, const CVector &pos2, const CVector &speed2, bool b2D,
	float *time, CVector *place, float radius, float maxTime);
// 0x399038; distance is not used
bool TestMeetingWithObstacle(tPlayerTarget *own, tPlayerTarget *obstacle, const CVector &dir, const CVector &pos,
	const CVector &obstaclePos, float *time, CVector *point, int32 kind, float radius, float obstacleRadius,
	float distance);
extern const float gObstacleGroundOffset;
extern const float gSeekReplaceDistance; // 0x4C79E4, name ours
