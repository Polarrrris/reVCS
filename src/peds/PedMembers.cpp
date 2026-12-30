// Short functions of the peds that stand alone in the original (addresses at the functions)
#include "camera.h"
#include "ped.h"
#include "pools.h"
#include "pedmisc.h"
#include "netped.h"
#include "vehicle.h"
#include "tempcolmodels.h"
#include "world.h"
#include "pedfight.h"

// 0x1D2DD0, the tables call it operator delete
void *
CPed::operator new(size_t size)
{
	return CPools::GetPedPool()->New();
}
void
CPed::operator delete(void *p)
{
	CPools::GetPedPool()->Delete((CPed *)p);
} // 0x1D2E00

int32
GetPedState(CPhysical *ped) // 0x1BA200
{
	if (ped->IsPed())
		return ((CPed *)ped)->m_nPedState;
	else
		return ((CNetPed *)ped)->GetState()->m_nPedState;
}

CVector &
CPed::GetBonePosition(CVector &pos, uint32 node) // 0x1DC0F8
{
	TransformToNode(pos, node);
	return pos;
}

void
CPed::ClearFollowPath() // 0x1E8538
{
	for (int32 i = 0; i < 8; i++)
		m_pathNodesToGo[i] = nil;
	m_nNumPathNodes = 0;
	m_nCurPathNodeId = 0;
}

bool
CCivilianPed::IsOnStealWishList(int32 model) // 0x266198
{
	for (int32 i = 0; i < 16; i++)
		if (model == m_nStealWishList[i])
			return true;
	return false;
}

void
CPed::Die()
{
}

bool
unk_199b68(CPed *ped) // 0x199B68, a ped of a mission with one of certain models
{
	if (ped->CharCreatedBy != MISSION_CHAR)
		return false;
	switch (ped->GetModelIndex()) {
	case 120:
	case 121:
	case 122:
	case 123:
	case 124:
	case 125:
	case 127:
	case 128:
	case 129:
	case 130:
	case 131:
	case 132:
	case 134:
	case 135:
	case 136:
	case 137:
	case 138:
	case 139:
	case 140:
	case 141:
	case 142:
	case 143:
	case 144:
	case 145:
	case 146:
	case 147:
	case 148:
	case 149:
	case 151:
	case 153: return true;
	}
	return false;
}

bool
unk_199bb8() // 0x199BB8
{
	return TheCamera.m_WideScreenOn;
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline cPedFight *
GetFightIfPed(CEntity *ped)
{
	cPedFight *fight;
	if (ped->IsPed())
		fight = GetFight((CPed *)ped);
	else
		fight = nil;
	return fight;
}

// Which sphere of the ped touches something of the world, and what is it?
int32
CPed::FindCollidingSphere(CEntity **hit) // 0x3C6000
{
	CColModel *colModel = (CColModel *)gpTempColModels + 2; // after ms_colModelPed1
	GetFightIfPed(this);
	for (int32 i = 0; i < colModel->numSpheres; i++) {
		CVector pos = GetPosition() + Multiply3x3(GetMatrix(), colModel->GetSphere(i).center);
		CEntity *entity = CWorld::TestSphereAgainstWorld(
			pos, colModel->GetSphere(i).radius, this, true, true, false, true, true, false);
		if (entity) {
			*hit = entity;
			return i;
		}
	}
	return 0;
}
