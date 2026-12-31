// Tests of visibility (0x30C8A8). Names ours
// The originals only load the arguments into the registers of vector unit 0, start one of the programs at
// 0x2FA800-0x2FABB0 and fetch the results; here is what these programs compute (read from their code). Loaded at 0x180
// (Display.cpp), so `program` has these values
#include "vufunction.h"

#ifndef LCS_PC
VU_FUNCTION(VuTestSphere__FUiPC9CVuVectorPiT2,
	"ctc2.i $4,vi27\n"
	"lqc2 vf01,0($5)\n"
	"vnop\n"
	"vcallmsr $vi27\n"
	"cfc2.i $4,vi01\n"
	"cfc2 $5,vi02\n"
	"sra $4,$4,4\n"
	"sra $5,$5,4\n"
	"sw $4,0($6)\n"
	"jr $31\n"
	"sw $5,0($7)\n")

VU_FUNCTION(VuTestBox__FUiPC9CVuVectorPiT2,
	"ctc2.i $4,vi27\n"
	"lqc2 vf01,0($5)\n"
	"lqc2 vf02,16($5)\n"
	"vcallmsr $vi27\n"
	"cfc2.i $4,vi01\n"
	"cfc2 $5,vi02\n"
	"sra $4,$4,4\n"
	"sra $5,$5,4\n"
	"sw $4,0($6)\n"
	"jr $31\n"
	"sw $5,0($7)\n")

VU_FUNCTION(VuSetPlanes__FUiPC9cVuMatrix,
	"ctc2.i $4,vi27\n"
	"lqc2 vf01,0($5)\n"
	"lqc2 vf02,16($5)\n"
	"lqc2 vf03,32($5)\n"
	"lqc2 vf04,48($5)\n"
	"lqc2 vf05,64($5)\n"
	"lqc2 vf06,80($5)\n"
	"lqc2 vf07,96($5)\n"
	"lqc2 vf08,112($5)\n"
	"lqc2 vf09,128($5)\n"
	"lqc2 vf10,144($5)\n"
	"lqc2 vf11,160($5)\n"
	"lqc2 vf12,176($5)\n"
	"vcallmsr $vi27\n"
	"jr $31\n"
	"nop\n")

VU_FUNCTION(VuSetMatrix__FUiPC9cVuMatrix,
	"ctc2.i $4,vi27\n"
	"lqc2 vf01,0($5)\n"
	"lqc2 vf02,16($5)\n"
	"lqc2 vf03,32($5)\n"
	"lqc2 vf04,48($5)\n"
	"vcallmsr $vi27\n"
	"jr $31\n"
	"nop\n")

// Starts a program that takes nothing from the main processor; not called in the released game, name ours
VU_FUNCTION(VuCallProgram__FUi,
	"ctc2.i $4,vi27\n"
	"vnop\n"
	"vnop\n"
	"vcallmsr $vi27\n"
	"jr $31\n"
	"nop\n")

VU_FUNCTION(VuSetData__FUi,
	"ctc2.i $4,vi15\n"
	"jr $31\n"
	"nop\n")

// float to unsigned: the compiler of the game has no instruction for it
VU_FUNCTION(fptoui,
	"cvt.w.s $f0,$f12\n"
	"jr $31\n"
	"mfc1 $2,$f0\n")
#else
enum {
	VU0_TEST_SPHERE = 0x180,
	VU0_TEST_SPHERE2 = 0x182,
	VU0_TEST_BOX = 0x19D,
	VU0_TEST_BOX2 = 0x19F,
	VU0_SET_PLANES = 0x1C6,
	VU0_SET_VIEW = 0x1D3,
	VU0_SET_WORLD = 0x1D7
};
// 12 planes: [0] relative to the camera, [1] in the world, [2] in the space of the model. Four planes in each matrix:
static cVuMatrix gVu0Planes[3][3];
// right, up, at: x, y, z of the normals, pos: distances
static uint32 gVu0Data; // the original keeps the planes at this address

void
VuSetData(uint32 address)
{
	gVu0Data = address;
}

// The bits of the four planes: x is the highest
static uint32
GetSigns(const CVuVector &v)
{
	return (v.x < 0.0f ? 8 : 0) | (v.y < 0.0f ? 4 : 0) | (v.z < 0.0f ? 2 : 0) | (v.w < 0.0f ? 1 : 0);
}

