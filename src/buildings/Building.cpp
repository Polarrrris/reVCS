// Building.cpp
#include "pools.h"
#include "modelinfo.h"
#include "streaming.h"
#include "world.h"
#include "game.h"

CBuilding::CBuilding()
{
	m_type = ENTITY_TYPE_BUILDING;
	SetUsesCollision(true);
}

CBuilding::~CBuilding() {}
void
CBuilding::operator delete(void *p)
{
	CPools::GetBuildingPool()->Delete((CBuilding *)p);
}

void
CBuilding::ReplaceWithNewModel(int32 id)
{
	m_modelIndex = id;
	m_modelIndex2 = id;
	SetUsesCollision(true);
	CWorld::Remove(this, 2);
	CWorld::Add(this);
}

bool
IsBuildingPointerValid(CBuilding *building)
{
	if (building == nil)
		return false;
	if (building->GetIsATreadable()) {
		int32 index = CPools::GetTreadablePool()->GetJustIndex_NoFreeAssert((CTreadable *)building);
		return index >= 0 && index <= CPools::GetTreadablePool()->GetSize();
	} else {
		int32 index = CPools::GetBuildingPool()->GetJustIndex_NoFreeAssert(building);
		return index >= 0 && index <= CPools::GetBuildingPool()->GetSize();
	}
}

namespace base {
class cRelocatableChunkClassInfo {
public:
	uint8 unk_0[4 * sizeof(void *)];
	cRelocatableChunkClassInfo(const char *name, const void *instance, int size);
};
}
// for the address of the virtual table in relocatable chunks
static CBuilding sInstance; // 60bea0
static base::cRelocatableChunkClassInfo sClassInfo("CBuilding", &sInstance, 0x60); // 60bf00
