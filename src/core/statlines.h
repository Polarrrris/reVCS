// Statistics page of the menu. Parameter meaning proven by BuildStatLine
#pragma once
#include "text.h"
#include "frontend.h"
// names ours; order = jump tables 4b1710/4b1730
enum eStatType { STAT_INT, STAT_FLOAT, STAT_PERCENT, STAT_MONEY, STAT_DEGREES, STAT_PERCENT_FLOAT };
extern char gStatString[256];  // 427890, name ours
extern uint16 gUString[256];  // 427990
extern uint16 gUString2[256];  // 427b90, name ours
void AsciiToUnicode(const char *src, uint16 *dst);
uint16 *UnicodeStrcat(uint16 *dst, const uint16 *src);
// both return something: proven by the register use of the callers
uint16 *UnicodeStrcpy(uint16 *dst, const uint16 *src);
char *UnicodeToAscii(uint16 *src);
char *UnicodeToAnsi(uint16 *src);
