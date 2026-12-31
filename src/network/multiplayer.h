#pragma once
#include "types.h"
#include "singleton.h"

// Left over from the multiplayer game of the PSP: nearly all functions are empty. Name ours; only what the menu uses
// a template, because Set (0x473C08) is a function of its own
template<class T> struct cMultiplayerSlot {
	int32 unk_0;
	T unk_4;
	int32 unk_8;
	cMultiplayerSlot() { Set(0); }
	void Set(T x);
};
template<class T> void
cMultiplayerSlot<T>::Set(T x)
{
	unk_4 = x;
}
class CEntity;
// size not known, 0x90 at most; an entity shown in the menu, with the texture list "particle"
class cParticleTexList {
public:
	CEntity *m_entity; // 0x00
	int32 unk_4, unk_8;
	uint8 unk_C[0x24 - 0xC];
	int32 unk_24;
	uint8 unk_28[0x90 - 0x28];
	cParticleTexList(); // 0x178898
	~cParticleTexList(); // 0x1788E8
	void DeleteEntity(); // 0x178930
};
class cMultiplayer : public base::cSingleton<cMultiplayer> {
public: // size 0x1F8
	uint8 unk_C[0x24 - 0xC];
	cMultiplayerSlot<int32> unk_24; // this player and seven others?
	cMultiplayerSlot<int32> unk_30[7];
	uint8 unk_84[0xB4 - 0x84];
	cParticleTexList unk_B4;
	cMultiplayerSlot<int32> unk_144;
	cMultiplayerSlot<int32> unk_150[7];
	uint8 unk_1A4[0x1F0 - 0x1A4];
	bool unk_1F0;
	int32 unk_1F4;
	cMultiplayer(); // 0x17C358
	void OpenMenu(); // 0x17C338, empty
	void UpdateMenu(); // 0x17C340, empty
	void DrawMenu(); // 0x17C348, empty
	void unk_17C350(bool on); // empty
	typedef void (cMultiplayer::*tCallback)();
	void unk_17C408(tCallback a, tCallback b); // empty like the two functions that it gets here
	void unk_17C420();
	void unk_17C428();
};
// Name ours: what is left of a class of the multiplayer game, both functions return nothing useful
class cUnk48F520 : public base::cSingleton<cUnk48F520> {
public: // pointer at 0x48F520, CreateInstance 0x471860
	int32 unk_C;
	cUnk48F520() { unk_C = -1; }
	bool unk_31BC60(); // 0x31BC60, always false
};
