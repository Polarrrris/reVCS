// CMloModelInfo (0x2b9c28-0x2b9ce8): name from the string of the relocatable chunk class; nothing else of the class is
// in the executable
#include "modelinfo.h"
#include "chunkclassinfo.h"

class CMloModelInfo : public CElementGroupModelInfo {
public:
	CMloModelInfo() : CElementGroupModelInfo(MITYPE_MLO) {}
};

// see SimpleModelInfo.cpp
static CMloModelInfo sInstance; // 60bde0
static base::cRelocatableChunkClassInfo sClassInfo("CMloModelInfo", &sInstance, 0x28); // 60be18
