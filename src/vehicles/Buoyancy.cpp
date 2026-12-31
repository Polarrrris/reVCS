// cBuoyancy (0x2d53f0-0x2d6570)
#include "formats.h"
#include "types.h"
#include "buoyancy.h"
#include "vehicle.h"
#include "collision.h"
#include "handling.h"
#include "modelinfo.h"
#include "timer.h"
#include "waterlevel.h"
#include "ped.h"

cBuoyancy mod_Buoyancy;

static float fVolMultiplier = 1.0f;

// 0x488C68, name ours: weight of the straight up vector in the normal of the water
static float fWaterNormalFlatten = 2.0f;

#define NUM_STEPS 2.0f // a member in LCS

// The tail of tBoatHandlingData (0x90 bytes in VCS): handling.h of the vehicles group does not have it yet, see
// notes/shared.md
struct tBoatBuoyancyData {
	float unk_0[16];
	float fVolumeDistribution[3][3]; // 0x40, stern to bow, left to right; tables in this file in LCS
	CVector dimMaxScale;  // 0x70, z is added
	CVector dimMinScale;  // 0x80
};

bool
cBuoyancy::ProcessBuoyancy(CPhysical *phys, float buoyancy, CVector *point, CVector *impulse)
{
	CVector pos = phys->GetPosition();
	if (CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &m_waterlevel, phys->bTouchingWater)) {
		m_matrix = phys->GetMatrix();
		PreCalcSetup(phys, buoyancy);
		SimpleCalcBuoyancy();
		float f = CalcBuoyancyForce(phys, point, impulse);
		if (m_isBoat)
			return true;
		return f != 0.0f;
	}
	return false;
}

void
cBuoyancy::PreCalcSetup(CPhysical *phys, float buoyancy)
{
	CVehicleModelInfo *mi = nil;
	if (phys->IsVehicle())
		mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(phys->GetModelIndex());

	CColModel *colModel = phys->GetColModel();
	// these helicopters take the bounding box of the chopper (261)
	if (phys->GetModelIndex() == MI_SPARROW || phys->GetModelIndex() == MI_SEASPAR ||
		phys->GetModelIndex() == MI_CHOPPER)
		colModel = CModelInfo::GetColModel(261);
	m_dimMin = colModel->boundingBox.min;
	m_dimMax = colModel->boundingBox.max;

	if (mi && mi->m_pHandling->ModelFlags & 0x8000000) {
		m_dimMin.x *= ((tBoatBuoyancyData *)mi->m_pBoatHandling)->dimMinScale.x;
		m_dimMax.x *= ((tBoatBuoyancyData *)mi->m_pBoatHandling)->dimMaxScale.x;
		m_dimMin.y *= ((tBoatBuoyancyData *)mi->m_pBoatHandling)->dimMinScale.y;
		m_dimMax.y *= ((tBoatBuoyancyData *)mi->m_pBoatHandling)->dimMaxScale.y;
		m_dimMin.z += ((tBoatBuoyancyData *)mi->m_pBoatHandling)->dimMinScale.z;
		m_dimMax.z += ((tBoatBuoyancyData *)mi->m_pBoatHandling)->dimMaxScale.z;
	}

	m_step.x = (m_dimMax.x - m_dimMin.x) / NUM_STEPS;
	m_step.y = (m_dimMax.y - m_dimMin.y) / NUM_STEPS;
	m_step.z = (m_dimMax.z - m_dimMin.z) / NUM_STEPS;

	if (m_step.z > m_step.x && m_step.z > m_step.y) {
		m_stepRatio.x = m_step.x / m_step.z;
		m_stepRatio.y = m_step.y / m_step.z;
		m_stepRatio.z = 1.0f;
	} else if (m_step.y > m_step.x && m_step.y > m_step.z) {
		m_stepRatio.x = m_step.x / m_step.y;
		m_stepRatio.y = 1.0f;
		m_stepRatio.z = m_step.z / m_step.y;
	} else {
		m_stepRatio.x = 1.0f;
		m_stepRatio.y = m_step.y / m_step.x;
		m_stepRatio.z = m_step.z / m_step.x;
	}

	m_haveVolume = false;
	m_numPartialVolumes = 1.0f;
	m_volumeUnderWater = 0.0f;
	m_impulsePoint = CVector(0.0f, 0.0f, 0.0f);
	m_position = phys->GetPosition();
	m_positionZ.x = 0.0f;
	m_positionZ.y = 0.0f;
	m_positionZ.z = m_position.z;
	m_buoyancy = buoyancy;
}

