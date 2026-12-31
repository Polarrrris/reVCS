// The wakes of boats and amphibious cars (0x359BC0..0x35ABD8; in LCS in WaterLevel.cpp). A file of its own in VCS;
// name of the file ours
#include "formats.h"
#include "waterlevel.h"
#include "camera.h"
#include "render.h"
#include "timer.h"
#include "weather.h"
#include "timecycle.h"
#include "general.h"
#include "vehicle.h"
#include "modelinfo.h"
#include "entityext.h"
#include "modelids.h"

extern "C" void *memset(void *, int, size_t);
extern RslPixelData *gpWaterWakePixelData;
void PruneWakeTrail(CWakeTrail *trail); // 0x35AE48, a method of CWakeTrail or CBoat

// a method of CWakeTrail in the original, by the addresses
static inline CVector2D &
WakePoint(CWakeTrail *trail, int32 n)
{
	return trail->points[n];
}

float aAlphaFade[4] = { 0.0f, 1.0f, 1.0f, 0.0f }; // across the wake
float gWakeTextureU = 0.0f, gWakeTextureV = 0.0f;
#define NUM_WAKE_STRIPS 3
#define WAKE_Z_OFFSET 6.0755f // the level of the sea and a little more

float CBoat::MIN_WAKE_INTERVAL = 2.0f;
float CBoat::WAKE_LIFETIME = 150.0f;

CVehicle *CBoat::apNodeWakeGeneratingBoats[4];

void
CWaterLevel::UpdateWakes(float wind, float fAngle)
{
	if (!CTimer::m_UserPause && !CTimer::m_CodePause) {
		gWakeTextureU -= wind + Sin(fAngle) * 0.0003f;
		gWakeTextureV += wind + Cos(fAngle * 0.7f) * 0.0003f;
	}
	if (gWakeTextureU <= 0.0f)
		gWakeTextureU = 1.0f;
	if (gWakeTextureV >= 1.0f)
		gWakeTextureV = 0.0f;

	for (int32 i = 0; i < 4 && CBoat::apNodeWakeGeneratingBoats[i]; i++)
		PruneWakeTrail(CBoat::apNodeWakeGeneratingBoats[i]->m_pWakeTrail);
}

