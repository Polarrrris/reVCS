// Dollar bills that fly away and lie on the ground for a while (new in VCS, scripts 49F and 4A0). Names ours, except
// that of the texture
#pragma once
#include "matrix.h"
#include "rsl.h"
enum { NUM_FLYING_DOLLARS = 50 };
struct sFlyingDollar { // 0x90 bytes
	bool4 m_bActive; // 0x00
	bool4 m_bFlying; // 0x04, not on the ground yet
	int32 unk_08[2]; // never used
	CMatrix m_matrix; // 0x10
	CVector m_speed; // 0x60
	CVector m_turnSpeed; // 0x70
	int32 m_time;  // 0x80
};
class cFlyingDollars {
public: // size 0x1C40
	sFlyingDollar m_dollars[NUM_FLYING_DOLLARS]; // 0x0000
	int32 m_lifeTime; // 0x1C20
	uint8 m_next;  // 0x1C24
	RslTexture *m_texture; // 0x1C28
	RslRaster *m_raster; // 0x1C2C
	uint16 m_indices[6]; // 0x1C30
	static void Create(); // 0x32F528
	static void Remove(); // 0x32F568
	cFlyingDollars(const char *texture); // 0x32F5A0
	~cFlyingDollars(); // 0x32F6A0
	void Add(int32 n, CVector pos, CVector dir, float spread); // 0x32F738
	void Update(); // 0x32FD78
	void Render(); // 0x330188
};
extern cFlyingDollars *gpFlyingDollars; // 0x488784
