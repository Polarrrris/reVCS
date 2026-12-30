// Small functions of other files, written by the vehicles group; the place is given at each of them
#include "ped.h"
#include "modelinfo.h"
#include "palette.h"
#include "rgba.h"
#include "menu.h"
#include "streaming.h"
#include "wanted.h"

// Streaming.cpp (world)
void
CStreaming::CheckPointer(void *pointer)
{
}

// Wanted.cpp (peds)
void
CWanted::ClearCops()
{
	for (int32 i = 0; i < MAX_COPS; i++)
		m_pCops[i] = nil;
	m_CurrentCops = 0;
}
