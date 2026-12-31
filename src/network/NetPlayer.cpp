// The receivers of the messages in a network game (0x366008 to 0x3663FF, new in VCS, a remainder of the PSP version). A
// receiver is the number of a player, -1 for all, or the number of a set of players. All names ours
#include "tostring.h"
#include "notext.h"
#include "netmessages.h"
#include "netped.h"
#include "stlalgo.h"

tNetReceivers *
cNetPlayer::FindReceivers(int32 id)
{
	uint32 n = m_receivers.size();
	for (uint32 i = 0; i < n; i++)
		if (m_receivers[i].m_id == id)
			return &m_receivers[i];
	return nil;
}

bool
cNetPlayer::HasReceivers(int32 id)
{
	for (uint32 i = 0; i < m_receivers.size(); i++)
		if (m_receivers[i].m_id == id)
			return true;
	return false;
}

void
cNetPlayer::RemoveReceiver(int32 id, int32 player)
{
	if (IsReceiver(id, player)) {
		tNetReceivers *receivers = FindReceivers(id);
		receivers->m_players.erase(
			_STL::remove(receivers->m_players.begin(), receivers->m_players.end(), player), receivers->m_players.end());
		FindSameReceivers();
	}
}

void
cNetPlayer::RemoveReceiver(int32 player)
{
	for (uint32 i = 0; i < m_receivers.size(); i++)
		RemoveReceiver(m_receivers[i].m_id, player);
}

void
cNetPlayer::FindSameReceivers()
{
	for (tNetReceivers *i = m_receivers.begin(); i != m_receivers.end(); ++i) {
		i->m_nSame = -1;
		for (tNetReceivers *j = m_receivers.begin(); j != i; ++j)
			if (i->m_players == j->m_players) {
				i->m_nSame = j - m_receivers.begin();
				break;
			}
	}
}

bool
cNetPlayer::IsReceiver(int32 id, int32 player)
{
	if (id == player || id == -1)
		return true;
	if (!HasReceivers(id))
		return false;
	const tNetReceivers *receivers = FindReceivers(id);
	return _STL::find(receivers->m_players.begin(), receivers->m_players.end(), player) != receivers->m_players.end();
}

// messages of the network game, only registered; names ours
static cNetMessageType gNetMsgAck("ACK", 1);
static cNetMessageType gNetMsgInfo("INFO", 2);
