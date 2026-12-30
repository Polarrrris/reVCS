// How a ped walks around another ped, a vehicle or an object, new in VCS (0x17C700 to 0x17DEFC); all names ours.
// CPed::Seek makes one for each frame
#pragma once
#include "vector.h"
class CPed;
struct tPlayerTarget;

struct sObstacleWay { // size 0x50 ok, the straight way between two points
	bool m_bValid;  // 0x0
	CVector m_to;  // 0x10
	CVector m_dir;  // 0x20
	CVector m_vec;  // 0x30, not normalised
	float m_length;  // 0x40
	float m_length2D; // 0x44
	int32 m_unk48;  // 0x48, handed to CSeekTarget::AdjustHeight
	const CVector &GetDir() const { return m_dir; }
	sObstacleWay(); // 0x17DEC0
	void Set(const CVector &to, const CVector &from); // 0x17CA38
	void SetToGround(const CVector &to, const CVector &from); // 0x17C9B8
};
struct sObstacleBody { // size 0x50 ok
	bool m_bValid;  // 0x0
	tPlayerTarget *m_target; // 0x4
	CVector m_pos;  // 0x10, z: of the feet
	CVector m_centre; // 0x20
	CVector m_offset; // 0x30, centre of the box in the space of the entity
	float m_radius;  // 0x40
	tPlayerTarget *GetTarget() const { return m_target; }
	float GetRadius() const { return m_radius; }
	const CVector &GetCentre() const { return m_centre; }
	sObstacleBody(); // 0x17DEB0
	void Set(tPlayerTarget *target); // 0x17C840
};
struct sObstacleMeeting { // size 0x70 ok
	bool m_bValid;  // 0x0
	float m_time;  // 0x4
	sObstacleWay m_way; // 0x10, from the ped to the place of the obstacle at that time
	float m_cosAngle; // 0x60, between that way and the way of the ped
	float m_distance; // 0x64, along the way of the ped
	sObstacleMeeting(); // 0x17DED0
	void Set(float time, const sObstacleBody *obstacle, const sObstacleBody *own, const sObstacleWay *way); // 0x17CB40
};
CVector &NormaliseWithLength(CVector *vec, float *length); // 0x17C770
class CObstacleAvoider {
public: // size 0x190 ok
	CPed *m_ped; // 0x0
	CVector m_target; // 0x10
	sObstacleBody m_own; // 0x20
	sObstacleBody m_obstacle; // 0x70
	sObstacleMeeting m_meeting; // 0xC0
	sObstacleWay m_way; // 0x130
	union {
		uint32 m_flags; // 0x180
		struct {
			uint32 bOwnFound : 1;
			uint32 bWayFound : 1;
		};
	};
	CObstacleAvoider(CPed *ped, const CVector &target); // 0x17C700
	void UpdateWay(); // 0x17C7F8
	void FindOwn(); // 0x17CC68
	bool GoAroundCorner(CVector *point, const CVector &side, float sign, float distance) const; // 0x17CD50
	bool FindPoint(CVector *point, bool testWorld, bool testCorners) const; // 0x17D310
	bool Process(bool force); // 0x17D8A8
	CVector GetPoint(bool search); // 0x17DE38
};
