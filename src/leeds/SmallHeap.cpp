// cSmallHeap: the heap of everything that is streamed (0x331d48-0x331f00)
#include "types.h"
#include "heap.h"
#include "streaming.h"

void EnsureAsMuchOfStreamingMemIsAsMovableAsPossible();

cSmallHeap::cSmallHeap()
{
	m_created = false;
	m_memory = nil;
}

// the memory behind the main heap, aligned to 64 bytes
#define SMALLHEAP_SIZE 0x567000 // name ours

PC_ONLY(void *PlatformStreamingMemory(uint32 *size);) // for tests: a larger one (VCS_BIGHEAP), nil: as in the original
void
cSmallHeap::Initialise()
{
	PC_ONLY(uint32 size; if ((m_memory = (uint8 *)PlatformStreamingMemory(&size))) {
		Init(m_memory, size, 0);
		m_created = true;
		return;
	})
	m_memory = new uint8[SMALLHEAP_SIZE];
	Init(m_memory, SMALLHEAP_SIZE, 0);
	m_created = true;
}

cSmallHeap cSmallHeap::msInstance;