void
CWaterLevel::RenderBoatWakes()
{
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterWakePixelData);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);

	CBoat::FillBoatList();

	float fWakeLifeTimeMult = 0.01f / CBoat::WAKE_LIFETIME;

	int16 idx = 0;
	while (idx < 4 && CBoat::apNodeWakeGeneratingBoats[idx]) {
		CVehicle *pBoat = CBoat::apNodeWakeGeneratingBoats[idx];
		CWakeTrail *trail = pBoat->m_pWakeTrail;

		CVector2D vecDistA, vecDistB, vecAA, vecAB, vecBA, vecBB;
		vecDistA = CVector2D(pBoat->GetForward());
		float fSize = pBoat->GetColModel()->boundingBox.max.x * 0.65f;
		if (pBoat->GetModelIndex() == MI_SKIMMER)
			fSize *= 0.4f;

		float fSizeA = fSize;
		float fAlphaA = 255.0f;
		if (pBoat->GetModelIndex() == MI_JETSKI)
			fSizeA = fSize * 2.0f;
		float fAlphaB;
		float fSizeB;
		CVuVector heights; // of the last points across the wake
		memset(&heights, 0, sizeof(heights));

		for (int16 wake = 1; wake < trail->numPoints || wake == 1; wake++) {
			bool bRender = true;

			float lifeTime = trail->lifeTime[wake];
			fSizeB = fSize + (CBoat::WAKE_LIFETIME - lifeTime) * 3.8f / CBoat::WAKE_LIFETIME -
				fWakeLifeTimeMult * Max(0.0f, CBoat::WAKE_LIFETIME - lifeTime);
			fSizeB /= CBoat::MIN_WAKE_INTERVAL;
			if (fSizeB < 0.0f)
				fSizeB = 1.0f;

			if (wake == trail->numPoints - 1)
				fAlphaB = 0.0f;
			else {
				fAlphaB = 500.0f - (CBoat::WAKE_LIFETIME - trail->lifeTime[wake]) * 600.0f / CBoat::WAKE_LIFETIME;
				fAlphaB = MaxF(MinF(fAlphaB, 140.0f), 0.0f);
			}

			vecDistB.x = WakePoint(trail, wake - 1).x - WakePoint(trail, wake).x;
			vecDistB.y = WakePoint(trail, wake - 1).y - WakePoint(trail, wake).y;
			float fDistSqr = vecDistB.x * vecDistB.x + vecDistB.y * vecDistB.y;
			if (fDistSqr > SQR(3.0f)) {
				float fDist = Sqrt(fDistSqr);
				float fNorm = 1.0f / fDist;
				vecDistB = fNorm * vecDistB;
				if (fDist > 13.0f)
					bRender = false;
			}

			if (wake == 1) {
				// the first segment starts at the boat; its sides are exchanged when the boat goes backwards
				CVector2D vecDir = WakePoint(trail, 1) - CVector2D(pBoat->GetPosition());
				float fDiff = atan2f(vecDir.x, -vecDir.y);
				fDiff = CGeneral::LimitRadianAngle(fDiff - Atan2(-pBoat->fx, pBoat->fy));
				if (fDiff >= -HALFPI && fDiff <= HALFPI) {
					vecAA.x = pBoat->GetPosition().x - fSizeA * vecDistA.y;
					vecAA.y = pBoat->GetPosition().y + fSizeA * vecDistA.x;
					vecAB.x = pBoat->GetPosition().x + fSizeA * vecDistA.y;
					vecAB.y = pBoat->GetPosition().y - fSizeA * vecDistA.x;
				} else {
					vecAB.x = pBoat->GetPosition().x - fSizeA * vecDistA.y;
					vecAB.y = pBoat->GetPosition().y + fSizeA * vecDistA.x;
					vecAA.x = pBoat->GetPosition().x + fSizeA * vecDistA.y;
					vecAA.y = pBoat->GetPosition().y - fSizeA * vecDistA.x;
				}
			} else {
				vecAA.x = WakePoint(trail, wake - 1).x - fSizeA * vecDistA.y;
				vecAA.y = WakePoint(trail, wake - 1).y + fSizeA * vecDistA.x;
				vecAB.x = WakePoint(trail, wake - 1).x + fSizeA * vecDistA.y;
				vecAB.y = WakePoint(trail, wake - 1).y - fSizeA * vecDistA.x;
			}
			vecBA.x = WakePoint(trail, wake).x + fSizeB * vecDistB.y;
			vecBA.y = WakePoint(trail, wake).y - fSizeB * vecDistB.x;
			vecBB.x = WakePoint(trail, wake).x - fSizeB * vecDistB.y;
			vecBB.y = WakePoint(trail, wake).y + fSizeB * vecDistB.x;

			if (bRender) {
				if (wake == 1 && trail->numPoints < 4) {
					float fAlpha =
						MaxF(MinOp(trail->lifeTime[1] / (CBoat::WAKE_LIFETIME * 0.2f) * fAlphaA, 255.0f), 0.0f);
					RenderWakeSegment(vecAA, vecAB, vecBA, vecBB, fSizeA, fSizeB, fAlpha, fAlphaB, heights);
				} else
					RenderWakeSegment(vecAA, vecAB, vecBA, vecBB, fSizeA, fSizeB, fAlphaA, fAlphaB, heights);
			}

			vecDistA = vecDistB;
			fSizeA = fSizeB;
			fAlphaA = fAlphaB;
		}
		idx++;
	}
	RenderAndEmptyRenderBuffer(false);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)1);
}

