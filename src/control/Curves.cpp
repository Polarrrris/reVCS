// Curves.cpp: VCS has only the splines of the auto pilot (Catmull-Rom through four points of the route);
// CalcSpeedScaleFactor and CalcCurvePoint are gone
#include "curves.h"

// 3181d0
float
CCurves::FindSplineProgress(
	const CVector &p0, const CVector &p1, const CVector &p2, const CVector &p3, const CVector &pos)
{
	float progress = 0.0f;
	CVector a = 2.0f * p1;
	CVector b = p2 + -p0;
	CVector c = 2.0f * p0 + -5.0f * p1 + 4.0f * p2 - p3;
	CVector d = -p0 + 3.0f * p1 + -3.0f * p2 + p3;
	CVector point;
	CVector start = p1; // not used
	float nearest = 9999999.0f;
	float t = 0.05f;

	for (uint32 i = 0; i < 20; i++) {
		point = a + t * b + t * t * c + t * t * t * d;
		point *= 0.5f;
		float dist = (point - pos).MagnitudeSqr();
		if (dist < nearest) {
			nearest = dist;
			progress = t;
		}
		t += 0.05f;
	}
	progress = Min(1.0f, progress);
	return progress;
}

// 318528
float
CCurves::CalcSplineLength(const CVector &p0, const CVector &p1, const CVector &p2, const CVector &p3)
{
	CVector a = 2.0f * p1;
	CVector b = p2 + -p0;
	CVector c = 2.0f * p0 + -5.0f * p1 + 4.0f * p2 - p3;
	CVector d = -p0 + 3.0f * p1 + -3.0f * p2 + p3;
	CVector point;
	CVector last = p1;
	float length = 0.0f;
	float t = 0.05f;

	for (uint32 i = 0; i < 20; i++) {
		point = a + t * b + t * t * c + t * t * t * d;
		point *= 0.5f;
		length += (point - last).Magnitude();
		last = point;
		t += 0.05f;
	}
	return length;
}

// 318870
void
CCurves::CalcSplinePoint(const CVector &p0, const CVector &p1, const CVector &p2, const CVector &p3,
	const CVector &dir1, const CVector &dir2, float between, float length, int32 timeOnCurve, CVector *outPos,
	CVector *outSpeed)
{
	{
		float t2 = between * between;
		float t3 = t2 * between;
		CVector pos = 2.0f * p1 + between * (p2 + -p0) + t2 * (2.0f * p0 + -5.0f * p1 + 4.0f * p2 + -p3) +
			t3 * (3.0f * p1 + -p0 + -3.0f * p2 + p3);
		pos *= 0.5f;
		*outPos = pos;
	}

	float time = timeOnCurve;
	float timeLeft = (1.0f - between) * time * 0.001f;
	float speed;
	if (timeLeft > 0.0f && time > 0.0f)
		speed = (1.0f - between) * length / timeLeft;
	else
		speed = 1.0f;

	CVector dir = (1.0f - between) * dir1 + between * dir2;
	dir.Normalise();
	*outSpeed = speed * dir;
}
