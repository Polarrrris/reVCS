// The groups of a network game: a set of players and the things that these see (0x1AD900 to 0x1B0567, new in VCS, a
// remainder of the PSP version). All names ours
#include "tostring.h"
#include "notext.h"
#include "formats.h"
#include "tinyxml.h"
#include "netmessages.h"
#include "netplayerstates.h"
#include "netblips.h"
#include "net2d.h"
#include "netpickup.h"
#include "netplayers.h"
#include "radar.h"
#include "timer.h"
#include "stlalgo.h"

extern cNetMessageType gNetMsgGameState, gNetMsgAckEntityCreate; // 0x710CD8, 0x6EE280
void LuaRenameStates(int32 player, int32 number, int32 newPlayer, int32 newNumber); // 0x42BEB8

// A ped of another player. The VCS of this console has nothing of it any more
class cNetPedObjectStates : public tNetStates<cNetObjectStates, cNetPedState, 1, PedType> {
public: // vtable 0x48FE58, its base 0x48FED8, size 0x110
	tNetTime unk_98;
	uint8 unk_9C[0x74];
	virtual void SetTime(tNetTime t) {}
	virtual void Record(tNetTime t) {}
	virtual bool Write(cNetWriter *writer, tNetTime t, tNetTime last) { return false; }
	virtual void ExtrapolateLast(cNetState *state, int32 dt) {}
	virtual void Interpolate(cNetState *state, cNetState *next, float t) {}
	virtual void Extrapolate(cNetState *state, int32 dt) {}
	virtual void Read(cNetReader *reader, cNetState *state) {}
	virtual void SetOwner(int32 player, int32 number, tNetTime t) {}
	virtual int32 unk_vt48() { return 0; }
	virtual void unk_vt4C() {}
};

enum {
	NETGROUP_LAST_PART = 0x80,
	NETGROUP_MAX_PART = 0x400,
	NETGROUP_REMOVED = 0xFF, // in place of the kind of a thing
	NETGROUP_NEW_OWNER = 0x80, // with the kind: the owner and the number before follow
};
struct tNetGroupMessage : public cNetWriter {
	uint8 m_type; // 0x2
	uint16 m_group; // 0x4
	uint8 m_part; // 0x6
	uint8 m_data[0x809];
	tNetGroupMessage(uint16 group)
	{
		m_pos = 7;
		m_type = gNetMsgGameState.m_number;
		m_group = group;
		m_part = 0;
	}
};
struct tNetAckEntityMessage : public tNetMessageStart {
	uint16 m_number; // 0x4
	tNetAckEntityMessage(uint16 number)
		: tNetMessageStart(sizeof(tNetAckEntityMessage), gNetMsgAckEntityCreate), m_number(number)
	{
	}
};

extern int32 unk_4891b0; // only ever written: 1 while things are removed that the other players know

cNetGroup::cNetGroup(int32 id) : m_id(id), m_numBytes(0), unk_8(0) {}

cNetGroup::~cNetGroup()
{
	unk_4891b0 = 1;
	RemoveThings(true);
	unk_4891b0 = 0;
	gNetGame.RemoveGroup(m_id);
}

void
cNetGroup::RemoveThings(bool all)
{
	while (!m_things.empty())
		delete m_things.back(); // the destructor takes it out of the list
}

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

void
cNetGroup::AddPlayer(int32 number)
{
	if (HasPlayer(number))
		return;
	m_players.push_back();
	m_players.back().m_number = number;
}

