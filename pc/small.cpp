// Small functions of the game that no group has written yet, read from the machine code (address beside each). Weak: as soon as a group writes one, that one counts. Only for the PC build
#define WEAK __attribute__((weak))
#include "types.h"
#include "vehicle.h"
#include "ped.h"
#include "pedfight.h"
#include "netped.h"
#include "multiplayer.h"
#include "render.h"
#include "modelinfo.h"
#include "pathfind.h"
#include "dmaudio.h"
#include "texlist.h"
#include "plane.h"
#include "audiomanager.h"
#include "matrix.h"

WEAK void CPed::SetPrevMoveState(eMoveState state) { m_nPrevMoveState = state; }	// 0x1EF920
WEAK void CPed::SetStoredMoveState(eMoveState state) { m_nStoredMoveState = state; }	// 0x1EF928
WEAK bool sFightMove::GetBlock() { return *(uint64*)((uint8*)this + 0x28) >> 35 & 1; }	// 0x4726D0
WEAK bool sFightMove::GetHold_() { return *(uint64*)((uint8*)this + 0x28) >> 19 & 1; }	// 0x4726E8
WEAK bool unk_43C930(float x, float y) { return false; }
WEAK void unk_1A7D60() {}
WEAK void unk_26FF38() {}
class CFerry { public: static void RenderAllRemaning(); };
WEAK void CFerry::RenderAllRemaning() { CPlane::RenderAllRemaning(); }	// 0x22CFF0 is the one of the planes; there are no ferries
WEAK void cVertex3D::SetColour(RslRGBA colour) { uint32 c = *(uint32*)&colour; uint8 *p = (uint8*)this + 0x14; p[0] = c; p[1] = c >> 8; p[2] = c >> 16; p[3] = c >> 24; }	// 0x4732F8
WEAK void cVertex3D::SetPosition(float x_, float y_, float z_) { ((float*)this)[0] = x_; ((float*)this)[1] = y_; ((float*)this)[2] = z_; }	// 0x473318
WEAK void *ObjectType() { return (void*)ObjectType; }
WEAK void *VehicleType() { return (void*)VehicleType; }
WEAK void *BicycleType() { return (void*)BicycleType; }
WEAK void *AirplaneType() { return (void*)AirplaneType; }
WEAK void *BoatType() { return (void*)BoatType; }
WEAK void *PedType() { return (void*)PedType; }
WEAK void *QuadType() { return (void*)QuadType; }
WEAK void *AutomobileType() { return (void*)AutomobileType; }
WEAK void *BikeType() { return (void*)BikeType; }
WEAK void *HeliType() { return (void*)HeliType; }
WEAK void *StatesType() { return (void*)StatesType; }
WEAK void *FourWheelerType() { return (void*)FourWheelerType; }
WEAK CMatrix &InvertMatrix(const CMatrix &src, CMatrix &dst) { dst = Invert(src); return dst; }	// 0x472818
WEAK float CAutoPilot::GetCurveProgress() { return ((float)CTimer::GetTimeInMilliseconds() - m_nTimeEnteredCurve) / m_nTimeToSpendOnCurrentCurve; }	// 0x47FC60, inline in AutoPilot.cpp
WEAK void CAutoPilot::CalculateCurveTime() { m_nTimeToSpendOnCurrentCurve = m_fCurveLength / m_fMaxTrafficSpeed * 1000.0f; }
WEAK void RotateVector(CQuaternion *q, CVector *v)	// 0x404BE0: q * v * conjugate(q)
{
	float x = q->x, y = q->y, z = q->z, w = q->w;
	float tw = -x * v->x - y * v->y - z * v->z, tx = w * v->x + y * v->z - z * v->y, ty = w * v->y + z * v->x - x * v->z, tz = w * v->z + x * v->y - y * v->x;
	*v = CVector(tx * w - tw * x - ty * z + tz * y, ty * w - tw * y - tz * x + tx * z, tz * w - tw * z - tx * y + ty * x);
}
WEAK uint16 CPed::unk_214ac0() { return *(uint16*)&unk_77C; }	// 0x214AC0
class cUnk48F520 { public: bool unk_31BC60(); };
WEAK bool cUnk48F520::unk_31BC60() { return false; }
WEAK void CPlaceable::SetRotation(float x, float y, float z) { SetOrientation(x, y, z); }	// 0x47AAC8
