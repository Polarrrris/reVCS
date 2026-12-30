// Who fights against a ped, new in VCS (0x1865D8 to 0x1869DC); names ours
#include "ped.h"
#include "pedfight.h"

cPlayerFightAttackers::cPlayerFightAttackers()
{
	m_owner = NULL;
	for (int32 i = 0; i < NUM_ATTACKERS; i++)
		m_attackers[i] = NULL;
}

cPlayerFightAttackers::~cPlayerFightAttackers() {}

bool
cPlayerFightAttackers::Has(CEntity *entity)
{
	for (int32 i = 0; i < NUM_ATTACKERS; i++)
		if (Get(i) == entity)
			return true;
	return false;
}

void
cPlayerFightAttackers::Add(CEntity *entity)
{
	if (!entity->IsPed())
		return;
	if (GetFight((CPed *)entity)->bIsHeld)
		return;
	for (int32 i = 0; i < NUM_ATTACKERS; i++) {
		if (Get(i) == entity)
			return;
		if (m_attackers[i] == NULL) {
			Set(i, entity);
			return;
		}
	}
}

void
cPlayerFightAttackers::Force(CEntity *entity)
{
	if (!entity->IsPed())
		return;
	Add(entity);
	if (!Has(entity))
		Set(0, entity);
}

void
cPlayerFightAttackers::Update()
{
	for (int32 i = 0; i < NUM_ATTACKERS; i++) {
		if (Get(i)) {
			if (!Get(i)->IsPed() || GetFight((CPed *)Get(i))->m_opponent != m_owner ||
				GetFight((CPed *)Get(i))->bIsHeld)
				Set(i, NULL);
		}
	}
}

void
cPlayerFightAttackers::SetOwner(CEntity *owner)
{
	m_owner = owner;
}

void
cPlayerFightAttackers::Set(int32 i, CEntity *entity)
{
	if (m_attackers[i])
		m_attackers[i]->CleanUpOldReference(&m_attackers[i]);
	m_attackers[i] = entity;
	if (entity)
		entity->RegisterReference(&m_attackers[i]);
}

CEntity *
cPlayerFightAttackers::Get(int32 i)
{
	return m_attackers[i];
}

cNoFightAttackers::cNoFightAttackers() {}

cNoFightAttackers::~cNoFightAttackers() {}

void
cNoFightAttackers::Add(CEntity *entity)
{
}

bool
cNoFightAttackers::Has(CEntity *entity)
{
	return true;
}

void
cNoFightAttackers::Force(CEntity *entity)
{
}

void
cNoFightAttackers::Update()
{
}

void
cNoFightAttackers::SetOwner(CEntity *owner)
{
}
