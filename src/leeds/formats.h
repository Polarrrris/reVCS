// See tostring.h
#pragma once
#include "tostring.h"
inline void
FloatToText2(char *text, float value)
{
	sprintf(text, "%.2f", value);
}
inline void
FloatToText3(char *text, float value)
{
	sprintf(text, "%.3f", value);
}
inline void
DecimalToText(char *text, int32 value)
{
	sprintf(text, "%d", value);
}
