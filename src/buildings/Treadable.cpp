// Treadable.cpp (0x2b7110-0x2b7298)
#include "tostring.h"
#include "pools.h"
#include "chunkclassinfo.h"

CTreadable::CTreadable() {}
CTreadable::~CTreadable() {}
void
CTreadable::operator delete(void *p)
{
	CPools::GetTreadablePool()->Delete((CTreadable *)p);
}

// for the address of the virtual table in relocatable chunks
static CTreadable sInstance; // 60b850
static base::cRelocatableChunkClassInfo sClassInfo("CTreadable", &sInstance, 0x60); // 60b8b0
