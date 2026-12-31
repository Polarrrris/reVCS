#include "formats.h"
#include "collision.h"
// the VU0 part of CCollision: lines and spheres against triangles run as VU0 micro programs, started while the CPU
// unpacks the next triangle
#include "surface.h"
#include "vu0.h"
inline bool
IsSeeThrough(uint8 surf)
{
	return surf == SURFACE_GLASS || surf == SURFACE_TRANSPARENT_CLOTH || surf == SURFACE_16 || surf == SURFACE_31 ||
		surf == SURFACE_12;
}
CVector CrossProduct(const CVector &a, const CVector &b);
CVector operator*(const CMatrix &m, const CVector &v);
CVector Multiply3x3(const CMatrix &m, const CVector &v);
// two overloads with identical code: RslV3 (2e7f98) for the spheres, CVector (2e8008) for the lines
void TransformPoints(CVuVector *out, int32 n, const CMatrix &mat, const RslV3 *in, int32 stride);
void TransformPoints(CVuVector *out, int32 n, const CMatrix &mat, const CVector *in, int32 stride);

struct CVuLine {
	CVuVector p0, p1;
	CVuLine() {}
	CColLine &Line() { return *(CColLine *)this; }
};

inline void
UnpackTriangle(VuTriangleData &tri, const CompressedVector &a, const CompressedVector &b, const CompressedVector &c,
	const CColTrianglePlane &plane)
{
	tri.v0 = a.Unpack();
	tri.v1 = b.Unpack();
	tri.v2 = c.Unpack();
	tri.plane = plane.Unpack();
}
static float dist; // of the last line/triangle hit, 0..1 along the line

// result of the last line/triangle program; the point is only replaced by a nearer one
inline bool
ProcessLineTriangleResult(CColPoint &point, CVuVector &pnt, CVuVector &normal, const CColTriangle *tri, float &mindist)
{
	if (GetVUresult(pnt, normal, dist) && dist < mindist) {
		point.point = pnt;
		point.normal = normal;
		mindist = dist;
		point.surfaceA.type = 0;
		point.surfaceA.piece = 0;
		point.surfaceB.type = tri->surface;
		point.surfaceB.piece = 0;
		return true;
	}
	return false;
}

inline bool
TestSphereBox(const CVuVector &sph, const CBox &box)
{
	if (sph.x + sph.w < box.min.x || sph.x - sph.w > box.max.x || sph.y + sph.w < box.min.y ||
		sph.y - sph.w > box.max.y || sph.z + sph.w < box.min.z || sph.z - sph.w > box.max.z)
		return false;
	return true;
}
// result of the last sphere/triangle program: the deepest hit is kept
inline bool
ProcessSphereTriangleResult(
	CColPoint &point, CVuVector &pnt, CVuVector &normal, const CColSphere &sph, const CColTriangle *tri)
{
	float depth;
	if (GetVUresult(pnt, normal, depth)) {
		depth = sph.radius - depth;
		if (depth > point.depth) {
			point.point = pnt;
			point.normal = normal;
			point.depth = depth;
			point.surfaceA = sph.surface;
			point.surfaceB.type = tri->surface;
			point.surfaceB.piece = 0;
			return true;
		}
	}
	return false;
}

#define UNPACK_TRIANGLE(i) \
	UnpackTriangle(vutri, GetVertex(verts, tri->a), GetVertex(verts, tri->b), GetVertex(verts, tri->c), \
		model.GetTrianglePlanes()[i])

