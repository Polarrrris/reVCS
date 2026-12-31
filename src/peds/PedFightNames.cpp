// Two constants of the fights. In the original they stand between the texts of a parser for the fight moves, which is
// not in the game; name of the file ours
#include "types.h"

extern const float gfHoldDistance;
extern const int32 aKeyFlags[];

const float gfHoldDistance = 0.5f; // 0x4AC864
// 0x4ACA78
const int32 aKeyFlags[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 32, 0, 0, 0, 0, 0, 1, 2, 4, 8, 16, 64, 128,
	256, 512, 1024 };
