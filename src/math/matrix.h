// Matrix and quaternion. Layout of CMatrix settled for VCS: size 0x50
#pragma once
#include "vector.h"
struct CReference;
class CMatrix { public:
	union {
		float f[4][4];
		struct {
			float rx, ry, rz, rw;	// 0x00
			float fx, fy, fz, fw;	// 0x10
			float ux, uy, uz, uw;	// 0x20
			float px, py, pz, pw;	// 0x30
		};
	};
	RslMatrix *m_attachment;	// 0x40
	CReference *m_pFirstReference;	// 0x44 ok (RegisterReference); of a CDummy: the list of its entries
	// 0x48: flags of the matrix (bit 0) and, without a gap, those of the entity (order as in the Vice City class CEntity), so the
	// original must have declared them in the same class. Numbers = bits of the 64-bit word at 0x48.
	uint64 m_hasRslMatrix : 1;	// bit 0: are we the owner? ok
	uint32 m_type : 3;		// bit 1 ok
	uint32 m_status : 5;		// bit 4 ok
	bool bUsesCollision : 1;	// bit 9
	bool bCollisionProcessed : 1;	// bit 10
	bool bIsStatic : 1;		// bit 11
	bool bHasContacted : 1;	// bit 12
	bool bPedPhysics : 1;		// bit 13
	bool bIsStuck : 1;		// bit 14
	bool bIsInSafePosition : 1;	// bit 15
	bool bUseCollisionRecords : 1;	// bit 16
	bool bWasPostponed : 1;	// bit 17
	uint32 bExplosionProof : 1;	// bit 18
	bool bIsVisible : 1;		// bit 19
	bool bHasCollided : 1;	// bit 20
	uint32 bRenderScorched : 1;	// bit 21
	bool bHasBlip : 1;		// bit 22
	bool bIsBIGBuilding : 1;	// bit 23
	bool bStreamBIGBuilding : 1;	// bit 24
	bool bRenderDamaged : 1;	// bit 25
	uint32 bBulletProof : 1;	// bit 26
	uint32 bFireProof : 1;		// bit 27
	uint32 bCollisionProof : 1;	// bit 28
	uint32 bMeleeProof : 1;		// bit 29
	uint32 bOnlyDamagedByPlayer : 1;	// bit 30
	bool bStreamingDontDelete : 1;	// bit 31
	bool bRemoveFromWorld : 1;	// bit 32
	bool bHasHitWall : 1;		// bit 33
	bool bImBeingRendered : 1;	// bit 34
	bool bIsSubway : 1;		// bit 35 (bTouchingWater, before it in LCS, belongs to CPhysical now)
	bool bDrawLast : 1;		// bit 36
	uint32 bNoBrightHeadLights : 1;	// bit 37
	bool bDoNotRender : 1;	// bit 38
	bool bDistanceFade : 1;	// bit 39
	bool m_flagE1 : 1;		// bit 40
	bool bDontCastShadowsOn : 1;	// bit 41
	bool bOffscreen : 1;		// bit 42
	bool bIsStaticWaitingForCollision : 1;	// bit 43
	bool bDontStream : 1;		// bit 44
	bool bUnderwater : 1;		// bit 45
	bool bHasPreRenderEffects : 1;	// bit 46
	bool bIsTreeModel : 1;	// bit 47 (name ours: set for 14 model indices, forces bDrawLast)
	bool bUnk17 : 1;		// bit 48
	bool bUnk18 : 1;		// bit 49
	bool bUnk19 : 1;		// bit 50
	uint32 bUnk48_51 : 1;		// new, set in CPed::SetDead
	bool bUnk48_52 : 1;		// new: the collision around is not loaded, the entity waits (CPhysical::FreezeWithoutCollision)
	bool bCanHangOnRope : 1;		// new, name ours: set by the script, the rope hook (Ropes.cpp) takes only things that have it
	uint32 m_randomSeed : 8;	// bit 54, 8 bits now (constructor of CEntity: Random() & 0xFF)

