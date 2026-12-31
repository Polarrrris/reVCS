// Output for the developers, empty in the game
#include "tostring.h"
#include "types.h"

class CDebug { // as in Vice City
public:
	static int16 ms_nCurrentTextLine; // 0x4CD32C, never read
};
int16 CDebug::ms_nCurrentTextLine;

void
DebugInitTextBuffer()
{
	CDebug::ms_nCurrentTextLine = 0;
} // 0x1F2EA8
void
unk_1F2EB0()
{
}
