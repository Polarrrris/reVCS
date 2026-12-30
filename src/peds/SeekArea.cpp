// SeekArea.cpp: where a ped may walk. New in VCS, file name ours; 0x19B718, after the TAnim helpers
#include "ped.h"

// Shortens the way from `from` to `to` so that it ends at the border of the area, name ours
CVector
ClampToArea(const CVector &from, const CVector &to, const CVector2D &min, const CVector2D &max)
{
	CVector pos = to;
	CVector dir = to - from;
	float recipLength = 1.0f / dir.Magnitude();
	//! MAYBE: one variable for all four sides, needed for the match
	float part, distance;
	bool outside = false;
	float dirComponent = dir.y * recipLength;
	if (pos.y > max.y) {
		outside = true;
		distance = (pos.y - max.y) / dirComponent;
		part = 1.0f - distance * recipLength;
	} else if (pos.y < min.y) {
		outside = true;
		distance = (pos.y - min.y) / dirComponent;
		part = 1.0f - distance * recipLength;
	}
	if (outside) {
		dir *= part;
		pos = from + dir;
	}
	outside = false;
	dirComponent = dir.x * recipLength;
	if (pos.x > max.x) {
		outside = true;
		distance = (pos.x - max.x) / dirComponent;
		part = 1.0f - distance * recipLength;
	} else if (pos.x < min.x) {
		outside = true;
		distance = (pos.x - min.x) / dirComponent;
		part = 1.0f - distance * recipLength;
	}
	if (outside) {
		dir *= part;
		pos = from + dir;
	}
	return pos;
}
