// Debug view of the vehicle of the player: shows points of the handling data and the parts of the floater
// (0x1AA090-0x1AA89C). Nothing in the released game calls it, and the function that draws a point is empty. All names
// ours
#include "tostring.h"
#include "types.h"
#include "vehicle.h"
#include "ped.h"
#include "carctrlext.h"
#include "collision.h"
#include "handling.h"
#include "modelinfo.h"

class cVehicleDebug {
public:
	enum { SHOW_EXHAUST, SHOW_CENTRE_OF_MASS, SHOW_FRONT_SEAT, SHOW_FLOATER, SHOW_NOTHING };
	CVehicle *m_vehicle; // 0x00

	void DrawPoint(CVector pos);
	void Draw(uint32 what);
	void DrawFloater();
	void DrawExhaust();
	void DrawCentreOfMass();
	void DrawFrontSeat();
};

void
cVehicleDebug::DrawPoint(CVector pos)
{
}

void
cVehicleDebug::Draw(uint32 what)
{
	m_vehicle = FindPlayerVehicle();
	if (m_vehicle == nil)
		return;
	switch (what) {
	case SHOW_EXHAUST: DrawExhaust(); break;
	case SHOW_CENTRE_OF_MASS: DrawCentreOfMass(); break;
	case SHOW_FRONT_SEAT: DrawFrontSeat(); break;
	case SHOW_FLOATER: DrawFloater(); break;
	case SHOW_NOTHING: break;
	}
}

// The tail of tBoatHandlingData, see Buoyancy.cpp
struct tBoatBuoyancyData {
	float unk_0[16];
	float fVolumeDistribution[3][3]; // 0x40, stern to bow, left to right
	CVector dimMaxScale;  // 0x70, z is added
	CVector dimMinScale;  // 0x80
};

// The 3x3 parts of the floater as flat boxes (cBuoyancy::PreCalcSetup); what drew them is gone
void
cVehicleDebug::DrawFloater()
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(m_vehicle->GetModelIndex());
	CColModel *colModel = m_vehicle->GetColModel();
	CVector dimMin = colModel->boundingBox.min;
	CVector dimMax = colModel->boundingBox.max;
	CVector partMin, partMax;
	if (mi && mi->m_pHandling->ModelFlags & HANDLING_IS_BOAT) {
		dimMin.x *= ((tBoatBuoyancyData *)mi->m_pBoatHandling)->dimMinScale.x;
		dimMax.x *= ((tBoatBuoyancyData *)mi->m_pBoatHandling)->dimMaxScale.x;
		dimMin.y *= ((tBoatBuoyancyData *)mi->m_pBoatHandling)->dimMinScale.y;
		dimMax.y *= ((tBoatBuoyancyData *)mi->m_pBoatHandling)->dimMaxScale.y;
		dimMin.z += ((tBoatBuoyancyData *)mi->m_pBoatHandling)->dimMinScale.z;
		dimMax.z += ((tBoatBuoyancyData *)mi->m_pBoatHandling)->dimMaxScale.z;
	}
	float stepX = (dimMax.x - dimMin.x) / 3.0f;
	float stepY = (dimMax.y - dimMin.y) / 3.0f;
	float borderX = stepX * 0.1f;
	float borderY = stepY * 0.1f;
	for (int32 ix = 0; ix < 3; ix++)
		for (int32 iy = 0; iy < 3; iy++) {
			partMin.x = dimMin.x + stepX * ix + borderX;
			partMin.y = dimMin.y + stepY * iy + borderY;
			partMax.x = partMin.x + stepX - borderX;
			partMax.y = partMin.y + stepY - borderY;
			partMin.z = dimMax.z;
			if (mi->m_pHandling->ModelFlags & HANDLING_IS_BOAT)
				partMax.z = dimMax.z + ((tBoatBuoyancyData *)mi->m_pBoatHandling)->fVolumeDistribution[iy][ix];
		}
}

void
cVehicleDebug::DrawExhaust()
{
	if (m_vehicle->pHandling->ModelFlags & HANDLING_NO_EXHAUST)
		return;
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(m_vehicle->GetModelIndex());
	CVector offset = mi->m_positions[CAR_POS_EXHAUST];
	CVector pos = m_vehicle->GetMatrix() * offset;
	DrawPoint(pos);
	if (m_vehicle->pHandling->ModelFlags & HANDLING_DBL_EXHAUST) {
		CVector offset2 = offset;
		offset2.x = -offset2.x;
		pos = m_vehicle->GetMatrix() * offset2;
		DrawPoint(pos);
	}
}

void
cVehicleDebug::DrawCentreOfMass()
{
	CVector offset = m_vehicle->pHandling->CentreOfMass;
	CVector pos = m_vehicle->GetMatrix() * offset;
	DrawPoint(pos);
}

// Where the driver sits, and the same moved by the offset of the seat
void
cVehicleDebug::DrawFrontSeat()
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(m_vehicle->GetModelIndex());
	CVector offset = mi->GetFrontSeatPosn();
	offset.x = -offset.x;
	CPed *ped = (CPed *)FindPlayerEntity();
	ped->SetMyVehicle(m_vehicle);
	ped->AdjustFrontSeatPosition(offset);
	DrawPoint(m_vehicle->GetMatrix() * offset);
	offset.x -= m_vehicle->pHandling->fSeatOffsetDistance;
	DrawPoint(m_vehicle->GetMatrix() * offset);
}
