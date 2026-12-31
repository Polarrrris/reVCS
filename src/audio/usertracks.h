// The player's own music tracks (from the PSP versions). In VCS only the object is left: the methods do nothing and are
// inline, their callers only make the instance (MusicManager, Frontend, SET_RADIO_CHANNEL ..). All names are ours
#pragma once
#include "singleton.h"
#include "basestring.h"
#include "stl.h"
// size 0x50 ok, pointer 48FCB0, CreateInstance 473E30
class cUserTracks : public base::cSingleton<cUserTracks> {
public:
	struct sSong {
		base::cStringT<char> name;
		int32 skip, unk_C;
	}; // size 0x10 ok
	struct sEntry {
		int32 unk_0, unk_4;
		~sEntry() {}
	}; // 8 bytes, never filled
	int32 unk_C, unk_10, unk_14; // 0xC, never written
	_STL::vector<sSong> m_songs; // 0x18
	_STL::vector<sEntry> m_entries; // 0x28
	_STL::vector<int32> m_order; // 0x38, indices of m_songs
	int32 unk_48, unk_4C; // 0x48, never written
	cUserTracks() {} // as empty as the other functions; the destructor 473EA0 is made by the compiler
	void Clear() {}
	void SetActive(bool active) {}
	bool IsActive() { return false; }
	bool HasTracks() { return false; }
	void Reset() {}
	void NextTrack() {}
	void PreviousTrack() {}
	bool IsEmpty() { return false; } // 0x18BFE0-0x18C000: IsActive is asked as well
	// stored by cMusicManager::DisplayRadioStationName (0x18C144); the callers of the next two are never reached
	int32 GetCurrentTrack() { return 0; }
	uint16 *GetTrackName() { return nil; }
	int32 GetTrackNameLength() { return 0; }
};