void
CCollision::ProcessLineTriangles(CColModel &model, int32 first, int32 last, bool ignoreSeeThrough,
	bool ignoreShootThrough, const CVuLine &line, CColPoint &point, float &mindist)
{
	CompressedVector *verts = model.vertices;
	CColTriangle *tris = model.triangles;
	VuTriangle vutri;
	CVuVector pnt, normal;
	CColTriangle *lasttri = 0;
	int32 i;
	for (i = first; i < last; i++) {
		CColTriangle *tri = &tris[i];
		if (ignoreSeeThrough && IsSeeThrough(tri->surface))
			continue;
		if (ignoreShootThrough && IsShootThrough(tri->surface))
			continue;
		UNPACK_TRIANGLE(i);
		LineToTriangleCollisionCompressed(line.p0, line.p1, vutri);
		lasttri = tri;
		break;
	}
	//! @bug i is not advanced here: the first triangle is tested twice
	for (; i < last; i++) {
		CColTriangle *tri = &tris[i];
		if (ignoreSeeThrough && IsSeeThrough(tri->surface))
			continue;
		if (ignoreShootThrough && IsShootThrough(tri->surface))
			continue;
		UNPACK_TRIANGLE(i);
		ProcessLineTriangleResult(point, pnt, normal, lasttri, mindist);
		LineToTriangleCollisionCompressed(line.p0, line.p1, vutri);
		lasttri = tri;
	}
	if (lasttri)
		ProcessLineTriangleResult(point, pnt, normal, lasttri, mindist);
}

bool
CCollision::TestLineTriangles(
	CColModel &model, int32 first, int32 last, bool ignoreSeeThrough, bool ignoreShootThrough, const CVuLine &line)
{
	int32 lastTest = -1;
	CompressedVector *verts = model.vertices;
	CColTriangle *tris = model.triangles;
	VuTriangle vutri;
	int32 i;
	for (i = first; i < last; i++) {
		CColTriangle *tri = &tris[i];
		if (ignoreSeeThrough && IsSeeThrough(tri->surface))
			continue;
		if (ignoreShootThrough && IsShootThrough(tri->surface))
			continue;
		UNPACK_TRIANGLE(i);
		LineToTriangleCollisionCompressed(line.p0, line.p1, vutri);
		lastTest = i;
		break;
	}
	for (; i < last; i++) {
		CColTriangle *tri = &tris[i];
		if (ignoreSeeThrough && IsSeeThrough(tri->surface))
			continue;
		if (ignoreShootThrough && IsShootThrough(tri->surface))
			continue;
		UNPACK_TRIANGLE(i);
		if (GetVUresult())
			return true;
		LineToTriangleCollisionCompressed(line.p0, line.p1, vutri);
		lastTest = i;
	}
	if (lastTest != -1 && GetVUresult())
		return true;
	return false;
}

inline void
StorePoly(CStoredCollPoly &poly, const CompressedVector *verts, const CColTriangle *tri)
{
	GetVertex(verts, tri->a).Get(poly.vert0);
	GetVertex(verts, tri->b).Get(poly.vert1);
	GetVertex(verts, tri->c).Get(poly.vert2);
	poly.valid = true;
}

void
CCollision::ProcessVerticalLineTriangles(CColModel &model, const CVuLine &line, CColPoint &point, float &mindist,
	CStoredCollPoly &poly, int32 first, int32 last)
{
	CompressedVector *verts = model.vertices;
	CColTriangle *tris = model.triangles;
	CColTriangle *lasttri = 0;
	VuTriangle vutri;
	CVuVector pnt, normal;
	int32 i;
	for (i = first; i < last; i++) {
		CColTriangle *tri = &tris[i];
		UNPACK_TRIANGLE(i);
		LineToTriangleCollisionCompressed(line.p0, line.p1, vutri);
		lasttri = tri;
		break;
	}
	for (; i < last; i++) {
		CColTriangle *tri = &tris[i];
		UNPACK_TRIANGLE(i);
		bool registered = ProcessLineTriangleResult(point, pnt, normal, lasttri, mindist);
		LineToTriangleCollisionCompressed(line.p0, line.p1, vutri);
		if (registered)
			StorePoly(poly, verts, lasttri);
		lasttri = tri;
	}
	if (lasttri) {
		bool registered = ProcessLineTriangleResult(point, pnt, normal, lasttri, mindist);
		if (registered)
			StorePoly(poly, verts, lasttri);
	}
}

