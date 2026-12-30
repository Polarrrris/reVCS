// Small functions of the game that no group has written yet, read from the machine code (address beside each). Only for
// the PC build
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

bool
unk_43C930(float x, float y)
{
	return false;
}
class CFerry {
public:
	static void RenderAllRemaning();
};
// 0x22CFF0 is the one of the planes; there are no ferries
void
CFerry::RenderAllRemaning()
{
	CPlane::RenderAllRemaning();
}
// 0x47FC60, inline in AutoPilot.cpp
float
CAutoPilot::GetCurveProgress()
{
	return ((float)CTimer::GetTimeInMilliseconds() - m_nTimeEnteredCurve) / m_nTimeToSpendOnCurrentCurve;
}
void
CAutoPilot::CalculateCurveTime()
{
	m_nTimeToSpendOnCurrentCurve = m_fCurveLength / m_fMaxTrafficSpeed * 1000.0f;
}
