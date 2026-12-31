// The waypoints of the Lua scripts (0x3590A8 to 0x359B9F, new in VCS, a remainder of the PSP version). Names ours
#include "tostring.h"
#include "netmessages.h"
#include "navarrow.h"
#include "world.h"

cNetWaypoints::cNetWaypoints() : m_nextId(0), m_bArrowVisible(true) {}

// messages of the network game
static cNetMessageType gNetMsgSetWaypoint("SETWAYPOINT", 52);
static cNetMessageType gNetMsgClearWaypoint("CLEARWAYPOINT", 53);
static cNetMessageType gNetMsgHitWaypoint("HITWAYPOINT", 54);

struct tNetWaypointMessage : public tNetMessageStart {
	uint16 m_id; // 0x4
	tNetWaypointMessage(uint16 size, const cNetMessageType &type, uint16 id) : tNetMessageStart(size, type), m_id(id) {}
};

struct tNetSetWaypointMessage : public tNetWaypointMessage {
	tNetVector m_pos __attribute__((packed)); // 0x6
	tNetVector m_next __attribute__((packed)); // 0x12
	tNetVector m_scale __attribute__((packed)); // 0x1E
	float m_radius __attribute__((packed)); // 0x2A
	uint32 m_colour __attribute__((packed)); // 0x2E
	float unk_32 __attribute__((packed));
	int32 unk_36 __attribute__((packed));
	int32 unk_3A __attribute__((packed));
	tNetSetWaypointMessage(uint16 id, const CVector &pos, const CVector &next, const CVector &scale, float radius,
		uint32 colour, float f, bool b, int32 i)
		: tNetWaypointMessage(sizeof(tNetSetWaypointMessage), gNetMsgSetWaypoint, id), m_pos(pos), m_next(next),
		  m_scale(scale), m_radius(radius), m_colour(colour), unk_32(f), unk_36(b), unk_3A(i)
	{
	}
};

int32
cNetWaypoints::Set(int32 player, const CVector &pos, const CVector &next, const CVector &scale, float radius,
	uint32 colour, float f, bool b, int32 i)
{
	int32 id = m_nextId;
	m_nextId = (m_nextId + 1) & 0x7FFF;
	m_waypoints[id] = _STL::make_pair(player, 0);
	tNetSetWaypointMessage message(id, pos, next, scale, radius, colour, f, b, i);
	if (player == gNetGame.GetLocalPlayer()->GetNumber())
		ProcessSet(message, player, tNetTime(), true);
	return id;
}

void
cNetWaypoints::SetHit(int32 id)
{
	m_waypoints[id].second = true;
}

void
cNetWaypoints::Remove(int32 id)
{
	int32 player = m_waypoints[id].first;
	if (player != gNetGame.GetLocalPlayer()->GetNumber())
		tNetWaypointMessage message(sizeof(tNetWaypointMessage), gNetMsgClearWaypoint, id);
	else
		RemoveMarker(player, id);
	m_waypoints.erase(id);
}

void
cNetWaypoints::RemoveMarker(int32 player, int32 id)
{
	for (_STL::vector<cNetWaypointMarker *>::iterator i = m_markers.begin(); i != m_markers.end(); ++i) {
		if ((*i)->m_player == player && (*i)->m_id == id) {
			delete *i;
			m_markers.erase(i);
			return;
		}
	}
}

void
cNetWaypoints::ProcessHit(const tNetWaypointMessage &message, int32 player, const tNetTime &time, bool b)
{
	SetHit(message.m_id);
}

void
cNetWaypoints::ProcessClear(const tNetWaypointMessage &message, int32 player, const tNetTime &time, bool b)
{
	RemoveMarker(player, message.m_id);
}

void
cNetWaypoints::ProcessSet(const tNetSetWaypointMessage &message, int32 player, const tNetTime &time, bool b)
{
	m_markers.push_back(new cNetWaypointMarker((uint16)player, message.m_id, message.m_pos, message.m_next,
		message.m_scale, message.m_radius, message.m_colour, message.unk_32, message.unk_36, message.unk_3A));
}

void
cNetWaypoints::SetArrowVisible(bool visible)
{
	m_bArrowVisible = visible;
}

cNetWaypointMarker::cNetWaypointMarker(int32 player, int32 id, const CVector &pos, const CVector &next,
	const CVector &scale, float radius, uint32 colour, float f, int32 b, int32 i)
	: m_player(player), m_id(id), m_pos(pos), m_next(next), m_scale(scale), m_radius(radius), m_red(colour),
	  m_green(colour >> 8), m_blue(colour >> 16), m_alpha(colour >> 24), unk_48(f), unk_4C(b), unk_50(i)
{
	if (m_pos.z <= -100.0f)
		m_pos.z = CWorld::FindGroundZForCoord(m_pos.x, m_pos.y);
	if (gNetGame.m_waypoints.m_bArrowVisible == true)
		cNavArrow::SetTarget(m_pos.x, m_pos.y, m_pos.z);
	else
		cNavArrow::ClearTarget();
}