void
CCollision::FindSphereTriangles(const CColTriangle *tris, const CompressedVector *verts, CColModel &model,
	const CVuVector &sphere, int32 first, int32 last, int32 *indices, int32 &numIndices, VuTriangle &vutri)
{
	for (int32 i = first; i < last; i++) {
		const CColTriangle *tri = &tris[i];
		UNPACK_TRIANGLE(i);
		SphereToTriangleCollisionCompressed(sphere, vutri);
		if (GetVUresult()) {
			indices[numIndices] = i;
			numIndices++;
		}
	}
}

bool
CCollision::TestLineOfSight(
	const CColLine &line, const CMatrix &matrix, CColModel &model, bool ignoreSeeThrough, bool ignoreShootThrough)
{
	CMatrix matTransform;

	// line to model space
	Invert(matrix, matTransform);
	CVuLine newline;
	TransformPoints(&newline.p0, 2, matTransform, &line.p0, sizeof(CColLine) / 2);

	if (!TestLineBox(newline.Line(), model.boundingBox))
		return false;

	for (int32 i = 0; i < model.numSpheres; i++) {
		if (ignoreSeeThrough && IsSeeThrough(model.spheres[i].surface.type))
			continue;
		if (ignoreShootThrough && IsShootThrough(model.spheres[i].surface.type))
			continue;
		if (TestLineSphere(newline.Line(), model.spheres[i]))
			return true;
	}
	for (int32 i = 0; i < model.numBoxes; i++) {
		if (ignoreSeeThrough && IsSeeThrough(model.boxes[i].surface.type))
			continue;
		if (ignoreShootThrough && IsShootThrough(model.boxes[i].surface.type))
			continue;
		if (TestLineBox(newline.Line(), model.boxes[i]))
			return true;
	}

	CalculateTrianglePlanes(&model);
	if (model.numTriangles == 0)
		return false;
	int32 numDisks = model.numDisks;
	if (numDisks > 1) {
		// only the first run whose box is hit is looked at
		for (int32 i = 0; i < numDisks; i++) {
			CColDisk &disk = model.disks[i];
			CBox box = disk;
			if (TestLineBox(newline.Line(), box))
				return TestLineTriangles(
					model, disk.firstTriangle, disk.lastTriangle + 1, ignoreSeeThrough, ignoreShootThrough, newline);
		}
	} else
		return TestLineTriangles(model, 0, model.numTriangles, ignoreSeeThrough, ignoreShootThrough, newline);
	return false;
}

bool
CCollision::ProcessLineOfSight(const CColLine &line, const CMatrix &matrix, CColModel &model, CColPoint &point,
	float &mindist, bool ignoreSeeThrough, bool ignoreShootThrough)
{
	CMatrix matTransform;

	// line to model space
	Invert(matrix, matTransform);
	CVuLine newline;
	TransformPoints(&newline.p0, 2, matTransform, &line.p0, sizeof(CColLine) / 2);
	if (mindist < 1.0f)
		newline.p1 = newline.p0 + (newline.p1 - newline.p0) * mindist;
	if (!TestLineBox(newline.Line(), model.boundingBox))
		return false;

	float coldist = 1.0f;
	for (int32 i = 0; i < model.numSpheres; i++) {
		if (ignoreSeeThrough && IsSeeThrough(model.spheres[i].surface.type))
			continue;
		if (ignoreShootThrough && IsShootThrough(model.spheres[i].surface.type))
			continue;
		ProcessLineSphere(newline.Line(), model.spheres[i], point, coldist);
	}
	for (int32 i = 0; i < model.numBoxes; i++) {
		if (ignoreSeeThrough && IsSeeThrough(model.boxes[i].surface.type))
			continue;
		if (ignoreShootThrough && IsShootThrough(model.boxes[i].surface.type))
			continue;
		ProcessLineBox(newline.Line(), model.boxes[i], point, coldist);
	}

	CalculateTrianglePlanes(&model);
	if (model.numTriangles) {
		int32 numDisks = model.numDisks;
		if (numDisks > 1) {
			for (int32 i = 0; i < numDisks; i++) {
				CColDisk &disk = model.disks[i];
				CBox box = disk;
				if (TestLineBox(newline.Line(), box))
					ProcessLineTriangles(model, disk.firstTriangle, disk.lastTriangle + 1, ignoreSeeThrough,
						ignoreShootThrough, newline, point, coldist);
			}
		} else
			ProcessLineTriangles(
				model, 0, model.numTriangles, ignoreSeeThrough, ignoreShootThrough, newline, point, coldist);
	}

	if (coldist < 1.0f) {
		point.point = matrix * point.point;
		point.normal = Multiply3x3(matrix, point.GetNormal());
		mindist *= coldist;
		return true;
	}
	return false;
}

