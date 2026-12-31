// The halos of the Lua scripts (0x2283A8 and after, new in VCS, a remainder of the PSP version). Names ours
#include "netped.h"
#include "world.h"

cNetHalos::cNetHalos() : m_nextId(0) {}

int32
cNetHalos::Add(const CVector &pos, const CVector &scale, float radius, uint32 colour)
{
	int32 id = m_nextId;
	m_nextId = (m_nextId + 1) & 0x7FFF;
	m_halos.push_back(new cNetHalo(id, pos, scale, radius, colour));
	return id;
}

void
cNetHalos::Remove(int32 id)
{
	for (_STL::vector<cNetHalo *>::iterator i = m_halos.begin(); i != m_halos.end(); ++i) {
		if ((*i)->m_id == id) {
			delete *i;
			m_halos.erase(i);
			return;
		}
	}
}

cNetHalo::cNetHalo(int32 id, const CVector &pos, const CVector &scale, float radius, uint32 colour)
	: m_id(id), m_pos(pos), m_scale(scale), m_radius(radius), m_red(colour >> 16), m_green(colour >> 8), m_blue(colour)
{
	if (m_pos.z <= -100.0f)
		m_pos.z = CWorld::FindGroundZForCoord(m_pos.x, m_pos.y);
}