void
cNetGroup::Update(int32 active)
{
	if (!gNetGame.m_nIsOnline)
		return;
	if (!active)
		RemoveThings(false);
	tNetTime now = gNetGame.GetLocalPlayer()->GetTime();
	m_numBytes -= CTimer::GetTimeStep() * 400.0f;
	if (m_numBytes >= 0)
		return;
	m_numBytes = 0;
	tNetGroupMessage message(m_id);
	m_time = now;
	_STL::vector<tNetGroupPlayer>::iterator i = m_players.begin();
	if (i != m_players.end()) {
		// the last time from which all players have the states
		_STL::deque<tNetTime> times(i->m_times);
		for (++i; i != m_players.end(); ++i) {
			_STL::deque<tNetTime>::iterator a, b, out;
			for (a = out = times.begin(), b = i->m_times.begin(); a != times.end() && b != i->m_times.end();) {
				if (*a < *b)
					++a;
				else if (*b < *a)
					++b;
				else {
					*out++ = *a++;
					++b;
				}
			}
			times.erase(out, times.end());
			if (times.empty())
				break;
		}
		if (!times.empty()) {
			m_time = times.back();
			if (now - m_time > 30) { // too long ago: everything again
				m_time = now;
				for (_STL::vector<_STL::pair<tNetTime, int32> >::iterator i = m_removed.begin(); i != m_removed.end();
					++i)
					i->second &= 0x7FFFFFFF;
			}
			for (i = m_players.begin(); i != m_players.end(); ++i) {
				_STL::deque<tNetTime>::iterator j = i->m_times.begin();
				while (j != i->m_times.end() && *j < m_time)
					++j;
				if (j == i->m_times.end() && j != i->m_times.begin())
					--j;
				i->m_times.erase(i->m_times.begin(), j);
			}
		}
	}
	tNetTime shown = now - gNetGame.m_delay;
	if (gNetGame.m_nIsOnline && m_time < shown)
		shown = m_time;
	message.WriteUint16(m_time.time);
	uint16 start = message.m_pos;
	message.WriteUint8(m_acks.size());
	for (_STL::vector<tNetGroupAck>::iterator i = m_acks.begin(); i != m_acks.end(); ++i) {
		message.WriteUint8(i->m_player);
		message.WriteUint16(i->m_time.time);
	}
	m_acks.erase_elements();
	for (_STL::vector<cNetPedStates *>::iterator i = m_things.begin(); i != m_things.end(); ++i) {
		cNetPedStates *states = *i;
		states->DropStatesBefore(shown);
		if (!m_players.empty() && !states->GetUnk1()) {
			uint16 pos = message.m_pos;
			uint32 interval = 4000;
			if (states->GetKind() == NETKIND_PICKUP)
				interval = (states->GetNumber() & 63) * 64 + 2000;
			bool written;
			bool all = m_time >= now || m_time < states->GetFirstTime() || now - states->GetSentTime() >= interval;
			if (all) {
				message.WriteUint16(states->GetNumber() | 0x8000);
				uint8 kind = states->GetKind();
				if (states->GetLastPlayer() != -1)
					kind |= NETGROUP_NEW_OWNER;
				message.WriteUint8(kind);
				if (kind & NETGROUP_NEW_OWNER) {
					message.WriteInt8(states->GetLastPlayer());
					message.WriteUint16(states->GetLastNumber());
				}
				written = states->Write(&message, now, GetTimeBefore(states->GetFirstTime()));
				states->SetSentTime(now);
			} else {
				message.WriteUint16(states->GetNumber() & 0x7FFF);
				states->m_nLastPlayer = -1;
				written = states->Write(&message, now, m_time);
				if (written)
					states->SetSentTime(now);
			}
			if (!written) {
				states->Confirm(now);
				message.SetPos(pos);
			} else {
				const char *names[] = { "plyr", "ped ", "car ", "bike", "heli", "blip", "text", "pick" };
			}
			if (message.m_pos > NETGROUP_MAX_PART) {
				uint16 end = message.m_pos;
				message.SetPos(pos);
				m_numBytes += message.GetPos();
				message.SetPos(start + end - pos);
				memmove((uint8 *)&message + start, (uint8 *)&message + pos, end - pos);
				message.m_part++;
			}
		}
	}
	if (!m_players.empty()) {
		for (_STL::vector<_STL::pair<tNetTime, int32> >::iterator i = m_removed.begin(); i != m_removed.end();) {
			uint16 pos = message.m_pos;
			uint32 sent = (uint32)i->second >> 31;
			message.WriteUint16(i->second | 0x8000);
			message.WriteUint8(NETGROUP_REMOVED);
			if (!sent) {
				i->first = now;
				i->second |= 0x80000000;
			}
			if (sent && m_time < now && i->first < m_time)
				m_removed.erase(i);
			else if (m_id == gNetGame.GetLocalPlayer()->GetNumber())
				m_removed.erase(i);
			else
				++i;
			if (message.m_pos > NETGROUP_MAX_PART) {
				uint16 end = message.m_pos;
				message.SetPos(pos);
				m_numBytes += message.GetPos();
				message.SetPos(start + end - pos);
				memmove((uint8 *)&message + start, (uint8 *)&message + pos, end - pos);
				message.m_part++;
			}
		}
		message.m_part |= NETGROUP_LAST_PART;
		m_numBytes += message.m_pos;
	} else {
		for (_STL::vector<_STL::pair<tNetTime, int32> >::iterator i = m_removed.begin(); i != m_removed.end();)
			m_removed.erase(i);
	}
	if (!active && m_things.empty() && m_removed.empty())
		delete this;
}

