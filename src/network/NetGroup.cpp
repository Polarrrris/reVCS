// The groups of a network game: a set of players and the things that these see (0x1ADC18 to 0x1AE123, new in VCS, a remainder of the PSP version).
// All names ours
#include "netped.h"
#include "stlalgo.h"

void
cNetGroup::Add(cNetPedStates *thing)
{
	m_things.push_back(thing);
	thing->SetGroup(this);
}

void
cNetGroup::Remove(cNetPedStates *thing)
{
	m_removed.push_back(_STL::make_pair(gNetGame.GetLocalPlayer()->GetTime(), thing->GetNumber()));
	thing->SetGroup(nil);
	m_things.erase(_STL::remove(m_things.begin(), m_things.end(), thing), m_things.end());
}

static bool
IsPlayer(int32 number, const tNetGroupPlayer &player)
{
	return number == player.m_number;
}

bool
cNetGroup::HasPlayer(int32 number)
{
	tNetGroupPlayer *first = m_players.begin(), *last = m_players.end();
	return _STL::find_if(first, last, boost::bind(&IsPlayer, number, boost::arg<1>())) != m_players.end();
}
