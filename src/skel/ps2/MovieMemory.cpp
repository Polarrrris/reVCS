// Film player: its memory (0x1e37c0, 0x1e3860). Names ours
#include "movie.h"
#include "heap.h"
extern "C" void MainMemoryFree2(void *p); // 0x150FE8, Memory.cpp
sMovie *gMovie = nil; // 0x486B08

void
CreateMovieMemory()
{
	gMovie = (sMovie *)cMainMemoryManager::Instance()->AllocateAligned(sizeof(sMovie), 64);
	gMovie->m_bDisplay = false;
	gMovie->m_numFrames = 0;
	gMovie->m_bPictureSent = false;
	gMovie->m_field = 0;
	gMovie->m_gsState = 0;
	gMovie->m_bSound = true;
	gMovie->m_bDiscReady = false;
	gMovie->unk_6730B4 = *(const int32 *)"1.2";
	gMovie->unk_6730B0 = 0;
}

void
DeleteMovieMemory()
{
	MainMemoryFree2(gMovie);
}
