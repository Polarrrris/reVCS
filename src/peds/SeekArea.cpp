// SeekArea.cpp: where a ped may walk. New in VCS, file name ours; 0x19B718, after the TAnim helpers
#include "ped.h"

// Shortens the way from `from` to `to` so that it ends at the border of the area, name ours
CVector
ClampToArea(const CVector &from, const CVector &to, const CVector2D &min, const CVector2D &max)
{
	CVector pos = to;
	CVector dir = to - from;
	float recipLength = 1.0f / dir.Magnitude();
	float part;
	bool outside = false;
	float dirY = dir.y * recipLength;
	if(pos.y > max.y){
		outside = true;
		part = 1.0f - (pos.y - max.y) / dirY * recipLength;
	}else if(pos.y < min.y){
		outside = true;
		part = 1.0f - (pos.y - min.y) / dirY * recipLength;
	}
	if(outside){
		dir *= part;
		pos = from + dir;
	}
	outside = false;
	float dirX = dir.x * recipLength;
	if(pos.x > max.x){
		outside = true;
		part = 1.0f - (pos.x - max.x) / dirX * recipLength;
	}else if(pos.x < min.x){
		outside = true;
		part = 1.0f - (pos.x - min.x) / dirX * recipLength;
	}
	if(outside){
		dir *= part;
		pos = from + dir;
	}
	return pos;
}
