// The memory functions that the Lua library gets from the game (0x1789B0 to 0x178A27, src/lua/lmem.cpp). Names ours
#include "LuaAlloc.h"
#include "heap.h"

void *
LuaReallocate(void *p, uint32, uint32 size)
{
	return cMainMemoryManager::Instance()->Reallocate(p, size, true);
}

void
LuaFree(void *p, uint32)
{
	cMainMemoryManager::Instance()->Free(p);
}
