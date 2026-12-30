// CamSpline.cpp: position on the splines of the cutscene cameras (in the original in front of the code of Cam.cpp)
#include "camera.h"
#include "debug.h"

#define MS(t) (uint32)((t) * 1000.0f)

const CVector &
EntityPos(CEntity *entity)
{
	return entity->GetPosition();
}

void
FindSplinePathPositionVector(CVector *out, float *spline, uint32 time, uint32 &marker)
{
	// marker is at time
	uint32 numFrames = spline[0];
	bool canAdvance = true;
	if ((marker - 1) / 10 > numFrames) {
		canAdvance = false;
		marker = 10 * (numFrames - 1) + 1;
	}
	uint32 timeDelta = MS(spline[marker] - spline[marker - 10]);
	uint32 endTime = MS(spline[10 * (numFrames - 1) + 1]);
	if (time < endTime) {
		// skips short pieces
		while (timeDelta <= 75 && canAdvance == true) {
			marker += 10;
			if ((marker - 1) / 10 > numFrames) {
				canAdvance = false;
				marker = 10 * (numFrames - 1) + 1;
			}
			timeDelta = MS(spline[marker] - spline[marker - 10]);
		}
	}

	if ((marker - 1) / 10 > numFrames) {
		// here was a debug message
	}

	if (timeDelta <= 0.0f)
		timeDelta = 0;
	uint32 startTime = MS(spline[marker - 10]);
	float a = ((float)time - (float)startTime) / (float)timeDelta;
	if (a > 1.0f)
		a = 1.0f;
	if (a < 0.0f)
		a = 0.0f;
	if (time > endTime)
		a = 1.0f;
	float b = 1.0f - a;
	bool linear = false;
	float b2 = b * b;
	float b3 = b2 * b;
	CVector p1, p2;
	p1.x = spline[marker - 3];
	p1.y = spline[marker - 2];
	p1.z = spline[marker - 1];
	p2.x = spline[marker + 4];
	p2.y = spline[marker + 5];
	p2.z = spline[marker + 6];
	if (p1.x == spline[marker - 9] && p1.y == spline[marker - 8] && p1.z == spline[marker - 7]) // new in LCS
		linear = true;
	if (!linear) {
		float threeA = 3.0f * a;
		float threeB2 = 3.0f * b2;
		out->x = b3 * spline[marker - 9] + a * threeB2 * p1.x + a * threeA * p2.x * b + a * a * a * spline[marker + 1];
		out->y = b3 * spline[marker - 8] + a * threeB2 * p1.y + a * threeA * p2.y * b + a * a * a * spline[marker + 2];
		out->z = b3 * spline[marker - 7] + a * threeB2 * p1.z + a * threeA * p2.z * b + a * a * a * spline[marker + 3];
	} else {
		out->x = spline[marker - 9] + a * (spline[marker + 1] - spline[marker - 9]);
		out->y = spline[marker - 8] + a * (spline[marker + 2] - spline[marker - 8]);
		out->z = spline[marker - 7] + a * (spline[marker + 3] - spline[marker - 7]);
	}
	*out += TheCamera.m_vecCutSceneOffset;
}

void
FindSplinePathPositionFloat(float *out, float *spline, uint32 time, uint32 &marker)
{
	uint32 numFrames = spline[0];
	bool canAdvance = true;
	if ((marker - 1) / 4 > numFrames) {
		canAdvance = false;
		marker = 4 * (numFrames - 1) + 1;
	}
	float duration = (spline[marker] - spline[marker - 4]) * 1000.0f;
	uint32 timeDelta = duration;
	if (timeDelta == 0)
		timeDelta = -floorf(-duration); // round up
	uint32 endTime = MS(spline[4 * (numFrames - 1) + 1]);
	if (time < endTime) {
		while (timeDelta <= 75 && canAdvance == true) {
			marker += 4;
			if ((marker - 1) / 4 > numFrames) {
				canAdvance = false;
				marker = 4 * (numFrames - 1) + 1;
			}
			timeDelta = MS(spline[marker] - spline[marker - 4]);
		}
	}
	uint32 startTime = MS(spline[marker - 4]);
	float a = ((float)time - (float)startTime) / (float)timeDelta;
	if (a > 1.0f)
		a = 1.0f;
	if (a < 0.0f)
		a = 0.0f;
	if (time > endTime)
		a = 1.0f;
	float b = 1.0f - a;
	float b3 = b * b * b;
	float b2 = b * b;
	bool linear = false;
	float p1 = spline[marker - 1];
	float p2 = spline[marker + 2];
	if (p1 == spline[marker - 3]) // new in LCS
		linear = true;
	if (!linear) {
		b2 *= 3.0f;
		*out = b3 * spline[marker - 3] + a * b2 * p1 + 3.0f * a * a * p2 * b + a * a * a * spline[marker + 1];
	} else
		*out = spline[marker - 3] + a * (spline[marker + 1] - spline[marker - 3]);
}
