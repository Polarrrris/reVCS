// CTimeModelInfo (0x146510-0x1465CC): only the instance for the chunks and the destructor of the base class stand here
#include "formats.h"
#include "modelinfo.h"
#include "animblend.h"
#include "chunkclassinfo.h"

static CTimeModelInfo sInstance; // 0x3F97D8, for the address of the virtual table in relocatable chunks
static base::cRelocatableChunkClassInfo sClassInfo("CTimeModelInfo", &sInstance, 0x28); // 0x3F9820
