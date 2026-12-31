// The memory functions that zlib gets from the game (0x177868 to 0x1778A3): inflateInit2_ enters them when the caller
// gives none
#include "types.h"

void *MainMemoryAllocate(uint32 size);
extern "C" void MainMemoryFree2(void *p);

extern "C" void *
zcalloc(void *, uint32 items, uint32 size)
{
	return MainMemoryAllocate(items * size);
}
extern "C" void
zcfree(void *, void *p)
{
	MainMemoryFree2(p);
}
