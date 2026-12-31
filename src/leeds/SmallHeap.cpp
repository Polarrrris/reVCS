// cSmallHeap: the heap of everything that is streamed, and the part of CStreaming that moves its blocks and corrects
// the pointers to them (0x2E5658 to 0x2E62C7)
#include "stl.h"
#include "streaming.h"
#include "pools.h"
#include "modelinfo.h"
#include "cdstream.h"
#include "heap.h"
#include "display.h"
#include "chunk.h"

void EnsureAsMuchOfStreamingMemIsAsMovableAsPossible();

cSmallHeap::cSmallHeap()
{
	m_created = false;
	m_memory = nil;
}

// the memory behind the main heap, aligned to 64 bytes
#define SMALLHEAP_SIZE 0x567000 // name ours

PC_ONLY(void *PlatformStreamingMemory(uint32 *size);) // for tests: a larger one (VCS_BIGHEAP), nil: as in the original
void
cSmallHeap::Initialise()
{
	PC_ONLY(uint32 size; if ((m_memory = (uint8 *)PlatformStreamingMemory(&size))) {
		Init(m_memory, size, 0);
		m_created = true;
		return;
	})
	m_memory = new uint8[SMALLHEAP_SIZE];
	Init(m_memory, SMALLHEAP_SIZE, 0);
	m_created = true;
}

cSmallHeap cSmallHeap::msInstance;

void DebugBreak(int32 data); // Stubs.cpp
inline TexListDef *
GetTexList(int32 slot)
{
	return CTexListStore::ms_pTexListPool->GetSlot(slot);
} // name ours
void gpuFlush(); // name ours
RslTexList *RslTexListForAllTextures(
	const RslTexList *texList, RslTexture *(*callback)(RslTexture *, void *), void *data);
// name ours: a class of its own, the lookups make a temporary
struct sPointerKey {
	uintptr address;
	sPointerKey(void *p) : address((uintptr)p) {}
	sPointerKey(uintptr a) : address(a) {}
	operator uintptr() const { return address; }
};
namespace _STL {
template<> struct hash<sPointerKey> {
	uint32 operator()(uintptr x) const { return x; }
	uint32 operator()(void *p) const { return (uintptr)p; }
};
}
// names ours: pointers into the heap that have to follow when a block is moved
_STL::hash_set<sPointerKey> gRegisteredPointers; // 0x51F558
int32 gNumRegisteredPointers[6] = { 0, 0, 0, 0, 0, 0 };

RslElement *
CStreaming::RegisterInstance(RslElement *element, void *data)
{
	RegisterPointer(&element->geometry, 2, true);
	return element;
}

RslElement *
CStreaming::UnregisterInstance(RslElement *element, void *data)
{
	UnregisterPointer(&element->geometry, 2);
	return element;
}

void
CStreaming::RegisterInstance(RslElementGroup *group)
{
	RslElementGroupForAllElements(group, RegisterInstance, nil);
}

void
CStreaming::UnregisterInstance(RslElementGroup *group)
{
	RslElementGroupForAllElements(group, UnregisterInstance, nil);
}

void
CStreaming::_MoveMemory(int32 size, bool all)
{
	if (cSmallHeap::msInstance.GetLargestFreeBlock() >= size)
		return;
	if (!all && cSmallHeap::msInstance.GetFreeMemory() < 400000)
		return;

	UmdFinish(true, false);
	cSmallHeap::msInstance.Defragment(size);
	if (base::cMemoryManager::ms_numMovedBlocks == 0) {
		if (!all) {
			UmdFinish(false, false);
			return;
		}
		gpuFlush();
		cSmallHeap::msInstance.Defragment(size);
		if (base::cMemoryManager::ms_numMovedBlocks == 0) {
			UmdFinish(true, true);
			if (cSmallHeap::msInstance.GetNumFixedBlocks())
				cSmallHeap::msInstance.GetFirstFixedBlock();
			cSmallHeap::msInstance.Defragment(size);
			if (base::cMemoryManager::ms_numMovedBlocks == 0) {
				UmdFinish(false, false);
				return;
			}
		}
	}
	FixupAfterDefrag();
	UmdFinish(false, false);
}

// 0x2E58B8, name ours: the first word of a raster has to be 0 when its texture list is moved
static RslTexture *
FixupTexture(RslTexture *texture, void *data)
{
	if (((C_Texture *)texture->raster)->unk_0) {
		DebugBreak(((C_Texture *)texture->raster)->unk_0);
		((C_Texture *)texture->raster)->unk_0 = 0;
	}
	return texture;
}

