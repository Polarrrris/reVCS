// The other players of a network game (new in VCS, a remainder of the PSP version). All names ours
#pragma once
#include "netped.h"
#include "basestring.h"
#include "singleton.h"
class cNetOtherPlayer {
public: // size unknown, at least 0xA4
	uint8 m_number;
	tNetTime m_time; // 0x2
	uint8 unk_6[0x26];
	int32 unk_2C, unk_30;
	base::cStringT<char> m_name; // 0x34
	uint8 unk_3C[4];
	struct tLatency { // 0x40, name ours
		float m_sum; // in seconds
		int32 unk_4, unk_8;
		uint32 m_count; // 0xC
	} m_latency;
	uint8 unk_50[0x44];
	_STL::map<int32, cNetPedStates *> m_states; // 0x94, the things of this player
	~cNetOtherPlayer();  // 0x31B6A0
	void SetTime();   // 0x31B830
	uint8 GetNumber() { return m_number; }
	bool unk_31B868();
};
// size 0x2C, pointer at 0x48F524, vtable 0x490C60
class cNetOtherPlayers : public base::cSingleton<cNetOtherPlayers> {
public:
	int32 unk_C;
	void (*m_deletePlayer)(cNetOtherPlayer *player); // 0x10
	_STL::vector<cNetOtherPlayer *> m_players; // 0x14
	int32 m_nPeerGroup; // 0x24, name of the Lua function TeamPeerGroup
	int32 unk_28;
	cNetOtherPlayers();  // 0x31B8A8
	virtual ~cNetOtherPlayers(); // 0x31B8F0
	void RemoveAll();  // 0x31B9A0
	void Remove(uint8 number); // 0x31BA18
	cNetOtherPlayer *Find(uint8 number); // 0x31BB00
	cNetOtherPlayer *Get(uint8 n); // 0x31BB68
	uint8 GetNumPlayers() { return m_players.size(); }
	bool unk_31BC00(int32 number);
};
