// The queue of the states of one thing in a network game (0x38E168 to 0x3905EB, new in VCS, a remainder of the PSP
// version). The things of the other players are shown a little later than they are received, so that there usually are
// two states to interpolate between. All names ours
#include "tostring.h"
#include "netped.h"
#include "world.h"

int32 unk_4891b0 = 0; // only ever written: 1 while things are removed that the other players know
inline void *
StatesType()
{
	return (void *)StatesType;
}

bool
cNetZones::IsInside(CVector pos)
{
	tZone *zone = m_zones;
	for (int32 i = 0; i < m_count; i++, zone++) {
		if (pos.x >= zone->m_minX && pos.x <= zone->m_maxX && pos.y >= zone->m_minY && pos.y <= zone->m_maxY)
			return true;
	}
	return false;
}

cNetPedStates::cNetPedStates()
	: unk_1(0), m_nLastPlayer(-1), m_nPlayer(gNetGame.GetLocalPlayer()->GetNumber()), m_bExact(false),
	  m_nLastNumber(0xFFFF), m_nNumber(0), m_time(gNetGame.GetLocalPlayer()->GetTime()),
	  m_startTime(gNetGame.GetLocalPlayer()->GetTime()), m_pCurrent(nil), m_pGroup(nil), m_pEntity(nil)
{
	if (gNetGame.IsActive())
		m_sentTime = gNetGame.GetLocalPlayer()->GetTime();
}

void
cNetPedStates::unk_vt50()
{
}

void
cNetPedStates::SetPlayerAndNumber(uint16 player, uint16 number)
{
	m_nPlayer = player;
	m_nNumber = number;
}

cNetPedStates::~cNetPedStates()
{
	cNetGame &game = gNetGame;
	if (m_pGroup && m_nPlayer == game.m_pLocalPlayer->m_number)
		m_pGroup->Remove(this);
	if (m_pEntity) {
		CWorld::Remove(m_pEntity);
		delete m_pEntity;
	}
}

void
cNetPedStates::SetTime(tNetTime t)
{
	m_time = t;
	while (!m_shown.empty() && m_shown.front().first < m_time - gNetGame.m_delay) {
		DeleteState(m_shown.front().second);
		m_shown.pop_front();
	}
	bool exact;
	m_pCurrent = Find(t, &exact);
	m_bExact = exact;
}

void
cNetPedStates::Clear()
{
	for (tQueue::iterator i = m_states.begin(); i != m_states.end(); ++i)
		DeleteState((*i).second);
	for (tQueue::iterator j = m_shown.begin(); j != m_shown.end(); ++j)
		DeleteState((*j).second);
	m_states.clear();
	m_shown.clear();
	m_pCurrent = nil;
	m_bExact = false;
}

cNetState *
cNetPedStates::FindExact(tNetTime time)
{
	tQueue::iterator i = m_states.begin();
	while (i != m_states.end() && (*i).first != time)
		++i;
	return (*i).second;
}

// The state at a time: a received one, or one made of the two around it, or the last one moved on
cNetState *
cNetPedStates::Find(tNetTime time, bool *exact)
{
	tQueue::iterator shown = m_shown.end();
	while (shown != m_shown.begin()) {
		--shown;
		if ((*shown).first < time) {
			++shown;
			break;
		}
	}

	tNetTime from;
	cNetState *state = nil;
	int32 delay = 0;
	if (shown != m_shown.end())
		if ((*shown).first == time) {
			if (exact)
				*exact = true;
			return (*shown).second;
		}

	tQueue::reverse_iterator i = m_states.rbegin();
	while (i != m_states.rend() && (*i).first > time)
		++i;
	if (i != m_states.rend()) {
		bool same = (*i).first == time;
		if (same) {
			if (exact)
				*exact = false;
			return (*i).second;
		}
		//! GUESS: same is always false here; that a flag is tested is certain, which one is not
		if (i == m_states.rbegin() || same) {
			delay = m_startTime - (*i).first;
			from = m_startTime;
			state = (*i).second;
		} else {
			from = (*i).first;
			state = (*i).second;
		}
	}
	if (exact)
		*exact = true;
	if (state == nil)
		return m_states.front().second;

	cNetState *result = CloneState(state);
	m_shown.insert(shown, tEntry(time, result));
	if (delay)
		Extrapolate(result, delay);
	if (i != m_states.rbegin()) {
		--i;
		float t = float(time - from) / float((*i).first - from);
		Interpolate(result, (*i).second, t);
	} else {
		int32 dt = time - from;
		if (dt)
			ExtrapolateLast(result, dt);
	}
	return result;
}

