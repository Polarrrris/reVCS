// Holds the player back when it swims too far to the east (0x1aaa90-0x1aad80). Names ours
#include "formats.h"
#include "ped.h"

#define NUM_BORDER_POINTS 7
CVector2D gWaterBorder[NUM_BORDER_POINTS]; // 0x4E5CB0, from south to north
float fWaveWindOffset = 0.0f; // 0x48651C, name ours
// strength of the push, 0..1; -1: long distance swimming is allowed (CommandTogglePlayerLongDistanceSwimming)
float gfUnk486520 = 0.0f;
static float gPushDistance = 40.0f; // 0x486524
static float gPushForce = 8.0f;  // 0x486528
static float gPushSmoothing = 0.1f; // 0x48652C

void
unk_1AAA90() // 0x1aaa90, called by CGame
{
	gWaterBorder[0].x = -500.0f;
	gWaterBorder[0].y = -2000.0f;
	gWaterBorder[1].x = -500.0f;
	gWaterBorder[1].y = -1010.0f;
	gWaterBorder[2].x = -108.0f;
	gWaterBorder[2].y = -600.0f;
	gWaterBorder[3].x = -108.0f;
	gWaterBorder[3].y = -300.0f;
	gWaterBorder[4].x = -380.0f;
	gWaterBorder[4].y = 380.0f;
	gWaterBorder[5].x = -70.0f;
	gWaterBorder[5].y = 1515.0f;
	gWaterBorder[6].x = -70.0f;
	gWaterBorder[6].y = 2000.0f;
}

void
PushSwimmerBack(CPed *ped) // 0x1aab38, called by CPed::ProcessControl for the player
{
	if (gfUnk486520 > -1.0f) {
		bool bInWater = ped->bIsInWater;
		if (bInWater) {
			CVector2D pos = ped->GetPosition();
			CVector2D *point = gWaterBorder;
			for (int32 i = 0; i < NUM_BORDER_POINTS - 1; i++, point++) {
				CVector2D from(point[0].x, point[0].y);
				CVector2D to(point[1].x, point[1].y);
				if (from.y <= pos.y && pos.y <= to.y) {
					float border = from.x + (pos.y - from.y) / (to.y - from.y) * (to.x - from.x);
					if (border - gPushDistance < pos.x) {
						float push = border - pos.x;
						push = (push - gPushDistance) / gPushDistance;
						ped->ApplyMoveForce(gPushForce * (push = ClampR(push, -1.0f, 1.0f)), 0.0f, 0.0f);
						gfUnk486520 = -push;
					}
				}
			}
		} else
			gfUnk486520 = 0.0f;
		fWaveWindOffset += (gfUnk486520 - fWaveWindOffset) * gPushSmoothing;
	} else {
		gfUnk486520 = -1.0f;
		fWaveWindOffset = 0.0f;
	}
}