bool
CCollision::ProcessVerticalLine(const CColLine &line, const CMatrix &matrix, CColModel &model, CColPoint &point,
	float &mindist, bool ignoreSeeThrough, bool ignoreShootThrough, CStoredCollPoly *poly)
{
	// both ignore flags are not looked at
	CMatrix matTransform;
	CStoredCollPoly storedPoly;

	// line to model space
	Invert(matrix, matTransform);
	CVuLine newline;
	TransformPoints(&newline.p0, 2, matTransform, &line.p0, sizeof(CColLine) / 2);
	if (mindist < 1.0f)
		newline.p1 = newline.p0 + (newline.p1 - newline.p0) * mindist;
	if (!TestLineBox(newline.Line(), model.boundingBox))
		return false;

	float coldist = 1.0f;
	for (int32 i = 0; i < model.numSpheres; i++)
		ProcessLineSphere(newline.Line(), model.spheres[i], point, coldist);
	for (int32 i = 0; i < model.numBoxes; i++)
		ProcessLineBox(newline.Line(), model.boxes[i], point, coldist);

	CalculateTrianglePlanes(&model);
	storedPoly.valid = false;
	if (model.numTriangles) {
		int32 numDisks = model.numDisks;
		if (numDisks > 1) {
			for (int32 i = 0; i < numDisks; i++) {
				CColDisk &disk = model.disks[i];
				CBox box = disk;
				if (TestVerticalLineBox(newline.Line(), box))
					ProcessVerticalLineTriangles(
						model, newline, point, coldist, storedPoly, disk.firstTriangle, disk.lastTriangle + 1);
			}
		} else
			ProcessVerticalLineTriangles(model, newline, point, coldist, storedPoly, 0, model.numTriangles);
	}

	if (coldist < 1.0f) {
		point.point = matrix * point.point;
		point.normal = Multiply3x3(matrix, point.GetNormal());
		if (storedPoly.valid && poly) {
			*poly = storedPoly;
			poly->vert0 = matrix * poly->vert0;
			poly->vert1 = matrix * poly->vert1;
			poly->vert2 = matrix * poly->vert2;
		}
		mindist *= coldist;
		return true;
	}
	return false;
}

bool
CCollision::IsStoredPolyStillValidVerticalLine(const CVector &pos, float z, CColPoint &point, CStoredCollPoly *poly)
{
	if (!poly->valid)
		return false;
	CVuVector p0 = pos;
	CVuVector p1 = pos;
	p1.z = z;
	CVuVector plane, pnt;
	plane = CrossProduct(poly->vert2 - poly->vert0, poly->vert1 - poly->vert0);
	plane.Normalise();
	plane.w = DotProduct(plane, poly->vert0);
	LineToTriangleCollision(
		p0, p1, *(CVuVector *)&poly->vert0, *(CVuVector *)&poly->vert1, *(CVuVector *)&poly->vert2, plane);
	float dist;
	if (GetVUresult(pnt, plane, dist)) {
		point.point = pnt;
		return true;
	}
	return false;
}

