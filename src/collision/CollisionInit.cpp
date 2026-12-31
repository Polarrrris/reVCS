// The part of the collision that the game calls (0x3E5CB0 to 0x3E5D4F), in the original far from the rest of
// CCollision. File name ours
#include "collision.h"
#include "colstore.h"
#include "camera.h"
#include "streaming.h"

int32 CCollision::unk_4CD65C; // never read
int32 CCollision::unk_4CD660; // the same
int32 CCollision::ms_collisionInMemory;
//! GUESS: a list that nothing uses any more, only its constructor is left; of what is not known
CLinkList<CColModel *> gUnk711E18;
CLinkList<CColModel *> CCollision::ms_colModelCache; // 0x711E50

void
CCollision::Init()
{
	CCollision::unk_4CD65C = 0;
	CCollision::unk_4CD660 = 0;
	ms_colModelCache.Init(50);
	ms_collisionInMemory = 0;
	CColStore::Initialise();
}

void
LoadCollisionAtCamera()
{
	CColStore::LoadCollision(TheCamera.GetPosition(), LEVEL_GENERIC);
	CStreaming::LoadAllRequestedModels(false);
}