	// Reading a flag through a function gives other code (lhu) than reading it directly (ld and a mask); the original has both
	bool GetUsesCollision() const { return bUsesCollision; }
	bool GetCollisionProcessed() const { return bCollisionProcessed; }
	bool GetHasContacted() const { return bHasContacted; }
	bool GetPedPhysics() const { return bPedPhysics; }
	bool GetIsStuck() const { return bIsStuck; }
	bool GetIsInSafePosition() const { return bIsInSafePosition; }
	void SetUseCollisionRecords(bool value) { bUseCollisionRecords = value; }	// name ours
	bool GetUseCollisionRecords() const { return bUseCollisionRecords; }
	bool GetWasPostponed() const { return bWasPostponed; }
	bool GetExplosionProof() const { return bExplosionProof; }
	bool GetIsVisible() const { return bIsVisible; }
	bool GetHasCollided() const { return bHasCollided; }
	bool GetRenderScorched() const { return bRenderScorched; }
	bool GetHasBlip() const { return bHasBlip; }
	bool GetIsBIGBuilding() const { return bIsBIGBuilding; }
	bool GetStreamBIGBuilding() const { return bStreamBIGBuilding; }
	bool GetRenderDamaged() const { return bRenderDamaged; }
	bool GetBulletProof() const { return bBulletProof; }
	bool GetFireProof() const { return bFireProof; }
	bool GetCollisionProof() const { return bCollisionProof; }
	bool GetMeleeProof() const { return bMeleeProof; }
	bool GetOnlyDamagedByPlayer() const { return bOnlyDamagedByPlayer; }
	void SetUnk48_52(bool value) { bUnk48_52 = value; }	// name ours
	bool GetStreamingDontDelete() const { return bStreamingDontDelete; }

