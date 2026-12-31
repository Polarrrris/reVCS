// The object that stands on the site of an empire (new in VCS), a CPhysical of ENTITY_TYPE_5 with a pool of its own
#include "tostring.h"
#include "empire.h"
#include "pools.h"

// 17ee68
CEmpireObject::CEmpireObject() { m_type = ENTITY_TYPE_5; }

// 17eeb8
CEmpireObject::~CEmpireObject() {}

// 17ef10
void *
CEmpireObject::operator new(size_t size)
{
	return CPools::ms_pEmpirePool->New();
}

// 17ef38
void
CEmpireObject::operator delete(void *p)
{
	CPools::ms_pEmpirePool->Delete((CEmpireObject *)p);
}

// 17ef60
bool
IsEntity5PointerValid(CEntity *entity)
{
	int32 index = CPools::ms_pEmpirePool->GetJustIndex_NoFreeAssert((CEmpireObject *)entity);
	return index >= 0 && index < CPools::ms_pEmpirePool->GetSize();
}
