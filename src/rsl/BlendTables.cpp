// Two tables of 256 bytes that nobody reads (0x332FF8), called with the start of the display library. The indices look
// like pairs of blend functions (source << 4 | destination, 4 = source alpha, 5 = inverse ...). Names ours
#include "types.h"

class cBlendTables {
public:
	static uint8 ms_a[256], ms_b[256];
};
uint8 cBlendTables::ms_a[256]; // 0x670A98
uint8 cBlendTables::ms_b[256]; // 0x670B98

void
InitCharTables()
{
	for (uint32 i = 0; i < 256; i++) {
		cBlendTables::ms_a[i] = 0;
		cBlendTables::ms_b[i] = 0;
	}
	cBlendTables::ms_a[0x45] = 1;
	cBlendTables::ms_a[0x55] = 1;
	cBlendTables::ms_a[0x56] = 1;
	cBlendTables::ms_a[0x66] = 1;
	cBlendTables::ms_a[0x47] = 1;
	cBlendTables::ms_a[0x67] = 1;
	cBlendTables::ms_a[0x77] = 1;
	cBlendTables::ms_a[0x78] = 1;
	cBlendTables::ms_a[0x88] = 1;
	cBlendTables::ms_b[0x44] = 1;
	cBlendTables::ms_b[0x45] = 1;
	cBlendTables::ms_b[0x55] = 1;
	cBlendTables::ms_b[0x56] = 1;
	cBlendTables::ms_b[0x66] = 1;
	cBlendTables::ms_b[0x67] = 1;
	cBlendTables::ms_b[0x77] = 1;
	cBlendTables::ms_b[0x87] = 1;
	cBlendTables::ms_b[0x68] = 1;
	cBlendTables::ms_b[0x78] = 1;
	cBlendTables::ms_b[0x88] = 1;
}
