// cParticleTexList: part of cMultiplayer (0x178898-0x1789a0). Names ours
#include "formats.h"
#include "multiplayer.h"
#include "entity.h"
#include "streaming.h"
#include "modelinfo.h"

cParticleTexList::cParticleTexList()
{
	m_entity = nil;
	unk_4 = 0;
	unk_8 = 0;
	CTexListStore::PushCurrentTexList();
	int32 slot = CTexListStore::FindTexListSlot("particle");
	CTexListStore::SetCurrentTexList(slot);
	CTexListStore::PopCurrentTexList();
}

cParticleTexList::~cParticleTexList()
{
	DeleteEntity();
	unk_24 = 0;
}

void
cParticleTexList::DeleteEntity()
{
	if (m_entity) {
		if (m_entity->m_rslObject)
			m_entity->DeleteRslObject();
		delete m_entity;
		m_entity = nil;
		unk_8 = 0;
		CStreaming::FlushRequestList();
	}
}
