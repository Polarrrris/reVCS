// CCurves
#pragma once
#include "vector.h"
class CCurves {
public:
	// VCS drives along a spline through four points of the route instead (names ours, the functions belong to
	// Curves.cpp) 0x3181D0, 0 to 1
	static float FindSplineProgress(
		const CVector &p0, const CVector &p1, const CVector &p2, const CVector &p3, const CVector &pos);
	// 0x318528
	static float CalcSplineLength(const CVector &p0, const CVector &p1, const CVector &p2, const CVector &p3);
	// 0x318870
	static void CalcSplinePoint(const CVector &p0, const CVector &p1, const CVector &p2, const CVector &p3,
		const CVector &dir1, const CVector &dir2, float between, float length, int32 timeOnCurve, CVector *outPos,
		CVector *outSpeed);
};
