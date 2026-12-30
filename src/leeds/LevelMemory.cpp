// The heap of the display lists that are made from the models of the level (WorldStream.cpp); it is made on first use.
// Names ours
#include "heap.h"

cLevelMemoryManager::cLevelMemoryManager()
{
	m_initialised = false;
	m_memory = nil;
}

void
cLevelMemoryManager::Init()
{
	if (m_memory == nil) {
		m_memory = new uint8[500 * 1024];
		base::cMemoryManager::Init(m_memory, 500 * 1024, 0);
		m_initialised = true;
	}
}
cLevelMemoryManager gLevelMemory; // 0x6F3DB8
