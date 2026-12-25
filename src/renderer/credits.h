// CCredits
#pragma once
#include "types.h"
class CCredits { public:
	static bool bCreditsGoing;	// 0x4875B0
	static int32 m_CreditPosition;	// 0x4875B4, name ours
	static void Init();
	static void Start(int32 group);
	static void Stop();
	static bool AreCreditsDone();
	static void Render();
	static bool PrintCreditText(uint16 *text, int32 lineoffset, float scale, float scrolloffset);
};
