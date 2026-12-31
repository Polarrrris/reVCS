// Collision models and CCollision
#pragma once
#include "matrix.h"
#include "linklist.h"
enum { DIR_X_POS, DIR_X_NEG, DIR_Y_POS, DIR_Y_NEG, DIR_Z_POS, DIR_Z_NEG };
enum { MAX_COLLISION_POINTS = 32 };
struct CColSurface {
	uint8 type, piece;
}; // copied as one 2-byte struct
struct CSphere {
	RslV3 center;
	float radius;
	void Set(float radius, const CVector &center);
} __attribute__((aligned(16)));
struct CColSphere : public CSphere {
	CColSurface surface;
	void Set(float radius, const CVector &center, uint8 surf, uint8 piece);
	bool IntersectRay(const CVector &from, const CVector &dir, CVector &entry, CVector &exit) const;
};
struct CBox {
	CVector min, max;
	const CVector &GetMin() const { return min; }
	const CVector &GetMax() const { return max; }
	void Set(const CVector &min, const CVector &max);
};
struct CColBox : public CBox {
	CColSurface surface;
	void Set(const CVector &min, const CVector &max, uint8 surf, uint8 piece);
	CColBox &operator=(const CColBox &other);
};
struct CColLine {
	CVector p0, p1;
	CColLine() {}
	CColLine(const CVector &p0, const CVector &p1);
};
struct CColPoint {
	CVector point;
	float depth;
	CVector normal;
	CColSurface surfaceA, surfaceB;
	const CVector &GetPoint() const { return point; }
	void SetPoint(const CVector &p) { point = p; }
	void SetSurfaceB(uint8 surf) { surfaceB.type = surf; }
	CVector &GetNormal() { return normal; }
	const CVector &GetNormal() const { return normal; }
	void SetNormal(const CVector &n) { normal = n; }
	uint8 GetSurfaceA() { return surfaceA.type; }
	uint8 GetPieceA() { return surfaceA.piece; }
	uint8 GetSurfaceB() { return surfaceB.type; }
	uint8 GetPieceB() { return surfaceB.piece; }
	void SetSurfaceA(uint8 surf) { surfaceA.type = surf; }
	float GetDepth() { return depth; }
	CColPoint &operator=(const CColPoint &other);
};
struct CompressedVector {
	int16 x, y, z;
	CompressedVector() {}
	uint128 Unpack() const
	{
		uint128 q;
		UNPACK_3_INT16(q, this);
		return q;
	}
	void Get(CVector &v) const
	{
		v.x = x * (1.0f / 128);
		v.y = y * (1.0f / 128);
		v.z = z * (1.0f / 128);
	}
};
// a, b, c: byte offsets into the vertex array
struct CColTriangle {
	uint16 a, b, c;
	uint8 surface;
	uint8 GetSurface() const { return surface; }
};
inline const CompressedVector &
GetVertex(const CompressedVector *verts, uint16 offset)
{
	return *(const CompressedVector *)((const uint8 *)verts + offset);
}
struct CColTrianglePlane {
	struct {
		int16 x, y, z;
	} normal;
	int16 dist;
	uint8 dir;
	uint128 Unpack() const
	{
		uint128 q;
		UNPACK_4_INT16(q, this);
		return q;
	}
	void GetNormal(CVector &n) const
	{
		n.x = normal.x * (1.0f / 4096);
		n.y = normal.y * (1.0f / 4096);
		n.z = normal.z * (1.0f / 4096);
	}
	float CalcPoint(const CVector &v, const CVector &n) const { return DotProduct(v, n) - dist * (1.0f / 128); }
	void Set(const CompressedVector *v, CColTriangle &tri);
};
// name taken from SA's collision format. In fact a bounding box around a run of triangles (last one included)
struct CColDisk : CBox {
	int16 firstTriangle, lastTriangle;
};
struct VuTriangleData {
	uint128 v0, v1, v2, plane;
}; // 16-bit coordinates, one per word
// the last 32 bytes are never touched, but all stack frames except that of TestSphereTriangle have them
struct VuTriangle : VuTriangleData {
	uint128 unk_40[2];
};
// no array: copied member by member in the original
struct CStoredCollPoly {
	CVector vert0, vert1, vert2;
	bool valid;
};
class CColModel {
public:
	// size 0x60 ok, order and types of the counters differ from LCS (constructor 0x288440)
	CSphere boundingSphere;  // 0x00 ok
	CBox boundingBox;  // 0x10 ok
	uint16 numBoxes;  // 0x30 ok
	uint16 numTriangles;  // 0x32 ok
	uint8 numSpheres;  // 0x34 ok
	uint8 numLines;   // 0x35 ok
	uint8 numDisks;   // 0x36 ok
	uint8 level;   // 0x37 ok, collision store slot
	CColSphere *spheres;  // 0x38 ok
	CColLine *lines;  // 0x3C ok
	CColBox *boxes;   // 0x40 ok
	CColDisk *disks;  // 0x44 ok
	CompressedVector *vertices; // 0x48 ok
	CColTriangle *triangles; // 0x4C ok
	CColTrianglePlane *trianglePlanes; // 0x50 ok
	CSphere &GetBoundSphere() { return boundingSphere; }
	CBox &GetBoundBox() { return boundingBox; }
	float GetWidth() const { return boundingBox.max.x - boundingBox.min.x; }
	float GetLength() const { return boundingBox.max.y - boundingBox.min.y; }
	float GetHeight() const { return boundingBox.max.z - boundingBox.min.z; }
	// name ours; without it the compiler strength-reduces the index of the plane in the loops of CollisionVu.cpp
	CColTrianglePlane *GetTrianglePlanes() { return trianglePlanes; }
	CColSphere &GetSphere(int32 i) { return spheres[i]; }
	CColModel();
	~CColModel();
	CColModel &operator=(const CColModel &other);
	void CalculateTrianglePlanes();
	void RemoveTrianglePlanes();
	void SetLinkPtr(CLink<CColModel *> *lptr);
	CLink<CColModel *> *GetLinkPtr();
	CLink<CColModel *> **GetLinkPos()
	{
		uintptr p = (uintptr)&trianglePlanes[numTriangles];
		p = (p + sizeof(void *) - 1) & ~(uintptr)(sizeof(void *) - 1);
		return (CLink<CColModel *> **)p;
	}
	void RemoveCollisionVolumes();
};
struct CVuLine;
struct CCollision {
	static int32 ms_collisionInMemory; // LCS 0x3D9E18
	static int32 unk_4CD65C, unk_4CD660; // never read
	// 0x128EF8, name ours
	static void Init();
	static CLinkList<CColModel *> ms_colModelCache;
	static void CalculateTrianglePlanes(CColModel *model);
	static void RemoveTrianglePlanes(CColModel *model);
	static void RemoveAllTrianglePlanes();

