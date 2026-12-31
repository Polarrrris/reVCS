// Numbers as text. Only the formats are proven: "%i" and the three of formats.h stand in the constants of every second
// file, so they come from inline functions of headers that nearly nobody calls. All names are ours.
// Many files include these headers without using them, as the original did: see tools/README.md
#pragma once
#include "types.h"
extern "C" int sprintf(char *buf, const char *format, ...);
inline void
IntToText(char *text, int32 value)
{
	sprintf(text, "%i", value);
}
