// NavArrow.cpp
#include "navarrow.h"
#include "3dmarkers.h"
#include "camera.h"
#include "world.h"
#include "playerinfo.h"

bool cNavArrow::mDraw = false;
bool cNavArrow::mOnGround = false;
static CVector gNavArrowTarget; // 0x4E3450, name ours

void
cNavArrow::Initialise()
{
}

void
cNavArrow::SetTarget(float x, float y, float z, bool onGround)
{
	mDraw = true;
	mOnGround = onGround;
	if (z == -100.0f || z <= -250.0f)
		z = CWorld::FindGroundZForCoord(x, y);
	gNavArrowTarget = CVector(x, y, z);
}

void
cNavArrow::ClearTarget()
{
	mDraw = false;
}

void
cNavArrow::AddToScene()
{
	if (!mDraw)
		return;
	if (!mOnGround) {
		FindPlayerPed();
		CVector pos = TheCamera.GetPosition();
		pos += TheCamera.GetForward() * 3.0f;
		pos.z += 0.8f;
		C3dMarkers::PlaceMarker(
			-1, MARKERTYPE_ARROW2, pos, 0.8f, 237, 130, 180, 200, 1, 1.0f, 1, &gNavArrowTarget, 0.0f, 0, 0);
	} else {
		CVector pos = gNavArrowTarget;
		pos.z += 3.0f;
		C3dMarkers::PlaceMarker(
			(uint32)&gNavArrowTarget, MARKERTYPE_ARROW, pos, 2.5f, 237, 130, 180, 200, 1024, 0.2f, 5, nil, 0.0f, 0, 0);
	}
}