// matrixA/modelA against matrixB/modelB: A's spheres give up to 32 points, A's lines (wheels) one point and distance
// each. Work arrays are in the scratchpad.
#define SPR(offset) SCRATCHPAD(offset)
enum { MAX_COLLISION_POINTS = 32 };

int32
CCollision::ProcessColModels(const CMatrix &matrixA, CColModel &modelA, const CMatrix &matrixB, CColModel &modelB,
	CColPoint *spherepoints, CColPoint *linepoints, float *linedists)
{
	CMatrix &matAB = *(CMatrix *)SPR(0x2020);
	VuTriangle vutri;
	int32 i, j, k;
	bool hasCollided;

	// A space to B space
	matAB.m_attachment = 0;
	Invert(matrixB, matAB);
	matAB *= matrixA;

	CVuVector bsphereAB; // bounding sphere of A in B space
	TransformPoint(bsphereAB, matAB, (const RslV3 &)modelA.boundingSphere.center);
	bsphereAB.w = modelA.boundingSphere.radius;
	if (!TestSphereBox(bsphereAB, modelB.boundingBox))
		return 0;

	CVuVector *aSpheresA = (CVuVector *)SPR(0x0000);
	int32 *aSphereIndicesA = (int32 *)SPR(0x1200);
	// A's spheres in B space, against B's bounding box
	if (modelA.numSpheres) {
		TransformPoints(aSpheresA, modelA.numSpheres, matAB, &modelA.spheres->center, sizeof(CColSphere));
		for (j = 0; j < modelA.numSpheres; j++)
			aSpheresA[j].w = modelA.spheres[j].radius;
	}
	int32 numSpheresA = 0;
	for (j = 0; j < modelA.numSpheres; j++)
		if (TestSphereBox(aSpheresA[j], modelB.boundingBox))
			aSphereIndicesA[numSpheresA++] = j;
	if (numSpheresA == 0 && modelA.numLines == 0)
		return 0;

	// B space to A space
	CMatrix &matBA = *(CMatrix *)SPR(0x2020 + sizeof(CMatrix));
	CVuVector *aSpheresB = (CVuVector *)SPR(0x0800);
	int32 *aSphereIndicesB = (int32 *)SPR(0x1400);
	int32 *aBoxIndicesB = (int32 *)SPR(0x1600);
	int32 *aTriangleIndicesB = (int32 *)SPR(0x1680);
	matBA.m_attachment = 0;
	Invert(matrixA, matBA);
	matBA *= matrixB;

	// B's volumes against A's bounding volumes
	int32 numSpheresB = 0;
	if (modelB.numSpheres) {
		TransformPoints(aSpheresB, modelB.numSpheres, matBA, &modelB.spheres->center, sizeof(CColSphere));
		for (j = 0; j < modelB.numSpheres; j++)
			aSpheresB[j].w = modelB.spheres[j].radius;
		for (j = 0; j < modelB.numSpheres; j++)
			if (TestSphereBox(aSpheresB[j], modelA.boundingBox))
				aSphereIndicesB[numSpheresB++] = j;
	}
	int32 numBoxesB = 0;
	for (j = 0; j < modelB.numBoxes; j++)
		if (TestSphereBox(bsphereAB, modelB.boxes[j]))
			aBoxIndicesB[numBoxesB++] = j;
	CompressedVector *verts;
	CColTriangle *tris;
	CColTriangle *tri, *lasttri;
	CalculateTrianglePlanes(&modelB);
	verts = modelB.vertices;
	tris = modelB.triangles;
	int32 numTrianglesB = 0;
	if (modelB.numTriangles) {
		int32 numDisks = modelB.numDisks;
		if (numDisks > 1) {
			for (int32 n = 0; n < numDisks; n++) {
				CColDisk &disk = modelB.disks[n];
				CBox box = disk;
				if (TestSphereBox(bsphereAB, box))
					FindSphereTriangles(tris, verts, modelB, bsphereAB, disk.firstTriangle, disk.lastTriangle + 1,
						(int32 *)SPR(0x1680), numTrianglesB, vutri);
			}
		} else
			FindSphereTriangles(
				tris, verts, modelB, bsphereAB, 0, modelB.numTriangles, (int32 *)SPR(0x1680), numTrianglesB, vutri);
	}
	if (numSpheresB == 0 && numBoxesB == 0 && numTrianglesB == 0)
		return 0;

	// A's spheres against what is left of B
	CVuVector pnt, normal;
	int32 numCollisions = 0;
	spherepoints[0].depth = -1.0f;
	for (i = 0; i < numSpheresA; i++) {
		CColSphere &sphA = modelA.spheres[aSphereIndicesA[i]];
		hasCollided = false;
		CVuVector &vusphA = aSpheresA[aSphereIndicesA[i]];
		float coldist = 1.0e24f;

		for (j = 0; j < numSpheresB; j++)
			if (ProcessSphereSphere(
					(CColSphere &)vusphA, modelB.spheres[aSphereIndicesB[j]], spherepoints[numCollisions], coldist)) {
				spherepoints[numCollisions].surfaceA = sphA.surface;
				hasCollided = true;
			}
		for (j = 0; j < numBoxesB; j++)
			if (ProcessSphereBox(
					(CColSphere &)vusphA, modelB.boxes[aBoxIndicesB[j]], spherepoints[numCollisions], coldist)) {
				spherepoints[numCollisions].surfaceA = sphA.surface;
				hasCollided = true;
			}
		if (numTrianglesB) {
			k = aTriangleIndicesB[0];
			tri = &tris[k];
			UnpackTriangle(vutri, GetVertex(verts, tri->a), GetVertex(verts, tri->b), GetVertex(verts, tri->c),
				modelB.GetTrianglePlanes()[k]);
			SphereToTriangleCollisionCompressed(vusphA, vutri);
			for (j = 1; j < numTrianglesB; j++) {
				lasttri = tri;
				k = aTriangleIndicesB[j];
				tri = &tris[k];
				UnpackTriangle(vutri, GetVertex(verts, tri->a), GetVertex(verts, tri->b), GetVertex(verts, tri->c),
					modelB.GetTrianglePlanes()[k]);
				if (ProcessSphereTriangleResult(spherepoints[numCollisions], pnt, normal, sphA, lasttri))
					hasCollided = true;
				SphereToTriangleCollisionCompressed(vusphA, vutri);
			}
			if (ProcessSphereTriangleResult(spherepoints[numCollisions], pnt, normal, sphA, tri))
				hasCollided = true;
		}

		if (hasCollided) {
			numCollisions++;
			if (numCollisions == MAX_COLLISION_POINTS)
				break;
			spherepoints[numCollisions].depth = -1.0f;
		}
	}
	for (j = 0; j < numCollisions; j++) {
		TransformPoint(spherepoints[j].point, matrixB, spherepoints[j].point);
		RotateVector(spherepoints[j].normal, matrixB, spherepoints[j].normal);
	}

	// the same for A's lines
	bool *aCollided = (bool *)SPR(0x1FE0);
	CVuVector *aLinesA = (CVuVector *)SPR(0x1000);
	if (modelA.numLines)
		TransformPoints(aLinesA, modelA.numLines * 2, matAB, &modelA.lines->p0, sizeof(CColLine) / 2);
	for (i = 0; i < modelA.numLines; i++) {
		aCollided[i] = false;
		CVuLine &lineA = ((CVuLine *)aLinesA)[i];

		for (j = 0; j < numSpheresB; j++)
			if (ProcessLineSphere(lineA.Line(), modelB.spheres[aSphereIndicesB[j]], linepoints[i], linedists[i]))
				aCollided[i] = true;
		for (j = 0; j < numBoxesB; j++)
			if (ProcessLineBox(lineA.Line(), modelB.boxes[aBoxIndicesB[j]], linepoints[i], linedists[i]))
				aCollided[i] = true;
		if (numTrianglesB) {
			k = aTriangleIndicesB[0];
			tri = &tris[k];
			UnpackTriangle(vutri, GetVertex(verts, tri->a), GetVertex(verts, tri->b), GetVertex(verts, tri->c),
				modelB.GetTrianglePlanes()[k]);
			LineToTriangleCollisionCompressed(lineA.p0, lineA.p1, vutri);
			for (j = 1; j < numTrianglesB; j++) {
				lasttri = tri;
				k = aTriangleIndicesB[j];
				tri = &tris[k];
				UnpackTriangle(vutri, GetVertex(verts, tri->a), GetVertex(verts, tri->b), GetVertex(verts, tri->c),
					modelB.GetTrianglePlanes()[k]);
				if (ProcessLineTriangleResult(linepoints[i], pnt, normal, lasttri, linedists[i]))
					aCollided[i] = true;
				LineToTriangleCollisionCompressed(lineA.p0, lineA.p1, vutri);
			}
			if (ProcessLineTriangleResult(linepoints[i], pnt, normal, tri, linedists[i]))
				aCollided[i] = true;
		}

		if (aCollided[i]) {
			TransformPoint(linepoints[i].point, matrixB, linepoints[i].point);
			RotateVector(linepoints[i].GetNormal(), matrixB, linepoints[i].GetNormal());
		}
	}
	return numCollisions;
}