	CMatrix() { m_attachment = nil; m_hasRslMatrix = false; }
	CMatrix(const CMatrix &m);
	void Update()
{
	rx = m_attachment->right.x;
	ry = m_attachment->right.y;
	rz = m_attachment->right.z;
	fx = m_attachment->up.x;
	fy = m_attachment->up.y;
	fz = m_attachment->up.z;
	ux = m_attachment->at.x;
	uy = m_attachment->at.y;
	uz = m_attachment->at.z;
	px = m_attachment->pos.x;
	py = m_attachment->pos.y;
	pz = m_attachment->pos.z;
}
	CMatrix(float scale) { m_attachment = nil; m_hasRslMatrix = false; SetScale(scale); }
	~CMatrix() { if(m_hasRslMatrix && m_attachment) RslMatrixDestroy(m_attachment); }
	CVector &GetRight() { return *(CVector*)&rx; }
	CVector &GetForward() { return *(CVector*)&fx; }
	CVector &GetUp() { return *(CVector*)&ux; }
	const CVector &GetRight() const { return *(const CVector*)&rx; }
	const CVector &GetForward() const { return *(const CVector*)&fx; }
	const CVector &GetUp() const { return *(const CVector*)&ux; }
	CVector &GetPosition() { return *(CVector*)&px; }
	void SetAxes(const CVector &right, const CVector &forward, const CVector &up) {	// name ours (CEntity::AlignToGround)
		rx = right.x; fx = forward.x; ux = up.x;
		ry = right.y; fy = forward.y; uy = up.y;
		rz = right.z; fz = forward.z; uz = up.z;
	}
	void SetAxes(const CVector &forward, const CVector &up) {
		fx = forward.x; ux = up.x;
		fy = forward.y; uy = up.y;
		fz = forward.z; uz = up.z;
	}
	const CVector &GetPosition() const { return *(const CVector*)&px; }
	void Attach(RslMatrix *matrix, bool owner = false);
	CMatrix(RslMatrix *matrix, bool owner = false);
	void AttachRW(RslMatrix *matrix, bool owner = false);
	void Detach() { if(m_attachment && m_hasRslMatrix) RslMatrixDestroy(m_attachment); m_attachment = nil; }
	void UpdateRW();
	CMatrix &operator=(const CMatrix &rhs);
	bool operator==(const CMatrix &rhs) const;
	CMatrix &operator*=(const CMatrix &rhs);
	void SetTranslateOnly(float x, float y, float z);
	void SetTranslateOnly(const CVector &pos) { SetTranslateOnly(pos.x, pos.y, pos.z); }
	void SetTranslate(float x, float y, float z);
	void SetTranslate(const CVector &trans);
	void Translate(float x, float y, float z);
	void Translate(const CVector &trans);
	void SetScale(float s);
	void Scale(float scale);
	void Scale(float sx, float sy, float sz);
	void SetRotateXOnly(float angle);
	void SetRotateYOnly(float angle);
	void SetRotateZOnly(float angle);
	void SetRotateX(float angle);
	void SetRotateY(float angle);
	void SetRotateZ(float angle);
	void SetRotate(float xAngle, float yAngle, float zAngle);
	void Rotate(float x, float y, float z);
	void RotateX(float x);
	void RotateY(float y);
	void RotateZ(float z);
	void Reorthogonalise();
	void SetUnity();
	void ResetOrientation();
}
#ifdef LCS_64
__attribute__((aligned(16)))	// behind the pointer to the virtual table; read as four vectors
#endif
;
inline CMatrix &Invert(const CMatrix &src, CMatrix &dst);
inline CMatrix Invert(const CMatrix &matrix);
inline CMatrix operator*(const CMatrix &m1, const CMatrix &m2);
inline CVector operator*(const CMatrix &mat, const CVector &vec);
// The LCS functions 0x26B6F8 to 0x26C9B8 and 0x2D7F40 to 0x2D80F0 are not called anywhere in VCS: at their places stands the whole code, with
// the FPU instead of the vector unit. So they were inline in VCS (Reorthogonalise: CPhysical::ProcessShift). 0x3F2380 is another function, not Rotate
inline void CMatrix::Reorthogonalise()
{
	// The four places in VCS and the function of LCS have the same code with other FP registers. The order of the products and the sums in the
	// variable of the root are chosen after these registers; what is left are the registers in ProcessShift and a few stores of the last part
	float u[3], r[3], f[3];

	u[0] = ry * fz - rz * fy;
	u[1] = -rx * fz + rz * fx;
	u[2] = rx * fy - ry * fx;
	float invsqrtU = u[0] * u[0] + u[1] * u[1] + u[2] * u[2];
	invsqrtU = 1.0f / __builtin_sqrtf(invsqrtU);
	ux = u[0] * invsqrtU;
	uz = u[2] * invsqrtU;
	uy = u[1] * invsqrtU;
	u[0] = ux;
	u[1] = uy;
	u[2] = uz;

	r[0] = -u[1] * fz + u[2] * fy;
	r[1] = u[0] * fz - u[2] * fx;
	r[2] = -u[0] * fy + u[1] * fx;
	float invsqrtR = r[0] * r[0];
	invsqrtR += r[1] * r[1];
	invsqrtR += r[2] * r[2];
	invsqrtR = 1.0f / __builtin_sqrtf(invsqrtR);
	float r0 = r[0] * invsqrtR;
	float r2 = r[2] * invsqrtR;
	float r1 = r[1] * invsqrtR;
	rx = r0;
	ry = r1;
	rz = r2;
	r[0] = r0;
	r[1] = r1;
	r[2] = r2;

	float f2 = u[0] * r[1] - u[1] * r[0];
	float f1 = -u[0] * r[2] + u[2] * r[0];
	float f0 = u[1] * r[2] - u[2] * r[1];
	fy = f1;
	fx = f0;
	fz = f2;
	f[0] = f0;
	f[1] = f1;
	f[2] = f2;
}

