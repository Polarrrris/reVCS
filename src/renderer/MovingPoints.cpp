// 0x19b920, called by the search for a way of the peds (0x399038). Names ours
#include "vector.h"

// Two points move with constant speed. True if they come closer than `radius` at the moment when they are level in x,
// or else in y; then the moment, and the place of the second point at that moment
int32
WillPointsMeet(const CVector &pos1, const CVector &speed1, const CVector &pos2, const CVector &speed2, bool b2D,
	float *time, CVector *place, float radius, float maxTime)
{
	float distX = pos1.x - pos2.x;
	float distY = pos1.y - pos2.y;
	float speedX = speed2.x - speed1.x;
	float speedY = speed2.y - speed1.y;
	if (speedX != 0.0f) {
		float t = distX / speedX;
		if (t < 0.0f || t > maxTime)
			return false;
		if (b2D) {
			CVector2D point1 = pos1 + speed1 * t;
			CVector2D point2 = pos2 + speed2 * t;
			if ((point1 - point2).MagnitudeSqr() < radius * radius) {
				place->x = point2.x;
				place->y = point2.y;
				place->z = 0.0f;
				*time = t;
				return true;
			}
		} else {
			CVector point1 = pos1 + speed1 * t;
			*place = pos2 + speed2 * t;
			if ((point1 - *place).MagnitudeSqr() < radius * radius) {
				*time = t;
				return true;
			}
		}
	}
	if (speedY != 0.0f) {
		float t = distY / speedY;
		if (t < 0.0f || t > maxTime)
			return false;
		if (b2D) {
			CVector2D point1 = pos1 + speed1 * t;
			CVector2D point2 = pos2 + speed2 * t;
			if ((point1 - point2).MagnitudeSqr() < radius * radius) {
				place->x = point2.x;
				place->y = point2.y;
				place->z = 0.0f;
				*time = t;
				return true;
			}
		} else {
			CVector point1 = pos1 + speed1 * t;
			*place = pos2 + speed2 * t;
			if ((point1 - *place).MagnitudeSqr() < radius * radius) {
				*time = t;
				return true;
			}
		}
	}
	return false;
}
