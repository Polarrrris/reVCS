// CDirectory (0x1754C0)
#include "general.h"
#include "streaming.h"

int32
CDirectory::FindItem(const char *name, uint32 &posn, uint32 &size)
{
	for (int32 i = 0; i < numEntries; i++)
		if (!CGeneral::faststricmp(entries[i].name, name)) {
			size = entries[i].size;
			posn = entries[i].offset;
			return i;
		}
	return -1;
}