inline void CMatrix::Rotate(float x, float y, float z)
{
	float cX = Cos(x);
	float sX = Sin(x);
	float cY = Cos(y);
	float sY = Sin(y);
	float cZ = Cos(z);
	float sZ = Sin(z);
	float m[3][3];
	float r[4][3];

	m[0][0] = cZ * cY - (sZ * sX) * sY;
	m[0][1] = sZ * cY + (cZ * sX) * sY;
	m[0][2] = -cX * sY;
	m[1][0] = -sZ * cX;
	m[1][1] = cZ * cX;
	m[1][2] = sX;
	m[2][0] = cZ * sY + (sZ * sX) * cY;
	m[2][1] = sZ * sY - (cZ * sX) * cY;
	m[2][2] = cX * cY;

	r[0][0] = m[0][0] * rx + m[1][0] * ry + m[2][0] * rz;
	r[0][1] = m[0][1] * rx + m[1][1] * ry + m[2][1] * rz;
	r[0][2] = m[0][2] * rx + m[1][2] * ry + m[2][2] * rz;
	r[1][0] = m[0][0] * fx + m[1][0] * fy + m[2][0] * fz;
	r[1][1] = m[0][1] * fx + m[1][1] * fy + m[2][1] * fz;
	r[1][2] = m[0][2] * fx + m[1][2] * fy + m[2][2] * fz;
	r[2][0] = m[0][0] * ux + m[1][0] * uy + m[2][0] * uz;
	r[2][1] = m[0][1] * ux + m[1][1] * uy + m[2][1] * uz;
	r[2][2] = m[0][2] * ux + m[1][2] * uy + m[2][2] * uz;
	r[3][0] = m[0][0] * px + m[1][0] * py + m[2][0] * pz;
	r[3][1] = m[0][1] * px + m[1][1] * py + m[2][1] * pz;
	r[3][2] = m[0][2] * px + m[1][2] * py + m[2][2] * pz;

	rx = r[0][0];
	ry = r[0][1];
	rz = r[0][2];
	fx = r[1][0];
	fy = r[1][1];
	fz = r[1][2];
	ux = r[2][0];
	uy = r[2][1];
	uz = r[2][2];
	px = r[3][0];
	py = r[3][1];
	pz = r[3][2];
}

inline void CMatrix::UpdateRW()
{
	if(m_attachment){
		m_attachment->right.x = rx;
		m_attachment->right.y = ry;
		m_attachment->right.z = rz;
		m_attachment->up.x = fx;
		m_attachment->up.y = fy;
		m_attachment->up.z = fz;
		m_attachment->at.x = ux;
		m_attachment->at.y = uy;
		m_attachment->at.z = uz;
		m_attachment->pos.x = px;
		m_attachment->pos.y = py;
		m_attachment->pos.z = pz;
	}
}
inline CMatrix & CMatrix::operator=(const CMatrix &rhs)
{
	*(RslMatrix*)this = *(const RslMatrix*)&rhs;
	if(m_attachment)
		UpdateRW();
	return *this;
}

inline void CMatrix::Attach(RslMatrix *matrix, bool owner)	// after Update, so that Update is inlined here too
{
	if(m_attachment && m_hasRslMatrix)
		RslMatrixDestroy(m_attachment);
	m_attachment = matrix;
	m_hasRslMatrix = owner;
	Update();
}
inline CMatrix::CMatrix(RslMatrix *matrix, bool owner)	// after Attach, which is inlined here
{
	m_attachment = nil;
	Attach(matrix, owner);
}
inline void CMatrix::AttachRW(RslMatrix *matrix, bool owner)
{
	if(m_attachment && m_hasRslMatrix)
		RslMatrixDestroy(m_attachment);
	m_attachment = matrix;
	m_hasRslMatrix = owner;
	UpdateRW();
}

inline CMatrix::CMatrix(const CMatrix &m) {
	m_attachment = nil;
	m_hasRslMatrix = false;
	*this = m;
}

inline void CMatrix::Scale(float scale)
{
	float *m = &f[0][0];
	for(int i = 0; i < 12; i += 4){
		m[i] *= scale;
		m[i + 1] *= scale;
		m[i + 2] *= scale;
	}
}

inline void CMatrix::Scale(float sx, float sy, float sz)
{
	float *m = &f[0][0];
	for(int i = 0; i < 12; i += 4){
		m[i] *= sx;
		m[i + 1] *= sy;
		m[i + 2] *= sz;
	}
}

inline void CMatrix::Translate(float x, float y, float z)
{
	px += x;
	py += y;
	pz += z;
}

inline void CMatrix::Translate(const CVector &trans) { Translate(trans.x, trans.y, trans.z); }

inline bool CMatrix::operator==(const CMatrix &rhs) const
{
	if(rx != rhs.rx || ry != rhs.ry || rz != rhs.rz ||
	   fx != rhs.fx || fy != rhs.fy || fz != rhs.fz ||
	   ux != rhs.ux || uy != rhs.uy || uz != rhs.uz ||
	   px != rhs.px || py != rhs.py || pz != rhs.pz)
		return false;
	return true;
}

