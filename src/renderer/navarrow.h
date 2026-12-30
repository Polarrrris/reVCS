// cNavArrow: the arrow above the player that points to a place, new in LCS
#pragma once
#include "vector.h"
class cNavArrow {
public:
	static bool mDraw; // 0x486118
	static bool mOnGround; // 0x48611C, name ours: a cylinder at the target instead of the arrow, new in VCS
	static void Initialise();
	// mangled name changed: the fourth parameter is new, the callers set it
	static void SetTarget(float x, float y, float z, bool onGround = false);
	static void ClearTarget();
	static void AddToScene();
};