void
cNetPedStates::AddState(tNetTime time, cNetState *state)
{
	if (!m_states.empty() && m_startTime >= time) {
		DeleteState(state);
		return;
	}
	DropStates(time, time + 1);
	m_states.push_back(tEntry(time, state));
}

void
cNetPedStates::SetOwner(int32 player, int32 number, tNetTime t)
{
	m_pGroup = nil;
	m_nLastPlayer = m_nPlayer;
	m_nLastNumber = m_nNumber;
	m_nPlayer = player;
	m_nNumber = number;
	m_time = t;
	m_startTime = t;
	Clear();
}

void
cNetPedStates::KeepLastState()
{
	if (!m_states.empty()) {
		tQueue::iterator last = m_states.end();
		m_states.erase(m_states.begin(), --last);
	}
}

void
cNetPedStates::SetGroup(cNetGroup *group)
{
	if (group == m_pGroup)
		return;
	bool same = false; // the same players see it
	cNetGroup *old = m_pGroup;
	if (old) {
		m_pGroup = nil;
		old->Remove(this);
		if (group)
			same = old->m_players.size() == group->m_players.size();
		for (uint32 i = 0; i < old->m_players.size(); i++) {
			uint8 number = old->m_players[i].m_number;
			if (group == nil || !group->HasPlayer(number))
				same = false;
		}
	}
	if (!same)
		KeepLastState();
	m_pGroup = group;
}

void
cNetPedStates::DropStates(tNetTime last, tNetTime t)
{
	if (last >= t)
		DropStatesBefore(t);
}

void
cNetPedStates::DropStatesBefore(tNetTime t)
{
	if (m_time < t)
		t = m_time;
	while (m_states.size() >= 2 && m_states.front().first < t) {
		if (m_pCurrent == m_states.front().second)
			m_pCurrent = nil;
		DeleteState(m_states.front().second);
		m_states.pop_front();
	}
}

// keeps the queue in order
static void
InsertSorted(cNetPedStates::tQueue &queue, const cNetPedStates::tEntry &entry)
{
	cNetPedStates::tQueue::iterator i = queue.end();
	while (i != queue.begin() && i[-1] >= entry)
		--i;
	queue.insert(i, entry);
}

cNetState *
cNetPedStates::AddStateAfter(tNetTime time, tNetTime last)
{
	cNetState *state;
	DropStates(time, last);
	bool later = last < time;
	if (later) {
		tQueue::iterator i = m_states.begin();
		while (i + 1 != m_states.end() && last >= i[1].first)
			++i;
		state = CloneState((*i).second);
		Extrapolate(state, time - (*i).first);
	} else
		state = NewState();
	InsertSorted(m_states, tEntry(time, state));
	m_bCollisionSent = 0;
	return state;
}

void
cNetPedStates::Extrapolate(cNetState *state, int32 dt)
{
}

void
cNetPedStates::ExtrapolateLast(cNetState *state, int32 dt)
{
	Extrapolate(state, dt);
}

void
cNetPedStates::Interpolate(cNetState *state, cNetState *next, float t)
{
}

void
cNetPedStates::Record(tNetTime t)
{
	AddState(t, CloneState(Find(t, nil)));
}

void
cNetPedStates::Confirm(tNetTime time)
{
	tQueue::reverse_iterator i = m_states.rbegin();
	while (i != m_states.rend() && (*i).first != time)
		++i;
	if (i != m_states.rend())
		(*i).second->m_bReceived = 1;
}

int32
cNetPedStates::unk_vt48()
{
	return 1;
}

void
cNetPedStates::unk_vt4C()
{
	unk_1 = 1;
}
