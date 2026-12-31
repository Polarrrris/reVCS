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
	uint8 bUnk4_2 : 1; // 0x4
	uint8 bUnk4_3 : 1; // 0x8
	uint8 bChanged : 1; // 0x10
	uint8 bUnk4_5 : 1; // 0x20
	uint8 m_type : 2; // 0xC0
	uint8 bUnk4_8 : 1; // 0x100

	CSeekTarget(uint32 type)
	{
		m_next = SEEK_TARGET_NO_INDEX;
		m_prev = SEEK_TARGET_NO_INDEX;
		bUnk4_0 = false;
		bDone = false;
		bUnk4_2 = false;
		bUnk4_3 = false;
		bChanged = false;
		bUnk4_5 = false;
		m_type = type;
		bUnk4_8 = false;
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
	bool IsUnk4_2() const { return bUnk4_2; }
	bool IsChanged() const { return bChanged; }
	bool IsUnk4_5() const { return bUnk4_5; }
	bool IsUnk4_8() const { return bUnk4_8; }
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
	uint8 bUnk10_16 : 1; // 0x12: on one side of the road, see GetPosition
	uint8 m_nLane : 3;
	uint8 bUnk10_20 : 1;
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
	CEntity *unk_1C; // a second entity, with its value in unk_20
	float unk_20;  // 90000000: none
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
	uint32 bUnk54_7 : 1; // unk_1C is set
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
	bool IsUnk54_7() const { return bUnk54_7; }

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
	void ClearUnk1C()
	{
		if (unk_1C)
			unk_1C->CleanUpOldReference(&unk_1C);
		unk_1C = NULL;
		bUnk54_7 = false;
		unk_20 = 90000000.0f;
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

class CSeekWay : public sSeekWayHit {
public: // size 0x80 ok, the straight way between two targets
	CSeekTarget *m_from; // 0x50
	CSeekTarget *m_to; // 0x54
	float m_distance; // 0x58
	CVector m_dir;  // 0x60, in the plane
	float m_radius;  // 0x70
	uint32 bUpdateDir : 1; // 0x74
	uint32 bUpdateHit : 1;
	uint32 bUnk74_2 : 1; // both ends are given
	uint32 bUnk74_3 : 1; // the radius is given

	CSeekWay()
	{
		m_from = NULL;
		m_to = NULL;
		m_radius = 0.0f;
		bUnk74_2 = false;
		bUnk74_3 = false;
		SetMoved();
	}
	void SetRadius(float radius)
	{
		m_radius = radius;
		bUnk74_3 = true;
	}
	CSeekWay(float radius)
	{
		m_from = NULL;
		m_to = NULL;
		m_radius = radius;
		bUnk74_2 = false;
		bUnk74_3 = true;
		SetMoved();
	}
	// the order of the inline functions matters: one that is defined later is called
	void SetTo(CSeekTarget *to)
	{
		if (m_to != to) {
			SetMoved();
			m_to = to;
		}
		bUnk74_2 = false;
	}
	void SetEnds(CSeekTarget *from, CSeekTarget *to)
	{
		SetFrom(from);
		SetTo(to);
		bUnk74_2 = true;
	}
	void GoToNext()
	{
		SetFrom(m_to);
		SetTo(m_to->GetNext());
	}
	void SetFrom(CSeekTarget *from)
	{
		if (m_from != from) {
			SetMoved();
			m_from = from;
		}
		bUnk74_2 = false;
	} // 0x472790
	void SetMoved()
	{
		bUpdateDir = true;
		bUpdateHit = true;
	} // 0x4727F0
	sSeekWayHit *GetHit() { return GetHit(m_radius); }
	sSeekWayHit *GetHit(float width); // 0x396BC0
	float GetDistance(); // 0x396E00
	const CVector &GetDir(); // 0x396E60
	void UpdateDir(); // 0x3977A8
	// the kinds of targets
	bool TestShortcut(bool test, CSeekWay *shortcut); // 0x3978C8
	bool ProcessChanged(CPedSeek *seek); // 0x397A38
	void CopyResults(CSeekWay *other); // 0x397C40
	void RemoveTo(CPedSeek *seek); // 0x397D08
	bool RemoveUntil(CPedSeek *seek, CSeekTarget *target); // 0x397DF0
	bool IsSamePlace(CPedSeek *seek, CSeekTarget *target); // 0x397E58
	CSeekTarget *InsertNode(uint16 node); // 0x397F90, these three do nothing
	CSeekTarget *InsertPoint(const CVector &pos); // 0x397F98
	CSeekTarget *InsertEntity(CEntity *entity); // 0x397FA0
	bool AddSecondEntity(CPedSeek *seek); // 0x398018
	bool AddTargetAtHit(CPedSeek *seek); // 0x398108
	bool AddNodes(CPedSeek *seek, bool evenBlocked, int32 *goOn, float nearDot, float farDot); // 0x3987F0
	bool FindWayTo(CPedSeek *seek); // 0x398C28
	bool ProcessNew(CPedSeek *seek); // 0x398D68
	bool RemoveLoops(CPedSeek *seek); // 0x398DF0
	bool ProcessTargets(CPedSeek *seek); // 0x398F30
	void SetFromAndNext(CSeekTarget *from); // 0x398FA0
	void PassTo(CPedSeek *seek); // 0x399268
	CVector GetSide(); // 0x3991E0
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
