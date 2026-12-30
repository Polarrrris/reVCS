// The fight indicator, new in VCS (0x122FC0 to 0x123238); nothing calls it, and the function that draws one shape is empty. Names ours
#include "types.h"
#include "vector.h"
struct RslRGBA;

void DrawFightShape(float x, int32 shape, float y, float w, float h, const RslRGBA *colour)
{
}

// Goes along the line in steps of two radii; the points are not used
void DrawFightLine(const CVector2D &from, const CVector2D &to, float radius, const RslRGBA *colour)
{
	CVector2D dir = to - from;
	float lengthSqr = dir.MagnitudeSqr();
	float length = sqrtf(lengthSqr);
	int32 num = length / (2.0f * radius);
	if(lengthSqr <= 0.0f)
		dir.x = 1.0f;
	else
		dir *= 1.0f / length;
	CVector2D pos = from;
	for(int32 i = 0; i < num; i++){
		CVector2D centre = pos + dir;
		pos += dir * 2.0f;
	}
}

void DrawFightMove(uint16 move, float x, float y, float w, float h, const RslRGBA *colour)
{
	switch(move){
	case 4: {
		CVector2D from(x, y), to(x, y + w);
		DrawFightLine(from, to, 1.0f, colour);
		DrawFightShape(x, 1, y, w, h, colour);
		break;
	}
	case 0:
		DrawFightShape(x, 1, y, w, h, colour);
		break;
	case 1:
		DrawFightShape(x, 3, y, w, h, colour);
		break;
	case 2:
		DrawFightShape(x, 5, y, w, h, colour);
		break;
	case 3:
		DrawFightShape(x, 7, y, w, h, colour);
		break;
	case 7: {
		DrawFightShape(x, 5, y, w, h, colour);
		CVector2D from(x + h, y), to(x + h, y + w);
		DrawFightLine(from, to, 1.0f, colour);
		break;
	}
	}
}