inline void CMatrix::SetUnity()
{
	rx = 1.0f;
	ry = 0.0f;
	rz = 0.0f;
	fx = 0.0f;
	fy = 1.0f;
	fz = 0.0f;
	ux = 0.0f;
	uy = 0.0f;
	uz = 1.0f;
	px = 0.0f;
	py = 0.0f;
	pz = 0.0f;
}

inline void CMatrix::ResetOrientation()
{
	rx = 1.0f;
	ry = 0.0f;
	rz = 0.0f;
	fx = 0.0f;
	fy = 1.0f;
	fz = 0.0f;
	ux = 0.0f;
	uy = 0.0f;
	uz = 1.0f;
}

inline void CMatrix::SetScale(float s)
{
	rx = s;
	ry = 0.0f;
	rz = 0.0f;

	fx = 0.0f;
	fy = s;
	fz = 0.0f;

	ux = 0.0f;
	uy = 0.0f;
	uz = s;

	px = 0.0f;
	py = 0.0f;
	pz = 0.0f;
}

inline void CMatrix::SetTranslate(float x, float y, float z)
{
	rx = 1.0f;
	ry = 0.0f;
	rz = 0.0f;

	fx = 0.0f;
	fy = 1.0f;
	fz = 0.0f;

	ux = 0.0f;
	uy = 0.0f;
	uz = 1.0f;

	px = x;
	py = y;
	pz = z;
}
inline void CMatrix::SetTranslate(const CVector &trans) { SetTranslate(trans.x, trans.y, trans.z); }	// after the other one, or it is not expanded

inline void CMatrix::SetRotateXOnly(float angle)
{
	float c = Cos(angle);
	float s = Sin(angle);

	rx = 1.0f;
	ry = 0.0f;
	rz = 0.0f;

	fx = 0.0f;
	fy = c;
	fz = s;

	ux = 0.0f;
	uy = -s;
	uz = c;
}

inline void CMatrix::SetRotateYOnly(float angle)
{
	float c = Cos(angle);
	float s = Sin(angle);

	rx = c;
	ry = 0.0f;
	rz = -s;

	fx = 0.0f;
	fy = 1.0f;
	fz = 0.0f;

	ux = s;
	uy = 0.0f;
	uz = c;
}

inline void CMatrix::SetRotateZOnly(float angle)
{
	float c = Cos(angle);
	float s = Sin(angle);

	rx = c;
	ry = s;
	rz = 0.0f;

	fx = -s;
	fy = c;
	fz = 0.0f;

	ux = 0.0f;
	uy = 0.0f;
	uz = 1.0f;
}

inline void CMatrix::SetRotateX(float angle)
{
	px = 0.0f;
	py = 0.0f;
	pz = 0.0f;
	SetRotateXOnly(angle);
}

inline void CMatrix::SetRotateY(float angle)
{
	px = 0.0f;
	py = 0.0f;
	pz = 0.0f;
	SetRotateYOnly(angle);
}

inline void CMatrix::SetRotateZ(float angle)
{
	px = 0.0f;
	py = 0.0f;
	pz = 0.0f;
	SetRotateZOnly(angle);
}

inline void CMatrix::SetRotate(float xAngle, float yAngle, float zAngle)
{
	float cX = Cos(xAngle);
	float sX = Sin(xAngle);
	float cY = Cos(yAngle);
	float sY = Sin(yAngle);
	float cZ = Cos(zAngle);
	float sZ = Sin(zAngle);

	rx = cZ * cY - (sZ * sX) * sY;
	ry = sZ * cY + (cZ * sX) * sY;
	rz = -cX * sY;

	fx = -sZ * cX;
	fy = cZ * cX;
	fz = sX;

	ux = cZ * sY + (sZ * sX) * cY;
	uy = sZ * sY - (cZ * sX) * cY;
	uz = cX * cY;

	px = 0.0f;
	py = 0.0f;
	pz = 0.0f;
}

