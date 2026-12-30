// Small functions that stand alone and whose original file is not known
#include "render.h"
#include "rsl.h"

void
unk_26FF38()
{
} // empty in the game, called by MattRenderer

// 0x4732F8
void
cVertex3D::SetColour(RslRGBA colour)
{
	r = colour.r;
	g = colour.g;
	b = colour.b;
	a = colour.a;
}
void
cVertex3D::SetPosition(float x_, float y_, float z_)
{
	SetPos(x_, y_, z_);
} // 0x473318
