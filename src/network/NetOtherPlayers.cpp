// The other players of a network game (0x31B6A0 to 0x31BCC7, new in VCS, a remainder of the PSP version). All names
// ours
#include "tostring.h"
#include "notext.h"
#include "netplayers.h"
#include "multiplayer.h"

//! GUESS: nothing uses this any more, only its constructor is left
base::cStringT<char> gUnk6EDE10("PSP build only");

extern int32 unk_4891b0; // only ever written: 1 while things are removed that the other players know

cNetOtherPlayer::~cNetOtherPlayer()
{
	while (m_states.size() != 0) {
		if (m_states.begin()->second) { // the destructor takes it out of the map
			unk_4891b0 = 1;
			delete m_states.begin()->second;
			unk_4891b0 = 0;
		} else {
			_STL::map<int32, cNetPedStates *>::iterator i = m_states.begin();
			m_states.erase(i);
		}
	}
	m_states._M_destroy();
}

void
cNetOtherPlayer::SetTime()
{
	m_time = gNetGame.GetLocalPlayer()->GetTime();
}

bool
cNetOtherPlayer::unk_31B868()
{
	if (m_number == gNetGame.GetLocalPlayer()->GetNumber())
		return true;
	if (!unk_2C)
		return false;
	return unk_30 == 0;
}

cNetOtherPlayers::cNetOtherPlayers() : unk_C(0), m_deletePlayer(nil), m_nPeerGroup(-99), unk_28(-99)
{
	m_players.clear();
}

cNetOtherPlayers::~cNetOtherPlayers() { RemoveAll(); }

void
cNetOtherPlayers::RemoveAll()
{
	while (!m_players.empty())
		Remove(m_players.front()->m_number);
	m_players.clear();
}

void
cNetOtherPlayers::Remove(uint8 number)
{
	gNetGame.GetLocalPlayer()->RemoveReceiver(number);
	for (_STL::vector<cNetOtherPlayer *>::iterator i = m_players.begin(); i != m_players.end(); ++i) {
		cNetOtherPlayer *player = *i;
		if (player->m_number == number) {
			if (m_deletePlayer) {
				player->~cNetOtherPlayer();
				(*m_deletePlayer)(player);
			} else
				delete player;
			m_players.erase(i);
			break;
		}
	}
}

cNetOtherPlayer *
cNetOtherPlayers::Find(uint8 number)
{
	for (uint8 i = 0; i < m_players.size(); i++)
		if (m_players[i]->m_number == number)
			return m_players[i];
	return nil;
}

cNetOtherPlayer *
cNetOtherPlayers::Get(uint8 n)
{
	if (n >= m_players.size())
		return nil;
	int32 count = 0;
	for (uint32 i = 0; i < m_players.size(); i++) {
		if (count == n && m_players[i])
			return m_players[i];
		if (m_players[i])
			count++;
	}
	return nil;
}

bool
cNetOtherPlayers::unk_31BC00(int32 number)
{
	cNetOtherPlayer *player = Find(number);
	if (!player)
		return false;
	return player->unk_31B868();
}

// always false: nothing of it is left in this version
bool
cUnk48F520::unk_31BC60()
{
	return false;
} // 0x31BC60