// One segment: three quads side by side. heights: in the heights of the near points (0 for the first segment), out
// those of the far ones
void
CWaterLevel::RenderWakeSegment(CVector2D &vecA, CVector2D &vecB, CVector2D &vecC, CVector2D &vecD, float &fSizeA,
	float &fSizeB, float &fAlphaA, float &fAlphaB, CVuVector &heights)
{
	CVector2D PosA, PosB, PosC, PosD;
	bool bFirst = heights.x == 0.0f;
	float farHeights[4];
	memset(farHeights, 0, sizeof(farHeights));

	float fWakeZ = CWeather::WindClipped * 0.2f;
	int32 red = MaxF(0.0f, MinF(255.0f, pTimeCycle->m_fCurrentWaterRed + 64.0f));
	int32 green = MaxF(0.0f, MinF(255.0f, pTimeCycle->m_fCurrentWaterGreen + 64.0f));
	int32 blue = MaxF(0.0f, MinF(255.0f, pTimeCycle->m_fCurrentWaterBlue + 64.0f));
	float fDistSqr = (CVector(vecA.x, vecA.y, 0.0f) - TheCamera.GetPosition()).MagnitudeSqr();
	float fFade = 1.0f;
	if (fDistSqr > 4800.0f && fDistSqr < 6400.0f)
		fFade = MinF(MaxF(1.0f - (fDistSqr - 4800.0f) / 1472.0f, 0.0f), 1.0f);
	else if (fDistSqr >= 6400.0f)
		fFade = 0.0f;

	for (int32 i = 0; i < NUM_WAKE_STRIPS; i++) {
		if (TempBufferIndicesStored >= 1018 || TempBufferVerticesStored >= 508)
			RenderAndEmptyRenderBuffer(false);

		TempVertexBuffer[TempBufferVerticesStored + 0].SetRGBA(red, green, blue, fFade * fAlphaA * aAlphaFade[i]);
		TempVertexBuffer[TempBufferVerticesStored + 1].SetRGBA(red, green, blue, fFade * fAlphaA * aAlphaFade[i + 1]);
		TempVertexBuffer[TempBufferVerticesStored + 2].SetRGBA(red, green, blue, fFade * fAlphaB * aAlphaFade[i + 1]);
		TempVertexBuffer[TempBufferVerticesStored + 3].SetRGBA(red, green, blue, fFade * fAlphaB * aAlphaFade[i]);

		float fStep0 = i / 3.0f;
		float fStep1 = (i + 1) / 3.0f;
		PosA.x = (1.0f - fStep0) * vecA.x + fStep0 * vecB.x;
		PosA.y = (1.0f - fStep0) * vecA.y + fStep0 * vecB.y;
		PosB.x = (1.0f - fStep1) * vecA.x + fStep1 * vecB.x;
		PosB.y = (1.0f - fStep1) * vecA.y + fStep1 * vecB.y;
		PosC.x = (1.0f - fStep1) * vecD.x + fStep1 * vecC.x;
		PosC.y = (1.0f - fStep1) * vecD.y + fStep1 * vecC.y;
		PosD.x = (1.0f - fStep0) * vecD.x + fStep0 * vecC.x;
		PosD.y = (1.0f - fStep0) * vecD.y + fStep0 * vecC.y;

		float uA = PosA.x / 4.0f + gWakeTextureU, vA = PosA.y / 4.0f + gWakeTextureV;
		float uB = PosB.x / 4.0f + gWakeTextureU, vB = PosB.y / 4.0f + gWakeTextureV;
		float uC = PosC.x / 4.0f + gWakeTextureU, vC = PosC.y / 4.0f + gWakeTextureV;
		float uD = PosD.x / 4.0f + gWakeTextureU, vD = PosD.y / 4.0f + gWakeTextureV;
		float fMinU = floorf(MinF(MinF(MinF(uD, uC), uB), uA));
		float fMinV = floorf(MinF(MinF(MinF(vD, vC), vB), vA));
		TempVertexBuffer[TempBufferVerticesStored + 0].SetU(uA - fMinU);
		TempVertexBuffer[TempBufferVerticesStored + 0].SetV(vA - fMinV);
		TempVertexBuffer[TempBufferVerticesStored + 1].SetU(uB - fMinU);
		TempVertexBuffer[TempBufferVerticesStored + 1].SetV(vB - fMinV);
		TempVertexBuffer[TempBufferVerticesStored + 2].SetU(uC - fMinU);
		TempVertexBuffer[TempBufferVerticesStored + 2].SetV(vC - fMinV);
		TempVertexBuffer[TempBufferVerticesStored + 3].SetU(uD - fMinU);
		TempVertexBuffer[TempBufferVerticesStored + 3].SetV(vD - fMinV);

		float fHeight = bFirst ? mspSurface->GetHeight(PosA.x, PosA.y) + fWakeZ : (&heights.x)[i];
		TempVertexBuffer[TempBufferVerticesStored + 0].SetPos(PosA.x, PosA.y, fHeight + WAKE_Z_OFFSET);
		fHeight = bFirst ? mspSurface->GetHeight(PosB.x, PosB.y) + fWakeZ : (&heights.x)[i + 1];
		TempVertexBuffer[TempBufferVerticesStored + 1].SetPos(PosB.x, PosB.y, fHeight + WAKE_Z_OFFSET);
		farHeights[i + 1] = mspSurface->GetHeight(PosC.x, PosC.y) + fWakeZ;
		TempVertexBuffer[TempBufferVerticesStored + 2].SetPos(PosC.x, PosC.y, farHeights[i + 1] + WAKE_Z_OFFSET);
		if (i == 0)
			farHeights[0] = mspSurface->GetHeight(PosD.x, PosD.y) + fWakeZ;
		TempVertexBuffer[TempBufferVerticesStored + 3].SetPos(PosD.x, PosD.y, farHeights[i] + WAKE_Z_OFFSET);

		uint16 first = TempBufferVerticesStored;
		TempBufferRenderIndexList[TempBufferIndicesStored + 0] = first;
		TempBufferRenderIndexList[TempBufferIndicesStored + 1] = first + 2;
		TempBufferRenderIndexList[TempBufferIndicesStored + 2] = first + 1;
		TempBufferRenderIndexList[TempBufferIndicesStored + 3] = first;
		TempBufferRenderIndexList[TempBufferIndicesStored + 4] = first + 3;
		TempBufferRenderIndexList[TempBufferIndicesStored + 5] = first + 2;
		TempBufferVerticesStored += 4;
		TempBufferIndicesStored += 6;
	}
	heights.x = farHeights[0];
	heights.y = farHeights[1];
	heights.z = farHeights[2];
	heights.w = farHeights[3];
}

