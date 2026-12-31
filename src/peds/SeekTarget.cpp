// The base of the targets of a ped's way, new in VCS (0x40D618 to 0x40D7D4); names ours
#include "seekway.h"
#include "ped.h"
#include "vehicle.h"

CSeekTarget *
CSeekTarget::GetNext()
{
	return CSeekTargetPool::GetInstance()->Get(m_next);
}

CSeekTarget *
CSeekTarget::GetPrev()
{
	return CSeekTargetPool::GetInstance()->Get(m_prev);
}

// Sets the point to the height of the player's feet unless it is already near to it
void
CSeekTarget::AdjustHeight(CVector *pos, int32 *unused)
{
	CPlayerPed *player = FindPlayerPed();
	float z = player->GetPosition().z - 1.04f + 0.3f;
	if (player->m_pMyVehicle && player->m_pMyVehicle->m_vehType != VEHICLE_TYPE_CAR)
		return;
	if (pos->z < z - 1.0f || pos->z > z + 1.0f)
		pos->z = z;
}

void
CSeekTarget::Leave()
{
	SetMoved();
}

void
CSeekTarget::ProcessEnd(CSeekWay *way, sSeekState *state)
{
}

int32
CSeekTarget::Compare(CSeekTarget *other)
{
	return 2;
}

float
CSeekTarget::GetStepHeight()
{
	return 0.3f;
}

void
CSeekTarget::Clear()
{
	bDone = false;
	bHasObstacle = false;
	bUnk4_3 = false;
	bChanged = false;
	bTestLoops = false;
	m_next = SEEK_TARGET_NO_INDEX;
	m_prev = SEEK_TARGET_NO_INDEX;
}

CVector
CSeekTarget::GetSeekPosition()
{
	return GetPosition();
}

// Constants of the ways to the targets (0x4C79E4); names ours
extern const float gSeekReplaceDistance, gSeekConstant1, gSeekConstant2, gSeekConstant3, gObstacleGroundOffset;
const float gSeekReplaceDistance = 20.0f;
const float gSeekConstant1 = 0.25f; // this and the next two are not used
const float gSeekConstant2 = 2.0f;
const float gSeekConstant3 = 0.0f;
const float gObstacleGroundOffset = 0.3f;
