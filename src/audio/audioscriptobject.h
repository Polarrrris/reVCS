// cAudioScriptObject: a sound of a script or of the world without an entity
#pragma once
#include "vector.h"
class cAudioScriptObject { public:	// size 0x30
	int16 AudioId;		// 0x00
	CVector Posn;		// 0x10
	int32 AudioEntity;	// 0x20
	uint32 unk_24;		// 0x24, key: a sound with a key is not repeated at the same place within 250 ms
	cAudioScriptObject();
	~cAudioScriptObject();
	void Reset();
	static void *operator new(size_t size);	// 154BB0
	static void *operator new(size_t size, int32 handle);
	static void operator delete(void *p);	// 154BE0
};
void PlayOneShotScriptObject(uint8 id, const CVector &pos, uint32 unk = 0);