inline void CMatrix::RotateX(float x)
{
	float c = Cos(x);
	float s = Sin(x);
	float r[4][2];

	r[0][0] = c * ry - s * rz;
	r[0][1] = s * ry + c * rz;
	r[1][0] = c * fy - s * fz;
	r[1][1] = s * fy + c * fz;
	r[2][0] = c * uy - s * uz;
	r[2][1] = s * uy + c * uz;
	r[3][0] = c * py - s * pz;
	r[3][1] = s * py + c * pz;

	ry = r[0][0];
	rz = r[0][1];
	fy = r[1][0];
	fz = r[1][1];
	uy = r[2][0];
	uz = r[2][1];
	py = r[3][0];
	pz = r[3][1];
}

inline void CMatrix::RotateY(float y)
{
	float c = Cos(y);
	float s = Sin(y);
	float r[4][2];

	r[0][0] = c * rx + s * rz;
	r[0][1] = -s * rx + c * rz;
	r[1][0] = c * fx + s * fz;
	r[1][1] = -s * fx + c * fz;
	r[2][0] = c * ux + s * uz;
	r[2][1] = -s * ux + c * uz;
	r[3][0] = c * px + s * pz;
	r[3][1] = -s * px + c * pz;

	rx = r[0][0];
	rz = r[0][1];
	fx = r[1][0];
	fz = r[1][1];
	ux = r[2][0];
	uz = r[2][1];
	px = r[3][0];
	pz = r[3][1];
}

inline void CMatrix::RotateZ(float z)
{
	float c = Cos(z);
	float s = Sin(z);
	float r[4][2];

	r[0][0] = c * rx - s * ry;
	r[0][1] = s * rx + c * ry;
	r[1][0] = c * fx - s * fy;
	r[1][1] = s * fx + c * fy;
	r[2][0] = c * ux - s * uy;
	r[2][1] = s * ux + c * uy;
	r[3][0] = c * px - s * py;
	r[3][1] = s * px + c * py;

	rx = r[0][0];
	ry = r[0][1];
	fx = r[1][0];
	fy = r[1][1];
	ux = r[2][0];
	uy = r[2][1];
	px = r[3][0];
	py = r[3][1];
}

inline CMatrix & Invert(const CMatrix &src, CMatrix &dst)
{
	dst.f[3][0] = 0.0f;
	dst.f[3][1] = 0.0f;
	dst.f[3][2] = 0.0f;
	dst.f[3][3] = 1.0f;

	dst.f[0][0] = src.f[0][0];
	dst.f[0][1] = src.f[1][0];
	dst.f[0][2] = src.f[2][0];
	dst.f[0][3] = 0.0f;

	dst.f[1][0] = src.f[0][1];
	dst.f[1][1] = src.f[1][1];
	dst.f[1][2] = src.f[2][1];
	dst.f[1][3] = 0.0f;

	dst.f[2][0] = src.f[0][2];
	dst.f[2][1] = src.f[1][2];
	dst.f[2][2] = src.f[2][2];
	dst.f[2][3] = 0.0f;

	dst.f[3][0] += dst.f[0][0] * src.f[3][0];
	dst.f[3][1] += dst.f[0][1] * src.f[3][0];
	dst.f[3][2] += dst.f[0][2] * src.f[3][0];

	dst.f[3][0] += dst.f[1][0] * src.f[3][1];
	dst.f[3][1] += dst.f[1][1] * src.f[3][1];
	dst.f[3][2] += dst.f[1][2] * src.f[3][1];

	dst.f[3][0] += dst.f[2][0] * src.f[3][2];
	dst.f[3][1] += dst.f[2][1] * src.f[3][2];
	dst.f[3][2] += dst.f[2][2] * src.f[3][2];

	dst.f[3][0] = -dst.f[3][0];
	dst.f[3][1] = -dst.f[3][1];
	dst.f[3][2] = -dst.f[3][2];
	dst.f[3][3] = 1.0f;

	return dst;
}

