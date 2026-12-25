// Quaternions of the renderer library (0x333090-0x3332c0), as RtQuat of RenderWare
#include "rsllib.h"
#include "matrix.h"

void
RslQuatConvertToMatrix(const RslQuat *quat, RslMatrix *matrix)
{
	CQuaternion q(quat->imag.x, quat->imag.y, quat->imag.z, quat->real);
	q.Get(matrix);
}

inline void
RslQuatMultiply(RslQuat *out, const RslQuat *a, const RslQuat *b)
{
	float w = a->real * b->real - RslV3DotProduct(&a->imag, &b->imag);
	float x = a->imag.y * b->imag.z - a->imag.z * b->imag.y;
	float y = a->imag.z * b->imag.x - a->imag.x * b->imag.z;
	float z = a->imag.x * b->imag.y - a->imag.y * b->imag.x;
	x += b->imag.x * a->real;
	y += b->imag.y * a->real;
	z += b->imag.z * a->real;
	x += a->imag.x * b->real;
	y += a->imag.y * b->real;
	z += a->imag.z * b->real;
	out->imag.x = x;
	out->imag.y = y;
	out->imag.z = z;
	out->real = w;
}

RslQuat *
RslQuatRotate(RslQuat *quat, const RslV3 *axis, float angle, RslOpCombineType op)
{
	RslQuat rotation;
	float halfAngle = angle * Quotient(PI, 360.0f);
	float cosine = cosf(halfAngle);
	float sine = sinf(halfAngle);
	rotation.imag.x = axis->x * sine;
	rotation.imag.y = axis->y * sine;
	rotation.imag.z = axis->z * sine;
	rotation.real = cosine;
	if(op == rslCOMBINEREPLACE)
		*quat = rotation;
	else if(op == rslCOMBINEPRECONCAT){
		RslQuat old = *quat;
		RslQuatMultiply(quat, &old, &rotation);
	}else{
		RslQuat old = *quat;
		RslQuatMultiply(quat, &rotation, &old);
	}
	return quat;
}
