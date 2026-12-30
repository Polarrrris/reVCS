// CPathNode, settled for VCS (stands in ped.h in LCS): CPed holds some of them by value
#pragma once
#include "vector.h"
extern uint8 aSpawnRates[]; // 0x487498: 0, 4, 7, 15; name ours
struct CPathNode { // size 0xA ok
	void SetPosition(CVector pos)
	{
		//! MAYBE: the three copies are needed for the match, no reason seen
		float px = pos.x, py = pos.y, pz = pos.z;
		x = (int16)(px * 8.0f);
		y = (int16)(py * 8.0f);
		if (pz < 0.0f)
			z = (int8)(pz + 100.0f);
		else
			z = (int8)pz;
	}
	// constructor of CPed 0x1ED8D0
	CPathNode()
	{
		bDeadEnd = false;
		bDisabled = false;
		bBetweenLevels = false;
		bUseInRoadBlock = false;
		bWaterPath = false;
		bSelected = false;
		speedLimit = 0;
		spawnRate = 0;
		bUnk08_14 = false;
	}
	int16 x, y;  // 0x0, eighths of a metre
	int8 z;   // 0x4, whole metres; a negative value means 100 less (underground interiors)
	uint8 width;  // 0x5 ok
	int16 firstLink; // 0x6 ok
	// 0x8, one 16-bit word; 0x20 and 0x40 ok, the others by the order of LCS
	uint16 numLinks : 4, bDeadEnd : 1, bDisabled : 1, bBetweenLevels : 1, bUseInRoadBlock : 1;
	// 0x100 and 0x200 ok, the rest by the order of LCS (bOnlySmallBoats is gone)
	uint16 bWaterPath : 1, bSelected : 1, speedLimit : 2, spawnRate : 2, bUnk08_14 : 1, bUnk08_15 : 1;
	uint8 GetSpawnRate() const { return aSpawnRates[spawnRate]; } // name ours
	float GetX() const { return x / 8.0f; }
	float GetY() const { return y / 8.0f; }
	float GetZ() const
	{
		float h = z;
		if (z < 0)
			h -= 100.0f;
		return h;
	}
	bool HasDivider() { return width != 0; }
	float GetDividerWidth() { return width / (2 * 8.0f); }
	CVector GetPosition() const { return CVector(GetX(), GetY(), GetZ()); }
	void GetPosition(CVector &pos) const
	{
		pos.x = GetX();
		pos.y = GetY();
		pos.z = GetZ();
	}
	CVector2D GetPosition2D() const { return CVector2D(GetX(), GetY()); }
	void GetPosition2D(CVector2D &pos) const
	{
		pos.x = GetX();
		pos.y = GetY();
	}
};