inline CMatrix operator*(const CMatrix &m1, const CMatrix &m2)
{
	CMatrix out;
	out.rx = m1.rx * m2.rx + m1.fx * m2.ry + m1.ux * m2.rz;
	out.ry = m1.ry * m2.rx + m1.fy * m2.ry + m1.uy * m2.rz;
	out.rz = m1.rz * m2.rx + m1.fz * m2.ry + m1.uz * m2.rz;
	out.fx = m1.rx * m2.fx + m1.fx * m2.fy + m1.ux * m2.fz;
	out.fy = m1.ry * m2.fx + m1.fy * m2.fy + m1.uy * m2.fz;
	out.fz = m1.rz * m2.fx + m1.fz * m2.fy + m1.uz * m2.fz;
	out.ux = m1.rx * m2.ux + m1.fx * m2.uy + m1.ux * m2.uz;
	out.uy = m1.ry * m2.ux + m1.fy * m2.uy + m1.uy * m2.uz;
	out.uz = m1.rz * m2.ux + m1.fz * m2.uy + m1.uz * m2.uz;
	out.px = m1.rx * m2.px + m1.fx * m2.py + m1.ux * m2.pz + m1.px;
	out.py = m1.ry * m2.px + m1.fy * m2.py + m1.uy * m2.pz + m1.py;
	out.pz = m1.rz * m2.px + m1.fz * m2.py + m1.uz * m2.pz + m1.pz;
	return out;
}

inline CMatrix & CMatrix::operator*=(const CMatrix &rhs)
{
	return *this = *this * rhs;
}

inline CMatrix Invert(const CMatrix &matrix)
{
	CMatrix inv;
	return Invert(matrix, inv);
}

inline CVector Multiply3x3(const CMatrix &m, const CVector &v)
{
	CVector r;
	r.x = m.rx * v.x + m.fx * v.y + m.ux * v.z;
	r.y = m.ry * v.x + m.fy * v.y + m.uy * v.z;
	r.z = m.rz * v.x + m.fz * v.y + m.uz * v.z;
	return r;
}

inline CVector Multiply3x3(const CVector &v, const CMatrix &m)
{
	CVector r;
	r.x = m.rx * v.x + m.ry * v.y + m.rz * v.z;
	r.y = m.fx * v.x + m.fy * v.y + m.fz * v.z;
	r.z = m.ux * v.x + m.uy * v.y + m.uz * v.z;
	return r;
}

inline CVector operator*(const CMatrix &m, const CVector &v)
{
	CVector r;
	r.x = m.rx * v.x + m.fx * v.y + m.ux * v.z + m.px;
	r.y = m.ry * v.x + m.fy * v.y + m.uy * v.z + m.py;
	r.z = m.rz * v.x + m.fz * v.y + m.uz * v.z + m.pz;
	return r;
}
inline CVector operator*(const CMatrix &mat, const RslV3 &vec) { CVector v; v.x = vec.x; v.y = vec.y; v.z = vec.z; return mat * v; }
inline CVector Multiply3x3(const CMatrix &m, const CVector &v);
inline CVector Multiply3x3(const CVector &vec, const CMatrix &mat);	// with the inverse rotation

class CQuaternion { public:
	float x, y, z, w;	// 0x00
	CQuaternion() {}
	CQuaternion(float x, float y, float z, float w) { Set(x, y, z, w); }
	CQuaternion(const CQuaternion &q) { Copy(q); }	// proved by GetMirroredRotation (0x2F1D38): the result is made with a call of Copy
	void Set(float x, float y, float z, float w);	// a real function in the original (no constructor: it does not return this)
	void Set(CVector *axis, float angle);
	void Get(RslMatrix *matrix);
	void Slerp(const CQuaternion &q1, const CQuaternion &q2, float theta, float invSin, float t);
	void Scale(float scale);
	CQuaternion &operator=(const CQuaternion &q);
	void Invert();
	float MagnitudeSqr() const;
	void Normalise();
	const CQuaternion &operator+=(const CQuaternion &right);
	const CQuaternion &operator-=(const CQuaternion &right);
	void Copy(const CQuaternion &q);
};
float DotProduct(const CQuaternion &q1, const CQuaternion &q2);
void RotateVector(CQuaternion *q, CVector *v);	// 0x404BE0, name ours
CMatrix &InvertMatrix(const CMatrix &src, CMatrix &dst);	// 0x472818, name ours: the copy of the inline Invert that is not inline