	// name of the next five ours: runs of triangles, first up to last - 1
	// 0x2B6AE0
	static void ProcessLineTriangles(CColModel &model, int32 first, int32 last, bool ignoreSeeThrough,
		bool ignoreShootThrough, const CVuLine &line, CColPoint &point, float &mindist);
	// 0x2B6FA0
	static bool TestLineTriangles(
		CColModel &model, int32 first, int32 last, bool ignoreSeeThrough, bool ignoreShootThrough, const CVuLine &line);
	// 0x2B7300
	static void ProcessVerticalLineTriangles(CColModel &model, const CVuLine &line, CColPoint &point, float &mindist,
		CStoredCollPoly &poly, int32 first, int32 last);
	// 0x2B78D0
	static void FindSphereTriangles(const CColTriangle *tris, const CompressedVector *verts, CColModel &model,
		const CVuVector &sphere, int32 first, int32 last, int32 *indices, int32 &numIndices, VuTriangle &vutri);
	// 0x2BAB80, only triangles of this surface
	static bool TestLineOfSightSurface(const CColLine &line, const CMatrix &matrix, CColModel &model, uint8 surface);
	static bool TestLineOfSight(
		const CColLine &line, const CMatrix &matrix, CColModel &model, bool ignoreSeeThrough, bool ignoreShootThrough);
	static bool ProcessLineOfSight(const CColLine &line, const CMatrix &matrix, CColModel &model, CColPoint &point,
		float &mindist, bool ignoreSeeThrough, bool ignoreShootThrough);
	static bool ProcessVerticalLine(const CColLine &line, const CMatrix &matrix, CColModel &model, CColPoint &point,
		float &mindist, bool ignoreSeeThrough, bool ignoreShootThrough, CStoredCollPoly *poly);
	static bool IsStoredPolyStillValidVerticalLine(
		const CVector &pos, float z, CColPoint &point, CStoredCollPoly *poly);
	static bool ProcessSphereSphere(const CColSphere &s1, const CColSphere &s2, CColPoint &point, float &mindistsq);
	static bool ProcessSphereBox(const CColSphere &sph, const CColBox &box, CColPoint &point, float &mindistsq);
	static bool TestLineSphere(const CColLine &line, const CColSphere &sph);
	static bool ProcessLineSphere(const CColLine &line, const CColSphere &sphere, CColPoint &point, float &mindist);
	static float DistToLine(const CVector *l0, const CVector *l1, const CVector *point);
	static bool TestLineBox(const CColLine &line, const CBox &box);
	static bool TestVerticalLineBox(const CColLine &line, const CBox &box);
	static bool ProcessLineBox(const CColLine &line, const CColBox &box, CColPoint &point, float &mindist);
	// LCS 0x26FBD8, VU0 code
	static bool TestSphereTriangle(const CColSphere &sphere, const CompressedVector *verts, const CColTriangle &tri,
		const CColTrianglePlane &plane);
	static bool TestLineTriangle(
		const CColLine &line, const CompressedVector *verts, const CColTriangle &tri, const CColTrianglePlane &plane);
	static bool ProcessLineTriangle(const CColLine &line, const CompressedVector *verts, const CColTriangle &tri,
		const CColTrianglePlane &plane, CColPoint &point, float &mindist, CStoredCollPoly *poly);
	static int32 ProcessColModels(const CMatrix &matrixA, CColModel &modelA, const CMatrix &matrixB, CColModel &modelB,
		CColPoint *spherepoints, CColPoint *linepoints, float *linedists);
};
extern CColModel nullCollision;
void LoadCollisionAtCamera(); // 0x3E5CF8, name ours