bool
cBuoyancy::CalcBuoyancyForce(CPhysical *phys, CVector *point, CVector *impulse)
{
	if (m_haveVolume) {
		*point = Multiply3x3(m_matrix, m_impulsePoint);
		impulse->x = 0.0f;
		impulse->y = 0.0f;
		impulse->z = m_volumeUnderWater * m_buoyancy * CTimer::GetTimeStep();
		float momentum = phys->m_vecMoveSpeed.z * phys->m_fMass;
		if (4.0f * impulse->z < momentum)
			impulse->z = Max(0.0f, impulse->z - momentum);
		return true;
	}
	return false;
}

void
cBuoyancy::FindWaterLevel(const CVector &zpos, CVector *waterLevel, tWaterLevel *waterPosition)
{
	*waterPosition = FLOATER_IN_WATER;
	// waterLevel is a local x,y point, m_position the global position of the floater, zpos its global z coordinate
	CVector xWaterLevel = Multiply3x3(m_matrix, *waterLevel);
	xWaterLevel.x += m_position.x;
	xWaterLevel.y += m_position.y;
	CWaterLevel::GetWaterLevel(xWaterLevel.x, xWaterLevel.y, m_position.z, &waterLevel->z, true);
	waterLevel->z -= xWaterLevel.z + zpos.z; // make local
	if (waterLevel->z > m_dimMax.z) {
		waterLevel->z = m_dimMax.z;
		*waterPosition = FLOATER_UNDER_WATER;
	} else if (waterLevel->z < m_dimMin.z) {
		waterLevel->z = m_dimMin.z;
		*waterPosition = FLOATER_ABOVE_WATER;
	}
}

void
cBuoyancy::FindWaterLevelNorm(const CVector &zpos, CVector *waterLevel, tWaterLevel *waterPosition, CVector *normal)
{
	*waterPosition = FLOATER_IN_WATER;
	// waterLevel is a local x,y point, m_position the global position of the floater, zpos its global z coordinate
	CVector xWaterLevel = Multiply3x3(m_matrix, *waterLevel);
	xWaterLevel.x += m_position.x;
	xWaterLevel.y += m_position.y;
	CWaterLevel::GetWaterLevel(xWaterLevel.x, xWaterLevel.y, m_position.z, &waterLevel->z, true);
	waterLevel->z -= xWaterLevel.z + zpos.z; // make local
	if (waterLevel->z >= m_dimMin.z)
		*normal = CWaterLevel::GetWaterNormal(xWaterLevel.x, xWaterLevel.y);
	if (waterLevel->z > m_dimMax.z) {
		waterLevel->z = m_dimMax.z;
		*waterPosition = FLOATER_UNDER_WATER;
	} else if (waterLevel->z < m_dimMin.z) {
		waterLevel->z = m_dimMin.z;
		*normal = CWaterLevel::GetWaterNormal(xWaterLevel.x, xWaterLevel.y);
		*waterPosition = FLOATER_ABOVE_WATER;
	}
}

void
cBuoyancy::SimpleCalcBuoyancy()
{
	float x, y;
	tWaterLevel waterPosition;

	// the floater is divided into 3x3 parts; process and sum each of them
	for (x = m_dimMin.x; x <= m_dimMax.x; x += m_step.x) {
		for (y = m_dimMin.y; y <= m_dimMax.y; y += m_step.y) {
			CVector waterLevel(x, y, 0.0f);
			FindWaterLevel(m_positionZ, &waterLevel, &waterPosition);
			fVolMultiplier = 1.0f;
			if (waterPosition != FLOATER_ABOVE_WATER)
				SimpleSumBuoyancyData(waterLevel, waterPosition);
		}
	}
	m_volumeUnderWater /= (m_dimMax.z - m_dimMin.z) * SQR(NUM_STEPS + 1.0f);
}

float
cBuoyancy::SimpleSumBuoyancyData(CVector waterLevel, tWaterLevel waterPosition)
{
	static float fFraction;
	static float fRemainingSlice;
	static float fThisVolume;
	static CVector AverageOfWaterLevel;

	float submerged = Abs(waterLevel.z - m_dimMin.z);
	// subtract the empty space from the submerged volume
	fThisVolume = submerged - (1.0f - fVolMultiplier);
	if (fThisVolume < 0.0f)
		return 0.0f;

	if (m_isBoat) {
		fThisVolume *= fVolMultiplier;
		fThisVolume = SQR(fThisVolume);
	}

	m_volumeUnderWater += fThisVolume;

	AverageOfWaterLevel.z = (waterLevel.z + m_dimMin.z) / 2.0f * m_stepRatio.z;
	AverageOfWaterLevel.x = waterLevel.x * m_stepRatio.x;
	AverageOfWaterLevel.y = waterLevel.y * m_stepRatio.y;

	fFraction = 1.0f / m_numPartialVolumes;
	fRemainingSlice = 1.0f - fFraction;
	m_impulsePoint = m_impulsePoint * fRemainingSlice + AverageOfWaterLevel * fFraction * fThisVolume;
	m_haveVolume = true;
	m_numPartialVolumes += 1.0f;
	return fThisVolume;
}

