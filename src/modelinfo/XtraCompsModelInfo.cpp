// CXtraCompsModelInfo (0x29CE90-0x29CF7C), as in Vice City: parts for changed vehicles, not used by the game. Only the
// instance for the chunks and the virtual functions exist
#include "tostring.h"
#include "modelinfo.h"
#include "animblend.h"
#include "chunkclassinfo.h"

class CXtraCompsModelInfo : public CElementGroupModelInfo {
public: // size 0x30
	int32 unk_2C;
	CXtraCompsModelInfo() : CElementGroupModelInfo(MITYPE_XTRACOMPS) { unk_2C = 0; }
	virtual void Shutdown();
	virtual RslObject *CreateInstance() { return nil; }
};

void
CXtraCompsModelInfo::Shutdown()
{
}

static CXtraCompsModelInfo sInstance; // 0x43D970
static base::cRelocatableChunkClassInfo sClassInfo("CXtraCompsModelInfo", &sInstance, 0x28); // 0x43D9A0
