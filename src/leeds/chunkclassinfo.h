// base::cRelocatableChunkClassInfo: an instance of each class whose objects are stored in chunks, so that the virtual
// tables can be filled in. The files of these classes end with such an instance
#pragma once
#include "types.h"

namespace base {
class cRelocatableChunkClassInfo {
public:
	uint32 m_hash; // 0x0
	const int32 *m_vtable; // 0x4, where the virtual table stands in the instance
	int32 m_vtableOffset; // 0x8, plus 4
	cRelocatableChunkClassInfo(const char *name, const void *instance, int32 size);
};
}
