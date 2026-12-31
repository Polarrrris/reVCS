// Creation and size of a camera (0x113478-0x113538), as camera.cpp of the skeleton of RenderWare
#include "types.h"
#include "rsl.h"
#include "skeleton.h"
#include "render.h"

void
CameraSize(RslCamera *camera, void *r, float viewWindow, float aspectRatio)
{
	RslRect *rect = (RslRect *)r;
	if (camera) {
		RslV2 window;
		RslRect r;
		if (rect == nil) {
			r.w = 640;
			r.h = 448;
			r.y = 0;
			r.x = 0;
			rect = &r;
		}
		window.x = viewWindow;
		window.y = viewWindow / aspectRatio;
		RslCameraSetViewWindow(camera, &window);
		RslGlobal.maximumWidth = rect->w;
		RslGlobal.maximumHeight = rect->h;
	}
}

RslCamera *
CameraCreate(int32 width, int32 height, int32 depth)
{
	RslCamera *camera = RslCameraCreate();
	RslCameraSetNode(camera, RslNodeCreate());
	return camera;
}