void
CBoat::FillBoatList()
{
	int16 frameId;
	for (frameId = 0; frameId < 4; frameId++)
		apNodeWakeGeneratingBoats[frameId] = 0;
	frameId = 0;
	float camPosX = TheCamera.GetPosition().x;
	float camPosY = TheCamera.GetPosition().y;
	float camFwdX = TheCamera.GetForward().x;
	float camFwdY = TheCamera.GetForward().y;
	float camDist = Sqrt(SQR(camFwdX) + SQR(camFwdY));
	if (camDist > 0.0f) {
		camFwdX /= camDist;
		camFwdY /= camDist;
	}
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 i = pool->GetSize();
	while (i--) {
		CVehicle *boat = pool->GetSlot(i);
		if (boat && boat->m_pWakeTrail && boat->m_pWakeTrail->numPoints != 0) {
			float dx = boat->GetPosition().x - camPosX;
			float dy = boat->GetPosition().y - camPosY;
			float distToCam = camFwdX * dx + camFwdY * dy;
			if (distToCam > 100.0f || distToCam < -15.0f)
				continue;
			float distSq = SQR(dx) + SQR(dy);
			if (distSq > SQR(100.0f))
				continue;
			if (frameId < 4) {
				apNodeWakeGeneratingBoats[frameId] = boat;
				frameId++;
			} else {
				float nearest = 999999.9f;
				int16 frameId2 = -1;
				for (int16 j = 0; j < 4; j++) {
					float ddx = apNodeWakeGeneratingBoats[j]->GetPosition().x - camPosX;
					float ddy = apNodeWakeGeneratingBoats[j]->GetPosition().y - camPosY;
					float tmpDistSq = SQR(ddx) + SQR(ddy);
					if (tmpDistSq < nearest) {
						nearest = tmpDistSq;
						frameId2 = j;
					}
				}
				if (frameId2 != -1 && (distSq < nearest || boat->GetStatus() == STATUS_PLAYER))
					apNodeWakeGeneratingBoats[frameId2] = boat;
			}
		}
	}
}

void
PruneWakeTrail(CWakeTrail *trail) // of CBoat in LCS
{
	for (uint16 i = 0; i < 32; i++) {
		if (trail->lifeTime[i] > 0.0f) {
			if (trail->lifeTime[i] > CTimer::GetTimeStep()) {
				trail->lifeTime[i] -= CTimer::GetTimeStep();
				continue;
			}
			trail->lifeTime[i] = 0.0f;
		}
		trail->numPoints = i;
		return;
	}
}

void
CWakeTrail::AddPoint(CVehicle *vehicle)
{
	float minInterval = SQR(CBoat::MIN_WAKE_INTERVAL);
	if (vehicle->CEntity::GetModelIndex() == MI_6ATV)
		minInterval *= 0.125f;
	if (lifeTime[0] <= 0.0f) {
		points[0].x = vehicle->GetPosition().x;
		points[0].y = vehicle->GetPosition().y;
		lifeTime[0] = CBoat::WAKE_LIFETIME;
		numPoints = 1;
	} else if (SQR(vehicle->GetPosition().x - points[0].x) + SQR(vehicle->GetPosition().y - points[0].y) >
		minInterval) {
		uint16 i;
		if (vehicle->GetStatus() == STATUS_PLAYER) {
			int32 n = numPoints, max = 31;
			i = n < max ? n : max;
		} else if (vehicle->VehicleCreatedBy == MISSION_VEHICLE) {
			int32 n = numPoints, max = 20;
			i = n < max ? n : max;
		} else {
			int32 n = numPoints, max = 15;
			i = n < max ? n : max;
		}
		for (; i != 0; i--) {
			points[i] = points[i - 1];
			lifeTime[i] = lifeTime[i - 1];
		}
		points[0].x = vehicle->GetPosition().x;
		points[0].y = vehicle->GetPosition().y;
		lifeTime[0] = CBoat::WAKE_LIFETIME;
		if (numPoints < 32)
			numPoints++;
	}
}
