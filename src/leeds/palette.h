// The colours of the resource image (new in VCS): three bytes each. The vehicle colours start at 128. Names ours
#pragma once
#include "singleton.h"
#include "rgba.h"
// size 0x10 ok, instance at 0x48F04C, CreateInstance 0x46FF70, vtable 0x48F058
class cColourPalette : public base::cSingleton<cColourPalette> {
public:
	struct tColour {
		uint8 r, g, b;
	};
	tColour *m_colours; // 0xC ok, set by LoadResourceImage
	void SetData(void *colours); // 0x3297A8
	CRGBA GetColour(int32 n)
	{
		tColour &c = m_colours[n];
		return CRGBA(c.r, c.g, c.b, 255);
	}
};