void
CStreaming::FixupAfterDefrag()
{
	int32 numBlocks = base::cMemoryManager::ms_numMovedBlocks;
	_STL::vector<intptr> moved;

	_STL::hash_set<sPointerKey>::iterator it = gRegisteredPointers.begin();
	while (it != gRegisteredPointers.end()) {
		intptr pointer = *it;
		_STL::hash_set<sPointerKey>::iterator next = it;
		++next;

		intptr newPointer = pointer;
		cSmallHeap::msInstance.UpdatePointer(&newPointer);
		if (newPointer != pointer) {
			gRegisteredPointers.erase(it);
			moved.push_back(newPointer);
		}
		cSmallHeap::msInstance.UpdatePointer((void *)newPointer);
		it = next;
	}
	gRegisteredPointers.insert(moved.begin(), moved.end());

	sMovedBlock *block = base::cMemoryManager::ms_movedBlocks;
	for (; numBlocks--; block++) {
		base::sChunkHeader *header = (base::sChunkHeader *)block->to;
		int32 offset = block->to - block->from;
		bool relocate = true;
		int32 slot = -1;

		switch (header->ident) {
		case CHUNK_MODEL: break;
		case CHUNK_TEXLIST:
			for (int32 i = 0; i < TXDSTORESIZE; i++)
				if (GetTexList(i) && GetTexList(i)->texList == (RslTexList *)(header + 1)) {
					slot = i;
					break;
				}
			break;
		case CHUNK_COLLISION: break;
		case CHUNK_CAM: break;
		case CHUNK_ANIM: break;
		default: relocate = false; break;
		}

		if (relocate) {
			uint32 *relocs = (uint32 *)((uint8 *)header + header->relocTab);
			for (uint32 *reloc = relocs; reloc != relocs + header->numRelocs; reloc++)
				if (*reloc)
					*(int32 *)((uint8 *)header + *reloc) += offset;
			if (slot != -1)
				RslTexListForAllTextures(GetTexList(slot)->texList, FixupTexture, nil);
		}
	}
}

void
CStreaming::RegisterPointer(void *pointer, int32 type, bool onlyInSmallHeap)
{
	if (!onlyInSmallHeap || cSmallHeap::msInstance.IsInside(*(void **)pointer))
		if (gRegisteredPointers.insert((intptr)pointer).second)
			gNumRegisteredPointers[type]++;
}

void
CStreaming::UnregisterPointer(void *pointer, int32 type)
{
	_STL::hash_set<sPointerKey>::iterator it = gRegisteredPointers.find(pointer);
	if (it != gRegisteredPointers.end()) {
		gRegisteredPointers.erase(it);
		gNumRegisteredPointers[type]--;
	}
}

#ifndef LCS_LIBRW
RslElement *
CStreaming::RegisterElement(RslElement *element, void *data)
{
	RslMaterialList *materials = &element->geometry->materials;
	int32 i;

	for (i = 0; i < materials->num; i++) {
		if (materials->materials[i]->texture)
			RegisterPointer(&materials->materials[i]->texture, 2, true);
		if (materials->materials[i]->matfx && materials->materials[i]->matfx->texture)
			RegisterPointer(&materials->materials[i]->matfx->texture, 2, true);
	}
	return element;
}

RslElement *
CStreaming::UnregisterElement(RslElement *element, void *data)
{
	RslMaterialList *materials = &element->geometry->materials;
	int32 i;

	for (i = 0; i < materials->num; i++) {
		if (materials->materials[i]->texture)
			UnregisterPointer(&materials->materials[i]->texture, 2);
		if (materials->materials[i]->matfx && materials->materials[i]->matfx->texture)
			UnregisterPointer(&materials->materials[i]->matfx->texture, 2);
	}
	return element;
}
#else // `pc`: materials are not in the heap of the streaming
RslElement *
CStreaming::RegisterElement(RslElement *element, void *data)
{
	return element;
}
RslElement *
CStreaming::UnregisterElement(RslElement *element, void *data)
{
	return element;
}
#endif

void
CStreaming::RegisterElementGroup(RslElementGroup *group)
{
	RslElementGroupForAllElements(group, RegisterElement, nil);
}

void
CStreaming::UnregisterElementGroup(RslElementGroup *group)
{
	RslElementGroupForAllElements(group, UnregisterElement, nil);
}

void
CStreaming::CheckPointer(void *pointer)
{
}
