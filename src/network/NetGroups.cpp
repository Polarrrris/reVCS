// The groups of the network game by their numbers (0x21BF50 to 0x21C1DB, new in VCS, a remainder of the PSP version).
// All names ours
#include "tostring.h"
#include "netped.h"

cNetGroup *
cNetGroups::Find(int32 id)
{
	_STL::map<int32, cNetGroup *>::iterator i = m_items.lower_bound(id);
	if (i == m_items.end() || i->second->m_id != id) {
		i = m_items.insert(i, _STL::make_pair(id, (cNetGroup *)new cNetGroupOfAll(id)));
		i->second->AddPlayers();
	}
	return i->second;
}

void
cNetGroups::Remove(uint32 id)
{
	m_items.erase(id);
}