bool
CCollision::TestSphereTriangle(
	const CColSphere &sphere, const CompressedVector *verts, const CColTriangle &tri, const CColTrianglePlane &plane)
{
	VuTriangleData vutri;
	CVuVector vusphere;
	vusphere = *(const CVector *)&sphere.center;
	vusphere.w = sphere.radius;
	UnpackTriangle(vutri, GetVertex(verts, tri.a), GetVertex(verts, tri.b), GetVertex(verts, tri.c), plane);
	SphereToTriangleCollisionCompressed(vusphere, vutri);
	return GetVUresult() != 0;
}

// like TestLineOfSight, but only triangles with one surface, no spheres and no boxes
bool
CCollision::TestLineOfSightSurface(const CColLine &line, const CMatrix &matrix, CColModel &model, uint8 surface)
{
	CMatrix matTransform;

	Invert(matrix, matTransform);
	CVuLine newline;
	TransformPoints(&newline.p0, 2, matTransform, &line.p0, sizeof(CColLine) / 2);

	if (!TestLineBox(newline.Line(), model.boundingBox))
		return false;

	CalculateTrianglePlanes(&model);
	if (model.numTriangles) {
		int32 lastTest = -1;
		CompressedVector *verts = model.vertices;
		CColTriangle *tris = model.triangles;
		VuTriangle vutri;
		int32 i;
		for (i = 0; i < model.numTriangles; i++) {
			CColTriangle *tri = &tris[i];
			if (tri->surface != surface)
				continue;
			UNPACK_TRIANGLE(i);
			LineToTriangleCollisionCompressed(newline.p0, newline.p1, vutri);
			lastTest = i;
			break;
		}
		for (; i < model.numTriangles; i++) {
			CColTriangle *tri = &tris[i];
			if (tri->surface != surface)
				continue;
			UNPACK_TRIANGLE(i);
			if (GetVUresult())
				return true;
			LineToTriangleCollisionCompressed(newline.p0, newline.p1, vutri);
			lastTest = i;
		}
		if (lastTest != -1 && GetVUresult())
			return true;
	}
	return false;
}
