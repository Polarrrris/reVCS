// The root of the tweak values (0x30B2D0 to 0x30B3F3, new in VCS). All names ours
#include "formats.h"
#include "tweaker.h"

cTweakGroup::cTweakGroup(const char *name, float x, float y)
{
	m_x = x;
	m_y = y;
	unk_8 = 0;
	unk_C = 0;
	unk_20 = 0;
	m_name = name;
	unk_2C = 0;
}

cTweakGroup *gpAllTweakers = new cTweakGroup("All Tweakers", 8.0f, 8.0f);
