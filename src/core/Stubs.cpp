// Small functions of the display library, and functions that are empty (or nearly) in the PS2 version: nothing calls
// those without an address in functions.csv, the original does not contain them. The names unk_... and those marked are
// ours
#include "camera.h"
#include "entity.h"
#include "debug.h"
#include "heap.h"
#include "display.h"
#include "animation.h"
#include "effect2d.h"
#include "modelinfo.h"
#include "volatileram.h"
#include "singleton.h"
#include "animblend.h"
#include "game.h"
#include "texlist.h"
#include "varargs.h"

// output for the developers. Error, debug and debugstub are three separate empty functions
// 0x104530
// 0x104BA0
int
DebugPrintf(const char *format, ...)
{
	PC_ONLY(__builtin_va_list a; __builtin_va_start(a, format); PlatformDebugPrint(format, a); __builtin_va_end(a);)
	return 0;
}
// 0x1530B0
void
CMemoryHeap::RegisterMemPointer(void *ptr)
{
} // 0x1CC5B0
void
CMemoryHeap::PushMemId(int32 id)
{
} // 0x1CC5B8
void
CMemoryHeap::PopMemId()
{
} // 0x1CC5C0

void
unk_1CAF28()
{
}
void
unk_1CAF30()
{
}
void
unk_1CC5D0()
{
}

void
unk_325C98()
{
	uint8 unused[0x20];
}

// 0x18A0F8, one function in the original; two names are in use here
void
AnimBlockRemoved(int32 animBlock)
{
}
void
RemoveAnimBlockReference(int32 animBlock)
{
}

bool
CCam::unk_2999d0()
{
	return false;
}

// For the version for the developers' machine: other data from the memory card
bool
FileExistsOnMemCard(uint32 id)
{
	uint8 unused[0x100];
	return false;
} // 0x18A330

RslTexture *
RslTextureDestroyDispList(RslTexture *texture, void *data)
{
	return texture;
} // 0x3506A8

void
DebugBreak(int32)
{
	BREAKPOINT();
} // 0x408F20, name ours; the only caller passes a value

// 0x408F30. VCS looks whether the pointer can be one
void
SetTexture(C_Texture *texture, float scale)
{
	if (texture == nil || IS_ADDRESS(texture) && ((uint32)texture & 3) == 0)
		gGSDevice.SetTextureStage(texture, 0, 0);
}

void
unk_146F48()
{
	DebugPrintf("****PS2 PLACEHOLDER : %s****\n", "CFileMgr::InitCd()");
}

int32 FindCdFile(const char *name, const char **entryName, uint32 *sector, uint32 *size); // 0x2E60F8
// 0x146F80
bool
FindCdImage(const char *name, uint32 *offset, uint32 *size)
{
	return FindCdFile(name, nil, offset, size) != 0;
}
