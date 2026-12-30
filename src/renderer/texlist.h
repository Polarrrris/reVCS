// CTexListStore: the texture lists (Vice City: CTxdStore)
#pragma once
#include "types.h"
#include "rsl.h"
template<class T, class U> class CPool;
// size 0x1C ok; refCountGu: references by display lists that are still being drawn
struct TexListDef {
	RslTexList *texList;
	int16 refCount;
	int16 refCountGu;
	char name[20];
};
class CTexListStore {
public:
	static CPool<TexListDef, TexListDef> *ms_pTexListPool; // 0x3D7CA0
	static RslTexList *ms_pStoredTexList;
	static void Initialise();
	static int FindTexListSlot(const char *name);
	static int AddTexListSlot(const char *name);
	static int GetNumRefs(int slot);
	static bool LoadTexList(int slot, void *data, void *chunk);
	static void RemoveTexList(int slot);
	static void RemoveRefWithoutDelete(int slot);
	static const char *GetTexListName(int slot);
	static void AddRef(int slot);
	static void AddRefEvenIfNotInMemory(int slot);
	static void AddRefGu(int slot);
	static void RemoveRef(int slot);
	static void RemoveRefGu(int slot);
	static void PushCurrentTexList();
	static void PopCurrentTexList();
	static void SetCurrentTexList(int slot);
	static void LoadChunk(void *buf, int slot); // 0x3A5F60, was CStreaming::ConvertTextureBufferChunk
	static void LoadFile(const char *name, int slot); // 0x3A5FD8, new
	static void Load(RslTexList *stored, CPool<TexListDef, TexListDef> *pool);
};