bool
cBuoyancy::ProcessBuoyancyBoat(CVehicle *veh, float buoyancy, CVector *point, CVector *impulse, bool bNoTurnForce)
{
	CBoat *boat = (CBoat *)veh;
	CVehicleModelInfo *mi = veh->GetModelInfo();

	// the lowering at the end of the last call is taken back
	if (boat && boat->m_fSinkDepth != 0.0f) {
		veh->SetPosition(veh->GetPosition() + CVector(0.0f, 0.0f, boat->m_fSinkDepth));
		boat->m_fSinkDepth = 0.0f;
	}

	CVector pos = veh->GetPosition();
	if (CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &m_waterlevel, veh->bTouchingWater)) {
		m_matrix = veh->GetMatrix();
		PreCalcSetup(veh, buoyancy);

		tWaterLevel waterPosition;
		CVector waterLevel, waterNormal;

		// the floater is divided into 3x3 parts; process and sum each of them
		float volDiv = 1.0f / ((m_dimMax.z - m_dimMin.z) * SQR(NUM_STEPS + 1.0f));
		float x = m_dimMin.x;
		int16 ix = 0;
		do {
			float y = m_dimMin.y;
			int16 iy = 0;
			do {
				waterLevel.x = x;
				waterLevel.y = y;
				waterLevel.z = 0.0f;
				waterNormal.x = 0.0f;
				waterNormal.y = 0.0f;
				waterNormal.z = 1.0f;
				FindWaterLevelNorm(m_positionZ, &waterLevel, &waterPosition, &waterNormal);
				waterNormal = 1.0f / (fWaterNormalFlatten + 1.0f) *
					(fWaterNormalFlatten * CVector(0.0f, 0.0f, 1.0f) + waterNormal);
				fVolMultiplier = ((tBoatBuoyancyData *)mi->m_pBoatHandling)->fVolumeDistribution[iy][ix];
				if (waterPosition != FLOATER_ABOVE_WATER) {
					float upImpulse = volDiv * SimpleSumBuoyancyData(waterLevel, waterPosition);
					upImpulse = upImpulse * m_buoyancy * CTimer::GetTimeStep();
					CVector speed(x, y, 0.0f);
					speed = Multiply3x3(veh->GetMatrix(), speed);
					speed = veh->GetSpeed(speed);
					float damp = 1.0f - veh->pHandling->fSuspensionDampingLevel * DotProduct(speed, waterNormal);
					damp = Max(0.0f, damp);
					upImpulse *= damp;
					*impulse += upImpulse * waterNormal;
					if (!bNoTurnForce) {
						waterLevel.z = m_dimMax.z;
						veh->ApplyTurnForce(upImpulse * waterNormal, Multiply3x3(m_matrix, waterLevel));
					}
				}
				y += m_step.y;
				iy++;
			} while (iy <= NUM_STEPS);
			x += m_step.x;
			ix++;
		} while (ix <= NUM_STEPS);

		// far from the player the boat goes down into the water, so that the waves of the simple water do not come
		// through
		float farDist = 0.0f;
		if ((FindPlayerCoors() - pos).MagnitudeSqr() > 5000.0f)
			farDist = (FindPlayerCoors() - pos).MagnitudeSqr() - 5000.0f;
		if (boat && !veh->bRenderScorched) {
			float depth = 0.0f;
			if (farDist > 0.0f) {
				float f = farDist * 0.0002f;
				f = Min(0.75f, f);
				depth = (veh->GetPosition().z - 6.0f) * (f + 0.25f);
			}
			boat->m_fSinkDepth = depth;
			veh->SetPosition(veh->GetPosition() - CVector(0.0f, 0.0f, depth));
		}

		m_volumeUnderWater *= volDiv;
		*point = Multiply3x3(m_matrix, m_impulsePoint);
		if (m_isBoat)
			return true;
		return m_haveVolume;
	}
	return false;
}