#ifdef LCS_64
static inline int32
GetSigns(vFloats v)
{
	const vInts bits = { 8, 4, 2, 1 }, set = (vInts)(v < 0.0f) & bits;
	return set[0] | set[1] | set[2] | set[3];
}
#endif

// outside: planes with the whole sphere on their positive side, inside: on their negative side; 12 bits, the first four
// planes are the highest. The second program uses the planes in the space of the model
void
VuTestSphere(uint32 program, const CVuVector *sphere, int32 *outside, int32 *inside)
{
	const cVuMatrix *planes = gVu0Planes[program == VU0_TEST_SPHERE ? 1 : 2];
	CVuVector centre = *sphere;
	centre.w = 1.0f;
	*outside = 0;
	*inside = 0;
	for (int32 i = 0; i < 3; i++) {
#ifdef LCS_64
		const vFloats d = Transform(LoadRows(planes[i]), Load(&centre));
		*outside = *outside << 4 | GetSigns(sphere->w - d);
		*inside = *inside << 4 | GetSigns(d + sphere->w);
#else
		CVuVector distance = planes[i] * centre;
		CVuVector a, b;
		a.x = sphere->w - distance.x;
		b.x = distance.x + sphere->w;
		a.y = sphere->w - distance.y;
		b.y = distance.y + sphere->w;
		a.z = sphere->w - distance.z;
		b.z = distance.z + sphere->w;
		a.w = sphere->w - distance.w;
		b.w = distance.w + sphere->w;
		*outside = *outside << 4 | GetSigns(a);
		*inside = *inside << 4 | GetSigns(b);
#endif
	}
}

// The same for a box (min, max); but the first result has the planes with at least one corner on their negative side
void
VuTestBox(uint32 program, const CVuVector *box, int32 *outside, int32 *inside)
{
	const cVuMatrix *planes = gVu0Planes[program == VU0_TEST_BOX ? 1 : 2];
	CVuVector corner = box[0];
	corner.w = 1.0f;
	float size[3];
	size[0] = box[1].x - box[0].x;
	size[1] = box[1].y - box[0].y;
	size[2] = box[1].z - box[0].z;
	*outside = 0;
	*inside = 0;
	for (int32 i = 0; i < 3; i++) {
#ifdef LCS_64
		const sRows m = LoadRows(planes[i]);
		vFloats n = Transform(m, Load(&corner)), f = n;
		const vFloats moves[3] = { m.right * size[0], m.up * size[1], m.at * size[2] };
		for (int32 axis = 0; axis < 3; axis++) {
			const vFloats d = moves[axis];
			const vInts less = (vInts)(d < 0.0f);
			n += (vFloats)((vInts)d & less);
			f += (vFloats)((vInts)d & ~less);
		}
		*outside = *outside << 4 | GetSigns(n);
		*inside = *inside << 4 | GetSigns(f);
#else
		CVuVector nearest = planes[i] * corner;
		CVuVector farthest = nearest;
		const float *normal = &planes[i].right.x;
		for (int32 axis = 0; axis < 3; axis++)
			for (int32 k = 0; k < 4; k++) {
				float d = normal[axis * 4 + k] * size[axis];
				if (d < 0.0f)
					(&nearest.x)[k] += d;
				else
					(&farthest.x)[k] += d;
			}
		*outside = *outside << 4 | GetSigns(nearest);
		*inside = *inside << 4 | GetSigns(farthest);
#endif
	}
}

void
VuSetPlanes(uint32 program, const cVuMatrix *planes)
{
	for (int32 i = 0; i < 3; i++)
		gVu0Planes[0][i] = planes[i];
}

// Brings the planes into the space before the matrix: camera to world (view) or world to model (world)
void
VuSetMatrix(uint32 program, const cVuMatrix *matrix)
{
	int32 from = program == VU0_SET_VIEW ? 0 : 1;
	for (int32 i = 0; i < 3; i++)
#ifdef LCS_64
		Multiply(&gVu0Planes[from + 1][i], gVu0Planes[from][i], *matrix);
#else
		gVu0Planes[from + 1][i] = gVu0Planes[from][i] * *matrix;
#endif
}
#endif
