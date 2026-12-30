// CMatrix: every function is inline in VCS (matrix.h). The tables give 0x3F2380 the name CMatrix::Rotate: that is a
// function that rotates an RslNode (its matrix at 0x10) about one axis
#include "matrix.h"

CMatrix &
InvertMatrix(const CMatrix &src, CMatrix &dst)
{
	return Invert(src, dst);
} // 0x472818
