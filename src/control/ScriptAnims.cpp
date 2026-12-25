// The multiplayer animations of LCS (0x1F13B0-0x1F16E4 there). VCS has none of them any more, only the frame of the two functions is left.
// Animation blocks are now asked for by name: REQUEST_ANIM_BLOCK in CommandsEffects.cpp
#include "ped.h"
#include "animation.h"
#include "streaming.h"

void
LoadScriptAnimBlock(int32 id)
{
	int32 block = 0;
	CStreaming::RequestAnim(block, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED);
	CStreaming::LoadAllRequestedModels(false);
}

void
RemoveScriptAnimBlock(int32 id)
{
}
