// The tree of the tweak values (new in VCS; left over from development, only its root is still made). All names ours
#pragma once
#include "types.h"
#include "stl.h"
#include "basestring.h"
class cTweakGroup {
public: // size 0x30
	float m_x, m_y;
	int32 unk_8, unk_C;
	_STL::vector<cTweakGroup *> m_children; // 0x10
	int32 unk_20;
	base::cStringT<char> m_name; // 0x24
	int32 unk_2C;
	cTweakGroup(const char *name, float x, float y); // 0x30B2D0
};
extern cTweakGroup *gpAllTweakers; // 0x520EE0
