// The foam strip behind a boat or an amphibious car, new in VCS; all names ours. 0x177888..0x1780FF, two of them per
// vehicle (CVehicle 0x170, 0x174)
#pragma once
#include "vector.h"
#include "render.h"
enum { NUM_WAKE_VERTICES = 32 };
class CWaterWake {
public: // size 0x760 ok
	struct Point { // size 0x20
		CVector speed;
		uint8 alpha; // 0x10
		uint8 active; // 0x11
	};
	cVertex3D m_vertices[NUM_WAKE_VERTICES]; // a strip: the even ones on one side, the odd ones on the other
	Point m_points[NUM_WAKE_VERTICES]; // 0x300
	int32 m_first;  // 0x700, goes down by two for every pair
	uint16 m_indices[NUM_WAKE_VERTICES + 6]; // 0x704
	CVector m_lastSpeed; // 0x750

	CWaterWake();  // 0x1778A8, a function of its own
	void Init();  // 0x177900
	void AddPoint(CVector pos, CVector speed1, CVector speed2); // 0x177AC8
	void Update();  // 0x177C98
	void Render();  // 0x178038
};