void
cNetGroup::Receive(int32 player, tNetTime time, cNetReader *reader)
{
	{
		tNetTime sent = reader->ReadUint16();
		uint32 n = 0;
		while (n < m_players.size() && m_players[n].m_number != player)
			n++;
		if (n >= m_players.size())
			return;
		if (!cNetOtherPlayers::Instance()->unk_31BC00(player))
			return;
		if (m_players[n].m_lastTime < time) {
			m_players[n].m_lastTime = time;
			m_players[n].m_parts = 0;
			m_players[n].m_allParts = 0xFFFFFFFF;
		}
		tNetPart header = reader->m_part;
		int32 part = header.m_number;
		if (time != m_players[n].m_lastTime)
			return;
		if (m_players[n].m_parts & 1 << part)
			return;
		uint32 last = header.m_bLast;
		if (last)
			m_players[n].m_allParts = (1 << part + 1) - 1;
		m_players[n].m_parts |= 1 << part;
		if (part == 0) {
			int32 count = reader->ReadUint8();
			while (count--) {
				uint8 number = reader->ReadUint8();
				tNetTime acked = reader->ReadUint16();
				if (number == gNetGame.GetLocalPlayer()->GetNumber()) {
					_STL::deque<tNetTime> &times = m_players[n].m_times;
					times.push_back(acked);
					_STL::deque<tNetTime>::reverse_iterator a = times.rbegin();
					_STL::deque<tNetTime>::reverse_iterator b = a + 1;
					while (b != times.rend() && *b > *a)
						_STL::swap(*a++, *b++);
					while (times.size() > 30)
						times.pop_front();
					int32 delay = gNetGame.GetLocalPlayer()->GetTime() - acked;
				}
			}
		}
		m_players[n].m_time = sent;
		while (!reader->IsAtEnd()) {
			uint16 id = reader->ReadUint16();
			if (!(id & 0x8000))
				return;
			uint8 kind = reader->ReadUint8();
			id &= 0x7FFF;
			if (kind == NETGROUP_REMOVED)
				unk_4891b0 = 0;
			else {
				int32 lastNumber = 0, lastPlayer = 0;
				if (kind & NETGROUP_NEW_OWNER) {
					lastPlayer = reader->ReadUint8();
					lastNumber = reader->ReadUint16();
					kind &= 0x7F;
					unk_4891b0 = 0;
				}
				cNetPedStates *states;
				switch (kind) {
				case NETKIND_PLAYER: states = new cNetPlayerStates; break;
				case NETKIND_CAR: states = new cNetCarStates; break;
				case NETKIND_BIKE: states = new cNetBikeStates; break;
				case NETKIND_PED: states = new cNetPedObjectStates; break;
				case NETKIND_BLIP: states = new cNetBlipStates; break;
				case NETKIND_TEXT_SPRITE: states = new cNetTextSpriteStates; break;
				case NETKIND_METER: states = new cNetMeterStates; break;
				case NETKIND_PICKUP: states = new cNetPickupStates; break;
				case NETKIND_BOAT: states = new cNetBoatStates; break;
				case NETKIND_HELI: states = new cNetHeliStates; break;
				case NETKIND_AIRPLANE: states = new cNetAirplaneStates; break;
				case NETKIND_BICYCLE: states = new cNetBicycleStates; break;
				case NETKIND_QUAD: states = new cNetQuadStates; break;
				default: return;
				}
				states->SetPlayerAndNumber(player, id);
				cNetObjectStates *object = states && states->IsA(ObjectType) ? (cNetObjectStates *)states : nil;
				if (object)
					tNetAckEntityMessage message(id);
				LuaRenameStates(lastPlayer, lastNumber, states->GetPlayerIndex(), states->GetNumber());
				states->m_pGroup = this;
				states->Read(reader, states->AddStateAfter(time, time));
				const char *names[] = { "plyr", "ped ", "car ", "bike", "heli", "blip", "text", "pick" };
				states->SetTime(gNetGame.GetLocalPlayer()->GetTime());
				if (states->GetKind() == NETKIND_CAR || states->GetKind() == NETKIND_BIKE ||
					states->GetKind() == NETKIND_PED) {
					CNetEntity *entity = ((cNetObjectStates *)states)->m_pNetEntity;
					if ((entity->m_nNetFlags >> 1) & 1)
						CRadar::Instance()->unk_117E28(states->GetPlayerIndex(), states->GetNumber());
				}
			}
		}
		if (m_players[n].m_parts == m_players[n].m_allParts) {
			_STL::vector<tNetGroupAck>::iterator i = m_acks.begin();
			while (i != m_acks.end() && i->m_player != player)
				++i;
			if (i == m_acks.end())
				m_acks.push_back(tNetGroupAck(player, time));
			else if (i->m_time < time)
				i->m_time = time;
		}
	}
}
