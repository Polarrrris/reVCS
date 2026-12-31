// cVolatileRam
#include "volatileram.h"

cVolatileRam cVolatileRam::msInstance;

// 0x1FBF28
cVolatileRam::cVolatileRam() : m_lockWanted(false), m_locked(false) { m_memory = nil; }

// 0x1FBF68
void
cVolatileRam::Lock(bool resume)
{
	m_memory = nil;
	m_lockWanted = false;
	m_locked = true;
	for (_STL::vector<cVolatileCallbackRef>::iterator it = m_callbacks.begin(); it != m_callbacks.end(); ++it) {
		if (resume)
			(*it->m_callback)(VOLATILE_RESUME);
		else
			(*it->m_callback)(VOLATILE_SUSPEND);
	}
}

// 0x1FC030
void
cVolatileRam::Unlock(bool resume) // 0x2AACB8
{
	for (_STL::vector<cVolatileCallbackRef>::iterator it = m_callbacks.begin(); it != m_callbacks.end(); ++it) {
		if (resume)
			(*it->m_callback)(VOLATILE_UNK2);
		else
			(*it->m_callback)(VOLATILE_UNK1);
	}
	m_locked = false;
	Shutdown();
	void *memory = m_memory;
	cMainMemoryManager::Instance()->Free(memory);
	m_memory = nil;
}

int32
cVolatileRam::IsLocked()
{
	return m_locked;
} // 0x205558
