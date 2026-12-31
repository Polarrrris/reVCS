// cParticleSystemMgr (0x3B9938 to 0x3B9997), a file of its own as in Vice City
#include "types.h"
#include "particle.h"

cParticleSystemMgr::cParticleSystemMgr() {}

void
cParticleSystemMgr::Initialise()
{
	for (int32 i = 0; i < MAX_PARTICLES; i++)
		m_aParticles[i].m_pParticles = nil;
}

cParticleSystemMgr mod_ParticleSystemManager; // 0x70F318
