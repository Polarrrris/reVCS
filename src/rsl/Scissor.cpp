#include "display.h"

void SetScissor(int32 x, int32 y, int32 w, int32 h); // 0x175408

// 0x175408, from the size of the PSP's screen to ours
void
SetScissor(int32 x, int32 y, int32 w, int32 h)
{
	sDisplayRect rect;
	rect.x = x * (640.0f / 480.0f);
	rect.y = y * (448.0f / 272.0f);
	rect.h = h * (448.0f / 272.0f);
	rect.w = w * (640.0f / 480.0f);
	REPLAY(HudClip(&rect.x, &rect.y, &rect.w, &rect.h);)
	SetScissor(0, &rect);
	SetScissor(1, &rect);
	FlushState();
}
