// Dummy.cpp
#include "pools.h"
#include "world.h"

CDummy::CDummy() { m_type = ENTITY_TYPE_DUMMY; }
CDummy::~CDummy() {}
void *
CDummy::operator new(size_t size)
{
	return CPools::GetDummyPool()->New();
}
void
CDummy::operator delete(void *p)
{
	CPools::GetDummyPool()->Delete((CDummy *)p);
}

void
CDummy::Add()
{
	int32 x, xstart, xmid, xend;
	int32 y, ystart, ymid, yend;
	CSector *s;
	CPtrList *list;

	CRect bounds = GetBoundRect();
	xstart = GetSectorIndexX(bounds.left);
	ystart = GetSectorIndexY(bounds.top);
	xend = GetSectorIndexX(bounds.right);
	yend = GetSectorIndexY(bounds.bottom);
	xmid = GetSectorIndexX((bounds.left + bounds.right) / 2.0f);
	ymid = GetSectorIndexY((bounds.top + bounds.bottom) / 2.0f);

	for (y = ystart; y <= yend; y++)
		for (x = xstart; x <= xend; x++) {
			s = CWorld::GetSector(x, y);
			// the type is still looked at here, as in CEntity::Add, although there is only one case (seen in the loop
			// code)
			if (x == xmid && y == ymid)
				switch (GetType()) {
				default: list = &s->m_lists[ENTITYLIST_DUMMIES]; break;
				}
			else
				list = &s->m_lists[ENTITYLIST_DUMMIES_OVERLAP];
			CPtrNode *node = list->InsertItem(this);
			GetEntryInfoList().InsertItem(list, node, s);
		}
}

void
CDummy::Remove()
{
	CEntryInfoNode *node = GetEntryInfoList().first;
	while (node) {
		node->list->DeleteNode(node->listnode);
		CEntryInfoNode *old = node;
		node = node->next;
		GetEntryInfoList().DeleteNode(old);
	}
}

bool IsDummyPointerValid_NotInWorld(CDummy *dummy);
bool
IsDummyPointerValid(CDummy *dummy)
{
	if (!IsDummyPointerValid_NotInWorld(dummy))
		return false;
	return dummy->GetEntryInfoList().first != nil;
}

bool
IsDummyPointerValid_NotInWorld(CDummy *dummy)
{
	if (dummy == nil)
		return false;
	int32 index = CPools::GetDummyPool()->GetJustIndex_NoFreeAssert(dummy);
	return index >= 0 && index <= CPools::GetDummyPool()->GetSize();
}

namespace base {
class cRelocatableChunkClassInfo {
public:
	uint8 unk_0[4 * sizeof(void *)];
	cRelocatableChunkClassInfo(const char *name, const void *instance, int size);
};
}
// see SimpleModelInfo.cpp
static CDummy sInstance;
static base::cRelocatableChunkClassInfo sClassInfo("CDummy", &sInstance, 0x60);
